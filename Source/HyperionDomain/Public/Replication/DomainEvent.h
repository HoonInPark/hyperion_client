#pragma once

#include <cstdint>

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Faction/FactionModel.h"
#include "Gravity/GravityModel.h"
#include "LaserSniper/LaserSniperModel.h"
#include "Locomotion/LocomotionModel.h"
#include "Replication/PlayerCommand.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

enum class DomainEventKind : std::uint8_t {
  GravityModeChanged,
  GravityTransitionWarning,
  ControlModeChanged,
  ThrusterStatusChanged,
  AntiGravityGrenadeThrown,
  AntiGravityVolumeSpawned,
  AntiGravityVolumeExpired,
  EntityCoverFlushed,
  WeaponFired,
  WeaponReloadStarted,
  WeaponReloadCompleted,
  WeaponProjectileLaunched,
  WeaponProjectileExpired,
  ShotResolved,
  CombatantDamaged,
  CombatantEliminated,
  CombatantDownedDbno,
  CombatantCaptured,
  BiometricWeaponUnlocked,
  BiometricWeaponBricked,
  FriendlyFireDenialKill,
  AllyRescued,
  LaserChargeTierChanged,
  OpticalShroudChanged,
  ThermalSpikeDetected,
  CommandAcknowledged,
  CommandRejected,
  CommandTimedOut,
};

struct HYPERIONDOMAIN_API DomainEvent {
  DomainEventKind        kind                     = DomainEventKind::GravityModeChanged;
  ServerTick             server_tick              = kInvalidServerTick;
  EntityId               entity_id                = kInvalidEntityId;
  EntityId               secondary_entity_id      = kInvalidEntityId;
  SectorId               sector_id                = kInvalidSectorId;
  VolumeId               volume_id                = kInvalidVolumeId;
  InputSequence          input_sequence           = kInvalidInputSequence;
  MilliG                 gravity_mg               = kEarthStandardGravityMg;
  Milliseconds           duration_ms              = 0;
  std::int32_t           value_a                  = 0;
  std::int32_t           value_b                  = 0;
  std::int32_t           value_c                  = 0;
  GravityFieldMode       previous_gravity_mode    = GravityFieldMode::Normal;
  GravityFieldMode       current_gravity_mode     = GravityFieldMode::Normal;
  GravityCause           gravity_cause            = GravityCause::PlanetaryDefault;
  EnvironmentRegionKind  environment_region       = EnvironmentRegionKind::Earth;
  SectorGravityMode      sector_gravity_mode      = SectorGravityMode::Nominal;
  ElevatorTransitPhase   elevator_phase           = ElevatorTransitPhase::NotApplicable;
  GravityEventScope      gravity_event_scope      = GravityEventScope::Global;
  GravityEventKind       gravity_event_kind       = GravityEventKind::CelestialFlybyZeroG;
  GravityRegime          gravity_regime           = GravityRegime::NormalG;
  ControlMode            previous_control_mode    = ControlMode::Grounded;
  ControlMode            current_control_mode     = ControlMode::Grounded;
  ThrusterStatus         previous_thruster_status = ThrusterStatus::InactiveInGravity;
  ThrusterStatus         current_thruster_status  = ThrusterStatus::InactiveInGravity;
  ThrusterManeuver       thruster_maneuver        = ThrusterManeuver::Translate;
  WeaponBallisticsKind   weapon_ballistics        = WeaponBallisticsKind::Hitscan;
  ProjectileGravityMode  projectile_gravity_mode  = ProjectileGravityMode::AffectedByGravity;
  HitResolutionOutcome   hit_outcome              = HitResolutionOutcome::Missed;
  HitZone                hit_zone                 = HitZone::None;
  WeaponCategory         weapon_category          = WeaponCategory::ConventionalRifle;
  BiometricLockPhase     biometric_lock_phase     = BiometricLockPhase::None;
  LaserChargeTier        laser_charge_tier        = LaserChargeTier::Idle;
  OpticalShroudState     optical_shroud_state     = OpticalShroudState::Uncovered;
  ThermalDetectionBand   thermal_detection_band   = ThermalDetectionBand::Undetected;
  DiscreteActionKind     action_kind              = DiscreteActionKind::ReloadThrusterCartridge;
  CommandRejectionReason rejection_reason         = CommandRejectionReason::None;
};

} // namespace hyperion::domain
