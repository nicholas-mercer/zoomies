#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Creations to and from a computer, and over a power-off, in the simulator, through base/tools/fm1_companion.py: what
comes back is byte for byte what went; what is damaged changes nothing; undo takes a creation in again; saves of the
builds before are let go of once, and nothing else is.
    python3 tests/share_test.py [OUTDIR]"""
import gzip
import re
import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "base" / "tools"))
C = __import__("fm1_companion")
HOST = ROOT / "app" / "build" / "host" / "zoomies_host"
OUT = Path(sys.argv[1] if len(sys.argv) > 1 else ROOT / "app" / "build" / "share")
fails = 0


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""))
    fails += not ok


BUTTONS = {}


def buttons():
    """the simulator's names for the panel, from the board's own header"""
    for f in (ROOT / "base").rglob("*.h"):
        m = re.search(r"enum\s*\{([^}]*\bB_OCTDN\b[^}]*)\}", f.read_text(errors="ignore"))
        if m:
            n = 0
            for one in re.sub(r"/\*.*?\*/", "", m.group(1), flags=re.S).split(","):
                name, _, v = one.strip().partition("=")
                n = int(v, 0) if v.strip() else n
                BUTTONS[name.strip()] = n
                n += 1
            return


class Zoomies:
    """one FM-1, over USB"""
    def __init__(self, name):
        d = OUT / name
        shutil.rmtree(d, ignore_errors=True)
        d.mkdir(parents=True)
        self.link = C.ServeLink([str(HOST), "--serve", str(d)])
        self.link.run(600)
        self.c = C.Client(self.link, tries=1)

    def wait(self, ms):
        self.link.run(ms)

    def button(self, name, ms=60):
        self.link.cmd(f"buttons {1 << BUTTONS['B_' + name]}")
        self.wait(ms)
        self.link.cmd("buttons 0")
        self.wait(60)

    def white(self, n, ms=60):
        k = WHITE[n]
        self.link.cmd(f"key {k} 100")
        self.wait(ms)
        self.link.cmd(f"key {k} 0")
        self.wait(60)

    def get(self, what):
        """app_expect's number, asked for with a value it cannot be"""
        m = re.search(r"got (-?\d+)", " ".join(self.link.cmd(f"expect {what} -99999")))
        return int(m.group(1)) if m else None

    def refuses(self, i, data):
        try:
            self.c.write(i, data)
        except C.CompanionError:
            return True
        return False


WHITE = [int(x) for x in re.search(r"PLAT_WHITE_KEYS\s*\{([^}]*)\}", "".join(
    f.read_text(errors="ignore") for f in (ROOT / "base/include").glob("*.h"))).group(1).split(",")]


def script(name, *lines):
    """a script, for what --serve cannot: the power off, a flash that says no. -> the numbers it was asked for ("? WHAT")"""
    d = OUT / name
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    (d / "s.txt").write_text("\n".join(f"expect {x[2:]} -99999" if x.startswith("? ") else x for x in lines) + "\n")
    said = subprocess.run([str(HOST), str(d / "s.txt"), str(d)], capture_output=True, text=True, timeout=60).stdout
    return [int(x) for x in re.findall(r"^FAIL expect .*got (-?\d+)", said, re.M)]


def sysex(i, data):
    """a file sent whole, as fm1_companion.py sends it, in a script's lines"""
    out = [C.INST.frame(C.FILES, struct.pack("<BHII", C.OP_BEGIN, i, len(data), zlib.crc32(data))),
           C.INST.frame(C.FILES, struct.pack("<BHI", C.OP_DATA, i, 0) + data), C.INST.frame(C.FILES, struct.pack("<BH", C.OP_COMMIT, i))]
    return [x for f in out for x in ("sysex " + bytes(f).hex(" ").upper(), "wait 100")]


def still(data):
    """a creation without where it is just now: the bar, whose chord it is, and each pattern's own step. Those move while it plays, caught or not"""
    x = bytearray(data[:-4])
    for i in (12, 13, 14, 15, 28, 38, 39, 40):
        x[i] = 0
    return bytes(x)


def sealed(body):
    return body + zlib.crc32(body).to_bytes(4, "little")


UNDO = ("press HOME", "wait 700", "release HOME", "wait 200")


def main():
    buttons()
    a = Zoomies("a")
    h = a.c.hello()
    check("it says it has files", "files" in h["services"], h["services"])
    names = [f["name"] for f in a.c.files()]
    check("17 files, each with a name of its own", names == ["now-playing.zoomies"] + [f"box-{n:02}.zoomies" for n in range(1, 17)], names)
    # something of its own: played, wandered, yarn in it, caught
    a.link.cmd("turn 4 6")
    a.wait(9000)
    a.white(2)
    a.wait(700)
    a.white(9)
    a.wait(3000)
    a.button("SEQ")
    a.white(12)
    a.wait(5000)
    check("there is yarn in it", a.get("yarn"), a.get("yarn"))
    mine = a.c.read(0)
    check("a file is 250 bytes", len(mine) == 250, len(mine))
    a.wait(9000)
    check("a caught loop is the same file nine seconds on", still(a.c.read(0)) == still(mine))
    a.button("SAVE")
    a.white(4)
    a.wait(1500)
    check("and in a box", a.get("boxes") == 1 and still(a.c.read(5)) == still(mine))

    # to another FM-1
    b = Zoomies("b")
    b.white(5)
    b.button("SEQ")
    b.wait(3000)
    bond, before = b.get("bond"), b.c.read(0)
    b.c.write(0, mine)
    b.wait(100)
    check("another one plays it", still(b.c.read(0)) == still(mine) and b.get("name") == a.get("name"))
    check("but its cats know you no better", b.get("bond") == bond and bond, b.get("bond"))
    b.link.cmd("shot came.png")
    b.button("HOME", 700)
    check("undo: what was there before", still(b.c.read(0)) == still(before))
    b.c.write(16, mine)
    check("into a box, and what plays goes on", b.c.read(16) == mine and still(b.c.read(0)) == still(before))

    # what is not whole changes nothing
    now, bits = b.c.read(0), bytearray(mine)
    bits[70] ^= 4
    later = bytearray(mine[:-4])
    later[4] = 6
    for what, data in (("damaged", bytes(bits)), ("cut short", mine[:-30]), ("not ours", b"MThd" + bytes(192)),
                       ("nonsense, well sealed", sealed(mine[:8] + b"\xff" * (len(mine) - 12))), ("from a later version", sealed(bytes(later))),
                       ("much too long", bytes(5000)), ("empty", b"")):
        check(f"{what}: turned away, and nothing changed",
              b.refuses(0, data) and b.refuses(16, data) and still(b.c.read(0)) == still(now) and b.c.read(16) == mine)
        if what == "from a later version":
            b.wait(100)
            b.link.cmd("shot later.png")
    b.c.write(3, mine, chunk=64, stop_after=60)             # the cable pulled before it was all there
    check("cut off half way: nothing in the box", b.get("boxes") == 1)
    b.c.delete(16)
    check("a box emptied", b.get("boxes") == 0)
    b.button("HOME", 700)
    check("and undone", b.get("boxes") == 1 and b.c.read(16) == mine)
    a_name = a.get("name")
    a.link.close()
    b.link.close()

    # over a power-off, and with a flash that says no
    got = script("power", "turn ALGO 6", "wait 9000", "tapkey w2", "wait 700", "tapkey w9", "wait 3000", "tap SEQ", "wait 500",
                 "tapkey w12", "wait 40000", "? name", "? woven", "power", "wait 1000", "? name", "wait 9000", "? name")
    check("the power goes: the same phrase, yarn and all", len(got) == 4 and got[0] == got[2] == got[3] and got[1] > 0, got)
    got = script("import", "wait 500", *sysex(3, mine), "? boxes", "power", "wait 600", "? boxes", "flash_fail 1", *sysex(4, mine), "? boxes",
                 "shot no.png", "expect unsaved 0", "flash_fail 0", "wait 100", "? name", *sysex(0, mine), "? name", *UNDO, "? caught")
    check("a creation that came in is in flash at once", got[:2] == [1, 1], got)
    check("flash says no: the box is as it was", got[2:3] == [1], got)
    check("and what comes in plays", len(got) == 6 and got[4] == a_name and got[5] == 0, got)

    # the flash of a build whose tunes nobody here can play: let go of once, and from then on it is ours
    (OUT / "old.img").write_bytes(gzip.decompress((ROOT / "tests/fixtures/dev0-flash.img.gz").read_bytes()))
    ask = ("? boxes", "? name", "? caught")
    got = script("legacy", f"flash_load {OUT / 'old.img'}", "reboot", "wait 1000", *ask, "tap SEQ", "wait 200", "tap SAVE", "wait 200", "tapkey w2", "wait 12000", *ask,
                 "power", "wait 1000", *ask)
    check("old boxes are not opened, and it plays all the same", got[:1] == [0] and got[2:3] == [0], got)
    check("and what is kept from then on stays", len(got) == 9 and got[3] == got[6] == 1 and got[4] == got[7] and got[5] == got[8] == 1, got)
    print(f"sharing: {fails} FAILED" if fails else "sharing: whole, or not at all")
    return fails != 0


if __name__ == "__main__":
    sys.exit(main())
