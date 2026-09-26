"""HA WebSocket 클라이언트 — registry 읽기/쓰기.

HA 프론트엔드가 의존하는 config/*_registry/* 명령만 쓴다 (변경이 드물고
대체로 additive라 실질적으로 안전한 계약). 연결은 요청 시점에
lazy하게 열고, 끊기면 다음 명령에서 재연결한다. id 상관은 pending future 맵으로 푼다.
"""

from __future__ import annotations

import asyncio
import json
import logging
from typing import Any
from urllib.parse import urlparse

import websockets
from websockets.asyncio.client import ClientConnection

from ha_adapter.result import ResultCode, ToolError

log = logging.getLogger(__name__)

# HA WS 에러 코드 → jivi ResultCode 대응 (모르는 코드는 FAILED)
_HA_ERROR_MAP = {
    "not_found": ResultCode.NOT_FOUND,
    "unauthorized": ResultCode.PERMISSION_DENIED,
    "invalid_format": ResultCode.INVALID_ARGUMENT,
    "home_assistant_error": ResultCode.FAILED,
}


class HaWebSocket:
    def __init__(self, base_url: str, token: str) -> None:
        scheme = "wss" if urlparse(base_url).scheme == "https" else "ws"
        self._url = f"{scheme}://{urlparse(base_url).netloc}/api/websocket"
        self._token = token
        self._ws: ClientConnection | None = None
        self._listener: asyncio.Task[None] | None = None
        self._next_id = 0
        self._pending: dict[int, asyncio.Future[dict[str, Any]]] = {}
        self._connect_lock = asyncio.Lock()
        self._event_handlers: list[Any] = []
        self._subscribed_ws: ClientConnection | None = None

    async def close(self) -> None:
        if self._listener:
            self._listener.cancel()
            self._listener = None
        if self._ws:
            await self._ws.close()
            self._ws = None
            self._subscribed_ws = None

    async def _ensure_connected(self) -> ClientConnection:
        async with self._connect_lock:
            if self._ws is not None:
                return self._ws
            try:
                ws = await websockets.connect(self._url)
                hello = json.loads(await ws.recv())
                if hello.get("type") != "auth_required":
                    raise ToolError(
                        ResultCode.CONNECTION_FAILED, f"예상 밖 websocket 인사: {hello}"
                    )
                await ws.send(json.dumps({"type": "auth", "access_token": self._token}))
                ack = json.loads(await ws.recv())
                if ack.get("type") != "auth_ok":
                    await ws.close()
                    raise ToolError(
                        ResultCode.AUTHENTICATION_FAILED, f"websocket 인증 실패: {ack}"
                    )
            except (OSError, websockets.WebSocketException) as exc:
                raise ToolError(
                    ResultCode.CONNECTION_FAILED, f"HA websocket 연결 실패: {exc}"
                ) from exc

            self._ws = ws
            self._listener = asyncio.create_task(self._listen(ws))
            log.info("HA websocket 연결/인증 완료: %s", self._url)
            return ws

    async def _listen(self, ws: ClientConnection) -> None:
        try:
            async for raw in ws:
                msg = json.loads(raw)
                if msg.get("type") == "event":
                    for handler in tuple(self._event_handlers):
                        try:
                            await handler(msg.get("event", {}))
                        except Exception:
                            log.exception("HA event handler failed")
                    continue
                if (fut := self._pending.pop(msg.get("id", -1), None)) and not fut.done():
                    fut.set_result(msg)
        except (OSError, websockets.WebSocketException, asyncio.CancelledError):
            pass
        finally:
            # 끊김: 대기 중인 명령을 모두 실패시키고 다음 명령이 재연결하게 한다.
            if self._ws is ws:
                self._ws = None
                self._subscribed_ws = None
            for fut in self._pending.values():
                if not fut.done():
                    fut.set_exception(
                        ToolError(ResultCode.CONNECTION_FAILED, "HA websocket이 끊겼다")
                    )
            self._pending.clear()

    async def cmd(self, msg_type: str, timeout: float = 10.0, **payload: Any) -> Any:
        """명령 하나를 보내고 result를 돌려준다. success=false는 ToolError로 변환."""
        ws = await self._ensure_connected()
        self._next_id += 1
        msg_id = self._next_id
        fut: asyncio.Future[dict[str, Any]] = asyncio.get_running_loop().create_future()
        self._pending[msg_id] = fut
        try:
            await ws.send(json.dumps({"id": msg_id, "type": msg_type, **payload}))
            msg = await asyncio.wait_for(fut, timeout)
        except TimeoutError as exc:
            self._pending.pop(msg_id, None)
            raise ToolError(
                ResultCode.RESPONSE_TIMEOUT, f"HA websocket 응답 없음: {msg_type}"
            ) from exc
        except (OSError, websockets.WebSocketException) as exc:
            self._pending.pop(msg_id, None)
            raise ToolError(
                ResultCode.CONNECTION_FAILED, f"HA websocket 전송 실패: {exc}"
            ) from exc

        if not msg.get("success"):
            err = msg.get("error") or {}
            code = _HA_ERROR_MAP.get(str(err.get("code")), ResultCode.FAILED)
            raise ToolError(code, f"HA {msg_type} 실패: {err.get('message', msg)}")
        return msg.get("result")

    def add_event_handler(self, handler: Any) -> None:
        self._event_handlers.append(handler)

    async def subscribe_registry_events(self) -> None:
        ws = await self._ensure_connected()
        if self._subscribed_ws is ws:
            return
        await self.cmd("subscribe_events", event_type="device_registry_updated")
        await self.cmd("subscribe_events", event_type="entity_registry_updated")
        self._subscribed_ws = self._ws

    # ------------------------------------------------------------------
    # registry 명령 (스키마: homeassistant/components/config/*_registry.py)
    # ------------------------------------------------------------------

    async def entity_registry_list(self) -> list[dict[str, Any]]:
        result: list[dict[str, Any]] = await self.cmd("config/entity_registry/list")
        return result

    async def entity_registry_update(self, entity_id: str, **changes: Any) -> Any:
        return await self.cmd("config/entity_registry/update", entity_id=entity_id, **changes)

    async def device_registry_list(self) -> list[dict[str, Any]]:
        result: list[dict[str, Any]] = await self.cmd("config/device_registry/list")
        return result

    async def device_registry_update(self, device_id: str, **changes: Any) -> Any:
        return await self.cmd("config/device_registry/update", device_id=device_id, **changes)

    async def area_registry_list(self) -> list[dict[str, Any]]:
        result: list[dict[str, Any]] = await self.cmd("config/area_registry/list")
        return result

    async def area_registry_create(
        self,
        name: str,
        aliases: list[str] | None = None,
        floor_id: str | None = None,
    ) -> Any:
        payload: dict[str, Any] = {"name": name}
        if aliases:
            payload["aliases"] = aliases
        if floor_id:
            payload["floor_id"] = floor_id
        return await self.cmd("config/area_registry/create", **payload)

    async def floor_registry_list(self) -> list[dict[str, Any]]:
        result: list[dict[str, Any]] = await self.cmd("config/floor_registry/list")
        return result
