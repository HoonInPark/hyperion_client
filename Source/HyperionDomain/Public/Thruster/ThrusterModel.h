#pragma once

#include <cstdint>

#include "Core/DomainExport.h"

namespace hyperion::domain {

enum class ThrusterStatus : std::uint8_t {
  Ready,
  Thrusting,
  Depleted,
  Reloading,
  InactiveInGravity,
};

enum class ThrusterUseCheck : std::uint8_t {
  Allowed,
  NotInZeroG,
  NoFuel,
  ReloadingCartridge,
  Disabled,
};

enum class ThrusterReloadCheck : std::uint8_t {
  Allowed,
  NoCartridgesRemaining,
  FuelAlreadyFull,
  AlreadyReloading,
  RequestPending,
};

enum class ThrusterHudAlert : std::uint8_t {
  Nominal,
  LowFuel,
  DepletedCartridgeAvailable,
  DepletedNoCartridges,
  Reloading,
};

struct HYPERIONDOMAIN_API ThrusterState {
  float continuous_fuel = 0.0f;
  float max_fuel = 100.0f;
  std::uint32_t reserve_cartridges = 0;
  std::uint32_t max_reserve_cartridges = 3;
  ThrusterStatus status = ThrusterStatus::InactiveInGravity;
};

struct HYPERIONDOMAIN_API ThrusterPolicyConfig {
  float low_fuel_ratio_threshold = 0.25f;
  float fuel_burn_per_second_full_throttle = 15.0f;
  float min_fuel_epsilon = 0.001f;
};

}
