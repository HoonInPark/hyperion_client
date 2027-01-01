#include "Capture/StandardCapturePolicy.h"
#include "Faction/StandardFactionCombatPolicy.h"
#include "TestHarness.h"

using namespace hyperion::domain;

namespace {

auto MakeCoalitionSoldier(EntityId id, CombatantLifecycle life) -> PlayerSnapshot {
  PlayerSnapshot p{};
  p.entity_id = id;
  p.team_id = 1;
  p.faction = FactionKind::Coalition;
  p.role = CombatantRole::StandardInfantry;
  p.lifecycle = life;
  p.biometric_weapons = {
      BiometricWeaponState{101, WeaponCategory::AntiGravityGrenade, id,
                           BiometricLockPhase::BiometricLocked, 0, 6000},
      BiometricWeaponState{102, WeaponCategory::HeliosLaserSniper, id,
                           BiometricLockPhase::BiometricLocked, 0, 8500},
  };
  return p;
}

auto MakeRebel(EntityId id, CombatantRole role) -> PlayerSnapshot {
  PlayerSnapshot p{};
  p.entity_id = id;
  p.team_id = 2;
  p.faction = FactionKind::Rebel;
  p.role = role;
  p.lifecycle = CombatantLifecycle::Alive;
  return p;
}

}  // namespace

HYPERION_TEST(BiometricWeaponLockAndFriendlyFireDenialKillRules) {
  StandardFactionCombatPolicy policy;

  const BiometricWeaponState conventional{1, WeaponCategory::ConventionalRifle, 0,
                                          BiometricLockPhase::None, 0, 0};
  EXPECT_EQ(policy.CanEquipOrUseWeapon(FactionKind::Rebel, 20, CombatantLifecycle::Alive, conventional),
            WeaponUseCheck::Allowed);

  BiometricWeaponState locked_helios{2, WeaponCategory::HeliosLaserSniper, 10,
                                     BiometricLockPhase::BiometricLocked, 0, 8500};
  EXPECT_EQ(policy.CanEquipOrUseWeapon(FactionKind::Coalition, 10, CombatantLifecycle::Alive, locked_helios),
            WeaponUseCheck::Allowed);
  EXPECT_EQ(policy.CanEquipOrUseWeapon(FactionKind::Rebel, 20, CombatantLifecycle::Alive, locked_helios),
            WeaponUseCheck::BiometricLockedDenied);
  EXPECT_EQ(policy.CanEquipOrUseWeapon(FactionKind::Coalition, 10, CombatantLifecycle::DownedDbno, locked_helios),
            WeaponUseCheck::ActorNotAlive);

  locked_helios.lock_phase = BiometricLockPhase::UnlockedForExtraction;
  EXPECT_EQ(policy.CanEquipOrUseWeapon(FactionKind::Rebel, 20, CombatantLifecycle::Alive, locked_helios),
            WeaponUseCheck::Allowed);

  locked_helios.lock_phase = BiometricLockPhase::Bricked;
  EXPECT_EQ(policy.CanEquipOrUseWeapon(FactionKind::Rebel, 20, CombatantLifecycle::Alive, locked_helios),
            WeaponUseCheck::WeaponBricked);
  EXPECT_EQ(policy.CanEquipOrUseWeapon(FactionKind::Coalition, 10, CombatantLifecycle::Alive, locked_helios),
            WeaponUseCheck::WeaponBricked);

  EXPECT_EQ(policy.EvaluateFriendlyFireRule(FactionKind::Coalition, FactionKind::Rebel,
                                            CombatantLifecycle::Alive),
            FriendlyFireCheck::AllowedEnemyTarget);
  EXPECT_EQ(policy.EvaluateFriendlyFireRule(FactionKind::Coalition, FactionKind::Coalition,
                                            CombatantLifecycle::Alive),
            FriendlyFireCheck::BlockedFriendlyFire);
  EXPECT_EQ(policy.EvaluateFriendlyFireRule(FactionKind::Coalition, FactionKind::Coalition,
                                            CombatantLifecycle::DownedDbno),
            FriendlyFireCheck::AllowedDenialKill);
  EXPECT_EQ(policy.EvaluateFriendlyFireRule(FactionKind::Coalition, FactionKind::Coalition,
                                            CombatantLifecycle::Captured),
            FriendlyFireCheck::AllowedDenialKill);
}

HYPERION_TEST(HackerCaptureAndAllyRescueValidationAndStages) {
  StandardCapturePolicy policy;
  CaptureRuleConfig cfg{};

  const PlayerSnapshot hacker = MakeRebel(20, CombatantRole::Hacker);
  const PlayerSnapshot rebel_grunt = MakeRebel(21, CombatantRole::StandardInfantry);
  const PlayerSnapshot coalition_ally = MakeCoalitionSoldier(12, CombatantLifecycle::Alive);

  PlayerSnapshot target_alive = MakeCoalitionSoldier(10, CombatantLifecycle::Alive);
  PlayerSnapshot target_dbno = MakeCoalitionSoldier(10, CombatantLifecycle::DownedDbno);
  PlayerSnapshot target_dead = MakeCoalitionSoldier(10, CombatantLifecycle::Eliminated);
  target_dead.biometric_weapons[0].lock_phase = BiometricLockPhase::Bricked;
  target_dead.biometric_weapons[1].lock_phase = BiometricLockPhase::Bricked;

  EXPECT_EQ(policy.CanBeginBiometricCapture(rebel_grunt, target_dbno, 150, false, cfg),
            CaptureActionCheck::NotHackerRole);
  EXPECT_EQ(policy.CanBeginBiometricCapture(hacker, target_alive, 150, false, cfg),
            CaptureActionCheck::TargetNotCapturable);
  EXPECT_EQ(policy.CanBeginBiometricCapture(hacker, target_dead, 150, false, cfg),
            CaptureActionCheck::TargetAlreadyEliminated);
  EXPECT_EQ(policy.CanBeginBiometricCapture(hacker, target_dbno, 250, false, cfg),
            CaptureActionCheck::OutOfRange);
  EXPECT_EQ(policy.CanBeginBiometricCapture(hacker, target_dbno, 150, true, cfg),
            CaptureActionCheck::RequestPending);
  EXPECT_EQ(policy.CanBeginBiometricCapture(hacker, target_dbno, 150, false, cfg),
            CaptureActionCheck::Allowed);

  target_dbno.capture_status.captor_hacker_id = 99;
  EXPECT_EQ(policy.CanBeginBiometricCapture(hacker, target_dbno, 150, false, cfg),
            CaptureActionCheck::AlreadyCapturedByOther);

  target_dbno.capture_status.captor_hacker_id = kInvalidEntityId;
  target_dbno.biometric_weapons[0].lock_phase = BiometricLockPhase::Bricked;
  target_dbno.biometric_weapons[1].lock_phase = BiometricLockPhase::Bricked;
  EXPECT_EQ(policy.CanBeginBiometricCapture(hacker, target_dbno, 150, false, cfg),
            CaptureActionCheck::NoBiometricWeaponAvailable);

  EXPECT_EQ(policy.CanBeginAllyRescue(hacker, target_dbno, 150, false, cfg),
            RescueActionCheck::NotSameFaction);
  EXPECT_EQ(policy.CanBeginAllyRescue(coalition_ally, target_alive, 150, false, cfg),
            RescueActionCheck::TargetNotRescuable);
  EXPECT_EQ(policy.CanBeginAllyRescue(coalition_ally, target_dbno, 300, false, cfg),
            RescueActionCheck::OutOfRange);
  EXPECT_EQ(policy.CanBeginAllyRescue(coalition_ally, target_dbno, 150, false, cfg),
            RescueActionCheck::Allowed);

  EXPECT_EQ(policy.ClassifyExtractionStage(0, CombatantLifecycle::Captured),
            BiometricExtractionStage::Idle);
  EXPECT_EQ(policy.ClassifyExtractionStage(200, CombatantLifecycle::Captured),
            BiometricExtractionStage::PulseSync);
  EXPECT_EQ(policy.ClassifyExtractionStage(500, CombatantLifecycle::Captured),
            BiometricExtractionStage::IrisScan);
  EXPECT_EQ(policy.ClassifyExtractionStage(800, CombatantLifecycle::Captured),
            BiometricExtractionStage::NeuralClone);
  EXPECT_EQ(policy.ClassifyExtractionStage(1000, CombatantLifecycle::Captured),
            BiometricExtractionStage::Completed);
  EXPECT_EQ(policy.ClassifyExtractionStage(800, CombatantLifecycle::Eliminated),
            BiometricExtractionStage::AbortedBricked);
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
