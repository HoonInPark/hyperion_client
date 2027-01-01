# Unreal Engine 5.9 연동 가이드

## 1. 프로젝트 및 모듈 구성

- [HyperionClient.uproject](../HyperionClient.uproject) (`FileVersion: 3`, `EnhancedInput` 플러그인 활성)
- 타깃: `Source/HyperionClient.Target.cs`, `Source/HyperionClientEditor.Target.cs` (`BuildSettingsVersion.V8`, `EngineIncludeOrderVersion.Unreal5_9`)
- 모듈 구성:
  - `HyperionDomain` (`PreDefault`): `Core` 전용 의존, UE 매크로·헤더 비침투(독립 CMake C++20 빌드 유지)
  - `HyperionNetwork` (`PreDefault`): `HyperionDomain` + `Core`, `Intermediate/HyperionProtocol/ProtocolMetadata.h` 자동 생성, 외부 FlatBuffers 25.9.23 (`HYPERION_FLATBUFFERS_INCLUDE` 또는 `C:/Unreal/Libraries/flatbuffers/include`) 사용 (UE 5.9 내장 FlatBuffers 24.3.25와 `static_assert` 버전 불일치)
  - `HyperionUnreal` (`Default`): `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`, `HyperionDomain`, `HyperionNetwork`

> Unreal Engine 소스는 `../UnrealEngine/LICENSE.txt`의 EULA 적용 대상이며, `hyperion_client`에는 엔진 소스를 복사하지 않고 공개 API만 호출한다.

## 2. UE 5.9 바인딩 계층 (`Source/HyperionUnreal/`)

- `Types/HyperionUnrealTypes.{h,cpp}`: `UENUM`/`USTRUCT` 미러링 및 `FHyperionTypeAdapter` (왼손 좌표계, Z-Up, `cm`, `deg` 그대로 전달)
- `Session/HyperionUnrealEventSink.{h,cpp}`: `IDomainEventSink` → `UE_LOG(LogHyperionUnreal)` + HUD 이벤트 큐
- `Session/HyperionClientSubsystem.{h,cpp}`: `UGameInstanceSubsystem`, `HyperionSocketClient`·`ClientDomainSession` 소유, `ConnectToServer` 시 `MatchConfig` 반영 및 서버 타임라인 기준 입력 타임스탬프 전달
- `Actors/HyperionCombatantActor.{h,cpp}`: `ACharacter`, `SetGravityDirection`·`GravityScale`·`MOVE_Walking`/`MOVE_Flying` 반영 및 Blueprint 시각화 훅
- `Actors/HyperionAntiGravityFieldActor.{h,cpp}`: `AActor` + `USphereComponent` + 디버그 구체 렌더링
- `World/HyperionWorldSyncSubsystem.{h,cpp}`: `UTickableWorldSubsystem`, `WorldRenderView` 기반 스폰/업데이트/제거 Diff 및 근접 생포·구출 대상 조회
- `Framework/HyperionPlayerController.{h,cpp}`: `EnhancedInput` 런타임 기본 매핑(WASD/Mouse2D/Space/LCtrl/Q/E/LShift/B/LMB/RMB/R/T/G/F/H/V) + 콘솔 명령(`HyperionConnect`, `HyperionDisconnect`, `HyperionToggleDebug`)
- `Framework/HyperionHUD.{h,cpp}`, `Framework/HyperionGameMode.{h,cpp}`: 디버그 HUD 및 기본 게임모드

## 3. Standalone CMake & UE 5.9 UBT 빌드

- Standalone CMake (GCC/MSVC):
  ```powershell
  cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
  cmake --build build -j 4
  ctest --test-dir build --output-on-failure
  ```
- UE 5.9 모듈 빌드 (엔진 빌드 완료 후 전체 빌드 가능):
  ```powershell
  ..\UnrealEngine\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe HyperionClientEditor Win64 Development -Project="$PWD\HyperionClient.uproject" -Module=HyperionDomain+HyperionNetwork+HyperionUnreal -NoHotReload -Progress -MaxParallelActions=4
  ```
  `UnrealBuildTool`이 `HyperionClientEditor` 생성 시 `UnrealHeaderTool`이 자동 실행된다.

## 4. 스레드 모델

- `ClientDomainSession`, `HyperionSocketClient`, `UHyperionClientSubsystem`, `UHyperionWorldSyncSubsystem`은 게임 스레드 단일 소유 호출을 기본 전제로 한다.
