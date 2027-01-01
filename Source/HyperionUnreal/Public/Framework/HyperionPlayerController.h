#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

#include "HyperionPlayerController.generated.h"

struct FInputActionValue;
class UInputAction;
class UInputMappingContext;

UCLASS(Blueprintable)
class HYPERIONUNREAL_API AHyperionPlayerController : public APlayerController {
  GENERATED_BODY()

 public:
  virtual void BeginPlay() override;
  virtual void SetupInputComponent() override;
  virtual void PlayerTick(float DeltaTime) override;

  UFUNCTION(Exec)
  void HyperionConnect(const FString& Host,
                       int32          TcpBindNumber,
                       int32          UdpBindNumber);

  UFUNCTION(Exec)
  void HyperionDisconnect();

  UFUNCTION(Exec)
  void HyperionToggleDebug();

 protected:
  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputMappingContext> DefaultMappingContext;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> MoveAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> LookAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> JumpOrThrustUpAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> CrouchOrThrustDownAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> RollAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> SprintOrBoostAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> StabilizeAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> FireAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> LaserChargeAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> ReloadWeaponAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> ReloadThrusterAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> ThrowGrenadeAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> InteractAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> ToggleShroudAction;

  UPROPERTY(EditDefaultsOnly,
            BlueprintReadOnly,
            Category = "Hyperion|Input")
  TObjectPtr<UInputAction> ToggleThermalAction;

 private:
  void EnsureDefaultInputMappings();
  void ApplyInputMappingContext();
  void BindEnhancedInputActions();

  void HandleMoveTriggered(const FInputActionValue& Value);
  void HandleMoveCleared(const FInputActionValue& Value);
  void HandleLookTriggered(const FInputActionValue& Value);
  void HandleJumpOrThrustUpStarted(const FInputActionValue& Value);
  void HandleJumpOrThrustUpHeld(const FInputActionValue& Value);
  void HandleJumpOrThrustUpCleared(const FInputActionValue& Value);
  void HandleCrouchOrThrustDownStarted(const FInputActionValue& Value);
  void HandleCrouchOrThrustDownHeld(const FInputActionValue& Value);
  void HandleCrouchOrThrustDownCleared(const FInputActionValue& Value);
  void HandleRollTriggered(const FInputActionValue& Value);
  void HandleRollCleared(const FInputActionValue& Value);
  void HandleSprintHeld(const FInputActionValue& Value);
  void HandleSprintCleared(const FInputActionValue& Value);
  void HandleStabilizeStarted(const FInputActionValue& Value);
  void HandleFireHeld(const FInputActionValue& Value);
  void HandleFireCleared(const FInputActionValue& Value);
  void HandleLaserChargeHeld(const FInputActionValue& Value);
  void HandleLaserChargeCleared(const FInputActionValue& Value);
  void HandleReloadWeaponStarted(const FInputActionValue& Value);
  void HandleReloadThrusterStarted(const FInputActionValue& Value);
  void HandleThrowGrenadeStarted(const FInputActionValue& Value);
  void HandleInteractStarted(const FInputActionValue& Value);
  void HandleToggleShroudStarted(const FInputActionValue& Value);
  void HandleToggleThermalStarted(const FInputActionValue& Value);

  void ResetOneShotInputs();

  FVector2D MoveAxis               = FVector2D::ZeroVector;
  float     RollAxis               = 0.0f;
  bool      bThrustUpHeld          = false;
  bool      bThrustDownHeld        = false;
  bool      bSprintHeld            = false;
  bool      bFireHeld              = false;
  bool      bLaserChargeHeld       = false;
  bool      bJumpPressed           = false;
  bool      bCrouchCoverPressed    = false;
  bool      bStabilizePressed      = false;
  bool      bReloadWeaponPressed   = false;
  bool      bReloadThrusterPressed = false;
  bool      bThrowGrenadePressed   = false;
  bool      bInteractPressed       = false;
  bool      bToggleShroudPressed   = false;
  bool      bToggleThermalPressed  = false;
  bool      bInputActionsBound     = false;
};
