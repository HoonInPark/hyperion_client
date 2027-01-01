#pragma once

#include <cstddef>
#include <ostream>
#include <string_view>

#include "Interface/IDomainEventSink.h"
#include "Replication/PlayerCommand.h"
#include "Replication/WorldSnapshot.h"
#include "Session/WorldRenderView.h"

namespace hyperion::stub {

class StubLogSink final : public domain::IDomainEventSink {
 public:
  explicit StubLogSink(std::ostream& out);

  auto OnDomainEvent(const domain::DomainEvent& event) -> void override;

  auto LogStageBanner(std::string_view stage_title) -> void;
  auto LogSnapshotIngested(const domain::WorldSnapshot& snapshot,
                           domain::SnapshotIngestResult result) -> void;
  auto LogCommandSubmission(const domain::CommandSubmissionResult& result) -> void;
  auto LogRenderView(const domain::WorldRenderView& view) -> void;
  auto GetEventCount() const -> std::size_t;

 private:
  std::ostream& out_;
  std::size_t   event_count_ = 0;
};

} // namespace hyperion::stub
