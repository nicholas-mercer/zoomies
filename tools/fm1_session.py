#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes down what an FM-1 says about itself while somebody plays it. It only reads: no knob is turned, nothing is saved
on the FM-1, nothing leaves this computer.

    fm1_session.py record --package FILE.fwsc --commit SHA     every 5 seconds, until q or Ctrl-C
    fm1_session.py backup --to DIR                             every box and what is playing, into a new folder
    fm1_session.py check DIR                                   opens each of them in the simulator (./build.sh --host first)
    fm1_session.py summary DIR                                 the summary again, from the log (after a crash of this one)

While it records, type and press Enter:
    kick swallows the bass         a note, with the time you pressed Enter
    + that chord                   the same, and a copy of what is playing (.zoomies)
    q                              the end

The copy has the tune, the sound, the key, who is asleep. It has not: echoes and tails still sounding, toys and keys you held,
yarn in the air, where in the song you were. A short sound recording has those.
Needs mido and python-rtmidi, and the FM-1 to itself: close the website, the DAW and any other program that talks to it."""
import argparse
import datetime
import hashlib
import json
import queue
import re
import signal
import subprocess
import sys
import tempfile
import threading
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "base" / "tools"))
import fm1_companion as C  # noqa: E402

LOST = (C.CompanionError, OSError, ValueError)   # (ValueError: a pipe that is closed)
WAITS = (1, 2, 4, 8, 15, 30, 30, 30, 30, 30)     # seconds before each try to find it again: three minutes, then it is the end
LOG = b"\xF0\x7D\x4C\x47"                        # asks for the crash report (base/device/main_fm1.c log_frame). Only ever read
FEWER, CORES, PLAYS, HIGHEST, LATE, MISSED = 3, 4, 6, "Highest load", "Blocks too late", "Requests missed"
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
    if len(data) != 196 or data[:4] != b"ZOOM" or zlib.crc32(data[:-4]) != int.from_bytes(data[-4:], "little"):
        return None
    c = data[8:]
    return {"version": data[4], "vibe": vibes[c[10]] if c[10] < len(vibes) else c[10], "engine": ("the loop", "the living band")[c[21]] if c[21] < 2 else c[21],
            "look": c[22], "bpm": int.from_bytes(c[8:10], "little") / 10, "key": KEYS[c[12] % 12], "mood": MOODS[c[13]] if c[13] < len(MOODS) else c[13], "caught": bool(c[16] & 2),
            "asleep": [who for i, who in enumerate(("Pancake", "Zed", "G", "Mr. Pickles")) if c[17] >> i & 1]}


def connector(a):
    """-> a function that finds the FM-1 (or the simulator). Once found, only its own port is asked again"""
    if a.serve_cmd:
        return lambda: C.ServeLink(a.serve_cmd)
    try:
        backend = C.INST.MidoBackend()
    except ImportError:
        raise SystemExit("needs mido and python-rtmidi (pip install mido python-rtmidi)")
    port = [a.port]

    def find():
        link = C.find(backend, port[0])
        port[0] = link.name
        return link
    return find


def crash_report(link):
    """its lines, [] if it did not answer. (The simulator doesn't)"""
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


class Session:
    def __init__(self, at, connect, every, waits=WAITS):
        self.at, self.connect, self.every, self.waits = Path(at), connect, every, waits
        self.typed, self.link, self.c, self.about, self.last = queue.Queue(), None, None, None, {}
        self.t0 = time.monotonic()
        self.f = open(self.at / "log.jsonl", "a", encoding="utf-8")

    def write(self, kind, **what):
        self.f.write(json.dumps({"t": what.pop("t", None) or now(), "s": round(time.monotonic() - self.t0, 2), "kind": kind, **what}, ensure_ascii=False) + "\n")
        self.f.flush()                   # (what is written stays, however this ends)

    def open(self):
        """finds it. What its numbers are called is asked once, and again only if it came back as something else"""
        self.link = self.connect()
        self.c = C.Client(self.link, timeout=1.0, tries=2)
        h = self.c.hello()
        who = {k: h[k] for k in ("name", "app_version", "identity", "version", "services", "params", "files")}
        if not self.about or self.about["device"] != who:
            again = self.about is not None
            self.about = {"device": who, "params": self.c.params()}
            self.write("device", **self.about)
            if again:
                print("  it came back as another build")
        self.write("crash report", lines=crash_report(self.link))

    def close(self):
        if self.link:
            try:
                self.link.close()
            except Exception:            # (what is gone can't be closed)
                pass
        self.link = self.c = None

    def sample(self):
        v = self.c.get([p["id"] for p in self.about["params"]])
        gone = [p["id"] for p in self.about["params"] if counts_up(p) and v.get(p["id"], 0) < self.last.get(p["id"], 0)]
        if gone:
            self.write("restart", ids=gone)      # they only go back when it starts again
            print("  its counters started over: it restarted, or was switched off and on")
        self.last = v
        self.write("sample", v=v)

    def snapshot(self):
        for k in range(5):               # (the tune may move on between its checksum and its bytes: then once more)
            try:
                data = self.c.read(0)
                break
            except C.CompanionError as e:
                if e.code != "failed" or k == 4:
                    raise
        name = datetime.datetime.now().strftime("now-%H%M%S-%f")[:-3] + ".zoomies"
        (self.at / name).write_bytes(data)
        what = creation(data, vibe_names(self.about))
        self.write("copy", file=name, creation=what)
        print(f"  copied: {name}" + (f"  ({what['vibe']}, {what['engine']}, look {what['look']})" if what else "  (which this can't read)"))

    def take(self, line):
        """something typed -> False: the end"""
        t, s = line
        if s.strip().lower() in ("q", "quit"):
            return False
        copy = s.startswith("+")
        self.write("note", t=t, text=s.lstrip("+").strip())
        print("  noted" + ("" if self.c else " (it isn't answering)"))
        if copy and self.c:
            self.snapshot()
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

    def lost(self, why):
        """-> True: it is back. None: q, meanwhile"""
        self.close()
        self.write("gap", why=str(why))
        print(f"  lost it ({why}). Looking again. Notes still count")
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
                self.close()
                return f"never found: {e}"
            due = time.monotonic()
            while minutes is None or time.monotonic() - self.t0 < minutes * 60:
                try:
                    self.sample()
                    due = max(due + self.every, time.monotonic())        # (late is late: never two at once to catch up)
                    if not self.wait(due - time.monotonic()):
                        return "you ended it"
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
        if self.c:
            try:
                self.write("crash report", lines=crash_report(self.link))
            except LOST:
                pass
        self.write("end", how=how)
        self.close()
        self.f.close()


def counts_up(p):
    return p["id"] == FEWER or p["group"] in (HIGHEST, LATE) or p["name"] == MISSED


def vibe_names(about):
    return [p["name"] for p in about["params"] if p["group"] == HIGHEST]


def summary(at):
    """summary.md, from what the log has. The log's last line may be cut short"""
    at, log = Path(at), []
    for line in open(at / "log.jsonl", encoding="utf-8"):
        try:
            log.append(json.loads(line))
        except ValueError:
            continue
    given = json.loads((at / "session.json").read_text())
    about = next((e for e in reversed(log) if e["kind"] == "device"), None)
    samples = [e for e in log if e["kind"] == "sample"]
    out = ["# A session with an FM-1", "", f"- Began {given['began']}. Lasted {log[-1]['s'] / 60:.1f} minutes, {len(samples)} readings, one every {given['every']} s" if log else "- Nothing was written",
           f"- Ended: {log[-1]['how'] if log and log[-1]['kind'] == 'end' else 'without an end: it was cut off'}",
           f"- Commit, as you gave it: `{given['commit']}`", f"- Package, as you gave it: `{given['package_sha256']}`" + (f" ({given['package']})" if given["package"] else ""),
           "- Every test build calls itself the same, so the FM-1 can't confirm either of those"]
    if not about or not samples:
        out += ["", "No readings. The log says why."]
        (at / "summary.md").write_text("\n".join(out) + "\n")
        return
    d, ps = about["device"], about["params"]
    names = {p["id"]: p for p in ps}
    out += [f"- It says: {d['name']} {d['app_version']} ({d['identity']}), {d['params']} numbers",
            "- " + ("It names what plays, and UNDER THE SOFA: a build with the four worlds" if PLAYS in names and "UNDER THE SOFA" in vibe_names(about) else "It has no number for the living band's third look: **another build**")
            + (", a measuring one" if any(p["id"] >= 100 for p in ps) else ", the ordinary one"),
            "", "| Vibe | Highest load, % | Blocks too late: before, after |", "| --- | --- | --- |"]
    first, last = samples[0]["v"], samples[-1]["v"]
    for v, name in enumerate(vibe_names(about)):
        out.append(f"| {name} | {last.get(str(20 + v), '')} | {first.get(str(40 + v), '')}, {last.get(str(40 + v), '')} |")
    out += ["", "Both are since it was switched on, not since this began.", ""]
    for i in (FEWER, CORES):
        if i in names:
            out.append(f"- {names[i]['name']}: {first.get(str(i))} before, {last.get(str(i))} after")
    tell, was = [], None
    for e in log:
        k = e["kind"]
        if k == "sample":
            for p in ps:
                a, b = (was or e["v"]).get(str(p["id"]), 0), e["v"].get(str(p["id"]), 0)
                if b > a and counts_up(p) and p["group"] != HIGHEST:
                    tell.append((e, f"{p['group']}, {p['name']}: {a} → {b}"))
                elif p["id"] in (CORES, PLAYS) and a != b:
                    tell.append((e, f"{p['name']}: {p['labels'][a] if p['labels'] else a} → {p['labels'][b] if p['labels'] else b}"))
            was = e["v"]
        elif k == "note":
            tell.append((e, f"**{e['text'] or '(a mark)'}**"))
        elif k == "copy":
            c = e["creation"]
            tell.append((e, f"copy: `{e['file']}`" + (f", {c['vibe']}, {c['engine']}, look {c['look']}, {c['bpm']:g} bpm, {c['key']} {c['mood']}" + (", caught" if c["caught"] else "") if c else "")))
        elif k in ("gap", "no copy"):
            tell.append((e, f"{'nothing from here on' if k == 'gap' else 'no copy'}: {e['why']}"))
        elif k in ("back", "restart"):
            tell.append((e, "answers again" if k == "back" else "its counters started over: it restarted, or was switched off and on"))
    out += ["", "## What happened", ""] + [f"- {e['t'][11:19]} ({int(e['s'] // 60)}:{int(e['s'] % 60):02d}) {s}" for e, s in tell] + ([] if tell else ["Nothing: no notes, and no counter moved."])
    crash = [e for e in log if e["kind"] == "crash report"]
    out += ["", "## The crash report, as last read", ""] + (["```", *crash[-1]["lines"], "```"] if crash and crash[-1]["lines"] else ["No answer. (An FM-1 keeps it until it's switched off)"])
    out += ["", "## What this can't tell", "",
            f"- When, closer than {given['every']} s. A counter's line has the time it was read, not the time it happened.",
            "- Which knob moved, or which vibe was on. (A copy says which vibe.)",
            "- Why something crackled. A save is a late block too, and not everything you hear is one."]
    (at / "summary.md").write_text("\n".join(out) + "\n")


def record(a):
    if re.fullmatch(r"[0-9a-fA-F]{64}", a.package):
        sha, name = a.package.lower(), None
    elif Path(a.package).is_file():
        sha, name = hashlib.sha256(Path(a.package).read_bytes()).hexdigest(), Path(a.package).name
    else:
        raise SystemExit(f"--package: neither a file nor a SHA-256: {a.package}")
    connect, at = connector(a), new_folder(a.to, "session")
    here = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    (at / "session.json").write_text(json.dumps({"began": now(), "commit": a.commit, "package": name, "package_sha256": sha, "every": a.every, "recorder_commit": here}, indent=1) + "\n")
    s = Session(at, connect, a.every)

    def listen():
        for line in sys.stdin:
            s.typed.put((now(), line.rstrip("\n")))
    for sig in (signal.SIGINT, signal.SIGTERM):          # (started in the background, it would not hear Ctrl-C)
        signal.signal(sig, signal.default_int_handler)
    threading.Thread(target=listen, daemon=True).start()
    print(f"{at}\nA note: type it, Enter. With a copy of the tune: + first. The end: q, or Ctrl-C.", flush=True)
    how = s.run(a.minutes)
    signal.signal(signal.SIGINT, signal.SIG_IGN)         # (a second Ctrl-C doesn't cost the summary)
    s.end(how)
    summary(at)
    print(f"{how}. {at / 'summary.md'}", flush=True)
    return 0 if how in ("you ended it", "Ctrl-C", "the time was up") else 1


def backup(a):
    link = connector(a)()
    try:
        c = C.Client(link)
        h, files = c.hello(), c.files()
        print(f"{h['name']} {h['app_version']} ({h['identity']})")
        vibes = vibe_names({"params": c.params()})
        if any(f["index"] and not f["flags"] & C.F_WRITE for f in files):
            print("Its boxes are from a later Zoomies than the one on it, so it can't hand them over. They are still there. Update it first.")
        at, bad, sums = new_folder(a.to, "boxes"), 0, []
        for f in files:
            if not f["size"]:
                continue
            for k in range(5):
                try:
                    data = c.read(f["index"])
                    break
                except C.CompanionError as e:
                    if e.code != "failed" or k == 4:
                        raise
            (at / f["name"]).write_bytes(data)
            sums.append(f"{hashlib.sha256(data).hexdigest()}  {f['name']}\n")
            what = creation(data, vibes)
            bad += what is None
            print(f"  {f['name']:22} " + (f"{what['vibe']}, {what['engine']}, {what['bpm']:g} bpm in {what['key']}" if what else "NOT A CREATION THIS CAN READ"))
        (at / "SHA256SUMS").write_text("".join(sums))
        print(f"{len(sums)} files, {sum(1 for x in sums if 'box-' in x)} of them boxes: {at}")
        return 1 if bad else 0
    finally:
        link.close()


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
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="what", required=True)
    r, b, c, s = (sub.add_parser(n) for n in ("record", "backup", "check", "summary"))
    r.add_argument("--package", required=True, help="the .fwsc you installed, or its SHA-256")
    r.add_argument("--commit", required=True, help="the commit it was built from")
    r.add_argument("--every", type=float, default=5.0, help="seconds between readings (5; 1 at least)")
    r.add_argument("--minutes", type=float, help="stop by itself")
    r.add_argument("--to", default=ROOT / "sessions", help="where the session's folder goes (sessions/, which git ignores)")
    b.add_argument("--to", required=True, help="where the new folder goes")
    for p in (r, b):
        p.add_argument("--port", help="part of its MIDI port's name")
        p.add_argument("--serve-cmd", help="a simulator instead")
    for p in (c, s):
        p.add_argument("dir")
    a = ap.parse_args()
    if a.what == "record" and a.every < 1:
        ap.error("--every: 1 at least")
    try:
        if a.what == "summary":
            summary(a.dir)
            print(Path(a.dir) / "summary.md")
            return 0
        return {"record": record, "backup": backup, "check": check}[a.what](a)
    except C.CompanionError as e:
        print(f"error: {e}", file=sys.stderr)
        return C.EXIT.get(e.code, 1)


if __name__ == "__main__":
    sys.exit(main())
