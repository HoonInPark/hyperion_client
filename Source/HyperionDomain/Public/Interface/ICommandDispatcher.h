#pragma once

#include "Core/DomainExport.h"
#include "Replication/PlayerCommand.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API ICommandDispatcher {
 public:
  virtual ~ICommandDispatcher() = default;

  virtual auto DispatchCommand(const PlayerCommand& command) -> bool = 0;
};

} // namespace hyperion::domain
