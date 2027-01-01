#include "Faction/StandardFactionCombatPolicy.h"

namespace hyperion::domain {

auto StandardFactionCombatPolicy::CanEquipOrUseWeapon(FactionKind                 user_faction,
                                                      EntityId                    user_id,
                                                      CombatantLifecycle          user_lifecycle,
                                                      const BiometricWeaponState& weapon) const -> WeaponUseCheck {
  if (user_lifecycle != CombatantLifecycle::Alive) {
    return WeaponUseCheck::ActorNotAlive;
  }

  const bool is_conventional = (weapon.category == WeaponCategory::ConventionalRifle) || (weapon.category == WeaponCategory::ConventionalExplosive);
  if (is_conventional) {
    return WeaponUseCheck::Allowed;
  }

  if (weapon.lock_phase == BiometricLockPhase::Bricked) {
    return WeaponUseCheck::WeaponBricked;
  }

  if (weapon.lock_phase == BiometricLockPhase::UnlockedForExtraction || weapon.lock_phase == BiometricLockPhase::None) {
    return WeaponUseCheck::Allowed;
  }

  if (user_faction == FactionKind::Coalition && (weapon.original_owner_id == kInvalidEntityId || weapon.original_owner_id == user_id)) {
    return WeaponUseCheck::Allowed;
  }

  return WeaponUseCheck::BiometricLockedDenied;
}

auto StandardFactionCombatPolicy::EvaluateFriendlyFireRule(FactionKind        shooter_faction,
                                                           FactionKind        target_faction,
                                                           CombatantLifecycle target_lifecycle) const -> FriendlyFireCheck {
  if (shooter_faction != target_faction) {
    return FriendlyFireCheck::AllowedEnemyTarget;
  }

  if (target_lifecycle == CombatantLifecycle::DownedDbno || target_lifecycle == CombatantLifecycle::Captured) {
    return FriendlyFireCheck::AllowedDenialKill;
  }

  return FriendlyFireCheck::BlockedFriendlyFire;
}

} // namespace hyperion::domain
