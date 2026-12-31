# SPDX-License-Identifier: GPL-3.0-only
"""The walkthrough's pictures, from the demo:  tools/workbench.sh --python -m workbench.pictures   (docs/workbench/img/*.svg)

Every number in them is made up, and the picture says so on its top line."""
import asyncio
import tempfile
import time
from pathlib import Path

from textual.widgets import Button, Select

from . import ROOT, S, gear, links
from .app import Workbench

OUT = ROOT / "docs/workbench/img"


class Playing(links.Demo):
    """a made-up FM-1 for the pictures of page 6: it says so in its name, and there is no port behind it, nor behind the synth"""
    name = "Pretend FM-1, made up"
    pair, taps, hear, heard, ticks = (name, name), (), False, (), 0

    def send(self, pkt):
        if pkt in (S.C.INST.HS_QUERY, S.C.INST.HS_FULL):
            from .pretend import HERE
            self.q.append(HERE)
            return True
        return super().send(pkt)


class Made(links.Target):
    def connect(self, ports):
        self.link = ports().link = Playing(self.device)
        return self.link


class Nowhere:
    outs_ = [Playing.name, "MicroFreak (pretend)", "Another synth (pretend)"]

    def list(self):
        return [{"name": Playing.name, "out": Playing.name, "likely": True, "why_not": ""}]

    def outs(self, source=()):
        return [{"name": n, "why_not": links.why_not_to(n, self.outs_, source), "careful": False} for n in self.outs_]

    def there(self, name, out=False):
        return 1

    def open_out(self, name, source=()):
        return self

    def write(self, b):
        pass

    def close(self):
        pass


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
            del a.station.ports
            a.station.ports_ = gear.Gear(Nowhere(), lambda kind, what: a.station.do(kind, what))
            made = Made("device", Playing.name)
            made.device = links.Pretend()
            a.go(made)
            a.action_tab("gear")
            await until(p, lambda: a.state == "on" and a.picture.readings > 1 and len(a.refused) == 1)
            a.query_one("#g-who", Select).value = 1
            a.query_one("#g-to", Select).value = Nowhere.outs_[1]
            await shot("gear-off")
            a.query_one("#g-start", Button).press()
            await until(p, lambda: a.sending)
            for i in range(60):
                for b in ((0x90, 60 + i % 12, 90), (0x80, 60 + i % 12, 0)):
                    for tap in made.link.taps:
                        tap(time.monotonic(), bytes(b))
                await p.pause(0.02)
            for tap in made.link.taps:
                tap(time.monotonic(), bytes((0x90, 64, 90)))
            await shot("gear-on")
            a.action_stop_sending()
            await until(p, lambda: not a.sending)
            await shot("gear-stopped")
        a.finish()


if __name__ == "__main__":
    asyncio.run(main())
