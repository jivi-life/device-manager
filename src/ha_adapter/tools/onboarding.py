"""온보딩(admin) tool 집합 — 페어링 · 명명 · 영역.

프로토콜(zigbee, matter, …) 구분은 페어링 표면까지만 둔다. 페어링이 끝나면
기기는 HA가 관리하므로, 명명·영역 등 기기를 다루는 레벨에서는 프로토콜을
구분하지 않는다 — 명명은 HA registry 단일 경로다.

admin 권한으로 registry를 쓴다. 그 대가로 annotations를 정확히 채우고,
명명 시점에 발화용 이름의 유일성을 강제한다 — 여기서 안 막으면 나중에
제어가 조용히 깨진다.
"""

from __future__ import annotations

from typing import Any, Literal

from pydantic import BaseModel, ConfigDict, Field

from ..mcp.registry import Annotations, ToolRegistry
from ha_adapter.result import ResultCode, ToolError
from . import Context


class _Strict(BaseModel):
    model_config = ConfigDict(extra="forbid")


class StartPairingArgs(_Strict):
    # 프로토콜 구분은 페어링 표면까지만 — matter 등이 붙으면 여기 값이 늘어난다.
    protocol: Literal["zigbee"] = Field("zigbee", description="페어링할 프로토콜")
    seconds: int = Field(60, ge=10, le=254, description="페어링 모드 유지 시간 (초, 최대 254)")


class Empty(_Strict):
    pass


class WaitForDeviceArgs(_Strict):
    timeout_s: int = Field(30, ge=1, le=120, description="새 기기를 기다릴 최대 시간 (초)")


class SetDeviceNameArgs(_Strict):
    device_id: str = Field(description="HA device registry의 device_id")
    name: str = Field(description="사용자에게 보일 기기 이름")


class SetEntityNameArgs(_Strict):
    entity_id: str = Field(description="대상 entity_id")
    name: str | None = Field(None, description="발화용 대표 이름 (예: 거실 조명)")
    aliases: list[str] | None = Field(
        None, description="추가 발화 별칭 목록 (기존 별칭을 통째로 대체한다)"
    )


class CreateAreaArgs(_Strict):
    name: str = Field(description="영역 이름 (예: 거실)")
    aliases: list[str] | None = Field(None, description="영역 발화 별칭")
    floor: str | None = Field(None, description="층 이름 또는 floor_id (선택)")


class AssignAreaArgs(_Strict):
    area: str = Field(description="영역 이름 또는 area_id. 없으면 먼저 create_area로 만들어라")
    entity_id: str | None = Field(None, description="영역에 넣을 entity_id")
    device_id: str | None = Field(None, description="영역에 넣을 device_id (기기 단위 배정)")


def _summarize_events(events: list[dict[str, Any]]) -> list[dict[str, Any]]:
    """MQTT 이벤트를 ieee 단위로 접어 SLM이 읽기 좋은 형태로 만든다."""
    by_ieee: dict[str, dict[str, Any]] = {}
    for ev in events:
        data = ev.get("data") or {}
        ieee = data.get("ieee_address") or "unknown"
        entry = by_ieee.setdefault(
            ieee,
            {"ieee_address": ieee, "friendly_name": data.get("friendly_name"), "phase": "joined"},
        )
        entry["friendly_name"] = data.get("friendly_name") or entry["friendly_name"]
        if ev.get("type") == "device_interview":
            status = data.get("status")
            entry["phase"] = f"interview_{status}" if status else "interviewing"
            if definition := data.get("definition"):
                entry["model"] = definition.get("model")
                entry["vendor"] = definition.get("vendor")
                entry["description"] = definition.get("description")
                entry["supported"] = data.get("supported", True)
    return list(by_ieee.values())


def register(registry: ToolRegistry, ctx: Context) -> None:
    async def start_pairing(args: StartPairingArgs) -> Any:
        await ctx.mqtt.permit_join(args.seconds)
        ctx.pairing.active = True
        ctx.pairing.started_seq = ctx.mqtt.last_seq
        return {
            "pairing": True,
            "seconds": args.seconds,
            "hint": "기기를 페어링 모드로 만들게 안내하라. "
            "이후 wait_for_device 또는 check_new_devices로 감지한다.",
        }

    async def stop_pairing(_: Empty) -> Any:
        await ctx.mqtt.permit_join(0)
        ctx.pairing.active = False
        return {"pairing": False}

    async def check_new_devices(_: Empty) -> Any:
        events = ctx.mqtt.events_since(ctx.pairing.started_seq)
        return {"new_devices": _summarize_events(events)}

    async def wait_for_device(args: WaitForDeviceArgs) -> Any:
        events = await ctx.mqtt.wait_for_event(ctx.pairing.started_seq, float(args.timeout_s))
        if not events:
            return {
                "new_devices": [],
                "hint": "아직 감지된 기기가 없다. 기기의 페어링 버튼을 눌렀는지 확인하라.",
            }
        # 첫 이벤트 후 interview가 이어지므로 잠깐 더 모아 상태를 갱신한다.
        more = await ctx.mqtt.wait_for_event(events[-1]["seq"], 3.0)
        return {"new_devices": _summarize_events(events + more)}

    async def set_device_name(args: SetDeviceNameArgs) -> Any:
        snap = await ctx.index.get()
        if args.device_id not in snap.devices:
            raise ToolError(ResultCode.DEVICE_NOT_FOUND, f"기기가 없다: {args.device_id}")
        result = await ctx.ws.device_registry_update(args.device_id, name_by_user=args.name)
        ctx.index.invalidate()
        return {"device_id": args.device_id, "name": args.name, "result": result}

    async def set_entity_name(args: SetEntityNameArgs) -> Any:
        if args.name is None and args.aliases is None:
            raise ToolError(ResultCode.MISSING_ARGUMENT, "name 또는 aliases를 지정하라")
        await ctx.index.require_entity(args.entity_id)

        # 유일성 강제: 대표 이름과 별칭 모두 기존 이름과 겹치면 거부한다.
        for proposed in [args.name or "", *(args.aliases or [])]:
            if not proposed:
                continue
            conflicts = await ctx.index.check_name_conflicts(
                proposed, exclude_entity_id=args.entity_id
            )
            if conflicts:
                holders = ", ".join(f"{c['name']}({c['entity_id']})" for c in conflicts)
                raise ToolError(
                    ResultCode.ALREADY_EXISTS,
                    f"이름 '{proposed}'는 이미 사용 중이다: {holders}. "
                    "다른 이름을 사용자에게 제안하라.",
                )

        changes: dict[str, Any] = {}
        if args.name is not None:
            changes["name"] = args.name
        if args.aliases is not None:
            changes["aliases"] = args.aliases
        result = await ctx.ws.entity_registry_update(args.entity_id, **changes)
        ctx.index.invalidate()
        return {"entity_id": args.entity_id, "applied": changes, "result": result}

    async def list_areas(_: Empty) -> Any:
        snap = await ctx.index.get()
        return {
            "areas": [
                {
                    "area_id": a.area_id,
                    "name": a.name,
                    "aliases": a.aliases,
                    "floor": snap.floors.get(a.floor_id or ""),
                }
                for a in snap.areas.values()
            ]
        }

    async def create_area(args: CreateAreaArgs) -> Any:
        if await ctx.index.resolve_area(args.name) is not None:
            raise ToolError(ResultCode.ALREADY_EXISTS, f"영역이 이미 있다: {args.name}")
        floor_id: str | None = None
        if args.floor:
            snap = await ctx.index.get()
            for fid, fname in snap.floors.items():
                if args.floor in (fid, fname):
                    floor_id = fid
                    break
            if floor_id is None:
                raise ToolError(ResultCode.NOT_FOUND, f"층이 없다: {args.floor}")
        result = await ctx.ws.area_registry_create(args.name, args.aliases, floor_id)
        ctx.index.invalidate()
        return {"created": result}

    async def assign_area(args: AssignAreaArgs) -> Any:
        if (args.entity_id is None) == (args.device_id is None):
            raise ToolError(
                ResultCode.INVALID_ARGUMENT, "entity_id와 device_id 중 하나만 지정하라"
            )
        area = await ctx.index.resolve_area(args.area)
        if area is None:
            raise ToolError(
                ResultCode.NOT_FOUND,
                f"영역이 없다: {args.area} — create_area로 먼저 만들어라",
            )
        if args.entity_id:
            await ctx.index.require_entity(args.entity_id)
            result = await ctx.ws.entity_registry_update(args.entity_id, area_id=area.area_id)
        else:
            snap = await ctx.index.get()
            if args.device_id not in snap.devices:
                raise ToolError(ResultCode.DEVICE_NOT_FOUND, f"기기가 없다: {args.device_id}")
            result = await ctx.ws.device_registry_update(str(args.device_id), area_id=area.area_id)
        ctx.index.invalidate()
        return {"area": area.name, "result": result}

    read = Annotations(read_only=True, idempotent=True)
    write = Annotations(idempotent=True)  # registry 쓰기 — 되돌릴 수 있고 재호출 안전

    registry.register(
        "start_pairing",
        "기기 페어링 모드를 시작한다 (현재 zigbee 지원). "
        "이후 wait_for_device로 새 기기를 감지한다.",
        StartPairingArgs,
        Annotations(),  # 켜져 있는 동안 아무 기기나 붙을 수 있다 — 멱등도 read-only도 아님
        start_pairing,
    )
    registry.register(
        "stop_pairing", "페어링 모드를 종료한다.", Empty, write, stop_pairing
    )
    registry.register(
        "check_new_devices",
        "페어링 시작 이후 감지된 새 기기 목록을 조회한다 (기다리지 않고 즉시 반환).",
        Empty,
        read,
        check_new_devices,
    )
    registry.register(
        "wait_for_device",
        "새 기기가 붙을 때까지 기다린다. phase가 interview_successful이면 등록 완료다.",
        WaitForDeviceArgs,
        read,
        wait_for_device,
    )
    registry.register(
        "set_device_name",
        "HA에서 기기 이름(name_by_user)을 바꾼다.",
        SetDeviceNameArgs,
        write,
        set_device_name,
    )
    registry.register(
        "set_entity_name",
        "엔티티의 발화용 이름/별칭을 정한다. 기존 이름과 겹치면 실패한다 — "
        "그때는 다른 이름을 사용자에게 제안하라.",
        SetEntityNameArgs,
        write,
        set_entity_name,
    )
    registry.register("list_areas", "영역(방) 목록을 조회한다.", Empty, read, list_areas)
    registry.register(
        "create_area",
        "새 영역(방)을 만든다. 사용자가 말한 장소가 없을 때 쓴다.",
        CreateAreaArgs,
        write,
        create_area,
    )
    registry.register(
        "assign_area",
        "엔티티 또는 기기를 영역(방)에 배정한다.",
        AssignAreaArgs,
        write,
        assign_area,
    )
