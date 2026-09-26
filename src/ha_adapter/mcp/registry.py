"""tool 레지스트리 — jivi-core ToolRegistry의 Python 대응.

tool 스키마는 pydantic 모델에서 생성한다 — 손으로 쓴 dict로 두면 SLM에 노출되는
계약이 조용히 어긋난다. annotations(readOnlyHint / destructiveHint /
idempotentHint)는 admin 권한으로 붙는 대가로 반드시 채운다.
"""

from __future__ import annotations

import inspect
import logging
from collections.abc import Awaitable, Callable
from dataclasses import dataclass
from typing import Any, TypeVar, cast

from pydantic import BaseModel, ValidationError

from ha_adapter.result import ResultCode, ToolError

log = logging.getLogger(__name__)

M = TypeVar("M", bound=BaseModel)
Handler = Callable[[Any], Awaitable[Any]]


@dataclass
class Annotations:
    read_only: bool = False
    destructive: bool = False
    idempotent: bool = False

    def to_json(self) -> dict[str, bool]:
        return {
            "readOnlyHint": self.read_only,
            "destructiveHint": self.destructive,
            "idempotentHint": self.idempotent,
        }


def _input_schema(model: type[BaseModel]) -> dict[str, Any]:
    """pydantic JSON schema를 MCP inputSchema로. SLM에게 잡음인 title은 걷어낸다."""
    schema = model.model_json_schema()
    schema.pop("title", None)
    for prop in schema.get("properties", {}).values():
        if isinstance(prop, dict):
            prop.pop("title", None)
            for variant in prop.get("anyOf", []):
                if isinstance(variant, dict):
                    variant.pop("title", None)
    return schema


@dataclass
class _Entry:
    spec: dict[str, Any]
    input_model: type[BaseModel]
    handler: Handler


class ToolRegistry:
    def __init__(self) -> None:
        self._tools: dict[str, _Entry] = {}

    def register(
        self,
        name: str,
        description: str,
        input_model: type[M],
        annotations: Annotations,
        handler: Callable[[M], Awaitable[Any]],
    ) -> None:
        assert name not in self._tools, f"tool 중복 등록: {name}"
        assert inspect.iscoroutinefunction(handler), f"handler는 async여야 한다: {name}"
        self._tools[name] = _Entry(
            spec={
                "name": name,
                "description": description,
                "inputSchema": _input_schema(input_model),
                "annotations": annotations.to_json(),
            },
            input_model=input_model,
            handler=cast(Handler, handler),
        )

    def list_tools(self) -> list[dict[str, Any]]:
        return [entry.spec for entry in self._tools.values()]

    async def call(self, name: str, args: dict[str, Any]) -> Any:
        """성공 시 JSON 직렬화 가능한 결과. 실패는 ToolError로 던진다."""
        entry = self._tools.get(name)
        if entry is None:
            known = ", ".join(self._tools)
            raise ToolError(
                ResultCode.INVALID_ARGUMENT,
                f"Unknown tool '{name}'. Available tools: {known}",
            )
        try:
            parsed = entry.input_model.model_validate(args)
        except ValidationError as exc:
            # pydantic 메시지를 한 줄로 정리해 LLM이 스스로 고칠 수 있게 한다.
            issues = "; ".join(
                f"{'.'.join(str(p) for p in e['loc']) or '(root)'}: {e['msg']}"
                for e in exc.errors()
            )
            raise ToolError(
                ResultCode.INVALID_ARGUMENT, f"Tool '{name}' argument error: {issues}"
            ) from exc
        return await entry.handler(parsed)
