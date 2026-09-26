"""환경 변수 기반 설정.

.env(레포 루트 또는 cwd)를 읽는다. LLAT 캐시도 같은 .env에 쓴다(auth.py).
MCP는 통합 device-manager 프로세스가 8087에서 제공합니다. HTTP API는 기존대로 8085입니다.
"""

from __future__ import annotations

import os
from dataclasses import dataclass, field
from pathlib import Path

from dotenv import load_dotenv

REPO_ROOT = Path(__file__).resolve().parents[3]

VALID_PROFILES = {"runtime", "onboarding"}


@dataclass
class Config:
    ha_url: str = "http://localhost:8123"
    bind_host: str = "127.0.0.1"  # 내부 IPC 전용 — 인증 없음 (McpRouteRegistrar와 동일 전제)
    bind_port: int = 8087

    mqtt_host: str = "localhost"
    mqtt_port: int = 1883
    z2m_base_topic: str = "zigbee2mqtt"
    ha_instance_id: str = "local"

    # LLAT 캐시/계정이 담긴 env 파일 (auth.py가 HA_TOKEN 줄을 갱신한다)
    env_file: Path = REPO_ROOT / ".env"

    # 노출할 tool 집합 — 온보딩(admin)과 런타임 제어를 분리해 노출할 수 있다
    profiles: set[str] = field(default_factory=lambda: set(VALID_PROFILES))

    @classmethod
    def from_env(cls) -> Config:
        cfg = cls()
        env_file = Path(os.getenv("HA_TOOL_ENV_FILE", str(cfg.env_file)))
        load_dotenv(env_file)
        cfg.env_file = env_file

        cfg.ha_url = os.getenv("HA_URL", cfg.ha_url).rstrip("/")
        cfg.bind_host = os.getenv("HA_TOOL_BIND_HOST", cfg.bind_host)
        cfg.bind_port = int(os.getenv("HA_TOOL_BIND_PORT", str(cfg.bind_port)))
        cfg.mqtt_host = os.getenv("MQTT_HOST", cfg.mqtt_host)
        cfg.mqtt_port = int(os.getenv("MQTT_PORT", str(cfg.mqtt_port)))
        cfg.z2m_base_topic = os.getenv("Z2M_BASE_TOPIC", cfg.z2m_base_topic)
        cfg.ha_instance_id = os.getenv("HA_INSTANCE_ID", cfg.ha_instance_id)

        if raw := os.getenv("HA_TOOL_PROFILES", "").strip():
            profiles = {p.strip() for p in raw.split(",") if p.strip()}
            unknown = profiles - VALID_PROFILES
            if unknown:
                raise ValueError(
                    f"HA_TOOL_PROFILES에 알 수 없는 값 {sorted(unknown)} — "
                    f"허용: {sorted(VALID_PROFILES)}"
                )
            cfg.profiles = profiles
        return cfg
