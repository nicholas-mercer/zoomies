# SPDX-License-Identifier: GPL-3.0-only
"""A session with steps. The steps are data (guides/*.toml); this only keeps count, and says what happened in notes the recorder already knows."""
import tomllib
from pathlib import Path

from . import S

GUIDES = Path(__file__).parent / "guides"


def load(path):
    """-> the guide, checked: a mistake in the file is found here and not halfway through a session"""
    g = tomllib.loads(Path(path).read_text(encoding="utf-8"))
    if not isinstance(g.get("title"), str) or not g.get("step"):
        raise ValueError(f"{path}: a title and at least one [[step]]")
    for n, s in enumerate(g["step"], 1):
        if not all(isinstance(s.get(k), str) and s[k] for k in ("title", "do")) or not isinstance(s.get("minutes"), (int, float)) or s["minutes"] < 0:
            raise ValueError(f"{path}: step {n} needs title, do and minutes")
        if s.get("mark", "c") not in S.MARKS or s.get("ask", "log") != "log":
            raise ValueError(f"{path}: step {n}: mark is one of {', '.join(S.MARKS)}, ask can only be log")
    return {"note": "", "before": [], **g, "name": Path(path).stem}


def all_guides():
    return [load(p) for p in sorted(GUIDES.glob("*.toml"))]


class Walk:
    """one way through a guide. write(text) puts a note into the recording"""
    def __init__(self, guide, write, clock):
        self.guide, self.write, self.clock = guide, write, clock
        self.at, self.done, self.since, self.over = 0, [], clock(), False
        self.say("begun")

    @property
    def step(self):
        return None if self.over else self.guide["step"][self.at]

    def say(self, what):
        self.write(f"guide: step {self.at + 1} of {len(self.guide['step'])}, {self.guide['step'][self.at]['title']}: {what}")

    def next(self, skipped=False):
        """the owner says this one is done, or skipped"""
        if self.over:
            return
        self.say("skipped" if skipped else "done")
        self.done.append(not skipped)
        if self.at + 1 == len(self.guide["step"]):
            self.over = True
            return
        self.at, self.since = self.at + 1, self.clock()
        self.say("begun")

    def last_words(self):
        """[notes] for the end of the recording, however it ends: what was not done"""
        left = self.left()
        return ["guide: not done: " + "; ".join(left)] if left else ["guide: every step was done"]

    def left(self):
        """[titles] of steps that were skipped, or not come to yet"""
        return [s["title"] for i, s in enumerate(self.guide["step"]) if i >= len(self.done) or not self.done[i]]

    def seconds(self):
        return self.clock() - self.since
