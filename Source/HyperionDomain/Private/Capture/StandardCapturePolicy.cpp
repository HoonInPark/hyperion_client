#include "Capture/StandardCapturePolicy.h"

namespace hyperion::domain {

auto StandardCapturePolicy::CanBeginBiometricCapture(const PlayerSnapshot&    actor,
                                                     const PlayerSnapshot&    target,
                                                     std::int32_t             distance_cm,
                                                     bool                     has_pending_capture,
                                                     const CaptureRuleConfig& cfg) const -> CaptureActionCheck {
  if (has_pending_capture) {
    return CaptureActionCheck::RequestPending;
  }

  if (actor.lifecycle != CombatantLifecycle::Alive) {
    return CaptureActionCheck::ActorNotAlive;
  }

  if (actor.faction != FactionKind::Rebel || actor.role != CombatantRole::Hacker) {
    return CaptureActionCheck::NotHackerRole;
  }

  if (target.faction != FactionKind::Coalition) {
    return CaptureActionCheck::TargetNotCoalition;
  }

  if (target.lifecycle == CombatantLifecycle::Eliminated) {
    return CaptureActionCheck::TargetAlreadyEliminated;
  }

  if (target.lifecycle != CombatantLifecycle::DownedDbno && target.lifecycle != CombatantLifecycle::Captured) {
    return CaptureActionCheck::TargetNotCapturable;
  }

  if (target.capture_status.captor_hacker_id != kInvalidEntityId && target.capture_status.captor_hacker_id != actor.entity_id) {
    return CaptureActionCheck::AlreadyCapturedByOther;
  }

  if (distance_cm > cfg.capture_max_range_cm) {
    return CaptureActionCheck::OutOfRange;
  }

  bool has_extractable_weapon = false;
  for (const BiometricWeaponState& weapon : target.biometric_weapons) {
    const bool is_advanced = (weapon.category == WeaponCategory::AntiGravityGrenade) || (weapon.category == WeaponCategory::HeliosLaserSniper);
    if (is_advanced && (weapon.lock_phase == BiometricLockPhase::BiometricLocked || weapon.lock_phase == BiometricLockPhase::Unlocking)) {
      has_extractable_weapon = true;
      break;
    }
  }

  if (!has_extractable_weapon) {
    return CaptureActionCheck::NoBiometricWeaponAvailable;
  }

  return CaptureActionCheck::Allowed;
}

auto StandardCapturePolicy::CanBeginAllyRescue(const PlayerSnapshot&    actor,
                                               const PlayerSnapshot&    target,
                                               std::int32_t             distance_cm,
                                               bool                     has_pending_rescue,
                                               const CaptureRuleConfig& cfg) const -> RescueActionCheck {
  if (has_pending_rescue) {
    return RescueActionCheck::RequestPending;
  }

  if (actor.lifecycle != CombatantLifecycle::Alive) {
    return RescueActionCheck::ActorNotAlive;
  }

  if (actor.faction != target.faction || actor.entity_id == target.entity_id) {
    return RescueActionCheck::NotSameFaction;
  }

  if (target.lifecycle != CombatantLifecycle::DownedDbno && target.lifecycle != CombatantLifecycle::Captured) {
    return RescueActionCheck::TargetNotRescuable;
  }

  if (distance_cm > cfg.rescue_max_range_cm) {
    return RescueActionCheck::OutOfRange;
  }

  return RescueActionCheck::Allowed;
}

auto StandardCapturePolicy::ClassifyExtractionStage(std::int32_t       progress_permille,
                                                    CombatantLifecycle target_lifecycle) const -> BiometricExtractionStage {
  if (target_lifecycle == CombatantLifecycle::Eliminated) {
    return BiometricExtractionStage::AbortedBricked;
  }

  if (progress_permille <= 0) {
    return BiometricExtractionStage::Idle;
  }

  if (progress_permille < 340) {
    return BiometricExtractionStage::PulseSync;
  }

  if (progress_permille < 670) {
    return BiometricExtractionStage::IrisScan;
  }

  if (progress_permille < 1000) {
    return BiometricExtractionStage::NeuralClone;
  }

  return BiometricExtractionStage::Completed;
}

} // namespace hyperion::domain
