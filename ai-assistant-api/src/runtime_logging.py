#########################################################
# File: runtime_logging.py
# Date: 2026-12-19
# Author: Morsomus
# Copyright: see /LICENSE
# Description: Shares runtime logging between voice requests and the text CLI
#########################################################

import logging
from logging.handlers import RotatingFileHandler
import os
from pathlib import Path
import sys

#####################################################################

def log_path() -> Path:
    if os.name == "nt":
        root = Path(os.environ.get("LOCALAPPDATA", Path.home() / "AppData" / "Local"))
        return root / "Lymalink" / "logs" / "lymalink-ai-assistant.log"

    # Relative XDG state paths must not redirect logs into the working directory.
    root = Path(os.environ.get("XDG_STATE_HOME", Path.home() / ".local" / "state"))
    if not root.is_absolute():
        root = Path.home() / ".local" / "state"
    return root / "lymalink" / "lymalink-ai-assistant.log"

#####################################################################

class RedactingFormatter(logging.Formatter):
    def __init__(self) -> None:
        super().__init__("%(asctime)s %(levelname)s %(message)s")
        self.api_keys = ()

    def format(self, record) -> str:
        # Redact after formatting so exception details are covered too.
        text = super().format(record)
        for api_key in self.api_keys:
            text = text.replace(api_key, "[redacted]")
        return text

#####################################################################

class RuntimeHandler(RotatingFileHandler):
    def handleError(self, record) -> None:
        # Do not let a failed file write print conversation data or break JSON output.
        print("AI Assistant could not write its log file.", file=sys.stderr)

#####################################################################

logger = logging.getLogger("lymalink.ai-assistant")
formatter = RedactingFormatter()

#####################################################################

def configure_logging(*api_keys) -> logging.Logger:
    # Update redaction without adding duplicate handlers on repeated calls.
    formatter.api_keys = tuple(sorted(set(filter(None, api_keys)), key=len, reverse=True))
    if logger.handlers:
        return logger

    # Frozen bundles carry their logging mode beside the executable.
    mode = "release"
    if getattr(sys, "frozen", False):
        try:
            mode = (Path(sys.executable).parent / "build-mode.txt").read_text(encoding="utf-8").strip()
        except OSError:
            pass

    logger.setLevel(logging.DEBUG if mode == "debug" else logging.INFO)
    logger.propagate = False

    # Fall back to stderr if the per-user rotating log cannot be opened.
    try:
        path = log_path()
        path.parent.mkdir(parents=True, exist_ok=True)
        handler = RuntimeHandler(path, maxBytes=5 * 1024 * 1024, backupCount=2, encoding="utf-8")
    except OSError:
        print("AI Assistant could not open its log file. Using stderr.", file=sys.stderr)
        handler = logging.StreamHandler(sys.stderr)

    handler.setFormatter(formatter)
    logger.addHandler(handler)
    return logger
