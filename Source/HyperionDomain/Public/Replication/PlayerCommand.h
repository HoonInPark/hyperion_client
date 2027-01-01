#pragma once

#include <cstdint>
#include <optional>

#include "AntiGravity/AntiGravityModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"
#include "Locomotion/LocomotionModel.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

enum class DiscreteActionKind : std::uint8_t {
  ReloadThrusterCartridge,
  ThrowAntiGravityGrenade,
};

enum class CommandRejectionReason : std::uint8_t {
  None,
  InvalidControlMode,
  InsufficientResource,
  OnCooldown,
  DuplicateSequence,
  OutOfSyncTick,
  ServerDenied,
};

enum class CommandDispatchStatus : std::uint8_t {
  Sent,
  NoAuthoritativeSnapshot,
  DispatcherMissing,
  DispatchFailed,
};

struct HYPERIONDOMAIN_API CommandAck {
  InputSequence acknowledged_sequence = kInvalidInputSequence;
  DiscreteActionKind action_kind = DiscreteActionKind::ReloadThrusterCartridge;
  CommandRejectionReason rejection_reason = CommandRejectionReason::None;
};

struct HYPERIONDOMAIN_API PendingActionRecord {
  DiscreteActionKind action_kind = DiscreteActionKind::ReloadThrusterCartridge;
  InputSequence request_sequence = kInvalidInputSequence;
  Milliseconds sent_at_ms = 0;
  Milliseconds expires_at_ms = 0;
};

struct HYPERIONDOMAIN_API PlayerCommand {
  InputSequence sequence = kInvalidInputSequence;
  ServerTick ack_server_tick = kInvalidServerTick;
  EntityId sender_entity_id = kInvalidEntityId;
  ControlMode expected_control_mode = ControlMode::Grounded;
  LookAngles look_angles{};
  SanitizedMovementInput movement{};
  bool fire_requested = false;
  bool reload_thruster_requested = false;
  bool throw_anti_gravity_grenade_requested = false;
};

struct HYPERIONDOMAIN_API CommandSubmissionResult {
  CommandDispatchStatus status = CommandDispatchStatus::NoAuthoritativeSnapshot;
  std::optional<PlayerCommand> dispatched_command;
  std::optional<ThrusterReloadCheck> blocked_reload_reason;
  std::optional<GrenadeThrowCheck> blocked_grenade_reason;
};

}
