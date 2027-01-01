#include "Actors/HyperionAntiGravityFieldActor.h"

#include "Components/SphereComponent.h"
#include "DrawDebugHelpers.h"

AHyperionAntiGravityFieldActor::AHyperionAntiGravityFieldActor() {
  PrimaryActorTick.bCanEverTick = false;

  FieldSphere = CreateDefaultSubobject<USphereComponent>(TEXT("FieldSphere"));
  FieldSphere->InitSphereRadius(350.0f);
  FieldSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  SetRootComponent(FieldSphere);
}

void AHyperionAntiGravityFieldActor::ApplyFieldState(const FHyperionAntiGravityFieldView& State,
                                                     bool                                 bDrawDebug) {
  CurrentState = State;
  SetActorLocation(State.CenterCm);
  if (FieldSphere) {
    FieldSphere->SetSphereRadius(FMath::Max(1.0f, State.RadiusCm));
  }

  if (bDrawDebug && GetWorld()) {
    DrawDebugSphere(GetWorld(), State.CenterCm, FMath::Max(1.0f, State.RadiusCm), 16, FColor(60, 200, 255), false, 0.05f, 0, 2.0f);
  }

  OnFieldStateUpdated(CurrentState);
}

const FHyperionAntiGravityFieldView& AHyperionAntiGravityFieldActor::GetFieldState() const { return CurrentState; }
