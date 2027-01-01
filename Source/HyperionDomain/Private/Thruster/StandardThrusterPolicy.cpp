#include "Thruster/StandardThrusterPolicy.h"

#include "Core/Math.h"

namespace hyperion::domain {

auto StandardThrusterPolicy::CanThrust(
    ControlMode mode,
    const ThrusterState& thruster,
    const AntiGravityRuleConfig& rule_cfg) const -> ThrusterUseCheck {
  const bool mode_allowed =
      (mode == ControlMode::ZeroGThruster) ||
      (mode == ControlMode::AntiGravitySuspended && rule_cfg.allow_thruster_escape_in_anti_gravity);
  if (!mode_allowed) {
    return ThrusterUseCheck::NotInZeroG;
  }

  if (thruster.status == ThrusterStatus::Reloading) {
    return ThrusterUseCheck::ReloadingCartridge;
  }

  if (thruster.status == ThrusterStatus::InactiveInGravity) {
    return ThrusterUseCheck::Disabled;
  }

  if (thruster.continuous_fuel <= 0.0f || thruster.status == ThrusterStatus::Depleted) {
    return ThrusterUseCheck::NoFuel;
  }

  return ThrusterUseCheck::Allowed;
}

auto StandardThrusterPolicy::CanReloadCartridge(
    const ThrusterState& thruster,
    bool has_pending_reload) const -> ThrusterReloadCheck {
  if (has_pending_reload) {
    return ThrusterReloadCheck::RequestPending;
  }

  if (thruster.status == ThrusterStatus::Reloading) {
    return ThrusterReloadCheck::AlreadyReloading;
  }

  if (thruster.reserve_cartridges == 0) {
    return ThrusterReloadCheck::NoCartridgesRemaining;
  }

  if (thruster.max_fuel <= 0.0f || thruster.continuous_fuel >= thruster.max_fuel) {
    return ThrusterReloadCheck::FuelAlreadyFull;
  }

  return ThrusterReloadCheck::Allowed;
}

auto StandardThrusterPolicy::EvaluateHudAlert(
    const ThrusterState& thruster,
    const ThrusterPolicyConfig& cfg) const -> ThrusterHudAlert {
  if (thruster.status == ThrusterStatus::Reloading) {
    return ThrusterHudAlert::Reloading;
  }

  if (thruster.continuous_fuel <= cfg.min_fuel_epsilon) {
    if (thruster.reserve_cartridges > 0) {
      return ThrusterHudAlert::DepletedCartridgeAvailable;
    }
    return ThrusterHudAlert::DepletedNoCartridges;
  }

  if (thruster.max_fuel > 0.0f) {
    const float ratio = thruster.continuous_fuel / thruster.max_fuel;
    if (ratio <= cfg.low_fuel_ratio_threshold) {
      return ThrusterHudAlert::LowFuel;
    }
  }

  return ThrusterHudAlert::Nominal;
}

auto StandardThrusterPolicy::EstimateRemainingBurnMs(
    const ThrusterState& thruster,
    float throttle_magnitude,
    const ThrusterPolicyConfig& cfg) const -> Milliseconds {
  const float throttle = Clamp01(throttle_magnitude);
  if (thruster.continuous_fuel <= 0.0f || throttle <= 0.0f || cfg.fuel_burn_per_second_full_throttle <= 0.0f) {
    return 0;
  }

  const float burn_rate = cfg.fuel_burn_per_second_full_throttle * throttle;
  const float remaining_seconds = thruster.continuous_fuel / burn_rate;
  return static_cast<Milliseconds>(remaining_seconds * 1000.0f);
}

}
