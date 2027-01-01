#pragma once

#include <cstdint>
#include <vector>

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"
#include "Gravity/GravityModel.h"
#include "Locomotion/LocomotionModel.h"
#include "Replication/PlayerCommand.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

enum class SnapshotIngestResult : std::uint8_t {
  Accepted,
  IgnoredStale,
};

struct HYPERIONDOMAIN_API EntityPose {
  Vec3 position{};
  Vec3 velocity{};
  Quat orientation{};
};

struct HYPERIONDOMAIN_API PlayerSnapshot {
  EntityId entity_id = kInvalidEntityId;
  TeamId team_id = kInvalidTeamId;
  EntityPose pose{};
  GroundContactState ground_contact = GroundContactState::OnSurface;
  CoverState cover_state = CoverState::Exposed;
  float elevation_above_cover_m = 0.0f;
  ThrusterState thruster{};
  AntiGravityGrenadeInventory grenade_inventory{};
};

struct HYPERIONDOMAIN_API WorldSnapshot {
  ServerTick server_tick = kInvalidServerTick;
  Milliseconds server_time_ms = 0;
  GlobalGravityState global_gravity{};
  std::vector<PlayerSnapshot> players;
  std::vector<AntiGravityVolumeState> anti_gravity_volumes;
  std::vector<CommandAck> command_acks;
};

}
