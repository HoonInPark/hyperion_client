#include "Replication/PendingCommandTracker.h"
#include "TestHarness.h"

using namespace hyperion::domain;

HYPERION_TEST(DuplicateLockConcurrentActionsAndAckClearing) {
  PendingCommandTracker tracker;

  EXPECT_FALSE(tracker.TryBeginAction(
      DiscreteActionKind::ReloadThrusterCartridge,
      kInvalidInputSequence,
      100,
      1000));
  EXPECT_TRUE(tracker.TryBeginAction(
      DiscreteActionKind::ReloadThrusterCartridge,
      5,
      100,
      1000));
  EXPECT_FALSE(tracker.TryBeginAction(
      DiscreteActionKind::ReloadThrusterCartridge,
      6,
      150,
      1000));
  EXPECT_TRUE(tracker.TryBeginAction(
      DiscreteActionKind::ThrowAntiGravityGrenade,
      7,
      150,
      1000));
  EXPECT_TRUE(tracker.TryBeginAction(
      DiscreteActionKind::ReloadWeapon,
      8,
      160,
      1000));
  EXPECT_TRUE(tracker.TryBeginAction(
      DiscreteActionKind::FireWeapon,
      9,
      170,
      1000));
  EXPECT_TRUE(tracker.TryBeginAction(
      DiscreteActionKind::ThrusterManeuver,
      10,
      180,
      1000));

  EXPECT_TRUE(tracker.IsPending(DiscreteActionKind::ReloadThrusterCartridge));
  EXPECT_TRUE(tracker.IsPending(DiscreteActionKind::ThrowAntiGravityGrenade));
  EXPECT_TRUE(tracker.IsPending(DiscreteActionKind::ReloadWeapon));
  EXPECT_TRUE(tracker.IsPending(DiscreteActionKind::FireWeapon));
  EXPECT_TRUE(tracker.IsPending(DiscreteActionKind::ThrusterManeuver));

  const auto too_early_ack = tracker.ApplyAck(CommandAck{
      4,
      DiscreteActionKind::ReloadThrusterCartridge,
      CommandRejectionReason::None});
  EXPECT_FALSE(too_early_ack.has_value());

  const auto cleared_reload = tracker.ApplyAck(CommandAck{
      5,
      DiscreteActionKind::ReloadThrusterCartridge,
      CommandRejectionReason::None});
  EXPECT_TRUE(cleared_reload.has_value());
  EXPECT_EQ(cleared_reload->request_sequence, 5ULL);
  EXPECT_FALSE(tracker.IsPending(DiscreteActionKind::ReloadThrusterCartridge));
  EXPECT_TRUE(tracker.IsPending(DiscreteActionKind::ReloadWeapon));

  tracker.ClearAll();
  EXPECT_FALSE(tracker.IsPending(DiscreteActionKind::ReloadWeapon));
  EXPECT_FALSE(tracker.IsPending(DiscreteActionKind::FireWeapon));
  EXPECT_FALSE(tracker.IsPending(DiscreteActionKind::ThrusterManeuver));
}

HYPERION_TEST(CancelRollbackAndTimeoutExpiration) {
  PendingCommandTracker tracker;

  EXPECT_TRUE(tracker.TryBeginAction(
      DiscreteActionKind::ThrowAntiGravityGrenade,
      10,
      500,
      300));
  tracker.CancelAction(DiscreteActionKind::ThrowAntiGravityGrenade, 99);
  EXPECT_TRUE(tracker.IsPending(DiscreteActionKind::ThrowAntiGravityGrenade));

  tracker.CancelAction(DiscreteActionKind::ThrowAntiGravityGrenade, 10);
  EXPECT_FALSE(tracker.IsPending(DiscreteActionKind::ThrowAntiGravityGrenade));

  EXPECT_TRUE(tracker.TryBeginAction(
      DiscreteActionKind::ReloadThrusterCartridge,
      11,
      500,
      300));
  EXPECT_TRUE(tracker.ExpireStale(799).empty());
  const auto expired = tracker.ExpireStale(800);
  EXPECT_EQ(expired.size(), 1ULL);
  EXPECT_EQ(expired[0].action_kind, DiscreteActionKind::ReloadThrusterCartridge);
  EXPECT_EQ(expired[0].request_sequence, 11ULL);
  EXPECT_FALSE(tracker.IsPending(DiscreteActionKind::ReloadThrusterCartridge));
}

auto main() -> int {
  return hyperion::test::RunAllTests();
}
