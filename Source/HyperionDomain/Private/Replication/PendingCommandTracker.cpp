#include "Replication/PendingCommandTracker.h"

namespace hyperion::domain {

auto PendingCommandTracker::SlotIndex(DiscreteActionKind kind) const -> std::optional<std::size_t> {
  const std::size_t idx = static_cast<std::size_t>(kind);
  if (idx >= pending_slots_.size()) {
    return std::nullopt;
  }
  return idx;
}

auto PendingCommandTracker::IsPending(DiscreteActionKind kind) const -> bool {
  const std::optional<std::size_t> idx = SlotIndex(kind);
  if (!idx.has_value()) {
    return false;
  }
  return pending_slots_[idx.value()].has_value();
}

auto PendingCommandTracker::TryBeginAction(DiscreteActionKind kind,
                                           InputSequence      sequence,
                                           Milliseconds       now_ms,
                                           Milliseconds       timeout_ms) -> bool {
  if (sequence == kInvalidInputSequence) {
    return false;
  }

  const std::optional<std::size_t> idx = SlotIndex(kind);
  if (!idx.has_value()) {
    return false;
  }

  if (pending_slots_[idx.value()].has_value()) {
    return false;
  }

  const Milliseconds safe_timeout = timeout_ms < 0 ? 0 : timeout_ms;
  pending_slots_[idx.value()]     = PendingActionRecord{
      kind,
      sequence,
      now_ms,
      now_ms + safe_timeout,
  };
  return true;
}

auto PendingCommandTracker::CancelAction(DiscreteActionKind kind,
                                         InputSequence      sequence) -> void {
  const std::optional<std::size_t> idx = SlotIndex(kind);
  if (!idx.has_value() || !pending_slots_[idx.value()].has_value()) {
    return;
  }

  if (pending_slots_[idx.value()]->request_sequence == sequence) {
    pending_slots_[idx.value()].reset();
  }
}

auto PendingCommandTracker::ApplyAck(const CommandAck& ack) -> std::optional<PendingActionRecord> {
  const std::optional<std::size_t> idx = SlotIndex(ack.action_kind);
  if (!idx.has_value() || !pending_slots_[idx.value()].has_value()) {
    return std::nullopt;
  }

  if (pending_slots_[idx.value()]->request_sequence > ack.acknowledged_sequence) {
    return std::nullopt;
  }

  const PendingActionRecord cleared = pending_slots_[idx.value()].value();
  pending_slots_[idx.value()].reset();
  return cleared;
}

auto PendingCommandTracker::ExpireStale(Milliseconds now_ms) -> std::vector<PendingActionRecord> {
  std::vector<PendingActionRecord> expired;
  for (std::optional<PendingActionRecord>& slot : pending_slots_) {
    if (!slot.has_value()) {
      continue;
    }

    if (now_ms >= slot->expires_at_ms) {
      expired.push_back(slot.value());
      slot.reset();
    }
  }
  return expired;
}

auto PendingCommandTracker::ClearAll() -> void {
  for (std::optional<PendingActionRecord>& slot : pending_slots_) {
    slot.reset();
  }
}

} // namespace hyperion::domain
