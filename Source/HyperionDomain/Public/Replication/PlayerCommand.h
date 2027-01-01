#pragma once

#include <cstdint>
#include <optional>

#include "AntiGravity/AntiGravityModel.h"
#include "Capture/CaptureModel.h"
#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"
#include "Faction/FactionModel.h"
#include "LaserSniper/LaserSniperModel.h"
#include "Locomotion/LocomotionModel.h"
#include "Thruster/ThrusterModel.h"

namespace hyperion::domain {

enum class DiscreteActionKind : std::uint8_t {
  ReloadThrusterCartridge = 0,
  ThrowAntiGravityGrenade = 1,
  FireWeapon              = 2,
  ReloadWeapon            = 3,
  ThrusterManeuver        = 4,
  BeginBiometricCapture   = 5,
  BeginAllyRescue         = 6,
  ToggleOpticalShroud     = 7,
};

enum class CommandRejectionReason : std::uint8_t {
  None                 = 0,
  InvalidControlMode   = 1,
  InsufficientResource = 2,
  OnCooldown           = 3,
  DuplicateSequence    = 4,
  OutOfSyncTick        = 5,
  InvalidTimestamp     = 6,
  ActorEliminated      = 7,
  ServerDenied         = 8,
};

enum class CommandDispatchStatus : std::uint8_t {
  Sent,
  NoAuthoritativeSnapshot,
  ActorEliminated,
  DispatcherMissing,
  DispatchFailed,
};

struct HYPERIONDOMAIN_API CommandAck {
  InputSequence          acknowledged_sequence = kInvalidInputSequence;
  DiscreteActionKind     action_kind           = DiscreteActionKind::ReloadThrusterCartridge;
  CommandRejectionReason rejection_reason      = CommandRejectionReason::None;
};

struct HYPERIONDOMAIN_API PendingActionRecord {
  DiscreteActionKind action_kind      = DiscreteActionKind::ReloadThrusterCartridge;
  InputSequence      request_sequence = kInvalidInputSequence;
  Milliseconds       sent_at_ms       = 0;
  Milliseconds       expires_at_ms    = 0;
};

struct HYPERIONDOMAIN_API PlayerCommand {
  InputSequence          sequence              = kInvalidInputSequence;
  ServerTick             ack_server_tick       = kInvalidServerTick;
  Milliseconds           client_timestamp_ms   = 0;
  EntityId               sender_entity_id      = kInvalidEntityId;
  ControlMode            expected_control_mode = ControlMode::Grounded;
  LookAngles             look_angles{};
  Quat                   orientation{};
  Vec3                   aim_origin_cm{};
  Vec3                   aim_direction{1.0f, 0.0f, 0.0f};
  SanitizedMovementInput movement{};
  ThrusterManeuver       thruster_maneuver                    = ThrusterManeuver::Translate;
  Milliseconds           thruster_duration_ms                 = 0;
  WeaponId               weapon_id                            = 1;
  bool                   fire_requested                       = false;
  bool                   reload_weapon_requested              = false;
  bool                   reload_thruster_requested            = false;
  bool                   throw_anti_gravity_grenade_requested = false;
  EntityId               interaction_target_id                = kInvalidEntityId;
  bool                   begin_biometric_capture_requested    = false;
  bool                   begin_ally_rescue_requested          = false;
  bool                   laser_charge_held                    = false;
  bool                   toggle_optical_shroud_requested      = false;
  bool                   toggle_thermal_goggles_requested     = false;
};

struct HYPERIONDOMAIN_API CommandSubmissionResult {
  CommandDispatchStatus                 status = CommandDispatchStatus::NoAuthoritativeSnapshot;
  std::optional<PlayerCommand>          dispatched_command;
  std::optional<ThrusterReloadCheck>    blocked_reload_reason;
  std::optional<GrenadeThrowCheck>      blocked_grenade_reason;
  std::optional<CommandRejectionReason> blocked_weapon_reload_reason;
  std::optional<CaptureActionCheck>     blocked_capture_reason;
  std::optional<RescueActionCheck>      blocked_rescue_reason;
  std::optional<LaserChargeCheck>       blocked_laser_charge_reason;
  std::optional<ShroudToggleCheck>      blocked_shroud_reason;
  std::optional<WeaponUseCheck>         blocked_weapon_use_reason;
};

} // namespace hyperion::domain
