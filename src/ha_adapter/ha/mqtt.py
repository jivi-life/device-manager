"""z2m MQTT 브리지 — zigbee 페어링 · 새 기기 감지.

프로토콜 구분은 이 페어링 계층까지다 — 페어링 이후 기기는 HA가 관리한다.
브로커는 이미 떠 있다(localhost:1883, device-manager가 사용 중). 같은 토픽을
구독할 뿐 새 인프라가 없다.

  구독  zigbee2mqtt/bridge/event            device_joined / device_interview / device_announce
  구독  zigbee2mqtt/bridge/response/#       요청 응답 (transaction 상관)
  발행  zigbee2mqtt/bridge/request/permit_join      {"time": n}  (0이면 종료; z2m 2.x 스키마)

paho는 자체 네트워크 스레드에서 콜백을 부른다 — asyncio 쪽으로는
loop.call_soon_threadsafe로만 넘긴다.
"""

from __future__ import annotations

import asyncio
import hashlib
import json
import logging
import secrets
import time
from typing import Any

import paho.mqtt.client as mqtt
from paho.mqtt.enums import CallbackAPIVersion

from ha_adapter.result import ResultCode, ToolError

log = logging.getLogger(__name__)
JIVI_SNAPSHOT_TOPIC = "jivi/ha/device/snapshot/v1"

# 새 기기 이벤트 버퍼 상한 — 온보딩 세션 하나에서 이 이상 쌓이면 오래된 것부터 버린다.
_MAX_EVENTS = 200


class Z2mBridge:
    def __init__(self, host: str, port: int, base_topic: str) -> None:
        self._host = host
        self._port = port
        self._base = base_topic
        self._loop: asyncio.AbstractEventLoop | None = None

        self._client = mqtt.Client(
            callback_api_version=CallbackAPIVersion.VERSION2,
            client_id=f"ha-tool-service-{secrets.token_hex(3)}",
        )
        self._client.on_connect = self._on_connect
        self._client.on_message = self._on_message

        # paho 스레드가 쓰고 asyncio 쪽이 읽는다 — GIL 하의 append/copy만 쓰므로 락 없이 안전.
        self._events: list[dict[str, Any]] = []
        self._event_seq = 0
        self._new_event = asyncio.Event()

        # bridge/response 상관: transaction → future
        self._pending: dict[str, asyncio.Future[dict[str, Any]]] = {}

    async def start(self) -> None:
        self._loop = asyncio.get_running_loop()
        self._client.connect_async(self._host, self._port, keepalive=60)
        self._client.loop_start()

    async def stop(self) -> None:
        self._client.loop_stop()
        self._client.disconnect()

    # ------------------------------------------------------------------
    # paho 콜백 (네트워크 스레드)
    # ------------------------------------------------------------------

    def _on_connect(
        self, client: mqtt.Client, userdata: Any, flags: Any, reason_code: Any, properties: Any
    ) -> None:
        client.subscribe(f"{self._base}/bridge/event")
        client.subscribe(f"{self._base}/bridge/response/#")
        log.info("MQTT 연결: %s:%d (base=%s)", self._host, self._port, self._base)

    def _on_message(self, client: mqtt.Client, userdata: Any, msg: mqtt.MQTTMessage) -> None:
        try:
            payload = json.loads(msg.payload.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError):
            return
        if self._loop is None:
            return
        if msg.topic == f"{self._base}/bridge/event":
            self._loop.call_soon_threadsafe(self._record_event, payload)
        elif msg.topic.startswith(f"{self._base}/bridge/response/"):
            self._loop.call_soon_threadsafe(self._resolve_response, payload)

    # ------------------------------------------------------------------
    # asyncio 루프 안
    # ------------------------------------------------------------------

    def _record_event(self, payload: dict[str, Any]) -> None:
        if payload.get("type") not in ("device_joined", "device_interview", "device_announce"):
            return
        self._event_seq += 1
        self._events.append({"seq": self._event_seq, "at": time.time(), **payload})
        del self._events[:-_MAX_EVENTS]
        self._new_event.set()

    def _resolve_response(self, payload: dict[str, Any]) -> None:
        transaction = payload.get("transaction")
        if fut := self._pending.pop(str(transaction), None):
            if not fut.done():
                fut.set_result(payload)

    async def request(
        self, path: str, payload: dict[str, Any], timeout: float = 10.0
    ) -> dict[str, Any]:
        """bridge/request/<path> 발행 후 같은 transaction의 response를 기다린다."""
        assert self._loop is not None, "start() 전에 request()가 불렸다"
        transaction = secrets.token_hex(8)
        fut: asyncio.Future[dict[str, Any]] = self._loop.create_future()
        self._pending[transaction] = fut
        self._client.publish(
            f"{self._base}/bridge/request/{path}",
            json.dumps({**payload, "transaction": transaction}),
        )
        try:
            resp = await asyncio.wait_for(fut, timeout)
        except TimeoutError as exc:
            self._pending.pop(transaction, None)
            raise ToolError(
                ResultCode.RESPONSE_TIMEOUT,
                f"z2m 응답 없음: {path} — z2m이 떠 있는지 확인하라",
            ) from exc
        if resp.get("status") != "ok":
            raise ToolError(
                ResultCode.FAILED, f"z2m {path} 실패: {resp.get('error', resp)}"
            )
        return resp

    # ------------------------------------------------------------------
    # 온보딩 표면
    # ------------------------------------------------------------------

    async def permit_join(self, seconds: int) -> dict[str, Any]:
        """seconds > 0 이면 페어링 모드 진입, 0이면 종료 (z2m 2.x)."""
        return await self.request("permit_join", {"time": seconds})

    def publish_device_snapshot(self, ha_instance_id: str, device: dict[str, Any]) -> bool:
        """Publish a registry-derived HA device snapshot for Jivi enrichment."""
        versioned = {key: value for key, value in device.items() if key not in {"entities", "name"}}
        versioned["entities"] = [
            {key: value for key, value in entity.items() if key != "name"}
            for entity in device.get("entities", [])
        ]
        stable = json.dumps(versioned, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
        payload = {
            "event_id": secrets.token_hex(16),
            "schema_version": 1,
            "occurred_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
            "ha_instance_id": ha_instance_id,
            "ha_device_id": str(device["id"]),
            "source_version": hashlib.sha256(stable.encode()).hexdigest(),
            "device": device,
        }
        info = self._client.publish(JIVI_SNAPSHOT_TOPIC, json.dumps(payload, ensure_ascii=False), qos=1)
        return info.rc == mqtt.MQTT_ERR_SUCCESS

    def events_since(self, seq: int) -> list[dict[str, Any]]:
        return [e for e in self._events if e["seq"] > seq]

    @property
    def last_seq(self) -> int:
        return self._event_seq

    async def wait_for_event(self, since_seq: int, timeout: float) -> list[dict[str, Any]]:
        """since_seq 이후 첫 이벤트(들)를 기다린다. 타임아웃이면 빈 목록."""
        deadline = asyncio.get_running_loop().time() + timeout
        while True:
            if events := self.events_since(since_seq):
                return events
            remaining = deadline - asyncio.get_running_loop().time()
            if remaining <= 0:
                return []
            self._new_event.clear()
            try:
                await asyncio.wait_for(self._new_event.wait(), remaining)
            except TimeoutError:
                return []
