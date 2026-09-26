"""런타임 제어 tool 집합 — 상태·capability 읽기와 제어.

모든 tool은 entity_id 기반이다. 발화 이름은 resolve_name으로 먼저 entity_id로
바꾼 뒤에 제어 tool을 부른다 — 이름 문자열은 프로그램 경로에 쓰지 않는다
(이름/entity_id 식별자 이원화를 만들지 않는다).
"""

from __future__ import annotations

from dataclasses import asdict
from typing import Any

from pydantic import BaseModel, ConfigDict, Field

from ..mcp.registry import Annotations, ToolRegistry
from ha_adapter.result import ResultCode, ToolError
from . import Context

# select/number 등 capability 판별에 쓰이는 attribute 키.
_CAPABILITY_ATTRS = (
    "supported_features",
    "supported_color_modes",
    "min_color_temp_kelvin",
    "max_color_temp_kelvin",
    "effect_list",
    "options",
    "min",
    "max",
    "step",
    "device_class",
    "unit_of_measurement",
    "hvac_modes",
    "fan_modes",
    "preset_modes",
)


class _Strict(BaseModel):
    model_config = ConfigDict(extra="forbid")


class ListEntitiesArgs(_Strict):
    domain: str | None = Field(None, description="도메인 필터 (예: light, switch, sensor)")
    area: str | None = Field(None, description="영역 이름 필터 (예: 거실)")
    include_diagnostic: bool = Field(
        False, description="진단/설정용 엔티티 포함 여부. 기본은 사용자에게 의미 있는 것만"
    )


class EntityIdArgs(_Strict):
    entity_id: str = Field(description="대상 entity_id (예: light.living_room)")


class ResolveNameArgs(_Strict):
    name: str = Field(description="사용자가 말한 기기 이름 (예: 거실 조명)")
    domain: str | None = Field(None, description="도메인 힌트 (예: light)")
    area: str | None = Field(None, description="영역 이름 힌트 (예: 거실)")


class LightSetArgs(_Strict):
    entity_id: str = Field(description="대상 조명 entity_id")
    brightness_pct: int | None = Field(None, ge=0, le=100, description="밝기 %")
    rgb_color: list[int] | None = Field(
        None, min_length=3, max_length=3, description="RGB 색 [r, g, b] (0~255)"
    )
    color_temp_kelvin: int | None = Field(None, description="색온도 (K)")
    effect: str | None = Field(None, description="효과 이름 (effect_list 중 하나)")
    transition: float | None = Field(None, ge=0, description="전환 시간 (초)")


class CallServiceArgs(_Strict):
    domain: str = Field(description="서비스 도메인 (예: light, switch, select)")
    service: str = Field(description="서비스 이름 (예: turn_on, select_option)")
    entity_id: str | None = Field(None, description="대상 entity_id")
    data: dict[str, Any] | None = Field(None, description="추가 서비스 필드")


def register(registry: ToolRegistry, ctx: Context) -> None:
    async def list_entities(args: ListEntitiesArgs) -> Any:
        snap = await ctx.index.get()
        area_id: str | None = None
        if args.area:
            area_info = await ctx.index.resolve_area(args.area)
            if area_info is None:
                raise ToolError(ResultCode.NOT_FOUND, f"영역이 없다: {args.area}")
            area_id = area_info.area_id

        states = {s["entity_id"]: s for s in await ctx.rest.get_states()}
        out = []
        for e in snap.entities.values():
            if e.disabled or e.hidden:
                continue
            if not args.include_diagnostic and e.category is not None:
                continue
            if args.domain and e.domain != args.domain:
                continue
            if area_id and e.area_id != area_id:
                continue
            state = states.get(e.entity_id, {})
            out.append(
                {
                    "entity_id": e.entity_id,
                    "name": e.name,
                    "domain": e.domain,
                    "state": state.get("state"),
                    "area": snap.areas[e.area_id].name if e.area_id in snap.areas else None,
                }
            )
        return {"count": len(out), "entities": out}

    async def get_state(args: EntityIdArgs) -> Any:
        # 전체 attribute + entity_id를 그대로 준다 (화이트리스트로 자르지 않는다).
        return await ctx.rest.get_state(args.entity_id)

    async def get_capabilities(args: EntityIdArgs) -> Any:
        state = await ctx.rest.get_state(args.entity_id)
        attrs = state.get("attributes") or {}
        domain = args.entity_id.split(".", 1)[0]
        services: dict[str, Any] = {}
        for d in await ctx.rest.get_services():
            if d.get("domain") == domain:
                services = d.get("services", {})
                break
        return {
            "entity_id": args.entity_id,
            "capabilities": {k: attrs[k] for k in _CAPABILITY_ATTRS if k in attrs},
            "services": {
                name: {
                    "description": s.get("description", ""),
                    "fields": list((s.get("fields") or {}).keys()),
                }
                for name, s in services.items()
            },
        }

    async def resolve_name(args: ResolveNameArgs) -> Any:
        result = await ctx.index.match(args.name, domain=args.domain, area=args.area)
        return {
            "status": result.status,
            "candidates": [asdict(c) for c in result.candidates],
            "suggestions": [asdict(c) for c in result.suggestions],
            # STT 동음이의어 대응: duplicate면 후보를 사용자에게 읽어주고 되물어라.
        }

    def _power(service: str) -> Any:
        async def handler(args: EntityIdArgs) -> Any:
            await ctx.index.require_entity(args.entity_id)
            # 도메인 무관 on/off — homeassistant 도메인의 turn_on/turn_off.
            changed = await ctx.rest.call_service(
                "homeassistant", service, {"entity_id": args.entity_id}
            )
            return {"entity_id": args.entity_id, "service": service, "changed": changed}

        return handler

    async def light_set(args: LightSetArgs) -> Any:
        entity = await ctx.index.require_entity(args.entity_id)
        if entity.domain != "light":
            raise ToolError(
                ResultCode.INVALID_ARGUMENT,
                f"{args.entity_id}는 light가 아니라 {entity.domain}다",
            )
        data: dict[str, Any] = {"entity_id": args.entity_id}
        for key in ("brightness_pct", "rgb_color", "color_temp_kelvin", "effect", "transition"):
            if (value := getattr(args, key)) is not None:
                data[key] = value
        changed = await ctx.rest.call_service("light", "turn_on", data)
        return {"entity_id": args.entity_id, "applied": data, "changed": changed}

    async def call_service(args: CallServiceArgs) -> Any:
        data = dict(args.data or {})
        if args.entity_id:
            await ctx.index.require_entity(args.entity_id)
            data["entity_id"] = args.entity_id
        changed = await ctx.rest.call_service(args.domain, args.service, data)
        return {"domain": args.domain, "service": args.service, "changed": changed}

    read = Annotations(read_only=True, idempotent=True)
    control = Annotations(idempotent=True)  # 상태 변경이지만 파괴적이지 않고 재호출 안전

    registry.register(
        "list_entities",
        "등록된 기기(엔티티) 목록을 조회한다. 도메인·영역으로 좁힐 수 있다.",
        ListEntitiesArgs,
        read,
        list_entities,
    )
    registry.register(
        "get_state",
        "엔티티 하나의 현재 상태와 전체 attribute를 조회한다.",
        EntityIdArgs,
        read,
        get_state,
    )
    registry.register(
        "get_capabilities",
        "엔티티가 지원하는 기능(색, 밝기, 옵션 등)과 호출 가능한 서비스를 조회한다.",
        EntityIdArgs,
        read,
        get_capabilities,
    )
    registry.register(
        "resolve_name",
        "사용자가 말한 기기 이름을 entity_id로 해석한다. duplicate면 후보를 사용자에게 "
        "확인받고, no_match면 suggestions를 참고해 되물어라.",
        ResolveNameArgs,
        read,
        resolve_name,
    )
    registry.register(
        "turn_on",
        "엔티티를 켠다 (도메인 무관).",
        EntityIdArgs,
        control,
        _power("turn_on"),
    )
    registry.register(
        "turn_off",
        "엔티티를 끈다 (도메인 무관).",
        EntityIdArgs,
        control,
        _power("turn_off"),
    )
    registry.register(
        "light_set",
        "조명을 세밀하게 제어한다 — 밝기 %, RGB 색, 색온도(K), 효과, 전환 시간.",
        LightSetArgs,
        control,
        light_set,
    )
    registry.register(
        "call_service",
        "임의의 HA 서비스를 호출한다 (select_option, press 등). "
        "전용 tool이 없는 조작에만 쓴다.",
        CallServiceArgs,
        Annotations(destructive=True),  # 임의 호출 — 효과를 사전에 알 수 없다
        call_service,
    )
