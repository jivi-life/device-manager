"""Create Jivi device and event tables."""

from typing import Sequence

from alembic import op
import sqlalchemy as sa

revision: str = "0001_device_state"
down_revision: str | None = None
branch_labels: str | Sequence[str] | None = None
depends_on: str | Sequence[str] | None = None


def upgrade() -> None:
    op.create_table(
        "devices",
        sa.Column("ha_instance_id", sa.String(length=128), nullable=False),
        sa.Column("ha_device_id", sa.String(length=128), nullable=False),
        sa.Column("source_version", sa.String(length=128), nullable=False),
        sa.Column("snapshot_json", sa.Text(), nullable=False),
        sa.Column("name_status", sa.String(length=24), nullable=False),
        sa.Column("name_suggestion", sa.Text(), nullable=True),
        sa.Column("endpoint_suggestions_json", sa.Text(), nullable=True),
        sa.Column("name_error", sa.Text(), nullable=True),
        sa.Column("translation_status", sa.String(length=24), nullable=False),
        sa.Column("translation_json", sa.Text(), nullable=True),
        sa.Column("translation_error", sa.Text(), nullable=True),
        sa.Column("created_at", sa.DateTime(timezone=True), server_default=sa.func.now()),
        sa.Column("updated_at", sa.DateTime(timezone=True), server_default=sa.func.now()),
        sa.PrimaryKeyConstraint("ha_instance_id", "ha_device_id"),
    )
    op.create_table(
        "processed_events",
        sa.Column("event_id", sa.String(length=128), nullable=False),
        sa.Column("processed_at", sa.DateTime(timezone=True), server_default=sa.func.now()),
        sa.PrimaryKeyConstraint("event_id"),
    )
    op.create_table(
        "outbox_events",
        sa.Column("id", sa.Integer(), autoincrement=True, nullable=False),
        sa.Column("event_id", sa.String(length=128), nullable=False),
        sa.Column("topic", sa.String(length=256), nullable=False),
        sa.Column("payload", sa.Text(), nullable=False),
        sa.Column("created_at", sa.DateTime(timezone=True), server_default=sa.func.now()),
        sa.Column("published_at", sa.DateTime(timezone=True), nullable=True),
        sa.PrimaryKeyConstraint("id"),
        sa.UniqueConstraint("event_id"),
    )


def downgrade() -> None:
    op.drop_table("outbox_events")
    op.drop_table("processed_events")
    op.drop_table("devices")
