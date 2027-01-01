#include "Faction/StandardFactionCombatPolicy.h"
#include "LaserSniper/StandardLaserSniperPolicy.h"
#include "TestHarness.h"

using namespace hyperion::domain;

HYPERION_TEST(HeliosChargeTiersBatteryAndLockChecks) {
  StandardLaserSniperPolicy   laser;
  StandardFactionCombatPolicy faction;
  LaserSniperRuleConfig       cfg{};

  EXPECT_EQ(laser.EvaluateChargeTier(100, 1000, cfg), LaserChargeTier::Idle);
  EXPECT_EQ(laser.EvaluateChargeTier(250, 1000, cfg), LaserChargeTier::Tap);
  EXPECT_EQ(laser.EvaluateChargeTier(900, 1000, cfg), LaserChargeTier::Mid);
  EXPECT_EQ(laser.EvaluateChargeTier(1850, 1000, cfg), LaserChargeTier::Full);
  EXPECT_EQ(laser.EvaluateChargeTier(1850, 300, cfg), LaserChargeTier::Mid);
  EXPECT_EQ(laser.EvaluateChargeTier(1850, 140, cfg), LaserChargeTier::Tap);
  EXPECT_EQ(laser.EvaluateChargeTier(1850, 50, cfg), LaserChargeTier::Idle);

  PlayerSnapshot sniper{};
  sniper.entity_id         = 1;
  sniper.faction           = FactionKind::Coalition;
  sniper.lifecycle         = CombatantLifecycle::Alive;
  sniper.biometric_weapons = {
      BiometricWeaponState{50, WeaponCategory::HeliosLaserSniper, 1, BiometricLockPhase::BiometricLocked, 0, 8500},
  };
  sniper.suit_laser.suit_battery_permille = 500;
  EXPECT_EQ(laser.CanChargeLaser(sniper, cfg, faction), LaserChargeCheck::Allowed);

  sniper.suit_laser.suit_battery_permille = 50;
  EXPECT_EQ(laser.CanChargeLaser(sniper, cfg, faction),
            LaserChargeCheck::SuitBatteryTooLowForCharge);

  sniper.suit_laser.suit_battery_permille = 500;
  sniper.suit_laser.shroud_state          = OpticalShroudState::ForcedAutoVent;
  EXPECT_EQ(laser.CanChargeLaser(sniper, cfg, faction),
            LaserChargeCheck::ForcedAutoVentCooldown);
  EXPECT_EQ(laser.CanToggleShroud(sniper, false), ShroudToggleCheck::ForcedAutoVentLocked);

  sniper.suit_laser.shroud_state = OpticalShroudState::Uncovered;
  sniper.faction                 = FactionKind::Rebel;
  EXPECT_EQ(laser.CanChargeLaser(sniper, cfg, faction),
            LaserChargeCheck::WeaponBiometricLocked);

  sniper.biometric_weapons[0].lock_phase = BiometricLockPhase::Bricked;
  EXPECT_EQ(laser.CanChargeLaser(sniper, cfg, faction), LaserChargeCheck::WeaponBricked);
}

HYPERION_TEST(SuitGlowOpticalShroudAndRebelThermalCounter) {
  StandardLaserSniperPolicy laser;
  LaserSniperRuleConfig     cfg{};

  SuitLaserState suit{};
  suit.charge_tier           = LaserChargeTier::Idle;
  suit.shroud_state          = OpticalShroudState::Uncovered;
  suit.thermal_load_permille = 0;
  EXPECT_EQ(laser.EvaluateSuitGlow(suit), SuitGlowLevel::Dark);
  EXPECT_EQ(laser.EvaluateThermalSignature(suit, cfg), ThermalSignatureLevel::Ambient);

  suit.charge_tier = LaserChargeTier::Full;
  EXPECT_EQ(laser.EvaluateSuitGlow(suit), SuitGlowLevel::BlindingFullSuit);
  EXPECT_EQ(laser.EvaluateThermalSignature(suit, cfg), ThermalSignatureLevel::Warm);

  suit.shroud_state          = OpticalShroudState::Covered;
  suit.thermal_load_permille = 750;
  EXPECT_EQ(laser.EvaluateSuitGlow(suit), SuitGlowLevel::ShroudSuppressed);
  EXPECT_EQ(laser.EvaluateThermalSignature(suit, cfg),
            ThermalSignatureLevel::ThermalSpikeOverheated);

  const ThermalSignatureLevel spike = laser.EvaluateThermalSignature(suit, cfg);
  EXPECT_EQ(laser.EvaluateThermalDetectionForObserver(ThermalGoggleState::Inactive, spike, 1500, cfg),
            ThermalDetectionBand::Undetected);
  EXPECT_EQ(laser.EvaluateThermalDetectionForObserver(ThermalGoggleState::Active, spike, 2500, cfg),
            ThermalDetectionBand::ClearSilhouette);
  EXPECT_EQ(laser.EvaluateThermalDetectionForObserver(ThermalGoggleState::Active, spike, 4000, cfg),
            ThermalDetectionBand::BrightBeacon);
  EXPECT_EQ(laser.EvaluateThermalDetectionForObserver(ThermalGoggleState::Active, spike, 7000, cfg),
            ThermalDetectionBand::FaintResidual);
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
