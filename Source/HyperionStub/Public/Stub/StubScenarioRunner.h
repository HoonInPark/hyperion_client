#pragma once

#include <cstddef>
#include <ostream>

namespace hyperion::stub {

struct StubScenarioSummary {
  std::size_t ticks_ingested            = 0;
  std::size_t commands_sent             = 0;
  std::size_t duplicate_actions_blocked = 0;
  std::size_t stale_snapshots_ignored   = 0;
  std::size_t domain_events_logged      = 0;
  std::size_t render_views_built        = 0;
};

class StubScenarioRunner final {
 public:
  explicit StubScenarioRunner(std::ostream& out);

  auto RunDefaultScenario() -> StubScenarioSummary;
  auto RunAsymmetricMultiplayerScenario() -> StubScenarioSummary;

 private:
  std::ostream& out_;
};

} // namespace hyperion::stub
