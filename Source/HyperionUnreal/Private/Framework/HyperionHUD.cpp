#include "Framework/HyperionHUD.h"

#include "Engine/GameInstance.h"
#include "Session/HyperionClientSubsystem.h"
#include "Types/HyperionUnrealTypes.h"

void AHyperionHUD::DrawHUD() {
  Super::DrawHUD();

  UGameInstance*                  GameInstance    = GetGameInstance();
  const UHyperionClientSubsystem* ClientSubsystem = GameInstance ? GameInstance->GetSubsystem<UHyperionClientSubsystem>() : nullptr;
  if (!ClientSubsystem) {
    return;
  }

  const FHyperionWorldHudState State    = ClientSubsystem->GetLatestHudState();
  float                        CursorY  = 24.0f;
  const float                  LineStep = 18.0f;

  DrawText(FString::Printf(TEXT("HYPERION  Conn=%d  Tick=%lld  G=%dmG  Players=%d  Fields=%d  Grenades=%d"),
                           static_cast<int32>(State.ConnectionState),
                           static_cast<long long>(State.AuthoritativeTick),
                           State.GlobalGravityMilliG,
                           State.PlayerCount,
                           State.ActiveFieldCount,
                           State.InFlightGrenadeCount),
           FLinearColor::White,
           24.0f,
           CursorY);
  CursorY += LineStep;

  if (State.bHasLocalPlayer) {
    const FHyperionCombatantViewState& Local = State.LocalPlayer;
    DrawText(FString::Printf(TEXT("LOCAL id=%lld HP=%d/%d Mode=%d Cover=%d Fuel=%d/%d Cart=%d Gren=%d Bat=%d%% Heat=%d%%"),
                             static_cast<long long>(Local.EntityId),
                             Local.Health,
                             Local.MaxHealth,
                             static_cast<int32>(Local.ControlMode),
                             static_cast<int32>(Local.CoverState),
                             Local.ThrusterFuelUnits,
                             Local.MaxThrusterFuelUnits,
                             Local.ReserveCartridges,
                             Local.RemainingGrenades,
                             Local.SuitBatteryPermille / 10,
                             Local.ThermalLoadPermille / 10),
             FLinearColor(0.55f, 0.92f, 1.0f, 1.0f),
             24.0f,
             CursorY);
    CursorY += LineStep;
  }

  const TArray<FHyperionDomainEventNotice> Notices  = ClientSubsystem->GetRecentEventNotices();
  const int32                              StartIdx = FMath::Max(0, Notices.Num() - 6);
  for (int32 Idx = StartIdx; Idx < Notices.Num(); ++Idx) {
    DrawText(Notices[Idx].Summary, FLinearColor(0.95f, 0.88f, 0.55f, 1.0f), 24.0f, CursorY);
    CursorY += LineStep;
  }
}
