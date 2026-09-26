from __future__ import annotations

from collections.abc import AsyncIterator
from typing import Any

from fastapi import FastAPI, HTTPException
from fastapi.responses import StreamingResponse

from events import EventHub
from store import DeviceStore


def create_app(store: DeviceStore, events: EventHub) -> FastAPI:
    app = FastAPI(title="Jivi Device Manager", version="0.1.0")

    @app.get("/health")
    def health() -> dict[str, str]:
        return {"status": "ok"}

    @app.get("/api/v1/devices")
    def list_devices() -> dict[str, Any]:
        devices = store.get_devices()
        return {"count": len(devices), "devices": devices}

    @app.get("/api/v1/devices/{device_id}")
    def get_device(device_id: str, ha_instance_id: str = "local") -> dict[str, Any]:
        record = store.get_device(ha_instance_id, device_id)
        if record is None:
            raise HTTPException(status_code=404, detail="device not found")
        return record

    @app.get("/api/v1/events")
    async def event_stream() -> StreamingResponse:
        async def body() -> AsyncIterator[str]:
            async for event in events.stream():
                yield event

        return StreamingResponse(body(), media_type="text/event-stream")

    return app


class PortRouter:
    """Route the device API and legacy MCP surface through one ASGI process."""

    def __init__(self, api_app: Any, mcp_app: Any, api_port: int, mcp_port: int) -> None:
        self._api_app = api_app
        self._mcp_app = mcp_app
        self._api_port = api_port
        self._mcp_port = mcp_port

    async def __call__(self, scope: dict[str, Any], receive: Any, send: Any) -> None:
        if scope["type"] == "lifespan":
            await self._api_app(scope, receive, send)
            return

        server = scope.get("server")
        port = server[1] if isinstance(server, tuple) and len(server) > 1 else None
        if port == self._mcp_port and self._mcp_port != self._api_port:
            await self._mcp_app(scope, receive, send)
            return
        await self._api_app(scope, receive, send)
