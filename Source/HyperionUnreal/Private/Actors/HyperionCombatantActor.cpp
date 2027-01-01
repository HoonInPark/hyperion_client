#include "Actors/HyperionCombatantActor.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AHyperionCombatantActor::AHyperionCombatantActor() {
  PrimaryActorTick.bCanEverTick = false;

  FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
  FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
  FirstPersonCamera->SetRelativeLocation(FVector(0.0, 0.0, 64.0));
  FirstPersonCamera->bUsePawnControlRotation = true;
}

void AHyperionCombatantActor::ApplyRenderView(const FHyperionCombatantViewState& State) {
  const EHyperionControlMode        PreviousMode    = CurrentState.ControlMode;
  const EHyperionSuitGlowLevel      PreviousGlow    = CurrentState.SuitGlowLevel;
  const EHyperionOpticalShroudState PreviousShroud  = CurrentState.OpticalShroudState;
  const EHyperionLaserChargeTier    PreviousCharge  = CurrentState.LaserChargeTier;
  const EHyperionThermalBand        PreviousThermal = CurrentState.ThermalBand;

  SetActorLocationAndRotation(
      State.PositionCm,
      State.Orientation,
      false,
      nullptr,
      ETeleportType::TeleportPhysics);

  if (UCharacterMovementComponent* MoveComp = GetCharacterMovement()) {
    if (!State.GravityDirection.IsNearlyZero()) {
      MoveComp->SetGravityDirection(State.GravityDirection);
    }
    MoveComp->GravityScale = static_cast<float>(State.GravityMilliG) / 1000.0f;

    const EMovementMode DesiredMode =
        (State.ControlMode == EHyperionControlMode::Grounded) ? MOVE_Walking : MOVE_Flying;
    if (MoveComp->MovementMode != DesiredMode) {
      MoveComp->SetMovementMode(DesiredMode);
    }
    MoveComp->Velocity = State.VelocityCmPerSec;
  }

  CurrentState = State;
  OnCombatantStateUpdated(CurrentState);

  if (!bHasAppliedState || PreviousMode != CurrentState.ControlMode) {
    OnControlModeChanged(PreviousMode, CurrentState.ControlMode);
  }
  if (!bHasAppliedState ||
      PreviousCharge != CurrentState.LaserChargeTier ||
      PreviousShroud != CurrentState.OpticalShroudState ||
      PreviousGlow != CurrentState.SuitGlowLevel) {
    OnLaserVisualUpdated(
        CurrentState.LaserChargeTier,
        CurrentState.OpticalShroudState,
        CurrentState.SuitGlowLevel);
  }
  if (!bHasAppliedState || PreviousThermal != CurrentState.ThermalBand) {
    OnThermalHighlightUpdated(CurrentState.ThermalBand);
  }

  bHasAppliedState = true;
}

const FHyperionCombatantViewState& AHyperionCombatantActor::GetCurrentState() const {
  return CurrentState;
}
