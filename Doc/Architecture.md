# Hyperion Client 도메인 계층 아키텍처

## 1. 핵심 원칙

- **서버 권위 터미널 클라이언트**: 물리 연산과 자원 소모의 유일한 진실 공급원은 `hyperion_server`다. 클라이언트 도메인은 물리 적분을 직접 수행하지 않고 스냅샷 보간, 입력 정규화, 중복 요청 방지, 확장 예측 경계(`IMovementPredictor`)만 담당한다.
- **언리얼 엔진 무의존성**: `Source/HyperionDomain/` 아래 모든 헤더·소스는 C++20 표준 라이브러리만 사용한다.
- **UE5 모듈 편입 우선 구조**: 지금은 CMake + `ctest`로 독립 빌드·검증하고, 추후 UE5 프로젝트가 준비되면 `Source/HyperionDomain/` 디렉터리를 그대로 옮기고 `HyperionDomain.Build.cs`만 추가한다.
- **정책 교체 가능성**: 중력, 반중력 엄폐 해제, 조작 모드, 추진체, 로컬 예측은 전부 `Public/Interface/` 순수 가상 인터페이스로 분리했다.

## 2. 디렉터리 구조

```text
hyperion_client/
├─ CMakeLists.txt
├─ CMake/
│  ├─ HyperionDomain.cmake
│  └─ HyperionDomainTests.cmake
├─ Source/
│  └─ HyperionDomain/
│     ├─ Public/
│     │  ├─ Core/
│     │  │  ├─ DomainExport.h
│     │  │  ├─ DomainIds.h
│     │  │  └─ Math.h
│     │  ├─ Gravity/
│     │  │  ├─ GravityModel.h
│     │  │  └─ StandardGravityPolicy.h
│     │  ├─ AntiGravity/
│     │  │  ├─ AntiGravityModel.h
│     │  │  └─ StandardAntiGravityPolicy.h
│     │  ├─ Locomotion/
│     │  │  ├─ LocomotionModel.h
│     │  │  └─ StandardLocomotionModePolicy.h
│     │  ├─ Thruster/
│     │  │  ├─ ThrusterModel.h
│     │  │  └─ StandardThrusterPolicy.h
│     │  ├─ Replication/
│     │  │  ├─ DomainEvent.h
│     │  │  ├─ NullMovementPredictor.h
│     │  │  ├─ PendingCommandTracker.h
│     │  │  ├─ PlayerCommand.h
│     │  │  ├─ SnapshotBuffer.h
│     │  │  └─ WorldSnapshot.h
│     │  ├─ Session/
│     │  │  ├─ ClientDomainSession.h
│     │  │  ├─ ClientSessionConfig.h
│     │  │  └─ WorldRenderView.h
│     │  └─ Interface/
│     │     ├─ IAntiGravityPolicy.h
│     │     ├─ ICommandDispatcher.h
│     │     ├─ IDomainEventSink.h
│     │     ├─ IGravityPolicy.h
│     │     ├─ ILocomotionModePolicy.h
│     │     ├─ IMovementPredictor.h
│     │     └─ IThrusterPolicy.h
│     └─ Private/
│        ├─ Core/Math.cpp
│        ├─ Gravity/StandardGravityPolicy.cpp
│        ├─ AntiGravity/StandardAntiGravityPolicy.cpp
│        ├─ Locomotion/StandardLocomotionModePolicy.cpp
│        ├─ Thruster/StandardThrusterPolicy.cpp
│        ├─ Replication/
│        │  ├─ NullMovementPredictor.cpp
│        │  ├─ PendingCommandTracker.cpp
│        │  └─ SnapshotBuffer.cpp
│        └─ Session/ClientDomainSession.cpp
├─ Tests/
│  ├─ CMakeLists.txt
│  ├─ Support/TestHarness.h
│  ├─ GravityPolicyTest.cpp
│  ├─ LocomotionAndThrusterTest.cpp
│  ├─ AntiGravityCoverTest.cpp
│  ├─ SnapshotBufferTest.cpp
│  ├─ PendingCommandTrackerTest.cpp
│  └─ ClientDomainSessionTest.cpp
└─ Doc/
   ├─ Architecture.md
   ├─ UnrealIntegration.md
   └─ OpenItems.md
```

추후 네트워크와 엔진 어댑터는 형제 모듈로 추가한다.

- `Source/HyperionNetwork/`: `ICommandDispatcher` 구현체 및 `WorldSnapshot`/`PlayerCommand` 직렬화.
- `Source/HyperionUnreal/`: `WorldRenderView` → UE Actor/HUD 투영, `DomainEvent` → Enhanced Input/VFX/Audio 매핑.

## 3. 데이터 흐름

```mermaid
flowchart LR
  Input["RawPlayerInput + LookAngles"] --> Session["ClientDomainSession"]
  Snapshot["Server WorldSnapshot"] --> Session
  Session --> Buffer["SnapshotBuffer"]
  Session --> Pending["PendingCommandTracker"]
  Session --> Policies["Gravity / AntiGravity / Locomotion / Thruster Policies"]
  Session --> Predictor["IMovementPredictor (Default: Null)"]
  Session --> Dispatcher["ICommandDispatcher -> hyperion_server"]
  Session --> Events["IDomainEventSink -> UE Input/Audio/VFX"]
  Buffer --> View["WorldRenderView"]
  Policies --> View
  Predictor --> View
```

## 4. 핵심 도메인 불변식

- **중복/과거 스냅샷 처리**: `server_tick`이 유효하지 않거나 증가하지 않는 스냅샷, 또는 `server_time_ms`가 역행하는 스냅샷은 `IgnoredStale`을 `return`하고 상태 변화 없음으로 유지한다.
- **이산 상태 단조성**: 보간 구간(`alpha < 1.0`)에서는 `from` 스냅샷의 이산 상태(`ControlMode`, `CoverState`, `ThrusterStatus`, `GlobalGravityState`)를 유지해 미래 상태가 조기에 깜빡이지 않게 한다.
- **소모품 중복 요청 보호**: 카트리지 재장전과 반중력 수류탄 투척은 `PendingCommandTracker`로 직렬화하고, 전송 실패(`DispatchFailed` / `DispatcherMissing`) 시 즉시 롤백한다.
- **로컬 시점 분리**: `LookAngles`는 서버 왕복 없이 로컬에서 즉시 갱신되며 다음 `PlayerCommand`에 포함된다.
- **추진체 고갈 동작**: 무중력(`ZeroGThruster`)에서 연료가 고갈되면 `ZeroGDriftOnly`로 정규화해 가속 입력을 차단하고 관성 표류만 허용한다.
