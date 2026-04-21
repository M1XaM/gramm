"""Brushing endpoints. Covers session upsert and daily aggregation."""


def post_session(client, *, date: str, slot: str, seconds: int):
    return client.post(
        "/brushing/sessions",
        json={"date": date, "slot": slot, "seconds": seconds},
    )


def test_post_session_creates_row(client):
    response = post_session(client, date="2026-04-21", slot="morning", seconds=125)
    assert response.status_code == 201
    body = response.json()
    assert body["date"] == "2026-04-21"
    assert body["slot"] == "morning"
    assert body["seconds"] == 125


def test_post_session_rejects_unknown_slot(client):
    response = post_session(client, date="2026-04-21", slot="afternoon", seconds=60)
    assert response.status_code == 422


def test_post_session_rejects_negative_seconds(client):
    response = post_session(client, date="2026-04-21", slot="morning", seconds=-1)
    assert response.status_code == 422


def test_post_session_upserts_same_slot(client):
    # Device can resend; last write wins for a given (date, slot).
    post_session(client, date="2026-04-21", slot="evening", seconds=60)
    response = post_session(client, date="2026-04-21", slot="evening", seconds=130)
    assert response.status_code == 201
    # Only one row for that date/slot should exist.
    listing = client.get("/brushing/sessions?from=2026-04-21&to=2026-04-21").json()
    evenings = [s for s in listing if s["slot"] == "evening"]
    assert len(evenings) == 1
    assert evenings[0]["seconds"] == 130


def test_get_sessions_filters_by_range(client):
    post_session(client, date="2026-04-01", slot="morning", seconds=100)
    post_session(client, date="2026-04-10", slot="morning", seconds=110)
    post_session(client, date="2026-04-20", slot="morning", seconds=120)

    response = client.get("/brushing/sessions?from=2026-04-05&to=2026-04-15")
    assert response.status_code == 200
    body = response.json()
    assert len(body) == 1
    assert body[0]["date"] == "2026-04-10"


def test_daily_aggregates_slots_per_date(client):
    post_session(client, date="2026-04-21", slot="morning", seconds=125)
    post_session(client, date="2026-04-21", slot="evening", seconds=95)
    post_session(client, date="2026-04-22", slot="morning", seconds=70)

    response = client.get("/brushing/daily?from=2026-04-21&to=2026-04-22")
    assert response.status_code == 200
    days = response.json()
    assert len(days) == 2
    by_date = {d["date"]: d for d in days}
    assert by_date["2026-04-21"]["morning_seconds"] == 125
    assert by_date["2026-04-21"]["evening_seconds"] == 95
    assert by_date["2026-04-22"]["morning_seconds"] == 70
    assert by_date["2026-04-22"]["evening_seconds"] is None


def test_daily_rejects_inverted_range(client):
    response = client.get("/brushing/daily?from=2026-04-22&to=2026-04-21")
    assert response.status_code == 422
