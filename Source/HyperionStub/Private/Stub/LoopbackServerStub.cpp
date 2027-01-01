#include "Stub/LoopbackServerStub.h"

#include <algorithm>

#include "Core/Math.h"

namespace hyperion::stub {

namespace {

inline constexpr domain::EntityId kLocalPlayerId = 1;
inline constexpr domain::EntityId kEnemyPlayerId = 2;
inline constexpr domain::TeamId kPlayerTeamId = 1;
inline constexpr domain::TeamId kEnemyTeamId = 2;
inline constexpr float kGroundedSpeedMps = 4.0f;
inline constexpr float kThrusterVelocityGain = 6.0f;
inline constexpr float kThrusterBurnPerStep = 30.0f;
inline constexpr float kAntiGravityLiftStepM = 1.4f;

}

LoopbackServerStub::LoopbackServerStub() {
  global_gravity_.region = domain::EnvironmentRegionKind::Starship;
  global_gravity_.mode = domain::GravityFieldMode::Normal;
  global_gravity_.cause = domain::GravityCause::StarshipGenerator;
  global_gravity_.acceleration = domain::Vec3{0.0f, 0.0f, -9.81f};
  global_gravity_.transition_remaining_ms = 0;

  domain::PlayerSnapshot local{};
  local.entity_id = kLocalPlayerId;
  local.team_id = kPlayerTeamId;
  local.pose.position = domain::Vec3{0.0f, 0.0f, 0.0f};
  local.ground_contact = domain::GroundContactState::OnSurface;
  local.cover_state = domain::CoverState::Exposed;
  local.thruster.continuous_fuel = 45.0f;
  local.thruster.max_fuel = 100.0f;
  local.thruster.reserve_cartridges = 2;
  local.thruster.max_reserve_cartridges = 3;
  local.thruster.status = domain::ThrusterStatus::InactiveInGravity;
  local.grenade_inventory.remaining_grenades = 2;
  local.grenade_inventory.max_grenades = 2;
  local.grenade_inventory.cooldown_remaining_ms = 0;

  domain::PlayerSnapshot enemy{};
  enemy.entity_id = kEnemyPlayerId;
  enemy.team_id = kEnemyTeamId;
  enemy.pose.position = domain::Vec3{12.0f, 0.0f, 0.0f};
  enemy.ground_contact = domain::GroundContactState::OnSurface;
  enemy.cover_state = domain::CoverState::InCover;
  enemy.elevation_above_cover_m = 0.0f;
  enemy.thruster.continuous_fuel = 100.0f;
  enemy.thruster.max_fuel = 100.0f;
  enemy.thruster.reserve_cartridges = 1;
  enemy.thruster.max_reserve_cartridges = 3;
  enemy.thruster.status = domain::ThrusterStatus::InactiveInGravity;

  players_.push_back(local);
  players_.push_back(enemy);
}

auto LoopbackServerStub::DispatchCommand(const domain::PlayerCommand& command) -> bool {
  pending_commands_.push_back(command);
  return true;
}

auto LoopbackServerStub::BuildCurrentSnapshot() const -> domain::WorldSnapshot {
  domain::WorldSnapshot snapshot{};
  snapshot.server_tick = server_tick_;
  snapshot.server_time_ms = server_time_ms_;
  snapshot.global_gravity = global_gravity_;
  snapshot.players = players_;
  snapshot.anti_gravity_volumes = anti_gravity_volumes_;
  return snapshot;
}

auto LoopbackServerStub::StepAuthoritativeTick(
    domain::Milliseconds step_ms,
    const ScenarioEnvironmentDirective& directive) -> domain::WorldSnapshot {
  const domain::Milliseconds safe_step_ms = step_ms > 0 ? step_ms : 100;
  const float dt_seconds = static_cast<float>(safe_step_ms) / 1000.0f;

  ++server_tick_;
  server_time_ms_ += safe_step_ms;
  global_gravity_ = directive.global_gravity;

  if (directive.force_clear_volumes) {
    anti_gravity_volumes_.clear();
  } else {
    for (domain::AntiGravityVolumeState& volume : anti_gravity_volumes_) {
      volume.remaining_duration_ms =
          (volume.remaining_duration_ms > safe_step_ms)
              ? (volume.remaining_duration_ms - safe_step_ms)
              : 0;
    }
    anti_gravity_volumes_.erase(
        std::remove_if(
            anti_gravity_volumes_.begin(),
            anti_gravity_volumes_.end(),
            [](const domain::AntiGravityVolumeState& volume) {
              return volume.remaining_duration_ms <= 0;
            }),
        anti_gravity_volumes_.end());
  }

  std::vector<domain::CommandAck> acks;
  domain::PlayerSnapshot* local = FindPlayerMutable(kLocalPlayerId);
  if (local != nullptr) {
    const bool is_zero_g = (global_gravity_.mode == domain::GravityFieldMode::ZeroGravity);
    if (!is_zero_g) {
      local->ground_contact = domain::GroundContactState::OnSurface;
      local->thruster.status = domain::ThrusterStatus::InactiveInGravity;
      local->pose.velocity = domain::Vec3{};
    } else {
      local->ground_contact = domain::GroundContactState::Floating;
      if (local->thruster.status == domain::ThrusterStatus::InactiveInGravity) {
        local->thruster.status = (local->thruster.continuous_fuel > 0.0f)
                                     ? domain::ThrusterStatus::Ready
                                     : domain::ThrusterStatus::Depleted;
      }
    }

    for (const domain::PlayerCommand& cmd : pending_commands_) {
      if (cmd.sender_entity_id != kLocalPlayerId) {
        continue;
      }

      if (cmd.throw_anti_gravity_grenade_requested) {
        if (local->grenade_inventory.remaining_grenades > 0) {
          --local->grenade_inventory.remaining_grenades;
          domain::AntiGravityVolumeState volume{};
          volume.volume_id = next_volume_id_++;
          volume.owner_entity_id = kLocalPlayerId;
          volume.owner_team_id = kPlayerTeamId;
          volume.center = domain::Vec3{12.0f, 0.0f, 0.0f};
          volume.radius_m = 5.0f;
          volume.lift_direction = domain::Vec3{0.0f, 0.0f, 1.0f};
          volume.lift_acceleration = 14.0f;
          volume.remaining_duration_ms = 2000;
          volume.phase = domain::AntiGravityVolumePhase::Active;
          anti_gravity_volumes_.push_back(volume);

          acks.push_back(domain::CommandAck{
              cmd.sequence,
              domain::DiscreteActionKind::ThrowAntiGravityGrenade,
              domain::CommandRejectionReason::None,
          });
        } else {
          acks.push_back(domain::CommandAck{
              cmd.sequence,
              domain::DiscreteActionKind::ThrowAntiGravityGrenade,
              domain::CommandRejectionReason::InsufficientResource,
          });
        }
      }

      if (cmd.reload_thruster_requested) {
        if (local->thruster.reserve_cartridges > 0) {
          --local->thruster.reserve_cartridges;
          local->thruster.continuous_fuel = local->thruster.max_fuel;
          local->thruster.status =
              is_zero_g ? domain::ThrusterStatus::Ready : domain::ThrusterStatus::InactiveInGravity;

          acks.push_back(domain::CommandAck{
              cmd.sequence,
              domain::DiscreteActionKind::ReloadThrusterCartridge,
              domain::CommandRejectionReason::None,
          });
        } else {
          acks.push_back(domain::CommandAck{
              cmd.sequence,
              domain::DiscreteActionKind::ReloadThrusterCartridge,
              domain::CommandRejectionReason::InsufficientResource,
          });
        }
      }

      if (cmd.movement.capability == domain::LocomotionCapability::FullGrounded) {
        const domain::Vec3 delta{
            cmd.movement.ground_forward * kGroundedSpeedMps * dt_seconds,
            cmd.movement.ground_strafe * kGroundedSpeedMps * dt_seconds,
            0.0f,
        };
        local->pose.position += delta;
      } else if (cmd.movement.capability == domain::LocomotionCapability::ZeroGThrusterActive &&
                 domain::LengthSquared(cmd.movement.thrust_vector) > 0.0f) {
        local->pose.velocity += cmd.movement.thrust_vector * (kThrusterVelocityGain * dt_seconds);
        const float next_fuel = local->thruster.continuous_fuel - kThrusterBurnPerStep;
        local->thruster.continuous_fuel = next_fuel > 0.0f ? next_fuel : 0.0f;
        local->thruster.status = (local->thruster.continuous_fuel > 0.0f)
                                     ? domain::ThrusterStatus::Thrusting
                                     : domain::ThrusterStatus::Depleted;
      }
    }

    if (is_zero_g) {
      local->pose.position += local->pose.velocity * dt_seconds;
    }
  }

  domain::PlayerSnapshot* enemy = FindPlayerMutable(kEnemyPlayerId);
  if (enemy != nullptr) {
    bool in_active_volume = false;
    for (const domain::AntiGravityVolumeState& volume : anti_gravity_volumes_) {
      if (volume.phase != domain::AntiGravityVolumePhase::Active || volume.radius_m <= 0.0f) {
        continue;
      }
      const float radius_sq = volume.radius_m * volume.radius_m;
      if (domain::DistanceSquared(enemy->pose.position, volume.center) <= radius_sq) {
        in_active_volume = true;
        break;
      }
    }

    if (in_active_volume) {
      enemy->pose.position.z += kAntiGravityLiftStepM;
      enemy->elevation_above_cover_m += kAntiGravityLiftStepM;
      enemy->cover_state = domain::CoverState::FlushedByAntiGravity;
      enemy->ground_contact = domain::GroundContactState::Floating;
    } else if (anti_gravity_volumes_.empty() &&
               enemy->cover_state == domain::CoverState::FlushedByAntiGravity) {
      enemy->cover_state = domain::CoverState::Exposed;
      enemy->ground_contact = domain::GroundContactState::Airborne;
    }
  }

  pending_commands_.clear();

  domain::WorldSnapshot snapshot = BuildCurrentSnapshot();
  snapshot.command_acks = acks;
  return snapshot;
}

auto LoopbackServerStub::FindPlayerMutable(domain::EntityId entity_id) -> domain::PlayerSnapshot* {
  for (domain::PlayerSnapshot& player : players_) {
    if (player.entity_id == entity_id) {
      return &player;
    }
  }
  return nullptr;
}

}
