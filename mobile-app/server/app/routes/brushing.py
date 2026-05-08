"""Brushing session endpoints: upsert one session, list a range, aggregate daily."""

from __future__ import annotations

from datetime import date as date_t

from fastapi import APIRouter, Depends, HTTPException, Query, status

from app.db import Database, get_db
from app.schemas import DailyOut, SessionIn, SessionOut


router = APIRouter(prefix="/brushing", tags=["brushing"])


@router.post(
    "/sessions",
    response_model=SessionOut,
    status_code=status.HTTP_201_CREATED,
)
def upsert_session(payload: SessionIn, db: Database = Depends(get_db)) -> SessionOut:
    """Create or replace a (date, slot) session. Last write wins — the device
    may resend after a dropped connection."""
    with db.transaction() as cur:
        cur.execute(
            """
            INSERT INTO brushing_sessions (date, slot, seconds, updated_at)
            VALUES (?, ?, ?, datetime('now'))
            ON CONFLICT(date, slot) DO UPDATE SET
                seconds = excluded.seconds,
                updated_at = excluded.updated_at
            """,
            (payload.date.isoformat(), payload.slot, payload.seconds),
        )
    return SessionOut(date=payload.date, slot=payload.slot, seconds=payload.seconds)


@router.get("/sessions", response_model=list[SessionOut])
def list_sessions(
    from_: date_t = Query(alias="from"),
    to: date_t = Query(),
    db: Database = Depends(get_db),
) -> list[SessionOut]:
    if to < from_:
        raise HTTPException(status_code=422, detail="`to` must be on or after `from`.")
    with db.cursor() as cur:
        cur.execute(
            """
            SELECT date, slot, seconds
            FROM brushing_sessions
            WHERE date BETWEEN ? AND ?
            ORDER BY date ASC, slot ASC
            """,
            (from_.isoformat(), to.isoformat()),
        )
        rows = cur.fetchall()
    return [SessionOut(date=r["date"], slot=r["slot"], seconds=r["seconds"]) for r in rows]


@router.get("/daily", response_model=list[DailyOut])
def list_daily(
    from_: date_t = Query(alias="from"),
    to: date_t = Query(),
    db: Database = Depends(get_db),
) -> list[DailyOut]:
    if to < from_:
        raise HTTPException(status_code=422, detail="`to` must be on or after `from`.")
    with db.cursor() as cur:
        cur.execute(
            """
            SELECT date,
                   MAX(CASE WHEN slot = 'morning' THEN seconds END) AS morning_seconds,
                   MAX(CASE WHEN slot = 'evening' THEN seconds END) AS evening_seconds
            FROM brushing_sessions
            WHERE date BETWEEN ? AND ?
            GROUP BY date
            ORDER BY date ASC
            """,
            (from_.isoformat(), to.isoformat()),
        )
        rows = cur.fetchall()
    return [
        DailyOut(
            date=r["date"],
            morning_seconds=r["morning_seconds"],
            evening_seconds=r["evening_seconds"],
        )
        for r in rows
    ]
