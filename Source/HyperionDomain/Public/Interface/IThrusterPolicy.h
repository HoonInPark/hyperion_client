#pragma once

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Locomotion/LocomotionModel.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API IThrusterPolicy {
 public:
  virtual ~IThrusterPolicy() = default;

  virtual auto CanThrust(ControlMode                  mode,
                         const ThrusterState&         thruster,
                         const AntiGravityRuleConfig& rule_cfg) const -> ThrusterUseCheck = 0;

  virtual auto CanReloadCartridge(const ThrusterState& thruster,
                                  bool                 has_pending_reload) const -> ThrusterReloadCheck = 0;

  virtual auto EvaluateHudAlert(const ThrusterState&        thruster,
                                const ThrusterPolicyConfig& cfg) const -> ThrusterHudAlert = 0;

  virtual auto EstimateRemainingBurnMs(const ThrusterState&        thruster,
                                       ThrusterManeuver            maneuver,
                                       float                       throttle_magnitude,
                                       const ThrusterPolicyConfig& cfg) const -> Milliseconds = 0;
};

} // namespace hyperion::domain
