#pragma once

#include "Core/DomainExport.h"
#include "Replication/DomainEvent.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API IDomainEventSink {
 public:
  virtual ~IDomainEventSink() = default;

  virtual auto OnDomainEvent(const DomainEvent& event) -> void = 0;
};

} // namespace hyperion::domain
