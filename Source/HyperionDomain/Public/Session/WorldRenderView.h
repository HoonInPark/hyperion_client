#pragma once

#include <optional>
#include <vector>

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"
#include "Gravity/GravityModel.h"
#include "Locomotion/LocomotionModel.h"
#include "Replication/WorldSnapshot.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

struct HYPERIONDOMAIN_API PlayerRenderView {
  EntityId entity_id = kInvalidEntityId;
  TeamId team_id = kInvalidTeamId;
  EntityPose pose{};
  EffectiveGravity effective_gravity{};
  ControlMode control_mode = ControlMode::Grounded;
  CoverState cover_state = CoverState::Exposed;
  ThrusterState thruster{};
  ThrusterHudAlert thruster_alert = ThrusterHudAlert::Nominal;
  AntiGravityGrenadeInventory grenade_inventory{};
};

struct HYPERIONDOMAIN_API WorldRenderView {
  ServerTick from_tick = kInvalidServerTick;
  ServerTick to_tick = kInvalidServerTick;
  Milliseconds render_time_ms = 0;
  float interpolation_alpha = 0.0f;
  GlobalGravityState global_gravity{};
  LookAngles local_look_angles{};
  std::optional<PlayerRenderView> local_player;
  std::vector<PlayerRenderView> players;
  std::vector<AntiGravityVolumeState> anti_gravity_volumes;
};

}
