# SPDX-License-Identifier: GPL-3.0-only
"""What can be on the other end, and the guard in front of it. A link is send(packet), read(seconds), drain(), close(), as in base/tools/fm1_companion.py.

One thread uses a link (station.py). The Guard lets questions through and nothing else, unless one single thing was allowed just before.
What goes to another instrument (route.py) never comes by here: it has a port and a guard of its own, and the Guard here still has the only way to the FM-1."""
import collections
import re
import shutil
import struct
import subprocess
import tempfile
import threading
import time
from pathlib import Path

from . import ROOT, S

C, INST = S.C, S.C.INST
HOST = ROOT / "app/build/host/zoomies_host"
QUESTIONS = {(C.HELLO, None), (C.FILES, C.OP_LIST), (C.FILES, C.OP_READ), (C.FILES, C.OP_SUM), (C.PARAMS, C.PQ_INFO), (C.PARAMS, C.PQ_LABELS), (C.PARAMS, C.PQ_GROUP), (C.PARAMS, C.PQ_GET)}
WORDS = {(C.HELLO, None): "who are you", (C.FILES, C.OP_LIST): "list a file", (C.FILES, C.OP_READ): "read a file", (C.FILES, C.OP_SUM): "a file's checksum", (C.PARAMS, C.PQ_INFO): "describe a number",
         (C.PARAMS, C.PQ_LABELS): "a number's labels", (C.PARAMS, C.PQ_GROUP): "a group's name", (C.PARAMS, C.PQ_GET): "read numbers", (C.PARAMS, C.PQ_SET): "CHANGE a number",
         (C.PARAMS, C.PQ_CHANGED): "a number changed"}
ASK_LOG = S.LOG + b"\xF7"


class Forbidden(Exception):
    """something was about to be sent that nobody asked for. A mistake in this program, never the FM-1's"""


def what_is(pkt):
    """a packet -> (command, operation), or None: not the companion's"""
    d = C.decode(pkt)
    return (d[0], None if d[0] == C.HELLO or not d[1] else d[1][0]) if d else None


def in_words(pkt):
    if pkt in (INST.HS_QUERY, INST.HS_FULL):
        return "anybody there?"
    if pkt[:4] == S.LOG:
        return "its log"
    return WORDS.get(what_is(pkt), f"{len(pkt)} bytes of SysEx")


class Guard:
    """the only way out. Every packet is looked at, counted, and kept in a short list for the Inspector"""
    def __init__(self, link, stop):
        self.link, self.stop, self.name = link, stop, getattr(link, "name", "")
        self.seen = collections.deque(maxlen=300)        # (when, "out" or "in", words, bytes)
        self.sent, self.allowed = 0, None

    def allow(self, pkt):
        """this one packet, once"""
        self.allowed = pkt

    def send(self, pkt):
        if self.stop.is_set():
            raise C.CompanionError("silent", "stopped")
        pkt = bytes(pkt)
        if pkt == self.allowed:
            self.allowed = None
        elif pkt not in (INST.HS_QUERY, INST.HS_FULL) and what_is(pkt) not in QUESTIONS:
            raise Forbidden(f"not sent: {in_words(pkt)}")
        self.sent += 1
        self.seen.append((time.time(), "out", in_words(pkt), len(pkt)))
        return self.link.send(pkt)

    def read(self, timeout):
        if self.stop.is_set():
            raise C.CompanionError("silent", "stopped")
        p = self.link.read(timeout)
        if p:
            self.seen.append((time.time(), "in", in_words(p), len(p)))
        return p

    def drain(self):
        self.link.drain()

    def close(self):
        self.link.close()


# ------------------------------------------------------------------------------------------------ real MIDI ports ---
class PortsLink(INST.MidoLink):
    """a MIDI port, as the installer opens it. Ordinary MIDI that comes in on it is kept only while somebody listens.
    taps: who else gets it, each hear(when, bytes), and quickly. Never SysEx: that is between the FM-1 and us, and goes to got(packet)"""
    def __init__(self, backend, name, out):
        self.hear, self.heard, self.ticks, self.taps, self.pair = False, collections.deque(maxlen=200), 0, (), (name, out)
        self.got = None
        super().__init__(backend, name, out)

    def _rx(self, msg):                  # (the MIDI library's own thread)
        if msg.type == "sysex":
            if self.got:
                self.got(bytes(msg.bytes()))
            else:                        # (before anybody asked for it, or a link used without a Gear)
                super()._rx(msg)
            return
        t, taps = time.monotonic(), self.taps
        if taps:
            b = bytes(msg.bytes())
            for tap in taps:
                tap(t, b)
        if self.hear:
            if msg.type in ("clock", "active_sensing"):
                self.ticks += 1
            else:
                self.heard.append((time.time(), str(msg)))


class PortOut:
    """another instrument's way in. Only an Outlet (route.py) writes to it"""
    def __init__(self, backend, name):
        self.mido, self.out = backend.mido, backend.mido.open_output(name)

    def write(self, b):
        self.out.send(self.mido.Message.from_bytes(b))

    def close(self):
        self.out.close()


OURS = re.compile(r"fm-?1|zoomies", re.I)
ROUND = re.compile(r"iac|through|thru|loop|virtual|\bbus\b|network", re.I)


def why_not_to(name, names, source):
    """why notes can't go to this port, or "". source: the names the FM-1 has itself"""
    return ("two ports have this name, so they can't be told apart: unplug one" if names.count(name) > 1 else "the notes come from there: they would go round in a circle" if name in source else
            "it looks like an FM-1: it would take the notes for a visitor's, and answer them" if OURS.search(name) else "")


class Ports:
    """the computer's MIDI ports, in a process of their own (gear.py). Made and used on one thread only: CoreMIDI tells the thread that came first what was plugged in"""
    def __init__(self):
        self.backend = INST.MidoBackend()                # ImportError: no mido, or no python-rtmidi
        self.backend.mido.get_input_names()              # (this is what loads python-rtmidi)
        S.careful_ports()                                # (or closing one can hang for good)
        import rtmidi
        self.ins_, self.outs_ = rtmidi.MidiIn(), rtmidi.MidiOut()        # for there(): kept, because making new ones each time can hold everybody up for 100 ms and more (measured)

    def list(self):
        """[{name, out, likely, why_not}], what looks like an FM-1 first. Only names are read: nothing is opened, nothing sent"""
        names, outs, found = self.backend.mido.get_input_names(), self.backend.output_names(), []
        for n in dict.fromkeys(names):
            out = INST.pair_output(n, outs) if n in outs or "bluetooth" not in n.lower() else None
            why = "two ports have this name, so they can't be told apart: unplug one" if names.count(n) > 1 else "" if out else "it has no way in: nothing could be asked"
            found.append({"name": n, "out": out, "likely": bool(C.INST.PORT_RE.search(n)), "why_not": why})
        return sorted(found, key=lambda p: (not p["likely"], bool(p["why_not"])))

    def outs(self, source=()):
        """[{name, why_not, careful}]: where notes could go. Only names are read"""
        names = self.backend.mido.get_output_names()
        return [{"name": n, "why_not": why_not_to(n, names, source), "careful": bool(ROUND.search(n))} for n in dict.fromkeys(names)]

    def there(self, name, out=False):
        """how many ports have exactly this name now"""
        return (self.outs_ if out else self.ins_).get_ports().count(name)

    def open_out(self, name, source=()):
        """that one and no other, if notes may go there"""
        p = next((p for p in self.outs(source) if p["name"] == name), None)
        why = p["why_not"] if p else "it isn't there any more"
        if why:
            raise C.CompanionError("notfound", f"{printable(name)}: {why}")
        try:
            return PortOut(self.backend, name)
        except Exception as e:           # (rtmidi has errors of its own)
            raise C.CompanionError("notfound", f"{printable(name)} can't be opened ({e}). Does another program have it?") from None

    def open(self, name):
        """that port and no other: by its whole name, never a part of it"""
        p = next((p for p in self.list() if p["name"] == name), None)
        if not p:
            raise C.CompanionError("notfound", f"the port {name!r} isn't there. Is it on, and is the cable in?")
        if p["why_not"]:
            raise C.CompanionError("notfound", p["why_not"])
        try:
            link = PortsLink(self.backend, name, p["out"])
        except Exception as e:           # (rtmidi has errors of its own)
            raise C.CompanionError("silent", f"the port {name!r} can't be opened ({e}). Does another program have it?") from None
        return link


# ------------------------------------------------------------------------------------------------- the simulator ---
class Simulator(C.ServeLink):
    """the instrument's own code on this computer. Its clock stands still between questions, so it is moved on by hand (advance)"""
    name, PATIENCE = "the simulator", 10.0

    def __init__(self, keep, host=HOST):
        """keep: a folder for its flash, so that it is the same one after a reconnect"""
        if not Path(host).is_file():
            raise C.CompanionError("notfound", "the simulator isn't built yet. Checks has a button for it, or: ./build.sh --host")
        keep = Path(keep)
        keep.mkdir(parents=True, exist_ok=True)
        mine = keep / "zoomies_host"     # (a copy, so that building a new one doesn't pull this one away)
        if not mine.exists():
            shutil.copy2(host, mine)
        self.p = subprocess.Popen([str(mine), "--serve", str(keep)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, bufsize=1, start_new_session=True)
        self.q, self.step, self.at = [], 5, time.monotonic()
        self.run(600)

    def cmd(self, line):
        late = threading.Timer(self.PATIENCE, self.p.kill)       # (it has no timeout of its own)
        late.start()
        try:
            return super().cmd(line)
        except (OSError, ValueError):
            raise C.CompanionError("silent", "the simulator stopped") from None
        finally:
            late.cancel()

    def advance(self):
        """as much time as went by here, ten seconds at most"""
        t = time.monotonic()
        ms, self.at = min(int((t - self.at) * 1000), 10000), t
        if ms > 0:
            self.run(ms)

    def hands(self, what):
        """somebody's hands on the simulator, and only there: an FM-1 has an owner"""
        if what == "next place":
            self.cmd("turn 2 1")
            self.run(400)
        elif what == "play":
            for k in (53, 57, 60, 65):
                self.cmd(f"key {k} 100")
                self.run(180)
                self.cmd(f"key {k} 0")
                self.run(70)

    def close(self):
        try:
            super().close()
        except (OSError, ValueError, subprocess.TimeoutExpired):
            pass
        if self.p.poll() is None:
            self.p.kill()
            self.p.wait(5)
        self.p.stdout.close()


# ------------------------------------------------------------------------------------------------------ the demo ---
PLACES = ["BIG ROOM, SMALL CAT", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", "UNDER THE SOFA"]
VISITS = (4, 2, 0)                       # where the demo goes, STAY seconds each
STAY = 40
MIDDLE = {4: 52, 2: 74, 0: 50}           # made up
PRETEND = 90                             # a number only the demo has, so that changing one can be tried


class Pretend:
    """answers as an FM-1 with Zoomies does. Every value is made up here, from the seconds since it began: the same each time"""
    def __init__(self, clock=time.monotonic):
        self.clock, self.t0, self.knob, self.told, self.fewer, self.most, self.late = clock, clock(), 50, 0, 0, [0] * 9, [0] * 9
        self.who = ("FM-1_DEMO", "ZOOMIES DEMO", "made-up", "")
        self.tune = (ROOT / "site/examples/calm.zoomies").read_bytes()
        self.params = [(1, 0, "Load now", "%", []), (2, 0, "Notes at once", "", []), (3, 0, "Times a note had to go", "", []), (4, 0, "Cores", "", []),
                       (5, 0, "Second core off because", "", ["it isn't", "it misread", "it was late", "it is barred", "it faulted", "no answer"]),
                       (6, 0, "What plays", "", ["the loop", "the living band", "nothing", "four patterns"]), (7, 0, "Saved boxes", "", ["none found", "all read", "some can't be read", "from a later Zoomies", "can't be read"]),
                       (8, 0, "Boxes that can't be read", "", []), *((20 + i, 1, n, "%", []) for i, n in enumerate(PLACES)), *((40 + i, 2, n, "", []) for i, n in enumerate(PLACES)), (PRETEND, 3, "Pretend knob", "%", [])]
        self.groups = ["The FM-1", "Highest load", "Blocks too late", "Only in this demo"]

    def now(self):
        return max(int(self.clock() - self.t0), 0)

    def place(self, t):
        return VISITS[t // STAY % len(VISITS)]

    def load(self, t):
        w = self.place(t)
        return MIDDLE[w] + (t * 7 + w * 3) % 11 - 5 + (12 if w == 2 and t % STAY in (24, 25, 26) else 0)

    def value(self, i):
        t = self.now()
        while self.told < t:             # (a second at a time, so that a long demo doesn't count from the start each time)
            self.told += 1
            x, w, high = self.told, self.place(self.told), self.load(self.told) > 84
            self.fewer += high and not self.load(x - 1) > 84
            if x % STAY:                 # (a place's first second isn't held against it, as on an FM-1)
                self.most[w] = max(self.most[w], self.load(x))
                self.late[w] += x % STAY == 30 and w != 4
        if i == PRETEND:
            return self.knob
        return {1: self.load(t), 2: 5 if self.load(t) > 84 else 6, 3: self.fewer, 4: 2, 5: 0, 6: 3, 7: 1, 8: 0}[i] if i < 20 else (self.most if i < 40 else self.late)[i % 20]

    def creation(self):
        x = bytearray(self.tune[:-4])
        x[8 + 10] = self.place(self.now())
        return bytes(x) + S.zlib.crc32(bytes(x)).to_bytes(4, "little")

    def answer(self, pkt):
        """-> the packets that come back"""
        if pkt == ASK_LOG:
            return [S.LOG + x + b"\xF7" for x in (b"no crash recorded (made up)", b"gap 00002EE0 late 00000001 tick 00000010", b"end")]
        d = C.decode(pkt)
        if not d:
            return []
        cmd, b = d
        z = lambda *w: b"".join(x.encode() + b"\0" for x in w)       # noqa: E731
        if cmd == C.HELLO:
            r = struct.pack("<BIHHHH", 3, 0b111, 256, 512, 1, len(self.params)) + z(*self.who) + bytes(6) + z("") + bytes([2, C.FILES, 1, C.PARAMS, 1])
        elif cmd == C.FILES:
            op, i = struct.unpack_from("<BH", b)
            data, head = self.creation(), struct.pack("<BBH", op, 0 if i == 0 else C.ST_NONE, i)
            r = head + (struct.pack("<HBBII", 1, 1, 1, len(data), len(data)) + z("now-playing.zoomies") if op == C.OP_LIST else
                        struct.pack("<II", len(data), S.zlib.crc32(data)) if op == C.OP_SUM else self.piece(data, b) if op == C.OP_READ else b"")
            if op not in (C.OP_LIST, C.OP_SUM, C.OP_READ):
                r = struct.pack("<BBH", op, 3, i)
        elif cmd == C.PARAMS:
            r = self.number(b[0], b[1:], z)
        else:
            return []
        return [INST.frame(cmd, r)]

    def piece(self, data, b):
        off, n = struct.unpack_from("<IH", b, 3)
        return struct.pack("<I", off) + data[off:off + min(n, 256)]

    def number(self, op, b, z):
        if op == C.PQ_GROUP:
            return bytes([op, 0 if b[0] < len(self.groups) else C.ST_NONE, b[0], len(self.groups)]) + (z(self.groups[b[0]]) if b[0] < len(self.groups) else b"")
        if op == C.PQ_INFO:
            i, = struct.unpack("<H", b)
            r = bytes([op, 0 if i < len(self.params) else C.ST_NONE]) + struct.pack("<HH", i, len(self.params))
            if i < len(self.params):
                pid, group, name, unit, labels = self.params[i]
                r += struct.pack("<HBBBiiiH", pid, bool(labels), group, pid != PRETEND, 0, len(labels) - 1 if labels else 100 if pid == PRETEND else 9999, 0, len(labels)) + z(name, unit)
            return r
        if op == C.PQ_LABELS:
            i, first = struct.unpack("<HH", b)
            some = self.params[i][4][first:]
            return bytes([op, 0]) + struct.pack("<HHB", i, first, len(some)) + z(*some)
        ids = {p[0] for p in self.params}
        if op == C.PQ_GET:
            want = [i for i in struct.unpack(f"<{len(b) // 2}H", b) if i in ids]
            return bytes([op, 0, len(want)]) + b"".join(struct.pack("<Hi", i, self.value(i)) for i in want)
        if op == C.PQ_SET:
            i, v = struct.unpack("<Hi", b)
            if i != PRETEND:
                return bytes([op, C.ST_NONE if i not in ids else 3]) + struct.pack("<Hi", i, self.value(i) if i in ids else 0)
            self.knob = max(0, min(v, 100))
            return bytes([op, 0]) + struct.pack("<Hi", i, self.knob)
        return bytes([op, 9])


class Demo:
    """a link to a Pretend, inside this program"""
    name = "the demo"

    def __init__(self, pretend=None):
        self.device, self.q = pretend or Pretend(), collections.deque()

    def send(self, pkt):
        self.q.extend(self.device.answer(bytes(pkt)))
        return True

    def read(self, timeout):
        return self.q.popleft() if self.q else None

    def drain(self):
        self.q.clear()

    def close(self):
        self.q.clear()


# --------------------------------------------------------------------------------------------- what to connect to ---
class Target:
    """what somebody chose. mode: device, simulator or demo. (A recorded session is no target: replay.py has no link at all)"""
    def __init__(self, mode, name=""):
        self.mode, self.name, self.folder, self.device = mode, name or {"simulator": "the simulator", "demo": "the demo"}.get(mode, ""), None, None

    def connect(self, ports):
        """-> a new link. ports: a function that gives the Ports"""
        if self.mode == "demo":
            self.device = self.device or Pretend()
            return Demo(self.device)
        if self.mode == "simulator":
            self.folder = self.folder or tempfile.mkdtemp(prefix="zoomies-workbench-")
            return Simulator(self.folder)
        return ports().open(self.name)

    def forget(self):
        if self.folder:
            shutil.rmtree(self.folder, ignore_errors=True)
            self.folder = None


def printable(name):
    """a port's name, fit to show: no control characters"""
    return re.sub(r"[\x00-\x1f\x7f-\x9f]", "?", str(name))
