#include "Locomotion/StandardLocomotionModePolicy.h"

#include "Core/Math.h"

namespace hyperion::domain {

namespace {

auto BuildNormalizedThrustVector(const RawPlayerInput& raw_input) -> Vec3 {
  Vec3 thrust{
      Clamp(raw_input.move_forward, -1.0f, 1.0f),
      Clamp(raw_input.move_strafe, -1.0f, 1.0f),
      Clamp(raw_input.thrust_vertical, -1.0f, 1.0f),
  };
  if (LengthSquared(thrust) > 1.0f) {
    thrust = Normalized(thrust);
  }
  return thrust;
}

} // namespace

auto StandardLocomotionModePolicy::ResolveControlMode(const EffectiveGravity& effective_gravity,
                                                      GroundContactState      ground_contact) const -> ControlMode {
  (void)ground_contact;

  if (effective_gravity.primary_cause == GravityCause::AntiGravityVolume || effective_gravity.mode == GravityFieldMode::Inverted) {
    return ControlMode::AntiGravitySuspended;
  }

  if (effective_gravity.mode == GravityFieldMode::ZeroGravity) {
    return ControlMode::ZeroGThruster;
  }

  return ControlMode::Grounded;
}

auto StandardLocomotionModePolicy::SanitizeMovementInput(ControlMode                  mode,
                                                         const RawPlayerInput&        raw_input,
                                                         const ThrusterState&         thruster,
                                                         const IThrusterPolicy&       thruster_policy,
                                                         const AntiGravityRuleConfig& rule_cfg) const -> SanitizedMovementInput {
  SanitizedMovementInput sanitized{};

  if (mode == ControlMode::Grounded) {
    Vec3 planar{
        Clamp(raw_input.move_forward, -1.0f, 1.0f),
        Clamp(raw_input.move_strafe, -1.0f, 1.0f),
        0.0f,
    };
    if (LengthSquared(planar) > 1.0f) {
      planar = Normalized(planar);
    }
    sanitized.capability             = LocomotionCapability::FullGrounded;
    sanitized.ground_forward         = planar.x;
    sanitized.ground_strafe          = planar.y;
    sanitized.jump_requested         = raw_input.jump_pressed;
    sanitized.crouch_cover_requested = raw_input.crouch_cover_pressed;
    sanitized.sprint_requested       = raw_input.sprint_pressed;
    return sanitized;
  }

  if (mode == ControlMode::ZeroGThruster) {
    const ThrusterUseCheck use_check = thruster_policy.CanThrust(mode, thruster, rule_cfg);
    if (use_check != ThrusterUseCheck::Allowed) {
      sanitized.capability = LocomotionCapability::ZeroGDriftOnly;
      return sanitized;
    }

    sanitized.capability          = LocomotionCapability::ZeroGThrusterActive;
    sanitized.thrust_vector       = BuildNormalizedThrustVector(raw_input);
    sanitized.roll_axis           = Clamp(raw_input.roll_axis, -1.0f, 1.0f);
    sanitized.stabilize_requested = raw_input.stabilize_pressed;
    return sanitized;
  }

  if (rule_cfg.allow_thruster_escape_in_anti_gravity && thruster_policy.CanThrust(mode, thruster, rule_cfg) == ThrusterUseCheck::Allowed) {
    sanitized.capability          = LocomotionCapability::SuspendedThrusterEscape;
    sanitized.thrust_vector       = BuildNormalizedThrustVector(raw_input);
    sanitized.roll_axis           = Clamp(raw_input.roll_axis, -1.0f, 1.0f);
    sanitized.stabilize_requested = raw_input.stabilize_pressed;
    return sanitized;
  }

  sanitized.capability = LocomotionCapability::SuspendedNoMovement;
  return sanitized;
}

} // namespace hyperion::domain
