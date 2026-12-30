#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes down what an FM-1 says about itself while somebody plays it. It only reads: no knob is turned, nothing is saved
on the FM-1, nothing leaves this computer.

    fm1_session.py record --package FILE.fwsc --commit SHA     every 5 seconds, until q or Ctrl-C
    fm1_session.py backup --to DIR                             every box and what is playing, into a new folder
    fm1_session.py check DIR                                   opens each of them in the simulator (./build.sh --host first)
    fm1_session.py summary DIR                                 the summary again, from the log (after a crash of this one)
    fm1_session.py bundle DIR                                  what a zip of it to show somebody would have in it. Asks no FM-1
    fm1_session.py bundle DIR --to FILE.zip                    makes that zip. It sends it nowhere: read it before you do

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
import io
import json
import os
import queue
import re
import signal
import stat
import subprocess
import sys
import tempfile
import threading
import time
import zipfile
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


# what each kind of line has (Session.write), besides when. A line without it, or cut short, is counted and left out
LINES = {"device": {"device": dict, "params": list}, "sample": {"v": dict}, "note": {"text": str}, "copy": {"file": str, "creation": (dict, type(None))},
         "crash report": {"lines": list}, "restart": {"ids": list}, "gap": {"why": str}, "no copy": {"why": str}, "back": {}, "end": {"how": str}}
DEVICE = ("name", "app_version", "identity", "version", "services", "params", "files")
PARAM = ("id", "type", "group", "flags", "min", "max", "def", "name", "unit", "labels", "index")
COPY = ("version", "vibe", "engine", "look", "bpm", "key", "mood", "caught", "asleep")


def understood(e):
    if not isinstance(e, dict) or not isinstance(e.get("t"), str) or type(e.get("s")) not in (int, float) or not 0 <= e["s"] < 1e9 or e.get("kind") not in LINES \
            or not all(isinstance(e.get(k), t) for k, t in LINES[e["kind"]].items()):
        return False
    if e["kind"] == "device":
        return all(k in e["device"] for k in DEVICE) and all(isinstance(p, dict) and {"id", "group", "name", "labels"} <= p.keys() and isinstance(p["labels"], (list, type(None))) for p in e["params"])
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


def summary_of(given, log):
    about = next((e for e in reversed(log) if e["kind"] == "device"), None)
    samples = [e for e in log if e["kind"] == "sample"]
    out = ["# A session with an FM-1", "", f"- Began {given['began']}. Lasted {log[-1]['s'] / 60:.1f} minutes, {len(samples)} readings, one every {given['every']} s" if log else "- Nothing was written",
           f"- Ended: {log[-1]['how'] if log and log[-1]['kind'] == 'end' else 'without an end: it was cut off'}",
           f"- Commit, as you gave it: `{given['commit']}`", f"- Package, as you gave it: `{given['package_sha256']}`" + (f" ({given['package']})" if given["package"] else ""),
           "- Every test build calls itself the same, so the FM-1 can't confirm either of those"]
    if not about or not samples:
        return "\n".join(out + ["", "No readings. The log says why."]) + "\n"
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
    return "\n".join(out) + "\n"


# ------------------------------------------------------------------------------------------------- to show somebody ---
GIVEN = {"began": "", "commit": "not written down", "package": None, "package_sha256": "not written down", "every": "?", "recorder_commit": ""}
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
    out = {k: e[k] for k in ("t", "s", "kind", *LINES[e["kind"]])}
    if e["kind"] == "device":
        out["device"] = {k: e["device"][k] for k in DEVICE}
        out["params"] = [{k: p[k] for k in PARAM if k in p} for p in e["params"]]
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
    given = {k: told[k] if isinstance(told.get(k), (str, int, float)) and not isinstance(told.get(k), bool) else v for k, v in GIVEN.items()}
    if isinstance(given["package"], str):
        given["package"] = re.split(r"[\\/]", given["package"])[-1]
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
        "session": {"folder": same if re.fullmatch(r"session-\d{8}-\d{6}", same) else "(another name)", "sha256_of_the_original": sums,
                    "began": given["began"], "first_line": clean[0]["t"] if clean else None, "last_line": clean[-1]["t"] if clean else None,
                    "seconds": clean[-1]["s"] if clean else 0, "every_seconds": given["every"], "ended": clean[-1]["how"] if clean and clean[-1]["kind"] == "end" else None},
        "the_owner_says": {"commit": given["commit"], "package": given["package"], "package_sha256": given["package_sha256"]},
        "the_fm1_says": [unnamed({k: d[k] for k in ("name", "app_version", "identity")}) for d in devices],
        "which_build_it_was": "Not proved. The commit and package are what the owner gave. The FM-1 says its name and version, which every test build shares, and never the commit or package it runs",
        "recorder_commit": given["recorder_commit"],
        "seen": {"readings": kinds["sample"], "notes": kinds["note"], "gaps": kinds["gap"], "came_back": kinds["back"], "restarts": kinds["restart"], "crash_reports": kinds["crash report"],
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
    files, m = bundle_of(a.dir, a.copies)
    print(f"From {Path(a.dir).expanduser().resolve()}, which stays as it is.")
    print("In the zip:" if a.to else "It would have in it:")
    for n, b in files:
        print(f"  {n:34} {len(b):>8} bytes")
    s = m["seen"]
    print(f"{s['readings']} readings, {s['gaps']} gaps, {s['restarts']} restarts, and your {s['notes']} notes, word for word.")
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
    to, home = Path(a.to).expanduser(), Path(a.dir).expanduser().resolve()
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
    print(f"Made {to}. It hasn't been sent anywhere. Unzip it and read it before you attach it to a public issue or give it to an agent.")
    return 0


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
    r, b, c, s, u = (sub.add_parser(n) for n in ("record", "backup", "check", "summary", "bundle"))
    r.add_argument("--package", required=True, help="the .fwsc you installed, or its SHA-256")
    r.add_argument("--commit", required=True, help="the commit it was built from")
    r.add_argument("--every", type=float, default=5.0, help="seconds between readings (5; 1 at least)")
    r.add_argument("--minutes", type=float, help="stop by itself")
    r.add_argument("--to", default=ROOT / "sessions", help="where the session's folder goes (sessions/, which git ignores)")
    b.add_argument("--to", required=True, help="where the new folder goes")
    for p in (r, b):
        p.add_argument("--port", help="part of its MIDI port's name")
        p.add_argument("--serve-cmd", help="a simulator instead")
    u.add_argument("--to", help="the zip to make. Without it, it only says what would be in it")
    u.add_argument("--with", dest="copies", action="append", default=[], metavar="COPY", help="a copy of the tune to put in, by its name. Again for another")
    for p in (c, s, u):
        p.add_argument("dir")
    a = ap.parse_args()
    if a.what == "record" and a.every < 1:
        ap.error("--every: 1 at least")
    try:
        if a.what == "summary":
            summary(a.dir)
            print(Path(a.dir) / "summary.md")
            return 0
        return {"record": record, "backup": backup, "check": check, "bundle": bundle}[a.what](a)
    except C.CompanionError as e:
        print(f"error: {e}", file=sys.stderr)
        return C.EXIT.get(e.code, 1)


if __name__ == "__main__":
    sys.exit(main())
