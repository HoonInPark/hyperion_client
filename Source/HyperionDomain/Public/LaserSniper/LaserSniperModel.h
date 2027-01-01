#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"

namespace hyperion::domain {

enum class LaserChargeTier : std::uint8_t {
  Idle,
  Tap,
  Mid,
  Full,
};

enum class OpticalShroudState : std::uint8_t {
  Uncovered,
  Covered,
  ForcedAutoVent,
};

enum class SuitGlowLevel : std::uint8_t {
  Dark,
  DimConduit,
  BrightCore,
  BlindingFullSuit,
  ShroudSuppressed,
};

enum class ThermalSignatureLevel : std::uint8_t {
  Ambient,
  Warm,
  ThermalSpikeOverheated,
};

enum class ThermalDetectionBand : std::uint8_t {
  Undetected,
  ClearSilhouette,
  BrightBeacon,
  FaintResidual,
};

enum class ThermalGoggleState : std::uint8_t {
  Unavailable,
  Inactive,
  Active,
};

enum class LaserChargeCheck : std::uint8_t {
  Allowed,
  WeaponNotAvailable,
  WeaponBiometricLocked,
  WeaponBricked,
  SuitBatteryTooLowForCharge,
  ForcedAutoVentCooldown,
  ActorNotAlive,
  InvalidPosture,
};

enum class ShroudToggleCheck : std::uint8_t {
  Allowed,
  ForcedAutoVentLocked,
  ActorNotAlive,
  RequestPending,
};

struct HYPERIONDOMAIN_API SuitLaserState {
  std::int32_t       suit_battery_permille     = 1000;
  std::int32_t       max_suit_battery_permille = 1000;
  std::int32_t       thermal_load_permille     = 0;
  LaserChargeTier    charge_tier               = LaserChargeTier::Idle;
  Milliseconds       charge_elapsed_ms         = 0;
  OpticalShroudState shroud_state              = OpticalShroudState::Uncovered;
  Milliseconds       auto_vent_remaining_ms    = 0;
  ThermalGoggleState thermal_goggles           = ThermalGoggleState::Unavailable;
};

struct HYPERIONDOMAIN_API LaserSniperRuleConfig {
  Milliseconds tap_charge_ms                    = 250;
  Milliseconds mid_charge_ms                    = 900;
  Milliseconds full_charge_ms                   = 1850;
  std::int32_t tap_battery_cost_permille        = 80;
  std::int32_t mid_battery_cost_permille        = 240;
  std::int32_t full_battery_cost_permille       = 480;
  std::int32_t full_charge_min_battery_permille = 150;
  std::int32_t thermal_spike_threshold_permille = 500;
  std::int32_t auto_vent_threshold_permille     = 950;
  Milliseconds auto_vent_duration_ms            = 2500;
  std::int32_t thermal_clear_range_cm           = 2500;
  std::int32_t thermal_beacon_range_cm          = 5500;
};

} // namespace hyperion::domain
