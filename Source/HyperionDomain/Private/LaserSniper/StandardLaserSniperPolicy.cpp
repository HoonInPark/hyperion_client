#include "LaserSniper/StandardLaserSniperPolicy.h"

namespace hyperion::domain {

auto StandardLaserSniperPolicy::EvaluateChargeTier(Milliseconds                 charge_elapsed_ms,
                                                   std::int32_t                 suit_battery_permille,
                                                   const LaserSniperRuleConfig& cfg) const -> LaserChargeTier {
  if (charge_elapsed_ms < cfg.tap_charge_ms || suit_battery_permille < cfg.tap_battery_cost_permille) {
    return LaserChargeTier::Idle;
  }

  if (charge_elapsed_ms >= cfg.full_charge_ms && suit_battery_permille >= cfg.full_charge_min_battery_permille && suit_battery_permille >= cfg.full_battery_cost_permille) {
    return LaserChargeTier::Full;
  }

  if (charge_elapsed_ms >= cfg.mid_charge_ms && suit_battery_permille >= cfg.mid_battery_cost_permille) {
    return LaserChargeTier::Mid;
  }

  return LaserChargeTier::Tap;
}

auto StandardLaserSniperPolicy::CanChargeLaser(const PlayerSnapshot&        actor,
                                               const LaserSniperRuleConfig& cfg,
                                               const IFactionCombatPolicy&  faction_policy) const -> LaserChargeCheck {
  if (actor.lifecycle != CombatantLifecycle::Alive) {
    return LaserChargeCheck::ActorNotAlive;
  }

  if (actor.suit_laser.shroud_state == OpticalShroudState::ForcedAutoVent || actor.suit_laser.auto_vent_remaining_ms > 0) {
    return LaserChargeCheck::ForcedAutoVentCooldown;
  }

  const BiometricWeaponState* helios = nullptr;
  for (const BiometricWeaponState& weapon : actor.biometric_weapons) {
    if (weapon.category == WeaponCategory::HeliosLaserSniper) {
      helios = &weapon;
      break;
    }
  }

  if (helios == nullptr) {
    return LaserChargeCheck::WeaponNotAvailable;
  }

  const WeaponUseCheck use_check = faction_policy.CanEquipOrUseWeapon(actor.faction, actor.entity_id, actor.lifecycle, *helios);
  if (use_check == WeaponUseCheck::WeaponBricked) {
    return LaserChargeCheck::WeaponBricked;
  }
  if (use_check == WeaponUseCheck::BiometricLockedDenied) {
    return LaserChargeCheck::WeaponBiometricLocked;
  }

  if (actor.suit_laser.suit_battery_permille < cfg.tap_battery_cost_permille) {
    return LaserChargeCheck::SuitBatteryTooLowForCharge;
  }

  return LaserChargeCheck::Allowed;
}

auto StandardLaserSniperPolicy::CanToggleShroud(const PlayerSnapshot& actor,
                                                bool                  has_pending_toggle) const -> ShroudToggleCheck {
  if (has_pending_toggle) {
    return ShroudToggleCheck::RequestPending;
  }

  if (actor.lifecycle != CombatantLifecycle::Alive) {
    return ShroudToggleCheck::ActorNotAlive;
  }

  if (actor.suit_laser.shroud_state == OpticalShroudState::ForcedAutoVent || actor.suit_laser.auto_vent_remaining_ms > 0) {
    return ShroudToggleCheck::ForcedAutoVentLocked;
  }

  return ShroudToggleCheck::Allowed;
}

auto StandardLaserSniperPolicy::EvaluateSuitGlow(const SuitLaserState& suit) const -> SuitGlowLevel {
  if (suit.shroud_state == OpticalShroudState::Covered) {
    return SuitGlowLevel::ShroudSuppressed;
  }

  switch (suit.charge_tier) {
    case LaserChargeTier::Idle:
      return SuitGlowLevel::Dark;
    case LaserChargeTier::Tap:
      return SuitGlowLevel::DimConduit;
    case LaserChargeTier::Mid:
      return SuitGlowLevel::BrightCore;
    case LaserChargeTier::Full:
      return SuitGlowLevel::BlindingFullSuit;
  }

  return SuitGlowLevel::Dark;
}

auto StandardLaserSniperPolicy::EvaluateThermalSignature(const SuitLaserState&        suit,
                                                         const LaserSniperRuleConfig& cfg) const -> ThermalSignatureLevel {
  if (suit.shroud_state == OpticalShroudState::ForcedAutoVent || suit.thermal_load_permille >= cfg.thermal_spike_threshold_permille) {
    return ThermalSignatureLevel::ThermalSpikeOverheated;
  }

  if ((suit.shroud_state == OpticalShroudState::Covered && suit.charge_tier != LaserChargeTier::Idle) || suit.charge_tier == LaserChargeTier::Mid || suit.charge_tier == LaserChargeTier::Full ||
      suit.thermal_load_permille >= 200) {
    return ThermalSignatureLevel::Warm;
  }

  return ThermalSignatureLevel::Ambient;
}

auto StandardLaserSniperPolicy::EvaluateThermalDetectionForObserver(ThermalGoggleState           observer_goggles,
                                                                    ThermalSignatureLevel        target_signature,
                                                                    std::int32_t                 distance_cm,
                                                                    const LaserSniperRuleConfig& cfg) const -> ThermalDetectionBand {
  if (observer_goggles != ThermalGoggleState::Active) {
    return ThermalDetectionBand::Undetected;
  }

  if (target_signature != ThermalSignatureLevel::ThermalSpikeOverheated) {
    return ThermalDetectionBand::Undetected;
  }

  if (distance_cm <= cfg.thermal_clear_range_cm) {
    return ThermalDetectionBand::ClearSilhouette;
  }

  if (distance_cm <= cfg.thermal_beacon_range_cm) {
    return ThermalDetectionBand::BrightBeacon;
  }

  return ThermalDetectionBand::FaintResidual;
}

} // namespace hyperion::domain
