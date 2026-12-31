#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Notes handed on to another instrument (tools/workbench/route.py), and into a file (take.py): only what was asked for, only while it was asked for, and an end for each.
What is sent is what the instrument really sends (tests/midi_tape.c). No screen, and no port of this computer. The same over real MIDI: tests/route_midi_test.py"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from workbench import S, gear, links, replay, route, station, take  # noqa: E402

C, fails, TMP = S.C, 0, Path(tempfile.mkdtemp(prefix="route-test-"))
ON, OFF = 0x90, 0x80


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""), flush=True)
    fails += not ok


def until(what, secs=5):
    end = time.monotonic() + secs
    while time.monotonic() < end:
        if what():
            return True
        time.sleep(0.005)
    return False


class Port:
    """another instrument: what it got. It can be slow, stuck, or broken"""
    def __init__(self):
        self.got, self.shut, self.broken, self.free = [], False, False, threading.Event()
        self.free.set()

    def write(self, b):
        self.free.wait(20)
        if self.broken:
            raise RuntimeError("no such device")
        self.got.append(bytes(b))

    def close(self):
        self.shut = True

    def ringing(self):
        return left(self.got)


def left(msgs):
    """{(channel, note): times still on}"""
    on = {}
    for b in msgs:
        if b[0] >> 4 in (8, 9):
            k = b[0] & 15, b[1]
            on[k] = on.get(k, 0) + (1 if b[0] >> 4 == 9 and b[2] else -1)
    return {k: n for k, n in on.items() if n}


def begin(channel=1, clock=False):
    port, over = Port(), []
    r = route.Route(route.Outlet(port, channel, clock), "Synth", over.append)
    r.start()
    return r, port, over


def tell(r, *msgs):
    for m in msgs:
        r.hear(time.monotonic(), bytes(m))


def still(r):
    until(lambda: not r.q)
    time.sleep(0.02)


# ---- who is on which channel: the instrument's word, and the manual's
play = (ROOT / "app/play.h").read_text()
says = {k: int(ch) + 1 for k, ch in re.findall(r"case EV_(NOTE|SPARK|BASS): midi_note\((\d),", play)} | {"CHORD": int(re.search(r"midi_note\((\d), e->note, e->vel, HOLD\)", play)[1]) + 1}
check("the channels are the ones the instrument uses", says == {"NOTE": 1, "SPARK": 2, "BASS": 3, "CHORD": 4} and [c[0] for c in route.CAST] == [1, 2, 3, 4], says)
rows = re.findall(r"^\| (\d) \| ([^|]+) \| ([^|]+) \| ([^|]+) \|", (ROOT / "docs/MANUAL.md").read_text(), re.M)
check("the manual says the same", all(int(a) == ch and b.strip() == who and c.strip().lower() == usually for (a, b, c, _), (ch, who, usually, _) in zip(rows, route.CAST)) and len(rows) == 4, rows)

# ---- the way out
port = Port()
o, no = route.Outlet(port, 2), 0
for b in (b"\xF0\x7E\xF7", b"\x90\x40\x40", b"\xB1\x7B\x00", b"\xB1\x01\x40", b"\xC1\x05", b"\xE1\x00\x40", b"\xF8", b"\xFA", b"\xFE", b"\xFF", b"\x91\x40", b"\x91\x80\x40", b""):
    try:
        o.send(b)
    except route.Forbidden:
        no += 1
check("only notes on its own channel get out: no SysEx, other channel, controller, program, bend, clock or reset", no == 13 and not port.got, (no, port.got))
o.send(b"\x91\x40\x40")
route.Outlet(port, 2, clock=True).send(b"\xF8")
check("and those do, and the clock only if it was chosen", port.got == [b"\x91\x40\x40", b"\xF8"])

# ---- a route
r, p, over = begin(1)
tell(r, (ON, 60, 100), (ON | 1, 61, 100), (ON | 2, 40, 90), (0xB0, 1, 64), (0xF8,), (0xFA,), (OFF, 60, 0), (OFF, 72, 0))
still(r)
check("one pet's notes, unchanged. The end of a note we didn't begin isn't sent", p.got == [bytes((ON, 60, 100)), bytes((OFF, 60, 0))] and r.n["not_ours"] == 1, p.got)
tell(r, (ON, 60, 100), (ON, 60, 80), (OFF, 60, 0), (ON, 64, 1), (ON, 64, 0), (ON, 67, 127))
still(r)
check("the same note twice: it is on once more after one end", r.look()["held"] == 2, r.look())
r.halt("you stopped it")
r.join(2)
check("stopped: each note gets its end, as often as it was begun, and the port is let go", not p.ringing() and r.n["let_go"] == 2 and p.shut and over == [r], (p.got, r.n))
n = len(p.got)
tell(r, (ON, 60, 100))
time.sleep(0.05)
check("after that nothing goes out any more", len(p.got) == n and not r.q)
check("no controller was sent: others on that instrument play on", not [b for b in p.got if b[0] >> 4 == 11])

r, p, _ = begin(1, clock=True)
tell(r, (0xFA,), (0xF8,), (ON, 60, 100), (0xF8,), (0xFE,))
still(r)
r.halt("you stopped it")
r.join(2)
check("with the clock: as it came, none of our own, and a Stop at the end", [b[0] for b in p.got] == [0xFA, 0xF8, ON, 0xF8, OFF, 0xFC], p.got)
r, p, _ = begin(1, clock=True)
tell(r, (0xF8,), (0xF8,))
still(r)
r.halt("you stopped it")
r.join(2)
check("begun in the middle of a song: no Start is made up, and no Stop", [b[0] for b in p.got] == [0xF8, 0xF8], p.got)

r, p, _ = begin(4)
tell(r, *((ON | 3, k, 90) for k in (60, 64, 67)), (0xB3, 123, 0))
r.join(2)
check("a new USB connection on the FM-1's side: the end, and not carried on with", not r.is_alive() and "new USB connection" in r.why and not p.ringing(), r.why)

# ---- slow, stuck, broken, gone
r, p, _ = begin(1)
tell(r, (ON, 50, 100))
still(r)
p.free.clear()                           # (it takes nothing for a while)
t = time.monotonic()
tell(r, *(m for k in range(3000) for m in ((ON, 30 + k % 60, 100), (OFF, 30 + k % 60, 0))))
took = time.monotonic() - t
check("a stuck port holds up nobody: 6000 messages, and the queue has an end", took < 1 and len(r.q) <= route.ROOM, (took, len(r.q)))
time.sleep(route.LATE + 0.05)
p.free.set()
check("it takes them again: everything gets its end, what is too old isn't played, and what is lost is counted", until(lambda: not r.q and not r.hole and not r.look()["held"]) and not p.ringing() and r.n["lost"] > 5000 and r.n["too_late"], (p.ringing(), r.look()))
tell(r, (ON, 62, 100))
still(r)
check("and goes on", p.got[-1] == bytes((ON, 62, 100)))
p.free.clear()
tell(r, (ON, 63, 100))
time.sleep(0.02)
t = time.monotonic()
r.halt("you stopped it")
r.join(0.3)
check("stopped while stuck: nobody waits for ever, and it isn't called done", r.is_alive() and "isn't known" in route.in_words(r, True) and time.monotonic() - t < 1)
p.free.set()
r.join(2)
check("if it does come back, the ends still go", not p.ringing() and not r.is_alive(), p.ringing())
r, p, _ = begin(1)
tell(r, (ON, 60, 100))
still(r)
p.broken = True
tell(r, (ON, 62, 100))
r.join(2)
check("a port that fails: the end, and what could hang is said", not r.is_alive() and r.n["undelivered"] == 2 and "may hang" in route.in_words(r), route.in_words(r))
r, p, _ = begin(1)
tell(r, (ON, 60, 100))
still(r)
r.halt("the other instrument's port is gone", reachable=False)
r.join(2)
check("a port that is gone: nothing is sent into nowhere and called an end", len(p.got) == 1 and r.n["undelivered"] == 1 and "could not be sent" in route.in_words(r), p.got)
r, p, _ = begin(1)
tell(r, *((ON, k, 100) for k in range(100)))
still(r)
check("never more on than it can keep in mind", r.look()["held"] == route.HELD and r.n["lost"] == 100 - route.HELD, r.look())
r.halt("x")
r.join(2)
check("and all of those end", not p.ringing())

# ---- what the instrument really sends
tape_c, cc = TMP / "tape", shutil.which("cc")
tape = []
if cc:
    subprocess.run([cc, "-O2", "-std=gnu99", "-w", "-DPLAT_HOST", "-ffp-contract=off", "-Ibase/include", "-Ibase/device", "-o", str(tape_c), "tests/midi_tape.c", "app/sound/sound.c", "app/music/music.c", "app/save/creation.c", "-lm"], cwd=ROOT, check=True)
    tape = [(float(x.split()[0]), bytes.fromhex("".join(x.split()[1:]))) for x in subprocess.run([str(tape_c), "8", "40"], capture_output=True, text=True, check=True).stdout.splitlines()]
    tape = [x for x in tape if x[1][0] >> 4 != 11]       # (its first words to a new connection)
    for ch in range(4):
        r, p, _ = begin(ch + 1, clock=True)
        want = [b for _, b in tape if b[0] >= 0xF0 or b[0] & 15 == ch]
        for b in want:
            tell(r, b)
            while len(r.q) > 100:
                time.sleep(0.001)
        still(r)
        r.halt("x")
        r.join(2)
        check(f"forty seconds of channel {ch + 1}: every message once, in order, nothing else", p.got == want and not p.ringing() and sum(b[0] >> 4 == 9 for b in want) > 5, (len(p.got), len(want), sum(b[0] >> 4 == 9 for b in want)))
    odd = []
    for seed in range(9):                # (every place) what a DAW gets to record: ends for all, no note begun twice, a steady clock from a bar's first beat
        some = [(float(x.split()[0]), bytes.fromhex("".join(x.split()[1:]))) for x in subprocess.run([str(tape_c), str(seed), "12"], capture_output=True, text=True, check=True).stdout.splitlines()]
        on, ticks = set(), [t for t, b in some if b == b"\xF8"]
        for t, b in some:
            k = b[0] & 15, b[1:2]
            if b[0] >> 4 == 9:
                odd += [(seed, "twice", t)] * (k in on) + [(seed, "channel or strength", b)] * (b[0] & 15 > 3 or not b[2])
                on.add(k)
            elif b[0] >> 4 == 8:
                odd += [(seed, "an end without a beginning", t)] * (k not in on)
                on.discard(k)
        gap = (ticks[-1] - ticks[0]) / (len(ticks) - 1)
        odd += [(seed, "left on", on)] * bool(on) + [(seed, "clock", max(b - a for a, b in zip(ticks, ticks[1:])), gap)] * any(abs(b - a - gap) > 6 for a, b in zip(ticks, ticks[1:]))
        odd += [(seed, "transport", [b.hex() for _, b in some if b[0] in (0xFA, 0xFB, 0xFC)])] * ([b for _, b in some if b[0] in (0xFA, 0xFB, 0xFC)] != [b"\xFA", b"\xFC"] or some[[b for _, b in some].index(b"\xFA") + 1][1] != b"\xF8")
    check("in all nine places: every note ends, none begins twice, the clock is even to a block, one Start and one Stop", not odd, odd[:4])
else:
    print("  (no C compiler: the instrument's own notes were skipped)")


# ---- a file
def parse(data):
    """a Standard MIDI File, read by the book -> (division, [[(ms, bytes)]])"""
    assert data[:8] == b"MThd\0\0\0\6"
    kind, n, div = (int.from_bytes(data[8 + k:10 + k], "big") for k in (0, 2, 4))
    i, tracks = 14, []

    def num(i):
        v = 0
        while True:
            v, i = v << 7 | data[i] & 127, i + 1
            if data[i - 1] < 128:
                return v, i
    for _ in range(n):
        assert data[i:i + 4] == b"MTrk"
        end, i, t, out = i + 8 + int.from_bytes(data[i + 4:i + 8], "big"), i + 8, 0, []
        while i < end:
            d, i = num(i)
            t += d
            if data[i] == 0xFF:
                size, j = num(i + 2)
                out.append((t, data[i:i + 2] + data[j:j + size]))
                i = j + size
            else:
                out.append((t, data[i:i + 3]))
                i += 3
        assert i == end and out[-1][1] == b"\xFF\x2F"
        tracks.append(out)
    assert i == len(data) and kind == 1
    return div, tracks


k = take.Take(TMP / "midi", "tape", every=60)
k.start()
for ms, b in tape:
    k.hear(k.t0 + ms / 1000, b)
k.t1, k.why = k.t0 + 41, "you ended it"
k.wake.set()
k.join(5)
if tape:
    div, tracks = parse(k.at.read_bytes())
    want = [[(round(ms), b) for ms, b in tape if b[0] < 0xF0 and b[0] & 15 == ch] for ch in range(4)]
    got = [[(t, b) for t, b in x if b[0] < 0xF0] for x in tracks[1:]]
    check("the file: four pets on four tracks, every note, how hard, and when to the millisecond", [[b for _, b in x] for x in got] == [[b for _, b in x] for x in want] and all(abs(a[0] - b[0]) <= 1 for x, y in zip(got, want) for a, b in zip(x, y)), [len(x) for x in got])
    check("it says 120 and 500 a beat, so a tick is a millisecond, and says what that means", div == 500 and (0, b"\xFF\x51\x07\xA1\x20") in tracks[0] and any(b"ruler" in b for _, b in tracks[0]))
    check("Start and Stop are markers, ticks aren't in it", [b[2:] for _, b in tracks[0] if b[1] == 6] == [b"Start", b"Stop", b"the end: you ended it"], tracks[0])
k = take.Take(TMP / "midi", "middle", every=0.05)
k.start()
k.hear(k.t0 + 0.1, bytes((OFF, 60, 0)))          # (it was on before)
k.hear(k.t0 + 0.2, bytes((ON, 61, 90)))
k.hear(k.t0 + 0.3, bytes((ON | 3, 48, 80)))
k.hear(k.t0 + 0.31, bytes((ON | 9, 36, 80)))
check("while it runs there is already a whole file", until(lambda: k.at.exists()) and not left([b for x in parse(k.at.read_bytes())[1] for _, b in x if b[0] < 0xF0]))
time.sleep(0.35)
k.hear(k.t0 + 0.4, bytes((0xB3, 123, 0)))
k.end("the FM-1's port is gone")
k.hear(time.monotonic(), bytes((ON, 70, 90)))
k.join(5)
x = [b for t in parse(k.at.read_bytes())[1] for _, b in t if b[0] < 0xF0]
check("begun and ended in the middle: no end without a beginning, no note without an end, both counted", not left(x) and len(x) == 4 and k.counts() == {"notes": 2, "cut": 2, "not_ours": 1, "lost": 0}, (x, k.counts()))
k = take.Take(TMP / "midi", "full", every=60, most=10)
k.start()
for i in range(20):
    k.hear(time.monotonic(), bytes((ON, 40 + i, 90)))
k.end("full")
k.join(5)
check("full: it says how much found no room", k.full and k.counts()["lost"] == 10 and any(b"10 messages" in b for _, b in parse(k.at.read_bytes())[1][0]))
k = take.Take(TMP / "midi", "empty")
k.start()
k.end("x")
k.join(5)
check("no notes, no file", not k.at.exists() and not list((TMP / "midi").glob("*.part")))
k = take.Take(TMP / "gone", "disk", every=60)
k.start()
k.hear(time.monotonic(), bytes((ON, 60, 90)))
shutil.rmtree(TMP / "gone")
k.end("x")
k.join(5)
check("a disk that won't: said, and nothing hangs", bool(k.error) and not k.is_alive(), k.error)


# ---- the Station: an FM-1 that plays while it is asked
class Fm1(links.Demo):
    """answers like the demo, and notes come out of it. Its reading waits, as a port's does"""
    pair, taps, name = ("Zoomies FM-1", "Zoomies FM-1"), (), "Zoomies FM-1"
    slow = 0

    def send(self, pkt):
        self.asked = getattr(self, "asked", 0) + 1
        return False if World.deaf == "gone" else super().send(pkt)

    def read(self, timeout):
        if World.deaf:
            time.sleep(timeout)
            return None
        return super().read(timeout)

    def play(self, *msgs):
        for m in msgs:
            for tap in self.taps:
                tap(time.monotonic(), bytes(m))


class Near(gear.Gear):
    """the Gear, in this process and with made-up ports: somebody has to call mind()"""
    def __init__(self, ports, s):
        super().__init__(ports, lambda kind, what: s.do(kind, what))
        self.over_ = False
        threading.Thread(target=self.minding, daemon=True).start()

    def minding(self):
        while not self.over_:
            self.mind()
            time.sleep(0.05)

    def end(self):
        self.over_ = True
        super().end()


class World:
    deaf = False
    ins, names = ["Zoomies FM-1"], ["Zoomies FM-1", "MicroFreak", "Other FM-1", "Twin", "Twin", "IAC Driver Bus 1"]
    opened = []

    def there(self, name, out=False):
        return (World.names if out else World.ins).count(name)

    def outs(self, source):
        return [{"name": n, "why_not": links.why_not_to(n, World.names, source), "careful": bool(links.ROUND.search(n))} for n in dict.fromkeys(World.names)]

    def list(self):
        return []

    def open_out(self, name, source=()):
        o = next((o for o in self.outs(source) if o["name"] == name), None)
        if not o or o["why_not"]:
            raise C.CompanionError("notfound", o["why_not"] if o else "it isn't there any more")
        World.opened.append(Port())
        return World.opened[-1]


class Target(links.Target):
    def __init__(self):
        super().__init__("demo")
        self.device, self.link = links.Pretend(), None

    def connect(self, ports):
        if "Zoomies FM-1" not in World.ins:
            raise C.CompanionError("notfound", "no FM-1 found")
        World.deaf = False
        self.link = band.link = Fm1(self.device)
        return self.link


news = []
s = station.Station(lambda kind, **what: news.append((kind, what)), (0.05,) * 60, TMP / "sessions")
world = World()
s.ports_ = band = Near(world, s)
s.every = 0.2
s.start()


def last(kind):
    return next((w for k, w in reversed(list(news)) if k == kind), None)


def connect():
    t, e = Target(), s.epoch
    s.do("connect", t)
    until(lambda: s.state == "on" and s.epoch > e)
    return t


def send(to="MicroFreak", ch=1, clock=False, epoch=None):
    n = sum(k == "route" for k, _ in news)
    s.do("route", s.epoch if epoch is None else epoch, to, ch, clock)
    until(lambda: sum(k == "route" for k, _ in list(news)) > n)
    until(lambda: last("route")["on"] == bool(band.r))
    return last("route")["on"]


t = connect()
t.link.play((ON, 60, 100))
check("connected: nothing is armed, no port was opened", not s.route and not World.opened and t.link.taps == ())
check("refused: the FM-1 itself, another FM-1, a twin, one that isn't there, an old connection, a channel nobody has",
      not any([send("Zoomies FM-1"), send("Other FM-1"), send("Twin"), send("Nothing"), send(epoch=s.epoch - 1), send(ch=5)]) and not World.opened, World.opened)
check("a bus in this computer is offered, with a word", next(o for o in world.outs(()) if "IAC" in o["name"])["careful"])
s.do("record", "gear")
until(lambda: s.log)
at = s.at
check("it begins when it is told to", send(ch=1) and len(World.opened) == 1)
s.do("take", "notes")
until(lambda: s.take and len(t.link.taps) == 2)
asked = t.link.asked
want = []
for i in range(400):                     # (notes and questions at the same time)
    m = (ON | i % 4, 40 + i % 30, 90), (OFF | i % 4, 40 + i % 30, 0)
    want += [bytes(x) for x in m if not i % 4]
    t.link.play(*m)
    time.sleep(0.002)
until(lambda: not band.r.q)
until(lambda: t.link.asked - asked > 5)
time.sleep(0.05)
check("while its numbers are read, no note is lost, doubled or moved", World.opened[-1].got == want and t.link.asked - asked > 3, (len(World.opened[-1].got), len(want), t.link.asked - asked))
t.link.play((ON, 60, 100))
until(lambda: World.opened[-1].ringing())
World.deaf = True                        # (a question is under way, and nobody answers it)
s.do("read")
time.sleep(0.1)
t0 = time.monotonic()
s.quiet()
check("stopping doesn't wait in line behind a question", until(lambda: not World.opened[-1].ringing(), 1) and time.monotonic() - t0 < 0.3, time.monotonic() - t0)
World.deaf = False
until(lambda: s.route is None)
until(lambda: s.state == "on")
s.do("take_stop")
until(lambda: s.take is None and last("take")["on"] is False)
check("the file has all four", last("take")["at"].exists() and last("take")["counts"]["notes"] == 401, last("take"))

t = s.target
send(ch=4)
t.link.play((ON | 3, 60, 100), (ON | 3, 64, 100))
until(lambda: len(World.opened[-1].ringing()) == 2)
World.ins, World.deaf, t0, first = [], True, time.monotonic(), World.opened[-1]
s.do("read")
check("the FM-1's cable out: its notes end over there, soon", until(lambda: not first.ringing(), 3) and time.monotonic() - t0 < 1.2, time.monotonic() - t0)
check("and it is said why", until(lambda: last("route")["on"] is False) and "gone" in last("route")["words"], last("route"))
n = len(World.opened)
World.ins = ["Zoomies FM-1"]
until(lambda: s.state == "on")
t.link.play((ON | 3, 60, 100))
time.sleep(0.7)
check("the cable in again: nothing is sent until somebody says so", s.state == "on" and not s.route and len(World.opened) == n and t.link.taps == ())

send(ch=1)
t.link.play((ON, 60, 100))
until(lambda: World.opened[-1].ringing())
World.names = [x for x in World.names if x != "MicroFreak"]
check("the other one's cable out: ended, and said that a note may hang", until(lambda: last("route")["on"] is False and not s.route) and "may hang" in last("route")["words"] and last("route")["loud"], last("route"))
World.names = [*World.names, "MicroFreak"]
n = len(World.opened)
time.sleep(0.7)
check("it comes back: nothing goes there by itself, and the FM-1 is still being read", not s.route and len(World.opened) == n and s.state == "on")
send(ch=1)
t.link.play((ON, 60, 100))
until(lambda: World.opened[-1].ringing())
World.names = [*World.names, "MicroFreak"]
check("a second one of that name: ended, with ends", until(lambda: not s.route) and until(lambda: "two ports" in last("route")["words"]) and not World.opened[-1].ringing(), last("route"))
World.names.pop()
send(ch=1)
one = World.opened[-1]
t.link.play((ON, 60, 100))
until(lambda: one.ringing())
send(ch=3)
check("another choice: the first one is ended before the second begins", not one.ringing() and one.shut and s.route["channel"] == 3 and World.opened[-1] is not one)
s.do("silence", "MicroFreak", 3)
until(lambda: World.opened[-1].got[-1:] == [bytes((0xB2, 120, 0))])
check("all notes off: one channel, once, and only when asked", World.opened[-1].got == [bytes((0xB2, 123, 0)), bytes((0xB2, 120, 0))] and not any(b[0] >> 4 == 11 for p in World.opened[:-1] for b in p.got) and until(lambda: World.opened[-1].shut))
s.do("pause")
until(lambda: s.state == "paused")
check("paused questions don't stop the notes", send(ch=1))
t.link.play((ON, 66, 100))
until(lambda: World.opened[-1].ringing())
check("closing the Workbench lets go", s.end() and not World.opened[-1].ringing() and World.opened[-1].shut)
log = [json.loads(x) for x in open(at / "log.jsonl")]
mine = [e for e in log if e["kind"] == "route"]
check("the session has begins and ends, in order, and no notes", [e["what"] for e in mine[:4]] == ["begun", "ended"] * 2 and mine[-1]["what"] == "ended" and len(json.dumps(mine)) < 6000, [e["what"] for e in mine])
check("its reader understands every line", S.read_log((at / "log.jsonl").read_bytes())[1] == 0)
text = (at / "summary.md").read_text()
check("the summary has them in a table, with what isn't known", "## Notes to another instrument" in text and "may hang" in text and "isn't known" in text)
cut = S.summary_of(replay.read(at)[0], [e for e in log if not (e["kind"] == "route" and e["what"] == "ended")])
check("a log without the end of one says not known", "not known" in cut)
bad = {"t": "x", "s": 1, "kind": "route", "what": "ended", "to": "x", "channel": 1, "counts": {"notes": "many"}}
check("counts that aren't numbers are left out", not S.understood(bad))
files = dict(S.bundle_of(at)[0])
check("a bundle has them, and no MIDI file", b'"route"' in files["log.jsonl"] and not [f for f in files if f.endswith(".mid")], list(files))

shutil.rmtree(TMP, ignore_errors=True)
print(f"route: {fails} FAILED" if fails else "route: what was asked for, while it was asked for, and an end for every note")
sys.exit(fails != 0)
