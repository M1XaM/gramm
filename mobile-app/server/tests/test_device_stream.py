"""WebSocket /device/stream — live device message stream.

Matches the mobile DeviceMessage shape from gramm-mobile/hooks/use-connection.ts:
  { ts: int (ms epoch), type: 'battery'|'loadcell'|'button'|'mic', value: number|bool }

The server-side stream is currently a simulator (no real device hardware). It
should emit messages periodically until the client disconnects.
"""

from __future__ import annotations


VALID_TYPES = {"battery", "loadcell", "button", "mic"}


def test_device_stream_sends_hello_then_messages(client):
    with client.websocket_connect("/device/stream") as ws:
        hello = ws.receive_json()
        assert hello["type"] == "hello"
        assert hello["status"] == "connected"

        msg = ws.receive_json()
        assert msg["type"] in VALID_TYPES
        assert "ts" in msg and isinstance(msg["ts"], int)
        assert "value" in msg


def test_device_stream_emits_multiple_messages(client):
    with client.websocket_connect("/device/stream") as ws:
        ws.receive_json()  # hello
        seen = [ws.receive_json() for _ in range(5)]
    for m in seen:
        assert m["type"] in VALID_TYPES
        if m["type"] == "button":
            assert isinstance(m["value"], bool)
        elif m["type"] == "battery":
            assert isinstance(m["value"], int)
            assert 0 <= m["value"] <= 100
        else:
            assert isinstance(m["value"], (int, float))


def test_device_stream_battery_within_bounds(client):
    with client.websocket_connect("/device/stream") as ws:
        ws.receive_json()  # hello
        for _ in range(40):
            m = ws.receive_json()
            if m["type"] == "battery":
                assert 0 <= m["value"] <= 100
