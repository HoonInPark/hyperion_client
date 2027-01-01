#pragma once

#include <vector>

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API IAntiGravityPolicy {
 public:
  virtual ~IAntiGravityPolicy() = default;

  virtual auto DoesVolumeAffectEntity(const AntiGravityVolumeState& volume,
                                      EntityId                      target_entity_id,
                                      TeamId                        target_team_id,
                                      const AntiGravityRuleConfig&  rule_cfg) const -> bool = 0;

  virtual auto EvaluateCoverState(const AntiGravityTargetContext&            target,
                                  const std::vector<AntiGravityVolumeState>& volumes,
                                  const AntiGravityRuleConfig&               rule_cfg) const -> CoverState = 0;

  virtual auto CanThrowGrenade(const AntiGravityGrenadeInventory& inventory,
                               bool                               has_pending_throw) const -> GrenadeThrowCheck = 0;
};

} // namespace hyperion::domain
