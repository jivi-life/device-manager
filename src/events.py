from __future__ import annotations

import asyncio
import json
import uuid
from collections.abc import AsyncIterator
from datetime import UTC, datetime
from typing import Any


class EventHub:
    def __init__(self) -> None:
        self._subscribers: set[asyncio.Queue[dict[str, Any]]] = set()

    async def publish(self, data: dict[str, Any]) -> None:
        for queue in tuple(self._subscribers):
            if queue.full():
                try:
                    queue.get_nowait()
                except asyncio.QueueEmpty:
                    pass
            queue.put_nowait(data)

    async def stream(self) -> AsyncIterator[str]:
        queue: asyncio.Queue[dict[str, Any]] = asyncio.Queue(maxsize=32)
        self._subscribers.add(queue)
        try:
            while True:
                event = await queue.get()
                yield f"id: {event['event_id']}\nevent: DeviceUpdated\ndata: {json.dumps(event, ensure_ascii=False)}\n\n"
        finally:
            self._subscribers.discard(queue)

    @staticmethod
    def updated_event(instance_id: str, device_id: str, source_version: str) -> dict[str, Any]:
        return {
            "event_id": str(uuid.uuid4()),
            "schema_version": 1,
            "occurred_at": datetime.now(UTC).isoformat(),
            "ha_instance_id": instance_id,
            "ha_device_id": device_id,
            "source_version": source_version,
        }

