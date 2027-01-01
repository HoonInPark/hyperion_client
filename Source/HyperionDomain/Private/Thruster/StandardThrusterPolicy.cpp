#include "Thruster/StandardThrusterPolicy.h"

#include "Core/Math.h"

namespace hyperion::domain {

namespace {

auto BurnRateForManeuver(ThrusterManeuver            maneuver,
                         const ThrusterPolicyConfig& cfg) -> std::int32_t {
  switch (maneuver) {
    case ThrusterManeuver::Translate:
      return cfg.translate_units_per_sec;
    case ThrusterManeuver::Boost:
      return cfg.boost_units_per_sec;
    case ThrusterManeuver::Brake:
      return cfg.brake_units_per_sec;
    case ThrusterManeuver::Stabilize:
      return cfg.stabilize_units_per_sec;
  }
  return cfg.translate_units_per_sec;
}

} // namespace

auto StandardThrusterPolicy::CanThrust(ControlMode                  mode,
                                       const ThrusterState&         thruster,
                                       const AntiGravityRuleConfig& rule_cfg) const -> ThrusterUseCheck {
  const bool mode_allowed = (mode == ControlMode::ZeroGThruster) || (mode == ControlMode::AntiGravitySuspended && rule_cfg.allow_thruster_escape_in_anti_gravity);
  if (!mode_allowed) {
    return ThrusterUseCheck::NotInZeroG;
  }

  if (thruster.status == ThrusterStatus::Reloading) {
    return ThrusterUseCheck::ReloadingCartridge;
  }

  if (thruster.status == ThrusterStatus::InactiveInGravity) {
    return ThrusterUseCheck::Disabled;
  }

  if (thruster.continuous_fuel_units <= 0 || thruster.status == ThrusterStatus::Depleted) {
    return ThrusterUseCheck::NoFuel;
  }

  return ThrusterUseCheck::Allowed;
}

auto StandardThrusterPolicy::CanReloadCartridge(const ThrusterState& thruster,
                                                bool                 has_pending_reload) const -> ThrusterReloadCheck {
  if (has_pending_reload) {
    return ThrusterReloadCheck::RequestPending;
  }

  if (thruster.status == ThrusterStatus::Reloading) {
    return ThrusterReloadCheck::AlreadyReloading;
  }

  if (thruster.reserve_cartridges <= 0) {
    return ThrusterReloadCheck::NoCartridgesRemaining;
  }

  if (thruster.max_fuel_units <= 0 || thruster.continuous_fuel_units >= thruster.max_fuel_units) {
    return ThrusterReloadCheck::FuelAlreadyFull;
  }

  return ThrusterReloadCheck::Allowed;
}

auto StandardThrusterPolicy::EvaluateHudAlert(const ThrusterState&        thruster,
                                              const ThrusterPolicyConfig& cfg) const -> ThrusterHudAlert {
  if (thruster.status == ThrusterStatus::Reloading) {
    return ThrusterHudAlert::Reloading;
  }

  if (thruster.continuous_fuel_units <= 0) {
    if (thruster.reserve_cartridges > 0) {
      return ThrusterHudAlert::DepletedCartridgeAvailable;
    }
    return ThrusterHudAlert::DepletedNoCartridges;
  }

  if (thruster.max_fuel_units > 0) {
    const std::int64_t permille = (static_cast<std::int64_t>(thruster.continuous_fuel_units) * 1000) / thruster.max_fuel_units;
    if (permille <= cfg.low_fuel_ratio_permille) {
      return ThrusterHudAlert::LowFuel;
    }
  }

  return ThrusterHudAlert::Nominal;
}

auto StandardThrusterPolicy::EstimateRemainingBurnMs(const ThrusterState&        thruster,
                                                     ThrusterManeuver            maneuver,
                                                     float                       throttle_magnitude,
                                                     const ThrusterPolicyConfig& cfg) const -> Milliseconds {
  const float        throttle      = Clamp01(throttle_magnitude);
  const std::int32_t units_per_sec = BurnRateForManeuver(maneuver, cfg);
  if (thruster.continuous_fuel_units <= 0 || throttle <= 0.0f || units_per_sec <= 0) {
    return 0;
  }

  const float burn_rate         = static_cast<float>(units_per_sec) * throttle;
  const float remaining_seconds = static_cast<float>(thruster.continuous_fuel_units) / burn_rate;
  return static_cast<Milliseconds>(remaining_seconds * 1000.0f);
}

} // namespace hyperion::domain
