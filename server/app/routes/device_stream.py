"""WebSocket endpoint that streams live device messages to subscribed mobile
clients. Messages match the mobile DeviceMessage shape (see
gramm-mobile/hooks/use-connection.ts).

Until real device hardware is wired in, this endpoint emits simulated readings
on a fixed cadence so the Dev Console has something to show. Replace
`_simulate_message` with a fan-out from a real ingestion path once the ESP32
firmware can push to the server.
"""

from __future__ import annotations

import asyncio
import random
import time
from typing import Literal

from fastapi import APIRouter, WebSocket, WebSocketDisconnect


router = APIRouter(tags=["device"])


MessageType = Literal["battery", "loadcell", "button", "mic"]

# Module-level so tests can monkeypatch to 0 for speed. Real clients get
# ~5 msg/s — enough to populate the Dev Console, low enough not to spam the
# WebSocket with redundant readings.
STREAM_INTERVAL_S = 0.2


def _now_ms() -> int:
    return int(time.time() * 1000)


def _simulate_message() -> dict:
    """Match the cadence/distribution of the original mobile mock so the UI
    behaves the same end-to-end (battery occasional, loadcell most common)."""
    r = random.random()
    if r < 0.10:
        return {"ts": _now_ms(), "type": "button", "value": random.random() < 0.5}
    if r < 0.25:
        return {"ts": _now_ms(), "type": "battery", "value": random.randint(60, 99)}
    if r < 0.55:
        return {"ts": _now_ms(), "type": "mic", "value": random.randint(0, 90)}
    grams = round((random.random() * 30 + random.random() * 200) * 10) / 10
    return {"ts": _now_ms(), "type": "loadcell", "value": grams}


@router.websocket("/device/stream")
async def device_stream(ws: WebSocket) -> None:
    await ws.accept()
    await ws.send_json({"type": "hello", "status": "connected", "ts": _now_ms()})
    try:
        while True:
            await ws.send_json(_simulate_message())
            await asyncio.sleep(STREAM_INTERVAL_S)
    except WebSocketDisconnect:
        return
