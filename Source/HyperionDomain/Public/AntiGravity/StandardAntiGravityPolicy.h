#pragma once

#include "Core/DomainExport.h"
#include "Interface/IAntiGravityPolicy.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API StandardAntiGravityPolicy final : public IAntiGravityPolicy {
 public:
  auto DoesVolumeAffectEntity(const AntiGravityVolumeState& volume,
                              EntityId                      target_entity_id,
                              TeamId                        target_team_id,
                              const AntiGravityRuleConfig&  rule_cfg) const -> bool override;

  auto EvaluateCoverState(const AntiGravityTargetContext&            target,
                          const std::vector<AntiGravityVolumeState>& volumes,
                          const AntiGravityRuleConfig&               rule_cfg) const -> CoverState override;

  auto CanThrowGrenade(const AntiGravityGrenadeInventory& inventory,
                       bool                               has_pending_throw) const -> GrenadeThrowCheck override;
};

} // namespace hyperion::domain
