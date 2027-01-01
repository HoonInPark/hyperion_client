#include <memory>
#include <vector>

#include "Session/ClientDomainSession.h"
#include "TestHarness.h"

using namespace hyperion::domain;

namespace {

class RecordingDispatcher final : public ICommandDispatcher {
 public:
  bool                       next_result = true;
  std::vector<PlayerCommand> commands;

  auto DispatchCommand(const PlayerCommand& command) -> bool override {
    if (!next_result) {
      return false;
    }
    commands.push_back(command);
    return true;
  }
};

class RecordingEventSink final : public IDomainEventSink {
 public:
  std::vector<DomainEvent> events;

  auto OnDomainEvent(const DomainEvent& event) -> void override {
    events.push_back(event);
  }

  auto CountKind(DomainEventKind kind) const -> std::size_t {
    std::size_t count = 0;
    for (const DomainEvent& evt : events) {
      if (evt.kind == kind) {
        ++count;
      }
    }
    return count;
  }
};

class OffsetPredictor final : public IMovementPredictor {
 public:
  auto PredictLocalPose(const LocalPredictionInput& input) const -> EntityPose override {
    EntityPose predicted = input.authoritative_pose;
    predicted.position_cm.x += 125.0f;
    return predicted;
  }
};

auto MakePlayer(EntityId id, TeamId team, Vec3 pos_cm) -> PlayerSnapshot {
  PlayerSnapshot player{};
  player.entity_id                            = id;
  player.team_id                              = team;
  player.sector_id                            = 1;
  player.pose.position_cm                     = pos_cm;
  player.health                               = 100;
  player.max_health                           = 100;
  player.lifecycle                            = CombatantLifecycle::Alive;
  player.thruster.continuous_fuel_units       = 5000;
  player.thruster.max_fuel_units              = 10000;
  player.thruster.reserve_cartridges          = 2;
  player.thruster.max_reserve_cartridges      = 4;
  player.thruster.status                      = ThrusterStatus::Ready;
  player.grenade_inventory.remaining_grenades = 2;
  player.grenade_inventory.max_grenades       = 4;
  return player;
}

} // namespace

HYPERION_TEST(PreSnapshotRejectionAndDecoupledLocalLook) {
  auto                dispatcher = std::make_shared<RecordingDispatcher>();
  auto                sink       = std::make_shared<RecordingEventSink>();
  ClientDomainSession session(1, ClientSessionConfig{}, dispatcher, sink);

  session.SetLocalLookAngles(LookAngles{45.0f, -15.0f, 0.0f});
  session.SetLocalOrientation(Quat{0.0f, 0.0f, 2.0f, 2.0f});
  EXPECT_NEAR(session.GetLocalLookAngles().yaw_deg, 45.0f, 1e-4f);
  EXPECT_NEAR(session.GetLocalOrientation().w, 0.7071067f, 1e-4f);

  const CommandSubmissionResult res = session.SubmitPlayerInput(RawPlayerInput{}, 0);
  EXPECT_EQ(res.status, CommandDispatchStatus::NoAuthoritativeSnapshot);
  EXPECT_FALSE(session.BuildRenderView().has_value());
  EXPECT_EQ(dispatcher->commands.size(), 0ULL);
}

HYPERION_TEST(GravityTransitionsPendingProtectionAndEliminatedBlock) {
  auto                dispatcher = std::make_shared<RecordingDispatcher>();
  auto                sink       = std::make_shared<RecordingEventSink>();
  ClientSessionConfig cfg{};
  cfg.pending_command_timeout_ms = 500;
  ClientDomainSession session(1, cfg, dispatcher, sink);

  MatchConfig match_cfg{};
  match_cfg.tick_rate_hz                = 120;
  match_cfg.recommended_interp_delay_ms = 75;
  match_cfg.grenade_affects_owner       = false;
  session.ApplyMatchConfig(match_cfg);
  EXPECT_EQ(session.GetSessionConfig().tick_rate_hz, 120U);
  EXPECT_EQ(session.GetSessionConfig().interpolation_delay_ms, 75);
  EXPECT_FALSE(session.GetSessionConfig().anti_gravity_rules.affects_owner);

  WorldSnapshot snap1{};
  snap1.server_tick           = 1;
  snap1.server_time_ms        = 100;
  snap1.global_gravity.region = EnvironmentRegionKind::Starship;
  snap1.global_gravity.mode   = GravityFieldMode::Normal;
  snap1.global_gravity.cause  = GravityCause::StarshipGenerator;
  snap1.players.push_back(MakePlayer(1, 1, Vec3{0.0f, 0.0f, 0.0f}));
  EXPECT_EQ(session.IngestServerSnapshot(snap1), SnapshotIngestResult::Accepted);

  WorldSnapshot snap2                             = snap1;
  snap2.server_tick                               = 2;
  snap2.server_time_ms                            = 200;
  snap2.global_gravity.region                     = EnvironmentRegionKind::EarthCoreElevator;
  snap2.global_gravity.mode                       = GravityFieldMode::ZeroGravity;
  snap2.global_gravity.cause                      = GravityCause::EarthCoreElevatorTransit;
  snap2.players[0].thruster.continuous_fuel_units = 0;
  snap2.players[0].thruster.status                = ThrusterStatus::Depleted;
  EXPECT_EQ(session.IngestServerSnapshot(snap2), SnapshotIngestResult::Accepted);

  EXPECT_EQ(sink->CountKind(DomainEventKind::GravityModeChanged), 1ULL);
  EXPECT_EQ(sink->CountKind(DomainEventKind::ControlModeChanged), 1ULL);
  EXPECT_EQ(sink->CountKind(DomainEventKind::ThrusterStatusChanged), 1ULL);

  RawPlayerInput input{};
  input.move_forward                       = 1.0f;
  input.reload_thruster_pressed            = true;
  input.throw_anti_gravity_grenade_pressed = true;

  dispatcher->next_result                   = false;
  const CommandSubmissionResult failed_send = session.SubmitPlayerInput(input, 210);
  EXPECT_EQ(failed_send.status, CommandDispatchStatus::DispatchFailed);

  dispatcher->next_result                = true;
  const CommandSubmissionResult first_ok = session.SubmitPlayerInput(input, 220);
  EXPECT_EQ(first_ok.status, CommandDispatchStatus::Sent);
  EXPECT_TRUE(first_ok.dispatched_command.has_value());
  EXPECT_EQ(first_ok.dispatched_command->expected_control_mode, ControlMode::ZeroGThruster);
  EXPECT_EQ(first_ok.dispatched_command->movement.capability, LocomotionCapability::ZeroGDriftOnly);
  EXPECT_TRUE(first_ok.dispatched_command->reload_thruster_requested);
  EXPECT_TRUE(first_ok.dispatched_command->throw_anti_gravity_grenade_requested);

  const CommandSubmissionResult dup_send = session.SubmitPlayerInput(input, 230);
  EXPECT_EQ(dup_send.status, CommandDispatchStatus::Sent);
  EXPECT_FALSE(dup_send.dispatched_command->reload_thruster_requested);
  EXPECT_FALSE(dup_send.dispatched_command->throw_anti_gravity_grenade_requested);
  EXPECT_EQ(dup_send.blocked_reload_reason.value(), ThrusterReloadCheck::RequestPending);
  EXPECT_EQ(dup_send.blocked_grenade_reason.value(), GrenadeThrowCheck::RequestPending);

  WorldSnapshot snap3  = snap2;
  snap3.server_tick    = 3;
  snap3.server_time_ms = 300;
  snap3.command_acks.push_back(CommandAck{
      first_ok.dispatched_command->sequence,
      DiscreteActionKind::ReloadThrusterCartridge,
      CommandRejectionReason::None,
  });
  snap3.command_acks.push_back(CommandAck{
      first_ok.dispatched_command->sequence,
      DiscreteActionKind::ThrowAntiGravityGrenade,
      CommandRejectionReason::OnCooldown,
  });
  snap3.players[0].lifecycle = CombatantLifecycle::Eliminated;
  EXPECT_EQ(session.IngestServerSnapshot(snap3), SnapshotIngestResult::Accepted);
  EXPECT_EQ(sink->CountKind(DomainEventKind::CommandAcknowledged), 1ULL);
  EXPECT_EQ(sink->CountKind(DomainEventKind::CommandRejected), 1ULL);

  const CommandSubmissionResult dead_send = session.SubmitPlayerInput(input, 310);
  EXPECT_EQ(dead_send.status, CommandDispatchStatus::ActorEliminated);

  const std::size_t events_before_stale = sink->events.size();
  EXPECT_EQ(session.IngestServerSnapshot(snap2), SnapshotIngestResult::IgnoredStale);
  EXPECT_EQ(sink->events.size(), events_before_stale);

  session.SetConnectionState(SessionConnectionState::Disconnected);
  EXPECT_EQ(session.GetLatestAuthoritativeTick(), kInvalidServerTick);
  EXPECT_FALSE(session.BuildRenderView().has_value());
}

HYPERION_TEST(AntiGravityVolumeCoverFlushInterpolationAndCustomPredictor) {
  auto                dispatcher = std::make_shared<RecordingDispatcher>();
  auto                sink       = std::make_shared<RecordingEventSink>();
  auto                predictor  = std::make_shared<OffsetPredictor>();
  ClientSessionConfig cfg{};
  cfg.interpolation_delay_ms = 50;
  ClientDomainSession session(
      1,
      cfg,
      dispatcher,
      sink,
      nullptr,
      nullptr,
      nullptr,
      nullptr,
      predictor);

  WorldSnapshot snap1{};
  snap1.server_tick                             = 10;
  snap1.server_time_ms                          = 1000;
  snap1.global_gravity.mode                     = GravityFieldMode::Normal;
  snap1.global_gravity.acceleration_cm_per_sec2 = Vec3{0.0f, 0.0f, -981.0f};
  snap1.global_gravity.gravity_mg               = kEarthStandardGravityMg;

  PlayerSnapshot local1                 = MakePlayer(1, 1, Vec3{0.0f, 0.0f, 0.0f});
  local1.pose.orientation               = Quat{0.0f, 0.0f, 0.0f, 1.0f};
  local1.thruster.continuous_fuel_units = 8000;

  PlayerSnapshot enemy1 = MakePlayer(2, 2, Vec3{1000.0f, 0.0f, 0.0f});
  enemy1.cover_state    = CoverState::InCover;
  snap1.players         = {local1, enemy1};

  InFlightGrenadeState grenade1{};
  grenade1.grenade_id        = 300;
  grenade1.owner_entity_id   = 1;
  grenade1.sector_id         = 1;
  grenade1.position_cm       = Vec3{200.0f, 0.0f, 100.0f};
  grenade1.fuse_remaining_ms = 1000;
  snap1.in_flight_grenades.push_back(grenade1);

  AntiGravityVolumeState vol1{};
  vol1.volume_id             = 500;
  vol1.owner_entity_id       = 1;
  vol1.owner_team_id         = 1;
  vol1.sector_id             = 1;
  vol1.center_cm             = Vec3{1000.0f, 0.0f, 0.0f};
  vol1.radius_cm             = 500;
  vol1.lift_gravity_mg       = kDefaultAntiGravityMg;
  vol1.remaining_duration_ms = 2000;
  vol1.phase                 = AntiGravityVolumePhase::Active;
  snap1.anti_gravity_volumes.push_back(vol1);

  EXPECT_EQ(session.IngestServerSnapshot(snap1), SnapshotIngestResult::Accepted);
  EXPECT_EQ(sink->CountKind(DomainEventKind::AntiGravityVolumeSpawned), 1ULL);
  EXPECT_EQ(sink->CountKind(DomainEventKind::EntityCoverFlushed), 1ULL);

  WorldSnapshot snap2                                 = snap1;
  snap2.server_tick                                   = 11;
  snap2.server_time_ms                                = 1100;
  snap2.players[0].pose.position_cm                   = Vec3{400.0f, 0.0f, 0.0f};
  snap2.players[0].pose.orientation                   = Quat{0.0f, 0.0f, 0.0f, -1.0f};
  snap2.players[0].thruster.continuous_fuel_units     = 6000;
  snap2.players[1].pose.position_cm                   = Vec3{1000.0f, 0.0f, 200.0f};
  snap2.in_flight_grenades[0].position_cm             = Vec3{600.0f, 0.0f, 120.0f};
  snap2.in_flight_grenades[0].fuse_remaining_ms       = 900;
  snap2.anti_gravity_volumes[0].center_cm             = Vec3{1200.0f, 0.0f, 0.0f};
  snap2.anti_gravity_volumes[0].remaining_duration_ms = 1900;
  EXPECT_EQ(session.IngestServerSnapshot(snap2), SnapshotIngestResult::Accepted);

  const auto view = session.BuildRenderViewAt(1050);
  EXPECT_TRUE(view.has_value());
  EXPECT_NEAR(view->interpolation_alpha, 0.5f, 1e-4f);
  EXPECT_TRUE(view->local_player.has_value());
  EXPECT_NEAR(view->local_player->pose.position_cm.x, 325.0f, 1e-3f);
  EXPECT_NEAR(std::fabs(view->local_player->pose.orientation.w), 1.0f, 1e-4f);
  EXPECT_EQ(view->local_player->thruster.continuous_fuel_units, 7000);
  EXPECT_NEAR(view->players[1].pose.position_cm.z, 100.0f, 1e-3f);
  EXPECT_EQ(view->players[1].cover_state, CoverState::FlushedByAntiGravity);
  EXPECT_NEAR(view->in_flight_grenades[0].position_cm.x, 400.0f, 1e-3f);
  EXPECT_EQ(view->in_flight_grenades[0].fuse_remaining_ms, 950);
  EXPECT_NEAR(view->anti_gravity_volumes[0].center_cm.x, 1100.0f, 1e-3f);
  EXPECT_EQ(view->anti_gravity_volumes[0].remaining_duration_ms, 1950);

  WorldSnapshot snap3  = snap2;
  snap3.server_tick    = 12;
  snap3.server_time_ms = 1200;
  snap3.anti_gravity_volumes.clear();
  EXPECT_EQ(session.IngestServerSnapshot(snap3), SnapshotIngestResult::Accepted);
  EXPECT_EQ(sink->CountKind(DomainEventKind::AntiGravityVolumeExpired), 1ULL);
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
