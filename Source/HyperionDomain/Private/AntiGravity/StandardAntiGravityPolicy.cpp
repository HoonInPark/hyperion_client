#include "AntiGravity/StandardAntiGravityPolicy.h"

#include "Core/Math.h"

namespace hyperion::domain {

auto StandardAntiGravityPolicy::DoesVolumeAffectEntity(
    const AntiGravityVolumeState& volume,
    EntityId target_entity_id,
    TeamId target_team_id,
    const AntiGravityRuleConfig& rule_cfg) const -> bool {
  if (volume.phase != AntiGravityVolumePhase::Active) {
    return false;
  }

  if (target_entity_id != kInvalidEntityId && target_entity_id == volume.owner_entity_id) {
    return rule_cfg.affects_owner;
  }

  if (target_team_id != kInvalidTeamId && target_team_id == volume.owner_team_id) {
    return rule_cfg.affects_allies;
  }

  return rule_cfg.affects_enemies;
}

auto StandardAntiGravityPolicy::EvaluateCoverState(
    const AntiGravityTargetContext& target,
    const std::vector<AntiGravityVolumeState>& volumes,
    const AntiGravityRuleConfig& rule_cfg) const -> CoverState {
  if (target.server_cover_state == CoverState::FlushedByAntiGravity) {
    return CoverState::FlushedByAntiGravity;
  }

  if (target.server_cover_state != CoverState::InCover) {
    return target.server_cover_state;
  }

  for (const AntiGravityVolumeState& volume : volumes) {
    if (volume.radius_m <= 0.0f) {
      continue;
    }

    if (!DoesVolumeAffectEntity(volume, target.entity_id, target.team_id, rule_cfg)) {
      continue;
    }

    const float radius_sq = volume.radius_m * volume.radius_m;
    if (DistanceSquared(target.position, volume.center) > radius_sq) {
      continue;
    }

    const bool lifted_above_cover = target.elevation_above_cover_m >= rule_cfg.flush_lift_height_threshold_m;
    const bool strong_lift_active = volume.lift_acceleration >= rule_cfg.flush_min_lift_acceleration;
    if (lifted_above_cover || strong_lift_active) {
      return CoverState::FlushedByAntiGravity;
    }
  }

  return CoverState::InCover;
}

auto StandardAntiGravityPolicy::CanThrowGrenade(
    const AntiGravityGrenadeInventory& inventory,
    bool has_pending_throw) const -> GrenadeThrowCheck {
  if (has_pending_throw) {
    return GrenadeThrowCheck::RequestPending;
  }

  if (inventory.remaining_grenades == 0) {
    return GrenadeThrowCheck::NoGrenadesRemaining;
  }

  if (inventory.cooldown_remaining_ms > 0) {
    return GrenadeThrowCheck::OnCooldown;
  }

  return GrenadeThrowCheck::Allowed;
}

}
