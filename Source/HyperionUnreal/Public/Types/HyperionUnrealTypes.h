#pragma once

#include "AntiGravity/AntiGravityModel.h"
#include "Capture/CaptureModel.h"
#include "Core/DomainIds.h"
#include "Core/Math.h"
#include "CoreMinimal.h"
#include "Faction/FactionModel.h"
#include "Gravity/GravityModel.h"
#include "LaserSniper/LaserSniperModel.h"
#include "Locomotion/LocomotionModel.h"
#include "Session/ClientSessionConfig.h"
#include "Session/WorldRenderView.h"
#include "Thruster/ThrusterModel.h"

#include "HyperionUnrealTypes.generated.h"

UENUM(BlueprintType)
enum class EHyperionControlMode : uint8 { Grounded, ZeroGThruster, AntiGravitySuspended };

UENUM(BlueprintType)
enum class EHyperionGravityFieldMode : uint8 { Normal, Inverted, ZeroGravity, TransitioningToZeroG, TransitioningToGravity };

UENUM(BlueprintType)
enum class EHyperionGravityRegime : uint8 { ZeroG, LowG, NormalG, HighG, InvertedG, AntiGravityField };

UENUM(BlueprintType)
enum class EHyperionEnvironmentRegion : uint8 { Starship, ColonyPlanet, Earth, EarthCoreElevator, OrbitalTransit };

UENUM(BlueprintType)
enum class EHyperionElevatorPhase : uint8 { NotApplicable, SurfaceEntry, Descending, CoreZeroG, Ascending, SurfaceExit };

UENUM(BlueprintType)
enum class EHyperionFaction : uint8 { Coalition, Rebel };

UENUM(BlueprintType)
enum class EHyperionCombatantRole : uint8 { StandardInfantry, Hacker, CoalitionSniper };

UENUM(BlueprintType)
enum class EHyperionLifecycle : uint8 { Alive, Eliminated, DownedDbno, Captured };

UENUM(BlueprintType)
enum class EHyperionCoverState : uint8 { Exposed, InCover, FlushedByAntiGravity };

UENUM(BlueprintType)
enum class EHyperionThrusterAlert : uint8 { Nominal, LowFuel, DepletedCartridgeAvailable, DepletedNoCartridges, Reloading };

UENUM(BlueprintType)
enum class EHyperionLaserChargeTier : uint8 { Idle, Tap, Mid, Full };

UENUM(BlueprintType)
enum class EHyperionOpticalShroudState : uint8 { Uncovered, Covered, ForcedAutoVent };

UENUM(BlueprintType)
enum class EHyperionSuitGlowLevel : uint8 { Dark, DimConduit, BrightCore, BlindingFullSuit, ShroudSuppressed };

UENUM(BlueprintType)
enum class EHyperionThermalBand : uint8 { Undetected, ClearSilhouette, BrightBeacon, FaintResidual };

UENUM(BlueprintType)
enum class EHyperionConnectionState : uint8 { Disconnected, Connecting, Handshaking, InMatch, Reconnecting };

UENUM(BlueprintType)
enum class EHyperionExtractionStage : uint8 { Idle, PulseSync, IrisScan, NeuralClone, Completed, AbortedBricked };

USTRUCT(BlueprintType)
struct HYPERIONUNREAL_API FHyperionConnectionSettings {
  GENERATED_BODY()

  UPROPERTY(EditAnywhere,
            BlueprintReadWrite,
            Category = "Hyperion|Network")
  FString ServerHost = TEXT("127.0.0.1");

  UPROPERTY(EditAnywhere,
            BlueprintReadWrite,
            Category = "Hyperion|Network")
  int32 TcpBindNumber = 17777;

  UPROPERTY(EditAnywhere,
            BlueprintReadWrite,
            Category = "Hyperion|Network")
  int32 UdpBindNumber = 17778;

  UPROPERTY(EditAnywhere,
            BlueprintReadWrite,
            Category = "Hyperion|Network")
  FString ClientName = TEXT("hyperion_ue_client");

  UPROPERTY(EditAnywhere,
            BlueprintReadWrite,
            Category = "Hyperion|Network")
  bool bUseUdpForGameplay = true;

  UPROPERTY(EditAnywhere,
            BlueprintReadWrite,
            Category = "Hyperion|Network")
  int32 SocketTimeoutMs = 2000;
};

USTRUCT(BlueprintType)
struct HYPERIONUNREAL_API FHyperionDomainEventNotice {
  GENERATED_BODY()

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Event")
  int64 ServerTick = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Event")
  int64 EntityId = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Event")
  FString Category;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Event")
  FString Summary;
};

USTRUCT(BlueprintType)
struct HYPERIONUNREAL_API FHyperionCombatantViewState {
  GENERATED_BODY()

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int64 EntityId = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 TeamId = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int64 SectorId = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  FVector PositionCm = FVector::ZeroVector;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  FVector VelocityCmPerSec = FVector::ZeroVector;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  FQuat Orientation = FQuat::Identity;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 Health = 100;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 MaxHealth = 100;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 Shield = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 MaxShield = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionFaction Faction = EHyperionFaction::Coalition;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionCombatantRole Role = EHyperionCombatantRole::StandardInfantry;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionLifecycle Lifecycle = EHyperionLifecycle::Alive;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 GravityMilliG = 1000;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  FVector GravityDirection = FVector(0.0, 0.0, -1.0);

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionGravityFieldMode GravityFieldMode = EHyperionGravityFieldMode::Normal;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionGravityRegime GravityRegime = EHyperionGravityRegime::NormalG;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionControlMode ControlMode = EHyperionControlMode::Grounded;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionCoverState CoverState = EHyperionCoverState::Exposed;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 ThrusterFuelUnits = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 MaxThrusterFuelUnits = 10000;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 ReserveCartridges = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionThrusterAlert ThrusterAlert = EHyperionThrusterAlert::Nominal;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 RemainingGrenades = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 GrenadeCooldownMs = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 CaptureProgressPermille = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 RescueProgressPermille = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionExtractionStage ExtractionStage = EHyperionExtractionStage::Idle;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 SuitBatteryPermille = 1000;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  int32 ThermalLoadPermille = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionLaserChargeTier LaserChargeTier = EHyperionLaserChargeTier::Idle;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionOpticalShroudState OpticalShroudState = EHyperionOpticalShroudState::Uncovered;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionSuitGlowLevel SuitGlowLevel = EHyperionSuitGlowLevel::Dark;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  EHyperionThermalBand ThermalBand = EHyperionThermalBand::Undetected;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|Combatant")
  bool bIsLocalPlayer = false;
};

USTRUCT(BlueprintType)
struct HYPERIONUNREAL_API FHyperionAntiGravityFieldView {
  GENERATED_BODY()

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  int64 VolumeId = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  int64 OwnerEntityId = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  FVector CenterCm = FVector::ZeroVector;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  float RadiusCm = 350.0f;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  FVector LiftDirection = FVector(0.0, 0.0, 1.0);

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  int32 LiftGravityMilliG = -600;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|AntiGravity")
  int32 RemainingDurationMs = 0;
};

USTRUCT(BlueprintType)
struct HYPERIONUNREAL_API FHyperionWorldHudState {
  GENERATED_BODY()

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  EHyperionConnectionState ConnectionState = EHyperionConnectionState::Disconnected;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int64 AuthoritativeTick = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  EHyperionEnvironmentRegion EnvironmentRegion = EHyperionEnvironmentRegion::Earth;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  EHyperionGravityFieldMode GravityFieldMode = EHyperionGravityFieldMode::Normal;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  EHyperionElevatorPhase ElevatorPhase = EHyperionElevatorPhase::NotApplicable;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 GlobalGravityMilliG = 1000;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 TransitionWarningMs = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 RebelAdvancePermille = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 CoalitionAssetsExtracted = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 CoalitionAssetsBricked = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 CoalitionDenialKills = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 CoalitionRescues = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 PlayerCount = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 ActiveFieldCount = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  int32 InFlightGrenadeCount = 0;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  bool bHasLocalPlayer = false;

  UPROPERTY(VisibleAnywhere,
            BlueprintReadOnly,
            Category = "Hyperion|HUD")
  FHyperionCombatantViewState LocalPlayer;
};

class HYPERIONUNREAL_API FHyperionTypeAdapter final {
 public:
  static FVector                      ToUeVector(const hyperion::domain::Vec3& Value);
  static hyperion::domain::Vec3       FromUeVector(const FVector& Value);
  static FQuat                        ToUeQuat(const hyperion::domain::Quat& Value);
  static hyperion::domain::Quat       FromUeQuat(const FQuat& Value);
  static FRotator                     ToUeRotator(const hyperion::domain::LookAngles& Value);
  static hyperion::domain::LookAngles FromUeRotator(const FRotator& Value);
  static FVector                      ToUeGravityDirection(const hyperion::domain::EffectiveGravity& Gravity);
  static float                        ToUeGravityScale(const hyperion::domain::EffectiveGravity& Gravity);

  static EHyperionControlMode        ToControlMode(hyperion::domain::ControlMode Mode);
  static EHyperionGravityFieldMode   ToGravityFieldMode(hyperion::domain::GravityFieldMode Mode);
  static EHyperionGravityRegime      ToGravityRegime(hyperion::domain::GravityRegime Regime);
  static EHyperionEnvironmentRegion  ToEnvironmentRegion(hyperion::domain::EnvironmentRegionKind Region);
  static EHyperionElevatorPhase      ToElevatorPhase(hyperion::domain::ElevatorTransitPhase Phase);
  static EHyperionFaction            ToFaction(hyperion::domain::FactionKind Faction);
  static EHyperionCombatantRole      ToCombatantRole(hyperion::domain::CombatantRole Role);
  static EHyperionLifecycle          ToLifecycle(hyperion::domain::CombatantLifecycle Lifecycle);
  static EHyperionCoverState         ToCoverState(hyperion::domain::CoverState Cover);
  static EHyperionThrusterAlert      ToThrusterAlert(hyperion::domain::ThrusterHudAlert Alert);
  static EHyperionLaserChargeTier    ToLaserChargeTier(hyperion::domain::LaserChargeTier Tier);
  static EHyperionOpticalShroudState ToOpticalShroudState(hyperion::domain::OpticalShroudState State);
  static EHyperionSuitGlowLevel      ToSuitGlowLevel(hyperion::domain::SuitGlowLevel Level);
  static EHyperionThermalBand        ToThermalBand(hyperion::domain::ThermalDetectionBand Band);
  static EHyperionConnectionState    ToConnectionState(hyperion::domain::SessionConnectionState State);
  static EHyperionExtractionStage    ToExtractionStage(hyperion::domain::BiometricExtractionStage Stage);

  static FHyperionCombatantViewState ToCombatantViewState(const hyperion::domain::PlayerRenderView& Player,
                                                          hyperion::domain::EntityId                LocalPlayerId);

  static FHyperionAntiGravityFieldView ToFieldView(const hyperion::domain::AntiGravityVolumeState& Volume);

  static FHyperionWorldHudState ToWorldHudState(const hyperion::domain::WorldRenderView& RenderView,
                                                hyperion::domain::SessionConnectionState ConnectionState,
                                                hyperion::domain::ServerTick             AuthoritativeTick,
                                                hyperion::domain::EntityId               LocalPlayerId);
};
