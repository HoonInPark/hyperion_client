#include "Gravity/StandardGravityPolicy.h"

#include <utility>

#include "AntiGravity/StandardAntiGravityPolicy.h"
#include "Core/Math.h"

namespace hyperion::domain {

StandardGravityPolicy::StandardGravityPolicy(std::shared_ptr<IAntiGravityPolicy> anti_gravity_policy)
    : anti_gravity_policy_(anti_gravity_policy ? std::move(anti_gravity_policy)
                                               : std::make_shared<StandardAntiGravityPolicy>()) {}

auto StandardGravityPolicy::ResolveEffectiveGravity(
    const GlobalGravityState& global_gravity,
    const std::vector<AntiGravityVolumeState>& volumes,
    const GravityQueryContext& query,
    const AntiGravityRuleConfig& rule_cfg) const -> EffectiveGravity {
  Vec3 base_accel = global_gravity.acceleration;
  if (global_gravity.mode == GravityFieldMode::ZeroGravity) {
    base_accel = Vec3{};
  }

  Vec3 total_lift{};
  bool affected_by_volume = false;
  float strongest_lift = -1.0f;
  std::optional<VolumeId> strongest_volume_id;

  for (const AntiGravityVolumeState& volume : volumes) {
    if (volume.radius_m <= 0.0f) {
      continue;
    }

    if (!anti_gravity_policy_->DoesVolumeAffectEntity(volume, query.entity_id, query.team_id, rule_cfg)) {
      continue;
    }

    const float radius_sq = volume.radius_m * volume.radius_m;
    if (DistanceSquared(query.position, volume.center) > radius_sq) {
      continue;
    }

    const Vec3 lift_dir = Normalized(volume.lift_direction);
    total_lift += lift_dir * volume.lift_acceleration;
    affected_by_volume = true;

    if (volume.lift_acceleration > strongest_lift) {
      strongest_lift = volume.lift_acceleration;
      strongest_volume_id = volume.volume_id;
    }
  }

  EffectiveGravity result{};
  if (affected_by_volume) {
    result.acceleration = base_accel + total_lift;
    result.magnitude = Length(result.acceleration);
    result.mode = GravityFieldMode::Inverted;
    result.primary_cause = GravityCause::AntiGravityVolume;
    result.influencing_volume_id = strongest_volume_id;
    return result;
  }

  result.acceleration = base_accel;
  result.magnitude = Length(base_accel);
  result.mode = global_gravity.mode;
  result.primary_cause = global_gravity.cause;
  result.influencing_volume_id = std::nullopt;
  return result;
}

}
