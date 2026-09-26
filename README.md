# Jivi Device Manager

`device-manager`는 Jivi 모듈이 기기 정보를 얻고 제어하는 단일 서비스입니다. Home Assistant(HA)는 기기·엔티티의 원본과 실제 제어를 맡는 HAL로 사용하며, HA REST/WebSocket 연결은 이 서비스 내부의 `ha_adapter` 패키지가 담당합니다. 기존 HA 도구 MCP는 호환을 위해 당분간 유지하고, 이후 Jivi 기기 구조를 기준으로 재구성합니다.

## 실행

Python 3.12 이상, `uv`, MQTT 브로커가 필요합니다. HA 인증 정보는 `.env`에 설정합니다.

```sh
cp .env.example .env
uv sync
uv run jivi-device-service
```

서비스 시작 시 Alembic이 데이터베이스 스키마를 최신 버전으로 마이그레이션합니다.

## 인터페이스

| 주소 | 용도 |
|---|---|
| `127.0.0.1:8085` | device-manager HTTP API 및 SSE |
| `127.0.0.1:8087/api/v1/mcp` | 기존 HA MCP 인터페이스 |

HTTP API는 `/health`, `/api/v1/devices`, `/api/v1/devices/{ha_device_id}`, `/api/v1/events`를 제공합니다. MCP는 기존 도구 목록과 호출 계약을 유지합니다.

현재 MCP 도구는 임시 호환 표면입니다. 런타임 도구는 `list_entities`, `get_state`, `get_capabilities`, `resolve_name`, `turn_on`, `turn_off`, `light_set`, `call_service`이며, 온보딩 도구는 `start_pairing`, `stop_pairing`, `wait_for_device`, `check_new_devices`, `set_device_name`, `set_entity_name`, `list_areas`, `create_area`, `assign_area`입니다. 이후 MCP는 Jivi 기기 구조를 사용하도록 재구성합니다.

HA 레지스트리 스냅샷은 `jivi/ha/device/snapshot/v1` MQTT 토픽으로 서비스 내부 저장 흐름에 전달됩니다. 이름 추천과 번역 요청·결과는 `jivi-insight-service`와 기존 MQTT 토픽을 사용하며, 발행 대기 이벤트는 데이터베이스 outbox에서 재시도합니다.

## 주요 환경 변수

| 변수 | 기본값 | 설명 |
|---|---|---|
| `HA_URL` | `http://localhost:8123` | Home Assistant 주소 |
| `HA_TOKEN` | 없음 | 장기 액세스 토큰. 없으면 `HA_USER`/`HA_PASS`로 발급·캐시 |
| `HA_USER` / `HA_PASS` | 없음 | HA 토큰 발급용 계정 |
| `HA_TOOL_BIND_HOST` / `HA_TOOL_BIND_PORT` | `127.0.0.1` / `8087` | MCP 리스너 |
| `HA_TOOL_PROFILES` | `runtime,onboarding` | MCP 도구 프로필 |
| `MQTT_HOST` / `MQTT_PORT` | `localhost` / `1883` | MQTT 브로커 |
| `HA_INSTANCE_ID` | `local` | HA 인스턴스 식별자 |
| `JIVI_DEVICE_BIND_HOST` / `JIVI_DEVICE_BIND_PORT` | `127.0.0.1` / `8085` | HTTP API 리스너 |
| `JIVI_DEVICE_DATABASE_URL` | `sqlite:///./data/jivi-device.sqlite3` | 기기 데이터베이스 |
| `JIVI_INSIGHT_LANGUAGE` | `ko` | 분석 대상 언어 |

## 수동 MCP 조회

HA MCP 수동 조회 도구는 `tests/ha_mcp/`에 있습니다. 실행 중인 통합 서비스의 `8087` 주소를 대상으로 사용합니다.

## systemd

`systemd/jivi-device-service.service`가 HTTP API, HA 어댑터, MCP를 모두 포함한 통합 서비스를 실행합니다. 환경 변수 파일은 `/etc/jivi/jivi-device-service.env`를 사용합니다.
