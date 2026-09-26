from __future__ import annotations

import json
import uuid
from datetime import UTC, datetime
from typing import Any

from sqlalchemy import create_engine, select
from sqlalchemy.orm import Session, sessionmaker

from models import Base, DeviceRecord, OutboxEvent, ProcessedEvent

SNAPSHOT_TOPIC = "jivi/ha/device/snapshot/v1"
REQUEST_TOPIC = "jivi/device/enrichment/requested/v1"
RESULT_TOPIC = "jivi/device/enrichment/completed/v1"
DEVICE_UPDATED_TOPIC = "jivi/device/updated/v1"


class DeviceStore:
    def __init__(self, database_url: str) -> None:
        self._engine = create_engine(
            database_url,
            connect_args={"check_same_thread": False} if database_url.startswith("sqlite") else {},
        )
        self._sessions = sessionmaker(self._engine, expire_on_commit=False)

    def initialize(self) -> None:
        Base.metadata.create_all(self._engine)

    def handle_event(self, topic: str, payload: dict[str, Any], language: str) -> bool:
        event_id = payload.get("event_id")
        if not isinstance(event_id, str) or not event_id:
            return False
        with self._sessions.begin() as session:
            if session.get(ProcessedEvent, event_id) is not None:
                return False
            if topic == SNAPSHOT_TOPIC:
                if not self._upsert_snapshot(session, payload, language):
                    return False
            elif topic == RESULT_TOPIC:
                self._apply_result(session, payload)
            else:
                return False
            session.add(ProcessedEvent(event_id=event_id))
        return True

    def _upsert_snapshot(
        self, session: Session, payload: dict[str, Any], language: str
    ) -> bool:
        instance_id = payload.get("ha_instance_id")
        device_id = payload.get("ha_device_id")
        version = payload.get("source_version")
        snapshot = payload.get("device")
        if not all(isinstance(v, str) and v for v in (instance_id, device_id, version)):
            return False
        if not isinstance(snapshot, dict):
            return False
        record = session.get(DeviceRecord, (instance_id, device_id))
        is_new_or_changed = record is None or record.source_version != version
        snapshot_json = json.dumps(snapshot, ensure_ascii=False)
        snapshot_changed = record is None or record.snapshot_json != snapshot_json
        if record is None:
            record = DeviceRecord(
                ha_instance_id=instance_id,
                ha_device_id=device_id,
                source_version=version,
                snapshot_json=json.dumps(snapshot, ensure_ascii=False),
            )
            session.add(record)
        else:
            record.snapshot_json = snapshot_json
            record.source_version = version

        if not is_new_or_changed:
            if snapshot_changed:
                self._enqueue_device_update(session, record)
            return snapshot_changed
        record.name_status = "pending"
        record.name_suggestion = None
        record.endpoint_suggestions_json = None
        record.name_error = None
        record.translation_status = "pending"
        record.translation_json = None
        record.translation_error = None
        for task in ("name_suggestion", "translation"):
            self._enqueue(
                session,
                REQUEST_TOPIC,
                {
                    "event_id": str(uuid.uuid4()),
                    "schema_version": 1,
                    "occurred_at": datetime.now(UTC).isoformat(),
                    "ha_instance_id": instance_id,
                    "ha_device_id": device_id,
                    "source_version": version,
                    "task": task,
                    "language": language,
                    "device": snapshot,
                },
            )
        self._enqueue_device_update(session, record)
        return True

    def _apply_result(self, session: Session, payload: dict[str, Any]) -> None:
        instance_id = payload.get("ha_instance_id")
        device_id = payload.get("ha_device_id")
        version = payload.get("source_version")
        task = payload.get("task")
        status = payload.get("status")
        if not all(isinstance(v, str) and v for v in (instance_id, device_id, version)):
            return
        record = session.get(DeviceRecord, (instance_id, device_id))
        if record is None or record.source_version != version or status not in {"succeeded", "failed"}:
            return
        error = payload.get("error")
        if task == "name_suggestion":
            record.name_status = status
            record.name_error = error if isinstance(error, str) else None
            suggestion = payload.get("name_suggestion")
            record.name_suggestion = suggestion if isinstance(suggestion, str) else None
            endpoint_suggestions = payload.get("endpoint_suggestions")
            record.endpoint_suggestions_json = (
                json.dumps(endpoint_suggestions, ensure_ascii=False)
                if isinstance(endpoint_suggestions, list)
                else None
            )
        elif task == "translation":
            record.translation_status = status
            record.translation_error = error if isinstance(error, str) else None
            translated = payload.get("translations")
            record.translation_json = (
                json.dumps(translated, ensure_ascii=False) if isinstance(translated, dict) else None
            )
        else:
            return
        self._enqueue_device_update(session, record)

    @staticmethod
    def _enqueue_device_update(session: Session, record: DeviceRecord) -> None:
        DeviceStore._enqueue(
            session,
            DEVICE_UPDATED_TOPIC,
            {
                "event_id": str(uuid.uuid4()),
                "schema_version": 1,
                "occurred_at": datetime.now(UTC).isoformat(),
                "ha_instance_id": record.ha_instance_id,
                "ha_device_id": record.ha_device_id,
                "source_version": record.source_version,
            },
        )

    @staticmethod
    def _enqueue(session: Session, topic: str, payload: dict[str, Any]) -> None:
        session.add(
            OutboxEvent(
                event_id=payload["event_id"],
                topic=topic,
                payload=json.dumps(payload, ensure_ascii=False),
            )
        )

    def pending_outbox(self, limit: int = 100) -> list[tuple[int, str, str]]:
        with self._sessions() as session:
            rows = session.scalars(
                select(OutboxEvent).where(OutboxEvent.published_at.is_(None)).order_by(OutboxEvent.id).limit(limit)
            ).all()
            return [(row.id, row.topic, row.payload) for row in rows]

    def mark_published(self, event_row_id: int) -> None:
        with self._sessions.begin() as session:
            row = session.get(OutboxEvent, event_row_id)
            if row is not None:
                row.published_at = datetime.now(UTC)

    def get_devices(self) -> list[dict[str, Any]]:
        with self._sessions() as session:
            rows = session.scalars(select(DeviceRecord).order_by(DeviceRecord.created_at)).all()
            return [self._serialize(row) for row in rows]

    def get_device(self, instance_id: str, device_id: str) -> dict[str, Any] | None:
        with self._sessions() as session:
            row = session.get(DeviceRecord, (instance_id, device_id))
            return self._serialize(row) if row is not None else None

    @staticmethod
    def _serialize(row: DeviceRecord) -> dict[str, Any]:
        return {
            "ha_instance_id": row.ha_instance_id,
            "ha_device_id": row.ha_device_id,
            "source_version": row.source_version,
            "device": json.loads(row.snapshot_json),
            "enrichment": {
                "name_suggestion": {
                    "status": row.name_status,
                    "value": row.name_suggestion,
                    "endpoints": json.loads(row.endpoint_suggestions_json)
                    if row.endpoint_suggestions_json
                    else [],
                    "error": row.name_error,
                },
                "translation": {
                    "status": row.translation_status,
                    "value": json.loads(row.translation_json) if row.translation_json else None,
                    "error": row.translation_error,
                },
            },
            "created_at": row.created_at.isoformat() if row.created_at else None,
            "updated_at": row.updated_at.isoformat() if row.updated_at else None,
        }
