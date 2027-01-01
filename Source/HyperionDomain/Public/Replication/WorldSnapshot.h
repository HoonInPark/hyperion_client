#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "AntiGravity/AntiGravityModel.h"
#include "Capture/CaptureModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"
#include "Faction/FactionModel.h"
#include "Gravity/GravityModel.h"
#include "LaserSniper/LaserSniperModel.h"
#include "Locomotion/LocomotionModel.h"
#include "Replication/DomainEvent.h"
#include "Replication/PlayerCommand.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

enum class SnapshotIngestResult : std::uint8_t {
  Accepted,
  IgnoredStale,
};

struct HYPERIONDOMAIN_API EntityPose {
  Vec3 position_cm{};
  Vec3 velocity_cm_per_sec{};
  Quat orientation{};
};

struct HYPERIONDOMAIN_API PlayerSnapshot {
  EntityId                          entity_id = kInvalidEntityId;
  TeamId                            team_id   = kInvalidTeamId;
  SectorId                          sector_id = kInvalidSectorId;
  FactionKind                       faction   = FactionKind::Coalition;
  CombatantRole                     role      = CombatantRole::StandardInfantry;
  EntityPose                        pose{};
  std::int32_t                      health         = 100;
  std::int32_t                      max_health     = 100;
  std::int32_t                      shield         = 0;
  std::int32_t                      max_shield     = 0;
  CombatantLifecycle                lifecycle      = CombatantLifecycle::Alive;
  GroundContactState                ground_contact = GroundContactState::OnSurface;
  std::optional<EffectiveGravity>   authoritative_gravity;
  std::optional<ControlMode>        authoritative_control_mode;
  CoverState                        cover_state              = CoverState::Exposed;
  std::int32_t                      elevation_above_cover_cm = 0;
  ThrusterState                     thruster{};
  AntiGravityGrenadeInventory       grenade_inventory{};
  std::vector<BiometricWeaponState> biometric_weapons;
  CaptureStatusSnapshot             capture_status{};
  SuitLaserState                    suit_laser{};
};

struct HYPERIONDOMAIN_API WorldSnapshot {
  ServerTick                          server_tick    = kInvalidServerTick;
  Milliseconds                        server_time_ms = 0;
  GlobalGravityState                  global_gravity{};
  MatchObjectiveState                 match_objective{};
  std::vector<SectorGravityState>     sectors;
  std::optional<GravityEventState>    active_global_gravity_event;
  std::vector<PlayerSnapshot>         players;
  std::vector<InFlightGrenadeState>   in_flight_grenades;
  std::vector<AntiGravityVolumeState> anti_gravity_volumes;
  std::vector<CommandAck>             command_acks;
  std::vector<DomainEvent>            server_events;
  CoverEvaluationMode                 cover_evaluation_mode = CoverEvaluationMode::EvaluateAgainstVolumes;
};

} // namespace hyperion::domain
