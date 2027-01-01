#include "Session/HyperionUnrealEventSink.h"

#include "HyperionUnrealModule.h"

void FHyperionUnrealEventSink::OnDomainEvent(const hyperion::domain::DomainEvent& Event) {
  FHyperionDomainEventNotice Notice;
  Notice.ServerTick = static_cast<int64>(Event.server_tick);
  Notice.EntityId   = static_cast<int64>(Event.entity_id);
  Notice.Category   = EventKindToString(Event.kind);
  Notice.Summary    = FString::Printf(TEXT("[t=%lld] %s entity=%lld sector=%lld g=%dmG seq=%llu"),
                                      static_cast<long long>(Event.server_tick),
                                      *Notice.Category,
                                      static_cast<long long>(Event.entity_id),
                                      static_cast<long long>(Event.sector_id),
                                      Event.gravity_mg,
                                      static_cast<unsigned long long>(Event.input_sequence));

  UE_LOG(LogHyperionUnreal, Log, TEXT("%s"), *Notice.Summary);
  PendingNotices.Add(MoveTemp(Notice));
}

void FHyperionUnrealEventSink::DrainNotices(TArray<FHyperionDomainEventNotice>& OutNotices) {
  if (PendingNotices.IsEmpty()) {
    return;
  }
  OutNotices.Append(MoveTemp(PendingNotices));
  PendingNotices.Reset();
}

FString FHyperionUnrealEventSink::EventKindToString(hyperion::domain::DomainEventKind Kind) {
  switch (Kind) {
    case hyperion::domain::DomainEventKind::GravityModeChanged:
      return TEXT("GravityModeChanged");
    case hyperion::domain::DomainEventKind::GravityTransitionWarning:
      return TEXT("GravityTransitionWarning");
    case hyperion::domain::DomainEventKind::ControlModeChanged:
      return TEXT("ControlModeChanged");
    case hyperion::domain::DomainEventKind::ThrusterStatusChanged:
      return TEXT("ThrusterStatusChanged");
    case hyperion::domain::DomainEventKind::AntiGravityGrenadeThrown:
      return TEXT("AntiGravityGrenadeThrown");
    case hyperion::domain::DomainEventKind::AntiGravityVolumeSpawned:
      return TEXT("AntiGravityVolumeSpawned");
    case hyperion::domain::DomainEventKind::AntiGravityVolumeExpired:
      return TEXT("AntiGravityVolumeExpired");
    case hyperion::domain::DomainEventKind::EntityCoverFlushed:
      return TEXT("EntityCoverFlushed");
    case hyperion::domain::DomainEventKind::WeaponFired:
      return TEXT("WeaponFired");
    case hyperion::domain::DomainEventKind::WeaponReloadStarted:
      return TEXT("WeaponReloadStarted");
    case hyperion::domain::DomainEventKind::WeaponReloadCompleted:
      return TEXT("WeaponReloadCompleted");
    case hyperion::domain::DomainEventKind::WeaponProjectileLaunched:
      return TEXT("WeaponProjectileLaunched");
    case hyperion::domain::DomainEventKind::WeaponProjectileExpired:
      return TEXT("WeaponProjectileExpired");
    case hyperion::domain::DomainEventKind::ShotResolved:
      return TEXT("ShotResolved");
    case hyperion::domain::DomainEventKind::CombatantDamaged:
      return TEXT("CombatantDamaged");
    case hyperion::domain::DomainEventKind::CombatantEliminated:
      return TEXT("CombatantEliminated");
    case hyperion::domain::DomainEventKind::CombatantDownedDbno:
      return TEXT("CombatantDownedDbno");
    case hyperion::domain::DomainEventKind::CombatantCaptured:
      return TEXT("CombatantCaptured");
    case hyperion::domain::DomainEventKind::BiometricWeaponUnlocked:
      return TEXT("BiometricWeaponUnlocked");
    case hyperion::domain::DomainEventKind::BiometricWeaponBricked:
      return TEXT("BiometricWeaponBricked");
    case hyperion::domain::DomainEventKind::FriendlyFireDenialKill:
      return TEXT("FriendlyFireDenialKill");
    case hyperion::domain::DomainEventKind::AllyRescued:
      return TEXT("AllyRescued");
    case hyperion::domain::DomainEventKind::LaserChargeTierChanged:
      return TEXT("LaserChargeTierChanged");
    case hyperion::domain::DomainEventKind::OpticalShroudChanged:
      return TEXT("OpticalShroudChanged");
    case hyperion::domain::DomainEventKind::ThermalSpikeDetected:
      return TEXT("ThermalSpikeDetected");
    case hyperion::domain::DomainEventKind::CommandAcknowledged:
      return TEXT("CommandAcknowledged");
    case hyperion::domain::DomainEventKind::CommandRejected:
      return TEXT("CommandRejected");
    case hyperion::domain::DomainEventKind::CommandTimedOut:
      return TEXT("CommandTimedOut");
  }
  return TEXT("Unknown");
}
