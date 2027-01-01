#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"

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
  ActorEliminated,
};

enum class ThrusterReloadCheck : std::uint8_t {
  Allowed,
  NoCartridgesRemaining,
  FuelAlreadyFull,
  AlreadyReloading,
  RequestPending,
  ActorEliminated,
};

enum class ThrusterHudAlert : std::uint8_t {
  Nominal,
  LowFuel,
  DepletedCartridgeAvailable,
  DepletedNoCartridges,
  Reloading,
};

struct HYPERIONDOMAIN_API ThrusterState {
  std::int32_t   continuous_fuel_units  = 0;
  std::int32_t   max_fuel_units         = 10000;
  std::int32_t   reserve_cartridges     = 0;
  std::int32_t   max_reserve_cartridges = 4;
  ThrusterStatus status                 = ThrusterStatus::InactiveInGravity;
  Milliseconds   reload_remaining_ms    = 0;
};

struct HYPERIONDOMAIN_API ThrusterPolicyConfig {
  std::int32_t low_fuel_ratio_permille = 250;
  std::int32_t translate_units_per_sec = 1000;
  std::int32_t boost_units_per_sec     = 2500;
  std::int32_t brake_units_per_sec     = 800;
  std::int32_t stabilize_units_per_sec = 500;
  Milliseconds reload_duration_ms      = 1500;
};

} // namespace hyperion::domain
