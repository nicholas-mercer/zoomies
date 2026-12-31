# SPDX-License-Identifier: GPL-3.0-only
"""The Zoomies Workbench: tools/workbench.sh. How it is put together: docs/workbench/ARCHITECTURE.md

Nothing here but app.py, dialogs.py and the end of __main__.py knows about Textual."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import fm1_session as S  # noqa: E402,F401  (the recorder: its Watch, Log, summary and bundle are used here as they are)
