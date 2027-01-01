#include "Stub/StubScenarioRunner.h"

#include <memory>

#include "Session/ClientDomainSession.h"
#include "Stub/LoopbackServerStub.h"
#include "Stub/StubLogSink.h"

namespace hyperion::stub {

namespace {

auto MakeGravity(domain::EnvironmentRegionKind region,
                 domain::GravityFieldMode      mode,
                 domain::GravityCause          cause,
                 domain::Vec3                  accel_cm_s2,
                 domain::MilliG                gravity_mg,
                 domain::Milliseconds          transition_remaining_ms = 0) -> domain::GlobalGravityState {
  domain::GlobalGravityState state{};
  state.region                   = region;
  state.mode                     = mode;
  state.cause                    = cause;
  state.acceleration_cm_per_sec2 = accel_cm_s2;
  state.gravity_mg               = gravity_mg;
  state.transition_remaining_ms  = transition_remaining_ms;
  return state;
}

} // namespace

StubScenarioRunner::StubScenarioRunner(std::ostream& out)
    : out_(out) {}

auto StubScenarioRunner::RunDefaultScenario() -> StubScenarioSummary {
  StubScenarioSummary summary{};
  auto                server = std::make_shared<LoopbackServerStub>();
  auto                sink   = std::make_shared<StubLogSink>(out_);

  domain::ClientSessionConfig cfg{};
  cfg.interpolation_delay_ms     = 50;
  cfg.pending_command_timeout_ms = 1000;
  domain::ClientDomainSession session(1, cfg, server, sink);

  auto record_ingest = [&](const domain::WorldSnapshot& snapshot) {
    const domain::SnapshotIngestResult result = session.IngestServerSnapshot(snapshot);
    sink->LogSnapshotIngested(snapshot, result);
    if (result == domain::SnapshotIngestResult::Accepted) {
      ++summary.ticks_ingested;
    } else {
      ++summary.stale_snapshots_ignored;
    }
  };

  auto record_submit = [&](const domain::RawPlayerInput& input, domain::Milliseconds client_time_ms) {
    const domain::CommandSubmissionResult result = session.SubmitPlayerInput(input, client_time_ms);
    sink->LogCommandSubmission(result);
    if (result.status == domain::CommandDispatchStatus::Sent) {
      ++summary.commands_sent;
    }
    if (result.blocked_reload_reason == domain::ThrusterReloadCheck::RequestPending) {
      ++summary.duplicate_actions_blocked;
    }
    if (result.blocked_grenade_reason == domain::GrenadeThrowCheck::RequestPending) {
      ++summary.duplicate_actions_blocked;
    }
  };

  auto record_view_at = [&](domain::Milliseconds render_time_ms) {
    const std::optional<domain::WorldRenderView> view = session.BuildRenderViewAt(render_time_ms);
    if (view.has_value()) {
      sink->LogRenderView(view.value());
      ++summary.render_views_built;
    }
  };

  const domain::GlobalGravityState starship_normal = MakeGravity(domain::EnvironmentRegionKind::Starship,
                                                                 domain::GravityFieldMode::Normal,
                                                                 domain::GravityCause::StarshipGenerator,
                                                                 domain::Vec3{0.0f, 0.0f, -981.0f},
                                                                 domain::kEarthStandardGravityMg);
  const domain::GlobalGravityState starship_warning =
      MakeGravity(domain::EnvironmentRegionKind::Starship, domain::GravityFieldMode::TransitioningToZeroG, domain::GravityCause::StarshipGeneratorOffline, domain::Vec3{0.0f, 0.0f, -350.0f}, 350, 200);
  const domain::GlobalGravityState starship_zero_g = MakeGravity(domain::EnvironmentRegionKind::Starship,
                                                                 domain::GravityFieldMode::ZeroGravity,
                                                                 domain::GravityCause::StarshipGeneratorOffline,
                                                                 domain::Vec3{0.0f, 0.0f, 0.0f},
                                                                 domain::kZeroGravityMg);
  const domain::GlobalGravityState elevator_zero_g = MakeGravity(domain::EnvironmentRegionKind::EarthCoreElevator,
                                                                 domain::GravityFieldMode::ZeroGravity,
                                                                 domain::GravityCause::EarthCoreElevatorTransit,
                                                                 domain::Vec3{0.0f, 0.0f, 0.0f},
                                                                 domain::kZeroGravityMg);
  const domain::GlobalGravityState colony_normal   = MakeGravity(domain::EnvironmentRegionKind::ColonyPlanet,
                                                                 domain::GravityFieldMode::Normal,
                                                                 domain::GravityCause::PlanetaryDefault,
                                                                 domain::Vec3{0.0f, 0.0f, -372.8f},
                                                                 domain::kDefaultColonyGravityMg);

  sink->LogStageBanner("Stage 1: 우주선 정상 중력 교전 & 반중력 수류탄 엄폐 해제");
  record_ingest(server->BuildCurrentSnapshot());
  session.SetLocalLookAngles(domain::LookAngles{18.0f, -2.5f, 0.0f});

  domain::RawPlayerInput throw_input{};
  throw_input.move_forward                       = 1.0f;
  throw_input.throw_anti_gravity_grenade_pressed = true;
  record_submit(throw_input, 110);
  record_submit(throw_input, 120);

  record_ingest(server->StepAuthoritativeTick(100, ScenarioEnvironmentDirective{starship_normal, false}));

  domain::RawPlayerInput fire_input{};
  fire_input.fire_pressed = true;
  record_submit(fire_input, 210);

  sink->LogStageBanner("Stage 2: 우주선 중력발생기 오프라인 경고 -> 완전 무중력 전환 & 6DoF 추진체");
  record_ingest(server->StepAuthoritativeTick(100, ScenarioEnvironmentDirective{starship_warning, false}));
  record_ingest(server->StepAuthoritativeTick(100, ScenarioEnvironmentDirective{starship_zero_g, false}));

  domain::RawPlayerInput thrust_input{};
  thrust_input.move_forward    = 1.0f;
  thrust_input.thrust_vertical = 1.0f;
  thrust_input.roll_axis       = 0.25f;
  record_submit(thrust_input, 410);
  record_ingest(server->StepAuthoritativeTick(100, ScenarioEnvironmentDirective{starship_zero_g, false}));
  record_view_at(500);

  record_submit(thrust_input, 510);
  const domain::WorldSnapshot stale_tick6 = server->StepAuthoritativeTick(100, ScenarioEnvironmentDirective{starship_zero_g, false});
  record_ingest(stale_tick6);

  sink->LogStageBanner("Stage 3: 추진체 연료 고갈 관성 표류 & 카트리지 재장전 중복 차단");
  domain::RawPlayerInput reload_input  = thrust_input;
  reload_input.reload_thruster_pressed = true;
  record_submit(reload_input, 610);
  record_submit(reload_input, 620);
  record_ingest(server->StepAuthoritativeTick(100, ScenarioEnvironmentDirective{starship_zero_g, false}));

  sink->LogStageBanner("Stage 4: 지구 중심부 엘리베이터 무중력 통과 + 스냅샷 보간 + 과거 스냅샷 무시");
  domain::RawPlayerInput elevator_thrust{};
  elevator_thrust.move_forward    = 1.0f;
  elevator_thrust.thrust_vertical = 0.5f;
  record_submit(elevator_thrust, 710);
  record_ingest(server->StepAuthoritativeTick(100, ScenarioEnvironmentDirective{elevator_zero_g, false}));
  session.TickClient(50, 850);
  record_view_at(750);
  record_ingest(stale_tick6);

  sink->LogStageBanner("Stage 5: 식민지 행성 저중력 착륙 복귀 & 반중력 볼륨 소멸");
  record_ingest(server->StepAuthoritativeTick(100, ScenarioEnvironmentDirective{colony_normal, true}));
  record_view_at(900);

  summary.domain_events_logged = sink->GetEventCount();
  out_ << "\n=== 시나리오 요약 ===\n"
       << "ticks_ingested=" << summary.ticks_ingested << " commands_sent=" << summary.commands_sent << " duplicate_actions_blocked=" << summary.duplicate_actions_blocked
       << " stale_snapshots_ignored=" << summary.stale_snapshots_ignored << " domain_events_logged=" << summary.domain_events_logged << " render_views_built=" << summary.render_views_built << '\n';
  return summary;
}

auto StubScenarioRunner::RunAsymmetricMultiplayerScenario() -> StubScenarioSummary {
  StubScenarioSummary         summary{};
  auto                        server = std::make_shared<LoopbackServerStub>();
  auto                        sink   = std::make_shared<StubLogSink>(out_);
  domain::ClientDomainSession session(20, domain::ClientSessionConfig{}, server, sink);

  auto make_coalition = [](domain::EntityId id, domain::CombatantRole role, float x_cm) {
    domain::PlayerSnapshot p{};
    p.entity_id         = id;
    p.team_id           = 1;
    p.sector_id         = 1;
    p.faction           = domain::FactionKind::Coalition;
    p.role              = role;
    p.pose.position_cm  = domain::Vec3{x_cm, 0.0f, 0.0f};
    p.health            = 100;
    p.max_health        = 100;
    p.lifecycle         = domain::CombatantLifecycle::Alive;
    p.grenade_inventory = {2, 4, 0};
    p.biometric_weapons = {
        domain::BiometricWeaponState{
            id * 100 + 1,
            domain::WeaponCategory::AntiGravityGrenade,
            id,
            domain::BiometricLockPhase::BiometricLocked,
            0,
            6000,
        },
        domain::BiometricWeaponState{
            id * 100 + 2,
            domain::WeaponCategory::HeliosLaserSniper,
            id,
            domain::BiometricLockPhase::BiometricLocked,
            0,
            8500,
        },
    };
    return p;
  };

  auto make_rebel = [](domain::EntityId id, domain::CombatantRole role, float x_cm) {
    domain::PlayerSnapshot p{};
    p.entity_id                  = id;
    p.team_id                    = 2;
    p.sector_id                  = 1;
    p.faction                    = domain::FactionKind::Rebel;
    p.role                       = role;
    p.pose.position_cm           = domain::Vec3{x_cm, 0.0f, 0.0f};
    p.health                     = 100;
    p.max_health                 = 100;
    p.lifecycle                  = domain::CombatantLifecycle::Alive;
    p.suit_laser.thermal_goggles = domain::ThermalGoggleState::Active;
    p.biometric_weapons          = {
        domain::BiometricWeaponState{
            id * 100 + 1,
            domain::WeaponCategory::AntiGravityGrenade,
            10,
            domain::BiometricLockPhase::BiometricLocked,
            0,
            6000,
        },
    };
    return p;
  };

  auto ingest = [&](const domain::WorldSnapshot& snap) {
    const domain::SnapshotIngestResult res = session.IngestServerSnapshot(snap);
    sink->LogSnapshotIngested(snap, res);
    if (res == domain::SnapshotIngestResult::Accepted) {
      ++summary.ticks_ingested;
    } else {
      ++summary.stale_snapshots_ignored;
    }
  };

  auto submit = [&](const domain::RawPlayerInput& input, domain::Milliseconds t_ms) {
    const domain::CommandSubmissionResult res = session.SubmitPlayerInput(input, t_ms);
    sink->LogCommandSubmission(res);
    if (res.status == domain::CommandDispatchStatus::Sent) {
      ++summary.commands_sent;
    }
  };

  domain::WorldSnapshot s1{};
  s1.server_tick                                     = 1;
  s1.server_time_ms                                  = 100;
  s1.global_gravity.region                           = domain::EnvironmentRegionKind::EarthCoreElevator;
  s1.global_gravity.mode                             = domain::GravityFieldMode::Normal;
  s1.match_objective.rebel_final_destination         = domain::EnvironmentRegionKind::Earth;
  s1.match_objective.active_objective_sector_id      = 1;
  s1.match_objective.rebel_advance_progress_permille = 620;
  s1.match_objective.coalition_assets_preserved      = 6;
  s1.players                                         = {
      make_rebel(20, domain::CombatantRole::Hacker, 100.0f),
      make_coalition(10, domain::CombatantRole::StandardInfantry, 250.0f),
      make_coalition(11, domain::CombatantRole::StandardInfantry, 600.0f),
      make_coalition(12, domain::CombatantRole::CoalitionSniper, 2000.0f),
  };

  sink->LogStageBanner("비대칭 3v3 Stage 1: 반란군(목표: 지구) 열화상 탐지 vs 연합군 HELIOS-9 위장천");
  ingest(s1);

  domain::RawPlayerInput locked_throw{};
  locked_throw.throw_anti_gravity_grenade_pressed = true;
  submit(locked_throw, 120);

  domain::WorldSnapshot s2                       = s1;
  s2.server_tick                                 = 2;
  s2.server_time_ms                              = 200;
  s2.players[3].suit_laser.charge_tier           = domain::LaserChargeTier::Full;
  s2.players[3].suit_laser.shroud_state          = domain::OpticalShroudState::Covered;
  s2.players[3].suit_laser.thermal_load_permille = 780;
  ingest(s2);
  if (const auto view = session.BuildRenderViewAt(200); view.has_value()) {
    sink->LogRenderView(view.value());
    ++summary.render_views_built;
  }

  sink->LogStageBanner("비대칭 3v3 Stage 2: 연합군 #10 DBNO 엎드린 생포 & 해커 분과 생체인증 탈취");
  domain::WorldSnapshot s3                           = s2;
  s3.server_tick                                     = 3;
  s3.server_time_ms                                  = 300;
  s3.players[1].lifecycle                            = domain::CombatantLifecycle::DownedDbno;
  s3.players[1].capture_status.bleedout_remaining_ms = 45000;
  ingest(s3);

  domain::RawPlayerInput capture_cmd{};
  capture_cmd.interaction_target_id           = 10;
  capture_cmd.begin_biometric_capture_pressed = true;
  submit(capture_cmd, 320);

  domain::WorldSnapshot s4                                  = s3;
  s4.server_tick                                            = 4;
  s4.server_time_ms                                         = 6300;
  s4.players[1].lifecycle                                   = domain::CombatantLifecycle::Captured;
  s4.players[1].capture_status.captor_hacker_id             = 20;
  s4.players[1].capture_status.extraction_stage             = domain::BiometricExtractionStage::Completed;
  s4.players[1].capture_status.extraction_progress_permille = 1000;
  s4.players[1].biometric_weapons[0].lock_phase             = domain::BiometricLockPhase::UnlockedForExtraction;
  s4.players[1].biometric_weapons[1].lock_phase             = domain::BiometricLockPhase::UnlockedForExtraction;
  s4.match_objective.coalition_assets_preserved             = 4;
  s4.match_objective.coalition_assets_extracted             = 2;
  ingest(s4);

  sink->LogStageBanner("비대칭 3v3 Stage 3: 연합군 #11 생포 직전 아군 사살(Denial Kill) -> 무기 벽돌화");
  domain::WorldSnapshot s5                      = s4;
  s5.server_tick                                = 5;
  s5.server_time_ms                             = 7000;
  s5.players[2].lifecycle                       = domain::CombatantLifecycle::Eliminated;
  s5.players[2].biometric_weapons[0].lock_phase = domain::BiometricLockPhase::Bricked;
  s5.players[2].biometric_weapons[1].lock_phase = domain::BiometricLockPhase::Bricked;
  s5.match_objective.coalition_assets_preserved = 2;
  s5.match_objective.coalition_assets_bricked   = 2;
  s5.match_objective.coalition_denial_kills     = 1;
  domain::DomainEvent denial_evt{};
  denial_evt.kind                = domain::DomainEventKind::FriendlyFireDenialKill;
  denial_evt.server_tick         = 5;
  denial_evt.entity_id           = 12;
  denial_evt.secondary_entity_id = 11;
  s5.server_events.push_back(denial_evt);
  ingest(s5);

  if (const auto view = session.BuildRenderViewAt(7000); view.has_value()) {
    sink->LogRenderView(view.value());
    ++summary.render_views_built;
  }

  summary.domain_events_logged = sink->GetEventCount();
  out_ << "\n=== 비대칭 시나리오 요약 ===\n"
       << "ticks_ingested=" << summary.ticks_ingested << " commands_sent=" << summary.commands_sent << " domain_events_logged=" << summary.domain_events_logged
       << " render_views_built=" << summary.render_views_built << '\n';
  return summary;
}

} // namespace hyperion::stub
