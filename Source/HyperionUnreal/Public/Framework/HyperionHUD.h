#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"

#include "HyperionHUD.generated.h"

UCLASS(Blueprintable)
class HYPERIONUNREAL_API AHyperionHUD : public AHUD {
  GENERATED_BODY()

 public:
  virtual void DrawHUD() override;
};
