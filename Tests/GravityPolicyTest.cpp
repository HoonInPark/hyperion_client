#include <memory>
#include <vector>

#include "AntiGravity/StandardAntiGravityPolicy.h"
#include "Gravity/StandardGravityPolicy.h"
#include "TestHarness.h"

using namespace hyperion::domain;

HYPERION_TEST(GlobalGravityRegionsAndTransitions) {
  StandardGravityPolicy policy;
  AntiGravityRuleConfig rule_cfg{};
  GravityQueryContext   query{10, 1, 1, Vec3{0.0f, 0.0f, 0.0f}};

  GlobalGravityState earth{};
  earth.region                   = EnvironmentRegionKind::Earth;
  earth.mode                     = GravityFieldMode::Normal;
  earth.cause                    = GravityCause::PlanetaryDefault;
  earth.acceleration_cm_per_sec2 = Vec3{0.0f, 0.0f, -981.0f};
  earth.gravity_mg               = kEarthStandardGravityMg;

  const EffectiveGravity earth_eff = policy.ResolveEffectiveGravity(earth, {}, query, rule_cfg);
  EXPECT_EQ(earth_eff.mode, GravityFieldMode::Normal);
  EXPECT_EQ(earth_eff.regime, GravityRegime::NormalG);
  EXPECT_EQ(earth_eff.gravity_mg, kEarthStandardGravityMg);
  EXPECT_EQ(earth_eff.primary_cause, GravityCause::PlanetaryDefault);
  EXPECT_NEAR(earth_eff.magnitude_cm_per_sec2, 981.0f, 1.0f);
  EXPECT_FALSE(earth_eff.influencing_volume_id.has_value());

  GlobalGravityState colony{};
  colony.region                     = EnvironmentRegionKind::ColonyPlanet;
  colony.mode                       = GravityFieldMode::Normal;
  colony.cause                      = GravityCause::PlanetaryDefault;
  colony.acceleration_cm_per_sec2   = Vec3{0.0f, 0.0f, -372.8f};
  colony.gravity_mg                 = kDefaultColonyGravityMg;
  const EffectiveGravity colony_eff = policy.ResolveEffectiveGravity(colony, {}, query, rule_cfg);
  EXPECT_EQ(colony_eff.regime, GravityRegime::LowG);
  EXPECT_EQ(colony_eff.gravity_mg, kDefaultColonyGravityMg);
  EXPECT_NEAR(colony_eff.magnitude_cm_per_sec2, 372.8f, 1.0f);

  GlobalGravityState elevator_zero_g{};
  elevator_zero_g.region                   = EnvironmentRegionKind::EarthCoreElevator;
  elevator_zero_g.mode                     = GravityFieldMode::ZeroGravity;
  elevator_zero_g.cause                    = GravityCause::EarthCoreElevatorTransit;
  elevator_zero_g.acceleration_cm_per_sec2 = Vec3{0.0f, 0.0f, -981.0f};
  elevator_zero_g.gravity_mg               = kEarthStandardGravityMg;
  const EffectiveGravity zero_g_eff =
      policy.ResolveEffectiveGravity(elevator_zero_g, {}, query, rule_cfg);
  EXPECT_EQ(zero_g_eff.mode, GravityFieldMode::ZeroGravity);
  EXPECT_EQ(zero_g_eff.regime, GravityRegime::ZeroG);
  EXPECT_EQ(zero_g_eff.gravity_mg, kZeroGravityMg);
  EXPECT_EQ(zero_g_eff.primary_cause, GravityCause::EarthCoreElevatorTransit);
  EXPECT_NEAR(zero_g_eff.magnitude_cm_per_sec2, 0.0f, 1e-3f);

  GlobalGravityState warning{};
  warning.region                   = EnvironmentRegionKind::Starship;
  warning.mode                     = GravityFieldMode::TransitioningToZeroG;
  warning.cause                    = GravityCause::StarshipGeneratorOffline;
  warning.acceleration_cm_per_sec2 = Vec3{0.0f, 0.0f, -400.0f};
  warning.gravity_mg               = 400;
  warning.transition_remaining_ms  = 500;
  const EffectiveGravity warn_eff  = policy.ResolveEffectiveGravity(warning, {}, query, rule_cfg);
  EXPECT_EQ(warn_eff.mode, GravityFieldMode::TransitioningToZeroG);
  EXPECT_NEAR(warn_eff.acceleration_cm_per_sec2.z, -400.0f, 1.0f);
}

HYPERION_TEST(AntiGravityVolumePhaseAndRadiusBoundary) {
  StandardGravityPolicy policy;
  AntiGravityRuleConfig rule_cfg{};
  GlobalGravityState    starship{};
  starship.region                   = EnvironmentRegionKind::Starship;
  starship.mode                     = GravityFieldMode::Normal;
  starship.cause                    = GravityCause::StarshipGenerator;
  starship.acceleration_cm_per_sec2 = Vec3{0.0f, 0.0f, -981.0f};
  starship.gravity_mg               = kEarthStandardGravityMg;

  AntiGravityVolumeState vol{};
  vol.volume_id       = 77;
  vol.owner_entity_id = 1;
  vol.owner_team_id   = 1;
  vol.sector_id       = 1;
  vol.center_cm       = Vec3{0.0f, 0.0f, 0.0f};
  vol.radius_cm       = 500;
  vol.lift_direction  = Vec3{0.0f, 0.0f, 2.0f};
  vol.lift_gravity_mg = -1400;
  vol.phase           = AntiGravityVolumePhase::Arming;

  const GravityQueryContext inside{2, 2, 1, Vec3{500.0f, 0.0f, 0.0f}};
  const GravityQueryContext outside{2, 2, 1, Vec3{501.0f, 0.0f, 0.0f}};

  const EffectiveGravity arming_eff = policy.ResolveEffectiveGravity(starship, {vol}, inside, rule_cfg);
  EXPECT_EQ(arming_eff.mode, GravityFieldMode::Normal);
  EXPECT_FALSE(arming_eff.influencing_volume_id.has_value());

  vol.phase = AntiGravityVolumePhase::Collapsing;
  const EffectiveGravity collapsing_eff =
      policy.ResolveEffectiveGravity(starship, {vol}, inside, rule_cfg);
  EXPECT_EQ(collapsing_eff.mode, GravityFieldMode::Normal);

  vol.phase = AntiGravityVolumePhase::Active;
  const EffectiveGravity active_boundary_eff =
      policy.ResolveEffectiveGravity(starship, {vol}, inside, rule_cfg);
  EXPECT_EQ(active_boundary_eff.mode, GravityFieldMode::Inverted);
  EXPECT_EQ(active_boundary_eff.regime, GravityRegime::AntiGravityField);
  EXPECT_EQ(active_boundary_eff.primary_cause, GravityCause::AntiGravityVolume);
  EXPECT_TRUE(active_boundary_eff.influencing_volume_id.has_value());
  EXPECT_EQ(active_boundary_eff.influencing_volume_id.value(), 77ULL);
  EXPECT_EQ(active_boundary_eff.gravity_mg, -1400);
  EXPECT_NEAR(active_boundary_eff.acceleration_cm_per_sec2.z, 392.4f, 1.0f);

  const EffectiveGravity outside_eff =
      policy.ResolveEffectiveGravity(starship, {vol}, outside, rule_cfg);
  EXPECT_EQ(outside_eff.mode, GravityFieldMode::Normal);
  EXPECT_FALSE(outside_eff.influencing_volume_id.has_value());
}

HYPERION_TEST(FriendlyFireTogglesAndOverlappingVolumes) {
  StandardGravityPolicy policy;
  GlobalGravityState    base{};
  base.mode                     = GravityFieldMode::Normal;
  base.acceleration_cm_per_sec2 = Vec3{0.0f, 0.0f, -981.0f};
  base.gravity_mg               = kEarthStandardGravityMg;

  AntiGravityVolumeState weak_vol{};
  weak_vol.volume_id       = 10;
  weak_vol.owner_entity_id = 1;
  weak_vol.owner_team_id   = 1;
  weak_vol.sector_id       = 1;
  weak_vol.center_cm       = Vec3{0.0f, 0.0f, 0.0f};
  weak_vol.radius_cm       = 600;
  weak_vol.lift_direction  = Vec3{0.0f, 0.0f, 1.0f};
  weak_vol.lift_gravity_mg = -500;
  weak_vol.phase           = AntiGravityVolumePhase::Active;

  AntiGravityVolumeState strong_vol = weak_vol;
  strong_vol.volume_id              = 20;
  strong_vol.lift_gravity_mg        = -1200;

  AntiGravityRuleConfig enemies_only{};
  enemies_only.affects_owner   = false;
  enemies_only.affects_allies  = false;
  enemies_only.affects_enemies = true;

  const GravityQueryContext owner_query{1, 1, 1, Vec3{0.0f, 0.0f, 0.0f}};
  const GravityQueryContext ally_query{2, 1, 1, Vec3{0.0f, 0.0f, 0.0f}};
  const GravityQueryContext enemy_query{3, 2, 1, Vec3{0.0f, 0.0f, 0.0f}};
  const GravityQueryContext other_sector{3, 2, 9, Vec3{0.0f, 0.0f, 0.0f}};

  EXPECT_EQ(policy.ResolveEffectiveGravity(base, {weak_vol}, owner_query, enemies_only).mode,
            GravityFieldMode::Normal);
  EXPECT_EQ(policy.ResolveEffectiveGravity(base, {weak_vol}, ally_query, enemies_only).mode,
            GravityFieldMode::Normal);
  EXPECT_EQ(policy.ResolveEffectiveGravity(base, {weak_vol}, other_sector, enemies_only).mode,
            GravityFieldMode::Normal);

  const EffectiveGravity overlap_enemy =
      policy.ResolveEffectiveGravity(base, {weak_vol, strong_vol}, enemy_query, enemies_only);
  EXPECT_EQ(overlap_enemy.mode, GravityFieldMode::Inverted);
  EXPECT_EQ(overlap_enemy.influencing_volume_id.value(), 20ULL);
  EXPECT_EQ(overlap_enemy.gravity_mg, -1200);
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
