#pragma once

#include <memory>
#include <optional>

#include "CoreMinimal.h"
#include "Session/ClientDomainSession.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Types/HyperionUnrealTypes.h"

#include "HyperionClientSubsystem.generated.h"

namespace hyperion::network {
class HyperionSocketClient;
}

class FHyperionUnrealEventSink;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHyperionConnectionStateChanged,
                                            EHyperionConnectionState,
                                            NewState);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHyperionDomainEventReceived,
                                            const FHyperionDomainEventNotice&,
                                            Notice);

UCLASS()
class HYPERIONUNREAL_API UHyperionClientSubsystem final : public UGameInstanceSubsystem {
  GENERATED_BODY()

 public:
  virtual void Initialize(FSubsystemCollectionBase& Collection) override;
  virtual void Deinitialize() override;

  UFUNCTION(BlueprintCallable,
            Category = "Hyperion|Session")
  bool ConnectToServer(const FHyperionConnectionSettings& Settings);

  UFUNCTION(BlueprintCallable,
            Category = "Hyperion|Session")
  void DisconnectFromServer();

  UFUNCTION(BlueprintPure,
            Category = "Hyperion|Session")
  bool IsConnectedToServer() const;

  UFUNCTION(BlueprintPure,
            Category = "Hyperion|Session")
  FHyperionWorldHudState GetLatestHudState() const;

  UFUNCTION(BlueprintPure,
            Category = "Hyperion|Session")
  TArray<FHyperionDomainEventNotice> GetRecentEventNotices() const;

  UFUNCTION(BlueprintCallable,
            Category = "Hyperion|Debug")
  void SetDebugDrawEnabled(bool bEnabled);

  UFUNCTION(BlueprintPure,
            Category = "Hyperion|Debug")
  bool IsDebugDrawEnabled() const;

  UPROPERTY(BlueprintAssignable,
            Category = "Hyperion|Events")
  FOnHyperionConnectionStateChanged OnConnectionStateChanged;

  UPROPERTY(BlueprintAssignable,
            Category = "Hyperion|Events")
  FOnHyperionDomainEventReceived OnDomainEventReceived;

  void TickSession(float DeltaSeconds);

  hyperion::domain::CommandSubmissionResult SubmitLocalPlayerInput(const hyperion::domain::RawPlayerInput& RawInput,
                                                                   const FRotator&                         LookRotator,
                                                                   const FQuat&                            Orientation);

  std::optional<hyperion::domain::WorldRenderView> GetLatestRenderView() const;
  hyperion::domain::EntityId                       GetLocalPlayerEntityId() const;
  hyperion::domain::Milliseconds                   GetLastServerTimeMs() const;

 private:
  void SetConnectionStateAndBroadcast(hyperion::domain::SessionConnectionState NewState);
  void FlushEventNotices();

  std::shared_ptr<hyperion::network::HyperionSocketClient> SocketClient;
  std::shared_ptr<FHyperionUnrealEventSink>                EventSink;
  std::unique_ptr<hyperion::domain::ClientDomainSession>   DomainSession;

  FHyperionWorldHudState             LatestHudState;
  TArray<FHyperionDomainEventNotice> RecentEventNotices;
  hyperion::domain::Milliseconds     SessionElapsedMs      = 0;
  hyperion::domain::Milliseconds     LastServerTimeMs      = 0;
  EHyperionConnectionState           CachedConnectionState = EHyperionConnectionState::Disconnected;
  bool                               bDebugDrawEnabled     = true;

  static constexpr int32 MaxRecentEventNotices = 12;
};
