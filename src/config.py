from __future__ import annotations

import os
from dataclasses import dataclass
from pathlib import Path

from dotenv import load_dotenv


@dataclass(frozen=True)
class Settings:
    bind_host: str
    bind_port: int
    mqtt_host: str
    mqtt_port: int
    mqtt_client_id: str
    database_url: str
    insight_language: str

    @classmethod
    def from_environment(cls) -> Settings:
        load_dotenv()
        db_url = os.getenv("JIVI_DEVICE_DATABASE_URL", "sqlite:///./data/jivi-device.sqlite3")
        if db_url.startswith("sqlite:///") and not db_url.endswith(":memory:"):
            path = Path(db_url.removeprefix("sqlite:///"))
            path.parent.mkdir(parents=True, exist_ok=True)
        language = os.getenv("JIVI_INSIGHT_LANGUAGE", "ko").strip()
        if not language:
            raise ValueError("JIVI_INSIGHT_LANGUAGE must not be empty")
        return cls(
            bind_host=os.getenv("JIVI_DEVICE_BIND_HOST", "127.0.0.1"),
            bind_port=int(os.getenv("JIVI_DEVICE_BIND_PORT", "8085")),
            mqtt_host=os.getenv("MQTT_HOST", "localhost"),
            mqtt_port=int(os.getenv("MQTT_PORT", "1883")),
            mqtt_client_id=os.getenv("JIVI_DEVICE_MQTT_CLIENT_ID", "jivi-device-service"),
            database_url=db_url,
            insight_language=language,
        )
