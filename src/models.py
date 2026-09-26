from __future__ import annotations

from datetime import datetime

from sqlalchemy import DateTime, Integer, String, Text, func
from sqlalchemy.orm import DeclarativeBase, Mapped, mapped_column


class Base(DeclarativeBase):
    pass


class DeviceRecord(Base):
    __tablename__ = "devices"

    ha_instance_id: Mapped[str] = mapped_column(String(128), primary_key=True)
    ha_device_id: Mapped[str] = mapped_column(String(128), primary_key=True)
    source_version: Mapped[str] = mapped_column(String(128), nullable=False)
    snapshot_json: Mapped[str] = mapped_column(Text, nullable=False)
    name_status: Mapped[str] = mapped_column(String(24), nullable=False, default="pending")
    name_suggestion: Mapped[str | None] = mapped_column(Text)
    endpoint_suggestions_json: Mapped[str | None] = mapped_column(Text)
    name_error: Mapped[str | None] = mapped_column(Text)
    translation_status: Mapped[str] = mapped_column(String(24), nullable=False, default="pending")
    translation_json: Mapped[str | None] = mapped_column(Text)
    translation_error: Mapped[str | None] = mapped_column(Text)
    created_at: Mapped[datetime] = mapped_column(DateTime(timezone=True), server_default=func.now())
    updated_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), server_default=func.now(), onupdate=func.now()
    )


class ProcessedEvent(Base):
    __tablename__ = "processed_events"

    event_id: Mapped[str] = mapped_column(String(128), primary_key=True)
    processed_at: Mapped[datetime] = mapped_column(DateTime(timezone=True), server_default=func.now())


class OutboxEvent(Base):
    __tablename__ = "outbox_events"

    id: Mapped[int] = mapped_column(Integer, primary_key=True, autoincrement=True)
    event_id: Mapped[str] = mapped_column(String(128), unique=True, nullable=False)
    topic: Mapped[str] = mapped_column(String(256), nullable=False)
    payload: Mapped[str] = mapped_column(Text, nullable=False)
    created_at: Mapped[datetime] = mapped_column(DateTime(timezone=True), server_default=func.now())
    published_at: Mapped[datetime | None] = mapped_column(DateTime(timezone=True))
