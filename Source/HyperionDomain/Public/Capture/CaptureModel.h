#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Faction/FactionModel.h"

namespace hyperion::domain {

enum class BiometricExtractionStage : std::uint8_t {
  Idle,
  PulseSync,
  IrisScan,
  NeuralClone,
  Completed,
  AbortedBricked,
};

enum class ZeroGTetherState : std::uint8_t {
  Detached,
  Tethered,
};

enum class CaptureActionCheck : std::uint8_t {
  Allowed,
  NotHackerRole,
  TargetNotCoalition,
  TargetNotCapturable,
  TargetAlreadyEliminated,
  OutOfRange,
  AlreadyCapturedByOther,
  NoBiometricWeaponAvailable,
  ActorNotAlive,
  RequestPending,
};

enum class RescueActionCheck : std::uint8_t {
  Allowed,
  NotSameFaction,
  TargetNotRescuable,
  OutOfRange,
  ActorNotAlive,
  RequestPending,
};

struct HYPERIONDOMAIN_API CaptureStatusSnapshot {
  EntityId                 captor_hacker_id             = kInvalidEntityId;
  EntityId                 rescuer_ally_id              = kInvalidEntityId;
  Milliseconds             bleedout_remaining_ms        = 0;
  WeaponCategory           extracting_weapon            = WeaponCategory::AntiGravityGrenade;
  BiometricExtractionStage extraction_stage             = BiometricExtractionStage::Idle;
  std::int32_t             extraction_progress_permille = 0;
  std::int32_t             rescue_progress_permille     = 0;
  ZeroGTetherState         tether_state                 = ZeroGTetherState::Detached;
};

struct HYPERIONDOMAIN_API CaptureRuleConfig {
  std::int32_t capture_max_range_cm      = 220;
  std::int32_t capture_break_range_cm    = 260;
  std::int32_t rescue_max_range_cm       = 220;
  Milliseconds dbno_bleedout_duration_ms = 45000;
  Milliseconds lifter_unlock_duration_ms = 6000;
  Milliseconds helios_unlock_duration_ms = 8500;
  float        dbno_crawl_input_scale    = 0.25f;
};

} // namespace hyperion::domain
