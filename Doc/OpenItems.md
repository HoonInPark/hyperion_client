# 미확정 설계 항목 (Open Items)

| ID | 항목 | 현재 상태 | 비고 |
| --- | --- | --- | --- |
| U1 | 행성/섹터별 중력 밸런스 수치 | 서버 `MatchConfig` / `SectorGravitySnapshot` SSOT 수용 완료 | 최종 기획 수치는 서버에서 튜닝 후 런타임 통보 |
| U2 | 추진체 연료/기동 밸런스 수치 | `MatchConfig`(`thruster_*_units_per_sec`, `low_fuel_ratio_permille`, `reload_duration_ms`) 수용 완료 | 서버 조정 시 클라 재빌드 불필요 |
| U3 | 반중력 수류탄 피아 규칙/엄폐 해제 시점 | `MatchConfig` 수용 + `TrustServerAuthoritative` 모드 적용 완료 | 서버 확정 `CoverStatus` 신뢰 |
| U4 | 6DoF 무중력 쿼터니언 카메라/Up-Vector 보간 | `SetLocalOrientation(Quat)` 연동 경계만 추가 | 별도 카메라 컨트롤러 구현 예정 |
| U5 | 프레젠테이션 Diff 계층(`EntityViewDiffer`) | UE 5.9 구현 완료 (`UHyperionWorldSyncSubsystem`) | `WorldRenderView` 기반 Spawn/Update/Destroy diff 적용 |
| U6 | 네트워크 열화 시뮬레이터 & 리플레이 | 미구현 | RTT/지터/패킷손실 프록시 및 녹화·재생 예정 |
| U7 | UE5 실엔진 바인딩 (`Source/HyperionUnreal/`) | 코드·프로젝트 연결 완료 (엔진 전체 빌드 대기) | `HyperionClient.uproject`·`Build.cs`·`EnhancedInput`·HUD·Actors 연결 (`../UnrealEngine` 5.9.0) |
| U8 | 프로토콜 배포 자동화 | `export-protocol.ps1`로 `1.0.0` 번들 수신 완료 | `Faction`/`Capture`/`LaserSniper` 필드는 서버 `1.1.0` 스키마 확정 후 `ClientWireCodec`에 매핑 예정 |
