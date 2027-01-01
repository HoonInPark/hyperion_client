#include "Stub/StubLogSink.h"

#include <iomanip>

namespace hyperion::stub {

namespace {

auto RegionLabel(domain::EnvironmentRegionKind region) -> std::string_view {
  switch (region) {
    case domain::EnvironmentRegionKind::Starship:
      return "우주선(Starship)";
    case domain::EnvironmentRegionKind::ColonyPlanet:
      return "식민지 행성(ColonyPlanet)";
    case domain::EnvironmentRegionKind::Earth:
      return "지구(Earth)";
    case domain::EnvironmentRegionKind::EarthCoreElevator:
      return "지구 중심부 엘리베이터(EarthCoreElevator)";
    case domain::EnvironmentRegionKind::OrbitalTransit:
      return "궤도 이동 구간(OrbitalTransit)";
  }
  return "알 수 없는 구역";
}

auto GravityModeLabel(domain::GravityFieldMode mode) -> std::string_view {
  switch (mode) {
    case domain::GravityFieldMode::Normal:
      return "정상 중력";
    case domain::GravityFieldMode::Inverted:
      return "역중력/반중력";
    case domain::GravityFieldMode::ZeroGravity:
      return "완전 무중력";
    case domain::GravityFieldMode::TransitioningToZeroG:
      return "무중력 전환 경고";
    case domain::GravityFieldMode::TransitioningToGravity:
      return "중력 복귀 경고";
  }
  return "알 수 없는 중력 모드";
}

auto GravityCauseLabel(domain::GravityCause cause) -> std::string_view {
  switch (cause) {
    case domain::GravityCause::PlanetaryDefault:
      return "행성 기본 중력";
    case domain::GravityCause::StarshipGenerator:
      return "우주선 중력발생기 가동";
    case domain::GravityCause::StarshipGeneratorOffline:
      return "우주선 중력발생기 오프라인";
    case domain::GravityCause::PlanetaryZeroGTransit:
      return "행성 무중력 통과 구간";
    case domain::GravityCause::EarthCoreElevatorTransit:
      return "지구 중심부 엘리베이터 무중력 통과";
    case domain::GravityCause::AntiGravityVolume:
      return "국소 반중력 수류탄 볼륨";
  }
  return "알 수 없는 원인";
}

auto ControlModeLabel(domain::ControlMode mode) -> std::string_view {
  switch (mode) {
    case domain::ControlMode::Grounded:
      return "Grounded(평지 보행)";
    case domain::ControlMode::ZeroGThruster:
      return "ZeroGThruster(6DoF 추진체)";
    case domain::ControlMode::AntiGravitySuspended:
      return "AntiGravitySuspended(반중력 부유)";
  }
  return "알 수 없는 조작 모드";
}

auto CapabilityLabel(domain::LocomotionCapability cap) -> std::string_view {
  switch (cap) {
    case domain::LocomotionCapability::FullGrounded:
      return "FullGrounded(평지 이동)";
    case domain::LocomotionCapability::ZeroGThrusterActive:
      return "ZeroGThrusterActive(추진 가속)";
    case domain::LocomotionCapability::ZeroGDriftOnly:
      return "ZeroGDriftOnly(연료 고갈·관성 표류)";
    case domain::LocomotionCapability::SuspendedNoMovement:
      return "SuspendedNoMovement(부유·이동 불가)";
    case domain::LocomotionCapability::SuspendedThrusterEscape:
      return "SuspendedThrusterEscape(부유 탈출 추진)";
    case domain::LocomotionCapability::EliminatedNoInput:
      return "EliminatedNoInput(사망·입력 차단)";
  }
  return "알 수 없는 이동 능력";
}

auto ThrusterStatusLabel(domain::ThrusterStatus status) -> std::string_view {
  switch (status) {
    case domain::ThrusterStatus::Ready:
      return "Ready(대기)";
    case domain::ThrusterStatus::Thrusting:
      return "Thrusting(추진 분사)";
    case domain::ThrusterStatus::Depleted:
      return "Depleted(연료 고갈)";
    case domain::ThrusterStatus::Reloading:
      return "Reloading(카트리지 재장전)";
    case domain::ThrusterStatus::InactiveInGravity:
      return "InactiveInGravity(중력권 비활성)";
  }
  return "알 수 없는 추진체 상태";
}

auto HudAlertLabel(domain::ThrusterHudAlert alert) -> std::string_view {
  switch (alert) {
    case domain::ThrusterHudAlert::Nominal:
      return "Nominal(정상)";
    case domain::ThrusterHudAlert::LowFuel:
      return "LowFuel(연료 부족 경고)";
    case domain::ThrusterHudAlert::DepletedCartridgeAvailable:
      return "DepletedCartridgeAvailable(고갈·카트리지 있음)";
    case domain::ThrusterHudAlert::DepletedNoCartridges:
      return "DepletedNoCartridges(고갈·카트리지 없음)";
    case domain::ThrusterHudAlert::Reloading:
      return "Reloading(재장전 중)";
  }
  return "알 수 없는 경고";
}

auto CoverStateLabel(domain::CoverState cover) -> std::string_view {
  switch (cover) {
    case domain::CoverState::Exposed:
      return "Exposed(노출)";
    case domain::CoverState::InCover:
      return "InCover(엄폐 중)";
    case domain::CoverState::FlushedByAntiGravity:
      return "FlushedByAntiGravity(반중력 엄폐 해제)";
  }
  return "알 수 없는 엄폐 상태";
}

auto ActionKindLabel(domain::DiscreteActionKind kind) -> std::string_view {
  switch (kind) {
    case domain::DiscreteActionKind::ReloadThrusterCartridge:
      return "추진체 카트리지 재장전";
    case domain::DiscreteActionKind::ThrowAntiGravityGrenade:
      return "반중력 수류탄 투척";
    case domain::DiscreteActionKind::FireWeapon:
      return "무기 사격";
    case domain::DiscreteActionKind::ReloadWeapon:
      return "무기 재장전";
    case domain::DiscreteActionKind::ThrusterManeuver:
      return "추진체 기동";
  }
  return "알 수 없는 액션";
}

auto RejectionLabel(domain::CommandRejectionReason reason) -> std::string_view {
  switch (reason) {
    case domain::CommandRejectionReason::None:
      return "없음";
    case domain::CommandRejectionReason::InvalidControlMode:
      return "잘못된 조작 모드";
    case domain::CommandRejectionReason::InsufficientResource:
      return "자원 부족";
    case domain::CommandRejectionReason::OnCooldown:
      return "쿨다운 중";
    case domain::CommandRejectionReason::DuplicateSequence:
      return "중복 시퀀스";
    case domain::CommandRejectionReason::OutOfSyncTick:
      return "틱 불일치";
    case domain::CommandRejectionReason::InvalidTimestamp:
      return "잘못된 타임스탬프";
    case domain::CommandRejectionReason::ActorEliminated:
      return "사망 상태";
    case domain::CommandRejectionReason::ServerDenied:
      return "서버 거부";
  }
  return "알 수 없는 거부 사유";
}

auto DispatchStatusLabel(domain::CommandDispatchStatus status) -> std::string_view {
  switch (status) {
    case domain::CommandDispatchStatus::Sent:
      return "Sent";
    case domain::CommandDispatchStatus::NoAuthoritativeSnapshot:
      return "NoAuthoritativeSnapshot";
    case domain::CommandDispatchStatus::ActorEliminated:
      return "ActorEliminated";
    case domain::CommandDispatchStatus::DispatcherMissing:
      return "DispatcherMissing";
    case domain::CommandDispatchStatus::DispatchFailed:
      return "DispatchFailed";
  }
  return "Unknown";
}

auto ReloadBlockLabel(domain::ThrusterReloadCheck check) -> std::string_view {
  switch (check) {
    case domain::ThrusterReloadCheck::Allowed:
      return "Allowed";
    case domain::ThrusterReloadCheck::NoCartridgesRemaining:
      return "NoCartridgesRemaining";
    case domain::ThrusterReloadCheck::FuelAlreadyFull:
      return "FuelAlreadyFull";
    case domain::ThrusterReloadCheck::AlreadyReloading:
      return "AlreadyReloading";
    case domain::ThrusterReloadCheck::RequestPending:
      return "RequestPending(중복 요청 차단)";
    case domain::ThrusterReloadCheck::ActorEliminated:
      return "ActorEliminated";
  }
  return "Unknown";
}

auto GrenadeBlockLabel(domain::GrenadeThrowCheck check) -> std::string_view {
  switch (check) {
    case domain::GrenadeThrowCheck::Allowed:
      return "Allowed";
    case domain::GrenadeThrowCheck::NoGrenadesRemaining:
      return "NoGrenadesRemaining";
    case domain::GrenadeThrowCheck::OnCooldown:
      return "OnCooldown";
    case domain::GrenadeThrowCheck::RequestPending:
      return "RequestPending(중복 요청 차단)";
    case domain::GrenadeThrowCheck::ActorEliminated:
      return "ActorEliminated";
  }
  return "Unknown";
}

}

StubLogSink::StubLogSink(std::ostream& out) : out_(out) {}

auto StubLogSink::OnDomainEvent(const domain::DomainEvent& event) -> void {
  ++event_count_;
  out_ << "  [EVENT #" << event_count_ << " | tick=" << event.server_tick << "] ";

  switch (event.kind) {
    case domain::DomainEventKind::GravityModeChanged:
      out_ << "중력 상태 변화: " << RegionLabel(event.environment_region) << " | "
           << GravityModeLabel(event.previous_gravity_mode) << " -> "
           << GravityModeLabel(event.current_gravity_mode) << " (원인: "
           << GravityCauseLabel(event.gravity_cause) << ", " << event.gravity_mg << "mG)\n";
      return;
    case domain::DomainEventKind::GravityTransitionWarning:
      out_ << "중력 전환 경고: sector=" << event.sector_id
           << " upcoming=" << event.gravity_mg << "mG"
           << " remaining=" << event.duration_ms << "ms\n";
      return;
    case domain::DomainEventKind::ControlModeChanged:
      out_ << "조작 모드 전환(플레이어 #" << event.entity_id << "): "
           << ControlModeLabel(event.previous_control_mode) << " -> "
           << ControlModeLabel(event.current_control_mode) << " (원인: "
           << GravityCauseLabel(event.gravity_cause) << ")\n";
      return;
    case domain::DomainEventKind::ThrusterStatusChanged:
      out_ << "추진체 상태 변화(플레이어 #" << event.entity_id << "): "
           << ThrusterStatusLabel(event.previous_thruster_status) << " -> "
           << ThrusterStatusLabel(event.current_thruster_status) << '\n';
      return;
    case domain::DomainEventKind::AntiGravityGrenadeThrown:
      out_ << "반중력 수류탄 투척: grenade=" << event.volume_id
           << " (시전자 #" << event.entity_id << ", 잔탄=" << event.value_a << ")\n";
      return;
    case domain::DomainEventKind::AntiGravityVolumeSpawned:
      out_ << "반중력 볼륨 생성: volume=" << event.volume_id
           << " (시전자 #" << event.entity_id << ", " << event.gravity_mg << "mG)\n";
      return;
    case domain::DomainEventKind::AntiGravityVolumeExpired:
      out_ << "반중력 볼륨 소멸: volume=" << event.volume_id
           << " (시전자 #" << event.entity_id << ")\n";
      return;
    case domain::DomainEventKind::EntityCoverFlushed:
      out_ << "엄폐 해제 감지: 적/대상 #" << event.entity_id
           << "이(가) 반중력장에 의해 엄폐물 위로 떠올라 노출됨\n";
      return;
    case domain::DomainEventKind::WeaponFired:
      out_ << "무기 발사: 사수 #" << event.entity_id
           << " 탄창=" << event.value_a << " 예비탄=" << event.value_b << '\n';
      return;
    case domain::DomainEventKind::WeaponReloadStarted:
      out_ << "무기 재장전 시작: #" << event.entity_id << " (" << event.duration_ms << "ms)\n";
      return;
    case domain::DomainEventKind::WeaponReloadCompleted:
      out_ << "무기 재장전 완료: #" << event.entity_id
           << " 탄창=" << event.value_a << " 예비탄=" << event.value_b << '\n';
      return;
    case domain::DomainEventKind::WeaponProjectileLaunched:
      out_ << "무기 투사체 발사: projectile=" << event.volume_id
           << " 사수 #" << event.entity_id << '\n';
      return;
    case domain::DomainEventKind::WeaponProjectileExpired:
      out_ << "무기 투사체 만료: projectile=" << event.volume_id << '\n';
      return;
    case domain::DomainEventKind::ShotResolved:
      out_ << "사격 판정: 사수 #" << event.entity_id
           << " -> 대상 #" << event.secondary_entity_id
           << " damage=" << event.value_a << '\n';
      return;
    case domain::DomainEventKind::CombatantDamaged:
      out_ << "전투원 피격: #" << event.secondary_entity_id
           << " shield_dmg=" << event.value_a
           << " hp_dmg=" << event.value_b
           << " 남은체력=" << event.value_c << '\n';
      return;
    case domain::DomainEventKind::CombatantEliminated:
      out_ << "전투원 처치: killer=#" << event.entity_id
           << " victim=#" << event.secondary_entity_id << '\n';
      return;
    case domain::DomainEventKind::CommandAcknowledged:
      out_ << "서버 명령 승인(ACK): seq=" << event.input_sequence << " | "
           << ActionKindLabel(event.action_kind) << '\n';
      return;
    case domain::DomainEventKind::CommandRejected:
      out_ << "서버 명령 거부: seq=" << event.input_sequence << " | "
           << ActionKindLabel(event.action_kind) << " (사유: "
           << RejectionLabel(event.rejection_reason) << ")\n";
      return;
    case domain::DomainEventKind::CommandTimedOut:
      out_ << "명령 응답 시간 초과: seq=" << event.input_sequence << " | "
           << ActionKindLabel(event.action_kind) << '\n';
      return;
  }
}

auto StubLogSink::LogStageBanner(std::string_view stage_title) -> void {
  out_ << "\n=== " << stage_title << " ===\n";
}

auto StubLogSink::LogSnapshotIngested(
    const domain::WorldSnapshot& snapshot,
    domain::SnapshotIngestResult result) -> void {
  out_ << "[SNAPSHOT tick=" << snapshot.server_tick
       << " t=" << snapshot.server_time_ms << "ms] "
       << RegionLabel(snapshot.global_gravity.region) << " | "
       << GravityModeLabel(snapshot.global_gravity.mode) << " | ";

  if (result == domain::SnapshotIngestResult::IgnoredStale) {
    out_ << "과거/중복 스냅샷 무시(IgnoredStale) -> 상태 변화 없음\n";
    return;
  }

  out_ << "반영 완료(Accepted), 플레이어 " << snapshot.players.size()
       << "명, 볼륨 " << snapshot.anti_gravity_volumes.size() << "개\n";
}

auto StubLogSink::LogCommandSubmission(const domain::CommandSubmissionResult& result) -> void {
  out_ << "[CMD] status=" << DispatchStatusLabel(result.status);
  if (!result.dispatched_command.has_value()) {
    out_ << '\n';
    return;
  }

  const domain::PlayerCommand& cmd = result.dispatched_command.value();
  out_ << " seq=" << cmd.sequence
       << " ack_tick=" << cmd.ack_server_tick
       << " mode=" << ControlModeLabel(cmd.expected_control_mode)
       << " cap=" << CapabilityLabel(cmd.movement.capability);

  if (cmd.fire_requested) {
    out_ << " [사격]";
  }
  if (cmd.reload_weapon_requested) {
    out_ << " [무기 재장전 요청]";
  }
  if (cmd.reload_thruster_requested) {
    out_ << " [카트리지 재장전 요청]";
  }
  if (cmd.throw_anti_gravity_grenade_requested) {
    out_ << " [반중력 수류탄 투척 요청]";
  }
  if (result.blocked_reload_reason.has_value()) {
    out_ << " [재장전 차단=" << ReloadBlockLabel(result.blocked_reload_reason.value()) << ']';
  }
  if (result.blocked_grenade_reason.has_value()) {
    out_ << " [수류탄 차단=" << GrenadeBlockLabel(result.blocked_grenade_reason.value()) << ']';
  }
  out_ << '\n';
}

auto StubLogSink::LogRenderView(const domain::WorldRenderView& view) -> void {
  const auto saved_flags = out_.flags();
  const auto saved_precision = out_.precision();
  out_ << std::fixed << std::setprecision(2);

  out_ << "[RENDER ticks=" << view.from_tick << "->" << view.to_tick
       << " t=" << view.render_time_ms << "ms alpha=" << view.interpolation_alpha << "] "
       << RegionLabel(view.global_gravity.region)
       << " | 시점(yaw=" << view.local_look_angles.yaw_deg
       << ", pitch=" << view.local_look_angles.pitch_deg << ")\n";

  if (view.local_player.has_value()) {
    const domain::PlayerRenderView& local = view.local_player.value();
    out_ << "  로컬 플레이어 #" << local.entity_id
         << " pos_cm=(" << local.pose.position_cm.x << ", " << local.pose.position_cm.y << ", " << local.pose.position_cm.z << ")"
         << " hp=" << local.health << "/" << local.max_health
         << " mode=" << ControlModeLabel(local.control_mode)
         << " 연료=" << local.thruster.continuous_fuel_units << "/" << local.thruster.max_fuel_units
         << " 카트리지=" << local.thruster.reserve_cartridges
         << " HUD=" << HudAlertLabel(local.thruster_alert) << '\n';
  }

  for (const domain::PlayerRenderView& player : view.players) {
    if (player.entity_id == (view.local_player.has_value() ? view.local_player->entity_id : domain::kInvalidEntityId)) {
      continue;
    }
    out_ << "  원격 대상 #" << player.entity_id
         << " pos_cm=(" << player.pose.position_cm.x << ", " << player.pose.position_cm.y << ", " << player.pose.position_cm.z << ")"
         << " hp=" << player.health << "/" << player.max_health
         << " cover=" << CoverStateLabel(player.cover_state) << '\n';
  }

  out_.flags(saved_flags);
  out_.precision(saved_precision);
}

auto StubLogSink::GetEventCount() const -> std::size_t {
  return event_count_;
}

}
