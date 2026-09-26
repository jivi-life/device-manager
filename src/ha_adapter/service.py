"""HA clients, snapshot synchronization, and the temporarily retained MCP tool surface."""

from __future__ import annotations

import asyncio
import logging
from typing import Any

import httpx

from . import __version__
from .auth import ensure_token
from .config import Config
from .ha.mqtt import Z2mBridge
from .ha.rest import HaRest
from .ha.ws import HaWebSocket
from .matcher import RegistryIndex
from .mcp.asgi import McpApp
from .mcp.registry import ToolRegistry
from .tools import Context
from .tools import onboarding as onboarding_tools
from .tools import runtime as runtime_tools

log = logging.getLogger(__name__)


async def _publish_registry_snapshot(cfg: Config, ws: HaWebSocket, mqtt: Z2mBridge) -> bool:
    devices = await ws.device_registry_list()
    entities = await ws.entity_registry_list()
    entities_by_device: dict[str, list[dict[str, Any]]] = {}
    for entity in entities:
        device_id = entity.get("device_id")
        if device_id:
            entities_by_device.setdefault(str(device_id), []).append(entity)
    published = True
    for source in devices:
        device_id = source.get("id")
        if not device_id:
            continue
        attached = []
        for entity in entities_by_device.get(str(device_id), []):
            attached.append({
                "entity_id": entity.get("entity_id"),
                "name": entity.get("name") or entity.get("original_name"),
                "domain": str(entity.get("entity_id", "")).split(".", 1)[0],
                "device_class": entity.get("device_class"),
            })
        snapshot = {
            "id": str(device_id),
            "name": source.get("name_by_user") or source.get("name"),
            "manufacturer": source.get("manufacturer"),
            "model": source.get("model"),
            "model_id": source.get("model_id"),
            "sw_version": source.get("sw_version"),
            "identifiers": source.get("identifiers", []),
            "connections": source.get("connections", []),
            "entities": attached,
        }
        published = mqtt.publish_device_snapshot(cfg.ha_instance_id, snapshot) and published
    return published


async def _registry_event_publisher(cfg: Config, ws: HaWebSocket, mqtt: Z2mBridge) -> None:
    changed = asyncio.Event()

    async def on_event(event: dict[str, Any]) -> None:
        if event.get("event_type") in {"device_registry_updated", "entity_registry_updated"}:
            changed.set()

    ws.add_event_handler(on_event)
    while True:
        try:
            # Reconnect and restore subscriptions if HA closed the WS connection.
            await ws.subscribe_registry_events()
            changed.clear()
            await asyncio.sleep(0.5)  # registry bursts settle together
            while not await _publish_registry_snapshot(cfg, ws, mqtt):
                log.info("MQTT is not ready; retrying HA device snapshot")
                await asyncio.sleep(5)
            await asyncio.wait_for(changed.wait(), timeout=60)
        except TimeoutError:
            # Periodic full snapshot also repairs missed events and stale WS subscriptions.
            continue
        except Exception:
            log.exception("Could not publish Home Assistant registry snapshot")
            await asyncio.sleep(5)


class HaToolRuntime:
    """HA-facing clients and the legacy MCP tool surface, hosted by device-manager."""

    def __init__(self, cfg: Config) -> None:
        self.cfg = cfg
        self.http: httpx.AsyncClient | None = None
        self.ws: HaWebSocket | None = None
        self.mqtt: Z2mBridge | None = None
        self.registry_task: asyncio.Task[None] | None = None
        self.app: McpApp | None = None

    async def start(self) -> None:
        self.http = httpx.AsyncClient(timeout=15.0)
        try:
            await self._start_clients()
        except Exception:
            await self.close()
            raise

    async def _start_clients(self) -> None:
        assert self.http is not None
        cfg = self.cfg
        token = await ensure_token(self.http, cfg.ha_url, cfg.env_file)

        rest = HaRest(self.http, cfg.ha_url, token)
        ws = HaWebSocket(cfg.ha_url, token)
        mqtt = Z2mBridge(cfg.mqtt_host, cfg.mqtt_port, cfg.z2m_base_topic)
        self.ws = ws
        self.mqtt = mqtt
        ctx = Context(rest=rest, ws=ws, mqtt=mqtt, index=RegistryIndex(rest, ws))

        registry = ToolRegistry()
        if "runtime" in cfg.profiles:
            runtime_tools.register(registry, ctx)
        await mqtt.start()
        self.registry_task = asyncio.create_task(
            _registry_event_publisher(cfg, ws, mqtt), name="ha-registry-publisher"
        )
        if "onboarding" in cfg.profiles:
            onboarding_tools.register(registry, ctx)

        self.app = McpApp(registry, server_name="ha-tool-service", server_version=__version__)
        log.info(
            "HA MCP 준비: profiles=%s, tools=%d",
            ",".join(sorted(cfg.profiles)),
            len(registry.list_tools()),
        )

    async def close(self) -> None:
        if self.registry_task is not None:
            self.registry_task.cancel()
            await asyncio.gather(self.registry_task, return_exceptions=True)
            self.registry_task = None
        if self.ws is not None:
            await self.ws.close()
            self.ws = None
        if self.mqtt is not None:
            await self.mqtt.stop()
            self.mqtt = None
        if self.http is not None:
            await self.http.aclose()
            self.http = None
