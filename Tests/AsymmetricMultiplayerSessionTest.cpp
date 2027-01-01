#include <memory>
#include <vector>

#include "Session/ClientDomainSession.h"
#include "TestHarness.h"

using namespace hyperion::domain;

namespace {

class RecordingDispatcher final : public ICommandDispatcher {
 public:
  std::vector<PlayerCommand> commands;

  auto DispatchCommand(const PlayerCommand& command) -> bool override {
    commands.push_back(command);
    return true;
  }
};

class RecordingEventSink final : public IDomainEventSink {
 public:
  std::vector<DomainEvent> events;

  auto OnDomainEvent(const DomainEvent& event) -> void override { events.push_back(event); }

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

auto MakePlayer(EntityId      id,
                FactionKind   faction,
                CombatantRole role,
                float         x_cm) -> PlayerSnapshot {
  PlayerSnapshot p{};
  p.entity_id         = id;
  p.team_id           = (faction == FactionKind::Coalition) ? 1 : 2;
  p.sector_id         = 1;
  p.faction           = faction;
  p.role              = role;
  p.pose.position_cm  = Vec3{x_cm, 0.0f, 0.0f};
  p.lifecycle         = CombatantLifecycle::Alive;
  p.grenade_inventory = {2, 4, 0};
  return p;
}

} // namespace

HYPERION_TEST(DbnoProneCrawlAndCapturedImmobilizationSanitizeInputs) {
  auto                dispatcher = std::make_shared<RecordingDispatcher>();
  auto                sink       = std::make_shared<RecordingEventSink>();
  ClientDomainSession session(10, ClientSessionConfig{}, dispatcher, sink);

  WorldSnapshot snap{};
  snap.server_tick    = 1;
  snap.server_time_ms = 100;
  PlayerSnapshot p    = MakePlayer(10, FactionKind::Coalition, CombatantRole::StandardInfantry, 0.0f);
  p.lifecycle         = CombatantLifecycle::DownedDbno;
  snap.players.push_back(p);
  EXPECT_EQ(session.IngestServerSnapshot(snap), SnapshotIngestResult::Accepted);

  RawPlayerInput raw{};
  raw.move_forward                       = 1.0f;
  raw.jump_pressed                       = true;
  raw.fire_pressed                       = true;
  raw.throw_anti_gravity_grenade_pressed = true;
  const CommandSubmissionResult dbno_res = session.SubmitPlayerInput(raw, 110);
  EXPECT_EQ(dbno_res.status, CommandDispatchStatus::Sent);
  EXPECT_EQ(dbno_res.dispatched_command->movement.capability, LocomotionCapability::DbnoProneCrawl);
  EXPECT_NEAR(dbno_res.dispatched_command->movement.ground_forward, 0.25f, 1e-4f);
  EXPECT_FALSE(dbno_res.dispatched_command->fire_requested);
  EXPECT_FALSE(dbno_res.dispatched_command->throw_anti_gravity_grenade_requested);

  snap.server_tick          = 2;
  snap.server_time_ms       = 200;
  snap.players[0].lifecycle = CombatantLifecycle::Captured;
  EXPECT_EQ(session.IngestServerSnapshot(snap), SnapshotIngestResult::Accepted);
  EXPECT_EQ(sink->CountKind(DomainEventKind::CombatantCaptured), 1ULL);

  const CommandSubmissionResult captured_res = session.SubmitPlayerInput(raw, 210);
  EXPECT_EQ(captured_res.status, CommandDispatchStatus::Sent);
  EXPECT_EQ(captured_res.dispatched_command->movement.capability, LocomotionCapability::CapturedImmobilized);
  EXPECT_NEAR(captured_res.dispatched_command->movement.ground_forward, 0.0f, 1e-5f);
}

HYPERION_TEST(ThermalDetectionBiometricCaptureUnlockAndBrickedEvents) {
  auto                dispatcher = std::make_shared<RecordingDispatcher>();
  auto                sink       = std::make_shared<RecordingEventSink>();
  ClientDomainSession session(20, ClientSessionConfig{}, dispatcher, sink);

  WorldSnapshot s1{};
  s1.server_tick                             = 1;
  s1.server_time_ms                          = 100;
  s1.match_objective.rebel_final_destination = EnvironmentRegionKind::Earth;

  PlayerSnapshot hacker             = MakePlayer(20, FactionKind::Rebel, CombatantRole::Hacker, 0.0f);
  hacker.suit_laser.thermal_goggles = ThermalGoggleState::Active;
  hacker.biometric_weapons          = {
      BiometricWeaponState{500, WeaponCategory::AntiGravityGrenade, 10, BiometricLockPhase::BiometricLocked, 0, 6000},
  };

  PlayerSnapshot target    = MakePlayer(10, FactionKind::Coalition, CombatantRole::CoalitionSniper, 150.0f);
  target.biometric_weapons = {
      BiometricWeaponState{1001, WeaponCategory::AntiGravityGrenade, 10, BiometricLockPhase::BiometricLocked, 0, 6000},
      BiometricWeaponState{1002, WeaponCategory::HeliosLaserSniper, 10, BiometricLockPhase::BiometricLocked, 0, 8500},
  };
  s1.players = {hacker, target};
  EXPECT_EQ(session.IngestServerSnapshot(s1), SnapshotIngestResult::Accepted);

  RawPlayerInput locked_grenade{};
  locked_grenade.throw_anti_gravity_grenade_pressed = true;
  const CommandSubmissionResult denied              = session.SubmitPlayerInput(locked_grenade, 110);
  EXPECT_EQ(denied.status, CommandDispatchStatus::Sent);
  EXPECT_FALSE(denied.dispatched_command->throw_anti_gravity_grenade_requested);
  EXPECT_EQ(denied.blocked_weapon_use_reason.value(), WeaponUseCheck::BiometricLockedDenied);

  WorldSnapshot s2                               = s1;
  s2.server_tick                                 = 2;
  s2.server_time_ms                              = 200;
  s2.players[1].lifecycle                        = CombatantLifecycle::DownedDbno;
  s2.players[1].suit_laser.shroud_state          = OpticalShroudState::Covered;
  s2.players[1].suit_laser.charge_tier           = LaserChargeTier::Full;
  s2.players[1].suit_laser.thermal_load_permille = 800;
  EXPECT_EQ(session.IngestServerSnapshot(s2), SnapshotIngestResult::Accepted);
  EXPECT_EQ(sink->CountKind(DomainEventKind::CombatantDownedDbno), 1ULL);
  EXPECT_EQ(sink->CountKind(DomainEventKind::ThermalSpikeDetected), 1ULL);

  RawPlayerInput capture_req{};
  capture_req.interaction_target_id           = 10;
  capture_req.begin_biometric_capture_pressed = true;
  const CommandSubmissionResult cap_ok        = session.SubmitPlayerInput(capture_req, 210);
  EXPECT_TRUE(cap_ok.dispatched_command->begin_biometric_capture_requested);

  const CommandSubmissionResult cap_dup = session.SubmitPlayerInput(capture_req, 220);
  EXPECT_FALSE(cap_dup.dispatched_command->begin_biometric_capture_requested);
  EXPECT_EQ(cap_dup.blocked_capture_reason.value(), CaptureActionCheck::RequestPending);

  const auto view = session.BuildRenderViewAt(200);
  EXPECT_TRUE(view.has_value());
  EXPECT_EQ(view->match_objective.rebel_final_destination, EnvironmentRegionKind::Earth);
  EXPECT_EQ(view->players[1].suit_glow_level, SuitGlowLevel::ShroudSuppressed);
  EXPECT_EQ(view->players[1].thermal_signature, ThermalSignatureLevel::ThermalSpikeOverheated);
  EXPECT_EQ(view->players[1].thermal_detection_by_local_observer, ThermalDetectionBand::ClearSilhouette);

  WorldSnapshot s3                              = s2;
  s3.server_tick                                = 3;
  s3.server_time_ms                             = 6200;
  s3.players[1].biometric_weapons[0].lock_phase = BiometricLockPhase::UnlockedForExtraction;
  s3.players[1].biometric_weapons[1].lock_phase = BiometricLockPhase::Bricked;
  EXPECT_EQ(session.IngestServerSnapshot(s3), SnapshotIngestResult::Accepted);
  EXPECT_EQ(sink->CountKind(DomainEventKind::BiometricWeaponUnlocked), 1ULL);
  EXPECT_EQ(sink->CountKind(DomainEventKind::BiometricWeaponBricked), 1ULL);
}

auto main() -> int { return hyperion::test::RunAllTests(); }
