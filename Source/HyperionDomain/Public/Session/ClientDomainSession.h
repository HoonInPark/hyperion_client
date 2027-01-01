#pragma once

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "Core/DomainExport.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"
#include "Interface/IAntiGravityPolicy.h"
#include "Interface/ICommandDispatcher.h"
#include "Interface/IDomainEventSink.h"
#include "Interface/IGravityPolicy.h"
#include "Interface/ILocomotionModePolicy.h"
#include "Interface/IMovementPredictor.h"
#include "Interface/IThrusterPolicy.h"
#include "Replication/DomainEvent.h"
#include "Replication/PendingCommandTracker.h"
#include "Replication/PlayerCommand.h"
#include "Replication/SnapshotBuffer.h"
#include "Replication/WorldSnapshot.h"
#include "Session/ClientSessionConfig.h"
#include "Session/MatchConfig.h"
#include "Session/WorldRenderView.h"

namespace hyperion::domain {

class HYPERIONDOMAIN_API ClientDomainSession final {
 public:
  ClientDomainSession(
      EntityId local_player_id,
      ClientSessionConfig config,
      std::shared_ptr<ICommandDispatcher> command_dispatcher,
      std::shared_ptr<IDomainEventSink> event_sink,
      std::shared_ptr<IGravityPolicy> gravity_policy = nullptr,
      std::shared_ptr<IAntiGravityPolicy> anti_gravity_policy = nullptr,
      std::shared_ptr<ILocomotionModePolicy> locomotion_mode_policy = nullptr,
      std::shared_ptr<IThrusterPolicy> thruster_policy = nullptr,
      std::shared_ptr<IMovementPredictor> movement_predictor = nullptr);

  auto SetLocalPlayerId(EntityId local_player_id) -> void;
  auto GetLocalPlayerId() const -> EntityId;

  auto ApplyMatchConfig(const MatchConfig& match_config) -> void;
  auto GetSessionConfig() const -> const ClientSessionConfig&;

  auto SetConnectionState(SessionConnectionState state) -> void;
  auto GetConnectionState() const -> SessionConnectionState;

  auto SetLocalLookAngles(const LookAngles& look_angles) -> void;
  auto GetLocalLookAngles() const -> LookAngles;

  auto SetLocalOrientation(const Quat& orientation) -> void;
  auto GetLocalOrientation() const -> Quat;

  auto SubmitPlayerInput(
      const RawPlayerInput& raw_input,
      Milliseconds client_time_ms) -> CommandSubmissionResult;

  auto IngestServerSnapshot(
      const WorldSnapshot& snapshot) -> SnapshotIngestResult;

  auto TickClient(
      Milliseconds delta_ms,
      Milliseconds client_time_ms) -> void;

  auto BuildRenderView() const -> std::optional<WorldRenderView>;
  auto BuildRenderViewAt(Milliseconds render_time_ms) const -> std::optional<WorldRenderView>;
  auto GetLatestAuthoritativeTick() const -> ServerTick;

 private:
  auto EmitEvent(const DomainEvent& event) const -> void;
  auto ResetTransientState() -> void;

  auto FindPlayerSnapshot(
      const WorldSnapshot& snapshot,
      EntityId entity_id) const -> const PlayerSnapshot*;

  auto FindVolumeState(
      const std::vector<AntiGravityVolumeState>& volumes,
      VolumeId volume_id) const -> const AntiGravityVolumeState*;

  auto FindInFlightGrenade(
      const std::vector<InFlightGrenadeState>& grenades,
      GrenadeId grenade_id) const -> const InFlightGrenadeState*;

  auto FindPreviousCoverState(
      EntityId entity_id) const -> std::optional<CoverState>;

  auto ResolveEffectiveGravityForPlayer(
      const WorldSnapshot& snapshot,
      const PlayerSnapshot& player,
      const Vec3& position_cm) const -> EffectiveGravity;

  auto InterpolateVolumes(
      const WorldSnapshot& from,
      const WorldSnapshot& to,
      float alpha) const -> std::vector<AntiGravityVolumeState>;

  auto InterpolateInFlightGrenades(
      const WorldSnapshot& from,
      const WorldSnapshot& to,
      float alpha) const -> std::vector<InFlightGrenadeState>;

  auto InterpolatePose(
      const PlayerSnapshot& from,
      const PlayerSnapshot& to,
      float alpha) const -> EntityPose;

  EntityId local_player_id_ = kInvalidEntityId;
  ClientSessionConfig config_{};
  SessionConnectionState connection_state_ = SessionConnectionState::Disconnected;

  std::shared_ptr<ICommandDispatcher> command_dispatcher_;
  std::shared_ptr<IDomainEventSink> event_sink_;
  std::shared_ptr<IAntiGravityPolicy> anti_gravity_policy_;
  std::shared_ptr<IGravityPolicy> gravity_policy_;
  std::shared_ptr<ILocomotionModePolicy> locomotion_mode_policy_;
  std::shared_ptr<IThrusterPolicy> thruster_policy_;
  std::shared_ptr<IMovementPredictor> movement_predictor_;

  SnapshotBuffer snapshot_buffer_;
  PendingCommandTracker pending_tracker_;

  std::optional<WorldSnapshot> latest_snapshot_;
  std::optional<Milliseconds> render_clock_ms_;
  std::optional<GravityFieldMode> last_global_gravity_mode_;
  std::optional<ControlMode> last_local_control_mode_;
  std::optional<ThrusterStatus> last_local_thruster_status_;
  std::vector<std::pair<EntityId, CoverState>> last_cover_states_;

  InputSequence next_input_sequence_ = 1;
  LookAngles local_look_angles_{};
  Quat local_orientation_{};
};

}
