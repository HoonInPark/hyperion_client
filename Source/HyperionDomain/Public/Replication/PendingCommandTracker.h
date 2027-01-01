#pragma once

#include <array>
#include <optional>
#include <vector>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Replication/PlayerCommand.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API PendingCommandTracker final {
 public:
  auto IsPending(DiscreteActionKind kind) const -> bool;

  auto TryBeginAction(DiscreteActionKind kind,
                      InputSequence      sequence,
                      Milliseconds       now_ms,
                      Milliseconds       timeout_ms) -> bool;

  auto CancelAction(DiscreteActionKind kind,
                    InputSequence      sequence) -> void;

  auto ApplyAck(const CommandAck& ack) -> std::optional<PendingActionRecord>;

  auto ExpireStale(Milliseconds now_ms) -> std::vector<PendingActionRecord>;

  auto ClearAll() -> void;

 private:
  auto SlotIndex(DiscreteActionKind kind) const -> std::optional<std::size_t>;

  std::array<std::optional<PendingActionRecord>, 8> pending_slots_{};
};

} // namespace hyperion::domain
