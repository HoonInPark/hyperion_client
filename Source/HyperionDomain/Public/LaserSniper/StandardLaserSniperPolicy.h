#pragma once

#include "Core/DomainExport.h"
#include "Interface/ILaserSniperPolicy.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API StandardLaserSniperPolicy final : public ILaserSniperPolicy {
 public:
  auto EvaluateChargeTier(Milliseconds                 charge_elapsed_ms,
                          std::int32_t                 suit_battery_permille,
                          const LaserSniperRuleConfig& cfg) const -> LaserChargeTier override;

  auto CanChargeLaser(const PlayerSnapshot&        actor,
                      const LaserSniperRuleConfig& cfg,
                      const IFactionCombatPolicy&  faction_policy) const -> LaserChargeCheck override;

  auto CanToggleShroud(const PlayerSnapshot& actor,
                       bool                  has_pending_toggle) const -> ShroudToggleCheck override;

  auto EvaluateSuitGlow(const SuitLaserState& suit) const -> SuitGlowLevel override;

  auto EvaluateThermalSignature(const SuitLaserState&        suit,
                                const LaserSniperRuleConfig& cfg) const -> ThermalSignatureLevel override;

  auto EvaluateThermalDetectionForObserver(ThermalGoggleState           observer_goggles,
                                           ThermalSignatureLevel        target_signature,
                                           std::int32_t                 distance_cm,
                                           const LaserSniperRuleConfig& cfg) const -> ThermalDetectionBand override;
};

} // namespace hyperion::domain
