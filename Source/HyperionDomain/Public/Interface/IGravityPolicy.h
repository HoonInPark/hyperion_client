#pragma once

#include <vector>

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Gravity/GravityModel.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API IGravityPolicy {
 public:
  virtual ~IGravityPolicy() = default;

  virtual auto ResolveEffectiveGravity(const GlobalGravityState&                  global_gravity,
                                       const std::vector<AntiGravityVolumeState>& volumes,
                                       const GravityQueryContext&                 query,
                                       const AntiGravityRuleConfig&               rule_cfg) const -> EffectiveGravity = 0;
};

} // namespace hyperion::domain
