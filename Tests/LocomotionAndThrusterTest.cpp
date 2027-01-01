#include <cmath>

#include "Core/Math.h"
#include "Locomotion/StandardLocomotionModePolicy.h"
#include "TestHarness.h"
#include "Thruster/StandardThrusterPolicy.h"

using namespace hyperion::domain;

HYPERION_TEST(ControlModeResolutionMatchesGravityState) {
  StandardLocomotionModePolicy locomotion;

  EffectiveGravity normal{};
  normal.mode          = GravityFieldMode::Normal;
  normal.primary_cause = GravityCause::PlanetaryDefault;
  EXPECT_EQ(locomotion.ResolveControlMode(normal, GroundContactState::OnSurface),
            ControlMode::Grounded);

  EffectiveGravity warning{};
  warning.mode          = GravityFieldMode::TransitioningToZeroG;
  warning.primary_cause = GravityCause::StarshipGeneratorOffline;
  EXPECT_EQ(locomotion.ResolveControlMode(warning, GroundContactState::OnSurface),
            ControlMode::Grounded);

  EffectiveGravity zero_g{};
  zero_g.mode          = GravityFieldMode::ZeroGravity;
  zero_g.primary_cause = GravityCause::PlanetaryZeroGTransit;
  EXPECT_EQ(locomotion.ResolveControlMode(zero_g, GroundContactState::Floating),
            ControlMode::ZeroGThruster);

  EffectiveGravity anti_g{};
  anti_g.mode          = GravityFieldMode::Inverted;
  anti_g.primary_cause = GravityCause::AntiGravityVolume;
  EXPECT_EQ(locomotion.ResolveControlMode(anti_g, GroundContactState::Floating),
            ControlMode::AntiGravitySuspended);
}

HYPERION_TEST(InputSanitizationAndNormalizationAcrossModes) {
  StandardLocomotionModePolicy locomotion;
  StandardThrusterPolicy       thruster_policy;
  AntiGravityRuleConfig        rule_cfg{};

  RawPlayerInput raw{};
  raw.move_forward         = 2.0f;
  raw.move_strafe          = 2.0f;
  raw.thrust_vertical      = 2.0f;
  raw.roll_axis            = -5.0f;
  raw.jump_pressed         = true;
  raw.crouch_cover_pressed = true;
  raw.sprint_pressed       = true;
  raw.stabilize_pressed    = true;

  ThrusterState active_thruster{};
  active_thruster.continuous_fuel_units = 5000;
  active_thruster.max_fuel_units        = 10000;
  active_thruster.reserve_cartridges    = 2;
  active_thruster.status                = ThrusterStatus::Ready;

  const SanitizedMovementInput grounded = locomotion.SanitizeMovementInput(
      ControlMode::Grounded,
      raw,
      active_thruster,
      thruster_policy,
      rule_cfg);
  EXPECT_EQ(grounded.capability, LocomotionCapability::FullGrounded);
  EXPECT_NEAR(grounded.ground_forward, 0.7071067f, 1e-4f);
  EXPECT_NEAR(grounded.ground_strafe, 0.7071067f, 1e-4f);
  EXPECT_TRUE(grounded.jump_requested);
  EXPECT_TRUE(grounded.crouch_cover_requested);
  EXPECT_TRUE(grounded.sprint_requested);
  EXPECT_NEAR(Length(grounded.thrust_vector), 0.0f, 1e-5f);
  EXPECT_FALSE(grounded.stabilize_requested);

  const SanitizedMovementInput zero_g = locomotion.SanitizeMovementInput(
      ControlMode::ZeroGThruster,
      raw,
      active_thruster,
      thruster_policy,
      rule_cfg);
  EXPECT_EQ(zero_g.capability, LocomotionCapability::ZeroGThrusterActive);
  EXPECT_NEAR(Length(zero_g.thrust_vector), 1.0f, 1e-4f);
  EXPECT_NEAR(zero_g.roll_axis, -1.0f, 1e-4f);
  EXPECT_TRUE(zero_g.stabilize_requested);
  EXPECT_FALSE(zero_g.jump_requested);
  EXPECT_NEAR(zero_g.ground_forward, 0.0f, 1e-5f);

  ThrusterState depleted             = active_thruster;
  depleted.continuous_fuel_units     = 0;
  depleted.status                    = ThrusterStatus::Depleted;
  const SanitizedMovementInput drift = locomotion.SanitizeMovementInput(
      ControlMode::ZeroGThruster,
      raw,
      depleted,
      thruster_policy,
      rule_cfg);
  EXPECT_EQ(drift.capability, LocomotionCapability::ZeroGDriftOnly);
  EXPECT_NEAR(Length(drift.thrust_vector), 0.0f, 1e-5f);
  EXPECT_FALSE(drift.stabilize_requested);

  const SanitizedMovementInput suspended_locked = locomotion.SanitizeMovementInput(
      ControlMode::AntiGravitySuspended,
      raw,
      active_thruster,
      thruster_policy,
      rule_cfg);
  EXPECT_EQ(suspended_locked.capability, LocomotionCapability::SuspendedNoMovement);
  EXPECT_NEAR(Length(suspended_locked.thrust_vector), 0.0f, 1e-5f);

  rule_cfg.allow_thruster_escape_in_anti_gravity = true;
  const SanitizedMovementInput suspended_escape  = locomotion.SanitizeMovementInput(
      ControlMode::AntiGravitySuspended,
      raw,
      active_thruster,
      thruster_policy,
      rule_cfg);
  EXPECT_EQ(suspended_escape.capability, LocomotionCapability::SuspendedThrusterEscape);
  EXPECT_NEAR(Length(suspended_escape.thrust_vector), 1.0f, 1e-4f);
}

HYPERION_TEST(ThrusterReloadAlertsAndBurnEstimate) {
  StandardThrusterPolicy policy;
  ThrusterPolicyConfig   cfg{};
  cfg.low_fuel_ratio_permille = 250;
  cfg.translate_units_per_sec = 2000;
  cfg.boost_units_per_sec     = 5000;

  ThrusterState state{};
  state.continuous_fuel_units = 10000;
  state.max_fuel_units        = 10000;
  state.reserve_cartridges    = 2;
  state.status                = ThrusterStatus::Ready;
  EXPECT_EQ(policy.CanReloadCartridge(state, false), ThrusterReloadCheck::FuelAlreadyFull);
  EXPECT_EQ(policy.EvaluateHudAlert(state, cfg), ThrusterHudAlert::Nominal);
  EXPECT_EQ(policy.EstimateRemainingBurnMs(state, ThrusterManeuver::Translate, 0.5f, cfg), 10000);
  EXPECT_EQ(policy.EstimateRemainingBurnMs(state, ThrusterManeuver::Boost, 1.0f, cfg), 2000);

  state.continuous_fuel_units = 2000;
  EXPECT_EQ(policy.EvaluateHudAlert(state, cfg), ThrusterHudAlert::LowFuel);
  EXPECT_EQ(policy.CanReloadCartridge(state, true), ThrusterReloadCheck::RequestPending);
  EXPECT_EQ(policy.CanReloadCartridge(state, false), ThrusterReloadCheck::Allowed);

  state.status = ThrusterStatus::Reloading;
  EXPECT_EQ(policy.CanReloadCartridge(state, false), ThrusterReloadCheck::AlreadyReloading);
  EXPECT_EQ(policy.EvaluateHudAlert(state, cfg), ThrusterHudAlert::Reloading);

  state.continuous_fuel_units = 0;
  state.status                = ThrusterStatus::Depleted;
  EXPECT_EQ(policy.EvaluateHudAlert(state, cfg), ThrusterHudAlert::DepletedCartridgeAvailable);

  state.reserve_cartridges = 0;
  EXPECT_EQ(policy.CanReloadCartridge(state, false), ThrusterReloadCheck::NoCartridgesRemaining);
  EXPECT_EQ(policy.EvaluateHudAlert(state, cfg), ThrusterHudAlert::DepletedNoCartridges);
  EXPECT_EQ(policy.EstimateRemainingBurnMs(state, ThrusterManeuver::Translate, 1.0f, cfg), 0);
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
