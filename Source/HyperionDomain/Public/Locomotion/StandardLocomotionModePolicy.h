#pragma once

#include "Core/DomainExport.h"
#include "Interface/ILocomotionModePolicy.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API StandardLocomotionModePolicy final : public ILocomotionModePolicy {
 public:
  auto ResolveControlMode(const EffectiveGravity& effective_gravity,
                          GroundContactState      ground_contact) const -> ControlMode override;

  auto SanitizeMovementInput(ControlMode                  mode,
                             const RawPlayerInput&        raw_input,
                             const ThrusterState&         thruster,
                             const IThrusterPolicy&       thruster_policy,
                             const AntiGravityRuleConfig& rule_cfg) const -> SanitizedMovementInput override;
};

} // namespace hyperion::domain
