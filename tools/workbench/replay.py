# SPDX-License-Identifier: GPL-3.0-only
"""Old sessions: a list of them, and one looked through again. Only files are read here. There is no link in this file, so nothing can be sent."""
import datetime
import json
from pathlib import Path

from . import S
from .picture import Picture


def read(at):
    """a session's folder -> (session.json, its lines, how many couldn't be understood)"""
    at = Path(at)
    try:
        given = json.loads(S.ordinary(at, "session.json").decode("utf-8", "replace"))
    except ValueError:                   # (missing, or not JSON)
        given = {}
    given = {**S.GIVEN, **(given if isinstance(given, dict) else {})}
    if not isinstance(given["every"], (int, float)) or isinstance(given["every"], bool) or given["every"] <= 0:
        given["every"] = 5.0
    log, bad = S.read_log(S.ordinary(at, "log.jsonl"))
    return given, log, bad


def kind_of(given):
    return "demo, made up" if given.get("made_up") is True else "simulator" if given.get("simulator") is True else "FM-1"


def sessions(*folders):
    """[{at, name, when, kind, readings, minutes, ended}], the newest first"""
    out = []
    for folder in folders:
        for f in Path(folder).expanduser().glob("*/log.jsonl"):
            try:
                given, log, _ = read(f.parent)
            except (ValueError, OSError):
                continue
            out.append({"at": f.parent, "name": f.parent.name, "when": str(given["began"])[:16].replace("T", " ") or datetime.datetime.fromtimestamp(f.stat().st_mtime).isoformat(" ", "minutes"),
                        "kind": kind_of(given), "readings": sum(e["kind"] == "sample" for e in log), "minutes": log[-1]["s"] / 60 if log else 0,
                        "ended": log[-1]["how"] if log and log[-1]["kind"] == "end" else "cut off: no end"})
    return sorted(out, key=lambda s: s["when"], reverse=True)


class Replay:
    """one session, looked at from any of its readings"""
    def __init__(self, at):
        self.at = Path(at)
        self.given, self.log, self.bad = read(at)
        self.stops = [i for i, e in enumerate(self.log) if e["kind"] == "sample"] or [len(self.log) - 1]
        if not self.log:
            raise ValueError("there is nothing in this session's log")
        self.go(len(self.stops) - 1)

    def go(self, n):
        """to its n-th reading. (The last one: to the end of the log)"""
        n = max(0, min(n, len(self.stops) - 1))
        until = len(self.log) if n == len(self.stops) - 1 else self.stops[n] + 1
        if getattr(self, "picture", None) and self.read <= until:
            some = self.log[self.read:until]
        else:                            # (back: from the start again. A day of readings takes a moment, a session none)
            self.picture, some = Picture(self.given["every"]), self.log[:until]
        for e in some:
            self.picture.hear(e)
        self.n, self.read = n, until
        return self.picture

    def when(self):
        e = self.log[self.read - 1]
        return e["t"], e["s"]
