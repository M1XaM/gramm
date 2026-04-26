"""Test fixtures. Each test gets a fresh in-memory SQLite + FastAPI TestClient."""

from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from app.db import Database, get_db
from app.main import create_app
from app.routes import device_stream


@pytest.fixture(autouse=True)
def _fast_stream(monkeypatch) -> None:
    # The /device/stream endpoint sleeps between sends in production. Tests
    # drain messages synchronously, so collapse the wait to keep them fast.
    monkeypatch.setattr(device_stream, "STREAM_INTERVAL_S", 0)


@pytest.fixture()
def db() -> Database:
    # ":memory:" is isolated per connection, so we build one DB and reuse it
    # in the override below.
    database = Database(":memory:")
    database.init_schema()
    return database


@pytest.fixture()
def client(db: Database) -> TestClient:
    app = create_app()
    app.dependency_overrides[get_db] = lambda: db
    return TestClient(app)
