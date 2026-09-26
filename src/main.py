from __future__ import annotations

import asyncio
from pathlib import Path

from alembic import command
from alembic.config import Config as AlembicConfig

from config import Settings
from service import run


def main() -> None:
    settings = Settings.from_environment()
    project_root = Path(__file__).resolve().parents[1]
    alembic_cfg = AlembicConfig(str(project_root / "alembic.ini"))
    alembic_cfg.set_main_option("script_location", str(project_root / "migrations"))
    alembic_cfg.set_main_option("sqlalchemy.url", settings.database_url.replace("%", "%%"))
    command.upgrade(alembic_cfg, "head")
    asyncio.run(run(settings))


if __name__ == "__main__":
    main()
