# Hyperion Client 아키텍처 (Server SSOT Aligned)

## 1. 핵심 원칙

- **서버 권위 터미널 클라이언트**: `hyperion_server`가 물리 연산·자원 차감·전투·엄폐 해제(`CoverStatus::FlushedByAntiGravity`)와 와이어 계약(`protocol/` + `MatchConfig`)의 유일한 진실(SSOT)이다.
- **언리얼 엔진 무의존성**: `Source/HyperionDomain/`은 C++20 표준 라이브러리만 사용하고, FlatBuffers 및 OS 소켓(Winsock2) 의존성은 `Source/HyperionNetwork/` 내부로만 격리했다.
- **Fail-Closed Handshake**: `HyperionSocketClient`는 `VERSION`(`1.0.0`)과 `SCHEMA_SHA256`이 서버와 일치하지 않으면 즉시 연결을 닫고 거절 사유를 `return`한다.
- **단위 및 좌표계 통일**: UE5 기준(`cm`, `cm/s`, `MilliG`, `ms`, `deg`, 왼손 좌표계 Z-Up)을 그대로 사용한다.

## 2. 디렉터리 구조

```text
hyperion_client/
├─ CMakeLists.txt
├─ CMake/
│  ├─ HyperionDomain.cmake
│  ├─ HyperionNetwork.cmake
│  ├─ HyperionStub.cmake
│  └─ HyperionDomainTests.cmake
├─ ThirdParty/
│  └─ HyperionProtocol/              # server scripts/export-protocol.ps1 배포 번들 (1.0.0)
│     ├─ hyperion_protocol.fbs
│     ├─ hyperion_protocol_generated.h
│     ├─ VERSION
│     ├─ SCHEMA_SHA256
│     └─ README.md
├─ Source/
│  ├─ HyperionDomain/                # 순수 C++20 도메인 (UE/FlatBuffers/Socket 의존 0)
│  │  ├─ Public/
│  │  │  ├─ Core/                    # DomainExport, DomainIds(SectorId/MilliG), Math
│  │  │  ├─ Gravity/                 # Multi-sector, ElevatorTransitPhase, GravityRegime
│  │  │  ├─ AntiGravity/             # InFlightGrenade, CombatantLifecycle(Alive/Eliminated/DownedDbno/Captured), HitZone
│  │  │  ├─ Faction/                 # Coalition vs Rebel(Earth), BiometricWeaponState, MatchObjectiveState
│  │  │  ├─ Capture/                 # DBNO capture, Hacker biometric unlock stages, Ally rescue
│  │  │  ├─ LaserSniper/             # HELIOS-9 suit-battery charge, OpticalShroud, ThermalSpike counter
│  │  │  ├─ Locomotion/              # ControlMode, ThrusterManeuver, RawPlayerInput
│  │  │  ├─ Thruster/                # Integer fuel units, reserve cartridges, alerts
│  │  │  ├─ Replication/             # 8-action CommandAck, WorldSnapshot, DomainEvent
│  │  │  ├─ Session/                 # MatchConfig, ClientSessionConfig, ClientDomainSession
│  │  │  └─ Interface/               # ICommandDispatcher, IDomainEventSink, Policies (8종)
│  │  └─ Private/
│  ├─ HyperionNetwork/               # FlatBuffers 코덱 + Winsock2 TCP/UDP 클라이언트
│  │  ├─ Public/Network/
│  │  │  ├─ NetworkClientConfig.h
│  │  │  ├─ ClientWireCodec.h
│  │  │  └─ HyperionSocketClient.h
│  │  └─ Private/Network/
│  │     ├─ ClientWireCodec.cpp
│  │     └─ HyperionSocketClient.cpp
│  └─ HyperionStub/                  # 루프백 스텁 + 실소켓 CLI 클라이언트
│     ├─ Public/Stub/
│     └─ Private/Stub/
│        ├─ Main.cpp                 # HyperionClientStub (오프라인 5단계 시나리오)
│        └─ NetClientMain.cpp        # HyperionNetClientStub (실서버 TCP/UDP 연동)
├─ Tests/                            # 8개 ctest 스위트 (ClientWireCodecTest 포함)
└─ Doc/
```

## 3. 데이터 흐름

```mermaid
flowchart LR
  Server["hyperion_net_server (TCP 7777 / UDP 7778)"] <--> Net["HyperionNetwork (FlatBuffers + Winsock2)"]
  Net -->|"HandshakeResponse + MatchConfig"| Session["ClientDomainSession"]
  Net -->|"WorldSnapshot (server truth)"| Session
  Input["RawPlayerInput + LookAngles + Quat"] --> Session
  Session -->|"PlayerCommand"| Net
  Session --> Buffer["SnapshotBuffer"]
  Session --> Pending["PendingCommandTracker (5 actions)"]
  Session --> Events["IDomainEventSink (StubLogSink / UE5)"]
  Buffer --> View["WorldRenderView"]
```

## 4. 핵심 불변식

- **중복/과거 스냅샷 무시**: `server_tick` 미증가 또는 `server_time_ms` 역행 시 `IgnoredStale`을 `return`하고 상태 변화 없음으로 유지한다.
- **서버 확정값 신뢰**: 네트워크 디코더(`ClientWireCodec`)가 만든 `WorldSnapshot`은 `CoverEvaluationMode::TrustServerAuthoritative` 및 `authoritative_gravity`·`authoritative_control_mode`를 채우므로 클라이언트가 규칙을 중복 판정하지 않는다.
- **사망 시 입력 차단**: `CombatantLifecycle::Eliminated` 상태에서는 `SubmitPlayerInput`이 `CommandDispatchStatus::ActorEliminated`를 `return`하고 송신하지 않는다.
- **재접속 초기화**: `SetConnectionState(Disconnected | Reconnecting)` 호출 시 버퍼·대기 명령·렌더 시계·이전 diff 상태를 모두 초기화한다.
