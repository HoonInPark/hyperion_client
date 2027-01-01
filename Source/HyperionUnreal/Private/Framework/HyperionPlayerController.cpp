#include "Framework/HyperionPlayerController.h"

#include "Actors/HyperionCombatantActor.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "HyperionUnrealModule.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Session/HyperionClientSubsystem.h"
#include "Types/HyperionUnrealTypes.h"
#include "World/HyperionWorldSyncSubsystem.h"

namespace {
UInputAction* CreateRuntimeAction(UObject*              Outer,
                                  const TCHAR*          Name,
                                  EInputActionValueType ValueType) {
  UInputAction* Action = NewObject<UInputAction>(Outer, Name);
  Action->ValueType    = ValueType;
  return Action;
}

void MapAxis2DKey(UInputMappingContext* Context,
                  UInputAction*         Action,
                  const FKey&           Key,
                  bool                  bSwizzleYXZ,
                  bool                  bNegate) {
  FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
  if (bSwizzleYXZ) {
    UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
    Swizzle->Order                     = EInputAxisSwizzle::YXZ;
    Mapping.Modifiers.Add(Swizzle);
  }
  if (bNegate) {
    UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
    Mapping.Modifiers.Add(Negate);
  }
}
} // namespace

void AHyperionPlayerController::BeginPlay() {
  Super::BeginPlay();
  EnsureDefaultInputMappings();
  ApplyInputMappingContext();
  BindEnhancedInputActions();
}

void AHyperionPlayerController::SetupInputComponent() {
  Super::SetupInputComponent();
  EnsureDefaultInputMappings();
  ApplyInputMappingContext();
  BindEnhancedInputActions();
}

void AHyperionPlayerController::EnsureDefaultInputMappings() {
  if (!MoveAction) {
    MoveAction = CreateRuntimeAction(this, TEXT("IA_HyperionMove"), EInputActionValueType::Axis2D);
  }
  if (!LookAction) {
    LookAction = CreateRuntimeAction(this, TEXT("IA_HyperionLook"), EInputActionValueType::Axis2D);
  }
  if (!JumpOrThrustUpAction) {
    JumpOrThrustUpAction = CreateRuntimeAction(this, TEXT("IA_HyperionJumpOrThrustUp"), EInputActionValueType::Boolean);
  }
  if (!CrouchOrThrustDownAction) {
    CrouchOrThrustDownAction = CreateRuntimeAction(this, TEXT("IA_HyperionCrouchOrThrustDown"), EInputActionValueType::Boolean);
  }
  if (!RollAction) {
    RollAction = CreateRuntimeAction(this, TEXT("IA_HyperionRoll"), EInputActionValueType::Axis1D);
  }
  if (!SprintOrBoostAction) {
    SprintOrBoostAction = CreateRuntimeAction(this, TEXT("IA_HyperionSprintOrBoost"), EInputActionValueType::Boolean);
  }
  if (!StabilizeAction) {
    StabilizeAction = CreateRuntimeAction(this, TEXT("IA_HyperionStabilize"), EInputActionValueType::Boolean);
  }
  if (!FireAction) {
    FireAction = CreateRuntimeAction(this, TEXT("IA_HyperionFire"), EInputActionValueType::Boolean);
  }
  if (!LaserChargeAction) {
    LaserChargeAction = CreateRuntimeAction(this, TEXT("IA_HyperionLaserCharge"), EInputActionValueType::Boolean);
  }
  if (!ReloadWeaponAction) {
    ReloadWeaponAction = CreateRuntimeAction(this, TEXT("IA_HyperionReloadWeapon"), EInputActionValueType::Boolean);
  }
  if (!ReloadThrusterAction) {
    ReloadThrusterAction = CreateRuntimeAction(this, TEXT("IA_HyperionReloadThruster"), EInputActionValueType::Boolean);
  }
  if (!ThrowGrenadeAction) {
    ThrowGrenadeAction = CreateRuntimeAction(this, TEXT("IA_HyperionThrowGrenade"), EInputActionValueType::Boolean);
  }
  if (!InteractAction) {
    InteractAction = CreateRuntimeAction(this, TEXT("IA_HyperionInteract"), EInputActionValueType::Boolean);
  }
  if (!ToggleShroudAction) {
    ToggleShroudAction = CreateRuntimeAction(this, TEXT("IA_HyperionToggleShroud"), EInputActionValueType::Boolean);
  }
  if (!ToggleThermalAction) {
    ToggleThermalAction = CreateRuntimeAction(this, TEXT("IA_HyperionToggleThermal"), EInputActionValueType::Boolean);
  }

  if (!DefaultMappingContext) {
    DefaultMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_HyperionDefault"));
    MapAxis2DKey(DefaultMappingContext, MoveAction, EKeys::W, true, false);
    MapAxis2DKey(DefaultMappingContext, MoveAction, EKeys::S, true, true);
    MapAxis2DKey(DefaultMappingContext, MoveAction, EKeys::D, false, false);
    MapAxis2DKey(DefaultMappingContext, MoveAction, EKeys::A, false, true);
    DefaultMappingContext->MapKey(LookAction, EKeys::Mouse2D);
    DefaultMappingContext->MapKey(JumpOrThrustUpAction, EKeys::SpaceBar);
    DefaultMappingContext->MapKey(CrouchOrThrustDownAction, EKeys::LeftControl);
    DefaultMappingContext->MapKey(RollAction, EKeys::E);
    MapAxis2DKey(DefaultMappingContext, RollAction, EKeys::Q, false, true);
    DefaultMappingContext->MapKey(SprintOrBoostAction, EKeys::LeftShift);
    DefaultMappingContext->MapKey(StabilizeAction, EKeys::B);
    DefaultMappingContext->MapKey(FireAction, EKeys::LeftMouseButton);
    DefaultMappingContext->MapKey(LaserChargeAction, EKeys::RightMouseButton);
    DefaultMappingContext->MapKey(ReloadWeaponAction, EKeys::R);
    DefaultMappingContext->MapKey(ReloadThrusterAction, EKeys::T);
    DefaultMappingContext->MapKey(ThrowGrenadeAction, EKeys::G);
    DefaultMappingContext->MapKey(InteractAction, EKeys::F);
    DefaultMappingContext->MapKey(ToggleShroudAction, EKeys::H);
    DefaultMappingContext->MapKey(ToggleThermalAction, EKeys::V);
  }
}

void AHyperionPlayerController::ApplyInputMappingContext() {
  if (!DefaultMappingContext) {
    return;
  }
  if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())) {
    InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
  }
}

void AHyperionPlayerController::BindEnhancedInputActions() {
  if (bInputActionsBound) {
    return;
  }
  UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
  if (!EnhancedInput) {
    return;
  }

  EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AHyperionPlayerController::HandleMoveTriggered);
  EnhancedInput->BindAction(MoveAction, ETriggerEvent::Completed, this, &AHyperionPlayerController::HandleMoveCleared);
  EnhancedInput->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AHyperionPlayerController::HandleMoveCleared);

  EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AHyperionPlayerController::HandleLookTriggered);

  EnhancedInput->BindAction(JumpOrThrustUpAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleJumpOrThrustUpStarted);
  EnhancedInput->BindAction(JumpOrThrustUpAction, ETriggerEvent::Triggered, this, &AHyperionPlayerController::HandleJumpOrThrustUpHeld);
  EnhancedInput->BindAction(JumpOrThrustUpAction, ETriggerEvent::Completed, this, &AHyperionPlayerController::HandleJumpOrThrustUpCleared);
  EnhancedInput->BindAction(JumpOrThrustUpAction, ETriggerEvent::Canceled, this, &AHyperionPlayerController::HandleJumpOrThrustUpCleared);

  EnhancedInput->BindAction(CrouchOrThrustDownAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleCrouchOrThrustDownStarted);
  EnhancedInput->BindAction(CrouchOrThrustDownAction, ETriggerEvent::Triggered, this, &AHyperionPlayerController::HandleCrouchOrThrustDownHeld);
  EnhancedInput->BindAction(CrouchOrThrustDownAction, ETriggerEvent::Completed, this, &AHyperionPlayerController::HandleCrouchOrThrustDownCleared);
  EnhancedInput->BindAction(CrouchOrThrustDownAction, ETriggerEvent::Canceled, this, &AHyperionPlayerController::HandleCrouchOrThrustDownCleared);

  EnhancedInput->BindAction(RollAction, ETriggerEvent::Triggered, this, &AHyperionPlayerController::HandleRollTriggered);
  EnhancedInput->BindAction(RollAction, ETriggerEvent::Completed, this, &AHyperionPlayerController::HandleRollCleared);
  EnhancedInput->BindAction(RollAction, ETriggerEvent::Canceled, this, &AHyperionPlayerController::HandleRollCleared);

  EnhancedInput->BindAction(SprintOrBoostAction, ETriggerEvent::Triggered, this, &AHyperionPlayerController::HandleSprintHeld);
  EnhancedInput->BindAction(SprintOrBoostAction, ETriggerEvent::Completed, this, &AHyperionPlayerController::HandleSprintCleared);
  EnhancedInput->BindAction(SprintOrBoostAction, ETriggerEvent::Canceled, this, &AHyperionPlayerController::HandleSprintCleared);

  EnhancedInput->BindAction(StabilizeAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleStabilizeStarted);

  EnhancedInput->BindAction(FireAction, ETriggerEvent::Triggered, this, &AHyperionPlayerController::HandleFireHeld);
  EnhancedInput->BindAction(FireAction, ETriggerEvent::Completed, this, &AHyperionPlayerController::HandleFireCleared);
  EnhancedInput->BindAction(FireAction, ETriggerEvent::Canceled, this, &AHyperionPlayerController::HandleFireCleared);

  EnhancedInput->BindAction(LaserChargeAction, ETriggerEvent::Triggered, this, &AHyperionPlayerController::HandleLaserChargeHeld);
  EnhancedInput->BindAction(LaserChargeAction, ETriggerEvent::Completed, this, &AHyperionPlayerController::HandleLaserChargeCleared);
  EnhancedInput->BindAction(LaserChargeAction, ETriggerEvent::Canceled, this, &AHyperionPlayerController::HandleLaserChargeCleared);

  EnhancedInput->BindAction(ReloadWeaponAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleReloadWeaponStarted);
  EnhancedInput->BindAction(ReloadThrusterAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleReloadThrusterStarted);
  EnhancedInput->BindAction(ThrowGrenadeAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleThrowGrenadeStarted);
  EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleInteractStarted);
  EnhancedInput->BindAction(ToggleShroudAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleToggleShroudStarted);
  EnhancedInput->BindAction(ToggleThermalAction, ETriggerEvent::Started, this, &AHyperionPlayerController::HandleToggleThermalStarted);

  bInputActionsBound = true;
}

void AHyperionPlayerController::PlayerTick(float DeltaTime) {
  Super::PlayerTick(DeltaTime);

  UGameInstance*            GameInstance    = GetGameInstance();
  UHyperionClientSubsystem* ClientSubsystem = GameInstance ? GameInstance->GetSubsystem<UHyperionClientSubsystem>() : nullptr;
  if (!ClientSubsystem) {
    ResetOneShotInputs();
    return;
  }

  FVector  AimOrigin  = FVector::ZeroVector;
  FRotator AimRotator = GetControlRotation();
  GetPlayerViewPoint(AimOrigin, AimRotator);

  hyperion::domain::RawPlayerInput RawInput;
  RawInput.move_forward    = static_cast<float>(MoveAxis.Y);
  RawInput.move_strafe     = static_cast<float>(MoveAxis.X);
  RawInput.thrust_vertical = (bThrustUpHeld ? 1.0f : 0.0f) - (bThrustDownHeld ? 1.0f : 0.0f);
  RawInput.roll_axis       = RollAxis;
  RawInput.aim_origin_cm   = FHyperionTypeAdapter::FromUeVector(AimOrigin);
  RawInput.aim_direction   = FHyperionTypeAdapter::FromUeVector(AimRotator.Vector());
  RawInput.thruster_maneuver =
      bStabilizePressed ? hyperion::domain::ThrusterManeuver::Stabilize : (bSprintHeld ? hyperion::domain::ThrusterManeuver::Boost : hyperion::domain::ThrusterManeuver::Translate);
  RawInput.thruster_duration_ms               = static_cast<hyperion::domain::Milliseconds>(FMath::Max(0, FMath::RoundToInt(DeltaTime * 1000.0f)));
  RawInput.jump_pressed                       = bJumpPressed;
  RawInput.crouch_cover_pressed               = bCrouchCoverPressed;
  RawInput.sprint_pressed                     = bSprintHeld;
  RawInput.stabilize_pressed                  = bStabilizePressed;
  RawInput.fire_pressed                       = bFireHeld;
  RawInput.reload_weapon_pressed              = bReloadWeaponPressed;
  RawInput.reload_thruster_pressed            = bReloadThrusterPressed;
  RawInput.throw_anti_gravity_grenade_pressed = bThrowGrenadePressed;
  RawInput.laser_charge_held                  = bLaserChargeHeld;
  RawInput.toggle_optical_shroud_pressed      = bToggleShroudPressed;
  RawInput.toggle_thermal_goggles_pressed     = bToggleThermalPressed;

  if (bInteractPressed) {
    if (UWorld* World = GetWorld()) {
      if (UHyperionWorldSyncSubsystem* WorldSync = World->GetSubsystem<UHyperionWorldSyncSubsystem>()) {
        const int64 LocalId  = static_cast<int64>(ClientSubsystem->GetLocalPlayerEntityId());
        const int64 TargetId = WorldSync->FindNearestInteractableTarget(AimOrigin, 220.0f, LocalId);
        if (TargetId != 0) {
          RawInput.interaction_target_id        = static_cast<hyperion::domain::EntityId>(TargetId);
          const FHyperionWorldHudState HudState = ClientSubsystem->GetLatestHudState();
          if (const AHyperionCombatantActor* TargetActor = WorldSync->FindCombatantActor(TargetId)) {
            if (HudState.bHasLocalPlayer && TargetActor->GetCurrentState().Faction == HudState.LocalPlayer.Faction) {
              RawInput.begin_ally_rescue_pressed = true;
            } else {
              RawInput.begin_biometric_capture_pressed = true;
            }
          }
        }
      }
    }
  }

  ClientSubsystem->SubmitLocalPlayerInput(RawInput, AimRotator, AimRotator.Quaternion());
  ResetOneShotInputs();
}

void AHyperionPlayerController::HyperionConnect(const FString& Host,
                                                int32          TcpBindNumber,
                                                int32          UdpBindNumber) {
  UGameInstance*            GameInstance    = GetGameInstance();
  UHyperionClientSubsystem* ClientSubsystem = GameInstance ? GameInstance->GetSubsystem<UHyperionClientSubsystem>() : nullptr;
  if (!ClientSubsystem) {
    return;
  }
  FHyperionConnectionSettings Settings;
  Settings.ServerHost    = Host;
  Settings.TcpBindNumber = TcpBindNumber;
  Settings.UdpBindNumber = UdpBindNumber;
  ClientSubsystem->ConnectToServer(Settings);
}

void AHyperionPlayerController::HyperionDisconnect() {
  UGameInstance* GameInstance = GetGameInstance();
  if (UHyperionClientSubsystem* ClientSubsystem = GameInstance ? GameInstance->GetSubsystem<UHyperionClientSubsystem>() : nullptr) {
    ClientSubsystem->DisconnectFromServer();
  }
}

void AHyperionPlayerController::HyperionToggleDebug() {
  UGameInstance* GameInstance = GetGameInstance();
  if (UHyperionClientSubsystem* ClientSubsystem = GameInstance ? GameInstance->GetSubsystem<UHyperionClientSubsystem>() : nullptr) {
    ClientSubsystem->SetDebugDrawEnabled(!ClientSubsystem->IsDebugDrawEnabled());
  }
}

void AHyperionPlayerController::HandleMoveTriggered(const FInputActionValue& Value) { MoveAxis = Value.Get<FVector2D>(); }

void AHyperionPlayerController::HandleMoveCleared(const FInputActionValue&) { MoveAxis = FVector2D::ZeroVector; }

void AHyperionPlayerController::HandleLookTriggered(const FInputActionValue& Value) {
  const FVector2D LookDelta = Value.Get<FVector2D>();
  AddYawInput(static_cast<float>(LookDelta.X));
  AddPitchInput(static_cast<float>(LookDelta.Y));
}

void AHyperionPlayerController::HandleJumpOrThrustUpStarted(const FInputActionValue&) {
  bJumpPressed  = true;
  bThrustUpHeld = true;
}

void AHyperionPlayerController::HandleJumpOrThrustUpHeld(const FInputActionValue&) { bThrustUpHeld = true; }

void AHyperionPlayerController::HandleJumpOrThrustUpCleared(const FInputActionValue&) { bThrustUpHeld = false; }

void AHyperionPlayerController::HandleCrouchOrThrustDownStarted(const FInputActionValue&) {
  bCrouchCoverPressed = true;
  bThrustDownHeld     = true;
}

void AHyperionPlayerController::HandleCrouchOrThrustDownHeld(const FInputActionValue&) { bThrustDownHeld = true; }

void AHyperionPlayerController::HandleCrouchOrThrustDownCleared(const FInputActionValue&) { bThrustDownHeld = false; }

void AHyperionPlayerController::HandleRollTriggered(const FInputActionValue& Value) { RollAxis = Value.Get<float>(); }

void AHyperionPlayerController::HandleRollCleared(const FInputActionValue&) { RollAxis = 0.0f; }

void AHyperionPlayerController::HandleSprintHeld(const FInputActionValue&) { bSprintHeld = true; }

void AHyperionPlayerController::HandleSprintCleared(const FInputActionValue&) { bSprintHeld = false; }

void AHyperionPlayerController::HandleStabilizeStarted(const FInputActionValue&) { bStabilizePressed = true; }

void AHyperionPlayerController::HandleFireHeld(const FInputActionValue&) { bFireHeld = true; }

void AHyperionPlayerController::HandleFireCleared(const FInputActionValue&) { bFireHeld = false; }

void AHyperionPlayerController::HandleLaserChargeHeld(const FInputActionValue&) { bLaserChargeHeld = true; }

void AHyperionPlayerController::HandleLaserChargeCleared(const FInputActionValue&) { bLaserChargeHeld = false; }

void AHyperionPlayerController::HandleReloadWeaponStarted(const FInputActionValue&) { bReloadWeaponPressed = true; }

void AHyperionPlayerController::HandleReloadThrusterStarted(const FInputActionValue&) { bReloadThrusterPressed = true; }

void AHyperionPlayerController::HandleThrowGrenadeStarted(const FInputActionValue&) { bThrowGrenadePressed = true; }

void AHyperionPlayerController::HandleInteractStarted(const FInputActionValue&) { bInteractPressed = true; }

void AHyperionPlayerController::HandleToggleShroudStarted(const FInputActionValue&) { bToggleShroudPressed = true; }

void AHyperionPlayerController::HandleToggleThermalStarted(const FInputActionValue&) { bToggleThermalPressed = true; }

void AHyperionPlayerController::ResetOneShotInputs() {
  bJumpPressed           = false;
  bCrouchCoverPressed    = false;
  bStabilizePressed      = false;
  bReloadWeaponPressed   = false;
  bReloadThrusterPressed = false;
  bThrowGrenadePressed   = false;
  bInteractPressed       = false;
  bToggleShroudPressed   = false;
  bToggleThermalPressed  = false;
}
