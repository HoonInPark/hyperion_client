#include "Replication/NullMovementPredictor.h"

namespace hyperion::domain {

auto NullMovementPredictor::PredictLocalPose(
    const LocalPredictionInput& input) const -> EntityPose {
  return input.authoritative_pose;
}

} // namespace hyperion::domain
