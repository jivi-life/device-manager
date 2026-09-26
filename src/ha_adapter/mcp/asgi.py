"""MCP 2026-07-28 (stateless JSON-RPC 2.0) ASGI 엔드포인트.

jivi 공통 MCP 계약(jivi-core McpRouteRegistrar) — 봉투·에러 코드·검증 순서를 그대로 재현한다:

  POST /api/v1/mcp (내부 IPC 전용 — 인증 없음):
    - "server/discover" : { supportedVersions, capabilities.tools, ttlMs, cacheScope }
                          버전 협상 진입점이므로 protocolVersion 검증 면제.
    - "tools/list"      : { tools, ttlMs, cacheScope }
    - "tools/call"      : {name, arguments} → 성공 {content, structuredContent, isError:false}
                          / 실패 structuredContent {result_code, message}
    - Mcp-Method 헤더는 body method와, tools/call의 Mcp-Name은 params.name과
      일치해야 한다. 부재/불일치 → -32020 HeaderMismatchError.
    - params._meta["io.modelcontextprotocol/protocolVersion"] != "2026-07-28"
      → -32022 UnsupportedProtocolVersionError (data={supported, requested}).
    - 미지 method (initialize 포함 — 하위 호환 없음) → -32601.

프레임워크 없이 손으로 쓴 ASGI 앱이다 — 라우트가 하나뿐이라 starlette가 과하다.
"""

from __future__ import annotations

import json
import logging
from typing import Any

from ha_adapter.result import ResultCode, ToolError
from .registry import ToolRegistry

log = logging.getLogger(__name__)

PROTOCOL_VERSION = "2026-07-28"
META_VERSION_KEY = "io.modelcontextprotocol/protocolVersion"
META_SERVER_INFO_KEY = "io.modelcontextprotocol/serverInfo"

# tools/list, server/discover 캐시 힌트 (McpRouteRegistrar와 동일).
TTL_MS = 60000
CACHE_SCOPE = "private"

ENDPOINT = "/api/v1/mcp"


def _rpc_result(msg_id: Any, result: dict[str, Any]) -> dict[str, Any]:
    return {"jsonrpc": "2.0", "id": msg_id, "result": result}


def _rpc_error(
    msg_id: Any, code: int, message: str, data: Any = None
) -> dict[str, Any]:
    err: dict[str, Any] = {"code": code, "message": message}
    if data is not None:
        err["data"] = data
    return {"jsonrpc": "2.0", "id": msg_id, "error": err}


class McpApp:
    """단일 엔드포인트 ASGI 앱. uvicorn이 직접 서빙한다."""

    def __init__(self, registry: ToolRegistry, server_name: str, server_version: str) -> None:
        self._registry = registry
        self._info = {"name": server_name, "version": server_version}

    def _finalize(self, result: dict[str, Any]) -> dict[str, Any]:
        # 모든 성공 result 공통 데코레이션: resultType + 서버 신원(_meta).
        result["resultType"] = "complete"
        result["_meta"] = {META_SERVER_INFO_KEY: self._info}
        return result

    async def __call__(self, scope: dict[str, Any], receive: Any, send: Any) -> None:
        if scope["type"] == "lifespan":
            await self._lifespan(receive, send)
            return
        if scope["type"] != "http":
            return
        if scope["method"] != "POST" or scope["path"] != ENDPOINT:
            await _respond(send, 404, {"error": f"not found: {scope['path']}"})
            return

        body = b""
        while True:
            event = await receive()
            body += event.get("body", b"")
            if not event.get("more_body"):
                break
        try:
            req = json.loads(body)
        except json.JSONDecodeError:
            await _respond(send, 200, _rpc_error(None, -32700, "Parse error"))
            return

        headers = {k.decode("latin-1"): v.decode("latin-1") for k, v in scope["headers"]}
        await _respond(send, 200, await self._dispatch(req, headers))

    @staticmethod
    async def _lifespan(receive: Any, send: Any) -> None:
        while True:
            event = await receive()
            if event["type"] == "lifespan.startup":
                await send({"type": "lifespan.startup.complete"})
            elif event["type"] == "lifespan.shutdown":
                await send({"type": "lifespan.shutdown.complete"})
                return

    async def _dispatch(
        self, req: dict[str, Any], headers: dict[str, str]
    ) -> dict[str, Any]:
        msg_id = req.get("id")
        method = req.get("method", "")
        params_raw = req.get("params")
        params: dict[str, Any] = params_raw if isinstance(params_raw, dict) else {}

        # 1) 헤더 엄격 검증 (스펙: Streamable HTTP POST에 Mcp-Method 필수).
        if headers.get("mcp-method") != method:
            return _rpc_error(
                msg_id,
                -32020,
                "Header mismatch: Mcp-Method must be present and equal to "
                f"the JSON-RPC method '{method}'",
            )

        # 2) 버전 검증. server/discover는 버전 협상 진입점이므로 면제.
        if method != "server/discover":
            meta_raw = params.get("_meta")
            meta: dict[str, Any] = meta_raw if isinstance(meta_raw, dict) else {}
            requested = meta.get(META_VERSION_KEY, "")
            if requested != PROTOCOL_VERSION:
                return _rpc_error(
                    msg_id,
                    -32022,
                    "Unsupported protocol version",
                    {"supported": [PROTOCOL_VERSION], "requested": requested},
                )

        # 3) 디스패치.
        if method == "server/discover":
            return _rpc_result(
                msg_id,
                self._finalize(
                    {
                        "supportedVersions": [PROTOCOL_VERSION],
                        "capabilities": {"tools": {}},
                        "ttlMs": TTL_MS,
                        "cacheScope": CACHE_SCOPE,
                    }
                ),
            )

        if method == "tools/list":
            return _rpc_result(
                msg_id,
                self._finalize(
                    {
                        "tools": self._registry.list_tools(),
                        "ttlMs": TTL_MS,
                        "cacheScope": CACHE_SCOPE,
                    }
                ),
            )

        if method == "tools/call":
            name = params.get("name")
            if not isinstance(name, str):
                return _rpc_error(msg_id, -32602, "Invalid params: missing 'name'")
            if headers.get("mcp-name") != name:
                return _rpc_error(
                    msg_id,
                    -32020,
                    "Header mismatch: Mcp-Name must be present and equal to "
                    f"the tool name '{name}'",
                )
            args = params.get("arguments")
            call_result = await self._call(name, args if isinstance(args, dict) else {})
            return _rpc_result(msg_id, self._finalize(call_result))

        # initialize / notifications/initialized 포함 — 2026-07-28에서 제거된 method는
        # 미지 method로 처리된다 (하위 호환 없음).
        return _rpc_error(msg_id, -32601, f"Method not found: {method}")

    async def _call(self, name: str, args: dict[str, Any]) -> dict[str, Any]:
        """tool 실행 오류는 JSON-RPC error가 아니라 result.isError로 전달한다 (MCP 규약)."""
        try:
            result = await self._registry.call(name, args)
        except ToolError as exc:
            log.info("tools/call %s → %s: %s", name, exc.code.name, exc.message)
            return {
                "content": [{"type": "text", "text": exc.message}],
                "structuredContent": {
                    "result_code": int(exc.code),
                    "message": exc.message,
                },
                "isError": True,
            }
        except Exception:  # noqa: BLE001 — 예외가 프로토콜 계층으로 새지 않게 한다
            log.exception("tools/call %s 내부 오류", name)
            return {
                "content": [{"type": "text", "text": f"internal error in tool '{name}'"}],
                "structuredContent": {
                    "result_code": int(ResultCode.INTERNAL_ERROR),
                    "message": f"internal error in tool '{name}'",
                },
                "isError": True,
            }
        return {
            "content": [{"type": "text", "text": json.dumps(result, ensure_ascii=False)}],
            "structuredContent": result,
            "isError": False,
        }


async def _respond(send: Any, status: int, payload: dict[str, Any]) -> None:
    body = json.dumps(payload, ensure_ascii=False).encode("utf-8")
    await send(
        {
            "type": "http.response.start",
            "status": status,
            "headers": [(b"content-type", b"application/json; charset=utf-8")],
        }
    )
    await send({"type": "http.response.body", "body": body})
