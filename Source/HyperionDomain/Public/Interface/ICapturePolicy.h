#pragma once

#include <cstdint>

#include "AntiGravity/AntiGravityModel.h"
#include "Capture/CaptureModel.h"
#include "Core/DomainExport.h"
#include "Replication/WorldSnapshot.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API ICapturePolicy {
 public:
  virtual ~ICapturePolicy() = default;

  virtual auto CanBeginBiometricCapture(const PlayerSnapshot&    actor,
                                        const PlayerSnapshot&    target,
                                        std::int32_t             distance_cm,
                                        bool                     has_pending_capture,
                                        const CaptureRuleConfig& cfg) const -> CaptureActionCheck = 0;

  virtual auto CanBeginAllyRescue(const PlayerSnapshot&    actor,
                                  const PlayerSnapshot&    target,
                                  std::int32_t             distance_cm,
                                  bool                     has_pending_rescue,
                                  const CaptureRuleConfig& cfg) const -> RescueActionCheck = 0;

  virtual auto ClassifyExtractionStage(std::int32_t       progress_permille,
                                       CombatantLifecycle target_lifecycle) const -> BiometricExtractionStage = 0;
};

} // namespace hyperion::domain
