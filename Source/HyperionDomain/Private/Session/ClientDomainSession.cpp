#include "Session/ClientDomainSession.h"

#include <cstdlib>
#include <utility>

#include "AntiGravity/StandardAntiGravityPolicy.h"
#include "Gravity/StandardGravityPolicy.h"
#include "Locomotion/StandardLocomotionModePolicy.h"
#include "Replication/NullMovementPredictor.h"
#include "Thruster/StandardThrusterPolicy.h"

namespace hyperion::domain {

ClientDomainSession::ClientDomainSession(
    EntityId local_player_id,
    ClientSessionConfig config,
    std::shared_ptr<ICommandDispatcher> command_dispatcher,
    std::shared_ptr<IDomainEventSink> event_sink,
    std::shared_ptr<IGravityPolicy> gravity_policy,
    std::shared_ptr<IAntiGravityPolicy> anti_gravity_policy,
    std::shared_ptr<ILocomotionModePolicy> locomotion_mode_policy,
    std::shared_ptr<IThrusterPolicy> thruster_policy,
    std::shared_ptr<IMovementPredictor> movement_predictor)
    : local_player_id_(local_player_id),
      config_(config),
      command_dispatcher_(std::move(command_dispatcher)),
      event_sink_(std::move(event_sink)),
      anti_gravity_policy_(anti_gravity_policy ? std::move(anti_gravity_policy)
                                               : std::make_shared<StandardAntiGravityPolicy>()),
      gravity_policy_(gravity_policy ? std::move(gravity_policy)
                                     : std::make_shared<StandardGravityPolicy>(anti_gravity_policy_)),
      locomotion_mode_policy_(locomotion_mode_policy ? std::move(locomotion_mode_policy)
                                                     : std::make_shared<StandardLocomotionModePolicy>()),
      thruster_policy_(thruster_policy ? std::move(thruster_policy)
                                       : std::make_shared<StandardThrusterPolicy>()),
      movement_predictor_(movement_predictor ? std::move(movement_predictor)
                                             : std::make_shared<NullMovementPredictor>()),
      snapshot_buffer_(config_.snapshot_buffer_capacity) {}

auto ClientDomainSession::SetLocalLookAngles(const LookAngles& look_angles) -> void {
  local_look_angles_ = look_angles;
}

auto ClientDomainSession::GetLocalLookAngles() const -> LookAngles {
  return local_look_angles_;
}

auto ClientDomainSession::SubmitPlayerInput(
    const RawPlayerInput& raw_input,
    Milliseconds client_time_ms) -> CommandSubmissionResult {
  CommandSubmissionResult result{};
  if (!latest_snapshot_.has_value()) {
    result.status = CommandDispatchStatus::NoAuthoritativeSnapshot;
    return result;
  }

  const PlayerSnapshot* local_player = FindPlayerSnapshot(*latest_snapshot_, local_player_id_);
  if (local_player == nullptr) {
    result.status = CommandDispatchStatus::NoAuthoritativeSnapshot;
    return result;
  }

  const GravityQueryContext query{
      local_player->entity_id,
      local_player->team_id,
      local_player->pose.position,
  };
  const EffectiveGravity effective_gravity = gravity_policy_->ResolveEffectiveGravity(
      latest_snapshot_->global_gravity,
      latest_snapshot_->anti_gravity_volumes,
      query,
      config_.anti_gravity_rules);
  const ControlMode control_mode =
      locomotion_mode_policy_->ResolveControlMode(effective_gravity, local_player->ground_contact);

  const InputSequence sequence = next_input_sequence_;
  PlayerCommand cmd{};
  cmd.sequence = sequence;
  cmd.ack_server_tick = latest_snapshot_->server_tick;
  cmd.sender_entity_id = local_player_id_;
  cmd.expected_control_mode = control_mode;
  cmd.look_angles = local_look_angles_;
  cmd.movement = locomotion_mode_policy_->SanitizeMovementInput(
      control_mode,
      raw_input,
      local_player->thruster,
      *thruster_policy_,
      config_.anti_gravity_rules);
  cmd.fire_requested = raw_input.fire_pressed;

  bool started_reload = false;
  if (raw_input.reload_thruster_pressed) {
    const ThrusterReloadCheck check = thruster_policy_->CanReloadCartridge(
        local_player->thruster,
        pending_tracker_.IsPending(DiscreteActionKind::ReloadThrusterCartridge));
    if (check == ThrusterReloadCheck::Allowed) {
      started_reload = pending_tracker_.TryBeginAction(
          DiscreteActionKind::ReloadThrusterCartridge,
          sequence,
          client_time_ms,
          config_.pending_command_timeout_ms);
      cmd.reload_thruster_requested = started_reload;
    } else {
      result.blocked_reload_reason = check;
    }
  }

  bool started_grenade = false;
  if (raw_input.throw_anti_gravity_grenade_pressed) {
    const GrenadeThrowCheck check = anti_gravity_policy_->CanThrowGrenade(
        local_player->grenade_inventory,
        pending_tracker_.IsPending(DiscreteActionKind::ThrowAntiGravityGrenade));
    if (check == GrenadeThrowCheck::Allowed) {
      started_grenade = pending_tracker_.TryBeginAction(
          DiscreteActionKind::ThrowAntiGravityGrenade,
          sequence,
          client_time_ms,
          config_.pending_command_timeout_ms);
      cmd.throw_anti_gravity_grenade_requested = started_grenade;
    } else {
      result.blocked_grenade_reason = check;
    }
  }

  if (!command_dispatcher_) {
    if (started_reload) {
      pending_tracker_.CancelAction(DiscreteActionKind::ReloadThrusterCartridge, sequence);
    }
    if (started_grenade) {
      pending_tracker_.CancelAction(DiscreteActionKind::ThrowAntiGravityGrenade, sequence);
    }
    result.status = CommandDispatchStatus::DispatcherMissing;
    return result;
  }

  if (!command_dispatcher_->DispatchCommand(cmd)) {
    if (started_reload) {
      pending_tracker_.CancelAction(DiscreteActionKind::ReloadThrusterCartridge, sequence);
    }
    if (started_grenade) {
      pending_tracker_.CancelAction(DiscreteActionKind::ThrowAntiGravityGrenade, sequence);
    }
    result.status = CommandDispatchStatus::DispatchFailed;
    return result;
  }

  ++next_input_sequence_;
  result.status = CommandDispatchStatus::Sent;
  result.dispatched_command = cmd;
  return result;
}

auto ClientDomainSession::IngestServerSnapshot(
    const WorldSnapshot& snapshot) -> SnapshotIngestResult {
  const SnapshotIngestResult ingest_result = snapshot_buffer_.Push(snapshot);
  if (ingest_result == SnapshotIngestResult::IgnoredStale) {
    return SnapshotIngestResult::IgnoredStale;
  }

  for (const CommandAck& ack : snapshot.command_acks) {
    const std::optional<PendingActionRecord> cleared = pending_tracker_.ApplyAck(ack);
    if (!cleared.has_value()) {
      continue;
    }

    DomainEvent evt{};
    evt.server_tick = snapshot.server_tick;
    evt.entity_id = local_player_id_;
    evt.input_sequence = ack.acknowledged_sequence;
    evt.action_kind = ack.action_kind;
    evt.rejection_reason = ack.rejection_reason;
    evt.kind = (ack.rejection_reason == CommandRejectionReason::None)
                   ? DomainEventKind::CommandAcknowledged
                   : DomainEventKind::CommandRejected;
    EmitEvent(evt);
  }

  if (last_global_gravity_mode_.has_value() &&
      last_global_gravity_mode_.value() != snapshot.global_gravity.mode) {
    DomainEvent evt{};
    evt.kind = DomainEventKind::GravityModeChanged;
    evt.server_tick = snapshot.server_tick;
    evt.previous_gravity_mode = last_global_gravity_mode_.value();
    evt.current_gravity_mode = snapshot.global_gravity.mode;
    evt.gravity_cause = snapshot.global_gravity.cause;
    evt.environment_region = snapshot.global_gravity.region;
    EmitEvent(evt);
  }
  last_global_gravity_mode_ = snapshot.global_gravity.mode;

  for (const AntiGravityVolumeState& volume : snapshot.anti_gravity_volumes) {
    const bool existed_before =
        latest_snapshot_.has_value() &&
        FindVolumeState(latest_snapshot_->anti_gravity_volumes, volume.volume_id) != nullptr;
    if (!existed_before) {
      DomainEvent evt{};
      evt.kind = DomainEventKind::AntiGravityVolumeSpawned;
      evt.server_tick = snapshot.server_tick;
      evt.entity_id = volume.owner_entity_id;
      evt.volume_id = volume.volume_id;
      EmitEvent(evt);
    }
  }

  if (latest_snapshot_.has_value()) {
    for (const AntiGravityVolumeState& prev_volume : latest_snapshot_->anti_gravity_volumes) {
      const bool still_exists =
          FindVolumeState(snapshot.anti_gravity_volumes, prev_volume.volume_id) != nullptr;
      if (!still_exists) {
        DomainEvent evt{};
        evt.kind = DomainEventKind::AntiGravityVolumeExpired;
        evt.server_tick = snapshot.server_tick;
        evt.entity_id = prev_volume.owner_entity_id;
        evt.volume_id = prev_volume.volume_id;
        EmitEvent(evt);
      }
    }
  }

  const PlayerSnapshot* local_player = FindPlayerSnapshot(snapshot, local_player_id_);
  if (local_player != nullptr) {
    const GravityQueryContext query{
        local_player->entity_id,
        local_player->team_id,
        local_player->pose.position,
    };
    const EffectiveGravity effective_gravity = gravity_policy_->ResolveEffectiveGravity(
        snapshot.global_gravity,
        snapshot.anti_gravity_volumes,
        query,
        config_.anti_gravity_rules);
    const ControlMode current_control_mode =
        locomotion_mode_policy_->ResolveControlMode(effective_gravity, local_player->ground_contact);

    if (last_local_control_mode_.has_value() &&
        last_local_control_mode_.value() != current_control_mode) {
      DomainEvent evt{};
      evt.kind = DomainEventKind::ControlModeChanged;
      evt.server_tick = snapshot.server_tick;
      evt.entity_id = local_player->entity_id;
      evt.previous_control_mode = last_local_control_mode_.value();
      evt.current_control_mode = current_control_mode;
      evt.gravity_cause = effective_gravity.primary_cause;
      EmitEvent(evt);
    }
    last_local_control_mode_ = current_control_mode;

    if (last_local_thruster_status_.has_value() &&
        last_local_thruster_status_.value() != local_player->thruster.status) {
      DomainEvent evt{};
      evt.kind = DomainEventKind::ThrusterStatusChanged;
      evt.server_tick = snapshot.server_tick;
      evt.entity_id = local_player->entity_id;
      evt.previous_thruster_status = last_local_thruster_status_.value();
      evt.current_thruster_status = local_player->thruster.status;
      EmitEvent(evt);
    }
    last_local_thruster_status_ = local_player->thruster.status;
  }

  std::vector<std::pair<EntityId, CoverState>> next_cover_states;
  next_cover_states.reserve(snapshot.players.size());
  for (const PlayerSnapshot& player : snapshot.players) {
    const AntiGravityTargetContext target{
        player.entity_id,
        player.team_id,
        player.pose.position,
        player.cover_state,
        player.elevation_above_cover_m,
    };
    const CoverState evaluated_cover = anti_gravity_policy_->EvaluateCoverState(
        target,
        snapshot.anti_gravity_volumes,
        config_.anti_gravity_rules);
    next_cover_states.emplace_back(player.entity_id, evaluated_cover);

    const std::optional<CoverState> previous_cover = FindPreviousCoverState(player.entity_id);
    if (evaluated_cover == CoverState::FlushedByAntiGravity &&
        (!previous_cover.has_value() || previous_cover.value() != CoverState::FlushedByAntiGravity)) {
      DomainEvent evt{};
      evt.kind = DomainEventKind::EntityCoverFlushed;
      evt.server_tick = snapshot.server_tick;
      evt.entity_id = player.entity_id;
      EmitEvent(evt);
    }
  }
  last_cover_states_ = std::move(next_cover_states);

  const Milliseconds target_render_time_ms = snapshot.server_time_ms - config_.interpolation_delay_ms;
  if (!render_clock_ms_.has_value()) {
    render_clock_ms_ = target_render_time_ms;
  } else {
    const Milliseconds drift = std::llabs(render_clock_ms_.value() - target_render_time_ms);
    if (drift > config_.max_render_clock_drift_ms) {
      render_clock_ms_ = target_render_time_ms;
    }
  }

  latest_snapshot_ = snapshot;
  return SnapshotIngestResult::Accepted;
}

auto ClientDomainSession::TickClient(
    Milliseconds delta_ms,
    Milliseconds client_time_ms) -> void {
  if (delta_ms > 0 && render_clock_ms_.has_value()) {
    render_clock_ms_ = render_clock_ms_.value() + delta_ms;
  }

  const ServerTick current_tick = GetLatestAuthoritativeTick();
  const std::vector<PendingActionRecord> expired = pending_tracker_.ExpireStale(client_time_ms);
  for (const PendingActionRecord& record : expired) {
    DomainEvent evt{};
    evt.kind = DomainEventKind::CommandTimedOut;
    evt.server_tick = current_tick;
    evt.entity_id = local_player_id_;
    evt.input_sequence = record.request_sequence;
    evt.action_kind = record.action_kind;
    EmitEvent(evt);
  }
}

auto ClientDomainSession::BuildRenderView() const -> std::optional<WorldRenderView> {
  if (!render_clock_ms_.has_value()) {
    return std::nullopt;
  }
  return BuildRenderViewAt(render_clock_ms_.value());
}

auto ClientDomainSession::BuildRenderViewAt(
    Milliseconds render_time_ms) const -> std::optional<WorldRenderView> {
  const std::optional<SampledSnapshotPair> sampled = snapshot_buffer_.Sample(render_time_ms);
  if (!sampled.has_value()) {
    return std::nullopt;
  }

  const WorldSnapshot& from = sampled->from;
  const WorldSnapshot& to = sampled->to;
  const float alpha = sampled->alpha;
  const WorldSnapshot& discrete_ref = (alpha >= 1.0f) ? to : from;

  WorldRenderView view{};
  view.from_tick = from.server_tick;
  view.to_tick = to.server_tick;
  view.render_time_ms = render_time_ms;
  view.interpolation_alpha = alpha;
  view.global_gravity = discrete_ref.global_gravity;
  view.local_look_angles = local_look_angles_;
  view.anti_gravity_volumes = InterpolateVolumes(from, to, alpha);

  view.players.reserve(discrete_ref.players.size());
  for (const PlayerSnapshot& ref_player : discrete_ref.players) {
    const PlayerSnapshot* from_player = FindPlayerSnapshot(from, ref_player.entity_id);
    const PlayerSnapshot* to_player = FindPlayerSnapshot(to, ref_player.entity_id);

    EntityPose interpolated_pose = ref_player.pose;
    ThrusterState thruster = ref_player.thruster;
    if (from_player != nullptr && to_player != nullptr) {
      interpolated_pose = InterpolatePose(*from_player, *to_player, alpha);
      thruster.continuous_fuel =
          Lerp(from_player->thruster.continuous_fuel, to_player->thruster.continuous_fuel, alpha);
    }

    const GravityQueryContext query{
        ref_player.entity_id,
        ref_player.team_id,
        interpolated_pose.position,
    };
    const EffectiveGravity effective_gravity = gravity_policy_->ResolveEffectiveGravity(
        view.global_gravity,
        view.anti_gravity_volumes,
        query,
        config_.anti_gravity_rules);
    const ControlMode control_mode =
        locomotion_mode_policy_->ResolveControlMode(effective_gravity, ref_player.ground_contact);

    const AntiGravityTargetContext cover_target{
        ref_player.entity_id,
        ref_player.team_id,
        interpolated_pose.position,
        ref_player.cover_state,
        ref_player.elevation_above_cover_m,
    };
    const CoverState cover_state = anti_gravity_policy_->EvaluateCoverState(
        cover_target,
        view.anti_gravity_volumes,
        config_.anti_gravity_rules);

    EntityPose final_pose = interpolated_pose;
    if (ref_player.entity_id == local_player_id_) {
      const LocalPredictionInput pred_input{
          local_player_id_,
          discrete_ref.server_tick,
          render_time_ms,
          interpolated_pose,
          control_mode,
          effective_gravity,
      };
      final_pose = movement_predictor_->PredictLocalPose(pred_input);
    }

    PlayerRenderView player_view{};
    player_view.entity_id = ref_player.entity_id;
    player_view.team_id = ref_player.team_id;
    player_view.pose = final_pose;
    player_view.effective_gravity = effective_gravity;
    player_view.control_mode = control_mode;
    player_view.cover_state = cover_state;
    player_view.thruster = thruster;
    player_view.thruster_alert = thruster_policy_->EvaluateHudAlert(thruster, config_.thruster_config);
    player_view.grenade_inventory = ref_player.grenade_inventory;

    if (ref_player.entity_id == local_player_id_) {
      view.local_player = player_view;
    }
    view.players.push_back(player_view);
  }

  return view;
}

auto ClientDomainSession::GetLatestAuthoritativeTick() const -> ServerTick {
  if (!latest_snapshot_.has_value()) {
    return kInvalidServerTick;
  }
  return latest_snapshot_->server_tick;
}

auto ClientDomainSession::EmitEvent(const DomainEvent& event) const -> void {
  if (!event_sink_) {
    return;
  }
  event_sink_->OnDomainEvent(event);
}

auto ClientDomainSession::FindPlayerSnapshot(
    const WorldSnapshot& snapshot,
    EntityId entity_id) const -> const PlayerSnapshot* {
  for (const PlayerSnapshot& player : snapshot.players) {
    if (player.entity_id == entity_id) {
      return &player;
    }
  }
  return nullptr;
}

auto ClientDomainSession::FindVolumeState(
    const std::vector<AntiGravityVolumeState>& volumes,
    VolumeId volume_id) const -> const AntiGravityVolumeState* {
  for (const AntiGravityVolumeState& volume : volumes) {
    if (volume.volume_id == volume_id) {
      return &volume;
    }
  }
  return nullptr;
}

auto ClientDomainSession::FindPreviousCoverState(
    EntityId entity_id) const -> std::optional<CoverState> {
  for (const auto& entry : last_cover_states_) {
    if (entry.first == entity_id) {
      return entry.second;
    }
  }
  return std::nullopt;
}

auto ClientDomainSession::InterpolateVolumes(
    const WorldSnapshot& from,
    const WorldSnapshot& to,
    float alpha) const -> std::vector<AntiGravityVolumeState> {
  const WorldSnapshot& discrete_ref = (alpha >= 1.0f) ? to : from;
  std::vector<AntiGravityVolumeState> result;
  result.reserve(discrete_ref.anti_gravity_volumes.size());

  for (const AntiGravityVolumeState& ref_vol : discrete_ref.anti_gravity_volumes) {
    AntiGravityVolumeState vol = ref_vol;
    const AntiGravityVolumeState* from_vol = FindVolumeState(from.anti_gravity_volumes, ref_vol.volume_id);
    const AntiGravityVolumeState* to_vol = FindVolumeState(to.anti_gravity_volumes, ref_vol.volume_id);
    if (from_vol != nullptr && to_vol != nullptr) {
      vol.center = Lerp(from_vol->center, to_vol->center, alpha);
      const float dur = Lerp(
          static_cast<float>(from_vol->remaining_duration_ms),
          static_cast<float>(to_vol->remaining_duration_ms),
          alpha);
      vol.remaining_duration_ms = static_cast<Milliseconds>(dur);
    }
    result.push_back(vol);
  }

  return result;
}

auto ClientDomainSession::InterpolatePose(
    const PlayerSnapshot& from,
    const PlayerSnapshot& to,
    float alpha) const -> EntityPose {
  return EntityPose{
      Lerp(from.pose.position, to.pose.position, alpha),
      Lerp(from.pose.velocity, to.pose.velocity, alpha),
      Slerp(from.pose.orientation, to.pose.orientation, alpha),
  };
}

}
