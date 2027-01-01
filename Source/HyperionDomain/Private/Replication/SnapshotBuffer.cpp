#include "Replication/SnapshotBuffer.h"

#include "Core/Math.h"

namespace hyperion::domain {

SnapshotBuffer::SnapshotBuffer(std::size_t max_snapshots)
    : max_snapshots_(max_snapshots < 1 ? 1 : max_snapshots) {}

auto SnapshotBuffer::Push(const WorldSnapshot& snapshot) -> SnapshotIngestResult {
  if (snapshot.server_tick == kInvalidServerTick) {
    return SnapshotIngestResult::IgnoredStale;
  }

  if (!snapshots_.empty()) {
    const WorldSnapshot& back = snapshots_.back();
    if (snapshot.server_tick <= back.server_tick || snapshot.server_time_ms < back.server_time_ms) {
      return SnapshotIngestResult::IgnoredStale;
    }
  }

  snapshots_.push_back(snapshot);
  while (snapshots_.size() > max_snapshots_) {
    snapshots_.pop_front();
  }

  return SnapshotIngestResult::Accepted;
}

auto SnapshotBuffer::Sample(Milliseconds render_time_ms) const -> std::optional<SampledSnapshotPair> {
  if (snapshots_.empty()) {
    return std::nullopt;
  }

  if (snapshots_.size() == 1 || render_time_ms <= snapshots_.front().server_time_ms) {
    return SampledSnapshotPair{snapshots_.front(), snapshots_.front(), 0.0f};
  }

  if (render_time_ms >= snapshots_.back().server_time_ms) {
    return SampledSnapshotPair{snapshots_.back(), snapshots_.back(), 1.0f};
  }

  for (std::size_t idx = 1; idx < snapshots_.size(); ++idx) {
    const WorldSnapshot& from = snapshots_[idx - 1];
    const WorldSnapshot& to   = snapshots_[idx];
    if (render_time_ms < from.server_time_ms || render_time_ms > to.server_time_ms) {
      continue;
    }

    const Milliseconds span  = to.server_time_ms - from.server_time_ms;
    const float        alpha = (span > 0)
                                   ? Clamp01(static_cast<float>(render_time_ms - from.server_time_ms) /
                                             static_cast<float>(span))
                                   : 1.0f;
    return SampledSnapshotPair{from, to, alpha};
  }

  return SampledSnapshotPair{snapshots_.back(), snapshots_.back(), 1.0f};
}

auto SnapshotBuffer::Latest() const -> std::optional<WorldSnapshot> {
  if (snapshots_.empty()) {
    return std::nullopt;
  }
  return snapshots_.back();
}

auto SnapshotBuffer::OldestTimeMs() const -> std::optional<Milliseconds> {
  if (snapshots_.empty()) {
    return std::nullopt;
  }
  return snapshots_.front().server_time_ms;
}

auto SnapshotBuffer::LatestTimeMs() const -> std::optional<Milliseconds> {
  if (snapshots_.empty()) {
    return std::nullopt;
  }
  return snapshots_.back().server_time_ms;
}

auto SnapshotBuffer::Size() const -> std::size_t {
  return snapshots_.size();
}

auto SnapshotBuffer::SetCapacity(std::size_t max_snapshots) -> void {
  max_snapshots_ = max_snapshots < 1 ? 1 : max_snapshots;
  while (snapshots_.size() > max_snapshots_) {
    snapshots_.pop_front();
  }
}

auto SnapshotBuffer::Clear() -> void {
  snapshots_.clear();
}

} // namespace hyperion::domain
