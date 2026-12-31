# SPDX-License-Identifier: GPL-3.0-only
"""The walkthrough's pictures, from the demo:  tools/workbench.sh --python -m workbench.pictures   (docs/workbench/img/*.svg)

Every number in them is made up, and the picture says so on its top line."""
import asyncio
import tempfile
import time
from pathlib import Path

from textual.widgets import Button

from . import ROOT, links
from .app import Workbench

OUT = ROOT / "docs/workbench/img"


async def until(p, what, secs=10):
    end = time.monotonic() + secs
    while not what():
        if time.monotonic() > end:
            raise SystemExit("the demo didn't get there")
        await p.pause(0.05)


async def main():
    began = time.monotonic()
    target = links.Target("demo")
    target.device = links.Pretend(clock=lambda: began + (time.monotonic() - began) * 25)         # (a few minutes of it in a few seconds)
    with tempfile.TemporaryDirectory() as d:
        a = Workbench(None, Path(d) / "sessions", every=0.2)
        a.station.ports = lambda: type("P", (), {"list": lambda self: [{"name": "Zoomies FM-1", "out": "Zoomies FM-1", "likely": True, "why_not": ""}, {"name": "Some synth", "out": "Some synth", "likely": False, "why_not": ""}]})()
        async with a.run_test(size=(124, 38)) as p:
            async def shot(name):
                a.clear_notifications()
                await p.pause(0.6)
                (OUT / f"{name}.svg").write_text(a.export_screenshot(title="Zoomies Workbench"))
            await until(p, lambda: getattr(a.screen, "asked", False))
            await shot("connect")
            a.pop_screen()
            a.go(target)
            await until(p, lambda: a.picture.readings > 25)
            await shot("overview")
            a.action_tab("session")
            a.query_one("#start", Button).press()
            await until(p, lambda: a.rec and a.rec.readings > 8)
            a.walk.next()
            a.action_mark("k")
            a.rec_at = Path("sessions/practice") / a.rec_at.name
            await shot("session")
            a.action_tab("inspector")
            await shot("inspector")
            a.action_tab("checks")
            await until(p, lambda: "simulator" in a.missing)
            await shot("checks")
            a.station.do("stop")
            await until(p, lambda: not a.rec and len(a.screen_stack) > 1)
            at = a.screen.at
            a.pop_screen()
            a.open_session(at)
            await until(p, lambda: a.mode == "recorded")
            await shot("recorded")
        a.finish()


if __name__ == "__main__":
    asyncio.run(main())
