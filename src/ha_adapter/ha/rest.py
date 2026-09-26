"""HA REST 클라이언트 — 상태 읽기 · 서비스 호출.

HA에 우리 코드를 넣지 않고 문서화된 공개 API만 쓴다 (버전 업데이트에 안전):
  GET  /api/states            전체 attribute + entity_id (mcp_server가 못 주는 것)
  GET  /api/states/<id>
  GET  /api/services          도메인별 필드 스키마 → capability 판별 근거
  POST /api/services/<domain>/<service>
"""

from __future__ import annotations

import logging
from typing import Any

import httpx

from ha_adapter.result import ResultCode, ToolError

log = logging.getLogger(__name__)


class HaRest:
    def __init__(self, client: httpx.AsyncClient, base: str, token: str) -> None:
        self._client = client
        self._base = base
        self._headers = {"Authorization": f"Bearer {token}"}

    async def _request(
        self, method: str, path: str, json_body: Any | None = None
    ) -> Any:
        try:
            r = await self._client.request(
                method, f"{self._base}{path}", json=json_body, headers=self._headers
            )
        except httpx.HTTPError as exc:
            raise ToolError(
                ResultCode.CONNECTION_FAILED, f"HA 연결 실패 ({method} {path}): {exc}"
            ) from exc

        if r.status_code == 401:
            raise ToolError(ResultCode.AUTHENTICATION_FAILED, "HA 토큰이 거부되었다 (401)")
        if r.status_code == 404:
            raise ToolError(ResultCode.NOT_FOUND, f"HA에 없는 경로/대상: {path}")
        if r.status_code >= 400:
            raise ToolError(
                ResultCode.INVALID_REQUEST,
                f"HA {method} {path} 실패 ({r.status_code}): {r.text[:500]}",
            )
        return r.json() if r.content else None

    async def get_states(self) -> list[dict[str, Any]]:
        states: list[dict[str, Any]] = await self._request("GET", "/api/states")
        return states

    async def get_state(self, entity_id: str) -> dict[str, Any]:
        try:
            state: dict[str, Any] = await self._request("GET", f"/api/states/{entity_id}")
            return state
        except ToolError as exc:
            if exc.code is ResultCode.NOT_FOUND:
                raise ToolError(
                    ResultCode.ENTITY_NOT_FOUND, f"엔티티가 없다: {entity_id}"
                ) from exc
            raise

    async def get_services(self) -> list[dict[str, Any]]:
        services: list[dict[str, Any]] = await self._request("GET", "/api/services")
        return services

    async def call_service(
        self, domain: str, service: str, data: dict[str, Any]
    ) -> Any:
        """성공 시 HA가 돌려주는 변경된 state 목록을 그대로 반환한다."""
        return await self._request("POST", f"/api/services/{domain}/{service}", data)
