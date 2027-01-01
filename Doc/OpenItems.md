# 미확정 설계 항목 (Open Items)

현재 디자인 확정 전이라 인터페이스·Config로 분리해 둔 항목 목록이다.

| ID | 항목 | 현재 기본 가정 | 결정 필요 사항 |
| --- | --- | --- | --- |
| U1 | 지역별 중력 가속도 상수 | 지구 `-9.81`, 우주선/식민지 행성 값은 스냅샷 수신 값 사용 | 행성별 중력 수치, 역중력 크기, `TransitioningToZeroG` 사전 경고 시간 |
| U2 | 추진체 연료 소모/재장전 수치 | `max_fuel = 100`, `low_fuel_ratio_threshold = 0.25`, `fuel_burn_per_second_full_throttle = 15.0` | 방향별/안정화(Brake) 연료 소모 가중치, 카트리지 재장전 소요 시간, 고갈 시 비상 저출력 여부 |
| U3 | 반중력 수류탄 기본 규칙 | `affects_owner = true`, `affects_allies = true`, `affects_enemies = true`, `flush_lift_height_threshold_m = 0.6`, `flush_min_lift_acceleration = 4.0` | 피아 구분 기본값, 반중력 볼륨 내부 이동/추진체 탈출(`allow_thruster_escape_in_anti_gravity`) 허용 여부 |
| U4 | 엄폐 상태 판정 경계 | 서버 `CoverState` 우선, 볼륨 내부에서 부유 높이 또는 가속도 임계치 초과 시 `FlushedByAntiGravity` | 클라 사전 판정 유지 vs 서버 확정 `CoverState`만 신뢰할지 여부 |
| U5 | 반중력/무중력 전환 타이밍 | `ZeroGravity` 도달 시 `ZeroGThruster` 전환, 경고 단계는 `Grounded` 유지 | `TransitioningToZeroG` 중 입력 감쇠·부유 애니메이션 전환 규칙 |
| U6 | 스냅샷 보간 및 시계 드리프트 | `interpolation_delay_ms = 100`, `max_render_clock_drift_ms = 150`, 버퍼 용량 64 | `hyperion_server` 틱 레이트 확정 후 보간 지연 튜닝 및 패킷 손실 시 외삽 허용 여부 |
| U7 | Lag Compensation 및 로컬 예측 | `NullMovementPredictor`(서버 권위 100%) | 부유 중인 적 사격 히트 판정 방식(리드샷 vs 서버 되감기) 및 추후 `IMovementPredictor` 도입 여부 |
| U8 | `hyperion_server` 와이어 스키마 | `PlayerCommand`/`WorldSnapshot`/`CommandAck` DTO 초안 정의 | 서버 저장소 도메인 모델 확정 후 공용 패킷 스키마(FlatBuffers 등) 동기화 |
