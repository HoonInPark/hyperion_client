#pragma once

#include <vector>

#include "Core/DomainIds.h"
#include "Gravity/GravityModel.h"
#include "Interface/ICommandDispatcher.h"
#include "Replication/PlayerCommand.h"
#include "Replication/WorldSnapshot.h"

namespace hyperion::stub {

struct ScenarioEnvironmentDirective {
  domain::GlobalGravityState global_gravity{};
  bool                       force_clear_volumes = false;
};

class LoopbackServerStub final : public domain::ICommandDispatcher {
 public:
  LoopbackServerStub();

  auto DispatchCommand(const domain::PlayerCommand& command) -> bool override;
  auto BuildCurrentSnapshot() const -> domain::WorldSnapshot;
  auto StepAuthoritativeTick(domain::Milliseconds                step_ms,
                             const ScenarioEnvironmentDirective& directive) -> domain::WorldSnapshot;

 private:
  auto FindPlayerMutable(domain::EntityId entity_id) -> domain::PlayerSnapshot*;

  domain::ServerTick   server_tick_    = 1;
  domain::Milliseconds server_time_ms_ = 100;
  domain::VolumeId     next_volume_id_ = 500;

  domain::GlobalGravityState                  global_gravity_{};
  std::vector<domain::PlayerSnapshot>         players_;
  std::vector<domain::AntiGravityVolumeState> anti_gravity_volumes_;
  std::vector<domain::PlayerCommand>          pending_commands_;
};

} // namespace hyperion::stub
