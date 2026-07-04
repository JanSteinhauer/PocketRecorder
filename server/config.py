"""Central configuration. Every value can be overridden via environment variable."""

import os
from pathlib import Path

# Where transcribed notes end up (your notes folder).
NOTES_DIR = Path(os.getenv("PR_NOTES_DIR", r"C:\Users\s432224\Documents\AINotes\VoiceNotes"))

# Raw audio is kept here after transcription (delete if you don't want archives).
AUDIO_ARCHIVE_DIR = NOTES_DIR / "audio"

# Incoming uploads land here before processing.
INBOX_DIR = NOTES_DIR / "_inbox"

# faster-whisper model: tiny / base / small / medium / large-v3.
# "small" is a good speed/quality balance on CPU; use "base" on weak machines.
WHISPER_MODEL = os.getenv("PR_WHISPER_MODEL", "small")
WHISPER_LANGUAGE = os.getenv("PR_WHISPER_LANGUAGE") or None  # None = auto-detect

HOST = os.getenv("PR_HOST", "0.0.0.0")
PORT = int(os.getenv("PR_PORT", "8756"))


def ensure_dirs() -> None:
    for d in (NOTES_DIR, AUDIO_ARCHIVE_DIR, INBOX_DIR):
        d.mkdir(parents=True, exist_ok=True)
