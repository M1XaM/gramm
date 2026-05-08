"""Request / response shapes. Kept in sync with the mobile client's
`BrushingDay` (gramm-mobile/lib/mock-brushing.ts)."""

from __future__ import annotations

from datetime import date as date_t
from typing import Literal

from pydantic import BaseModel, Field


Slot = Literal["morning", "evening"]


class SessionIn(BaseModel):
    date: date_t
    slot: Slot
    seconds: int = Field(ge=0, le=24 * 60 * 60)


class SessionOut(BaseModel):
    date: date_t
    slot: Slot
    seconds: int


class DailyOut(BaseModel):
    date: date_t
    morning_seconds: int | None = None
    evening_seconds: int | None = None


class HealthOut(BaseModel):
    status: Literal["ok"] = "ok"
