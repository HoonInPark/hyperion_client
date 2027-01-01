#include "AntiGravity/StandardAntiGravityPolicy.h"
#include "TestHarness.h"

using namespace hyperion::domain;

HYPERION_TEST(CoverFlushingRespectsVolumeStateAndRadius) {
  StandardAntiGravityPolicy policy;
  AntiGravityRuleConfig cfg{};
  cfg.flush_lift_height_threshold_m = 0.6f;
  cfg.flush_min_lift_acceleration = 4.0f;

  AntiGravityVolumeState vol{};
  vol.volume_id = 1;
  vol.owner_entity_id = 10;
  vol.owner_team_id = 1;
  vol.center = Vec3{0.0f, 0.0f, 0.0f};
  vol.radius_m = 4.0f;
  vol.lift_acceleration = 5.0f;
  vol.phase = AntiGravityVolumePhase::Active;

  AntiGravityTargetContext enemy_in_cover{};
  enemy_in_cover.entity_id = 20;
  enemy_in_cover.team_id = 2;
  enemy_in_cover.position = Vec3{2.0f, 0.0f, 0.0f};
  enemy_in_cover.server_cover_state = CoverState::InCover;
  enemy_in_cover.elevation_above_cover_m = 0.1f;

  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {vol}, cfg),
            CoverState::FlushedByAntiGravity);

  AntiGravityVolumeState arming_vol = vol;
  arming_vol.phase = AntiGravityVolumePhase::Arming;
  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {arming_vol}, cfg), CoverState::InCover);

  AntiGravityTargetContext outside_enemy = enemy_in_cover;
  outside_enemy.position = Vec3{4.5f, 0.0f, 0.0f};
  EXPECT_EQ(policy.EvaluateCoverState(outside_enemy, {vol}, cfg), CoverState::InCover);

  AntiGravityVolumeState weak_vol = vol;
  weak_vol.lift_acceleration = 2.0f;
  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {weak_vol}, cfg), CoverState::InCover);

  enemy_in_cover.elevation_above_cover_m = 0.6f;
  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {weak_vol}, cfg),
            CoverState::FlushedByAntiGravity);
}

HYPERION_TEST(TeamRulesAndServerAuthoritativeFlushedState) {
  StandardAntiGravityPolicy policy;
  AntiGravityRuleConfig cfg{};
  cfg.affects_owner = false;
  cfg.affects_allies = false;
  cfg.affects_enemies = true;

  AntiGravityVolumeState vol{};
  vol.volume_id = 2;
  vol.owner_entity_id = 10;
  vol.owner_team_id = 1;
  vol.center = Vec3{0.0f, 0.0f, 0.0f};
  vol.radius_m = 4.0f;
  vol.lift_acceleration = 9.0f;
  vol.phase = AntiGravityVolumePhase::Active;

  AntiGravityTargetContext owner{10, 1, Vec3{}, CoverState::InCover, 1.0f};
  AntiGravityTargetContext ally{11, 1, Vec3{}, CoverState::InCover, 1.0f};
  AntiGravityTargetContext server_flushed{11, 1, Vec3{99.0f, 0.0f, 0.0f},
                                          CoverState::FlushedByAntiGravity, 0.0f};

  EXPECT_EQ(policy.EvaluateCoverState(owner, {vol}, cfg), CoverState::InCover);
  EXPECT_EQ(policy.EvaluateCoverState(ally, {vol}, cfg), CoverState::InCover);
  EXPECT_EQ(policy.EvaluateCoverState(server_flushed, {vol}, cfg),
            CoverState::FlushedByAntiGravity);
}

HYPERION_TEST(GrenadeThrowChecksEnforcePendingCountAndCooldown) {
  StandardAntiGravityPolicy policy;
  AntiGravityGrenadeInventory inv{2, 3, 0};

  EXPECT_EQ(policy.CanThrowGrenade(inv, false), GrenadeThrowCheck::Allowed);
  EXPECT_EQ(policy.CanThrowGrenade(inv, true), GrenadeThrowCheck::RequestPending);

  inv.cooldown_remaining_ms = 500;
  EXPECT_EQ(policy.CanThrowGrenade(inv, false), GrenadeThrowCheck::OnCooldown);

  inv.remaining_grenades = 0;
  inv.cooldown_remaining_ms = 0;
  EXPECT_EQ(policy.CanThrowGrenade(inv, false), GrenadeThrowCheck::NoGrenadesRemaining);
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
