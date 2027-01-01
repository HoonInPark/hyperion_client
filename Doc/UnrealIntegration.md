# Unreal Engine 5 연동 가이드

## 1. 모듈 편입 절차

1. `Source/HyperionDomain/`과 `Source/HyperionNetwork/`, `ThirdParty/HyperionProtocol/`을 UE5 프로젝트로 복사한다.
2. `Source/HyperionDomain/HyperionDomain.Build.cs`는 `"Core"`만 의존하며 C++20으로 빌드한다.
3. `HyperionNetwork`는 FlatBuffers 헤더(`ThirdParty/HyperionProtocol`)만 Private 의존성으로 두고, UE 환경에서는 기존 소켓 클라이언트 대신 UE Socket Subsystem으로 `ICommandDispatcher`를 교체할 수도 있다.

```csharp
using UnrealBuildTool;

public class HyperionDomain : ModuleRules
{
    public HyperionDomain(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        PublicDependencyModuleNames.AddRange(new string[] { "Core" });
    }
}
```

## 2. 단위·좌표계 일치

- `hyperion_server` 와이어 계약(`1.0.0`)과 UE5 모두 **왼손 좌표계, Z-Up, `cm`, `cm/s`, `deg`**를 사용하므로 어댑터 경계에서 별도 좌표 변환이 필요 없다.
- 중력은 `MilliG`(`1000 = 1.0G = 981 cm/s²`)로 통일되어 있다.

## 3. 런타임 `MatchConfig` 반영

1. `HyperionSocketClient::ConnectAndHandshake()` 성공 시 `HandshakeOutcome::match_config`를 수신한다.
2. `ClientDomainSession::ApplyMatchConfig(hs.match_config)`를 호출하면 보간 지연·타임아웃·피아 규칙·추진체 연료 경고 임계치가 클라이언트 재빌드 없이 반영된다.
3. `SetLocalPlayerId(hs.assigned_actor_id)`와 `SetConnectionState(SessionConnectionState::InMatch)` 후 `PollSnapshots()` 결과를 게임 스레드에서 `IngestServerSnapshot()`에 전달한다.

## 4. 스레드 모델

- `ClientDomainSession`과 `HyperionSocketClient`는 내부 락을 두지 않으며 게임 스레드 단일 소유 호출을 기본 전제로 한다.
