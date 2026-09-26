from __future__ import annotations

import asyncio
import logging
import socket

import uvicorn

from api import PortRouter, create_app
from config import Settings
from events import EventHub
from ha_adapter.config import Config as HaConfig
from ha_adapter.service import HaToolRuntime
from mqtt_bus import MqttBus
from store import DeviceStore

log = logging.getLogger(__name__)


async def run(settings: Settings) -> None:
    logging.basicConfig(
        level=logging.INFO, format="%(asctime)s %(levelname)s %(name)s: %(message)s"
    )
    ha_config = HaConfig.from_env()
    store = DeviceStore(settings.database_url)
    store.initialize()
    events = EventHub()
    bus = MqttBus(
        settings.mqtt_host,
        settings.mqtt_port,
        settings.mqtt_client_id,
        store,
        events,
        settings.insight_language,
    )
    bus.start()
    consumer = asyncio.create_task(bus.process_messages(), name="mqtt-consumer")
    publisher = asyncio.create_task(bus.publish_outbox(), name="mqtt-outbox")
    ha_runtime = HaToolRuntime(ha_config)
    listeners: list[socket.socket] = []
    try:
        await ha_runtime.start()
        if ha_runtime.app is None:
            raise RuntimeError("HA MCP app was not initialized")
        app = PortRouter(
            create_app(store, events),
            ha_runtime.app,
            api_port=settings.bind_port,
            mcp_port=ha_config.bind_port,
        )
        listeners = _create_listeners(
            (settings.bind_host, settings.bind_port),
            (ha_config.bind_host, ha_config.bind_port),
        )
        server = uvicorn.Server(
            uvicorn.Config(
                app,
                host=settings.bind_host,
                port=settings.bind_port,
                log_level="warning",
            )
        )
        log.info(
            "Jivi Device Manager listening: HTTP %s:%d, MCP %s:%d",
            settings.bind_host,
            settings.bind_port,
            ha_config.bind_host,
            ha_config.bind_port,
        )
        await server.serve(sockets=listeners)
    finally:
        for listener in listeners:
            listener.close()
        consumer.cancel()
        publisher.cancel()
        await asyncio.gather(consumer, publisher, return_exceptions=True)
        await bus.stop()
        await ha_runtime.close()


def _create_listeners(*endpoints: tuple[str, int]) -> list[socket.socket]:
    if (
        len(set(endpoints)) != len(endpoints)
        or len({port for _, port in endpoints}) != len(endpoints)
    ):
        raise ValueError("Device API and MCP must use distinct ports")
    listeners: list[socket.socket] = []
    try:
        for host, port in endpoints:
            listener = socket.create_server((host, port), reuse_port=False)
            listener.setblocking(False)
            listeners.append(listener)
    except Exception:
        for listener in listeners:
            listener.close()
        raise
    return listeners
