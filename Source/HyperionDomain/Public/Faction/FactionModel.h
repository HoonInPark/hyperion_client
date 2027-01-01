#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Gravity/GravityModel.h"

namespace hyperion::domain {

enum class FactionKind : std::uint8_t {
  Coalition,
  Rebel,
};

enum class CombatantRole : std::uint8_t {
  StandardInfantry,
  Hacker,
  CoalitionSniper,
};

enum class WeaponCategory : std::uint8_t {
  ConventionalRifle,
  ConventionalExplosive,
  AntiGravityGrenade,
  HeliosLaserSniper,
};

enum class BiometricLockPhase : std::uint8_t {
  None,
  BiometricLocked,
  Unlocking,
  UnlockedForExtraction,
  Bricked,
};

enum class WeaponUseCheck : std::uint8_t {
  Allowed,
  BiometricLockedDenied,
  WeaponBricked,
  ActorNotAlive,
};

enum class FriendlyFireCheck : std::uint8_t {
  AllowedEnemyTarget,
  AllowedDenialKill,
  BlockedFriendlyFire,
};

struct HYPERIONDOMAIN_API BiometricWeaponState {
  WeaponId           weapon_id                = kInvalidWeaponId;
  WeaponCategory     category                 = WeaponCategory::ConventionalRifle;
  EntityId           original_owner_id        = kInvalidEntityId;
  BiometricLockPhase lock_phase               = BiometricLockPhase::None;
  std::int32_t       unlock_progress_permille = 0;
  Milliseconds       unlock_duration_ms       = 0;
};

struct HYPERIONDOMAIN_API MatchObjectiveState {
  EnvironmentRegionKind rebel_final_destination         = EnvironmentRegionKind::Earth;
  SectorId              active_objective_sector_id      = kInvalidSectorId;
  std::int32_t          rebel_advance_progress_permille = 0;
  std::uint32_t         coalition_assets_preserved      = 0;
  std::uint32_t         coalition_assets_extracted      = 0;
  std::uint32_t         coalition_assets_bricked        = 0;
  std::uint32_t         coalition_denial_kills          = 0;
  std::uint32_t         coalition_rescues               = 0;
};

} // namespace hyperion::domain
