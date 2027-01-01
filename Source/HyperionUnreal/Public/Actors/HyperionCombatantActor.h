#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Types/HyperionUnrealTypes.h"

#include "HyperionCombatantActor.generated.h"

class UCameraComponent;

UCLASS(Blueprintable)
class HYPERIONUNREAL_API AHyperionCombatantActor : public ACharacter {
  GENERATED_BODY()

 public:
  AHyperionCombatantActor();

  void ApplyRenderView(const FHyperionCombatantViewState& State);

  UFUNCTION(BlueprintPure,
            Category = "Hyperion|Combatant")
  const FHyperionCombatantViewState& GetCurrentState() const;

  UFUNCTION(BlueprintImplementableEvent,
            Category = "Hyperion|Combatant")
  void OnCombatantStateUpdated(const FHyperionCombatantViewState& State);

  UFUNCTION(BlueprintImplementableEvent,
            Category = "Hyperion|Combatant")
  void OnControlModeChanged(EHyperionControlMode PreviousMode,
                            EHyperionControlMode NewMode);

  UFUNCTION(BlueprintImplementableEvent,
            Category = "Hyperion|Combatant")
  void OnLaserVisualUpdated(EHyperionLaserChargeTier    ChargeTier,
                            EHyperionOpticalShroudState ShroudState,
                            EHyperionSuitGlowLevel      GlowLevel);

  UFUNCTION(BlueprintImplementableEvent,
            Category = "Hyperion|Combatant")
  void OnThermalHighlightUpdated(EHyperionThermalBand ThermalBand);

 protected:
  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Camera")
  TObjectPtr<UCameraComponent> FirstPersonCamera;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  FHyperionCombatantViewState CurrentState;

 private:
  bool bHasAppliedState = false;
};
