#pragma once

#include "Core/DomainExport.h"
#include "Interface/IThrusterPolicy.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API StandardThrusterPolicy final : public IThrusterPolicy {
 public:
  auto CanThrust(ControlMode                  mode,
                 const ThrusterState&         thruster,
                 const AntiGravityRuleConfig& rule_cfg) const -> ThrusterUseCheck override;

  auto CanReloadCartridge(const ThrusterState& thruster,
                          bool                 has_pending_reload) const -> ThrusterReloadCheck override;

  auto EvaluateHudAlert(const ThrusterState&        thruster,
                        const ThrusterPolicyConfig& cfg) const -> ThrusterHudAlert override;

  auto EstimateRemainingBurnMs(const ThrusterState&        thruster,
                               ThrusterManeuver            maneuver,
                               float                       throttle_magnitude,
                               const ThrusterPolicyConfig& cfg) const -> Milliseconds override;
};

} // namespace hyperion::domain
