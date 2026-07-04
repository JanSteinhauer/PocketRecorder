"""Pocket Recorder server: receives WAVs from the ESP32, transcribes offline,
files the result as notes / list entries.

Run:  uvicorn app:app --host 0.0.0.0 --port 8756
      (or simply: python app.py)
"""

import logging
import re
import shutil
from datetime import datetime
from pathlib import Path

from fastapi import BackgroundTasks, FastAPI, Header, Request

import config
import router
import transcriber

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("pocket-recorder")

config.ensure_dirs()
app = FastAPI(title="Pocket Recorder")

_SAFE_NAME = re.compile(r"[^A-Za-z0-9._-]")


def _sanitize(name: str) -> str:
    name = _SAFE_NAME.sub("_", Path(name).name)
    return name or f"upload_{datetime.now():%Y%m%d_%H%M%S}.wav"


def _process(wav_path: Path) -> None:
    """Background job: transcribe, route, archive the audio."""
    try:
        text = transcriber.transcribe(wav_path)
        router.route(text, wav_path)
        shutil.move(str(wav_path), config.AUDIO_ARCHIVE_DIR / wav_path.name)
    except Exception:
        log.exception("Failed to process %s (file kept in inbox)", wav_path.name)


@app.get("/health")
def health() -> dict:
    return {"status": "ok"}


@app.post("/upload")
async def upload(
    request: Request,
    background: BackgroundTasks,
    x_filename: str = Header(default="recording.wav"),
) -> dict:
    body = await request.body()
    if len(body) < 100:
        return {"status": "error", "detail": "body too small"}

    path = config.INBOX_DIR / _sanitize(x_filename)
    path.write_bytes(body)
    log.info("Received %s (%.1f kB)", path.name, len(body) / 1024)

    background.add_task(_process, path)
    return {"status": "ok", "file": path.name}


if __name__ == "__main__":
    import uvicorn

    uvicorn.run(app, host=config.HOST, port=config.PORT)
