#include "AntiGravity/StandardAntiGravityPolicy.h"
#include "TestHarness.h"

using namespace hyperion::domain;

HYPERION_TEST(CoverFlushingRespectsVolumeStateAndRadius) {
  StandardAntiGravityPolicy policy;
  AntiGravityRuleConfig     cfg{};
  cfg.flush_cover_immediately_in_field = false;
  cfg.flush_lift_height_threshold_cm   = 60;

  AntiGravityVolumeState vol{};
  vol.volume_id       = 1;
  vol.owner_entity_id = 10;
  vol.owner_team_id   = 1;
  vol.sector_id       = 1;
  vol.center_cm       = Vec3{0.0f, 0.0f, 0.0f};
  vol.radius_cm       = 400;
  vol.lift_gravity_mg = kDefaultAntiGravityMg;
  vol.phase           = AntiGravityVolumePhase::Active;

  AntiGravityTargetContext enemy_in_cover{};
  enemy_in_cover.entity_id                = 20;
  enemy_in_cover.team_id                  = 2;
  enemy_in_cover.sector_id                = 1;
  enemy_in_cover.position_cm              = Vec3{200.0f, 0.0f, 0.0f};
  enemy_in_cover.server_cover_state       = CoverState::InCover;
  enemy_in_cover.elevation_above_cover_cm = 10;
  enemy_in_cover.evaluation_mode          = CoverEvaluationMode::EvaluateAgainstVolumes;

  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {vol}, cfg), CoverState::InCover);

  cfg.flush_cover_immediately_in_field = true;
  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {vol}, cfg),
            CoverState::FlushedByAntiGravity);

  AntiGravityVolumeState arming_vol = vol;
  arming_vol.phase                  = AntiGravityVolumePhase::Arming;
  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {arming_vol}, cfg), CoverState::InCover);

  AntiGravityTargetContext outside_enemy = enemy_in_cover;
  outside_enemy.position_cm              = Vec3{450.0f, 0.0f, 0.0f};
  EXPECT_EQ(policy.EvaluateCoverState(outside_enemy, {vol}, cfg), CoverState::InCover);

  cfg.flush_cover_immediately_in_field    = false;
  enemy_in_cover.elevation_above_cover_cm = 60;
  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {vol}, cfg),
            CoverState::FlushedByAntiGravity);

  enemy_in_cover.evaluation_mode    = CoverEvaluationMode::TrustServerAuthoritative;
  enemy_in_cover.server_cover_state = CoverState::InCover;
  EXPECT_EQ(policy.EvaluateCoverState(enemy_in_cover, {vol}, cfg), CoverState::InCover);
}

HYPERION_TEST(TeamRulesAndServerAuthoritativeFlushedState) {
  StandardAntiGravityPolicy policy;
  AntiGravityRuleConfig     cfg{};
  cfg.affects_owner   = false;
  cfg.affects_allies  = false;
  cfg.affects_enemies = true;

  AntiGravityVolumeState vol{};
  vol.volume_id       = 2;
  vol.owner_entity_id = 10;
  vol.owner_team_id   = 1;
  vol.sector_id       = 1;
  vol.center_cm       = Vec3{0.0f, 0.0f, 0.0f};
  vol.radius_cm       = 400;
  vol.lift_gravity_mg = kDefaultAntiGravityMg;
  vol.phase           = AntiGravityVolumePhase::Active;

  AntiGravityTargetContext owner{10, 1, 1, Vec3{}, CoverState::InCover, 100, CoverEvaluationMode::EvaluateAgainstVolumes};
  AntiGravityTargetContext ally{11, 1, 1, Vec3{}, CoverState::InCover, 100, CoverEvaluationMode::EvaluateAgainstVolumes};
  AntiGravityTargetContext server_flushed{11, 1, 1, Vec3{9900.0f, 0.0f, 0.0f}, CoverState::FlushedByAntiGravity, 0, CoverEvaluationMode::EvaluateAgainstVolumes};

  EXPECT_EQ(policy.EvaluateCoverState(owner, {vol}, cfg), CoverState::InCover);
  EXPECT_EQ(policy.EvaluateCoverState(ally, {vol}, cfg), CoverState::InCover);
  EXPECT_EQ(policy.EvaluateCoverState(server_flushed, {vol}, cfg),
            CoverState::FlushedByAntiGravity);
}

HYPERION_TEST(GrenadeThrowChecksEnforcePendingCountAndCooldown) {
  StandardAntiGravityPolicy   policy;
  AntiGravityGrenadeInventory inv{2, 4, 0};

  EXPECT_EQ(policy.CanThrowGrenade(inv, false), GrenadeThrowCheck::Allowed);
  EXPECT_EQ(policy.CanThrowGrenade(inv, true), GrenadeThrowCheck::RequestPending);

  inv.cooldown_remaining_ms = 500;
  EXPECT_EQ(policy.CanThrowGrenade(inv, false), GrenadeThrowCheck::OnCooldown);

  inv.remaining_grenades    = 0;
  inv.cooldown_remaining_ms = 0;
  EXPECT_EQ(policy.CanThrowGrenade(inv, false), GrenadeThrowCheck::NoGrenadesRemaining);
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
