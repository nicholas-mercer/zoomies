#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes down what an FM-1 says about itself while somebody plays it. It only reads: no knob is turned, nothing is saved
or started over on the FM-1, nothing leaves this computer. What the numbers mean: docs/performance/README.md

    fm1_session.py start NAME                                  the short way: tools/session.sh NAME
    fm1_session.py record --package FILE.fwsc --commit SHA     every 5 seconds, until q or Ctrl-C
    fm1_session.py backup --to DIR                             every box and what is playing, into a new folder
    fm1_session.py check DIR                                   opens each of them in the simulator (./build.sh --host first)
    fm1_session.py summary DIR                                 the summary again, from the log (after a crash of this one)
    fm1_session.py bundle DIR                                  what a zip of it to show somebody would have in it. Asks no FM-1
    fm1_session.py bundle DIR --to FILE.zip                    makes that zip. It sends it nowhere: read it before you do

While it records, type and press Enter:
    kick swallows the bass         a note, with the time you pressed Enter
    + that chord                   the same, and a copy of what is playing (.zoomies)
    c                              a mark: c a click, w another world, k knobs, s a save, m a clock or notes from outside, x the cable
    c: on the downbeat             a mark, and words
    log                            asks for the FM-1's own log: its last crash, and the longest its interrupts were off. Asking sets the second
                                   back to nothing on the FM-1, so it is never asked by itself (--log: at the start and the end, too)
    q                              the end

It writes the world, the tune's seed, tempo and key, and where the knobs are, each time they change. Never the notes, unless you type +.

The copy has the tune, the sound, the key, who is asleep. It has not: echoes and tails still sounding, toys and keys you held,
yarn in the air, where in the song you were. A short sound recording has those.
Needs mido and python-rtmidi, and the FM-1 to itself: close the website, the DAW and any other program that talks to it."""
import argparse
import contextlib
import datetime
import faulthandler
import gc
import hashlib
import io
import json
import os
import platform
import queue
import re
import signal
import stat
import subprocess
import sys
import tempfile
import threading
import time
import tomllib
import traceback
import zipfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "base" / "tools"))
import fm1_companion as C  # noqa: E402

LOST = (C.CompanionError, OSError, ValueError)   # (ValueError: a pipe that is closed)
WAITS = (1, 2, 4, 8, 15, 30, 30, 30, 30, 30)     # seconds before each try to find it again: three minutes, then it is the end
LOG = b"\xF0\x7D\x4C\x47"                        # asks for the log (base/device/main_fm1.c log_frame). It clears "gap", "late", "tick" and "lock" there, so only when told to
FEWER, CORES, PLAYS, BOXES, HIGHEST, LATE, MISSED = 3, 4, 6, 7, "Highest load", "Blocks too late", "Requests missed"
WHEN, LEFT_OUT, SAVES = "Too late, by when", "Left out, by when", "Saves"        # a measuring build's (app/load.h)
MARKS = {"c": "a click", "w": "another world", "k": "knobs", "s": "a save", "m": "a clock or notes from outside", "x": "the cable"}
CLOSING = 5.0                                    # seconds a port may take to close. After that it never will
LONGEST_LOG = 64 << 20                           # bytes: weeks of readings. Then it stops, and says so
KEYS = "C C# D D# E F F# G G# A A# B".split()
MOODS = "MOODY MIDNIGHT SPOOKY SUNNY COZY".split()       # (app/vibes.h MOOD_NAME)


def now():
    return datetime.datetime.now().astimezone().isoformat(timespec="milliseconds")


def new_folder(where, name):
    """one that was not there: nothing is ever written over"""
    at = Path(where).expanduser() / (name + datetime.datetime.now().strftime("-%Y%m%d-%H%M%S"))
    at.mkdir(parents=True)
    return at


def creation(data, vibes=()):
    """what a .zoomies says of itself (app/save/creation.h), or None: not one, or damaged"""
    if len(data) != 250 or data[:4] != b"ZOOM" or data[4] != 5 or zlib.crc32(data[:-4]) != int.from_bytes(data[-4:], "little"):
        return None
    c = data[8:]
    return {"version": data[4], "vibe": vibes[c[10]] if c[10] < len(vibes) else c[10], "bpm": int.from_bytes(c[8:10], "little") / 10, "key": KEYS[(c[12] & 15) % 12], "mood": MOODS[c[12] >> 4] if c[12] >> 4 < len(MOODS) else c[12] >> 4, "caught": bool(c[14] & 16),
            "asleep": [who for i, who in enumerate(("Pancake", "Zed", "G", "Mr. Pickles")) if c[15] >> i & 1]}


def playing(data, vibes=()):
    """what is on, from the same bytes: enough to know the conditions, not enough to play it (no notes)"""
    what = creation(data, vibes)
    if not what:
        return None
    c = data[8:]
    return {"world": c[10], "name": what["vibe"], "seed": int.from_bytes(c[:4], "little"), **{k: what[k] for k in ("bpm", "key", "mood", "caught", "asleep")}, "knobs": list(c[-32:-4])}


def fm1s(backend, port):
    """the names of the ports an FM-1 could be behind, one of them asked for by name or not"""
    names = getattr(getattr(backend, "mido", None), "get_input_names", backend.input_names)()        # (as they are: two of the same name are two)
    return [n for n in names if (port.lower() in n.lower() if port else C.INST.PORT_RE.search(n))]


def only_one(backend, port):
    """stops if two FM-1s answer: nobody would know whose numbers these are"""
    names = fm1s(backend, port)
    if len(names) < 2:
        return
    if len(set(names)) < len(names):
        raise SystemExit(f"two MIDI ports are both called {max(names, key=names.count)!r}. Unplug one of them: they can't be told apart")
    there = []
    for n in names:
        out = C.INST.pair_output(n, backend.output_names())
        try:
            link = backend.open(n, out) if out else None
        except Exception:                # (a port that can't be opened is not one to talk to)
            link = None
        if link:
            try:
                if C.INST.handshake(link, 2):
                    there.append(n)
            finally:
                link.close()
    if len(there) > 1:
        raise SystemExit("more than one FM-1 answers: " + ", ".join(map(repr, there)) + ". Say which: --port and part of its name")


def not_there(backend, port):
    """why nothing was found, and what to do about it"""
    names = fm1s(backend, port)
    if names:
        return f"there is a port ({names[0]!r}), but nothing answers on it. Close the Play page, the installer, the DAW and any other recorder; then the cable out and in again"
    return (f"no MIDI port has {port!r} in its name" if port else "no FM-1 on USB") + ". Is it on, and is the cable one that carries data?"


def close_input(port):
    """instead of mido's Input._close, which can hang for good: python-rtmidi waits in close_port for the message that is just coming in, and that waits for Python, which
    close_port keeps to itself. mido takes its callback off first, but puts another on. So: off, a moment for the one that is on its way, and then nothing needs Python any more"""
    rt = port._rt
    held = gc.get_referents(rt)          # (cancel_callback frees what that last one still uses, and Python crashes. So it is kept until the port is shut)
    rt.cancel_callback()
    time.sleep(0.05)
    rt.close_port()
    rt.delete()
    del held


def careful_ports():
    """from now on every MIDI input in this program is closed that way, whoever opened it (base/tools does, too). ImportError: no python-rtmidi"""
    from mido.backends import rtmidi
    rtmidi.Input._close = close_input


@contextlib.contextmanager
def bounded():
    """for closing a port: if it takes longer than CLOSING, the program ends there and then (exit code 1), and says where it was. Not Python's doing, so it works when Python is stuck"""
    faulthandler.dump_traceback_later(CLOSING, exit=True, file=sys.__stderr__)
    try:
        yield
    finally:
        faulthandler.cancel_dump_traceback_later()


def leave(code):
    """the end of the program, with ports open or not: the system takes them back. Python's own end would close them first, and could hang"""
    for f in (sys.stdout, sys.stderr):
        try:
            f.flush()
        except (OSError, ValueError):    # (its window is gone)
            pass
    os._exit(code)


def connector(a):
    """-> a function that finds the FM-1 (or the simulator). Once found, only its own port is asked again"""
    if a.serve_cmd:
        return lambda: C.ServeLink(a.serve_cmd)
    try:
        backend = C.INST.MidoBackend()
        careful_ports()
    except ImportError:
        raise SystemExit("needs mido and python-rtmidi (pip install mido python-rtmidi)")
    port = [a.port]
    only_one(backend, a.port)

    def find():
        try:
            link = C.find(backend, port[0])
        except C.CompanionError as e:
            raise C.CompanionError(e.code, not_there(backend, port[0])) from None
        port[0] = link.name
        return link
    return find


def crash_report(link):
    """the log's lines, [] if it did not answer. (The simulator doesn't.) Asking starts some of it over: see LOG"""
    out = []
    link.send(LOG + b"\xF7")
    end = time.monotonic() + 2.0
    while (left := end - time.monotonic()) > 0:
        p = link.read(left)
        if p and p[:4] == LOG:
            text = p[4:-1].decode("latin-1")
            if text == "end":
                return out
            out.append(text)
    return out


class Log:
    """a session's log.jsonl, a line at a time"""
    def __init__(self, at):
        self.t0 = time.monotonic()
        self.f = open(Path(at) / "log.jsonl", "a", encoding="utf-8")

    def write(self, kind, **what):
        """-> the line, as anybody who reads the log will have it"""
        line = json.dumps({"t": what.pop("t", None) or now(), "s": round(time.monotonic() - self.t0, 2), "kind": kind, **what}, ensure_ascii=False)
        self.f.write(line + "\n")
        self.f.flush()                   # (what is written stays, however this ends)
        return json.loads(line)

    def full(self):
        return self.f.tell() > LONGEST_LOG

    def close(self):
        self.f.close()


class Watch:
    """asks an FM-1, and hands on what it hears: write(kind, **what) gets each thing, in the words of LINES. One thread's: one question at a time"""
    def __init__(self, connect, write, log=False, say=print):
        self.connect, self.write, self.log, self.say = connect, write, log, say
        self.link, self.c, self.about, self.last, self.now, self.looks = None, None, None, {}, None, True

    def open(self):
        """finds it. What its numbers are called is asked once, and again only if it came back as something else"""
        self.link = self.connect()
        self.c = C.Client(self.link, timeout=1.0, tries=2)
        h = self.c.hello()
        who = {k: h[k] for k in ("name", "app_version", "identity", "version", "services", "params", "files", "extras")}
        if not self.about or self.about["device"] != who:
            again = self.about is not None
            self.about = {"device": who, "params": self.c.params()}
            self.write("device", **self.about)
            if again:
                self.say("  it came back as another build")
        self.looks, self.now = bool(who["files"]), None
        if self.log:
            self.write("crash report", lines=crash_report(self.link))

    def close(self):
        if self.link:
            try:
                self.link.close()
            except Exception:            # (what is gone can't be closed)
                pass
        self.link = self.c = None

    def sample(self):
        t = time.monotonic()
        v = self.c.get([p["id"] for p in self.about["params"]])
        gone = [p["id"] for p in self.about["params"] if counts_up(p) and v.get(p["id"], 0) < self.last.get(p["id"], 0)]
        if gone:
            self.write("restart", ids=gone)      # they only go back when it starts again
            self.say("  its counters started over: it restarted, or was switched off and on")
        self.last = v
        took = time.monotonic() - t
        try:
            now = self.look()            # (written first: a reading belongs to what was on when it was taken)
        except LOST:
            self.write("sample", v=v, ms=round(took * 1000), world=None)
            raise
        if now and now != self.now:
            self.write("now", now=now)
        self.now = now or self.now
        self.write("sample", v=v, ms=round(took * 1000), world=now["world"] if now else None)

    def look(self):
        """what is on, in one question. None: this one can't say, or not just now"""
        if not self.looks:
            return None
        st, b = self.c.file_op(C.OP_READ, 0, bytes(4) + (256).to_bytes(2, "little"))
        got = playing(b[4:], vibe_names(self.about)) if st == C.ST_OK else None
        if not got and st != C.ST_BUSY and self.now is None:
            self.looks = False           # (an older build's, or a later one's: not asked again)
            self.write("no world", why=f"it plays something this can't read (answer {st}, {max(len(b) - 4, 0)} bytes)")
        return got

    def snapshot(self, at):
        for k in range(5):               # (the tune may move on between its checksum and its bytes: then once more)
            try:
                data = self.c.read(0)
                break
            except C.CompanionError as e:
                if e.code != "failed" or k == 4:
                    raise
        name = datetime.datetime.now().strftime("now-%H%M%S-%f")[:-3] + ".zoomies"
        (Path(at) / name).write_bytes(data)
        what = creation(data, vibe_names(self.about))
        self.write("copy", file=name, creation=what)
        self.say(f"  copied: {name}" + (f"  ({what['vibe']})" if what else "  (which this can't read)"))


class Session(Watch):
    """a recording from the command line: what it hears goes into the log, and so does what is typed"""
    def __init__(self, at, connect, every, waits=WAITS, log=False):
        self.at, self.every, self.waits, self.typed, self.out = Path(at), every, waits, queue.Queue(), Log(at)
        super().__init__(connect, self.out.write, log)

    def take(self, line):
        """something typed -> False: the end"""
        t, s = line
        if s.strip().lower() in ("q", "quit"):
            return False
        if s.strip().lower() == "log":
            if self.c:
                self.write("crash report", lines=crash_report(self.link))
                print("  asked for its log. (Its longest gap counts from nothing again)")
            return True
        mark, _, words = s.partition(":")
        if mark.strip().lower() in MARKS:
            mark = MARKS[mark.strip().lower()]
            self.write("mark", t=t, mark=mark, text=words.strip())
            print(f"  marked: {mark}" + ("" if self.c else " (it isn't answering)"))
            return True
        copy = s.startswith("+")
        self.write("note", t=t, text=s.lstrip("+").strip())
        print("  noted" + ("" if self.c else " (it isn't answering)"))
        if copy and self.c:
            self.snapshot(self.at)
        elif copy:
            self.write("no copy", why="it wasn't answering")
        return True

    def wait(self, seconds):
        """-> False: the end. What is typed is dealt with meanwhile"""
        end = time.monotonic() + seconds
        while True:                      # (what was typed already comes first, however late it is)
            try:
                line = self.typed.get(timeout=max(end - time.monotonic(), 0.001))
            except queue.Empty:
                return True
            if not self.take(line):
                return False

    def close(self):
        """only to look for it again. All there is so far is summed up first, because this can be the end (bounded)"""
        if self.link:
            with contextlib.suppress(OSError, ValueError):       # (a summary that can't be written is no reason to stop)
                summary(self.at)
                sys.stdout.flush()
            with bounded():
                super().close()
        self.link = self.c = None

    def lost(self, why):
        """-> True: it is back. None: q, meanwhile"""
        self.write("gap", why=str(why))
        print(f"  lost it ({why}). Looking again. Notes still count\n  (If this stops by itself now, the MIDI driver hung. Nothing is lost. For Claude: Read the FM-1 session in {self.at})")
        self.close()
        for w in self.waits:
            if not self.wait(w):
                return None
            try:
                self.open()
            except LOST:
                self.close()
                continue
            self.write("back")
            print("  back")
            return True
        return False

    def run(self, minutes=None):
        """-> how it ended"""
        try:
            try:
                self.open()
            except LOST as e:
                self.c = None            # (not closed: see end)
                return f"never found: {e}"
            due = time.monotonic()
            while minutes is None or time.monotonic() - self.out.t0 < minutes * 60:
                try:
                    self.sample()
                    due = max(due + self.every, time.monotonic())        # (late is late: never two at once to catch up)
                    if not self.wait(due - time.monotonic()):
                        return "you ended it"
                    if self.out.full():
                        return "the log is full"
                except LOST as e:
                    back = self.lost(e)
                    if back is None:
                        return "you ended it"
                    if not back:
                        return "it did not come back"
                    due = time.monotonic()
            return "the time was up"
        except KeyboardInterrupt:
            return "Ctrl-C"

    def end(self, how):
        """the log's last line. The port stays open: closing it can hang, and there is a summary to write. The end of the program closes it (leave)"""
        if self.c and self.log:
            try:
                self.write("crash report", lines=crash_report(self.link))
            except LOST:
                pass
        self.write("end", how=how)
        self.out.close()


def counts_up(p):
    return p["id"] == FEWER or p["group"] in (HIGHEST, LATE, WHEN, LEFT_OUT) or p["name"] in (MISSED, SAVES)


def vibe_names(about):
    return [p["name"] for p in about["params"] if p["group"] == HIGHEST]


# what each kind of line has (Session.write), besides when. A line without it, or cut short, is counted and left out
LINES = {"device": {"device": dict, "params": list}, "sample": {"v": dict}, "note": {"text": str}, "copy": {"file": str, "creation": (dict, type(None))},
         "crash report": {"lines": list}, "restart": {"ids": list}, "gap": {"why": str}, "no copy": {"why": str}, "back": {}, "end": {"how": str},
         "mark": {"mark": str, "text": str}, "now": {"now": dict}, "no world": {"why": str},
         "route": {"what": str, "to": str, "channel": int}, "take": {"what": str, "file": str}}
MAYBE = {"sample": {"ms": int, "world": (int, type(None))},      # what an older recorder didn't write
         "route": {"clock": bool, "why": str, "counts": dict}, "take": {"why": str, "counts": dict}}     # (the Workbench's: notes handed on to another instrument, and into a file. Never the notes themselves)
COUNTED = ("notes", "ends", "clocks", "starts_and_stops", "lost", "too_late", "not_ours", "let_go", "undelivered", "worst_ms", "cut")
NOW = {"world": int, "name": (str, int), "seed": int, "bpm": (int, float), "key": str, "mood": (str, int), "caught": bool, "asleep": list, "knobs": list}
DEVICE = ("name", "app_version", "identity", "version", "services", "params", "files")
PARAM = ("id", "type", "group", "flags", "min", "max", "def", "name", "unit", "labels", "index")
COPY = ("version", "vibe", "bpm", "key", "mood", "caught", "asleep")


def understood(e):
    if not isinstance(e, dict) or not isinstance(e.get("t"), str) or type(e.get("s")) not in (int, float) or not 0 <= e["s"] < 1e9 or e.get("kind") not in LINES \
            or not all(isinstance(e.get(k), t) for k, t in LINES[e["kind"]].items()) or not all(isinstance(e[k], t) for k, t in MAYBE.get(e["kind"], {}).items() if k in e):
        return False
    if e["kind"] == "now":
        return all(isinstance(e["now"].get(k), t) for k, t in NOW.items()) and all(type(k) is int for k in e["now"]["knobs"])
    if e["kind"] == "device":
        return all(k in e["device"] for k in DEVICE) and all(isinstance(p, dict) and {"id", "group", "name", "labels"} <= p.keys() and isinstance(p["labels"], (list, type(None))) for p in e["params"])
    if e["kind"] in ("route", "take"):
        return all(type(v) is int for v in e.get("counts", {}).values())
    if e["kind"] == "copy":
        return e["creation"] is None or all(k in e["creation"] for k in COPY)
    return e["kind"] != "sample" or all(type(v) is int for v in e["v"].values())


def read_log(raw):
    """a log's bytes -> its lines, in the order they were written, and how many couldn't be understood"""
    log, bad = [], 0
    for line in raw.decode("utf-8", "replace").split("\n"):
        if not line.strip():
            continue
        try:
            e = json.loads(line)
        except (ValueError, RecursionError):
            e = None
        if understood(e):
            log.append(e)
        else:
            bad += 1
    return log, bad


def summary(at):
    """summary.md, from what the log has. The log's last line may be cut short"""
    at = Path(at)
    text = summary_of(json.loads((at / "session.json").read_text(encoding="utf-8")), read_log((at / "log.jsonl").read_bytes())[0])
    (at / "summary.md").write_text(text, encoding="utf-8")


def stretches(log):
    """the readings in runs that belong together: a new one after each gap and each restart, because nobody knows what the counters did meanwhile"""
    out, new = [], True
    for e in log:
        if e["kind"] in ("gap", "restart", "device"):
            new = True
        elif e["kind"] == "sample":
            if new:
                out.append([])
                new = False
            out[-1].append(e)
    return out


def been(run, every):
    """{world: seconds}: how long each was seen on, from one reading to the next. None: seconds nobody can put anywhere"""
    out = {}
    for a, b in zip(run, run[1:]):
        long = b["s"] - a["s"]
        known = a.get("world") if a.get("world") == b.get("world") and long <= 3 * every + 2 else None       # (changed in between, or readings missing)
        out[known] = out.get(known, 0) + long
    return out


def minutes(s):
    return f"{int(s // 60)}:{int(s % 60):02d}"


def summary_of(given, log):
    about = next((e for e in reversed(log) if e["kind"] == "device"), None)
    samples = [e for e in log if e["kind"] == "sample"]
    every = given["every"] if isinstance(given["every"], (int, float)) else 5.0
    out = ["# A session with an FM-1" + (f": {given['name']}" if given.get("name") else ""), ""]
    if given.get("made_up"):
        out += ["**Every number here was made up by the Workbench's demo.** No FM-1 and no simulator said any of it.", ""]
    elif given.get("simulator"):
        out += ["**This was the simulator, not an FM-1. It says nothing about how an FM-1 keeps up,** and its clock stands still between questions, so what it says was left out means nothing.", ""]
    out += [f"- Began {given['began']}. Lasted {log[-1]['s'] / 60:.1f} minutes, {len(samples)} readings, one every {given['every']} s" if log else "- Nothing was written",
            f"- Ended: {log[-1]['how'] if log and log[-1]['kind'] == 'end' else 'without an end: it was cut off'}",
            "- What the words and numbers mean: `docs/performance/README.md`. Every reading, with its time: `log.jsonl`"]
    out += ["", "## Which build", "", "| Who says so | What |", "| --- | --- |"]
    worked = given.get("worked_out") if isinstance(given.get("worked_out"), dict) else {}
    d, ps = (about["device"], about["params"]) if about else (None, [])
    names = {p["id"]: p for p in ps}
    measuring = any(p["id"] >= 100 for p in ps)
    if d:
        extras = d.get("extras") if isinstance(d.get("extras"), dict) else {}
        out.append(f"| The FM-1 | {d['name']} {d['app_version']} ({d['identity']}), {d['params']} numbers: " + ("a measuring one" if measuring else "the ordinary one")
                   + (", " + ", ".join(f"{k} `{v}`" for k, v in extras.items()) if extras else "") + " |")
        out.append("| The FM-1 | " + ("It says what plays is four patterns: a build with the engine this one reads" if PLAYS in names and "four patterns" in (names[PLAYS]["labels"] or []) else
                                      "It doesn't say that four patterns play: **another build**, and this can't read its copies") + " |")
    out += [f"| You | Commit `{given['commit']}`, package `{given['package_sha256']}`" + (f" ({given['package']})" if given["package"] else "") + f", memory chip: {given.get('chip') or 'not written down'} |"]
    if worked:
        out.append(f"| Worked out from the version it says | The release `{worked.get('tag')}`, commit `{worked.get('commit')}`, package `{worked.get('package_sha256') or 'not known here'}`. Likely, not proved |")
        if re.fullmatch(r"[0-9a-f]{64}", str(given["package_sha256"])) and worked.get("package_sha256") not in (None, given["package_sha256"]):
            out.append("| | **Those two don't agree: the package you gave isn't the one published under that version** |")
    if not (d and d.get("extras")):
        out.append("| Nobody | The FM-1 can't confirm a commit or a checksum. Every test build calls itself the same |")
    if not about or not samples:
        return "\n".join(out + ["", "No readings. The log says why."]) + "\n"

    runs, places = stretches(log), vibe_names(about)
    out += ["", "## Where it was, and how hard it worked", ""]
    if len(runs) > 1:
        out += [f"**{len(runs)} stretches.** It was gone, not asked, or started over in between, so their counters aren't added up.", ""]
    for n, run in enumerate(runs):
        first, last, seen = run[0]["v"], run[-1]["v"], been(run, every)
        sees = any(e.get("world") is not None for e in run)
        if len(runs) > 1:
            out += [f"Stretch {n + 1}, from {minutes(run[0]['s'])} to {minutes(run[-1]['s'])}:", ""]
        out += ["| Place | On for | Highest load, %: before, after | Blocks too late: before, after |", "| --- | --- | --- | --- |"]
        for v, name in enumerate(places):
            a, b, x, y = (r.get(str(i + v), "") for i in (20, 40) for r in (first, last))
            on = minutes(seen[v]) if v in seen else "a moment" if any(e.get("world") == v for e in run) else "**not visited**" if sees else "not known"
            full = " (at its limit)" if any(str(i + v) in last and i + v in names and last[str(i + v)] >= names[i + v].get("max", 9999) for i in (20, 40)) else ""
            out.append(f"| {name} | {on} | {f'{a}, {b}' if b or v in seen else '-'} | {f'{x}, {y}' if y or v in seen else '-'}{full} |")
        if seen.get(None, 0) >= 1 and sees:
            out += ["", f"{minutes(seen[None])} more were across a change of place or missing readings, so they belong to none."]
        for i in (FEWER, CORES):
            if i in names:
                out += [""] * (i == FEWER) + [f"- {names[i]['name']}: {first.get(str(i))} before, {last.get(str(i))} after"]
        out.append("")
    gaps = [round(b["s"] - a["s"], 1) for run in runs for a, b in zip(run, run[1:])]
    slow = [e["ms"] for e in samples if "ms" in e]
    out += ["Before and after are what it had counted **since it was switched on**, when this began and when it ended. A place that wasn't visited says nothing, and a 0 there is not a pass. "
            "The load is an average over some 16 blocks, so a single slow block hardly shows in it.", "",
            f"Readings: {len(samples)}. Longest between two: {max(gaps, default=0)} s" + (f". Slowest answer: {max(slow)} ms" if slow else "")
            + f". Missing: about {sum(max(round(g / every) - 1, 0) for g in gaps)}, not counting gaps"]

    tell, late, was, now, moved, marks = [], [], None, None, None, [e for e in log if e["kind"] in ("mark", "note")]
    for e in log:
        k = e["kind"]
        if k == "sample":
            for p in ps:
                a, b = (was["v"] if was else e["v"]).get(str(p["id"]), 0), e["v"].get(str(p["id"]), 0)
                if b > a and counts_up(p) and p["group"] != HIGHEST:
                    tell.append((e, f"{p['group']}, {p['name']}: {a} → {b}" if p["name"] != SAVES else f"it saved ({a} → {b})"))
                    if p["group"] in (LATE, WHEN):
                        near = [m for m in marks if was["s"] - 10 <= m["s"] <= e["s"] + 10]
                        late.append((e, f"{p['group']}, {p['name']}: {a} → {b}, some time in the {e['s'] - was['s']:.1f} s before this reading"
                                     + (f". {moved[1]}, seen {e['s'] - moved[0]['s']:.0f} s before it" if moved else "")
                                     + ("; you wrote " + ", ".join(f"\"{(m.get('mark', '') + ' ' + m['text']).strip()}\" at {minutes(m['s'])}" for m in near) if near else "")))
                elif p["id"] in (CORES, PLAYS) and a != b:
                    tell.append((e, f"{p['name']}: {p['labels'][a] if p['labels'] else a} → {p['labels'][b] if p['labels'] else b}"))
            was = e
        elif k == "now":
            n = e["now"]
            what = ("the place changed" if now and n["world"] != now["world"] else "another tune" if now and n["seed"] != now["seed"] else "knobs moved" if now and n["knobs"] != now["knobs"] else "a setting changed") if now else ""
            if not now or n["world"] != now["world"] or n["seed"] != now["seed"] or n["caught"] != now["caught"]:
                tell.append((e, f"on: {n['name']}, seed {n['seed']}, {n['bpm']:g} bpm, {n['key']} {n['mood']}" + (", caught" if n["caught"] else "") + (f", asleep: {', '.join(map(str, n['asleep']))}" if n["asleep"] else "")))
            if now:
                moved = (e, f"Last change: {what}")
            now = n
        elif k == "mark":
            tell.append((e, f"**your mark: {e['mark']}**" + (f" {e['text']}" if e["text"] else "")))
        elif k == "note":
            tell.append((e, f"**{e['text'] or '(a mark)'}**"))
        elif k == "copy":
            c = e["creation"]
            tell.append((e, f"copy: `{e['file']}`" + (f", {c['vibe']}, {c['bpm']:g} bpm, {c['key']} {c['mood']}" + (", caught" if c["caught"] else "") if c else "")))
        elif k in ("route", "take"):
            tell.append((e, in_other_words(e)))
        elif k in ("gap", "no copy", "no world"):
            tell.append((e, f"{ {'gap': 'nothing from here on', 'no copy': 'no copy', 'no world': 'where it is can not be read'}[k]}: {e['why']}"))
            was = None if k == "gap" else was
        elif k in ("back", "restart", "device"):
            if k != "device":
                tell.append((e, "answers again. Whether it was switched off meanwhile, only its counters can tell" if k == "back" else "its counters started over: it restarted, or was switched off and on"))
            was = None
    out += ["", "## Every late block that was seen", ""] + [f"- {e['t'][11:19]} ({minutes(e['s'])}) {t}" for e, t in late]
    out += ["", "Near in time isn't because of. " + ("This build puts each down to what was going on: \"Too late, by when\"." if measuring else "Only a measuring build can tell a save's from the music's.")] if late else [
        "None" + ("" if len(runs) == 1 else ", within a stretch") + ". The first second after switching on and after a change of place isn't in \"Blocks too late\"."]
    out += ["", "## What happened", ""] + [f"- {e['t'][11:19]} ({minutes(e['s'])}) {t}" for e, t in tell] + ([] if tell else ["Nothing: no notes, and no counter moved."])
    if measuring:
        out += ["", "## The measuring build's own, at the last reading", "", "| | |", "| --- | --- |"]
        out += [f"| {p['group']}: {p['name']} | {samples[-1]['v'].get(str(p['id']), '')} {p.get('unit') or ''} |" for p in ps if p["id"] >= 100]
    out += elsewhere(log)
    crash = [e for e in log if e["kind"] == "crash report"]
    if crash:
        out += ["", "## Its own log, as last read", ""] + (["```", *crash[-1]["lines"], "```"] if crash[-1]["lines"] else ["No answer. (An FM-1 keeps it until it's switched off)"])
        held = longest_hold(crash[-1]["lines"])
        if held is not None:
            out += ["", f"\"gap\": the longest its interrupts were off since it was last asked, {held / 1000:.1f} ms. A block lasts 5.8 ms, and a save holds them for 8 to 17."]
    out += ["", "## What this can't tell", "",
            f"- When, closer than {given['every']} s. A counter's line has the time it was read, not the time it happened.",
            "- Whether a late block was heard. A save fades the sound out first, and not everything you hear is a late block.",
            "- What asking costs the FM-1. It has never been measured."]
    return "\n".join(out) + "\n"


def in_other_words(e):
    """a line about notes that went to another instrument, or into a file"""
    n, why = e.get("counts") or {}, f": {e['why']}" if e.get("why") else ""
    if e["kind"] == "take":
        return f"MIDI file `{e['file']}` {e['what']}{why}"
    return f"channel {e['channel']} to {e['to']}{', with the clock' if e.get('clock') else ''}: {e['what']}{why}" + (f" ({n.get('notes', 0)} notes, {n.get('lost', 0) + n.get('too_late', 0)} left out)" if n else "")


def elsewhere(log):
    """the summary's part about notes for another instrument: [lines], [] if there were none"""
    route = [e for e in log if e["kind"] == "route"]
    if not route:
        return []
    out = ["", "## Notes to another instrument", "", "| Channel | To | Clock | Notes | Left out | Longest here | How it ended |", "| --- | --- | --- | --- | --- | --- | --- |"]
    open_ = None

    def line(e, how):
        n = e.get("counts")
        num = lambda *k: str(sum(n.get(x, 0) for x in k)) if n else "not known"      # noqa: E731
        out.append(f"| {e['channel']} | {e['to']} | {'yes' if e.get('clock') else 'no'} | {num('notes')} | {num('lost', 'too_late')} | {num('worst_ms')}{' ms' if n else ''} | {how} |")
    for e in route:
        if e["what"] in ("begun", "on already"):
            if open_:
                line(open_, "not known")
            open_ = e
        elif e["what"] in ("ended", "still on"):
            line(e, e.get("why") or "still on when the recording ended")
            open_ = None
    if open_:
        line(open_, "not known: the log ends before it")
    return out + ["", "\"Left out\" found no room, or was too late to be music. \"Longest here\" is from the moment it came to this computer until it was handed to the port: not the cables, and not the other instrument. "
                  "MIDI has no answers, so what arrived over there isn't known. The notes themselves aren't in this log."]


def longest_hold(lines):
    """microseconds, from the log's "gap" line, or None"""
    for x in lines:
        m = re.match(r"gap ([0-9A-Fa-f]{8}) late ", x)
        if m:
            return int(m[1], 16)
    return None


# ------------------------------------------------------------------------------------------------- to show somebody ---
GIVEN = {"began": "", "commit": "not written down", "package": None, "package_sha256": "not written down", "every": "?", "recorder_commit": "", "name": "", "chip": "", "simulator": False, "made_up": False}
WORKED = ("tag", "commit", "package_sha256")
MOST = 64 << 20                                          # (a day of readings is a few MB)


def ordinary(folder, name):
    """the bytes of a file that is really in that folder. Never through a link, never anything else: a log can name what it likes"""
    if not name or name != os.path.basename(name) or "\\" in name or ":" in name or name.startswith(".") or any(ord(c) < 32 for c in name):
        raise ValueError("not a plain file name")
    try:
        f = os.open(os.path.join(folder, name), os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0) | getattr(os, "O_NONBLOCK", 0) | getattr(os, "O_BINARY", 0))
    except FileNotFoundError:
        raise ValueError("missing") from None
    except OSError:
        raise ValueError("a link, or it can't be read") from None
    what = os.fstat(f)
    if os.path.islink(os.path.join(folder, name)) or not stat.S_ISREG(what.st_mode) or what.st_size > MOST:
        os.close(f)
        raise ValueError("not an ordinary file")
    with open(f, "rb") as g:
        return g.read()


def unnamed(x):
    """without the names of folders at home, which say who you are. Anything else you typed stays as it is"""
    if isinstance(x, str):
        x = x.encode("utf-8", "replace").decode()        # (half a character, which no file can hold)
        for mine in {str(Path.home()), str(ROOT)}:
            if len(mine) > 3:
                x = x.replace(mine, "~" if mine != str(ROOT) else "(zoomies)")
        return re.sub(r"(?i)(?:/(?:Users|home)|[A-Z]:(?:\\+|/)Users)[\\/]+[^\\/\s\"'`<>|:;,)]+", "~", x)
    if isinstance(x, dict):
        return {unnamed(k): unnamed(v) for k, v in x.items()}
    return [unnamed(v) for v in x] if isinstance(x, list) else x


def shareable(e):
    """a line with what we know belongs in it, and nothing somebody added"""
    out = {k: e[k] for k in ("t", "s", "kind", *LINES[e["kind"]], *(k for k in MAYBE.get(e["kind"], ()) if k in e))}
    if e["kind"] == "now":
        out["now"] = {k: e["now"][k] for k in NOW}
    if e["kind"] == "device":
        out["device"] = {k: e["device"][k] for k in (*DEVICE, "extras") if k in e["device"]}
        out["params"] = [{k: p[k] for k in PARAM if k in p} for p in e["params"]]
    if "counts" in out:
        out["counts"] = {k: v for k, v in out["counts"].items() if k in COUNTED}
    if e["kind"] == "copy" and e["creation"]:
        out["creation"] = {k: e["creation"][k] for k in COPY}
    return unnamed(out)


def bundle_of(at, wanted=()):
    """a session's folder -> [(name, bytes)] of a bundle, its manifest first. Reads only; the folder stays as it is"""
    at, wrong, sums = Path(at).expanduser(), [], {}
    if not at.is_dir():
        raise SystemExit(f"no such session folder: {at}")
    raw = {}
    for name in ("session.json", "log.jsonl"):
        try:
            raw[name] = ordinary(at, name)
            sums[name] = hashlib.sha256(raw[name]).hexdigest()
        except ValueError as e:
            if str(e) != "missing":
                raise SystemExit(f"{name}: {e}. It has to be a file in the session's own folder") from None
            wrong.append(f"{name} is missing")
    if not raw:
        raise SystemExit(f"that isn't a session: neither session.json nor log.jsonl is in {at}")
    try:
        told = json.loads(raw.get("session.json", b"{}").decode("utf-8", "replace"))
        told = told if isinstance(told, dict) else {}
    except ValueError:
        told = {}
        wrong.append("session.json can't be read")
    given = {k: told[k] if isinstance(told.get(k), (str, int, float)) and isinstance(told.get(k), bool) == isinstance(v, bool) else v for k, v in GIVEN.items()}
    if isinstance(given["package"], str):
        given["package"] = re.split(r"[\\/]", given["package"])[-1]
    if isinstance(told.get("worked_out"), dict):
        given["worked_out"] = {k: told["worked_out"].get(k) if isinstance(told["worked_out"].get(k), str) else None for k in WORKED}
    given = unnamed(given)
    log, bad = read_log(raw.get("log.jsonl", b""))
    if bad:
        wrong.append(f"{bad} line{'s' * (bad > 1)} of the log couldn't be understood (cut short, or not the recorder's) and left out")
    if not log:
        wrong.append("the log has nothing in it")
    elif log[-1]["kind"] != "end":
        wrong.append("the recording was cut off: it has no end")

    copies, inside = [], {}
    for name in dict.fromkeys(e["file"] for e in log if e["kind"] == "copy"):
        one = {"file": unnamed(name)}
        try:
            data = ordinary(at, name) if name.endswith(".zoomies") else None
            if not data or len(data) > 512 or data[:4] != b"ZOOM":
                raise ValueError("not a creation")
            one |= {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(), "in_this_bundle": name in wanted}
            inside[name] = data
        except ValueError as e:
            one |= {"in_this_bundle": False, "why_not": str(e)}
        copies.append(one)
    for name in wanted:
        if name not in inside:
            raise SystemExit(f"--with {name}: this session has no copy by that name that can go in. It has: {', '.join(inside) or 'none'}")

    kinds = {k: sum(e["kind"] == k for e in log) for k in LINES}
    samples, devices = [e for e in log if e["kind"] == "sample"], []
    for e in log:
        if e["kind"] == "device" and e["device"] not in devices:
            devices.append(e["device"])
    clean = [shareable(e) for e in log]
    files = [("summary.md", summary_of(given, clean).encode()), ("log.jsonl", "".join(json.dumps(e, ensure_ascii=False) + "\n" for e in clean).encode()),
             *((f"copies/{n}", inside[n]) for n in dict.fromkeys(wanted))]
    same = at.resolve().name
    manifest = {
        "what": "A Zoomies session with an FM-1, to show somebody", "format": 1,
        "read_me_first": "Read all of it before you share it. The notes are the owner's, word for word. Folder names from home are replaced by ~; nothing else is hidden",
        "session": {"folder": same if re.fullmatch(r"[a-z0-9][a-z0-9-]{0,40}-\d{8}-\d{6}", same) else "(another name)", "sha256_of_the_original": sums,
                    "began": given["began"], "first_line": clean[0]["t"] if clean else None, "last_line": clean[-1]["t"] if clean else None,
                    "seconds": clean[-1]["s"] if clean else 0, "every_seconds": given["every"], "ended": clean[-1]["how"] if clean and clean[-1]["kind"] == "end" else None},
        "a_simulator": given["simulator"], "made_up_by_the_demo": given["made_up"],
        "the_owner_says": {"commit": given["commit"], "package": given["package"], "package_sha256": given["package_sha256"], "memory_chip": given["chip"] or "not written down"},
        "worked_out_from_its_version": given.get("worked_out"),
        "the_fm1_says": [unnamed({k: d[k] for k in ("name", "app_version", "identity")}) for d in devices],
        "what_it_says_of_its_build": [unnamed(d["extras"]) for d in devices if d.get("extras")],
        "which_build_it_was": "Not proved. The commit and package are what the owner gave. The FM-1 says its name and version, which every test build shares, and never the package it runs. Only a measuring build says its commit",
        "recorder_commit": given["recorder_commit"],
        "seen": {"readings": kinds["sample"], "notes": kinds["note"], "marks": kinds["mark"], "gaps": kinds["gap"], "came_back": kinds["back"], "restarts": kinds["restart"], "crash_reports": kinds["crash report"],
                 "highest_seconds_between_readings": max((round(b["s"] - a["s"], 2) for a, b in zip(samples, samples[1:])), default=None)},
        "wrong_with_the_recording": wrong,
        "copies_of_the_tune": copies,
        "files": [{"file": n, "bytes": len(b), "sha256": hashlib.sha256(b).hexdigest()} for n, b in files],
        "not_in_it": ["the sixteen boxes", "sound recordings", "copies of the tune that weren't asked for by name", "anything else in the folder, a summary.md you changed by hand too: this one is made again from the log"],
        "it_cannot_tell": ["echoes and tails still sounding, toys and keys being held, yarn in the air, or where in the song it was: a copy starts from the top",
                           "when a counter moved, closer than the time between two readings", "which knob was turned, or why something crackled"],
    }
    return [("manifest.json", (json.dumps(manifest, indent=1, ensure_ascii=False) + "\n").encode()), *files], manifest


def bundle(a):
    a.dir = which(a.dir)
    files, m = bundle_of(a.dir, a.copies)
    print(f"From {Path(a.dir).expanduser().resolve()}, which stays as it is.")
    print("In the zip:" if a.to else "It would have in it:")
    for n, b in files:
        print(f"  {n:34} {len(b):>8} bytes")
    s = m["seen"]
    print(f"{s['readings']} readings, {s['gaps']} gaps, {s['restarts']} restarts, and your {s['notes']} notes and {s['marks']} marks, word for word.")
    for w in m["wrong_with_the_recording"]:
        print(f"  Note: {w}")
    left = [c for c in m["copies_of_the_tune"] if not c["in_this_bundle"]]
    if left:
        print("Copies of the tune, left out. To put one in, add --with and its name:")
        for c in left:
            print(f"  {ascii(c['file'])[1:-1]}" + (f"  (can't go in: {c['why_not']})" if "why_not" in c else ""))
    if not a.to:
        print("Nothing was made. To make it, add --to FILE.zip")
        return 0
    to = make_zip(files, a.to, a.dir)
    print(f"Made {to}. It hasn't been sent anywhere. Unzip it and read it before you attach it to a public issue or give it to an agent.")
    return 0


def make_zip(files, to, at):
    """bundle_of's files, in a new zip. It is never put into the session's own folder, or over anything"""
    to, home = Path(to).expanduser(), Path(at).expanduser().resolve()
    if to.parent.resolve().is_relative_to(home):
        raise SystemExit("--to: somewhere outside the session's folder, which stays as it is")
    made = io.BytesIO()
    with zipfile.ZipFile(made, "w", zipfile.ZIP_DEFLATED) as z:
        for n, b in files:
            z.writestr(zipfile.ZipInfo(n), b, zipfile.ZIP_DEFLATED)      # (no clock, no owner: the same session, the same zip)
    try:
        with open(to, "xb") as f:
            f.write(made.getvalue())
    except FileExistsError:
        raise SystemExit(f"--to: {to} is there already, and nothing is written over") from None
    except OSError as e:
        raise SystemExit(f"--to: {to}: {e.strerror}") from None
    return to


def which(d):
    """a session's folder, or "last": the newest there is"""
    if str(d) != "last":
        return d
    all_ = sorted((x for x in (ROOT / "sessions").glob("*") if (x / "session.json").is_file()), key=lambda x: x.name[-15:])
    if not all_:
        raise SystemExit(f"no session in {ROOT / 'sessions'} yet")
    return all_[-1]


def release_of(version):
    """what a released version was built from, by this checkout's tags; and its package, if it is the one the website offers. {}: not a release we know"""
    tag = f"v{version}"
    if not re.fullmatch(r"v\d+\.\d+(\.\d+)?(-[A-Za-z0-9]+)?", tag):
        return {}
    commit = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "-q", "--verify", f"refs/tags/{tag}^{{commit}}"], capture_output=True, text=True).stdout.strip()
    try:
        site = tomllib.loads((ROOT / "site/site.toml").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        site = {}
    sha = site.get("release_sha256") if site.get("release") == version else None
    return {"tag": tag, "commit": commit or None, "package_sha256": sha} if commit or sha else {}


def given_for(name, every, simulator, commit=None, package=None, sha=None, chip=None):
    """session.json: what is known before the FM-1 has said anything"""
    here = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    return {"name": name, "began": now(), "commit": commit or GIVEN["commit"], "package": package, "package_sha256": sha or GIVEN["package_sha256"], "chip": chip or "", "every": every,
            "recorder_commit": here, "simulator": simulator, "computer": {"system": platform.system(), "release": platform.release(), "machine": platform.machine(), "python": platform.python_version()}}


def keep(at, given):
    (Path(at) / "session.json").write_text(json.dumps(given, indent=1) + "\n")


def record(a):
    if not a.package:
        sha, name = GIVEN["package_sha256"], None
    elif re.fullmatch(r"[0-9a-fA-F]{64}", a.package):
        sha, name = a.package.lower(), None
    elif Path(a.package).is_file():
        sha, name = hashlib.sha256(Path(a.package).read_bytes()).hexdigest(), Path(a.package).name
    else:
        raise SystemExit(f"--package: neither a file nor a SHA-256: {a.package}")
    connect = connector(a)
    first = None
    if a.what == "start":                                # (it is found before anything is made, so a cable left out leaves no folder)
        first = connect()
        try:
            C.Client(first, timeout=1.0, tries=2).hello()
        except LOST as e:
            with bounded(), contextlib.suppress(Exception):              # (what is gone can't be closed)
                first.close()
            raise C.CompanionError("silent", f"something answers, but not as Zoomies does ({e}). Another firmware, or an old one? base/tools/fm1_install.py --info "
                                   "says what it is") from None
    at = new_folder(a.to, a.name)
    given = given_for(a.name if a.what == "start" else "", a.every, bool(a.serve_cmd), a.commit, name, sha, a.chip)
    keep(at, given)

    def found():
        nonlocal first
        link, first = first or connect(), None
        return link
    s = Session(at, found, a.every, log=a.log)

    def listen():
        for line in sys.stdin:
            s.typed.put((now(), line.rstrip("\n")))
    for sig in (signal.SIGINT, signal.SIGTERM, *([signal.SIGHUP] if hasattr(signal, "SIGHUP") else [])):          # (started in the background, it would not hear Ctrl-C; and a window that is shut is an end, too)
        signal.signal(sig, signal.default_int_handler)
    threading.Thread(target=listen, daemon=True).start()
    print(f"{at}\nA note: type it, Enter. With a copy of the tune: + first. The end: q, or Ctrl-C.\n"
          "Marks: c click, w world, k knobs, s save, m MIDI or clock, x cable (c: and words, if you like).", flush=True)
    how = s.run(a.minutes)
    for sig in (signal.SIGINT, signal.SIGTERM, *([signal.SIGHUP] if hasattr(signal, "SIGHUP") else [])):         # (a second Ctrl-C doesn't cost the summary)
        signal.signal(sig, signal.SIG_IGN)
    s.end(how)
    if s.about:
        given["worked_out"] = release_of(s.about["device"]["app_version"])
        keep(at, given)
    summary(at)
    try:
        print(f"{how}. {at / 'summary.md'}", flush=True)
        if a.what == "start" and s.last:
            print(f"\nTo hand it over, paste this to Claude:\n\n  Read the FM-1 session in {at}: summary.md, then log.jsonl. docs/performance/README.md says what the numbers mean. What does it show, and what doesn't it?\n", flush=True)
    except OSError:                                      # (its window is gone)
        pass
    leave(0 if how in ("you ended it", "Ctrl-C", "the time was up") else 1)          # (from here: on the way back the port would be closed)


def whole(c, i):
    """a file, read again if the tune moved on between its checksum and its bytes"""
    for k in range(5):
        try:
            return c.read(i)
        except C.CompanionError as e:
            if e.code != "failed" or k == 4:
                raise


def boxes_state(c, params):
    """how the FM-1 says it found its boxes (app/load.h "Saved boxes"): a label, or None from a Zoomies that doesn't say"""
    p = next((p for p in params if p["id"] == BOXES and p["name"] == "Saved boxes"), None)
    v = c.get([BOXES]).get(BOXES) if p else None
    return p["labels"][v] if v is not None and 0 <= v < len(p["labels"]) else None


def backup(a):
    """everything is read before anything is written, so what stops halfway leaves no folder. The port is closed last: that can hang"""
    link = connector(a)()
    try:
        return backup_of(link, a)
    finally:
        sys.stdout.flush()
        with bounded():
            link.close()


def backup_of(link, a):
    c = C.Client(link)
    h, files = c.hello(), c.files()
    params = c.params()
    vibes, state = vibe_names({"params": params}), boxes_state(c, params)
    boxes, shut = [f for f in files if f["index"]], [f for f in files if f["index"] and not f["flags"] & C.F_WRITE]
    good = [(f, whole(c, f["index"])) for f in files if f["size"] and f not in shut]
    odd = [(f, whole(c, f["index"])) for f in shut if f["size"]]
    after = boxes_state(c, params)
    seen = [(f["name"], f["size"], f["flags"]) for f in c.files()]
    unread = getattr(a, "unread", False)
    out, bad = [f"{h['name']} {h['app_version']} ({h['identity']})"], []
    names = ", ".join(f["name"] for f, _ in odd)
    if len(boxes) != 16:
        bad.append(f"It has {len(boxes)} boxes, not 16. This can't say what is missing.")
    if odd:
        bad.append(f"Something is in {names}, and the FM-1 can't read it. It isn't in this backup" + (" as a creation: only its bytes are, for somebody to look into." if unread else ". --unread keeps its bytes, for somebody to look into."))
    if state == "can't be read":
        bad.append("Boxes were packed on this FM-1, and it can't read any of them. NONE is in this backup. Don't hold a key in SAVE: that begins sixteen new ones.")
    elif len(shut) > len(odd):
        bad.append("Its boxes are from a later Zoomies than the one on it, so it can't hand them over. They are still there. Update it first.")
    if seen != [(f["name"], f["size"], f["flags"]) for f in files] or after != state:
        bad.append("Its boxes changed while they were read. Do it again, and leave the FM-1 alone meanwhile.")
    at, sums = new_folder(a.to, "boxes"), []
    for f, data in good + (odd if unread else []):
        (at / f["name"]).write_bytes(data)
        sums.append(f"{hashlib.sha256(data).hexdigest()}  {f['name']}\n")
        if f in shut:
            out.append(f"  {f['name']:22} NOT A CREATION: the bytes, as they were found")
            continue
        what = creation(data, vibes)
        if what is None:
            bad.append(f"{f['name']} came whole, and isn't a creation this can read.")
        out.append(f"  {f['name']:22} " + (f"{what['vibe']}, {what['bpm']:g} bpm in {what['key']}" if what else "NOT A CREATION THIS CAN READ"))
    n = sum(1 for f, _ in good if f["index"])
    out.append(f"{len(good)} creations, {n} of them boxes")
    if bad:
        out += ["", "NOT A COMPLETE BACKUP", *bad]
    elif state == "all read":
        out += ["", f"Complete: the FM-1 could read all sixteen boxes. {n} full, {16 - n} empty."]
    elif state is None:
        out += ["", "All it offered is here. This Zoomies calls a box it can't read empty, so it can't be told whether one is missing. Count them against what you packed."]
    else:
        out += ["", "It found no boxes, and can't tell whether there ever were any. If you packed some, this isn't a backup of them."]
    text = "\n".join(out) + "\n"
    (at / "SHA256SUMS").write_text("".join(sums))
    (at / "REPORT.txt").write_text(text)
    print(text + str(at))
    return 1 if bad else 0


def check(a):
    """the instrument's own reader decides: each goes into the simulator's box 1, and must come back as it went"""
    host, bad = ROOT / "app/build/host/zoomies_host", 0
    files = sorted(Path(a.dir).glob("*.zoomies"))
    if not host.exists() or not files:
        raise SystemExit("no simulator: ./build.sh --host" if files else f"no .zoomies in {a.dir}")
    with tempfile.TemporaryDirectory() as d:
        link = C.ServeLink([str(host), "--serve", d])
        link.run(600)
        c = C.Client(link)
        for f in files:
            data = f.read_bytes()
            try:
                c.write(1, data)
                ok = c.read(1) == data
            except C.CompanionError:
                ok = False
            bad += not ok
            print(f"  {'opens ' if ok else 'FAILED'} {f.name}")
        link.close()
    print(f"{len(files) - bad} of {len(files)} open")
    report = Path(a.dir) / "REPORT.txt"
    if report.exists() and "NOT A COMPLETE BACKUP" in report.read_text():
        print("They are not all there was: REPORT.txt says what is missing")
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="what", required=True)
    r, n, b, c, s, u = (sub.add_parser(x) for x in ("record", "start", "backup", "check", "summary", "bundle"))
    n.add_argument("name", help="what to call it: small letters, numbers and -")
    r.set_defaults(name="session")
    for p in (r, n):
        p.add_argument("--package", required=p is r, help="the .fwsc you installed, or its SHA-256")
        p.add_argument("--commit", required=p is r, help="the commit it was built from")
        p.add_argument("--chip", choices=["856014", "B36014"], help="the memory chip, if you have seen which it is. The FM-1 doesn't say")
        p.add_argument("--every", type=float, default=5.0, help="seconds between readings (5; 1 at least)")
        p.add_argument("--minutes", type=float, help="stop by itself")
        p.add_argument("--log", action="store_true", help="ask for the FM-1's own log at the start and the end. That starts its longest gap over")
        p.add_argument("--to", default=ROOT / "sessions", help="where the session's folder goes (sessions/, which git ignores)")
    b.add_argument("--to", required=True, help="where the new folder goes")
    b.add_argument("--unread", action="store_true", help="keep the bytes of a box the FM-1 can't read, too: box-05.unread. They may hold your music")
    for p in (r, n, b):
        p.add_argument("--port", help="part of its MIDI port's name")
        p.add_argument("--serve-cmd", help="a simulator instead")
    u.add_argument("--to", help="the zip to make. Without it, it only says what would be in it")
    u.add_argument("--with", dest="copies", action="append", default=[], metavar="COPY", help="a copy of the tune to put in, by its name. Again for another")
    for p in (c, s, u):
        p.add_argument("dir", help="the folder" + (', or "last"' if p is not c else ""))
    a = ap.parse_args()
    if a.what in ("record", "start") and not a.every >= 1:
        ap.error("--every: 1 at least")
    if a.what == "start" and not re.fullmatch(r"[a-z0-9][a-z0-9-]{0,40}", a.name):
        ap.error("NAME: small letters, numbers and -, like first-look")
    try:
        if a.what == "summary":
            a.dir = which(a.dir)
            summary(a.dir)
            print(Path(a.dir) / "summary.md")
            return 0
        return {"record": record, "start": record, "backup": backup, "check": check, "bundle": bundle}[a.what](a)
    except C.CompanionError as e:
        print(f"error: {e}", file=sys.stderr)
        return C.EXIT.get(e.code, 1)


if __name__ == "__main__":
    try:
        code = main()
    except Exception:                    # (said here, not by Python's own end: see leave)
        traceback.print_exc()
        code = 1
    leave(code)
