#pragma once

#include "Core/DomainExport.h"
#include "Interface/IFactionCombatPolicy.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API StandardFactionCombatPolicy final : public IFactionCombatPolicy {
 public:
  auto CanEquipOrUseWeapon(FactionKind                 user_faction,
                           EntityId                    user_id,
                           CombatantLifecycle          user_lifecycle,
                           const BiometricWeaponState& weapon) const -> WeaponUseCheck override;

  auto EvaluateFriendlyFireRule(FactionKind        shooter_faction,
                                FactionKind        target_faction,
                                CombatantLifecycle target_lifecycle) const -> FriendlyFireCheck override;
};

} // namespace hyperion::domain
