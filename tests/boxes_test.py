#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A box the FM-1 can't read is not an empty one: not on its screen, not to a computer, not in a backup, and nothing goes over it unless a key is held
for that. In the simulator, from flash made up here (a whole 1 MiB image, as base/host/plat_host.c takes one). No FM-1 is asked, and none was.
    python3 tests/boxes_test.py              the checks
    python3 tests/boxes_test.py make DIR     only the flash images, for tests/share_test.mjs"""
import argparse
import contextlib
import io
import os
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools")]
import share_test as Z       # noqa: E402

C, check = Z.C, Z.check
Z.OUT = ROOT / "app/build/boxes"
AT, KEPT, BOX, HEAD = 0xDA000, 0xD8000, 239, 8           # (app/app.h APP_STORE_MAP: OBJ_BOXES, OBJ_PETS; creation.h: BOX_BYTES, and what is before the first)
NONE, READ, SOME, LATER, LOST = range(5)                 # (app/app.c BOXES_*)
TUNES = [(ROOT / f"site/examples/{n}.zoomies").read_bytes()[8:-4] for n in ("calm", "warm", "playful")]


def obj(kind, data, at, img, seq=9, copy=0):
    """an object of the store, as base/device/storage.c st_save leaves it"""
    at += 0x1000 * copy
    h = struct.pack("<IHHIIIII", 0x30583058, kind, copy, seq, len(data), zlib.crc32(data), 0xFFFFFFFF, 0xFFFFFFFF)
    img[at:at + 0x1000] = (h + struct.pack("<I", zlib.crc32(h))).ljust(256, b"\xff") + data.ljust(0x1000 - 256, b"\xff")


def shelf(full, version=5):
    """the boxes: {number: the bytes after its first, or all 239 of them}"""
    out = b"ZBOX" + bytes([version, 16]) + (BOX - 1).to_bytes(2, "little")
    for n in range(1, 17):
        x = full.get(n, bytes(BOX))
        out += x if len(x) == BOX else b"\1" + x
    return out


def pets(kept):
    return b"ZPET\1\0\0\0" + struct.pack("<I8HI", 60, 1, 1, 1, 1, 3, 1, kept, 0, 0)


def flash(boxes=None, kept=3, spoil=(), older=None):
    img = bytearray(b"\xff" * 0x100000)
    if older is not None:
        obj(2, older, AT, img, 8, 1)
    if boxes is not None:
        obj(2, boxes, AT, img)
    if kept is not None:
        obj(3, pets(kept), KEPT, img)
    for at in spoil:
        img[AT + at] ^= 1
    return bytes(img)


GOOD = {1: TUNES[0], 5: TUNES[1], 9: TUNES[2]}
ODD = b"\1" + TUNES[1][:10] + b"\xc8" + TUNES[1][11:]    # (a vibe there isn't: its checksum in flash is good, so nobody can say how it came about)
MADE = {
    "good": flash(shelf(GOOD)), "empty": flash(shelf({}), 0), "new": flash(None, None), "odd": flash(shelf({**GOOD, 5: ODD})),
    "first": flash(shelf({**GOOD, 5: b"\2" + TUNES[1]})), "stray": flash(shelf({**GOOD, 5: b"\0" * 200 + b"\7" + b"\0" * 38})),
    "newer": flash(shelf(GOOD, 6)), "short": flash(shelf(GOOD)[:900]), "crc": flash(shelf(GOOD), spoil=[300]), "head": flash(shelf(GOOD), spoil=[9]),
    "gone": flash(None), "gone-new": flash(shelf(GOOD), 0, [300]), "back": flash(shelf(GOOD), spoil=[300], older=shelf({1: TUNES[0]})),
}


def images(at):
    at.mkdir(parents=True, exist_ok=True)
    for n, x in MADE.items():
        (at / f"{n}.img").write_bytes(x)


def box(img, n, copy=0):
    a = AT + 0x1000 * copy + 256 + HEAD + (n - 1) * BOX
    return img[a:a + BOX]


def of(name):
    """an FM-1 that was switched on with that flash"""
    os.environ["FM1B_FLASH"] = str(Z.OUT / "flash" / f"{name}.img")
    try:
        return Z.Zoomies(name)
    finally:
        del os.environ["FM1B_FLASH"]


def played(name, *lines):
    """-> its flash after those lines, and the numbers asked for"""
    to = Z.OUT / f"{name}.after"
    to.unlink(missing_ok=True)
    got = Z.script("s-" + name, f"flash_load {Z.OUT / 'flash' / name.split('.')[0]}.img", "reboot", "wait 1000", *lines, f"flash_dump {to}")
    return to.read_bytes(), got


asked = [0]


def backup(z, unread=False):
    """tools/fm1_session.py backup, of that one -> (what it ends with, its folder, what it says)"""
    import fm1_session as S
    was, S.connector = S.connector, lambda a: lambda: z.link
    end, z.link.close = z.link.close, lambda: None
    said = io.StringIO()
    asked[0] += 1
    to = Z.OUT / "backups" / f"{z.name}-{asked[0]}"
    before = set(to.glob("*")) if to.exists() else set()
    try:
        with contextlib.redirect_stdout(said):
            r = S.backup(argparse.Namespace(to=to, unread=unread))
    except C.CompanionError as e:
        r = e.code
    finally:
        S.connector, z.link.close = was, end
    new = sorted(set(to.glob("*")) - before) if to.exists() else []
    return r, new[-1] if new else None, said.getvalue()


def refused(f):
    try:
        f()
    except C.CompanionError:
        return True
    return False


def main():
    Z.buttons()
    images(Z.OUT / "flash")
    # what it says it found, to its own screen and to a computer
    for name, found, odd, full in (("good", READ, 0, 3), ("empty", READ, 0, 0), ("new", NONE, 0, 0), ("odd", SOME, 1, 2), ("first", SOME, 1, 2), ("stray", SOME, 1, 2), ("newer", LATER, 16, 0),
                                   ("short", LOST, 16, 0), ("crc", LOST, 16, 0), ("head", LOST, 16, 0), ("gone", LOST, 16, 0)):
        z = of(name)
        z.name = name
        v, files = z.c.get([7, 8]), z.c.files()
        check(f"{name}: {('none found', 'all read', 'some not', 'a later one', 'none can be read')[found]}", (v[7], v[8], z.get("boxes"), z.get("boxesare")) == (found, odd, full, found), v)
        sizes = {f["index"]: (f["size"], bool(f["flags"] & C.F_WRITE), bool(f["flags"] & C.F_DELETE)) for f in files if f["index"]}
        want = {n: (0, found < SOME or found == SOME, found < SOME or found == SOME) for n in range(1, 17)}
        if found in (READ, SOME) and full:
            want.update({n: (250, True, True) for n in GOOD})
        if found == SOME:
            want[5] = (BOX, False, False)
        check("  a computer is told the same of each", sizes == want, sizes)
        now = [z.c.read(n) for n in range(1, 17) if sizes[n][0]]
        tune = b"ZOOM\5\3" + (BOX - 1).to_bytes(2, "little") + TUNES[2]
        for n in (n for n in range(1, 17) if not sizes[n][1]):
            check(f"  nothing goes over box {n} from a computer, nor out of it", refused(lambda: z.c.write(n, Z.sealed(tune))) and refused(lambda: z.c.delete(n))) if n in (1, 5) else None
        check("  and asking changed nothing", now == [z.c.read(n) for n in range(1, 17) if sizes[n][0]] and z.get("boxesare") == found)
        r, at, said = backup(z)
        there = {f.name for f in at.glob("box-*")} if at else None
        if found in (READ, NONE):
            check("  a backup: all of it" if found == READ else "  a backup: it doesn't say there were none", r == 0 and len(there) == full and ("Complete: " in said) == (found == READ) and ("can't tell whether" in said) == (found == NONE), said)
        else:
            check("  a backup: not complete, it says so and why, and ends so", r == 1 and "NOT A COMPLETE BACKUP" in (at / "REPORT.txt").read_text() and "Complete: " not in said and len(there) == full, said)
        if name == "odd":
            check("  a box that can't be read is named, and isn't put in unasked", "box-05.unread" in said and not (at / "box-05.unread").exists(), said)
            check("  what comes with it is as it was in flash", z.c.read(5) == ODD and files[5]["name"] == "box-05.unread")
            r, at, said = backup(z, True)
            check("  asked for, its bytes are there, and it is still not complete", r == 1 and (at / "box-05.unread").read_bytes() == ODD and "NOT A CREATION" in said, said)
        z.link.close()

    # reading, and packing another box: not a byte of what can't be read changes, nor of the good ones
    for name in ("odd", "first", "stray"):
        was = MADE[name]
        after, got = played(name, "tap SAVE", "wait 100", "tapkey w1", "wait 4000", "? boxes", "? oddboxes", "power", "wait 1000", "? boxes", "? oddboxes")
        check(f"{name}: another box packed, and over a power-off it's all still there", got == [3, 1, 3, 1] and all(box(after, n) == box(was, n) for n in (1, 5, 9)) and box(after, 2)[0] == 1, got)
    after, got = played("odd.tap", "tap SAVE", "wait 100", "tapkey w4", "wait 100", "expect foot:LEFT_ALONE 1", "wait 4000", "? boxes", "? oddboxes", "? store_writes", "? toowide")
    check("a tap on it opens nothing and writes nothing", got == [2, 1, 0, 0] and box(after, 5) == ODD, got)
    hold = ("tap SAVE", "wait 100", "key w4 down", "wait 1300", "key w4 up", "wait 3000")
    after, got = played("odd.hold", *hold, "? boxes", "? oddboxes", *Z.UNDO, "wait 3000", "? boxes", "? oddboxes", *Z.UNDO, "wait 3000", "? oddboxes", *Z.UNDO, "wait 3000", "power", "wait 1000", "? oddboxes")
    check("held, it's packed over; undone, it's back to the byte", got == [3, 0, 2, 1, 0, 1] and box(after, 5) == ODD, got)
    after, got = played("odd.no", "flash_fail 1", *hold, "? oddboxes", "power", "wait 1000", "? oddboxes")
    check("flash that says no meanwhile: it is there after a power-off", got == [0, 1], got)

    for name in ("newer", "short", "crc", "head", "gone"):
        after, got = played(name, "tap SAVE", "wait 100", "tapkey w1", "tapkey w4", "wait 5000", "turn K1 3", "wait 70000", "? boxesare", "? toowide")
        same = after[AT:AT + 0x2000] == MADE[name][AT:AT + 0x2000] if name in ("crc", "head") else after[AT + 256:AT + 0xF00] == MADE[name][AT + 256:AT + 0xF00]
        check(f"{name}: played, tapped, left alone: nothing was written over them", got == [LATER if name == "newer" else LOST, 0] and same, got)
    after, got = played("newer.hold", *hold, "? boxesare")
    check("newer: not even by holding", got == [LATER] and after[AT + 256:AT + 0xF00] == MADE["newer"][AT + 256:AT + 0xF00], got)
    after, got = played("crc.hold", *hold, "? boxes", "? boxesare", "power", "wait 1000", "? boxes", "? boxesare")
    check("none can be read, and a key held: sixteen boxes again, one of them full", got == [1, READ, 1, READ], got)

    # what nobody can tell, written down so that it isn't claimed (docs/box-integrity/README.md)
    z = of("gone-new")
    check("NOT KNOWN: damaged before the household wrote down that one was packed. It says none found, not none packed", z.get("boxesare") == NONE)
    z.link.close()
    z = of("back")
    check("NOT KNOWN: the newest save damaged, the one before it opened. It says it could read them", z.get("boxesare") == READ and z.get("boxes") == 1)
    z.link.close()

    # when the asking goes wrong: no folder at all, and never "can't be read"
    z = of("good")
    z.name = "faults"
    ask, n = z.c.link.send, [0]
    for what, at in (("a cable out before the first box", 24), ("a cable out half way through the boxes", 60)):
        def send(pkt, at=at):
            n[0] += 1
            return ask(pkt) if n[0] < at else True
        n[0], z.link.send = 0, send
        r, folder, said = backup(z)
        check(f"{what}: it stopped answering, and nothing half done is left", r == "silent" and folder is None, (r, folder, said))
    z.link.send = ask
    real = C.Client.read
    for what, code, want in (("busy", "busy", "busy"), ("a read that fails each time", "failed", "failed")):
        def read(c, i, progress=None, code=code):
            if i == 9:
                raise C.CompanionError(code, "made up")
            return real(c, i, progress)
        C.Client.read = read
        r, folder, said = backup(z)
        check(f"{what}: that is what it's called, and no folder", r == want and folder is None, (r, said))
    # packed meanwhile, on the panel
    def meddle(c, i, progress=None):
        got = real(c, i, progress)
        if i == 9:
            z.button("SAVE")
            z.white(1)
        return got
    C.Client.read = meddle
    r, folder, said = backup(z)
    C.Client.read = real
    check("a box packed while it was read: not called complete", r == 1 and "changed while they were read" in said, said)
    # an older Zoomies doesn't say
    params = C.Client.params
    C.Client.params = lambda c: [p for p in params(c) if p["id"] not in (7, 8)]
    r, folder, said = backup(z)
    C.Client.params = params
    check("from a Zoomies that doesn't say: all it offered, and that this is all that is known", r == 0 and "can't be told whether one is missing" in said and "Complete: " not in said, said)
    z.link.close()
    print(f"boxes: {Z.fails} FAILED" if Z.fails else "boxes: what can't be read is said, and left alone")
    return Z.fails != 0


if __name__ == "__main__":
    if sys.argv[1:2] == ["make"]:
        images(Path(sys.argv[2]))
        sys.exit(0)
    sys.exit(main())
