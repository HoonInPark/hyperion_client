#pragma once

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Gravity/GravityModel.h"
#include "Locomotion/LocomotionModel.h"
#include "Replication/WorldSnapshot.h"

namespace hyperion::domain {

struct HYPERIONDOMAIN_API LocalPredictionInput {
  EntityId         local_entity_id    = kInvalidEntityId;
  ServerTick       authoritative_tick = kInvalidServerTick;
  Milliseconds     render_time_ms     = 0;
  EntityPose       authoritative_pose{};
  ControlMode      control_mode = ControlMode::Grounded;
  EffectiveGravity effective_gravity{};
};

class HYPERIONDOMAIN_API IMovementPredictor {
 public:
  virtual ~IMovementPredictor() = default;

  virtual auto PredictLocalPose(
      const LocalPredictionInput& input) const -> EntityPose = 0;
};

} // namespace hyperion::domain
