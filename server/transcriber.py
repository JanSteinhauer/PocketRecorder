"""Offline transcription via faster-whisper. The model loads once, lazily."""

import logging
from pathlib import Path

from faster_whisper import WhisperModel

import config

log = logging.getLogger(__name__)

_model: WhisperModel | None = None


def _get_model() -> WhisperModel:
    global _model
    if _model is None:
        log.info("Loading whisper model '%s' (first use only)...", config.WHISPER_MODEL)
        _model = WhisperModel(config.WHISPER_MODEL, device="auto", compute_type="auto")
    return _model


def transcribe(wav_path: Path) -> str:
    """Return the full transcript of a WAV file as plain text."""
    segments, info = _get_model().transcribe(
        str(wav_path),
        language=config.WHISPER_LANGUAGE,
        vad_filter=True,  # skip silence — pocket recordings have plenty
    )
    text = " ".join(segment.text.strip() for segment in segments).strip()
    log.info("Transcribed %s (%.1fs, lang=%s): %.60s...",
             wav_path.name, info.duration, info.language, text)
    return text
