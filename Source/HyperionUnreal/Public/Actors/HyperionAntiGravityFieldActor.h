#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Types/HyperionUnrealTypes.h"

#include "HyperionAntiGravityFieldActor.generated.h"

class USphereComponent;

UCLASS(Blueprintable)
class HYPERIONUNREAL_API AHyperionAntiGravityFieldActor : public AActor {
  GENERATED_BODY()

 public:
  AHyperionAntiGravityFieldActor();

  void ApplyFieldState(const FHyperionAntiGravityFieldView& State,
                       bool                                 bDrawDebug);

  UFUNCTION(BlueprintPure,
            Category = "Hyperion|AntiGravity")
  const FHyperionAntiGravityFieldView& GetFieldState() const;

  UFUNCTION(BlueprintImplementableEvent,
            Category = "Hyperion|AntiGravity")
  void OnFieldStateUpdated(const FHyperionAntiGravityFieldView& State);

 protected:
  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  TObjectPtr<USphereComponent> FieldSphere;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  FHyperionAntiGravityFieldView CurrentState;
};
