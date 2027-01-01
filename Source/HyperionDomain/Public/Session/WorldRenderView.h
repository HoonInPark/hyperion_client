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
#include "Replication/WorldSnapshot.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

struct HYPERIONDOMAIN_API PlayerRenderView {
  EntityId                          entity_id = kInvalidEntityId;
  TeamId                            team_id   = kInvalidTeamId;
  SectorId                          sector_id = kInvalidSectorId;
  FactionKind                       faction   = FactionKind::Coalition;
  CombatantRole                     role      = CombatantRole::StandardInfantry;
  EntityPose                        pose{};
  std::int32_t                      health     = 100;
  std::int32_t                      max_health = 100;
  std::int32_t                      shield     = 0;
  std::int32_t                      max_shield = 0;
  CombatantLifecycle                lifecycle  = CombatantLifecycle::Alive;
  EffectiveGravity                  effective_gravity{};
  ControlMode                       control_mode = ControlMode::Grounded;
  CoverState                        cover_state  = CoverState::Exposed;
  ThrusterState                     thruster{};
  ThrusterHudAlert                  thruster_alert = ThrusterHudAlert::Nominal;
  AntiGravityGrenadeInventory       grenade_inventory{};
  std::vector<BiometricWeaponState> biometric_weapons;
  CaptureStatusSnapshot             capture_status{};
  SuitLaserState                    suit_laser{};
  SuitGlowLevel                     suit_glow_level                     = SuitGlowLevel::Dark;
  ThermalSignatureLevel             thermal_signature                   = ThermalSignatureLevel::Ambient;
  ThermalDetectionBand              thermal_detection_by_local_observer = ThermalDetectionBand::Undetected;
};

struct HYPERIONDOMAIN_API WorldRenderView {
  ServerTick                          from_tick           = kInvalidServerTick;
  ServerTick                          to_tick             = kInvalidServerTick;
  Milliseconds                        render_time_ms      = 0;
  float                               interpolation_alpha = 0.0f;
  GlobalGravityState                  global_gravity{};
  MatchObjectiveState                 match_objective{};
  std::vector<SectorGravityState>     sectors;
  std::optional<GravityEventState>    active_global_gravity_event;
  LookAngles                          local_look_angles{};
  Quat                                local_orientation{};
  std::optional<PlayerRenderView>     local_player;
  std::vector<PlayerRenderView>       players;
  std::vector<InFlightGrenadeState>   in_flight_grenades;
  std::vector<AntiGravityVolumeState> anti_gravity_volumes;
};

} // namespace hyperion::domain
