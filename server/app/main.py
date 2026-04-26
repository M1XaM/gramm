"""FastAPI app factory. `create_app()` returns a fresh app so tests can
configure overrides per-instance."""

from __future__ import annotations

from fastapi import FastAPI

from app.routes.brushing import router as brushing_router
from app.routes.device_stream import router as device_stream_router
from app.schemas import HealthOut


def create_app() -> FastAPI:
    app = FastAPI(title="Gramm Server", version="0.1.0")

    @app.get("/health", response_model=HealthOut, tags=["meta"])
    def health() -> HealthOut:
        return HealthOut()

    app.include_router(brushing_router)
    app.include_router(device_stream_router)
    return app


app = create_app()
