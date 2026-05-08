"""Thin SQLite wrapper. No ORM — the data model is tiny.

A `Database` holds one long-lived connection; FastAPI uses `get_db()` as a
dependency so tests can swap in an in-memory instance.
"""

from __future__ import annotations

import sqlite3
from contextlib import contextmanager
from typing import Iterator


SCHEMA = """
CREATE TABLE IF NOT EXISTS brushing_sessions (
    date    TEXT NOT NULL,           -- ISO YYYY-MM-DD
    slot    TEXT NOT NULL,           -- 'morning' | 'evening'
    seconds INTEGER NOT NULL,
    updated_at TEXT NOT NULL DEFAULT (datetime('now')),
    PRIMARY KEY (date, slot)
);
"""


class Database:
    def __init__(self, path: str) -> None:
        # check_same_thread=False lets FastAPI's threadpool dispatchers share
        # the connection. We guard mutations with transactions below.
        self._conn = sqlite3.connect(path, check_same_thread=False)
        self._conn.row_factory = sqlite3.Row
        self._conn.execute("PRAGMA foreign_keys = ON")

    def init_schema(self) -> None:
        with self.transaction() as cur:
            cur.executescript(SCHEMA)

    @contextmanager
    def transaction(self) -> Iterator[sqlite3.Cursor]:
        cur = self._conn.cursor()
        try:
            yield cur
            self._conn.commit()
        except Exception:
            self._conn.rollback()
            raise
        finally:
            cur.close()

    @contextmanager
    def cursor(self) -> Iterator[sqlite3.Cursor]:
        cur = self._conn.cursor()
        try:
            yield cur
        finally:
            cur.close()

    def close(self) -> None:
        self._conn.close()


_default: Database | None = None


def get_db() -> Database:
    """Default dependency. Tests override this via `app.dependency_overrides`."""
    global _default
    if _default is None:
        _default = Database("data/gramm.db")
        _default.init_schema()
    return _default
