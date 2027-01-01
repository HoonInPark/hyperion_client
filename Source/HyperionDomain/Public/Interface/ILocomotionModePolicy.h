#pragma once

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Gravity/GravityModel.h"
#include "Interface/IThrusterPolicy.h"
#include "Locomotion/LocomotionModel.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API ILocomotionModePolicy {
 public:
  virtual ~ILocomotionModePolicy() = default;

  virtual auto ResolveControlMode(const EffectiveGravity& effective_gravity,
                                  GroundContactState      ground_contact) const -> ControlMode = 0;

  virtual auto SanitizeMovementInput(ControlMode                  mode,
                                     const RawPlayerInput&        raw_input,
                                     const ThrusterState&         thruster,
                                     const IThrusterPolicy&       thruster_policy,
                                     const AntiGravityRuleConfig& rule_cfg) const -> SanitizedMovementInput = 0;
};

} // namespace hyperion::domain
