#pragma once

#include "Core/DomainExport.h"
#include "Interface/IMovementPredictor.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API NullMovementPredictor final : public IMovementPredictor {
 public:
  auto PredictLocalPose(
      const LocalPredictionInput& input) const -> EntityPose override;
};

} // namespace hyperion::domain
