#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Only the sound (docs/contracts/sound-only.md), in the simulator, through base/tools/fm1_companion.py. A sound note changes the 28 sound knobs of what is playing
and nothing else: not the tune, not whose notes are whose, not a hand on PAWS ON, not whether it plays; a note with anything wrong in it changes nothing at all;
HOME takes back the sound and only the sound. And first, what the old way (the whole creation again) loses, measured, so that the difference is on record.

The note is put together here from the contract's table, not by the instrument's own writer: so the two are held against each other.

It proves what the simulator can: the app's own code, its real companion protocol, simulated time. Not an FM-1, not a cable, not what anything sounds like.
    python3 tests/sound_only_test.py [OUTDIR]"""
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
OUT = Path(sys.argv[1] if len(sys.argv) > 1 else ROOT / "app" / "build" / "sound-only")
KNOBS, AT = 28, 8 + 238 - 32             # how many, and where they are in a .zoomies file: the last 32 bytes of a creation are its knobs
KEEP = 1
fails = 0


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""))
    fails += not ok


def header(name):
    return "".join(f.read_text(errors="ignore") for f in (ROOT / "base/include").glob("*.h")) if name is None else None


HEADERS = header(None)
WHITE = [int(x) for x in re.search(r"PLAT_WHITE_KEYS\s*\{([^}]*)\}", HEADERS).group(1).split(",")]
BLACK = [int(x) for x in re.search(r"PLAT_BLACK_KEYS\s*\{([^}]*)\}", HEADERS).group(1).split(",")]
BUTTONS = {}
for f in (ROOT / "base").rglob("*.h"):
    m = re.search(r"enum\s*\{([^}]*\bB_OCTDN\b[^}]*)\}", f.read_text(errors="ignore"))
    if m:
        n = 0
        for one in re.sub(r"/\*.*?\*/", "", m.group(1), flags=re.S).split(","):
            name, _, v = one.strip().partition("=")
            n = int(v, 0) if v.strip() else n
            BUTTONS[name.strip()] = n
            n += 1
        break


def note(world, base, knobs, flags=0, version=1, engine=3, spare=0, seal=True):
    """docs/contracts/sound-only.md's table. base: the 28 knobs it is to replace"""
    body = b"ZSND" + bytes([version, engine]) + struct.pack("<H", 8 + len(knobs)) + bytes([world, flags]) + struct.pack("<HI", spare, zlib.crc32(bytes(base))) + bytes(knobs)
    return body + struct.pack("<I", zlib.crc32(body) if seal else 0)


def knobs_of(file):
    return list(file[AT:AT + KNOBS])


def still(data):
    """a creation without where it is just now (tests/share_test.py), and without its sound knobs and its check sum: everything a sound note must leave alone"""
    x = bytearray(data[:-4])
    for i in (12, 13, 14, 15, 28, 38, 39, 40):
        x[i] = 0
    x[AT:AT + KNOBS] = bytes(KNOBS)
    return bytes(x)


class Zoomies:
    """one FM-1, over USB"""
    def __init__(self, name):
        self.dir = OUT / name
        shutil.rmtree(self.dir, ignore_errors=True)
        self.dir.mkdir(parents=True)
        self.link = C.ServeLink([str(HOST), "--serve", str(self.dir)])
        self.link.run(600)
        self.c = C.Client(self.link, tries=1)

    def wait(self, ms):
        self.link.run(ms)

    def button(self, name, ms=60):
        self.link.cmd(f"buttons {1 << BUTTONS['B_' + name]}")
        self.wait(ms)
        self.link.cmd("buttons 0")
        self.wait(60)

    def key(self, k, down):
        self.link.cmd(f"key {k} {100 if down else 0}")

    def white(self, n, ms=60):
        self.key(WHITE[n], 1)
        self.wait(ms)
        self.key(WHITE[n], 0)
        self.wait(60)

    def get(self, what):
        m = re.search(r"got (-?\d+)", " ".join(self.link.cmd(f"expect {what} -99999")))
        return int(m.group(1)) if m else None

    def foot(self, words):
        return self.get("foot:" + words.replace(" ", "_")) == 1

    def playing(self):
        return self.c.read(0)

    def knobs(self):
        return [self.get(f"p{i}") for i in range(KNOBS)]

    def put(self, data):
        """-> True: it said it took it"""
        try:
            self.c.write(0, data)
        except C.CompanionError:
            return False
        return True

    def music(self):
        """everything about the tune the simulator can say, that a sound has no business with"""
        return {k: self.get(k) for k in ("seed", "woven", "you", "yarn", "answer", "mine", "caught", "held", "song", "playing", "bpm", "key", "mood", "vibe", "len0", "len1", "tan0", "notes")}


def other(knobs, by=9):
    """another sound: every knob moved, none out of bounds"""
    return [v - by if v >= 50 else v + by for v in knobs]


def script(name, *lines):
    """a script: every run of one is the same to the millisecond, so two can be held against each other. -> (the numbers it was asked for, its MIDI out)"""
    d = OUT / name
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    (d / "s.txt").write_text("\n".join(f"expect {x[2:]} -99999" if x.startswith("? ") else x for x in lines) + "\n")
    said = subprocess.run([str(HOST), str(d / "s.txt"), str(d)], capture_output=True, text=True, timeout=120).stdout
    return [int(x) for x in re.findall(r"^FAIL expect .*got (-?\d+)", said, re.M)], (d / "midi_out.txt").read_text()


def sysex(data):
    out = [C.INST.frame(C.FILES, struct.pack("<BHII", C.OP_BEGIN, 0, len(data), zlib.crc32(data))),
           C.INST.frame(C.FILES, struct.pack("<BHI", C.OP_DATA, 0, 0) + data), C.INST.frame(C.FILES, struct.pack("<BH", C.OP_COMMIT, 0))]
    return [x for f in out for x in ("sysex " + bytes(f).hex(" ").upper(), "wait 40")]


HOME = 700                               # held long enough to undo, let go before the clean slate


def tune(z):
    """something of the player's own: a wandering tune with yarn in the air, then caught, with notes woven in"""
    z.wait(5000)
    z.white(2)
    z.wait(600)
    z.white(9)
    z.wait(2500)
    z.button("SEQ")
    z.white(12)
    z.wait(600)
    z.white(6)
    z.wait(3000)


def main():
    # ------------------------------------------------------------------------------------------------ what it says of itself
    a = Zoomies("a")
    h = a.c.hello()
    check("it says it takes a sound by itself (sound=1 among its tags)", h["extras"].get("sound") == "1", h["extras"])
    check("and that PAWS ON has its fourth face, YOUR GROOVE, with the tune's answer and no other (groove=1: docs/contracts/performance.md)", h["extras"].get("groove") == "1", h["extras"])
    check("and still has seventeen files, as every page and tool expects", len(a.c.files()) == 17)
    tune(a)
    was, before = a.music(), a.playing()
    check("there is something to lose: notes of the player's own in a caught tune", was["woven"] >= 2 and was["caught"] == 1 and was["playing"] == 1, was)

    # ------------------------------------------------------------------------------------------------ the old way, measured
    old = Zoomies("old")
    tune(old)
    o_was, o_file = old.music(), bytearray(old.playing())
    o_file[AT:AT + KNOBS] = bytes(other(knobs_of(o_file)))
    o_file[-4:] = struct.pack("<I", zlib.crc32(bytes(o_file[:-4])))
    old.key(BLACK[10], 1)                # a hand on PAWS ON, too
    old.wait(100)
    old.key(WHITE[3], 1)
    old.wait(900)
    leaning = old.get("lean0")
    old.c.write(0, bytes(o_file))
    old.wait(900)
    o_now = old.music()
    print(f"  the old way (a whole creation again): rings {o_was['woven']} -> {o_now['woven']}, a hand on PAWS ON {leaning} -> {old.get('lean0')}")
    check("the old way forgets which notes were the player's own: that is what this replaces", o_was["woven"] >= 2 and o_now["woven"] == 0, (o_was, o_now))
    check("and lets go of a hand on PAWS ON", leaning > 90 and old.get("lean0") < 10, (leaning, old.get("lean0")))
    old.key(WHITE[3], 0)
    old.key(BLACK[10], 0)
    old.button("PLAY")
    old.wait(300)
    stopped = old.get("playing")
    f2 = bytearray(old.playing())
    f2[AT] = (f2[AT] + 7) % 100
    f2[-4:] = struct.pack("<I", zlib.crc32(bytes(f2[:-4])))
    old.c.write(0, bytes(f2))
    old.wait(300)
    check("and starts a stopped band", stopped == 0 and old.get("playing") == 1, (stopped, old.get("playing")))
    old.link.close()

    # ------------------------------------------------------------------------------------------------ only the sound
    base = knobs_of(before)
    new = other(base)
    check("the knobs in the file are the knobs it has", base == a.knobs(), (base, a.knobs()))
    check("a sound note is taken", a.put(note(was["vibe"], base, new)))
    a.wait(200)
    check("the 28 knobs are the note's", a.knobs() == new and knobs_of(a.playing()) == new)
    check("the mischief knobs are as they were", [a.get(f"p{i}") for i in range(28, 32)] == list(before[AT + 28:AT + 32]))
    check("and nothing else in the creation changed: seed, patterns, what was learned, tempo, key", still(a.playing()) == still(before))
    check("the tune is as it was: rings, yarn, caught, playing", a.music() == was, (a.music(), was))

    # ------------------------------------------------------------------------------------------------ wrong in any way: nothing
    here, now_k, step = a.playing(), a.knobs(), a.foot("back to before")
    elsewhere = (was["vibe"] + 1) % 9
    bad = {"for another place": note(elsewhere, now_k, base), "made against a sound that is not the one playing": note(was["vibe"], base, base),
           "a knob at 101": note(was["vibe"], now_k, [101] + base[1:]), "a knob at 255, the last one": note(was["vibe"], now_k, base[:-1] + [255]),
           "a flag nobody knows": note(was["vibe"], now_k, base, flags=2), "the spare bytes not 0": note(was["vibe"], now_k, base, spare=1),
           "a place there is none of": note(9, now_k, base), "a later version": note(was["vibe"], now_k, base, version=2), "version 0": note(was["vibe"], now_k, base, version=0),
           "another engine": note(was["vibe"], now_k, base, engine=2), "a later engine": note(was["vibe"], now_k, base, engine=4),
           "27 knobs": note(was["vibe"], now_k, base[:-1]), "32 knobs, the mischief too": note(was["vibe"], now_k, base + [50] * 4),
           "cut short": note(was["vibe"], now_k, base)[:-9], "a byte more": note(was["vibe"], now_k, base) + b"\0", "its check sum wrong": note(was["vibe"], now_k, base, seal=False),
           "one bit of a knob flipped on the way": bytes(b ^ (4 if i == 20 else 0) for i, b in enumerate(note(was["vibe"], now_k, base))),
           "only its name": b"ZSND", "empty": b""}
    for what, data in bad.items():
        check(f"{what}: refused, and not one knob moved", not a.put(data) and a.knobs() == now_k and still(a.playing()) == still(here) and a.music() == was)
    try:
        a.c.write(3, note(was["vibe"], now_k, base))
        boxed = True
    except C.CompanionError:
        boxed = False
    check("into a box: refused. A box holds creations", not boxed and a.get("boxes") == 0 and a.knobs() == now_k)
    check("none of that took HOME's memory", a.foot("back to before") == step)

    # ------------------------------------------------------------------------------------------------ the same sound again: nothing
    a.wait(3000)                         # (whatever the screen was saying has gone)
    phrase, saves = a.get("phrase"), a.get("unsaved")
    check("the sound it has already: taken, and nothing happens", a.put(note(was["vibe"], now_k, now_k, KEEP)) and a.knobs() == now_k)
    a.wait(50)
    check("not a word on the screen, and HOME's memory as it was", not a.foot("NEW SOUND") and not a.foot("SOUND SWAPPED") and a.foot("back to before") == step)

    # ------------------------------------------------------------------------------------------------ a frame twice, a note twice
    third = other(now_k, 4)
    data = note(was["vibe"], now_k, third, KEEP)
    a.c.file_op(C.OP_BEGIN, 0, struct.pack("<II", len(data), zlib.crc32(data)))
    a.c.file_op(C.OP_DATA, 0, struct.pack("<I", 0) + data)
    a.c.file_op(C.OP_DATA, 0, struct.pack("<I", 0) + data)              # (its answer "lost": sent again)
    st1 = a.c.file_op(C.OP_COMMIT, 0)[0]
    st2 = a.c.file_op(C.OP_COMMIT, 0)[0]                                 # (and the commit's)
    check("a commit sent twice is done once, and the second is told so", st1 == 0 and st2 == 7 and a.knobs() == third, (st1, st2))
    check("the whole note again: refused, for the sound it was made against has gone", not a.put(data) and a.knobs() == third)

    # ------------------------------------------------------------------------------------------------ HOME: the sound, and only the sound
    a.wait(400)
    bar, was = a.get("bar"), a.music()
    a.button("HOME", 400)                # held long enough to be shown what it would do, let go before it does it
    a.wait(100)
    check("HOME let go in time: nothing", a.knobs() == third and a.music() == was, (a.music(), was))
    a.button("HOME", HOME)
    a.wait(200)
    check("HOME held: the sound from before that note", a.knobs() == now_k)
    check("and the tune where it was: the same notes of the player's, caught, playing, and not back at its start", a.music() == was and a.get("bar") >= bar, (a.music(), was, a.get("bar"), bar))
    check("nothing else in the creation moved", still(a.playing()) == still(before))
    a.button("HOME", HOME)
    a.wait(200)
    check("HOME again: the new sound back", a.knobs() == third and a.music() == was, (a.music(), was))
    # going to and fro without the flag leaves HOME's memory alone
    check("a note without the flag is taken", a.put(note(was["vibe"], third, base)) and a.knobs() == base)
    fourth = other(base, 5)
    check("and another", a.put(note(was["vibe"], base, fourth)) and a.knobs() == fourth)
    a.wait(100)
    a.button("HOME", HOME)
    a.wait(200)
    check("HOME still goes to the sound from before the last one that asked for it", a.knobs() == now_k and a.music() == was, a.knobs())
    a.link.close()

    # ------------------------------------------------------------------------------------------------ a hand on PAWS ON, and notes meanwhile
    b = Zoomies("b")
    b.wait(4000)
    b.key(BLACK[10], 1)
    b.wait(100)
    b.key(WHITE[3], 1)
    b.wait(900)
    k0 = b.knobs()
    k1 = other(k0)
    vibe, lean = b.get("vibe"), b.get("lean0")
    check("a sound goes on under a hand on PAWS ON", lean > 90 and b.put(note(vibe, k0, k1, KEEP)))
    b.wait(300)
    check("the hand is still on", b.get("lean0") > 90, b.get("lean0"))
    check("what is read, saved or shared meanwhile has the knobs' numbers, not the gesture's", knobs_of(b.playing()) == k1)
    check("and another sound under the same hand, without the flag", b.put(note(vibe, k1, k0)) and b.get("lean0") > 90 and b.knobs() == k0)
    b.key(WHITE[3], 0)
    b.wait(1500)
    check("let go: back to what the knobs say now", b.get("lean0") < 5 and b.knobs() == k0, b.get("lean0"))
    b.key(BLACK[10], 0)
    b.wait(200)
    b.button("HOME", HOME)               # (HOME is the room's key: pressed, it leaves PAWS ON, as it always did. So it is tried with no hand on)
    b.wait(300)
    check("HOME has nothing to do: the sound from before the one that asked for it is the one playing", b.knobs() == k0 and b.foot("NOTHING TO UNDO"), b.knobs())
    # a stopped band stays stopped
    b.button("PLAY")
    b.wait(300)
    check("a sound on a stopped band: taken, and it stays stopped", b.get("playing") == 0 and b.put(note(vibe, k0, k1, KEEP)) and b.get("playing") == 0 and b.knobs() == k1)
    b.button("HOME", HOME)
    b.wait(200)
    check("and HOME gives the old sound to a band that is still stopped", b.get("playing") == 0 and b.knobs() == k0)
    b.button("PLAY")
    b.wait(1500)
    # notes of the player's go first
    check("again, for HOME", b.put(note(vibe, k0, k1, KEEP)))
    b.white(4)
    b.wait(400)
    aloft = b.get("you")
    b.button("HOME", HOME)
    b.wait(300)
    check("a note thrown after the sound comes out first, and the sound stays", aloft >= 1 and b.get("you") == 0 and b.knobs() == k1, (aloft, b.get("you")))
    b.wait(11000)                        # (for ten seconds HOME would put the note back)
    b.button("HOME", HOME)
    b.wait(300)
    check("then HOME is about the sound", b.knobs() == k0)
    # a sound that arrives while HOME is held: HOME does nothing
    b.put(note(vibe, k0, k1, KEEP))
    b.wait(12000)
    b.link.cmd(f"buttons {1 << BUTTONS['B_HOME']}")
    b.wait(350)
    k2 = other(k1, 3)
    b.put(note(vibe, k1, k2, KEEP))
    b.wait(600)
    b.link.cmd("buttons 0")
    b.wait(200)
    check("a sound that comes in while HOME is held: HOME does nothing, for it was about another", b.knobs() == k2, b.knobs())
    # a knob turned on the instrument between looking and asking
    b.link.cmd("turn 3 10")              # (K1, on the room's page: BRIGHT)
    b.wait(200)
    turned = b.knobs()
    check("a knob turned since the page looked: the note is refused, and the turn stands", turned != k2 and not b.put(note(vibe, k2, k0)) and b.knobs() == turned, turned)
    # another place
    check("made against what is there now, it goes on", b.put(note(vibe, turned, k0)) and b.knobs() == k0)
    b.link.cmd("turn 2 1")               # (PRESET: the next place)
    b.wait(600)
    moved = b.get("vibe")
    there = b.knobs()
    check("the place changed since: a note for the old place is refused", moved != vibe and not b.put(note(vibe, there, k1)) and b.knobs() == there, (moved, vibe))
    b.link.close()

    # ------------------------------------------------------------------------------------------------ kept: in a box, and over a power-off
    c = Zoomies("c")
    c.wait(3000)
    c.white(3)
    c.wait(500)
    c.button("SEQ")
    c.wait(500)
    k0 = c.knobs()
    k1 = other(k0, 11)
    check("a sound for keeping", c.put(note(c.get("vibe"), k0, k1, KEEP)))
    check("putting a sound on packs no box", c.get("boxes") == 0)
    c.button("SAVE")
    c.white(4)
    c.wait(1500)
    check("SAVE afterwards: the box has the creation with that sound", c.get("boxes") == 1 and knobs_of(c.c.read(5)) == k1 and still(c.c.read(5)) == still(c.playing()))
    c.link.close()
    got, _ = script("power-ask", "wait 3000", *[f"? p{i}" for i in range(KNOBS)], "? vibe")
    k, v = got[:KNOBS], got[KNOBS]
    want = other(k, 13)
    got, _ = script("power", "wait 3000", *sysex(note(v, k, want, KEEP)), "wait 40000", "power", "wait 1500", *[f"? p{i}" for i in range(KNOBS)], "? vibe")
    check("switched off and on again by the same build: the sound that was put on is the one it wakes with", got[:KNOBS] == want and got[KNOBS] == v, got)

    # ------------------------------------------------------------------------------------------------ the same music out, to the note
    play = ["wait 3000", "tapkey w2", "wait 500", "tapkey w9", "wait 2000"]
    rest = ["tapkey w5", "wait 9000", "tap SEQ", "wait 300", "tapkey w11", "wait 12000", "? seed", "? woven", "? bar", "? caught"]
    got, _ = script("ask", *play, *[f"? p{i}" for i in range(KNOBS)], "? vibe")
    k, v = got[:KNOBS], got[KNOBS]
    # (a frame from the computer takes the simulator a moment whatever is in it: so the one with no sound in it is asked three things that only read)
    asks = [x for _ in range(3) for x in ("sysex " + bytes(C.INST.frame(C.FILES, struct.pack("<BH", C.OP_SUM, 0))).hex(" ").upper(), "wait 40")]
    none, midi_none = script("none", *play, *asks, *rest)
    same, midi_same = script("same", *play, *sysex(note(v, k, k, KEEP)), *rest)
    put, midi_put = script("put", *play, *sysex(note(v, k, other(k, 20), KEEP)), *rest, "? p0")
    notes = sum(1 for line in midi_none.splitlines() if re.search(r": 9[0-3] ", line))
    check("there was music to compare", notes > 40, notes)
    check("the same sound again: every MIDI message out is the same, to the millisecond", midi_same == midi_none and same == none)
    check("another sound: every MIDI message out is still the same, to the millisecond", midi_put == midi_none and put[:4] == none, (put, none))
    check("and the sound did change", put[4:] == [other(k, 20)[0]], put[4:])

    print("FAILED" if fails else "only the sound: as it should")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
