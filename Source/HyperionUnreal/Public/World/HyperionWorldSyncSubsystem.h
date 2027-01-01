#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

#include "HyperionWorldSyncSubsystem.generated.h"

class AHyperionAntiGravityFieldActor;
class AHyperionCombatantActor;

UCLASS()
class HYPERIONUNREAL_API UHyperionWorldSyncSubsystem final : public UTickableWorldSubsystem {
  GENERATED_BODY()

 public:
  virtual bool    ShouldCreateSubsystem(UObject* Outer) const override;
  virtual void    Initialize(FSubsystemCollectionBase& Collection) override;
  virtual void    Deinitialize() override;
  virtual void    Tick(float DeltaTime) override;
  virtual TStatId GetStatId() const override;

  UFUNCTION(BlueprintPure,
            Category = "Hyperion|World")
  AHyperionCombatantActor* FindCombatantActor(int64 EntityId) const;

  UFUNCTION(BlueprintPure,
            Category = "Hyperion|World")
  int64 FindNearestInteractableTarget(const FVector& OriginCm,
                                      float          MaxRangeCm,
                                      int64          ExcludeEntityId) const;

 private:
  void ClearSpawnedActors();

  UPROPERTY(Transient)
  TMap<int64, TObjectPtr<AHyperionCombatantActor>> CombatantActors;

  UPROPERTY(Transient)
  TMap<int64, TObjectPtr<AHyperionAntiGravityFieldActor>> FieldActors;
};
