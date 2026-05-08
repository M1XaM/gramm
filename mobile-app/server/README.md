# Gramm Server

Python + FastAPI + SQLite backend for the Gramm device / mobile app, per `SPECS.md`.

## Quick start

```bash
cd server
python -m venv .venv
# Windows: .venv\Scripts\activate
# macOS/Linux: source .venv/bin/activate
pip install -r requirements.txt
pytest               # run the test suite
uvicorn app.main:app --reload   # dev server on http://127.0.0.1:8000
```

Interactive docs: `http://127.0.0.1:8000/docs`.

## Endpoints so far

| Method | Path                                    | Purpose                                          |
|--------|-----------------------------------------|--------------------------------------------------|
| GET    | `/health`                               | liveness probe                                   |
| POST   | `/brushing/sessions`                    | create or overwrite one `(date, slot)` session   |
| GET    | `/brushing/sessions?from=YYYY-MM-DD&to=…` | list sessions in a date range                   |
| GET    | `/brushing/daily?from=YYYY-MM-DD&to=…`  | aggregate by date (morning_seconds / evening_seconds per day) |
| WS     | `/device/stream`                        | live device message feed for the mobile Dev Console (currently a simulator) |

## Data

SQLite file at `data/gramm.db` (created on first run, gitignored). One table:

```
brushing_sessions(date TEXT, slot TEXT, seconds INT, updated_at TEXT, PK(date, slot))
```

`slot` is `'morning'` or `'evening'`. Repeated POSTs for the same `(date, slot)`
overwrite — the device may resend after a dropped connection.

## Not yet implemented

- Real device fan-out for `/device/stream` (currently emits simulated readings).
- Device auth / registration.
- Mobile uses `EXPO_PUBLIC_API_URL` to point at this server; default is
  `http://localhost:8000`.
