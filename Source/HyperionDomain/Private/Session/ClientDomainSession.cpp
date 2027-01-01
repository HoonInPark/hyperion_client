#include "Session/ClientDomainSession.h"

#include <cstdlib>
#include <utility>

#include "AntiGravity/StandardAntiGravityPolicy.h"
#include "Capture/StandardCapturePolicy.h"
#include "Faction/StandardFactionCombatPolicy.h"
#include "Gravity/StandardGravityPolicy.h"
#include "LaserSniper/StandardLaserSniperPolicy.h"
#include "Locomotion/StandardLocomotionModePolicy.h"
#include "Replication/NullMovementPredictor.h"
#include "Thruster/StandardThrusterPolicy.h"

namespace hyperion::domain {

ClientDomainSession::ClientDomainSession(
    EntityId                               local_player_id,
    ClientSessionConfig                    config,
    std::shared_ptr<ICommandDispatcher>    command_dispatcher,
    std::shared_ptr<IDomainEventSink>      event_sink,
    std::shared_ptr<IGravityPolicy>        gravity_policy,
    std::shared_ptr<IAntiGravityPolicy>    anti_gravity_policy,
    std::shared_ptr<ILocomotionModePolicy> locomotion_mode_policy,
    std::shared_ptr<IThrusterPolicy>       thruster_policy,
    std::shared_ptr<IMovementPredictor>    movement_predictor,
    std::shared_ptr<IFactionCombatPolicy>  faction_combat_policy,
    std::shared_ptr<ICapturePolicy>        capture_policy,
    std::shared_ptr<ILaserSniperPolicy>    laser_sniper_policy)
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
      faction_combat_policy_(faction_combat_policy ? std::move(faction_combat_policy)
                                                   : std::make_shared<StandardFactionCombatPolicy>()),
      capture_policy_(capture_policy ? std::move(capture_policy)
                                     : std::make_shared<StandardCapturePolicy>()),
      laser_sniper_policy_(laser_sniper_policy ? std::move(laser_sniper_policy)
                                               : std::make_shared<StandardLaserSniperPolicy>()),
      snapshot_buffer_(config_.snapshot_buffer_capacity) {}

auto ClientDomainSession::SetLocalPlayerId(EntityId local_player_id) -> void {
  local_player_id_ = local_player_id;
}

auto ClientDomainSession::GetLocalPlayerId() const -> EntityId {
  return local_player_id_;
}

auto ClientDomainSession::ApplyMatchConfig(const MatchConfig& match_config) -> void {
  config_.match_config               = match_config;
  config_.tick_rate_hz               = match_config.tick_rate_hz;
  config_.snapshot_rate_hz           = match_config.snapshot_rate_hz;
  config_.interpolation_delay_ms     = match_config.recommended_interp_delay_ms;
  config_.max_render_clock_drift_ms  = match_config.max_render_clock_drift_ms;
  config_.pending_command_timeout_ms = match_config.pending_command_timeout_ms;
  config_.snapshot_buffer_capacity   = static_cast<std::size_t>(match_config.snapshot_buffer_capacity);

  config_.anti_gravity_rules.allow_thruster_escape_in_anti_gravity =
      match_config.allow_thruster_escape_in_anti_gravity;
  config_.anti_gravity_rules.affects_owner   = match_config.grenade_affects_owner;
  config_.anti_gravity_rules.affects_allies  = match_config.grenade_affects_allies;
  config_.anti_gravity_rules.affects_enemies = match_config.grenade_affects_enemies;
  config_.anti_gravity_rules.flush_cover_immediately_in_field =
      match_config.flush_cover_immediately_in_field;
  config_.anti_gravity_rules.flush_lift_height_threshold_cm =
      match_config.flush_lift_height_threshold_cm;

  config_.thruster_config.low_fuel_ratio_permille = match_config.thruster_low_fuel_ratio_permille;
  config_.thruster_config.translate_units_per_sec = match_config.thruster_translate_units_per_sec;
  config_.thruster_config.boost_units_per_sec     = match_config.thruster_boost_units_per_sec;
  config_.thruster_config.brake_units_per_sec     = match_config.thruster_brake_units_per_sec;
  config_.thruster_config.stabilize_units_per_sec = match_config.thruster_stabilize_units_per_sec;
  config_.thruster_config.reload_duration_ms      = match_config.thruster_reload_duration_ms;

  snapshot_buffer_.SetCapacity(config_.snapshot_buffer_capacity);
}

auto ClientDomainSession::GetSessionConfig() const -> const ClientSessionConfig& {
  return config_;
}

auto ClientDomainSession::SetConnectionState(SessionConnectionState state) -> void {
  if (state == SessionConnectionState::Disconnected ||
      state == SessionConnectionState::Reconnecting) {
    ResetTransientState();
  }
  connection_state_ = state;
}

auto ClientDomainSession::GetConnectionState() const -> SessionConnectionState {
  return connection_state_;
}

auto ClientDomainSession::SetLocalLookAngles(const LookAngles& look_angles) -> void {
  local_look_angles_ = look_angles;
}

auto ClientDomainSession::GetLocalLookAngles() const -> LookAngles {
  return local_look_angles_;
}

auto ClientDomainSession::SetLocalOrientation(const Quat& orientation) -> void {
  local_orientation_ = Normalized(orientation);
}

auto ClientDomainSession::GetLocalOrientation() const -> Quat {
  return local_orientation_;
}

auto ClientDomainSession::SubmitPlayerInput(
    const RawPlayerInput& raw_input,
    Milliseconds          client_time_ms) -> CommandSubmissionResult {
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

  if (local_player->lifecycle == CombatantLifecycle::Eliminated) {
    result.status = CommandDispatchStatus::ActorEliminated;
    return result;
  }

  const EffectiveGravity effective_gravity =
      ResolveEffectiveGravityForPlayer(*latest_snapshot_, *local_player, local_player->pose.position_cm);
  const ControlMode control_mode =
      local_player->authoritative_control_mode.has_value()
          ? local_player->authoritative_control_mode.value()
          : locomotion_mode_policy_->ResolveControlMode(effective_gravity, local_player->ground_contact);

  const InputSequence sequence = next_input_sequence_;
  PlayerCommand       cmd{};
  cmd.sequence              = sequence;
  cmd.ack_server_tick       = latest_snapshot_->server_tick;
  cmd.client_timestamp_ms   = client_time_ms;
  cmd.sender_entity_id      = local_player_id_;
  cmd.expected_control_mode = control_mode;
  cmd.look_angles           = local_look_angles_;
  cmd.orientation           = local_orientation_;
  cmd.aim_origin_cm         = raw_input.aim_origin_cm;
  cmd.aim_direction         = raw_input.aim_direction;
  cmd.interaction_target_id = raw_input.interaction_target_id;
  cmd.thruster_maneuver     = raw_input.thruster_maneuver;
  cmd.thruster_duration_ms  = raw_input.thruster_duration_ms;
  cmd.weapon_id             = raw_input.weapon_id;

  bool started_reload        = false;
  bool started_grenade       = false;
  bool started_weapon_reload = false;
  bool started_capture       = false;
  bool started_rescue        = false;
  bool started_shroud_toggle = false;

  if (local_player->lifecycle == CombatantLifecycle::DownedDbno) {
    Vec3 crawl{
        Clamp(raw_input.move_forward, -1.0f, 1.0f),
        Clamp(raw_input.move_strafe, -1.0f, 1.0f),
        0.0f,
    };
    if (LengthSquared(crawl) > 1.0f) {
      crawl = Normalized(crawl);
    }
    const float crawl_scale             = Clamp01(config_.capture_rules.dbno_crawl_input_scale);
    cmd.movement.capability             = LocomotionCapability::DbnoProneCrawl;
    cmd.movement.ground_forward         = crawl.x * crawl_scale;
    cmd.movement.ground_strafe          = crawl.y * crawl_scale;
    cmd.movement.crouch_cover_requested = true;
  } else if (local_player->lifecycle == CombatantLifecycle::Captured) {
    cmd.movement.capability = LocomotionCapability::CapturedImmobilized;
  } else {
    cmd.movement = locomotion_mode_policy_->SanitizeMovementInput(
        control_mode,
        raw_input,
        local_player->thruster,
        *thruster_policy_,
        config_.anti_gravity_rules);
    cmd.fire_requested = raw_input.fire_pressed;

    if (raw_input.reload_thruster_pressed) {
      const ThrusterReloadCheck reload_check = thruster_policy_->CanReloadCartridge(
          local_player->thruster,
          pending_tracker_.IsPending(DiscreteActionKind::ReloadThrusterCartridge));
      if (reload_check == ThrusterReloadCheck::Allowed) {
        started_reload = pending_tracker_.TryBeginAction(
            DiscreteActionKind::ReloadThrusterCartridge,
            sequence,
            client_time_ms,
            config_.pending_command_timeout_ms);
        cmd.reload_thruster_requested = started_reload;
      } else {
        result.blocked_reload_reason = reload_check;
      }
    }

    if (raw_input.throw_anti_gravity_grenade_pressed) {
      WeaponUseCheck bio_check = WeaponUseCheck::Allowed;
      for (const BiometricWeaponState& weapon : local_player->biometric_weapons) {
        if (weapon.category == WeaponCategory::AntiGravityGrenade) {
          bio_check = faction_combat_policy_->CanEquipOrUseWeapon(
              local_player->faction,
              local_player->entity_id,
              local_player->lifecycle,
              weapon);
          break;
        }
      }

      if (bio_check != WeaponUseCheck::Allowed) {
        result.blocked_weapon_use_reason = bio_check;
      } else {
        const GrenadeThrowCheck grenade_check = anti_gravity_policy_->CanThrowGrenade(
            local_player->grenade_inventory,
            pending_tracker_.IsPending(DiscreteActionKind::ThrowAntiGravityGrenade));
        if (grenade_check == GrenadeThrowCheck::Allowed) {
          started_grenade = pending_tracker_.TryBeginAction(
              DiscreteActionKind::ThrowAntiGravityGrenade,
              sequence,
              client_time_ms,
              config_.pending_command_timeout_ms);
          cmd.throw_anti_gravity_grenade_requested = started_grenade;
        } else {
          result.blocked_grenade_reason = grenade_check;
        }
      }
    }

    if (raw_input.reload_weapon_pressed) {
      if (pending_tracker_.IsPending(DiscreteActionKind::ReloadWeapon)) {
        result.blocked_weapon_reload_reason = CommandRejectionReason::DuplicateSequence;
      } else {
        started_weapon_reload = pending_tracker_.TryBeginAction(
            DiscreteActionKind::ReloadWeapon,
            sequence,
            client_time_ms,
            config_.pending_command_timeout_ms);
        cmd.reload_weapon_requested = started_weapon_reload;
      }
    }

    if (raw_input.begin_biometric_capture_pressed) {
      const PlayerSnapshot* target = FindPlayerSnapshot(*latest_snapshot_, raw_input.interaction_target_id);
      if (target == nullptr) {
        result.blocked_capture_reason = CaptureActionCheck::TargetNotCapturable;
      } else {
        const std::int32_t dist_cm = static_cast<std::int32_t>(
            Length(local_player->pose.position_cm - target->pose.position_cm));
        const CaptureActionCheck capture_check = capture_policy_->CanBeginBiometricCapture(
            *local_player,
            *target,
            dist_cm,
            pending_tracker_.IsPending(DiscreteActionKind::BeginBiometricCapture),
            config_.capture_rules);
        if (capture_check == CaptureActionCheck::Allowed) {
          started_capture = pending_tracker_.TryBeginAction(
              DiscreteActionKind::BeginBiometricCapture,
              sequence,
              client_time_ms,
              config_.pending_command_timeout_ms);
          cmd.begin_biometric_capture_requested = started_capture;
        } else {
          result.blocked_capture_reason = capture_check;
        }
      }
    }

    if (raw_input.begin_ally_rescue_pressed) {
      const PlayerSnapshot* target = FindPlayerSnapshot(*latest_snapshot_, raw_input.interaction_target_id);
      if (target == nullptr) {
        result.blocked_rescue_reason = RescueActionCheck::TargetNotRescuable;
      } else {
        const std::int32_t dist_cm = static_cast<std::int32_t>(
            Length(local_player->pose.position_cm - target->pose.position_cm));
        const RescueActionCheck rescue_check = capture_policy_->CanBeginAllyRescue(
            *local_player,
            *target,
            dist_cm,
            pending_tracker_.IsPending(DiscreteActionKind::BeginAllyRescue),
            config_.capture_rules);
        if (rescue_check == RescueActionCheck::Allowed) {
          started_rescue = pending_tracker_.TryBeginAction(
              DiscreteActionKind::BeginAllyRescue,
              sequence,
              client_time_ms,
              config_.pending_command_timeout_ms);
          cmd.begin_ally_rescue_requested = started_rescue;
        } else {
          result.blocked_rescue_reason = rescue_check;
        }
      }
    }

    if (raw_input.laser_charge_held) {
      const LaserChargeCheck laser_check = laser_sniper_policy_->CanChargeLaser(
          *local_player,
          config_.laser_sniper_rules,
          *faction_combat_policy_);
      if (laser_check == LaserChargeCheck::Allowed) {
        cmd.laser_charge_held = true;
      } else {
        result.blocked_laser_charge_reason = laser_check;
      }
    }

    if (raw_input.toggle_optical_shroud_pressed) {
      const ShroudToggleCheck shroud_check = laser_sniper_policy_->CanToggleShroud(
          *local_player,
          pending_tracker_.IsPending(DiscreteActionKind::ToggleOpticalShroud));
      if (shroud_check == ShroudToggleCheck::Allowed) {
        started_shroud_toggle = pending_tracker_.TryBeginAction(
            DiscreteActionKind::ToggleOpticalShroud,
            sequence,
            client_time_ms,
            config_.pending_command_timeout_ms);
        cmd.toggle_optical_shroud_requested = started_shroud_toggle;
      } else {
        result.blocked_shroud_reason = shroud_check;
      }
    }

    cmd.toggle_thermal_goggles_requested =
        raw_input.toggle_thermal_goggles_pressed &&
        (local_player->suit_laser.thermal_goggles != ThermalGoggleState::Unavailable);
  }

  auto rollback_pending = [&]() {
    if (started_reload) {
      pending_tracker_.CancelAction(DiscreteActionKind::ReloadThrusterCartridge, sequence);
    }
    if (started_grenade) {
      pending_tracker_.CancelAction(DiscreteActionKind::ThrowAntiGravityGrenade, sequence);
    }
    if (started_weapon_reload) {
      pending_tracker_.CancelAction(DiscreteActionKind::ReloadWeapon, sequence);
    }
    if (started_capture) {
      pending_tracker_.CancelAction(DiscreteActionKind::BeginBiometricCapture, sequence);
    }
    if (started_rescue) {
      pending_tracker_.CancelAction(DiscreteActionKind::BeginAllyRescue, sequence);
    }
    if (started_shroud_toggle) {
      pending_tracker_.CancelAction(DiscreteActionKind::ToggleOpticalShroud, sequence);
    }
  };

  if (!command_dispatcher_) {
    rollback_pending();
    result.status = CommandDispatchStatus::DispatcherMissing;
    return result;
  }

  if (!command_dispatcher_->DispatchCommand(cmd)) {
    rollback_pending();
    result.status = CommandDispatchStatus::DispatchFailed;
    return result;
  }

  ++next_input_sequence_;
  result.status             = CommandDispatchStatus::Sent;
  result.dispatched_command = cmd;
  return result;
}

auto ClientDomainSession::IngestServerSnapshot(
    const WorldSnapshot& snapshot) -> SnapshotIngestResult {
  const SnapshotIngestResult ingest_result = snapshot_buffer_.Push(snapshot);
  if (ingest_result == SnapshotIngestResult::IgnoredStale) {
    return SnapshotIngestResult::IgnoredStale;
  }

  std::vector<std::pair<InputSequence, DiscreteActionKind>> acks_emitted;
  for (const CommandAck& ack : snapshot.command_acks) {
    const std::optional<PendingActionRecord> cleared = pending_tracker_.ApplyAck(ack);
    if (!cleared.has_value()) {
      continue;
    }

    DomainEvent evt{};
    evt.server_tick      = snapshot.server_tick;
    evt.entity_id        = local_player_id_;
    evt.input_sequence   = ack.acknowledged_sequence;
    evt.action_kind      = ack.action_kind;
    evt.rejection_reason = ack.rejection_reason;
    evt.kind             = (ack.rejection_reason == CommandRejectionReason::None)
                               ? DomainEventKind::CommandAcknowledged
                               : DomainEventKind::CommandRejected;
    EmitEvent(evt);
    acks_emitted.emplace_back(ack.acknowledged_sequence, ack.action_kind);
  }

  for (const DomainEvent& server_event : snapshot.server_events) {
    if (server_event.kind == DomainEventKind::CommandAcknowledged) {
      bool already_emitted = false;
      for (const auto& pair : acks_emitted) {
        if (pair.first == server_event.input_sequence && pair.second == server_event.action_kind) {
          already_emitted = true;
          break;
        }
      }
      if (already_emitted) {
        continue;
      }
    }
    DomainEvent forwarded = server_event;
    if (forwarded.server_tick == kInvalidServerTick) {
      forwarded.server_tick = snapshot.server_tick;
    }
    EmitEvent(forwarded);
  }

  if (last_global_gravity_mode_.has_value() &&
      last_global_gravity_mode_.value() != snapshot.global_gravity.mode) {
    DomainEvent evt{};
    evt.kind                  = DomainEventKind::GravityModeChanged;
    evt.server_tick           = snapshot.server_tick;
    evt.previous_gravity_mode = last_global_gravity_mode_.value();
    evt.current_gravity_mode  = snapshot.global_gravity.mode;
    evt.gravity_cause         = snapshot.global_gravity.cause;
    evt.environment_region    = snapshot.global_gravity.region;
    evt.gravity_mg            = snapshot.global_gravity.gravity_mg;
    evt.elevator_phase        = snapshot.global_gravity.transit_phase;
    EmitEvent(evt);
  }
  last_global_gravity_mode_ = snapshot.global_gravity.mode;

  for (const AntiGravityVolumeState& volume : snapshot.anti_gravity_volumes) {
    const bool existed_before =
        latest_snapshot_.has_value() &&
        FindVolumeState(latest_snapshot_->anti_gravity_volumes, volume.volume_id) != nullptr;
    if (!existed_before) {
      DomainEvent evt{};
      evt.kind        = DomainEventKind::AntiGravityVolumeSpawned;
      evt.server_tick = snapshot.server_tick;
      evt.entity_id   = volume.owner_entity_id;
      evt.sector_id   = volume.sector_id;
      evt.volume_id   = volume.volume_id;
      evt.gravity_mg  = volume.lift_gravity_mg;
      EmitEvent(evt);
    }
  }

  if (latest_snapshot_.has_value()) {
    for (const AntiGravityVolumeState& prev_volume : latest_snapshot_->anti_gravity_volumes) {
      const bool still_exists =
          FindVolumeState(snapshot.anti_gravity_volumes, prev_volume.volume_id) != nullptr;
      if (!still_exists) {
        DomainEvent evt{};
        evt.kind        = DomainEventKind::AntiGravityVolumeExpired;
        evt.server_tick = snapshot.server_tick;
        evt.entity_id   = prev_volume.owner_entity_id;
        evt.sector_id   = prev_volume.sector_id;
        evt.volume_id   = prev_volume.volume_id;
        EmitEvent(evt);
      }
    }
  }

  const PlayerSnapshot* local_player = FindPlayerSnapshot(snapshot, local_player_id_);
  if (local_player != nullptr) {
    const EffectiveGravity effective_gravity =
        ResolveEffectiveGravityForPlayer(snapshot, *local_player, local_player->pose.position_cm);
    const ControlMode current_control_mode =
        local_player->authoritative_control_mode.has_value()
            ? local_player->authoritative_control_mode.value()
            : locomotion_mode_policy_->ResolveControlMode(effective_gravity, local_player->ground_contact);

    if (last_local_control_mode_.has_value() &&
        last_local_control_mode_.value() != current_control_mode) {
      DomainEvent evt{};
      evt.kind                  = DomainEventKind::ControlModeChanged;
      evt.server_tick           = snapshot.server_tick;
      evt.entity_id             = local_player->entity_id;
      evt.sector_id             = local_player->sector_id;
      evt.previous_control_mode = last_local_control_mode_.value();
      evt.current_control_mode  = current_control_mode;
      evt.gravity_cause         = effective_gravity.primary_cause;
      evt.gravity_mg            = effective_gravity.gravity_mg;
      evt.gravity_regime        = effective_gravity.regime;
      EmitEvent(evt);
    }
    last_local_control_mode_ = current_control_mode;

    if (last_local_thruster_status_.has_value() &&
        last_local_thruster_status_.value() != local_player->thruster.status) {
      DomainEvent evt{};
      evt.kind                     = DomainEventKind::ThrusterStatusChanged;
      evt.server_tick              = snapshot.server_tick;
      evt.entity_id                = local_player->entity_id;
      evt.previous_thruster_status = last_local_thruster_status_.value();
      evt.current_thruster_status  = local_player->thruster.status;
      EmitEvent(evt);
    }
    last_local_thruster_status_ = local_player->thruster.status;

    if (last_local_laser_tier_.has_value() &&
        last_local_laser_tier_.value() != local_player->suit_laser.charge_tier) {
      DomainEvent evt{};
      evt.kind              = DomainEventKind::LaserChargeTierChanged;
      evt.server_tick       = snapshot.server_tick;
      evt.entity_id         = local_player->entity_id;
      evt.laser_charge_tier = local_player->suit_laser.charge_tier;
      EmitEvent(evt);
    }
    last_local_laser_tier_ = local_player->suit_laser.charge_tier;

    if (last_local_shroud_state_.has_value() &&
        last_local_shroud_state_.value() != local_player->suit_laser.shroud_state) {
      DomainEvent evt{};
      evt.kind                 = DomainEventKind::OpticalShroudChanged;
      evt.server_tick          = snapshot.server_tick;
      evt.entity_id            = local_player->entity_id;
      evt.optical_shroud_state = local_player->suit_laser.shroud_state;
      EmitEvent(evt);
    }
    last_local_shroud_state_ = local_player->suit_laser.shroud_state;
  }

  std::vector<std::pair<EntityId, CoverState>>                              next_cover_states;
  std::vector<std::pair<EntityId, CombatantLifecycle>>                      next_lifecycles;
  std::vector<std::pair<std::pair<EntityId, WeaponId>, BiometricLockPhase>> next_weapon_locks;
  std::vector<std::pair<EntityId, ThermalDetectionBand>>                    next_thermal_bands;

  next_cover_states.reserve(snapshot.players.size());
  next_lifecycles.reserve(snapshot.players.size());
  next_thermal_bands.reserve(snapshot.players.size());

  for (const PlayerSnapshot& player : snapshot.players) {
    const AntiGravityTargetContext target{
        player.entity_id,
        player.team_id,
        player.sector_id,
        player.pose.position_cm,
        player.cover_state,
        player.elevation_above_cover_cm,
        snapshot.cover_evaluation_mode,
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
      evt.kind        = DomainEventKind::EntityCoverFlushed;
      evt.server_tick = snapshot.server_tick;
      evt.entity_id   = player.entity_id;
      evt.sector_id   = player.sector_id;
      EmitEvent(evt);
    }

    const std::optional<CombatantLifecycle> prev_lifecycle = FindPreviousLifecycle(player.entity_id);
    next_lifecycles.emplace_back(player.entity_id, player.lifecycle);
    if (prev_lifecycle.has_value() && prev_lifecycle.value() != player.lifecycle) {
      DomainEvent evt{};
      evt.server_tick = snapshot.server_tick;
      evt.entity_id   = player.entity_id;
      evt.sector_id   = player.sector_id;
      if (player.lifecycle == CombatantLifecycle::DownedDbno) {
        evt.kind = DomainEventKind::CombatantDownedDbno;
        EmitEvent(evt);
      } else if (player.lifecycle == CombatantLifecycle::Captured) {
        evt.kind                = DomainEventKind::CombatantCaptured;
        evt.secondary_entity_id = player.capture_status.captor_hacker_id;
        EmitEvent(evt);
      } else if (player.lifecycle == CombatantLifecycle::Alive &&
                 (prev_lifecycle.value() == CombatantLifecycle::DownedDbno ||
                  prev_lifecycle.value() == CombatantLifecycle::Captured)) {
        evt.kind                = DomainEventKind::AllyRescued;
        evt.secondary_entity_id = player.capture_status.rescuer_ally_id;
        EmitEvent(evt);
      }
    }

    for (const BiometricWeaponState& weapon : player.biometric_weapons) {
      const std::optional<BiometricLockPhase> prev_lock =
          FindPreviousWeaponLock(player.entity_id, weapon.weapon_id);
      next_weapon_locks.emplace_back(std::make_pair(player.entity_id, weapon.weapon_id), weapon.lock_phase);
      if (prev_lock.has_value() && prev_lock.value() != weapon.lock_phase) {
        DomainEvent evt{};
        evt.server_tick          = snapshot.server_tick;
        evt.entity_id            = player.entity_id;
        evt.volume_id            = weapon.weapon_id;
        evt.weapon_category      = weapon.category;
        evt.biometric_lock_phase = weapon.lock_phase;
        if (weapon.lock_phase == BiometricLockPhase::UnlockedForExtraction) {
          evt.kind = DomainEventKind::BiometricWeaponUnlocked;
          EmitEvent(evt);
        } else if (weapon.lock_phase == BiometricLockPhase::Bricked) {
          evt.kind = DomainEventKind::BiometricWeaponBricked;
          EmitEvent(evt);
        }
      }
    }

    ThermalDetectionBand band = ThermalDetectionBand::Undetected;
    if (local_player != nullptr && player.entity_id != local_player_id_ &&
        player.faction != local_player->faction) {
      const ThermalSignatureLevel sig =
          laser_sniper_policy_->EvaluateThermalSignature(player.suit_laser, config_.laser_sniper_rules);
      const std::int32_t dist_cm = static_cast<std::int32_t>(
          Length(local_player->pose.position_cm - player.pose.position_cm));
      band = laser_sniper_policy_->EvaluateThermalDetectionForObserver(
          local_player->suit_laser.thermal_goggles,
          sig,
          dist_cm,
          config_.laser_sniper_rules);
      const std::optional<ThermalDetectionBand> prev_band = FindPreviousThermalBand(player.entity_id);
      const bool                                newly_detected =
          (band == ThermalDetectionBand::ClearSilhouette || band == ThermalDetectionBand::BrightBeacon) &&
          (!prev_band.has_value() || prev_band.value() == ThermalDetectionBand::Undetected);
      if (newly_detected) {
        DomainEvent evt{};
        evt.kind                   = DomainEventKind::ThermalSpikeDetected;
        evt.server_tick            = snapshot.server_tick;
        evt.entity_id              = local_player_id_;
        evt.secondary_entity_id    = player.entity_id;
        evt.thermal_detection_band = band;
        evt.value_a                = dist_cm;
        EmitEvent(evt);
      }
    }
    next_thermal_bands.emplace_back(player.entity_id, band);
  }

  last_cover_states_  = std::move(next_cover_states);
  last_lifecycles_    = std::move(next_lifecycles);
  last_weapon_locks_  = std::move(next_weapon_locks);
  last_thermal_bands_ = std::move(next_thermal_bands);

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

  const ServerTick                       current_tick = GetLatestAuthoritativeTick();
  const std::vector<PendingActionRecord> expired      = pending_tracker_.ExpireStale(client_time_ms);
  for (const PendingActionRecord& record : expired) {
    DomainEvent evt{};
    evt.kind           = DomainEventKind::CommandTimedOut;
    evt.server_tick    = current_tick;
    evt.entity_id      = local_player_id_;
    evt.input_sequence = record.request_sequence;
    evt.action_kind    = record.action_kind;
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

  const WorldSnapshot& from         = sampled->from;
  const WorldSnapshot& to           = sampled->to;
  const float          alpha        = sampled->alpha;
  const WorldSnapshot& discrete_ref = (alpha >= 1.0f) ? to : from;

  WorldRenderView view{};
  view.from_tick                   = from.server_tick;
  view.to_tick                     = to.server_tick;
  view.render_time_ms              = render_time_ms;
  view.interpolation_alpha         = alpha;
  view.global_gravity              = discrete_ref.global_gravity;
  view.match_objective             = discrete_ref.match_objective;
  view.sectors                     = discrete_ref.sectors;
  view.active_global_gravity_event = discrete_ref.active_global_gravity_event;
  view.local_look_angles           = local_look_angles_;
  view.local_orientation           = local_orientation_;
  view.in_flight_grenades          = InterpolateInFlightGrenades(from, to, alpha);
  view.anti_gravity_volumes        = InterpolateVolumes(from, to, alpha);

  const PlayerSnapshot*    local_ref = FindPlayerSnapshot(discrete_ref, local_player_id_);
  const ThermalGoggleState local_goggles =
      (local_ref != nullptr) ? local_ref->suit_laser.thermal_goggles : ThermalGoggleState::Unavailable;
  const Vec3 local_pos = (local_ref != nullptr) ? local_ref->pose.position_cm : Vec3{};

  view.players.reserve(discrete_ref.players.size());
  for (const PlayerSnapshot& ref_player : discrete_ref.players) {
    const PlayerSnapshot* from_player = FindPlayerSnapshot(from, ref_player.entity_id);
    const PlayerSnapshot* to_player   = FindPlayerSnapshot(to, ref_player.entity_id);

    EntityPose    interpolated_pose = ref_player.pose;
    ThrusterState thruster          = ref_player.thruster;
    if (from_player != nullptr && to_player != nullptr) {
      interpolated_pose             = InterpolatePose(*from_player, *to_player, alpha);
      const float interpolated_fuel = Lerp(
          static_cast<float>(from_player->thruster.continuous_fuel_units),
          static_cast<float>(to_player->thruster.continuous_fuel_units),
          alpha);
      thruster.continuous_fuel_units = static_cast<std::int32_t>(interpolated_fuel);
    }

    const EffectiveGravity effective_gravity =
        ResolveEffectiveGravityForPlayer(discrete_ref, ref_player, interpolated_pose.position_cm);
    const ControlMode control_mode =
        ref_player.authoritative_control_mode.has_value()
            ? ref_player.authoritative_control_mode.value()
            : locomotion_mode_policy_->ResolveControlMode(effective_gravity, ref_player.ground_contact);

    const AntiGravityTargetContext cover_target{
        ref_player.entity_id,
        ref_player.team_id,
        ref_player.sector_id,
        interpolated_pose.position_cm,
        ref_player.cover_state,
        ref_player.elevation_above_cover_cm,
        discrete_ref.cover_evaluation_mode,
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

    const SuitGlowLevel         glow = laser_sniper_policy_->EvaluateSuitGlow(ref_player.suit_laser);
    const ThermalSignatureLevel thermal_sig =
        laser_sniper_policy_->EvaluateThermalSignature(ref_player.suit_laser, config_.laser_sniper_rules);
    ThermalDetectionBand thermal_band = ThermalDetectionBand::Undetected;
    if (local_ref != nullptr && ref_player.entity_id != local_player_id_ &&
        ref_player.faction != local_ref->faction) {
      const std::int32_t dist_cm = static_cast<std::int32_t>(Length(local_pos - final_pose.position_cm));
      thermal_band               = laser_sniper_policy_->EvaluateThermalDetectionForObserver(
          local_goggles,
          thermal_sig,
          dist_cm,
          config_.laser_sniper_rules);
    }

    PlayerRenderView player_view{};
    player_view.entity_id                           = ref_player.entity_id;
    player_view.team_id                             = ref_player.team_id;
    player_view.sector_id                           = ref_player.sector_id;
    player_view.faction                             = ref_player.faction;
    player_view.role                                = ref_player.role;
    player_view.pose                                = final_pose;
    player_view.health                              = ref_player.health;
    player_view.max_health                          = ref_player.max_health;
    player_view.shield                              = ref_player.shield;
    player_view.max_shield                          = ref_player.max_shield;
    player_view.lifecycle                           = ref_player.lifecycle;
    player_view.effective_gravity                   = effective_gravity;
    player_view.control_mode                        = control_mode;
    player_view.cover_state                         = cover_state;
    player_view.thruster                            = thruster;
    player_view.thruster_alert                      = thruster_policy_->EvaluateHudAlert(thruster, config_.thruster_config);
    player_view.grenade_inventory                   = ref_player.grenade_inventory;
    player_view.biometric_weapons                   = ref_player.biometric_weapons;
    player_view.capture_status                      = ref_player.capture_status;
    player_view.suit_laser                          = ref_player.suit_laser;
    player_view.suit_glow_level                     = glow;
    player_view.thermal_signature                   = thermal_sig;
    player_view.thermal_detection_by_local_observer = thermal_band;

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

auto ClientDomainSession::ResetTransientState() -> void {
  snapshot_buffer_.Clear();
  pending_tracker_.ClearAll();
  latest_snapshot_.reset();
  render_clock_ms_.reset();
  last_global_gravity_mode_.reset();
  last_local_control_mode_.reset();
  last_local_thruster_status_.reset();
  last_local_laser_tier_.reset();
  last_local_shroud_state_.reset();
  last_cover_states_.clear();
  last_lifecycles_.clear();
  last_weapon_locks_.clear();
  last_thermal_bands_.clear();
}

auto ClientDomainSession::FindPlayerSnapshot(
    const WorldSnapshot& snapshot,
    EntityId             entity_id) const -> const PlayerSnapshot* {
  for (const PlayerSnapshot& player : snapshot.players) {
    if (player.entity_id == entity_id) {
      return &player;
    }
  }
  return nullptr;
}

auto ClientDomainSession::FindVolumeState(
    const std::vector<AntiGravityVolumeState>& volumes,
    VolumeId                                   volume_id) const -> const AntiGravityVolumeState* {
  for (const AntiGravityVolumeState& volume : volumes) {
    if (volume.volume_id == volume_id) {
      return &volume;
    }
  }
  return nullptr;
}

auto ClientDomainSession::FindInFlightGrenade(
    const std::vector<InFlightGrenadeState>& grenades,
    GrenadeId                                grenade_id) const -> const InFlightGrenadeState* {
  for (const InFlightGrenadeState& grenade : grenades) {
    if (grenade.grenade_id == grenade_id) {
      return &grenade;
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

auto ClientDomainSession::FindPreviousLifecycle(
    EntityId entity_id) const -> std::optional<CombatantLifecycle> {
  for (const auto& entry : last_lifecycles_) {
    if (entry.first == entity_id) {
      return entry.second;
    }
  }
  return std::nullopt;
}

auto ClientDomainSession::FindPreviousWeaponLock(
    EntityId owner_id,
    WeaponId weapon_id) const -> std::optional<BiometricLockPhase> {
  for (const auto& entry : last_weapon_locks_) {
    if (entry.first.first == owner_id && entry.first.second == weapon_id) {
      return entry.second;
    }
  }
  return std::nullopt;
}

auto ClientDomainSession::FindPreviousThermalBand(
    EntityId entity_id) const -> std::optional<ThermalDetectionBand> {
  for (const auto& entry : last_thermal_bands_) {
    if (entry.first == entity_id) {
      return entry.second;
    }
  }
  return std::nullopt;
}

auto ClientDomainSession::ResolveEffectiveGravityForPlayer(
    const WorldSnapshot&  snapshot,
    const PlayerSnapshot& player,
    const Vec3&           position_cm) const -> EffectiveGravity {
  if (player.authoritative_gravity.has_value()) {
    return player.authoritative_gravity.value();
  }

  const GravityQueryContext query{
      player.entity_id,
      player.team_id,
      player.sector_id,
      position_cm,
  };
  return gravity_policy_->ResolveEffectiveGravity(
      snapshot.global_gravity,
      snapshot.anti_gravity_volumes,
      query,
      config_.anti_gravity_rules);
}

auto ClientDomainSession::InterpolateVolumes(
    const WorldSnapshot& from,
    const WorldSnapshot& to,
    float                alpha) const -> std::vector<AntiGravityVolumeState> {
  const WorldSnapshot&                discrete_ref = (alpha >= 1.0f) ? to : from;
  std::vector<AntiGravityVolumeState> result;
  result.reserve(discrete_ref.anti_gravity_volumes.size());

  for (const AntiGravityVolumeState& ref_vol : discrete_ref.anti_gravity_volumes) {
    AntiGravityVolumeState        vol      = ref_vol;
    const AntiGravityVolumeState* from_vol = FindVolumeState(from.anti_gravity_volumes, ref_vol.volume_id);
    const AntiGravityVolumeState* to_vol   = FindVolumeState(to.anti_gravity_volumes, ref_vol.volume_id);
    if (from_vol != nullptr && to_vol != nullptr) {
      vol.center_cm   = Lerp(from_vol->center_cm, to_vol->center_cm, alpha);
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

auto ClientDomainSession::InterpolateInFlightGrenades(
    const WorldSnapshot& from,
    const WorldSnapshot& to,
    float                alpha) const -> std::vector<InFlightGrenadeState> {
  const WorldSnapshot&              discrete_ref = (alpha >= 1.0f) ? to : from;
  std::vector<InFlightGrenadeState> result;
  result.reserve(discrete_ref.in_flight_grenades.size());

  for (const InFlightGrenadeState& ref_grenade : discrete_ref.in_flight_grenades) {
    InFlightGrenadeState        grenade = ref_grenade;
    const InFlightGrenadeState* from_g  = FindInFlightGrenade(from.in_flight_grenades, ref_grenade.grenade_id);
    const InFlightGrenadeState* to_g    = FindInFlightGrenade(to.in_flight_grenades, ref_grenade.grenade_id);
    if (from_g != nullptr && to_g != nullptr) {
      grenade.position_cm         = Lerp(from_g->position_cm, to_g->position_cm, alpha);
      grenade.velocity_cm_per_sec = Lerp(from_g->velocity_cm_per_sec, to_g->velocity_cm_per_sec, alpha);
      const float fuse            = Lerp(
          static_cast<float>(from_g->fuse_remaining_ms),
          static_cast<float>(to_g->fuse_remaining_ms),
          alpha);
      grenade.fuse_remaining_ms = static_cast<Milliseconds>(fuse);
    }
    result.push_back(grenade);
  }

  return result;
}

auto ClientDomainSession::InterpolatePose(
    const PlayerSnapshot& from,
    const PlayerSnapshot& to,
    float                 alpha) const -> EntityPose {
  return EntityPose{
      Lerp(from.pose.position_cm, to.pose.position_cm, alpha),
      Lerp(from.pose.velocity_cm_per_sec, to.pose.velocity_cm_per_sec, alpha),
      Slerp(from.pose.orientation, to.pose.orientation, alpha),
  };
}

} // namespace hyperion::domain
