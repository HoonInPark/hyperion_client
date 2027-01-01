#include "Network/ClientWireCodec.h"

#include <flatbuffers/flatbuffers.h>

#include <algorithm>

#include "ProtocolMetadata.h"
#include "hyperion_protocol_generated.h"

namespace hyperion::network {

namespace {

namespace fb = hyperion::protocol;

auto VerifyWirePacket(std::span<const std::uint8_t> bytes) -> const fb::WirePacket* {
  if (bytes.empty() || bytes.size() > kMaxWirePacketBytes) {
    return nullptr;
  }
  flatbuffers::Verifier verifier(bytes.data(), bytes.size());
  if (!fb::VerifyWirePacketBuffer(verifier)) {
    return nullptr;
  }
  return fb::GetWirePacket(bytes.data());
}

auto FromFbVec3(const fb::Vec3f* v) -> domain::Vec3 {
  if (v == nullptr) {
    return domain::Vec3{};
  }
  return domain::Vec3{v->x(), v->y(), v->z()};
}

auto FromFbQuat(const fb::Quatf* q) -> domain::Quat {
  if (q == nullptr) {
    return domain::Quat{};
  }
  return domain::Quat{q->x(), q->y(), q->z(), q->w()};
}

auto MapEnvironment(fb::EnvironmentKind env) -> domain::EnvironmentRegionKind {
  switch (env) {
    case fb::EnvironmentKind::Spaceship:
      return domain::EnvironmentRegionKind::Starship;
    case fb::EnvironmentKind::ColonyPlanet:
      return domain::EnvironmentRegionKind::ColonyPlanet;
    case fb::EnvironmentKind::EarthSurface:
      return domain::EnvironmentRegionKind::Earth;
    case fb::EnvironmentKind::EarthCoreElevator:
      return domain::EnvironmentRegionKind::EarthCoreElevator;
  }
  return domain::EnvironmentRegionKind::Earth;
}

auto MapGravityRegime(fb::GravityRegime regime) -> domain::GravityRegime { return static_cast<domain::GravityRegime>(regime); }

auto MapSectorGravityMode(fb::SectorGravityMode mode) -> domain::SectorGravityMode { return static_cast<domain::SectorGravityMode>(mode); }

auto MapElevatorPhase(fb::ElevatorTransitPhase phase) -> domain::ElevatorTransitPhase { return static_cast<domain::ElevatorTransitPhase>(phase); }

auto MapGravityEventScope(fb::GravityEventScope scope) -> domain::GravityEventScope { return static_cast<domain::GravityEventScope>(scope); }

auto MapGravityEventKind(fb::GravityEventKind kind) -> domain::GravityEventKind { return static_cast<domain::GravityEventKind>(kind); }

auto MapLocomotionToWire(domain::ControlMode mode) -> fb::LocomotionMode {
  switch (mode) {
    case domain::ControlMode::Grounded:
      return fb::LocomotionMode::Planar;
    case domain::ControlMode::ZeroGThruster:
      return fb::LocomotionMode::ZeroGThruster;
    case domain::ControlMode::AntiGravitySuspended:
      return fb::LocomotionMode::AntiGravSuspended;
  }
  return fb::LocomotionMode::Planar;
}

auto MapLocomotionFromWire(fb::LocomotionMode mode) -> domain::ControlMode {
  switch (mode) {
    case fb::LocomotionMode::Planar:
      return domain::ControlMode::Grounded;
    case fb::LocomotionMode::ZeroGThruster:
      return domain::ControlMode::ZeroGThruster;
    case fb::LocomotionMode::AntiGravSuspended:
      return domain::ControlMode::AntiGravitySuspended;
  }
  return domain::ControlMode::Grounded;
}

auto MapCoverFromWire(fb::CoverStatus status) -> domain::CoverState {
  switch (status) {
    case fb::CoverStatus::Exposed:
      return domain::CoverState::Exposed;
    case fb::CoverStatus::InCover:
      return domain::CoverState::InCover;
    case fb::CoverStatus::FlushedByAntiGravity:
      return domain::CoverState::FlushedByAntiGravity;
  }
  return domain::CoverState::Exposed;
}

auto MapSurfaceContactFromWire(fb::SurfaceContact contact) -> domain::GroundContactState {
  switch (contact) {
    case fb::SurfaceContact::Grounded:
      return domain::GroundContactState::OnSurface;
    case fb::SurfaceContact::Airborne:
      return domain::GroundContactState::Airborne;
    case fb::SurfaceContact::Floating:
      return domain::GroundContactState::Floating;
  }
  return domain::GroundContactState::OnSurface;
}

auto MapThrusterStatusFromWire(fb::ThrusterStatus  status,
                               domain::ControlMode mode) -> domain::ThrusterStatus {
  switch (status) {
    case fb::ThrusterStatus::Ready:
      return (mode == domain::ControlMode::Grounded) ? domain::ThrusterStatus::InactiveInGravity : domain::ThrusterStatus::Ready;
    case fb::ThrusterStatus::Reloading:
      return domain::ThrusterStatus::Reloading;
    case fb::ThrusterStatus::Depleted:
      return domain::ThrusterStatus::Depleted;
  }
  return domain::ThrusterStatus::Ready;
}

auto MapRejectReason(fb::HandshakeRejectReason reason) -> HandshakeStatus {
  switch (reason) {
    case fb::HandshakeRejectReason::None:
      return HandshakeStatus::Accepted;
    case fb::HandshakeRejectReason::ProtocolVersionMismatch:
      return HandshakeStatus::ProtocolVersionMismatch;
    case fb::HandshakeRejectReason::SchemaHashMismatch:
      return HandshakeStatus::SchemaHashMismatch;
    case fb::HandshakeRejectReason::ServerFull:
      return HandshakeStatus::ServerFull;
    case fb::HandshakeRejectReason::MalformedRequest:
      return HandshakeStatus::MalformedRequest;
  }
  return HandshakeStatus::UnknownRejected;
}

auto DeriveGravityFieldMode(const domain::SectorGravityState& sector) -> domain::GravityFieldMode {
  if (sector.warning_remaining_ms > 0) {
    return (sector.current_gravity_mg == 0) ? domain::GravityFieldMode::TransitioningToGravity : domain::GravityFieldMode::TransitioningToZeroG;
  }
  if (sector.current_gravity_mg == 0 || sector.mode == domain::SectorGravityMode::ArtificialOffline || sector.mode == domain::SectorGravityMode::CoreTransitZeroG) {
    return domain::GravityFieldMode::ZeroGravity;
  }
  if (sector.current_gravity_mg < 0 || sector.mode == domain::SectorGravityMode::ArtificialInverted) {
    return domain::GravityFieldMode::Inverted;
  }
  return domain::GravityFieldMode::Normal;
}

auto DeriveGravityCause(const domain::SectorGravityState& sector) -> domain::GravityCause {
  if (sector.region == domain::EnvironmentRegionKind::EarthCoreElevator || sector.mode == domain::SectorGravityMode::CoreTransitZeroG) {
    return domain::GravityCause::EarthCoreElevatorTransit;
  }
  if (sector.region == domain::EnvironmentRegionKind::Starship) {
    return (sector.mode == domain::SectorGravityMode::ArtificialOffline) ? domain::GravityCause::StarshipGeneratorOffline : domain::GravityCause::StarshipGenerator;
  }
  return domain::GravityCause::PlanetaryDefault;
}

auto DecodeMatchConfig(const fb::MatchConfig* cfg) -> domain::MatchConfig {
  domain::MatchConfig out{};
  if (cfg == nullptr) {
    return out;
  }
  out.tick_rate_hz                = cfg->tick_rate_hz();
  out.snapshot_rate_hz            = cfg->snapshot_rate_hz();
  out.recommended_interp_delay_ms = cfg->recommended_interp_delay_ms();
  out.max_render_clock_drift_ms   = cfg->max_render_clock_drift_ms();
  out.pending_command_timeout_ms  = cfg->pending_command_timeout_ms();
  out.snapshot_buffer_capacity    = cfg->snapshot_buffer_capacity();

  out.allow_thruster_escape_in_anti_gravity = cfg->allow_thruster_escape_in_anti_gravity();
  out.grenade_affects_owner                 = cfg->grenade_affects_owner();
  out.grenade_affects_allies                = cfg->grenade_affects_allies();
  out.grenade_affects_enemies               = cfg->grenade_affects_enemies();
  out.flush_cover_immediately_in_field      = cfg->flush_cover_immediately_in_field();
  out.flush_lift_height_threshold_cm        = cfg->flush_lift_height_threshold_cm();
  out.grenade_max_count                     = cfg->grenade_max_count();
  out.grenade_cooldown_ms                   = cfg->grenade_cooldown_ms();
  out.grenade_fuse_duration_ms              = cfg->grenade_fuse_duration_ms();
  out.grenade_field_duration_ms             = cfg->grenade_field_duration_ms();
  out.grenade_field_radius_cm               = cfg->grenade_field_radius_cm();
  out.grenade_lift_gravity_mg               = cfg->grenade_lift_gravity_mg();

  out.thruster_max_fuel_units          = cfg->thruster_max_fuel_units();
  out.thruster_max_reserve_cartridges  = cfg->thruster_max_reserve_cartridges();
  out.thruster_low_fuel_ratio_permille = cfg->thruster_low_fuel_ratio_permille();
  out.thruster_reload_duration_ms      = cfg->thruster_reload_duration_ms();
  out.thruster_translate_units_per_sec = cfg->thruster_translate_units_per_sec();
  out.thruster_boost_units_per_sec     = cfg->thruster_boost_units_per_sec();
  out.thruster_brake_units_per_sec     = cfg->thruster_brake_units_per_sec();
  out.thruster_stabilize_units_per_sec = cfg->thruster_stabilize_units_per_sec();

  out.max_rewind_ms          = cfg->max_rewind_ms();
  out.reject_above_rewind_ms = cfg->reject_above_rewind_ms();
  out.future_tolerance_ms    = cfg->future_tolerance_ms();
  return out;
}

auto DecodeDomainEvent(const fb::WireDomainEvent& ev,
                       domain::ServerTick         tick) -> std::optional<domain::DomainEvent> {
  domain::DomainEvent out{};
  out.server_tick             = tick;
  out.entity_id               = ev.actor_id();
  out.secondary_entity_id     = ev.secondary_actor_id();
  out.sector_id               = ev.sector_id();
  out.volume_id               = ev.entity_id();
  out.input_sequence          = ev.input_sequence();
  out.gravity_mg              = ev.gravity_mg();
  out.duration_ms             = ev.duration_ms();
  out.value_a                 = ev.value_a();
  out.value_b                 = ev.value_b();
  out.value_c                 = ev.value_c();
  out.sector_gravity_mode     = MapSectorGravityMode(ev.sector_gravity_mode());
  out.elevator_phase          = MapElevatorPhase(ev.elevator_phase());
  out.gravity_event_scope     = MapGravityEventScope(ev.gravity_event_scope());
  out.gravity_event_kind      = MapGravityEventKind(ev.gravity_event_kind());
  out.gravity_regime          = MapGravityRegime(ev.gravity_regime());
  out.previous_control_mode   = MapLocomotionFromWire(ev.previous_locomotion_mode());
  out.current_control_mode    = MapLocomotionFromWire(ev.next_locomotion_mode());
  out.thruster_maneuver       = static_cast<domain::ThrusterManeuver>(ev.thruster_maneuver());
  out.weapon_ballistics       = static_cast<domain::WeaponBallisticsKind>(ev.weapon_ballistics());
  out.projectile_gravity_mode = static_cast<domain::ProjectileGravityMode>(ev.projectile_gravity_mode());
  out.hit_outcome             = static_cast<domain::HitResolutionOutcome>(ev.hit_outcome());
  out.hit_zone                = static_cast<domain::HitZone>(ev.hit_zone());
  out.action_kind             = static_cast<domain::DiscreteActionKind>(ev.action_kind());
  out.rejection_reason        = static_cast<domain::CommandRejectionReason>(ev.rejection_reason());

  switch (ev.type()) {
    case fb::DomainEventType::SectorGravityChanged:
      out.kind = domain::DomainEventKind::GravityModeChanged;
      return out;
    case fb::DomainEventType::GlobalGravityEventStarted:
      out.kind = domain::DomainEventKind::GravityModeChanged;
      return out;
    case fb::DomainEventType::GlobalGravityEventEnded:
      out.kind = domain::DomainEventKind::GravityModeChanged;
      return out;
    case fb::DomainEventType::GravityTransitionWarning:
      out.kind = domain::DomainEventKind::GravityTransitionWarning;
      return out;
    case fb::DomainEventType::LocomotionModeChanged:
      out.kind = domain::DomainEventKind::ControlModeChanged;
      return out;
    case fb::DomainEventType::CoverStatusChanged:
      if (ev.next_cover_status() == fb::CoverStatus::FlushedByAntiGravity) {
        out.kind = domain::DomainEventKind::EntityCoverFlushed;
        return out;
      }
      return std::nullopt;
    case fb::DomainEventType::ThrusterEngaged:
      out.kind                    = domain::DomainEventKind::ThrusterStatusChanged;
      out.current_thruster_status = domain::ThrusterStatus::Thrusting;
      return out;
    case fb::DomainEventType::ThrusterFuelDepleted:
      out.kind                    = domain::DomainEventKind::ThrusterStatusChanged;
      out.current_thruster_status = domain::ThrusterStatus::Depleted;
      return out;
    case fb::DomainEventType::ThrusterReloadStarted:
      out.kind                    = domain::DomainEventKind::ThrusterStatusChanged;
      out.current_thruster_status = domain::ThrusterStatus::Reloading;
      return out;
    case fb::DomainEventType::ThrusterReloadCompleted:
      out.kind                    = domain::DomainEventKind::ThrusterStatusChanged;
      out.current_thruster_status = domain::ThrusterStatus::Ready;
      return out;
    case fb::DomainEventType::AntiGravityGrenadeThrown:
      out.kind = domain::DomainEventKind::AntiGravityGrenadeThrown;
      return out;
    case fb::DomainEventType::AntiGravityFieldActivated:
      out.kind = domain::DomainEventKind::AntiGravityVolumeSpawned;
      return out;
    case fb::DomainEventType::AntiGravityFieldExpired:
      out.kind = domain::DomainEventKind::AntiGravityVolumeExpired;
      return out;
    case fb::DomainEventType::WeaponFired:
      out.kind = domain::DomainEventKind::WeaponFired;
      return out;
    case fb::DomainEventType::WeaponReloadStarted:
      out.kind = domain::DomainEventKind::WeaponReloadStarted;
      return out;
    case fb::DomainEventType::WeaponReloadCompleted:
      out.kind = domain::DomainEventKind::WeaponReloadCompleted;
      return out;
    case fb::DomainEventType::WeaponProjectileLaunched:
      out.kind = domain::DomainEventKind::WeaponProjectileLaunched;
      return out;
    case fb::DomainEventType::WeaponProjectileExpired:
      out.kind = domain::DomainEventKind::WeaponProjectileExpired;
      return out;
    case fb::DomainEventType::ShotResolved:
      out.kind = domain::DomainEventKind::ShotResolved;
      return out;
    case fb::DomainEventType::CombatantDamaged:
      out.kind = domain::DomainEventKind::CombatantDamaged;
      return out;
    case fb::DomainEventType::CombatantEliminated:
      out.kind = domain::DomainEventKind::CombatantEliminated;
      return out;
    case fb::DomainEventType::CommandAcknowledged:
      out.kind = (out.rejection_reason == domain::CommandRejectionReason::None) ? domain::DomainEventKind::CommandAcknowledged : domain::DomainEventKind::CommandRejected;
      return out;
  }
  return std::nullopt;
}

auto FinalizePacket(flatbuffers::FlatBufferBuilder& builder,
                    fb::WirePayload                 payload_type,
                    flatbuffers::Offset<void>       payload_offset) -> std::vector<std::uint8_t> {
  const auto packet = fb::CreateWirePacket(builder, payload_type, payload_offset);
  builder.Finish(packet);
  const std::uint8_t* ptr = builder.GetBufferPointer();
  return std::vector<std::uint8_t>(ptr, ptr + builder.GetSize());
}

} // namespace

auto ClientWireCodec::ExpectedProtocolVersion() -> std::string_view { return kExpectedProtocolVersion; }

auto ClientWireCodec::ExpectedSchemaSha256() -> std::string_view { return kExpectedSchemaSha256; }

auto ClientWireCodec::FrameTcpPacket(std::span<const std::uint8_t> payload) -> std::vector<std::uint8_t> {
  const std::uint32_t       len = static_cast<std::uint32_t>(payload.size());
  std::vector<std::uint8_t> framed;
  framed.reserve(4 + payload.size());
  framed.push_back(static_cast<std::uint8_t>(len & 0xFFU));
  framed.push_back(static_cast<std::uint8_t>((len >> 8) & 0xFFU));
  framed.push_back(static_cast<std::uint8_t>((len >> 16) & 0xFFU));
  framed.push_back(static_cast<std::uint8_t>((len >> 24) & 0xFFU));
  framed.insert(framed.end(), payload.begin(), payload.end());
  return framed;
}

auto ClientWireCodec::TryExtractTcpFrame(std::vector<std::uint8_t>& recv_buf,
                                         std::vector<std::uint8_t>& out_payload) -> bool {
  if (recv_buf.size() < 4) {
    return false;
  }

  const std::uint32_t len =
      static_cast<std::uint32_t>(recv_buf[0]) | (static_cast<std::uint32_t>(recv_buf[1]) << 8) | (static_cast<std::uint32_t>(recv_buf[2]) << 16) | (static_cast<std::uint32_t>(recv_buf[3]) << 24);
  if (len == 0 || len > kMaxWirePacketBytes) {
    recv_buf.clear();
    return false;
  }

  if (recv_buf.size() < static_cast<std::size_t>(4) + len) {
    return false;
  }

  const auto start_it = recv_buf.begin() + 4;
  const auto end_it   = start_it + static_cast<std::ptrdiff_t>(len);
  out_payload.assign(start_it, end_it);
  recv_buf.erase(recv_buf.begin(), end_it);
  return true;
}

auto ClientWireCodec::EncodeHandshakeRequest(std::string_view protocol_version,
                                             std::string_view schema_sha256,
                                             std::string_view client_name,
                                             std::uint16_t    client_udp_bind_number) -> std::vector<std::uint8_t> {
  flatbuffers::FlatBufferBuilder builder(256);
  const auto                     ver_off  = builder.CreateString(protocol_version.data(), protocol_version.size());
  const auto                     sha_off  = builder.CreateString(schema_sha256.data(), schema_sha256.size());
  const auto                     name_off = builder.CreateString(client_name.data(), client_name.size());
  const auto                     req      = fb::CreateHandshakeRequest(builder, ver_off, sha_off, name_off, client_udp_bind_number);
  return FinalizePacket(builder, fb::WirePayload::HandshakeRequest, req.Union());
}

auto ClientWireCodec::EncodeClientInput(const domain::PlayerCommand& command) -> std::vector<std::uint8_t> {
  flatbuffers::FlatBufferBuilder builder(256);
  const fb::Quatf                orient(command.orientation.x, command.orientation.y, command.orientation.z, command.orientation.w);
  const fb::Vec3f                aim_origin(command.aim_origin_cm.x, command.aim_origin_cm.y, command.aim_origin_cm.z);
  const fb::Vec3f                aim_dir(command.aim_direction.x, command.aim_direction.y, command.aim_direction.z);
  const domain::Vec3             move =
      (command.expected_control_mode == domain::ControlMode::Grounded) ? domain::Vec3{command.movement.ground_forward, command.movement.ground_strafe, 0.0f} : command.movement.thrust_vector;
  const fb::Vec3f move_vec(move.x, move.y, move.z);

  const auto cmd_off = fb::CreateClientInputCommand(builder,
                                                    command.sender_entity_id,
                                                    command.sequence,
                                                    command.ack_server_tick,
                                                    command.client_timestamp_ms,
                                                    MapLocomotionToWire(command.expected_control_mode),
                                                    command.look_angles.yaw_deg,
                                                    command.look_angles.pitch_deg,
                                                    command.look_angles.roll_deg,
                                                    &orient,
                                                    &aim_origin,
                                                    &aim_dir,
                                                    &move_vec,
                                                    static_cast<fb::ThrusterManeuver>(command.thruster_maneuver),
                                                    command.thruster_duration_ms,
                                                    command.weapon_id,
                                                    command.fire_requested,
                                                    command.reload_weapon_requested,
                                                    command.reload_thruster_requested,
                                                    command.throw_anti_gravity_grenade_requested);
  return FinalizePacket(builder, fb::WirePayload::ClientInputCommand, cmd_off.Union());
}

auto ClientWireCodec::EncodeHeartbeatPing(domain::Milliseconds client_time_ms) -> std::vector<std::uint8_t> {
  flatbuffers::FlatBufferBuilder builder(64);
  const auto                     ping = fb::CreateHeartbeatPing(builder, client_time_ms);
  return FinalizePacket(builder, fb::WirePayload::HeartbeatPing, ping.Union());
}

auto ClientWireCodec::DecodeHandshakeResponse(std::span<const std::uint8_t> bytes) -> std::optional<HandshakeOutcome> {
  const fb::WirePacket* packet = VerifyWirePacket(bytes);
  if (packet == nullptr || packet->payload_type() != fb::WirePayload::HandshakeResponse) {
    return std::nullopt;
  }

  const fb::HandshakeResponse* resp = packet->payload_as_HandshakeResponse();
  if (resp == nullptr) {
    return std::nullopt;
  }

  HandshakeOutcome out{};
  out.status = resp->accepted() ? HandshakeStatus::Accepted : MapRejectReason(resp->reject_reason());
  if (!resp->accepted() && out.status == HandshakeStatus::Accepted) {
    out.status = HandshakeStatus::UnknownRejected;
  }
  out.assigned_actor_id      = resp->assigned_actor_id();
  out.assigned_team_id       = resp->assigned_team_id();
  out.initial_sector_id      = resp->initial_sector_id();
  out.server_udp_bind_number = resp->server_udp_bind_number();
  out.match_config           = DecodeMatchConfig(resp->match_config());
  if (resp->server_protocol_version() != nullptr) {
    out.server_protocol_version = resp->server_protocol_version()->str();
  }
  if (resp->server_schema_sha256() != nullptr) {
    out.server_schema_sha256 = resp->server_schema_sha256()->str();
  }
  return out;
}

auto ClientWireCodec::DecodeWorldSnapshot(std::span<const std::uint8_t> bytes) -> std::optional<domain::WorldSnapshot> {
  const fb::WirePacket* packet = VerifyWirePacket(bytes);
  if (packet == nullptr || packet->payload_type() != fb::WirePayload::ServerWorldSnapshot) {
    return std::nullopt;
  }

  const fb::ServerWorldSnapshot* snap = packet->payload_as_ServerWorldSnapshot();
  if (snap == nullptr) {
    return std::nullopt;
  }

  domain::WorldSnapshot out{};
  out.server_tick           = snap->server_tick();
  out.server_time_ms        = snap->server_time_ms();
  out.cover_evaluation_mode = domain::CoverEvaluationMode::TrustServerAuthoritative;

  if (snap->command_acks() != nullptr) {
    out.command_acks.reserve(snap->command_acks()->size());
    for (const fb::CommandAck* ack : *snap->command_acks()) {
      if (ack == nullptr) {
        continue;
      }
      out.command_acks.push_back(domain::CommandAck{
          ack->input_sequence(),
          static_cast<domain::DiscreteActionKind>(ack->action_kind()),
          static_cast<domain::CommandRejectionReason>(ack->rejection_reason()),
      });
    }
  }

  if (snap->sectors() != nullptr) {
    out.sectors.reserve(snap->sectors()->size());
    for (const fb::SectorGravitySnapshot* sector : *snap->sectors()) {
      if (sector == nullptr) {
        continue;
      }
      out.sectors.push_back(domain::SectorGravityState{
          sector->sector_id(),
          MapEnvironment(sector->environment()),
          MapSectorGravityMode(sector->mode()),
          MapElevatorPhase(sector->transit_phase()),
          sector->current_gravity_mg(),
          sector->warning_remaining_ms(),
      });
    }
    if (!out.sectors.empty()) {
      const domain::SectorGravityState& primary   = out.sectors.front();
      out.global_gravity.region                   = primary.region;
      out.global_gravity.mode                     = DeriveGravityFieldMode(primary);
      out.global_gravity.cause                    = DeriveGravityCause(primary);
      out.global_gravity.gravity_mg               = primary.current_gravity_mg;
      out.global_gravity.acceleration_cm_per_sec2 = domain::Vec3{0.0f, 0.0f, -static_cast<float>(primary.current_gravity_mg) * domain::kGravityCmPerSec2PerMg};
      out.global_gravity.transit_phase            = primary.transit_phase;
      out.global_gravity.transition_remaining_ms  = primary.warning_remaining_ms;
    }
  }

  if (snap->active_global_gravity_event() != nullptr) {
    const fb::GravityEventSnapshot* ge = snap->active_global_gravity_event();
    if (ge->event_id() != domain::kInvalidGravityEventId) {
      out.active_global_gravity_event = domain::GravityEventState{
          ge->event_id(),
          MapGravityEventScope(ge->scope()),
          ge->target_sector_id(),
          MapGravityEventKind(ge->kind()),
          ge->override_gravity_mg(),
          ge->remaining_ms(),
      };
    }
  }

  if (snap->players() != nullptr) {
    out.players.reserve(snap->players()->size());
    for (const fb::PlayerStateSnapshot* p : *snap->players()) {
      if (p == nullptr) {
        continue;
      }
      domain::PlayerSnapshot player{};
      player.entity_id                    = p->actor_id();
      player.team_id                      = p->team_id();
      player.sector_id                    = p->sector_id();
      player.pose.position_cm             = FromFbVec3(p->position_cm());
      player.pose.velocity_cm_per_sec     = FromFbVec3(p->velocity_cm_per_sec());
      player.pose.orientation             = FromFbQuat(p->orientation());
      player.health                       = p->health();
      player.max_health                   = p->max_health();
      player.shield                       = p->shield();
      player.max_shield                   = p->max_shield();
      player.lifecycle                    = static_cast<domain::CombatantLifecycle>(p->lifecycle());
      player.ground_contact               = MapSurfaceContactFromWire(p->surface_contact());
      const domain::ControlMode ctrl_mode = MapLocomotionFromWire(p->locomotion_mode());
      player.authoritative_control_mode   = ctrl_mode;
      player.cover_state                  = MapCoverFromWire(p->cover_status());

      if (p->effective_gravity() != nullptr) {
        const fb::EffectiveGravityState* eg = p->effective_gravity();
        domain::EffectiveGravity         eff{};
        eff.gravity_mg               = eg->gravity_mg();
        eff.regime                   = MapGravityRegime(eg->regime());
        eff.acceleration_cm_per_sec2 = domain::Vec3{0.0f, 0.0f, -static_cast<float>(eg->gravity_mg()) * domain::kGravityCmPerSec2PerMg};
        eff.magnitude_cm_per_sec2    = domain::Length(eff.acceleration_cm_per_sec2);
        eff.mode = (eg->gravity_mg() == 0) ? domain::GravityFieldMode::ZeroGravity
                                           : ((eg->gravity_mg() < 0 || eff.regime == domain::GravityRegime::AntiGravityField) ? domain::GravityFieldMode::Inverted : domain::GravityFieldMode::Normal);
        eff.primary_cause = (eff.regime == domain::GravityRegime::AntiGravityField) ? domain::GravityCause::AntiGravityVolume : domain::GravityCause::PlanetaryDefault;
        if (eg->dominant_field_id() != domain::kInvalidVolumeId) {
          eff.influencing_volume_id = eg->dominant_field_id();
        }
        if (eg->dominant_event_id() != domain::kInvalidGravityEventId) {
          eff.dominant_event_id = eg->dominant_event_id();
        }
        player.authoritative_gravity = eff;
      }

      if (p->thruster() != nullptr) {
        const fb::ThrusterSnapshot* t          = p->thruster();
        player.thruster.continuous_fuel_units  = t->continuous_fuel_units();
        player.thruster.max_fuel_units         = t->max_fuel_units();
        player.thruster.reserve_cartridges     = t->reserve_cartridges();
        player.thruster.max_reserve_cartridges = t->max_reserve_cartridges();
        player.thruster.status                 = MapThrusterStatusFromWire(t->status(), ctrl_mode);
        player.thruster.reload_remaining_ms    = t->reload_remaining_ms();
      }

      if (p->grenade_inventory() != nullptr) {
        const fb::GrenadeInventorySnapshot* g          = p->grenade_inventory();
        player.grenade_inventory.remaining_grenades    = g->remaining_grenades();
        player.grenade_inventory.max_grenades          = g->max_grenades();
        player.grenade_inventory.cooldown_remaining_ms = g->cooldown_remaining_ms();
      }

      out.players.push_back(player);
    }
  }

  if (snap->in_flight_grenades() != nullptr) {
    out.in_flight_grenades.reserve(snap->in_flight_grenades()->size());
    for (const fb::InFlightGrenadeSnapshot* g : *snap->in_flight_grenades()) {
      if (g == nullptr) {
        continue;
      }
      out.in_flight_grenades.push_back(domain::InFlightGrenadeState{
          g->grenade_id(),
          g->owner_actor_id(),
          g->sector_id(),
          FromFbVec3(g->position_cm()),
          FromFbVec3(g->velocity_cm_per_sec()),
          g->fuse_remaining_ms(),
      });
    }
  }

  if (snap->active_anti_gravity_fields() != nullptr) {
    out.anti_gravity_volumes.reserve(snap->active_anti_gravity_fields()->size());
    for (const fb::AntiGravityFieldSnapshot* f : *snap->active_anti_gravity_fields()) {
      if (f == nullptr) {
        continue;
      }
      domain::AntiGravityVolumeState vol{};
      vol.volume_id             = f->field_id();
      vol.source_grenade_id     = f->source_grenade_id();
      vol.owner_entity_id       = f->owner_actor_id();
      vol.sector_id             = f->sector_id();
      vol.center_cm             = FromFbVec3(f->center_cm());
      vol.radius_cm             = f->radius_cm();
      vol.lift_direction        = domain::Vec3{0.0f, 0.0f, 1.0f};
      vol.lift_gravity_mg       = f->lift_gravity_mg();
      vol.remaining_duration_ms = f->remaining_ms();
      vol.phase                 = domain::AntiGravityVolumePhase::Active;
      out.anti_gravity_volumes.push_back(vol);
    }
  }

  if (snap->events() != nullptr) {
    out.server_events.reserve(snap->events()->size());
    for (const fb::WireDomainEvent* ev : *snap->events()) {
      if (ev == nullptr) {
        continue;
      }
      const std::optional<domain::DomainEvent> decoded = DecodeDomainEvent(*ev, out.server_tick);
      if (decoded.has_value()) {
        out.server_events.push_back(decoded.value());
      }
    }
  }

  return out;
}

auto ClientWireCodec::DecodeHeartbeatPong(std::span<const std::uint8_t> bytes) -> std::optional<std::pair<domain::Milliseconds,
                                                                                                          domain::Milliseconds>> {
  const fb::WirePacket* packet = VerifyWirePacket(bytes);
  if (packet == nullptr || packet->payload_type() != fb::WirePayload::HeartbeatPong) {
    return std::nullopt;
  }

  const fb::HeartbeatPong* pong = packet->payload_as_HeartbeatPong();
  if (pong == nullptr) {
    return std::nullopt;
  }

  return std::make_pair(pong->client_time_ms(), pong->server_time_ms());
}

} // namespace hyperion::network
