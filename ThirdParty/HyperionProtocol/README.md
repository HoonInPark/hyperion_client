# Hyperion Server SSOT Wire Protocol

`hyperion_server`가 네트워크 와이어 계약과 런타임 밸런스/룰 설정(`MatchConfig`)의 유일한 진실(SSOT)을 소유하고, `hyperion_client`가 이를 그대로 수용해 `Source/HyperionNetwork/` 어댑터를 구현하기 위한 배포 계약 문서다.

## 1. 스키마 포맷 및 배포 방식

- **포맷**: FlatBuffers (`.fbs`, 로컬 `flatc version 25.9.23`, `--cpp --scoped-enums`)
- **파일**:
  - `protocol/hyperion_protocol.fbs` (와이어 스키마 원본)
  - `protocol/VERSION` (시맨틱 버전, 현재 `1.0.0`)
  - `protocol/SCHEMA_SHA256` (LF 정규화 스키마 파일의 SHA-256 해시)
- **배포 방식**: 서버 소유 `protocol/` + `scripts/export-protocol.ps1` 릴리스 복사 번들.
  - 스크립트가 SHA-256 일치를 검증한 뒤 `hyperion_protocol_generated.h`, `.fbs`, `VERSION`, `SCHEMA_SHA256`, `README.md`를 지정한 클라이언트 디렉터리로 복사한다.
  - 추후 스키마가 동결되면 별도 `hyperion_protocol` 레포 또는 Git Submodule로 승격할 수 있다.

```powershell
.\scripts\export-protocol.ps1 -OutDir "C:\home\changjoon-lee\workspace\hyperion_client\ThirdParty\HyperionProtocol"
```

## 2. 단위 및 좌표계

- **단위**: 거리/위치 `cm`, 속도 `cm/s`, 중력 `MilliG` (`1000 = 1.0G = 9.81 m/s^2`), 시간/지속시간 `ms`, 각도 `deg`.
- **와이어 좌표계**: **UE5 왼손 좌표계, Z-Up (`+X` Forward, `+Y` Right, `+Z` Up)**.
- **서버 내부 Jolt 좌표계**: 오른손 좌표계, Y-Up, 단위 `m`.
- **변환 공식** (`src/infra/network/coordinate-converter.cpp`):
  - `UE5 -> Jolt`: `jolt.x = ue.y * 0.01`, `jolt.y = ue.z * 0.01`, `jolt.z = -ue.x * 0.01`
  - `Jolt -> UE5`: `ue.x = -jolt.z * 100`, `ue.y = jolt.x * 100`, `ue.z = jolt.y * 100`
  - 쿼터니언 회전은 축 기저 변환 `(x, y, z, w) -> (y, z, -x, w)` (역변환 `(-z, x, y, w)`).

## 3. 로컬 소켓 엔드포인트 및 프레이밍

- **기본 바인드**:
  - TCP (Handshake / 제어 / 신뢰 스냅샷): `127.0.0.1:7777`
  - UDP (저지연 입력 / 스냅샷 데이터그램): `127.0.0.1:7778`
- **TCP 프레이밍**: `4-byte little-endian uint32 payload_length` + 직렬화된 FlatBuffers `WirePacket` (최대 `65536` bytes).
- **UDP 프레이밍**: 단일 데이터그램당 직렬화된 FlatBuffers `WirePacket` 1개 (최대 `65536` bytes).
- **실행 커맨드**:
  ```powershell
  build\src\composition\hyperion_net_server.exe --tcp 7777 --udp 7778 --tick-hz 60 --snapshot-hz 30
  ```

## 4. Fail-Closed Handshake 규칙

1. 클라이언트는 TCP 접속 직후 `HandshakeRequest`(`protocol_version`, `schema_sha256`, `client_name`, `client_udp_bind_number`)를 전송한다.
2. 서버는 `protocol_version == VERSION` 및 `schema_sha256 == SCHEMA_SHA256`을 모두 검증한다.
3. 불일치 시 `HandshakeResponse(accepted=false, reject_reason=ProtocolVersionMismatch|SchemaHashMismatch)`를 보낸 뒤 소켓을 즉시 닫는다(fail-closed).
4. 일치 시 `HandshakeResponse(accepted=true, assigned_actor_id, assigned_team_id, initial_sector_id, server_udp_bind_number, match_config)`를 반환한다.

## 5. `MatchConfig` → `hyperion_client::ClientSessionConfig` 매핑

| 서버 `MatchConfig` | 클라이언트 `ClientSessionConfig` |
| --- | --- |
| `recommended_interp_delay_ms` | `interpolation_delay_ms` |
| `max_render_clock_drift_ms` | `max_render_clock_drift_ms` |
| `pending_command_timeout_ms` | `pending_command_timeout_ms` |
| `snapshot_buffer_capacity` | `snapshot_buffer_capacity` |
| `allow_thruster_escape_in_anti_gravity` | `anti_gravity_rules.allow_thruster_escape_in_anti_gravity` |
| `grenade_affects_owner/allies/enemies` | `anti_gravity_rules.affects_owner/allies/enemies` |
| `flush_lift_height_threshold_cm` | `anti_gravity_rules.flush_lift_height_threshold_m` (`* 0.01f`) |
| `thruster_low_fuel_ratio_permille` | `thruster_config.low_fuel_ratio_threshold` (`* 0.001f`) |
| `thruster_max_fuel_units` | 추진체 HUD `max_fuel` |
| `thruster_max_reserve_cartridges` | 추진체 HUD `max_reserve_cartridges` |
| `thruster_reload_duration_ms` | 추진체 재장전 타이머/HUD |
| `grenade_max_count`, `grenade_cooldown_ms` | 수류탄 인벤토리/쿨다운 HUD |
| `tick_rate_hz`, `snapshot_rate_hz` | 서버 시뮬레이션/스냅샷 수신 기대 주기 |

## 6. 권한 경계 메모

- 서버 `ServerWorldSnapshot`은 매 틱 확정 `effective_gravity`, `locomotion_mode`, `cover_status`, `command_acks`를 제공한다.
- 클라이언트는 해당 규칙을 중복 판정하지 않고 서버 확정값을 신뢰해 `SnapshotBuffer` 보간과 `PendingCommandTracker` 해제만 수행한다.
