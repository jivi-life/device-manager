"""tool 계층 공용 컨텍스트.

tool 핸들러가 쓰는 클라이언트 묶음. 온보딩(admin)과 런타임 제어 tool 집합은
파일로 분리한다 — runtime.py / onboarding.py.
"""

from __future__ import annotations

from dataclasses import dataclass, field

from ..ha.mqtt import Z2mBridge
from ..ha.rest import HaRest
from ..ha.ws import HaWebSocket
from ..matcher import RegistryIndex


@dataclass
class PairingState:
    active: bool = False
    started_seq: int = 0  # 페어링 시작 시점의 MQTT 이벤트 시퀀스 — 그 이후만 "새 기기"


@dataclass
class Context:
    rest: HaRest
    ws: HaWebSocket
    mqtt: Z2mBridge
    index: RegistryIndex
    pairing: PairingState = field(default_factory=PairingState)
