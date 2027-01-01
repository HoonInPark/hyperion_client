#include "Session/HyperionClientSubsystem.h"

#include <vector>

#include "Containers/StringConv.h"
#include "HyperionUnrealModule.h"
#include "Network/HyperionSocketClient.h"
#include "Network/NetworkClientConfig.h"
#include "Session/HyperionUnrealEventSink.h"

void UHyperionClientSubsystem::Initialize(FSubsystemCollectionBase& Collection) {
  Super::Initialize(Collection);

  SocketClient  = std::make_shared<hyperion::network::HyperionSocketClient>();
  EventSink     = std::make_shared<FHyperionUnrealEventSink>();
  DomainSession = std::make_unique<hyperion::domain::ClientDomainSession>(hyperion::domain::kInvalidEntityId, hyperion::domain::ClientSessionConfig{}, SocketClient, EventSink);

  SessionElapsedMs = 0;
  LastServerTimeMs = 0;
  LatestHudState   = FHyperionWorldHudState{};
  RecentEventNotices.Reset();
  CachedConnectionState = EHyperionConnectionState::Disconnected;
}

void UHyperionClientSubsystem::Deinitialize() {
  DisconnectFromServer();
  DomainSession.reset();
  EventSink.reset();
  SocketClient.reset();
  Super::Deinitialize();
}

bool UHyperionClientSubsystem::ConnectToServer(const FHyperionConnectionSettings& Settings) {
  if (!SocketClient || !DomainSession) {
    return false;
  }

  DisconnectFromServer();
  SetConnectionStateAndBroadcast(hyperion::domain::SessionConnectionState::Handshaking);

  hyperion::network::NetworkClientConfig NetConfig;
  NetConfig.server_host          = TCHAR_TO_UTF8(*Settings.ServerHost);
  NetConfig.tcp_bind_number      = static_cast<std::uint16_t>(FMath::Clamp(Settings.TcpBindNumber, 1, 65535));
  NetConfig.udp_bind_number      = static_cast<std::uint16_t>(FMath::Clamp(Settings.UdpBindNumber, 1, 65535));
  NetConfig.client_name          = TCHAR_TO_UTF8(*Settings.ClientName);
  NetConfig.use_udp_for_gameplay = Settings.bUseUdpForGameplay;
  NetConfig.socket_timeout_ms    = static_cast<hyperion::domain::Milliseconds>(FMath::Max(100, Settings.SocketTimeoutMs));

  const hyperion::network::HandshakeOutcome Outcome = SocketClient->ConnectAndHandshake(NetConfig);
  if (Outcome.status != hyperion::network::HandshakeStatus::Accepted) {
    UE_LOG(LogHyperionUnreal,
           Warning,
           TEXT("Hyperion handshake rejected status=%d host=%s tcp=%d udp=%d"),
           static_cast<int32>(Outcome.status),
           *Settings.ServerHost,
           Settings.TcpBindNumber,
           Settings.UdpBindNumber);
    SetConnectionStateAndBroadcast(hyperion::domain::SessionConnectionState::Disconnected);
    return false;
  }

  DomainSession->ApplyMatchConfig(Outcome.match_config);
  DomainSession->SetLocalPlayerId(Outcome.assigned_actor_id);
  LastServerTimeMs = 0;
  SessionElapsedMs = 0;
  SetConnectionStateAndBroadcast(hyperion::domain::SessionConnectionState::InMatch);

  UE_LOG(LogHyperionUnreal,
         Log,
         TEXT("Hyperion handshake accepted actor=%llu team=%u sector=%llu"),
         static_cast<unsigned long long>(Outcome.assigned_actor_id),
         Outcome.assigned_team_id,
         static_cast<unsigned long long>(Outcome.initial_sector_id));
  return true;
}

void UHyperionClientSubsystem::DisconnectFromServer() {
  if (SocketClient) {
    SocketClient->Disconnect();
  }
  LastServerTimeMs = 0;
  LatestHudState   = FHyperionWorldHudState{};
  SetConnectionStateAndBroadcast(hyperion::domain::SessionConnectionState::Disconnected);
}

bool UHyperionClientSubsystem::IsConnectedToServer() const { return SocketClient && SocketClient->IsConnected(); }

FHyperionWorldHudState UHyperionClientSubsystem::GetLatestHudState() const { return LatestHudState; }

TArray<FHyperionDomainEventNotice> UHyperionClientSubsystem::GetRecentEventNotices() const { return RecentEventNotices; }

void UHyperionClientSubsystem::SetDebugDrawEnabled(bool bEnabled) { bDebugDrawEnabled = bEnabled; }

bool UHyperionClientSubsystem::IsDebugDrawEnabled() const { return bDebugDrawEnabled; }

void UHyperionClientSubsystem::TickSession(float DeltaSeconds) {
  if (!DomainSession || !SocketClient) {
    return;
  }

  const hyperion::domain::Milliseconds DeltaMs = static_cast<hyperion::domain::Milliseconds>(FMath::Max(0, FMath::RoundToInt(DeltaSeconds * 1000.0f)));
  SessionElapsedMs += DeltaMs;

  if (SocketClient->IsConnected()) {
    std::vector<hyperion::domain::WorldSnapshot> Snapshots;
    SocketClient->PollSnapshots(Snapshots);
    for (const hyperion::domain::WorldSnapshot& Snapshot : Snapshots) {
      const hyperion::domain::SnapshotIngestResult Result = DomainSession->IngestServerSnapshot(Snapshot);
      if (Result == hyperion::domain::SnapshotIngestResult::Accepted) {
        LastServerTimeMs = Snapshot.server_time_ms;
      }
    }
  } else if (CachedConnectionState == EHyperionConnectionState::InMatch) {
    SetConnectionStateAndBroadcast(hyperion::domain::SessionConnectionState::Disconnected);
  }

  const hyperion::domain::Milliseconds TickTimeMs = (LastServerTimeMs > 0) ? LastServerTimeMs : SessionElapsedMs;
  DomainSession->TickClient(DeltaMs, TickTimeMs);

  if (const std::optional<hyperion::domain::WorldRenderView> View = DomainSession->BuildRenderView()) {
    LatestHudState = FHyperionTypeAdapter::ToWorldHudState(*View, DomainSession->GetConnectionState(), DomainSession->GetLatestAuthoritativeTick(), DomainSession->GetLocalPlayerId());
  } else {
    LatestHudState.ConnectionState   = FHyperionTypeAdapter::ToConnectionState(DomainSession->GetConnectionState());
    LatestHudState.AuthoritativeTick = static_cast<int64>(DomainSession->GetLatestAuthoritativeTick());
    LatestHudState.bHasLocalPlayer   = false;
  }

  FlushEventNotices();
}

hyperion::domain::CommandSubmissionResult UHyperionClientSubsystem::SubmitLocalPlayerInput(const hyperion::domain::RawPlayerInput& RawInput,
                                                                                           const FRotator&                         LookRotator,
                                                                                           const FQuat&                            Orientation) {
  if (!DomainSession) {
    return hyperion::domain::CommandSubmissionResult{};
  }

  DomainSession->SetLocalLookAngles(FHyperionTypeAdapter::FromUeRotator(LookRotator));
  DomainSession->SetLocalOrientation(FHyperionTypeAdapter::FromUeQuat(Orientation));

  const hyperion::domain::Milliseconds            CommandTimeMs = (LastServerTimeMs > 0) ? LastServerTimeMs : SessionElapsedMs;
  const hyperion::domain::CommandSubmissionResult Result        = DomainSession->SubmitPlayerInput(RawInput, CommandTimeMs);
  FlushEventNotices();
  return Result;
}

std::optional<hyperion::domain::WorldRenderView> UHyperionClientSubsystem::GetLatestRenderView() const {
  if (!DomainSession) {
    return std::nullopt;
  }
  return DomainSession->BuildRenderView();
}

hyperion::domain::EntityId UHyperionClientSubsystem::GetLocalPlayerEntityId() const {
  if (!DomainSession) {
    return hyperion::domain::kInvalidEntityId;
  }
  return DomainSession->GetLocalPlayerId();
}

hyperion::domain::Milliseconds UHyperionClientSubsystem::GetLastServerTimeMs() const { return LastServerTimeMs; }

void UHyperionClientSubsystem::SetConnectionStateAndBroadcast(hyperion::domain::SessionConnectionState NewState) {
  if (DomainSession) {
    DomainSession->SetConnectionState(NewState);
  }
  const EHyperionConnectionState UeState = FHyperionTypeAdapter::ToConnectionState(NewState);
  if (CachedConnectionState == UeState) {
    return;
  }
  CachedConnectionState          = UeState;
  LatestHudState.ConnectionState = UeState;
  OnConnectionStateChanged.Broadcast(UeState);
}

void UHyperionClientSubsystem::FlushEventNotices() {
  if (!EventSink) {
    return;
  }

  TArray<FHyperionDomainEventNotice> Drained;
  EventSink->DrainNotices(Drained);
  for (const FHyperionDomainEventNotice& Notice : Drained) {
    RecentEventNotices.Add(Notice);
    if (RecentEventNotices.Num() > MaxRecentEventNotices) {
      RecentEventNotices.RemoveAt(0, RecentEventNotices.Num() - MaxRecentEventNotices);
    }
    OnDomainEventReceived.Broadcast(Notice);
  }
}
