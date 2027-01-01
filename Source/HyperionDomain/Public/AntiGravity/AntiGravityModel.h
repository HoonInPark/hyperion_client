#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"

namespace hyperion::domain {

enum class AntiGravityVolumePhase : std::uint8_t {
  Arming,
  Active,
  Collapsing,
};

enum class CoverState : std::uint8_t {
  Exposed,
  InCover,
  FlushedByAntiGravity,
};

enum class CoverEvaluationMode : std::uint8_t {
  TrustServerAuthoritative,
  EvaluateAgainstVolumes,
};

enum class CombatantLifecycle : std::uint8_t {
  Alive      = 0,
  Eliminated = 1,
  DownedDbno = 2,
  Captured   = 3,
};

enum class WeaponBallisticsKind : std::uint8_t {
  Hitscan,
  Projectile,
};

enum class ProjectileGravityMode : std::uint8_t {
  Unaffected,
  AffectedByGravity,
};

enum class HitZone : std::uint8_t {
  None,
  Head,
  Torso,
  Limb,
};

enum class HitResolutionOutcome : std::uint8_t {
  Hit,
  Missed,
  BlockedByCover,
  BlockedBySolidObstacle,
  OutOfRange,
  IgnoredSelfHit,
  TargetEliminated,
  InvalidTarget,
};

enum class GrenadeThrowCheck : std::uint8_t {
  Allowed,
  NoGrenadesRemaining,
  OnCooldown,
  RequestPending,
  ActorEliminated,
};

struct HYPERIONDOMAIN_API InFlightGrenadeState {
  GrenadeId    grenade_id      = kInvalidGrenadeId;
  EntityId     owner_entity_id = kInvalidEntityId;
  SectorId     sector_id       = kInvalidSectorId;
  Vec3         position_cm{};
  Vec3         velocity_cm_per_sec{};
  Milliseconds fuse_remaining_ms = 0;
};

struct HYPERIONDOMAIN_API AntiGravityVolumeState {
  VolumeId               volume_id         = kInvalidVolumeId;
  GrenadeId              source_grenade_id = kInvalidGrenadeId;
  EntityId               owner_entity_id   = kInvalidEntityId;
  TeamId                 owner_team_id     = kInvalidTeamId;
  SectorId               sector_id         = kInvalidSectorId;
  Vec3                   center_cm{};
  std::int32_t           radius_cm = 350;
  Vec3                   lift_direction{0.0f, 0.0f, 1.0f};
  MilliG                 lift_gravity_mg       = kDefaultAntiGravityMg;
  Milliseconds           remaining_duration_ms = 0;
  AntiGravityVolumePhase phase                 = AntiGravityVolumePhase::Arming;
};

struct HYPERIONDOMAIN_API AntiGravityGrenadeInventory {
  std::int32_t remaining_grenades    = 0;
  std::int32_t max_grenades          = 4;
  Milliseconds cooldown_remaining_ms = 0;
};

struct HYPERIONDOMAIN_API AntiGravityRuleConfig {
  bool         affects_owner                         = true;
  bool         affects_allies                        = true;
  bool         affects_enemies                       = true;
  bool         flush_cover_immediately_in_field      = true;
  std::int32_t flush_lift_height_threshold_cm        = 60;
  bool         allow_thruster_escape_in_anti_gravity = false;
};

struct HYPERIONDOMAIN_API AntiGravityTargetContext {
  EntityId            entity_id = kInvalidEntityId;
  TeamId              team_id   = kInvalidTeamId;
  SectorId            sector_id = kInvalidSectorId;
  Vec3                position_cm{};
  CoverState          server_cover_state       = CoverState::Exposed;
  std::int32_t        elevation_above_cover_cm = 0;
  CoverEvaluationMode evaluation_mode          = CoverEvaluationMode::EvaluateAgainstVolumes;
};

} // namespace hyperion::domain
