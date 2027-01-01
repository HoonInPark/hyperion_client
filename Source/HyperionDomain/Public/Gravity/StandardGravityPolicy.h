#pragma once

#include <memory>

#include "Core/DomainExport.h"
#include "Interface/IAntiGravityPolicy.h"
#include "Interface/IGravityPolicy.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API StandardGravityPolicy final : public IGravityPolicy {
 public:
  explicit StandardGravityPolicy(std::shared_ptr<IAntiGravityPolicy> anti_gravity_policy = nullptr);

  auto ResolveEffectiveGravity(const GlobalGravityState&                  global_gravity,
                               const std::vector<AntiGravityVolumeState>& volumes,
                               const GravityQueryContext&                 query,
                               const AntiGravityRuleConfig&               rule_cfg) const -> EffectiveGravity override;

 private:
  std::shared_ptr<IAntiGravityPolicy> anti_gravity_policy_;
};

} // namespace hyperion::domain
