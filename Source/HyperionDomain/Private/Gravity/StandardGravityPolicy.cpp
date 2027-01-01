#include "Gravity/StandardGravityPolicy.h"

#include <cstdlib>
#include <utility>

#include "AntiGravity/StandardAntiGravityPolicy.h"
#include "Core/Math.h"

namespace hyperion::domain {

namespace {

auto ClassifyRegime(MilliG gravity_mg) -> GravityRegime {
  if (gravity_mg < 0) {
    return GravityRegime::InvertedG;
  }
  if (gravity_mg == 0) {
    return GravityRegime::ZeroG;
  }
  if (gravity_mg < 700) {
    return GravityRegime::LowG;
  }
  if (gravity_mg <= 1300) {
    return GravityRegime::NormalG;
  }
  return GravityRegime::HighG;
}

} // namespace

StandardGravityPolicy::StandardGravityPolicy(std::shared_ptr<IAntiGravityPolicy> anti_gravity_policy)
    : anti_gravity_policy_(anti_gravity_policy ? std::move(anti_gravity_policy) : std::make_shared<StandardAntiGravityPolicy>()) {}

auto StandardGravityPolicy::ResolveEffectiveGravity(const GlobalGravityState&                  global_gravity,
                                                    const std::vector<AntiGravityVolumeState>& volumes,
                                                    const GravityQueryContext&                 query,
                                                    const AntiGravityRuleConfig&               rule_cfg) const -> EffectiveGravity {
  Vec3   base_accel = global_gravity.acceleration_cm_per_sec2;
  MilliG base_mg    = global_gravity.gravity_mg;
  if (global_gravity.mode == GravityFieldMode::ZeroGravity) {
    base_accel = Vec3{};
    base_mg    = kZeroGravityMg;
  }

  Vec3                    total_lift_cm_s2{};
  bool                    affected_by_volume    = false;
  std::int32_t            strongest_lift_abs_mg = -1;
  MilliG                  strongest_lift_mg     = 0;
  std::optional<VolumeId> strongest_volume_id;

  for (const AntiGravityVolumeState& volume : volumes) {
    if (volume.radius_cm <= 0) {
      continue;
    }

    if (query.sector_id != kInvalidSectorId && volume.sector_id != kInvalidSectorId && query.sector_id != volume.sector_id) {
      continue;
    }

    if (!anti_gravity_policy_->DoesVolumeAffectEntity(volume, query.entity_id, query.team_id, rule_cfg)) {
      continue;
    }

    const float radius_cm = static_cast<float>(volume.radius_cm);
    if (DistanceSquared(query.position_cm, volume.center_cm) > (radius_cm * radius_cm)) {
      continue;
    }

    const std::int32_t abs_mg           = std::abs(volume.lift_gravity_mg);
    const float        lift_accel_cm_s2 = static_cast<float>(abs_mg) * kGravityCmPerSec2PerMg;
    total_lift_cm_s2 += Normalized(volume.lift_direction) * lift_accel_cm_s2;
    affected_by_volume = true;

    if (abs_mg > strongest_lift_abs_mg) {
      strongest_lift_abs_mg = abs_mg;
      strongest_lift_mg     = volume.lift_gravity_mg;
      strongest_volume_id   = volume.volume_id;
    }
  }

  EffectiveGravity result{};
  if (affected_by_volume) {
    result.acceleration_cm_per_sec2 = base_accel + total_lift_cm_s2;
    result.magnitude_cm_per_sec2    = Length(result.acceleration_cm_per_sec2);
    result.gravity_mg               = strongest_lift_mg;
    result.regime                   = GravityRegime::AntiGravityField;
    result.mode                     = GravityFieldMode::Inverted;
    result.primary_cause            = GravityCause::AntiGravityVolume;
    result.influencing_volume_id    = strongest_volume_id;
    return result;
  }

  result.acceleration_cm_per_sec2 = base_accel;
  result.magnitude_cm_per_sec2    = Length(base_accel);
  result.gravity_mg               = base_mg;
  result.regime                   = ClassifyRegime(base_mg);
  result.mode                     = global_gravity.mode;
  result.primary_cause            = global_gravity.cause;
  result.influencing_volume_id    = std::nullopt;
  return result;
}

} // namespace hyperion::domain
