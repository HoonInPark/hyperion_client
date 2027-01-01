#pragma once

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Faction/FactionModel.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API IFactionCombatPolicy {
 public:
  virtual ~IFactionCombatPolicy() = default;

  virtual auto CanEquipOrUseWeapon(FactionKind                 user_faction,
                                   EntityId                    user_id,
                                   CombatantLifecycle          user_lifecycle,
                                   const BiometricWeaponState& weapon) const -> WeaponUseCheck = 0;

  virtual auto EvaluateFriendlyFireRule(FactionKind        shooter_faction,
                                        FactionKind        target_faction,
                                        CombatantLifecycle target_lifecycle) const -> FriendlyFireCheck = 0;
};

} // namespace hyperion::domain
