# SPDX-License-Identifier: GPL-3.0-only
"""tools/workbench.sh starts this. Nothing has to be said: it asks what to look at.

    tools/workbench.sh                       it asks
    tools/workbench.sh --demo                made-up numbers
    tools/workbench.sh --simulator           the instrument's own code on this computer
    tools/workbench.sh --recorded DIR        an old session"""
import argparse
import asyncio
import os
import signal
import sys
from pathlib import Path


def main():
    ap = argparse.ArgumentParser(prog="tools/workbench.sh", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    one = ap.add_mutually_exclusive_group()
    one.add_argument("--demo", action="store_true", help="made-up numbers")
    one.add_argument("--simulator", action="store_true", help="the simulator (./build.sh --host first)")
    one.add_argument("--recorded", metavar="DIR", type=Path, help="look through a recorded session")
    ap.add_argument("--sessions", metavar="DIR", type=Path, help="where recordings go (sessions/ in this checkout)")
    ap.add_argument("--plain", action="store_true", help="simpler marks and lines, for a terminal without the others")
    a = ap.parse_args()
    from . import links
    from .app import Workbench, is_plain
    begin = links.Target("demo") if a.demo else links.Target("simulator") if a.simulator else a.recorded
    app = Workbench(begin, a.sessions, a.plain or is_plain())

    async def run():
        for s in (signal.SIGTERM, *([signal.SIGHUP] if hasattr(signal, "SIGHUP") else [])):      # (a window that is shut is an end, too)
            try:
                asyncio.get_running_loop().add_signal_handler(s, app.leave)
            except NotImplementedError:  # (Windows)
                pass
        await app.run_async()
    try:
        asyncio.run(run())
    finally:
        for s in (signal.SIGINT, signal.SIGTERM, *([signal.SIGHUP] if hasattr(signal, "SIGHUP") else [])):
            signal.signal(s, signal.SIG_IGN)             # (a second one doesn't cost the recording its end)
        ok = app.finish()
    if not ok:                           # (a MIDI driver that never comes back. What was recorded is on the disk already)
        os._exit(1)
    return app.return_code or 0


if __name__ == "__main__":
    sys.exit(main())
