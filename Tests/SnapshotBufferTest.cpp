#include "Replication/SnapshotBuffer.h"
#include "TestHarness.h"

using namespace hyperion::domain;

namespace {

auto MakeSnapshot(ServerTick   tick,
                  Milliseconds time_ms) -> WorldSnapshot {
  WorldSnapshot snap{};
  snap.server_tick    = tick;
  snap.server_time_ms = time_ms;
  return snap;
}

} // namespace

HYPERION_TEST(EmptyAndStaleRejection) {
  SnapshotBuffer buffer(4);
  EXPECT_FALSE(buffer.Sample(100).has_value());
  EXPECT_FALSE(buffer.Latest().has_value());
  EXPECT_EQ(buffer.Size(), 0ULL);

  EXPECT_EQ(buffer.Push(MakeSnapshot(kInvalidServerTick, 100)), SnapshotIngestResult::IgnoredStale);
  EXPECT_EQ(buffer.Push(MakeSnapshot(10, 100)), SnapshotIngestResult::Accepted);
  EXPECT_EQ(buffer.Push(MakeSnapshot(10, 120)), SnapshotIngestResult::IgnoredStale);
  EXPECT_EQ(buffer.Push(MakeSnapshot(9, 130)), SnapshotIngestResult::IgnoredStale);
  EXPECT_EQ(buffer.Push(MakeSnapshot(11, 90)), SnapshotIngestResult::IgnoredStale);
  EXPECT_EQ(buffer.Size(), 1ULL);
}

HYPERION_TEST(CapacityEvictionAndBoundaryClamping) {
  SnapshotBuffer buffer(2);
  EXPECT_EQ(buffer.Push(MakeSnapshot(1, 100)), SnapshotIngestResult::Accepted);
  EXPECT_EQ(buffer.Push(MakeSnapshot(2, 200)), SnapshotIngestResult::Accepted);
  EXPECT_EQ(buffer.Push(MakeSnapshot(3, 300)), SnapshotIngestResult::Accepted);
  EXPECT_EQ(buffer.Size(), 2ULL);
  EXPECT_EQ(buffer.OldestTimeMs().value(), 200);
  EXPECT_EQ(buffer.LatestTimeMs().value(), 300);

  const auto early = buffer.Sample(50);
  EXPECT_TRUE(early.has_value());
  EXPECT_EQ(early->from.server_tick, 2ULL);
  EXPECT_EQ(early->to.server_tick, 2ULL);
  EXPECT_NEAR(early->alpha, 0.0f, 1e-5f);

  const auto late = buffer.Sample(999);
  EXPECT_TRUE(late.has_value());
  EXPECT_EQ(late->from.server_tick, 3ULL);
  EXPECT_EQ(late->to.server_tick, 3ULL);
  EXPECT_NEAR(late->alpha, 1.0f, 1e-5f);

  const auto mid = buffer.Sample(225);
  EXPECT_TRUE(mid.has_value());
  EXPECT_EQ(mid->from.server_tick, 2ULL);
  EXPECT_EQ(mid->to.server_tick, 3ULL);
  EXPECT_NEAR(mid->alpha, 0.25f, 1e-5f);

  buffer.Clear();
  EXPECT_EQ(buffer.Size(), 0ULL);
}

auto main() -> int { return hyperion::test::RunAllTests(); }
