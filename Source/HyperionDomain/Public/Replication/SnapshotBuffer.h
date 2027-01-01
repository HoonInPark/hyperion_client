#pragma once

#include <cstddef>
#include <deque>
#include <optional>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Replication/WorldSnapshot.h"

namespace hyperion::domain {

struct HYPERIONDOMAIN_API SampledSnapshotPair {
  WorldSnapshot from{};
  WorldSnapshot to{};
  float         alpha = 0.0f;
};

class HYPERIONDOMAIN_API SnapshotBuffer final {
 public:
  explicit SnapshotBuffer(std::size_t max_snapshots = 64);

  auto Push(const WorldSnapshot& snapshot) -> SnapshotIngestResult;
  auto Sample(Milliseconds render_time_ms) const -> std::optional<SampledSnapshotPair>;
  auto Latest() const -> std::optional<WorldSnapshot>;
  auto OldestTimeMs() const -> std::optional<Milliseconds>;
  auto LatestTimeMs() const -> std::optional<Milliseconds>;
  auto Size() const -> std::size_t;
  auto SetCapacity(std::size_t max_snapshots) -> void;
  auto Clear() -> void;

 private:
  std::size_t max_snapshots_ = 64;

  std::deque<WorldSnapshot> snapshots_;
};

} // namespace hyperion::domain
