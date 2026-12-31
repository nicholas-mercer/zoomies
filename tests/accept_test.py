#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What HOME, PAWS ON, saving and sharing do to each other: the part of docs/acceptance/README.md that needs no hands. In the simulator, over its USB protocol. It looks at the
tune, the notes, the knobs and the boxes, and at what the screen says only where that is a promise. app/tests/recovery.txt and paws.txt have each of them by itself.
    python3 tests/accept_test.py"""
import concurrent.futures as cf
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools")]
import share_test as Z       # noqa: E402

check, still = Z.check, Z.still
Z.OUT = ROOT / "app/build/accept"
TOY = (ROOT / "site/examples/playful.zoomies").read_bytes()                 # (caught: it stays as it is)
LEANS = (3, 7, 11, 15)       # one white key of each four, all the way


class One(Z.Zoomies):
    """keys and buttons that stay down until they are let go"""
    def down(self, *names):
        self.link.cmd(f"buttons {sum(1 << Z.BUTTONS['B_' + n] for n in names)}")

    def key(self, n, on):
        self.link.cmd(f"key {Z.WHITE[n]} {100 if on else 0}")

    def says(self, words):
        return self.get("foot:" + words.replace(" ", "_")) == 1

    def leans(self):
        return [self.get(f"lean{i}") for i in range(4)]

    def paws(self):
        self.button("FX")
        self.button("FX")

    def hold(self, ms=300):
        """HOME, held that long and still down"""
        self.down("HOME")
        self.wait(ms)

    def up(self):
        self.down()
        self.wait(80)

    def is_(self):
        return self.get("seed"), self.get("yarn"), self.get("woven")


def new_tune(name):
    a = One(name)
    a.wait(1000)
    was = a.get("seed")
    a.button("ARP")
    a.wait(300)
    return a, was, a.get("seed")


def runs_out(ms):
    """notes out, then HOME again just before the ten seconds are over"""
    a, was, seed = new_tune(f"out{ms}")
    a.white(3)
    a.wait(500)
    a.hold(720)
    a.up()
    gone = a.get("yarn") == 0
    a.wait(ms)
    a.hold()
    said = a.says("puts your notes back in")
    a.wait(420)
    late = a.says("NOTHING DONE") and a.get("footwide") == 0
    a.up()
    got = a.get("seed"), a.get("yarn"), a.get("page")
    a.hold(720)                                          # (asked again, it does what it says now)
    a.up()
    return ms, gone and said, got == (seed, 0, 0) and late, got == (seed, 1, 0), a.get("seed") == (was if late else seed)


def fades(ms):
    """HOME, held while the last note of yours fades by itself. ms: how long after the throw it goes down"""
    a, _, seed = new_tune(f"fade{ms}")
    a.white(3)
    a.wait(ms)
    a.hold()
    said, there = a.says("removes your 1 note"), a.get("yarn")
    a.wait(420)
    late = a.says("NOTHING DONE")
    a.up()
    return ms, bool(said and there), late, a.get("seed") == seed and a.get("yarn") == 0


def lasts():
    """how long a note hangs there, to 50 ms"""
    a, _, _ = new_tune("lasts")
    a.white(3)
    a.wait(30000)
    ms = 30000
    while a.get("yarn") and ms < 60000:
        a.wait(50)
        ms += 50
    return ms


def sent():
    """a computer sends a tune while HOME is held: HOME said one thing, and must not do another"""
    a, _, seed = new_tune("sent")
    a.white(3)
    a.wait(500)
    a.hold()
    said = a.says("removes your 1 note")
    a.c.write(0, TOY)
    a.wait(700)
    a.up()
    here = still(a.c.read(0)) == still(TOY)
    a.hold(720)
    a.up()
    return said, here, a.get("seed") == seed


def shared():
    """paws on all four while a computer reads what plays, packs a box and sends a tune"""
    a, out = One("shared"), []
    a.wait(3000)
    a.white(2)
    a.wait(300)
    a.button("SEQ")
    a.wait(3000)
    a.white(9)
    a.wait(2500)
    before, mine, woven = a.c.read(0), a.get("mine"), a.get("woven")
    a.paws()
    for n in LEANS:
        a.key(n, 1)
    a.wait(1200)
    out.append(("all four are on", min(a.leans()) > 90, a.leans()))
    out.append(("read with four paws on it: the knobs' creation, to the byte", still(a.c.read(0)) == still(before), ""))
    a.c.write(4, before)
    out.append(("a box packed meanwhile holds that, and the paws go on", a.c.read(4) == before and min(a.leans()) > 90, a.leans()))
    a.link.cmd("turn 3 5")
    a.wait(200)
    turned = a.c.read(0)
    out.append(("a knob meanwhile is in the file", still(turned) != still(before), ""))
    for n in LEANS:
        a.key(n, 0)
    a.wait(6000)
    out.append(("let go: the paws are gone, the knob stays, and nothing was thrown or learned", a.leans() == [0] * 4 and still(a.c.read(0)) == still(turned)
                and (a.get("mine"), a.get("woven")) == (mine, woven), a.leans()))
    for n in LEANS:
        a.key(n, 1)
    a.wait(900)
    a.c.write(0, TOY)
    a.wait(400)
    out.append(("a tune sent with four paws down is that tune, not a bent one", still(a.c.read(0)) == still(TOY), a.leans()))
    for n in LEANS:
        a.key(n, 0)
    a.wait(6000)
    out.append(("and nothing hangs on after it", a.leans() == [0] * 4 and still(a.c.read(0)) == still(TOY) and a.get("yarn") == 0, a.leans()))
    a.button("HOME")
    a.wait(100)
    a.hold(720)
    a.up()
    out.append(("HOME: back to before it was sent, with the knob where it was turned to", still(a.c.read(0)) == still(turned), ""))
    return out


def learned():
    """a tune he learned from you: PAWS ON adds nothing to it and takes nothing from it, and HOME still leads back to before it"""
    a = One("learned")
    a.wait(500)
    for last in (2600, 2400):
        for n, ms in ((3, 300), (5, 200), (7, last)):
            a.white(n)
            a.wait(ms - 60)
    a.wait(2500)
    mine, hook = a.get("mine"), a.get("hook")
    a.paws()
    for n in LEANS:
        a.key(n, 1)
    a.wait(1500)
    for n in LEANS:
        a.key(n, 0)
    a.wait(3000)
    a.button("HOME")
    kept = a.get("mine") == 1 and a.get("hook") == hook
    a.hold()
    said = a.says("back to before the learned tune")
    a.up()
    cancelled = a.get("mine") == 1
    a.hold(720)
    a.up()
    return mine == 1, kept, said, cancelled, a.get("mine") == 0


def main():
    Z.buttons()
    with cf.ThreadPoolExecutor(6) as ex:
        outs = [ex.submit(runs_out, ms) for ms in (8000, 9200, 9350)]
        rest = ex.submit(sent), ex.submit(shared), ex.submit(learned)
        t = lasts()
        fade = [f.result() for f in [ex.submit(fades, t - d) for d in (350, 450)]]
        for ms, said, late, back, then in (f.result() for f in outs):
            check(f"notes out, HOME again {ms} ms later: " + ("they come back" if ms < 9000 else "the time runs out in the middle, and nothing is done"), said and then and (back if ms < 9000 else late), (said, late, back, then))
        for ms, said, late, same in fade:
            check(f"HOME held while the last note fades ({ms} ms): the tune is left alone", said and late and same, (said, late, same))
        said, here, back = rest[0].result()
        check("a tune sent while HOME is held: that one plays, HOME doesn't touch it, and held again it goes back", said and here and back, (said, here, back))
        for what, ok, got in rest[1].result():
            check(what, ok, got)
        got = rest[2].result()
        check("a learned tune: PAWS ON leaves it, HOME says it goes back to before it, let go nothing, held it does", all(got), got)
    print("accept: " + (f"{Z.fails} FAILED" if Z.fails else "HOME does what it said or nothing, and no paw gets into a tune"))
    return 1 if Z.fails else 0


if __name__ == "__main__":
    sys.exit(main())
