"""매처 — 발화 이름 → 엔티티 해석. HA helpers/intent.py의
async_match_targets에 해당하는 부분을 우리가 갖는다.

원칙:
  - 프로그램 경로는 entity_id만 쓴다. 이름 문자열 매칭은 음성 입력 해석에서만.
  - 이름이 겹치면 즉시 실패하는 HA(DUPLICATE_NAME)와 달리, 후보 목록을 돌려주고
    상위(SLM)가 확인·재질의 루프를 돌게 한다 — STT는 동음이의어를 흔히 뱉는다.
  - 명명 시점에 유일성을 강제한다(check_name_conflicts). 여기서 안 막으면
    나중에 제어가 조용히 깨진다.
"""

from __future__ import annotations

import re
import time
from dataclasses import dataclass, field
from typing import Any, Literal

from .ha.rest import HaRest
from .ha.ws import HaWebSocket
from ha_adapter.result import ResultCode, ToolError

# registry 스냅샷 TTL. 우리가 쓴 뒤에는 invalidate()로 즉시 갱신하므로
# 이 값은 외부 변경(HA UI 등)의 반영 지연 상한일 뿐이다.
_TTL_SECONDS = 10.0


def normalize(text: str) -> str:
    """비교용 정규화 — casefold + 공백 정리. 한글은 그대로 둔다."""
    return re.sub(r"\s+", " ", text).strip().casefold()


@dataclass
class EntityInfo:
    entity_id: str
    name: str  # 발화용 대표 이름 (registry name > original_name > entity_id)
    aliases: list[str]
    area_id: str | None
    device_id: str | None
    domain: str
    disabled: bool
    hidden: bool
    category: str | None  # None | "config" | "diagnostic"


@dataclass
class AreaInfo:
    area_id: str
    name: str
    aliases: list[str]
    floor_id: str | None


@dataclass
class DeviceInfo:
    device_id: str
    name: str  # name_by_user > name
    area_id: str | None


@dataclass
class Snapshot:
    entities: dict[str, EntityInfo] = field(default_factory=dict)
    areas: dict[str, AreaInfo] = field(default_factory=dict)
    devices: dict[str, DeviceInfo] = field(default_factory=dict)
    floors: dict[str, str] = field(default_factory=dict)  # floor_id -> name


@dataclass
class Candidate:
    entity_id: str
    name: str
    area: str | None
    domain: str


@dataclass
class MatchResult:
    status: Literal["matched", "duplicate", "no_match"]
    candidates: list[Candidate]
    suggestions: list[Candidate]  # no_match일 때 부분 일치 후보


class RegistryIndex:
    """WS registry + REST states 스냅샷. TTL 캐시 + 쓰기 후 명시적 invalidate."""

    def __init__(self, rest: HaRest, ws: HaWebSocket) -> None:
        self._rest = rest
        self._ws = ws
        self._snapshot: Snapshot | None = None
        self._fetched_at = 0.0

    def invalidate(self) -> None:
        self._snapshot = None

    async def get(self) -> Snapshot:
        now = time.monotonic()
        if self._snapshot is not None and now - self._fetched_at < _TTL_SECONDS:
            return self._snapshot

        entities = await self._ws.entity_registry_list()
        devices = await self._ws.device_registry_list()
        areas = await self._ws.area_registry_list()
        floors = await self._ws.floor_registry_list()
        states = await self._rest.get_states()

        snap = Snapshot()
        snap.floors = {f["floor_id"]: f.get("name", "") for f in floors}
        for a in areas:
            snap.areas[a["area_id"]] = AreaInfo(
                area_id=a["area_id"],
                name=a.get("name", ""),
                aliases=list(a.get("aliases") or []),
                floor_id=a.get("floor_id"),
            )
        for d in devices:
            snap.devices[d["id"]] = DeviceInfo(
                device_id=d["id"],
                name=d.get("name_by_user") or d.get("name") or d["id"],
                area_id=d.get("area_id"),
            )
        # friendly_name은 registry가 아니라 state attribute에 있다.
        friendly = {
            s["entity_id"]: (s.get("attributes") or {}).get("friendly_name")
            for s in states
        }
        for e in entities:
            entity_id = e["entity_id"]
            name = (
                e.get("name")
                or friendly.get(entity_id)
                or e.get("original_name")
                or entity_id
            )
            # 엔티티에 area가 없으면 소속 기기의 area를 상속한다 (HA와 동일 규칙).
            area_id = e.get("area_id")
            if not area_id and (dev := snap.devices.get(e.get("device_id") or "")):
                area_id = dev.area_id
            snap.entities[entity_id] = EntityInfo(
                entity_id=entity_id,
                name=str(name),
                aliases=list(e.get("aliases") or []),
                area_id=area_id,
                device_id=e.get("device_id"),
                domain=entity_id.split(".", 1)[0],
                disabled=e.get("disabled_by") is not None,
                hidden=e.get("hidden_by") is not None,
                category=e.get("entity_category"),
            )
        # registry에 없는 엔티티(수동 YAML 등)도 states에서 보충한다.
        for s in states:
            entity_id = s["entity_id"]
            if entity_id not in snap.entities:
                snap.entities[entity_id] = EntityInfo(
                    entity_id=entity_id,
                    name=str(friendly.get(entity_id) or entity_id),
                    aliases=[],
                    area_id=None,
                    device_id=None,
                    domain=entity_id.split(".", 1)[0],
                    disabled=False,
                    hidden=False,
                    category=None,
                )

        self._snapshot = snap
        self._fetched_at = now
        return snap

    # ------------------------------------------------------------------
    # 해석
    # ------------------------------------------------------------------

    async def resolve_area(self, name_or_id: str) -> AreaInfo | None:
        """영역 이름/별칭/id → AreaInfo. 없으면 None."""
        snap = await self.get()
        if area := snap.areas.get(name_or_id):
            return area
        wanted = normalize(name_or_id)
        for area in snap.areas.values():
            if normalize(area.name) == wanted or any(
                normalize(al) == wanted for al in area.aliases
            ):
                return area
        return None

    async def match(
        self,
        name: str,
        domain: str | None = None,
        area: str | None = None,
    ) -> MatchResult:
        snap = await self.get()
        wanted = normalize(name)

        area_id: str | None = None
        if area:
            area_info = await self.resolve_area(area)
            if area_info is None:
                return MatchResult(status="no_match", candidates=[], suggestions=[])
            area_id = area_info.area_id

        def to_candidate(e: EntityInfo) -> Candidate:
            area_name = snap.areas[e.area_id].name if e.area_id in snap.areas else None
            return Candidate(entity_id=e.entity_id, name=e.name, area=area_name, domain=e.domain)

        def passes_filter(e: EntityInfo) -> bool:
            if e.disabled:
                return False
            if domain and e.domain != domain:
                return False
            if area_id and e.area_id != area_id:
                return False
            return True

        # 기기 이름 매칭은 필터 후 주(비진단) 엔티티가 하나뿐인 기기로 제한한다.
        # 그렇지 않으면 엔티티 여러 개짜리 기기는 자기 기기 이름으로 항상 duplicate가 된다.
        primary_of_device: dict[str, str] = {}
        device_primary_count: dict[str, int] = {}
        for e in snap.entities.values():
            if e.device_id and passes_filter(e) and e.category is None:
                device_primary_count[e.device_id] = device_primary_count.get(e.device_id, 0) + 1
                primary_of_device[e.device_id] = e.entity_id

        exact: list[Candidate] = []
        partial: list[Candidate] = []
        for e in snap.entities.values():
            if not passes_filter(e):
                continue
            names = [normalize(e.name), *(normalize(al) for al in e.aliases)]
            if (
                e.device_id
                and device_primary_count.get(e.device_id) == 1
                and primary_of_device.get(e.device_id) == e.entity_id
                and (dev := snap.devices.get(e.device_id))
            ):
                names.append(normalize(dev.name))
            if wanted in names:
                exact.append(to_candidate(e))
            elif any(wanted in n for n in names if n):
                partial.append(to_candidate(e))

        if len(exact) == 1:
            return MatchResult(status="matched", candidates=exact, suggestions=[])
        if len(exact) > 1:
            return MatchResult(status="duplicate", candidates=exact, suggestions=[])
        return MatchResult(status="no_match", candidates=[], suggestions=partial[:5])

    async def check_name_conflicts(
        self, proposed: str, exclude_entity_id: str | None = None
    ) -> list[dict[str, Any]]:
        """제안된 발화용 이름이 기존 이름/별칭과 충돌하는지. 충돌 목록을 돌려준다."""
        snap = await self.get()
        wanted = normalize(proposed)
        conflicts: list[dict[str, Any]] = []
        for e in snap.entities.values():
            if e.entity_id == exclude_entity_id or e.disabled:
                continue
            if normalize(e.name) == wanted or any(normalize(al) == wanted for al in e.aliases):
                conflicts.append({"entity_id": e.entity_id, "name": e.name})
        return conflicts

    async def require_entity(self, entity_id: str) -> EntityInfo:
        snap = await self.get()
        if entity := snap.entities.get(entity_id):
            return entity
        raise ToolError(
            ResultCode.ENTITY_NOT_FOUND,
            f"엔티티가 없다: {entity_id} — resolve_name으로 먼저 entity_id를 확인하라",
        )
