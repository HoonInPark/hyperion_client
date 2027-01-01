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

enum class GrenadeThrowCheck : std::uint8_t {
  Allowed,
  NoGrenadesRemaining,
  OnCooldown,
  RequestPending,
};

struct HYPERIONDOMAIN_API AntiGravityVolumeState {
  VolumeId volume_id = kInvalidVolumeId;
  EntityId owner_entity_id = kInvalidEntityId;
  TeamId owner_team_id = kInvalidTeamId;
  Vec3 center{};
  float radius_m = 0.0f;
  Vec3 lift_direction{0.0f, 0.0f, 1.0f};
  float lift_acceleration = 0.0f;
  Milliseconds remaining_duration_ms = 0;
  AntiGravityVolumePhase phase = AntiGravityVolumePhase::Arming;
};

struct HYPERIONDOMAIN_API AntiGravityGrenadeInventory {
  std::uint32_t remaining_grenades = 0;
  std::uint32_t max_grenades = 0;
  Milliseconds cooldown_remaining_ms = 0;
};

struct HYPERIONDOMAIN_API AntiGravityRuleConfig {
  bool affects_owner = true;
  bool affects_allies = true;
  bool affects_enemies = true;
  float flush_lift_height_threshold_m = 0.6f;
  float flush_min_lift_acceleration = 4.0f;
  bool allow_thruster_escape_in_anti_gravity = false;
};

struct HYPERIONDOMAIN_API AntiGravityTargetContext {
  EntityId entity_id = kInvalidEntityId;
  TeamId team_id = kInvalidTeamId;
  Vec3 position{};
  CoverState server_cover_state = CoverState::Exposed;
  float elevation_above_cover_m = 0.0f;
};

}
