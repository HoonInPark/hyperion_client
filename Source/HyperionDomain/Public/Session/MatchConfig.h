#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"

namespace hyperion::domain {

struct HYPERIONDOMAIN_API MatchConfig {
  std::uint32_t tick_rate_hz                = 60;
  std::uint32_t snapshot_rate_hz            = 30;
  Milliseconds  recommended_interp_delay_ms = 100;
  Milliseconds  max_render_clock_drift_ms   = 150;
  Milliseconds  pending_command_timeout_ms  = 1500;
  std::uint32_t snapshot_buffer_capacity    = 64;

  bool         allow_thruster_escape_in_anti_gravity = false;
  bool         grenade_affects_owner                 = true;
  bool         grenade_affects_allies                = true;
  bool         grenade_affects_enemies               = true;
  bool         flush_cover_immediately_in_field      = true;
  std::int32_t flush_lift_height_threshold_cm        = 60;
  std::int32_t grenade_max_count                     = 4;
  Milliseconds grenade_cooldown_ms                   = 1000;
  Milliseconds grenade_fuse_duration_ms              = 1500;
  Milliseconds grenade_field_duration_ms             = 4000;
  std::int32_t grenade_field_radius_cm               = 350;
  MilliG       grenade_lift_gravity_mg               = kDefaultAntiGravityMg;

  std::int32_t thruster_max_fuel_units          = 10000;
  std::int32_t thruster_max_reserve_cartridges  = 4;
  std::int32_t thruster_low_fuel_ratio_permille = 250;
  Milliseconds thruster_reload_duration_ms      = 1500;
  std::int32_t thruster_translate_units_per_sec = 1000;
  std::int32_t thruster_boost_units_per_sec     = 2500;
  std::int32_t thruster_brake_units_per_sec     = 800;
  std::int32_t thruster_stabilize_units_per_sec = 500;

  Milliseconds max_rewind_ms          = 250;
  Milliseconds reject_above_rewind_ms = 500;
  Milliseconds future_tolerance_ms    = 50;
};

} // namespace hyperion::domain
