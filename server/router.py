"""Decides what happens with a transcript: plain note vs. quick command.

Command clips (filename starts with "cmd_") are matched against keyword
rules. Add your own rules to COMMAND_RULES — first match wins.
"""

import logging
import re
from datetime import datetime
from pathlib import Path

import config

log = logging.getLogger(__name__)


# ---------------------------------------------------------------- commands

def _append_line(filename: str, line: str) -> str:
    path = config.NOTES_DIR / filename
    with path.open("a", encoding="utf-8") as f:
        f.write(f"- [ ] {line}  ({datetime.now():%Y-%m-%d %H:%M})\n")
    return f"added to {filename}"

# (regex on the transcript, handler taking the rest of the sentence)
COMMAND_RULES = [
    (re.compile(r"^\s*(shopping|einkauf(en|sliste)?)[,:.]?\s*", re.I),
     lambda rest: _append_line("shopping-list.md", rest)),
    (re.compile(r"^\s*(to.?do|task|aufgabe)[,:.]?\s*", re.I),
     lambda rest: _append_line("todo.md", rest)),
    (re.compile(r"^\s*(idea|idee)[,:.]?\s*", re.I),
     lambda rest: _append_line("ideas.md", rest)),
]


def _handle_command(text: str) -> str:
    for pattern, handler in COMMAND_RULES:
        match = pattern.match(text)
        if match:
            return handler(text[match.end():].strip())
    # No rule matched: keep it, don't lose it.
    return _append_line("commands-unrouted.md", text)


# ------------------------------------------------------------------- notes

def _save_note(text: str, source_name: str) -> str:
    stamp = datetime.now()
    note_path = config.NOTES_DIR / f"note_{stamp:%Y%m%d_%H%M%S}.md"
    note_path.write_text(
        f"# Voice note — {stamp:%Y-%m-%d %H:%M}\n\n{text}\n\n"
        f"*audio: {source_name}*\n",
        encoding="utf-8",
    )
    return f"saved {note_path.name}"


# --------------------------------------------------------------- entry point

def route(text: str, source: Path) -> str:
    """Route a finished transcript. Returns a short human-readable outcome."""
    if not text:
        return "empty transcript, skipped"

    is_command = source.name.lower().startswith("cmd_")
    outcome = _handle_command(text) if is_command else _save_note(text, source.name)
    log.info("%s -> %s", source.name, outcome)
    return outcome
