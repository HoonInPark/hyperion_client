#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"

namespace hyperion::domain {

enum class ControlMode : std::uint8_t {
  Grounded,
  ZeroGThruster,
  AntiGravitySuspended,
};

enum class GroundContactState : std::uint8_t {
  OnSurface,
  Airborne,
  Floating,
};

enum class ThrusterManeuver : std::uint8_t {
  Translate,
  Boost,
  Brake,
  Stabilize,
};

enum class LocomotionCapability : std::uint8_t {
  FullGrounded,
  ZeroGThrusterActive,
  ZeroGDriftOnly,
  SuspendedNoMovement,
  SuspendedThrusterEscape,
  EliminatedNoInput,
  DbnoProneCrawl,
  CapturedImmobilized,
};

struct HYPERIONDOMAIN_API RawPlayerInput {
  float            move_forward    = 0.0f;
  float            move_strafe     = 0.0f;
  float            thrust_vertical = 0.0f;
  float            roll_axis       = 0.0f;
  Vec3             aim_origin_cm{};
  Vec3             aim_direction{1.0f, 0.0f, 0.0f};
  ThrusterManeuver thruster_maneuver                  = ThrusterManeuver::Translate;
  Milliseconds     thruster_duration_ms               = 0;
  WeaponId         weapon_id                          = 1;
  bool             jump_pressed                       = false;
  bool             crouch_cover_pressed               = false;
  bool             sprint_pressed                     = false;
  bool             stabilize_pressed                  = false;
  bool             fire_pressed                       = false;
  bool             reload_weapon_pressed              = false;
  bool             reload_thruster_pressed            = false;
  bool             throw_anti_gravity_grenade_pressed = false;
  EntityId         interaction_target_id              = kInvalidEntityId;
  bool             begin_biometric_capture_pressed    = false;
  bool             begin_ally_rescue_pressed          = false;
  bool             laser_charge_held                  = false;
  bool             toggle_optical_shroud_pressed      = false;
  bool             toggle_thermal_goggles_pressed     = false;
};

struct HYPERIONDOMAIN_API SanitizedMovementInput {
  LocomotionCapability capability             = LocomotionCapability::FullGrounded;
  float                ground_forward         = 0.0f;
  float                ground_strafe          = 0.0f;
  bool                 jump_requested         = false;
  bool                 crouch_cover_requested = false;
  bool                 sprint_requested       = false;
  Vec3                 thrust_vector{};
  float                roll_axis           = 0.0f;
  bool                 stabilize_requested = false;
};

} // namespace hyperion::domain
