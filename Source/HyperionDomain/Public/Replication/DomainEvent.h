#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Gravity/GravityModel.h"
#include "Locomotion/LocomotionModel.h"
#include "Replication/PlayerCommand.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

enum class DomainEventKind : std::uint8_t {
  GravityModeChanged,
  ControlModeChanged,
  ThrusterStatusChanged,
  AntiGravityVolumeSpawned,
  AntiGravityVolumeExpired,
  EntityCoverFlushed,
  CommandAcknowledged,
  CommandRejected,
  CommandTimedOut,
};

struct HYPERIONDOMAIN_API DomainEvent {
  DomainEventKind kind = DomainEventKind::GravityModeChanged;
  ServerTick server_tick = kInvalidServerTick;
  EntityId entity_id = kInvalidEntityId;
  VolumeId volume_id = kInvalidVolumeId;
  InputSequence input_sequence = kInvalidInputSequence;
  GravityFieldMode previous_gravity_mode = GravityFieldMode::Normal;
  GravityFieldMode current_gravity_mode = GravityFieldMode::Normal;
  GravityCause gravity_cause = GravityCause::PlanetaryDefault;
  EnvironmentRegionKind environment_region = EnvironmentRegionKind::Earth;
  ControlMode previous_control_mode = ControlMode::Grounded;
  ControlMode current_control_mode = ControlMode::Grounded;
  ThrusterStatus previous_thruster_status = ThrusterStatus::InactiveInGravity;
  ThrusterStatus current_thruster_status = ThrusterStatus::InactiveInGravity;
  DiscreteActionKind action_kind = DiscreteActionKind::ReloadThrusterCartridge;
  CommandRejectionReason rejection_reason = CommandRejectionReason::None;
};

}
