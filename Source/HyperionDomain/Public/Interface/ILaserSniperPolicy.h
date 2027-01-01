#pragma once

#include <cstdint>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Interface/IFactionCombatPolicy.h"
#include "LaserSniper/LaserSniperModel.h"
#include "Replication/WorldSnapshot.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API ILaserSniperPolicy {
 public:
  virtual ~ILaserSniperPolicy() = default;

  virtual auto EvaluateChargeTier(Milliseconds                 charge_elapsed_ms,
                                  std::int32_t                 suit_battery_permille,
                                  const LaserSniperRuleConfig& cfg) const -> LaserChargeTier = 0;

  virtual auto CanChargeLaser(const PlayerSnapshot&        actor,
                              const LaserSniperRuleConfig& cfg,
                              const IFactionCombatPolicy&  faction_policy) const -> LaserChargeCheck = 0;

  virtual auto CanToggleShroud(const PlayerSnapshot& actor,
                               bool                  has_pending_toggle) const -> ShroudToggleCheck = 0;

  virtual auto EvaluateSuitGlow(const SuitLaserState& suit) const -> SuitGlowLevel = 0;

  virtual auto EvaluateThermalSignature(const SuitLaserState&        suit,
                                        const LaserSniperRuleConfig& cfg) const -> ThermalSignatureLevel = 0;

  virtual auto EvaluateThermalDetectionForObserver(ThermalGoggleState           observer_goggles,
                                                   ThermalSignatureLevel        target_signature,
                                                   std::int32_t                 distance_cm,
                                                   const LaserSniperRuleConfig& cfg) const -> ThermalDetectionBand = 0;
};

} // namespace hyperion::domain
