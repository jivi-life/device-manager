from __future__ import annotations

import asyncio
import json
import logging
from typing import Any

import paho.mqtt.client as mqtt
from paho.mqtt.enums import CallbackAPIVersion

from events import EventHub
from store import DEVICE_UPDATED_TOPIC, REQUEST_TOPIC, RESULT_TOPIC, SNAPSHOT_TOPIC, DeviceStore

log = logging.getLogger(__name__)


class MqttBus:
    def __init__(
        self,
        host: str,
        port: int,
        client_id: str,
        store: DeviceStore,
        events: EventHub,
        language: str,
    ) -> None:
        self._store = store
        self._events = events
        self._language = language
        self._loop: asyncio.AbstractEventLoop | None = None
        self._queue: asyncio.Queue[tuple[str, dict[str, Any]]] = asyncio.Queue()
        self._client = mqtt.Client(
            callback_api_version=CallbackAPIVersion.VERSION2,
            client_id=client_id,
            clean_session=False,
        )
        self._client.on_connect = self._on_connect
        self._client.on_message = self._on_message
        self._client.connect_async(host, port, keepalive=60)

    def start(self) -> None:
        self._loop = asyncio.get_running_loop()
        self._client.loop_start()

    async def stop(self) -> None:
        self._client.loop_stop()
        self._client.disconnect()

    def _on_connect(self, client: mqtt.Client, userdata: Any, flags: Any, reason_code: Any, properties: Any) -> None:
        if reason_code == 0:
            client.subscribe([(SNAPSHOT_TOPIC, 1), (RESULT_TOPIC, 1)])
            log.info("Jivi MQTT bus connected")
        else:
            log.error("Jivi MQTT bus connection rejected: %s", reason_code)

    def _on_message(self, client: mqtt.Client, userdata: Any, message: mqtt.MQTTMessage) -> None:
        try:
            payload = json.loads(message.payload.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError):
            log.warning("Ignoring invalid JSON on %s", message.topic)
            return
        if not isinstance(payload, dict) or self._loop is None:
            return
        self._loop.call_soon_threadsafe(self._queue.put_nowait, (message.topic, payload))

    async def process_messages(self) -> None:
        while True:
            topic, payload = await self._queue.get()
            try:
                changed = self._store.handle_event(topic, payload, self._language)
                if changed:
                    log.info("Applied event %s from %s", payload.get("event_id"), topic)
                    record = self._store.get_device(
                        str(payload.get("ha_instance_id", "")),
                        str(payload.get("ha_device_id", "")),
                    )
                    if record is not None:
                        await self._events.publish(
                            {
                                "event_id": payload["event_id"],
                                "schema_version": 1,
                                "event_type": "DeviceUpdated",
                                "ha_instance_id": record["ha_instance_id"],
                                "ha_device_id": record["ha_device_id"],
                                "source_version": record["source_version"],
                            }
                        )
            except Exception:
                log.exception("Failed to apply event from %s", topic)
            finally:
                self._queue.task_done()

    def publish(self, topic: str, payload: str) -> bool:
        info = self._client.publish(topic, payload, qos=1, retain=False)
        if info.rc != mqtt.MQTT_ERR_SUCCESS:
            return False
        try:
            info.wait_for_publish(timeout=3)
        except RuntimeError:
            return False
        return info.is_published()

    async def publish_outbox(self) -> None:
        while True:
            for row_id, topic, payload in self._store.pending_outbox():
                try:
                    delivered = await asyncio.to_thread(self.publish, topic, payload)
                except Exception:
                    log.exception("Could not publish outbox row %s", row_id)
                    delivered = False
                if delivered:
                    self._store.mark_published(row_id)
            await asyncio.sleep(1)
