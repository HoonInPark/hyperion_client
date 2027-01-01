#pragma once

#include "Core/DomainExport.h"
#include "Interface/ICapturePolicy.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API StandardCapturePolicy final : public ICapturePolicy {
 public:
  auto CanBeginBiometricCapture(const PlayerSnapshot&    actor,
                                const PlayerSnapshot&    target,
                                std::int32_t             distance_cm,
                                bool                     has_pending_capture,
                                const CaptureRuleConfig& cfg) const -> CaptureActionCheck override;

  auto CanBeginAllyRescue(const PlayerSnapshot&    actor,
                          const PlayerSnapshot&    target,
                          std::int32_t             distance_cm,
                          bool                     has_pending_rescue,
                          const CaptureRuleConfig& cfg) const -> RescueActionCheck override;

  auto ClassifyExtractionStage(std::int32_t       progress_permille,
                               CombatantLifecycle target_lifecycle) const -> BiometricExtractionStage override;
};

} // namespace hyperion::domain
