# Unreal Engine 5 연동 가이드

## 1. 모듈 편입 절차

1. `Source/HyperionDomain/` 디렉터리를 UE5 프로젝트의 `Source/HyperionDomain/`으로 복사한다.
2. 아래 `HyperionDomain.Build.cs`를 `Source/HyperionDomain/`에 추가하고 프로젝트 `.uproject`/`.Target.cs`에 등록한다.
3. UE 빌드 시스템(UHT/UBT)은 자동으로 `HYPERIONDOMAIN_API`를 정의하므로 `Public/Core/DomainExport.h` 수정이 필요 없다.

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

## 2. 어댑터 매핑

| 도메인 경계 | UE5 어댑터 책임 |
| --- | --- |
| `ICommandDispatcher` | 네트워크 계층(`HyperionNetwork`)이 `PlayerCommand`를 직렬화해 `hyperion_server`로 송신하고 성공 여부를 `return`. |
| `IDomainEventSink` | `GravityModeChanged`/`ControlModeChanged` → Enhanced Input IMC 전환(`Grounded` ↔ `ZeroGThruster`), 경고 사운드/HUD 배너. `AntiGravityVolumeSpawned`/`Expired` → 나이아가라 VFX 스폰/해제. `EntityCoverFlushed` → 피격/부유 강조 연출. |
| `WorldRenderView` | `TickClient(delta_ms, now_ms)` 직후 `BuildRenderView()` 결과를 받아 `AActor` 트랜스폼, 반중력 볼륨 메시, 추진체 HUD(`ThrusterHudAlert`, `continuous_fuel`, `reserve_cartridges`)에 투영. |
| `SetLocalLookAngles()` | 마우스/패드 회전 입력을 서버 왕복 없이 로컬 카메라와 `ClientDomainSession`에 즉시 반영. |
| `IMovementPredictor` | 초기에는 `NullMovementPredictor`(서버 권위 100%). 향후 지연 체감이 크면 로컬 이동 예측 구현체만 주입. |

## 3. 좌표계 주의사항

- `hyperion::domain::Vec3`는 오른손/왼손이나 cm/m 단위를 강제하지 않는다. 현재 필드 접미사 기준은 미터(`radius_m`, `elevation_above_cover_m`)와 `m/s²`(`acceleration`, `lift_acceleration`)다.
- UE 어댑터 경계에서 `m ↔ cm (x100)` 변환과 축 부호 변환을 한 곳으로 모아야 한다.

## 4. 스레드 모델

- `ClientDomainSession`은 내부에 뮤텍스나 `std::atomic`을 두지 않는다. UE 게임 스레드 단일 소유로 호출하는 것을 기본 전제로 한다.
- 네트워크 수신 스레드가 받은 `WorldSnapshot`은 큐에 적재한 뒤 게임 스레드에서 `IngestServerSnapshot()`을 호출한다.
