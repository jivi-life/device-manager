# DeviceManager v0.2
### 프로젝트 목적
DeviceManager는 Zigbee, Matter Device를 관리, 제어하는 프로그램입니다.
- Zigbee Device는 Zigbee2MQTT 오픈소스 프로젝트를 통해서 제어합니다.
- C++ 개발: Matter SDK가 C++을 기본으로 제공하기 때문에, C++로 구현하여 Matter와 Zigbee 통합에 유리한 구조를 마련합니다.

### v0.2 목표
1. Zigbee Device를 제어하는 기능을 구현합니다.
2. Matter Device를 제어하는 기능을 구현합니다.
3. Zigbee Device와 Matter Device를 통합하여 제어합니다.


## 사용 라이브러리
### Shared libraries
- [paho-mqtt-cpp](https://github.com/eclipse/paho.paho.mqtt.cpp) (Zigbee2MQTT 브로커 연동)
- [jivi-core](../jivi-core) HTTP 서버·REST 라우트·SSE (`cpp-httplib`, `jivi_core_http`, `jivi_core_service_devicemanager`)
- ObjectBox (Device 전체 스냅샷·Endpoint·Expose + 다국어(locale)별 label/description + registrationState 저장, jivi-core 모델)
- FlatBuffers **2.x** (ObjectBox 생성 코드 컴파일용, jivi-core CMake가 제공)
- jsoncpp
- libsystemd (`sd_notify` — systemd 서비스 연동)

### jivi-core 연동

ObjectBox 스키마·생성 코드·FlatBuffers 2.x 헤더는 [jivi-core](../jivi-core)에서 관리합니다.

1. jivi-core 1회 설정: `cd ../jivi-core && ./scripts/setup.sh`
2. jivi-core 빌드·설치: `./scripts/build.sh` (생성 코드: `jivi-core/build/generated/objectbox/devicemanager/`)
3. device-manager 빌드 (기본 `JIVI_CORE_SRC=../jivi-core`)

apt `libflatbuffers-dev`(1.12)는 **사용하지 마세요**. 시스템 헤더가 ObjectBox `.obx.cpp`보다 먼저 잡히면 컴파일이 실패합니다.

CMake 옵션: `JIVI_CORE_SRC`, `JIVI_CORE_BUILD`, `JIVI_PREFIX` (기본 `/opt/jivi`).

## build, 실행 방법
1) **setup**: 필요 패키지 확인, submodule 초기화
```
./scripts/setup.sh
```
2) **jivi-core** (최초 1회 및 스키마 변경 시): `../jivi-core`에서 `setup.sh` / `build.sh`
3) **build**: CMake를 사용하여 빌드. 빌드 타입(Debug/Release) 지정 가능. 미지정시 Debug 사용.
```
./scripts/build.sh [Debug|Release]
```
4) **run**: devicemanager 실행
```
./scripts/run.sh
```

기본 HTTP 포트는 **8095** (`127.0.0.1`). 환경 변수 `JIVI_DM_PORT`로 변경할 수 있습니다.

## HTTP REST API 가이드

외부 연동은 **JSON over HTTP**를 사용합니다. 라우트 정의·응답 봉투·SSE는 [jivi-core](../jivi-core)의 `DeviceManagerService`가 담당하고, device-manager는 `IDeviceManagerHandler` 비즈니스 로직을 구현합니다.

### 공통 사항

| 항목 | 값 |
|------|-----|
| Base URL | `http://127.0.0.1:8095/api/v1` |
| Content-Type | `application/json` |
| 응답 봉투 | `{ "result_code": <int>, "data": <json> }` |
| 성공 `result_code` | `0` (`SUCCESS`) |

- `GET` 응답의 `data`는 조회 결과(JSON 배열 또는 객체)입니다.
- `PATCH` / `DELETE` / `POST`(페어링 등) 성공 시 `data`는 `null`인 경우가 많습니다.
- 핸들러 오류 시 HTTP 상태 코드(400, 404, 503 등)와 함께 `result_code`가 반환됩니다.

C++ 클라이언트는 jivi-core의 `DeviceManagerClient`를 사용합니다. 자세한 내용은 [jivi-core/client/README.md](../jivi-core/jivi_core/client/README.md)를 참고하세요.

### 데이터 모델

DTO 정의: `jivi-core/jivi_core/common/model/devicemanager/Device.h`

- **Device**: `protocolType`, `deviceId`, `name`, `type`, `description`, `model`, `vendor`, `powerSource`, `registrationState`, `supportsOta`, `online`, `locationId`, `lastSeen`, `linkQuality`, `state`, `exposes[]`, `endpoints[]`
  - `exposes[]`: 디바이스의 모든 expose를 1depth로 평탄화. endpoint에 속한 expose는 `endpoint`(=endpointId) 필드를 가진다.
  - `state`: 모든 property를 담는 단일 객체(예: `state_left`, `state_right` 포함).
  - `endpoints[]`: 제어점이 2개 이상일 때만 채워지는 식별/관리 메타. 제어는 device 레벨로 한다.
  - `type`이 `Coordinator`인 디바이스는 목록에서 제외된다.
  - `registrationState`: 등록 라이프사이클 상태(아래 [등록 라이프사이클](#등록-라이프사이클-registrationstate) 참고).
  - `description` 및 각 expose의 `label`/`description`은 요청 `locale`에 해당하는 번역이 있으면 그 값으로, 없으면 z2m 영문 원본으로 채워진다.
- **Endpoint**: `endpointId`, `name`, `locationId`
- **Expose**: `type`, `property`, `label`, `description`, `access`, `role`, `attributes`, `endpoint`(매핑 시에만)
- **LocationInfo**: `id`, `value`

Device·Endpoint 정보는 `GET /devices` 또는 `GET /devices/:deviceId` 한 번으로 조회합니다(기존 DBus의 per-object `GetInfo` / `GetState`를 REST 응답에 통합).

### 등록 라이프사이클 (`registrationState`)

기기는 등록(셋업) 과정에서 다음 상태를 거칩니다. 상태가 바뀔 때마다 `DeviceAdded` SSE 이벤트로 `registrationState`가 송신됩니다.

| 상태 | 의미 |
|------|------|
| `interviewing` | z2m 인터뷰 진행 중 |
| `insighting` | 인터뷰 완료, Insight 서비스에 1차 분석(번역·이름 추천) 요청 중 |
| `ready` | 1차 분석 완료. 이어서 2차 분석(expose priority) 진행 |
| `done` | 모든 분석 완료 |

- 분석 요청은 단일 백그라운드 워커(`InsightManager`)가 순차 처리하며 z2m 메시지 처리를 막지 않습니다(1차 high / 2차 low 우선순위). 실제 Insight 호출은 현재 스텁입니다.
- **영속/복원**: 기기 base 정보(type/model/vendor/exposes/endpoints)와 `registrationState`는 ObjectBox에 persist됩니다. 재시작 시 z2m 연결 전에도 DB 스냅샷으로 기기 목록이 복원되며, `registrationState`는 저장값 그대로 복원됩니다. 중간상태(`insighting`/`ready`)는 복원 후 분석이 자동으로 이어서 재개되고, `done`은 재분석하지 않습니다.
- **다국어**: Insight 1차의 번역 결과는 locale별로 저장되어, 조회 시 `?locale=` 로 선택합니다(번역 없으면 영문 fallback). 추천된 이름은 `name`에 저장됩니다.

### REST 엔드포인트

#### 디바이스

| Method | Path | 설명 |
|--------|------|------|
| `GET` | `/devices` | 등록된 모든 디바이스 목록 (`?locale=ko` 로 label/description 언어 선택) |
| `GET` | `/devices/:deviceId` | 단일 디바이스(엔드포인트·상태 포함). `?locale=ko` 지원 |
| `PATCH` | `/devices/:deviceId` | 이름·위치 변경 (`name`, `locationId`) |
| `DELETE` | `/devices/:deviceId` | 디바이스 제거 (`?force=true&block=true` 쿼리 지원) |
| `PATCH` | `/devices/:deviceId/state` | 디바이스 제어 (body: property→value JSON). property 이름이 제어점을 식별(예: `state_left`/`state_right`) |
| `PATCH` | `/devices/:deviceId/endpoints/:endpointId` | 엔드포인트 메타 변경 (`name`, `locationId`). 제어가 아닌 라벨/위치만 변경 |
| `PATCH` | `/devices/:deviceId/registration-state` | **[테스트 전용, 제거 예정]** `registrationState` 강제 설정 (`{"registrationState":"insighting"}`). 중간상태면 분석 자동 재개 |

#### Location

| Method | Path | 설명 |
|--------|------|------|
| `GET` | `/locations` | Location 목록 |
| `POST` | `/locations` | 생성 (`{"value": "거실"}`) → `data.id` |
| `PUT` | `/locations/:locationId` | 수정 (`{"value": "..."}`) |
| `DELETE` | `/locations/:locationId` | 삭제 |

#### Controller (페어링)

| Method | Path | 설명 |
|--------|------|------|
| `POST` | `/controllers/:protocol/pairing` | `:protocol` = `zigbee` \| `matter` |

Body 예:

```json
{"action": "start", "duration": 120}
{"action": "stop"}
```

#### MCP 엔드포인트 (LLM 연동, MCP 2026-07-28)

| Method | Path | 설명 |
|--------|------|------|
| `POST` | `/api/v1/mcp` | MCP(stateless JSON-RPC 2.0) — `server/discover`, `tools/list`, `tools/call` |

- 모든 요청은 `params._meta["io.modelcontextprotocol/protocolVersion"] = "2026-07-28"`과 HTTP 헤더 `Mcp-Method`(tools/call은 `Mcp-Name`도)를 요구한다. 부재/불일치 시 `-32020`(헤더) / `-32022`(버전) 에러.
- `initialize` 핸드셰이크는 없다(2026-07-28 stateless 코어). 구버전 method는 `-32601`.

내장 tool: `get_device`, `set_device_state`, `set_device_name`, `set_device_location`, `remove_device`, `list_locations`, `create_location`, `update_location`, `delete_location`, `start_pairing`, `stop_pairing` (`DeviceManagerTools.cpp`의 `RegisterTools()` 참고).

> `list_devices`(전체 기기 일괄 조회)는 모든 기기 정보를 LLM에 노출하지 않기 위해 tool로 비활성화되어 있습니다(`DeviceManagerTools.cpp`에 주석으로 보존). 전체 기기 정보는 시스템 코드가 REST `GET /api/v1/devices`로 받아 직접 파싱합니다.

### SSE 이벤트 (`GET /api/v1/events`)

기존 DBus 시그널은 Server-Sent Events로 대체됩니다.

| 이벤트 | data 필드 | 설명 |
|--------|-----------|------|
| `DeviceAdded` | `deviceId`, `registrationState` | 디바이스 추가 및 등록 상태 전이 |
| `DeviceRemoved` | `deviceId` | 디바이스 제거 |
| `NameChanged` | `deviceId`, `name` | 디바이스 이름 변경 |
| `LocationChanged` | `deviceId`, `locationId` | Location 할당 변경 |
| `StateChanged` | `deviceId`, `state` | 디바이스 상태 변경(변경된 property만, 평탄화) |
| `EndpointNameChanged` | `deviceId`, `endpointId`, `name` | 엔드포인트 이름 변경 |
| `EndpointLocationChanged` | `deviceId`, `endpointId`, `locationId` | 엔드포인트 Location 변경 |
| `PairingCountdown` | `protocol`, `countdown` | 페어링 남은 시간(초) |
| `ControllerStateChanged` | `protocol`, `state` | Controller 사용 가능 여부 |

## HTTP 테스트 명령 (curl)

아래 예시는 기본 포트 `8095`를 가정합니다.

```bash
BASE=http://127.0.0.1:8095/api/v1
```

### 디바이스

```bash
# 전체 디바이스 목록
curl -s "$BASE/devices" | jq .

# 단일 디바이스
curl -s "$BASE/devices/0xa81710b91fc00000" | jq .

# 한국어 label/description 으로 조회 (번역 없으면 영문 fallback)
curl -s "$BASE/devices/0xa81710b91fc00000?locale=ko" | jq .

# [테스트 전용, 제거 예정] registrationState 강제 설정 + 분석 자동 재개
curl -s -X PATCH "$BASE/devices/0xa81710b91fc00000/registration-state" \
  -H 'Content-Type: application/json' \
  -d '{"registrationState":"insighting"}' | jq .

# 디바이스 이름 변경
curl -s -X PATCH "$BASE/devices/0xa81710b91fc00000" \
  -H 'Content-Type: application/json' \
  -d '{"name":"테이블조명"}' | jq .

# 디바이스 제거
curl -s -X DELETE "$BASE/devices/0x70b3d52b600bd4fa?force=false&block=false" | jq .

# 디바이스 제어 (예: 조명 ON / 멀티 게이트 왼쪽 ON)
curl -s -X PATCH "$BASE/devices/0xa81710b91fc00000/state" \
  -H 'Content-Type: application/json' \
  -d '{"state":"ON"}' | jq .
curl -s -X PATCH "$BASE/devices/0x54ef4410012019c5/state" \
  -H 'Content-Type: application/json' \
  -d '{"state_left":"ON"}' | jq .

# 엔드포인트 메타 변경 (이름/위치)
curl -s -X PATCH "$BASE/devices/0x54ef4410012019c5/endpoints/left" \
  -H 'Content-Type: application/json' \
  -d '{"name":"거실등","locationId":1}' | jq .
```

### Location

```bash
curl -s "$BASE/locations" | jq .

curl -s -X POST "$BASE/locations" \
  -H 'Content-Type: application/json' \
  -d '{"value":"거실"}' | jq .

curl -s -X PUT "$BASE/locations/1" \
  -H 'Content-Type: application/json' \
  -d '{"value":"Living room"}' | jq .
```

### 페어링 (Controller)

```bash
# Zigbee permit join 10초
curl -s -X POST "$BASE/controllers/zigbee/pairing" \
  -H 'Content-Type: application/json' \
  -d '{"action":"start","duration":10}' | jq .

curl -s -X POST "$BASE/controllers/zigbee/pairing" \
  -H 'Content-Type: application/json' \
  -d '{"action":"stop"}' | jq .

# Matter 페어링 60초
curl -s -X POST "$BASE/controllers/matter/pairing" \
  -H 'Content-Type: application/json' \
  -d '{"action":"start","duration":60}' | jq .
```

### SSE 구독

```bash
curl -N "$BASE/events"
```

### MCP (2026-07-28)

```bash
META='{"io.modelcontextprotocol/protocolVersion":"2026-07-28","io.modelcontextprotocol/clientCapabilities":{},"io.modelcontextprotocol/clientInfo":{"name":"curl","version":"0"}}'

# 서버 신원/지원 버전 조회 (버전 협상 진입점 — protocolVersion 검증 면제)
curl -s "$BASE/api/v1/mcp" -H 'Content-Type: application/json' -H 'Mcp-Method: server/discover' \
  -d "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"server/discover\",\"params\":{\"_meta\":$META}}" | jq .

# tool 목록 (result에 ttlMs/cacheScope 캐시 힌트 포함)
curl -s "$BASE/api/v1/mcp" -H 'Content-Type: application/json' -H 'Mcp-Method: tools/list' \
  -d "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\",\"params\":{\"_meta\":$META}}" | jq .

# tool 실행 (Mcp-Name 헤더가 tool 이름과 일치해야 함)
curl -s "$BASE/api/v1/mcp" -H 'Content-Type: application/json' \
  -H 'Mcp-Method: tools/call' -H 'Mcp-Name: get_device' \
  -d "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"get_device\",\"arguments\":{\"deviceId\":\"<id-or-name>\"},\"_meta\":$META}}" | jq .

# 전체 기기 목록은 tool이 아닌 REST로 조회한다(시스템 경로).
curl -s "$BASE/api/v1/devices" | jq .
```

## SSE 이벤트 발행 상세

| # | 이벤트 | data 필드 | 발생 시점 |
|---|--------|-----------|-----------|
| 1 | `DeviceAdded` | `deviceId`, `registrationState` | 디바이스 추가 시 및 등록 상태 전이 시(`interviewing`→`insighting`→`ready`→`done`) |
| 2 | `DeviceRemoved` | `deviceId` | 디바이스 제거 시 |
| 3 | `NameChanged` | `deviceId`, `name` | 디바이스 이름 변경 시 |
| 4 | `LocationChanged` | `deviceId`, `locationId` | 디바이스 Location 할당 변경 시 |
| 5 | `StateChanged` | `deviceId`, `state` | 디바이스 상태 변경 시(변경된 property만) |
| 6 | `EndpointNameChanged` | `deviceId`, `endpointId`, `name` | 엔드포인트 이름 변경 시 |
| 7 | `EndpointLocationChanged` | `deviceId`, `endpointId`, `locationId` | 엔드포인트 Location 변경 시 |
| 8 | `PairingCountdown` | `protocol`, `countdown` | 페어링 진행 중 남은 시간(초) 갱신 시 |
| 9 | `ControllerStateChanged` | `protocol`, `state` | Controller 사용 가능 여부 변경 시 |
