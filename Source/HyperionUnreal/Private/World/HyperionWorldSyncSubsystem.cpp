#include "World/HyperionWorldSyncSubsystem.h"

#include "Actors/HyperionAntiGravityFieldActor.h"
#include "Actors/HyperionCombatantActor.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Session/HyperionClientSubsystem.h"
#include "Stats/Stats.h"
#include "Types/HyperionUnrealTypes.h"

bool UHyperionWorldSyncSubsystem::ShouldCreateSubsystem(UObject* Outer) const {
  const UWorld* World = Cast<UWorld>(Outer);
  return World != nullptr && World->IsGameWorld();
}

void UHyperionWorldSyncSubsystem::Initialize(FSubsystemCollectionBase& Collection) {
  Super::Initialize(Collection);
  CombatantActors.Reset();
  FieldActors.Reset();
}

void UHyperionWorldSyncSubsystem::Deinitialize() {
  ClearSpawnedActors();
  Super::Deinitialize();
}

TStatId UHyperionWorldSyncSubsystem::GetStatId() const {
  RETURN_QUICK_DECLARE_CYCLE_STAT(UHyperionWorldSyncSubsystem, STATGROUP_Tickables);
}

void UHyperionWorldSyncSubsystem::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);

  UWorld* World = GetWorld();
  if (!World) {
    return;
  }
  UGameInstance* GameInstance = World->GetGameInstance();
  if (!GameInstance) {
    return;
  }
  UHyperionClientSubsystem* ClientSubsystem = GameInstance->GetSubsystem<UHyperionClientSubsystem>();
  if (!ClientSubsystem) {
    return;
  }

  ClientSubsystem->TickSession(DeltaTime);

  const std::optional<hyperion::domain::WorldRenderView> RenderView = ClientSubsystem->GetLatestRenderView();
  if (!RenderView.has_value()) {
    return;
  }

  const bool                       bDrawDebug    = ClientSubsystem->IsDebugDrawEnabled();
  const hyperion::domain::EntityId LocalPlayerId = ClientSubsystem->GetLocalPlayerEntityId();

  TSet<int64> SeenCombatants;
  for (const hyperion::domain::PlayerRenderView& PlayerView : RenderView->players) {
    const FHyperionCombatantViewState State = FHyperionTypeAdapter::ToCombatantViewState(PlayerView, LocalPlayerId);
    SeenCombatants.Add(State.EntityId);

    TObjectPtr<AHyperionCombatantActor>* ExistingPtr = CombatantActors.Find(State.EntityId);
    AHyperionCombatantActor*             Actor       = ExistingPtr ? ExistingPtr->Get() : nullptr;
    if (!Actor) {
      FActorSpawnParameters Params;
      Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
      Actor                                 = World->SpawnActor<AHyperionCombatantActor>(
          AHyperionCombatantActor::StaticClass(),
          State.PositionCm,
          State.Orientation.Rotator(),
          Params);
      if (Actor) {
        CombatantActors.Add(State.EntityId, Actor);
      }
    }

    if (!Actor) {
      continue;
    }

    Actor->ApplyRenderView(State);

    if (State.bIsLocalPlayer) {
      if (APlayerController* PC = World->GetFirstPlayerController()) {
        if (PC->GetPawn() != Actor) {
          PC->Possess(Actor);
        }
      }
    }

    if (bDrawDebug && State.ThermalBand != EHyperionThermalBand::Undetected) {
      const FColor ThermalColor =
          (State.ThermalBand == EHyperionThermalBand::BrightBeacon) ? FColor::Orange : (State.ThermalBand == EHyperionThermalBand::ClearSilhouette) ? FColor::Yellow
                                                                                                                                                    : FColor::Cyan;
      DrawDebugString(
          World,
          State.PositionCm + FVector(0.0, 0.0, 110.0),
          TEXT("THERMAL"),
          nullptr,
          ThermalColor,
          0.05f,
          true,
          1.0f);
    }
  }

  TArray<int64> RemovedCombatants;
  for (const TPair<int64, TObjectPtr<AHyperionCombatantActor>>& Pair : CombatantActors) {
    if (!SeenCombatants.Contains(Pair.Key)) {
      RemovedCombatants.Add(Pair.Key);
    }
  }
  for (int64 Id : RemovedCombatants) {
    if (TObjectPtr<AHyperionCombatantActor>* ActorPtr = CombatantActors.Find(Id)) {
      if (*ActorPtr) {
        (*ActorPtr)->Destroy();
      }
    }
    CombatantActors.Remove(Id);
  }

  TSet<int64> SeenFields;
  for (const hyperion::domain::AntiGravityVolumeState& Volume : RenderView->anti_gravity_volumes) {
    const FHyperionAntiGravityFieldView FieldState = FHyperionTypeAdapter::ToFieldView(Volume);
    SeenFields.Add(FieldState.VolumeId);

    TObjectPtr<AHyperionAntiGravityFieldActor>* ExistingPtr = FieldActors.Find(FieldState.VolumeId);
    AHyperionAntiGravityFieldActor*             FieldActor  = ExistingPtr ? ExistingPtr->Get() : nullptr;
    if (!FieldActor) {
      FActorSpawnParameters Params;
      Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
      FieldActor                            = World->SpawnActor<AHyperionAntiGravityFieldActor>(
          AHyperionAntiGravityFieldActor::StaticClass(),
          FieldState.CenterCm,
          FRotator::ZeroRotator,
          Params);
      if (FieldActor) {
        FieldActors.Add(FieldState.VolumeId, FieldActor);
      }
    }
    if (FieldActor) {
      FieldActor->ApplyFieldState(FieldState, bDrawDebug);
    }
  }

  TArray<int64> RemovedFields;
  for (const TPair<int64, TObjectPtr<AHyperionAntiGravityFieldActor>>& Pair : FieldActors) {
    if (!SeenFields.Contains(Pair.Key)) {
      RemovedFields.Add(Pair.Key);
    }
  }
  for (int64 Id : RemovedFields) {
    if (TObjectPtr<AHyperionAntiGravityFieldActor>* FieldPtr = FieldActors.Find(Id)) {
      if (*FieldPtr) {
        (*FieldPtr)->Destroy();
      }
    }
    FieldActors.Remove(Id);
  }

  if (bDrawDebug) {
    for (const hyperion::domain::InFlightGrenadeState& Grenade : RenderView->in_flight_grenades) {
      DrawDebugSphere(
          World,
          FHyperionTypeAdapter::ToUeVector(Grenade.position_cm),
          18.0f,
          8,
          FColor(80, 220, 255),
          false,
          0.05f,
          0,
          1.5f);
    }
  }
}

AHyperionCombatantActor* UHyperionWorldSyncSubsystem::FindCombatantActor(int64 EntityId) const {
  if (const TObjectPtr<AHyperionCombatantActor>* Found = CombatantActors.Find(EntityId)) {
    return Found->Get();
  }
  return nullptr;
}

int64 UHyperionWorldSyncSubsystem::FindNearestInteractableTarget(
    const FVector& OriginCm,
    float          MaxRangeCm,
    int64          ExcludeEntityId) const {
  int64  BestId     = 0;
  double BestDistSq = static_cast<double>(MaxRangeCm) * static_cast<double>(MaxRangeCm);

  for (const TPair<int64, TObjectPtr<AHyperionCombatantActor>>& Pair : CombatantActors) {
    if (Pair.Key == ExcludeEntityId || !Pair.Value) {
      continue;
    }
    const FHyperionCombatantViewState& State = Pair.Value->GetCurrentState();
    if (State.Lifecycle != EHyperionLifecycle::DownedDbno &&
        State.Lifecycle != EHyperionLifecycle::Captured) {
      continue;
    }
    const double DistSq = FVector::DistSquared(OriginCm, State.PositionCm);
    if (DistSq <= BestDistSq) {
      BestDistSq = DistSq;
      BestId     = Pair.Key;
    }
  }

  return BestId;
}

void UHyperionWorldSyncSubsystem::ClearSpawnedActors() {
  for (const TPair<int64, TObjectPtr<AHyperionCombatantActor>>& Pair : CombatantActors) {
    if (Pair.Value) {
      Pair.Value->Destroy();
    }
  }
  CombatantActors.Reset();

  for (const TPair<int64, TObjectPtr<AHyperionAntiGravityFieldActor>>& Pair : FieldActors) {
    if (Pair.Value) {
      Pair.Value->Destroy();
    }
  }
  FieldActors.Reset();
}
