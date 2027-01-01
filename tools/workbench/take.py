# SPDX-License-Identifier: GPL-3.0-only
"""The notes that came from an FM-1, written down as a Standard MIDI File. What was heard, when it was heard: nothing is moved to a grid.

Time: one tick is one millisecond of this computer's clock, since the button was pressed. MIDI files want a tempo, so it says 120, which makes 500 ticks a beat. That is a
ruler and not the tune's tempo. The clock the FM-1 sends isn't turned into one: a tempo worked out from it would be a guess. Start and Stop become markers.

Its first moment: what was already on isn't known, so an end without a beginning is left out, and counted.
Its last: what is still on gets its end there, and is counted, however it ends: a button, a cable, a full file. Every few seconds the file is written whole, next to
the old one and then in its place, so after a crash there is a good one that lacks the last seconds."""
import collections
import datetime
import os
import threading
import time
from pathlib import Path

from .route import CAST, CONTINUE, START, STOP

MOST = 400_000                           # messages: hours of them
EVERY = 10.0                             # seconds between two times it is written
SAID = {START: "Start", CONTINUE: "Continue", STOP: "Stop"}


def number(n):
    """a length as MIDI files have it: seven bits at a time"""
    out = [n & 127]
    while n := n >> 7:
        out.append(n & 127 | 128)
    return bytes(reversed(out))


def words(kind, text):
    b = text.encode("ascii", "replace")
    return bytes([0xFF, kind]) + number(len(b)) + b


class Track:
    def __init__(self, name):
        self.b, self.at = bytearray(b"\0" + words(3, name)), 0

    def add(self, ms, event):
        ms = max(ms, self.at)            # (each from the start and not from the one before, so nothing adds up)
        self.b += number(ms - self.at) + event
        self.at = ms

    def chunk(self):
        b = bytes(self.b) + b"\0\xFF\x2F\0"
        return b"MTrk" + len(b).to_bytes(4, "big") + b


class Take(threading.Thread):
    def __init__(self, folder, name, every=EVERY, most=MOST):
        super().__init__(name="take", daemon=True)
        Path(folder).mkdir(parents=True, exist_ok=True)
        self.at = Path(folder) / f"{name}{datetime.datetime.now():-%Y%m%d-%H%M%S}.mid"
        if self.at.exists():
            raise OSError(f"{self.at} is there already")
        self.t0, self.every, self.most, self.came, self.wake = time.monotonic(), every, most, collections.deque(), threading.Event()
        self.t1 = self.why = None
        self.error, self.full, self.taken = "", False, 0
        self.n = collections.Counter()   # notes, not_ours, cut, lost
        self.last = 0                    # notes the end itself cut short: whole()
        self.on = collections.Counter()  # (channel, note) -> how often it is on
        self.head = Track("Zoomies, as it was heard")
        self.head.b += b"\0\xFF\x51\x03" + (500_000).to_bytes(3, "big") + b"\0" + words(1, "1 tick is 1 ms of real time. 120 is a ruler, not the tune's tempo. Nothing was moved to a grid.")
        self.tracks = [Track(f"{ch} {who} ({usually})") for ch, who, usually, _ in CAST]

    # ---- from the MIDI library's thread
    def hear(self, t, b):
        if self.t1 is not None or b[0] >> 4 not in (8, 9, 11) and b[0] not in SAID:
            return
        if self.taken >= self.most:
            self.full = True
            self.n["lost"] += 1
            return
        self.taken += 1
        self.came.append((t, bytes(b)))

    # ---- from any thread
    def end(self, why):
        if self.t1 is None:
            self.t1, self.why = time.monotonic(), why
        self.wake.set()

    def seconds(self):
        return (self.t1 or time.monotonic()) - self.t0

    # ---- on its own
    def run(self):
        while not self.wake.wait(self.every):
            self.write()
        self.write()

    def settle(self):
        """what came, into the tracks"""
        while self.came:
            t, b = self.came.popleft()
            ms, st, ch = max(round((t - self.t0) * 1000), 0), b[0], b[0] & 15
            if st in SAID:
                self.head.add(ms, words(6, SAID[st]))
            elif ch >= len(self.tracks) or len(b) != 3:
                continue
            elif st >> 4 == 11:
                if b[1] == 123:          # (a USB connection began: whatever it had on, it doesn't know of any more)
                    self.head.add(ms, words(6, f"a new USB connection, channel {ch + 1}"))
                    self.cut(ms, self.tracks, self.on, ch)
            elif st >> 4 == 9 and b[2]:
                self.on[ch, b[1]] += 1
                self.n["notes"] += 1
                self.tracks[ch].add(ms, b)
            elif self.on[ch, b[1]] > 0:
                self.on[ch, b[1]] -= 1
                self.tracks[ch].add(ms, bytes([0x80 | ch, b[1], b[2] if st >> 4 == 8 else 64]))
            else:
                self.n["not_ours"] += 1

    def cut(self, ms, tracks, on, only=None):
        for (ch, note), k in list(on.items()):
            if only in (None, ch):
                for _ in range(k):
                    tracks[ch].add(ms, bytes([0x80 | ch, note, 64]))
                    self.n["cut"] += 1
                on[ch, note] = 0

    def whole(self):
        """the file as it is now, every note with an end"""
        over = self.t1 is not None       # (asked once: end() comes from another thread, and may come while this runs)
        ms, was = round(self.seconds() * 1000), self.n["cut"]
        ends = []
        for t in (self.head, *self.tracks):
            c = Track("")
            c.b, c.at = bytearray(t.b), t.at
            ends.append(c)
        self.cut(ms, ends[1:], self.on.copy())
        self.last, self.n["cut"] = (self.n["cut"] - was if over else 0), was       # (only this copy's, and counted once however often the end is written)
        ends[0].add(ms, words(6, f"the end: {self.why or 'not yet'}"))
        if self.n["lost"]:
            ends[0].add(ms, words(6, f"{self.n['lost']} messages found no room"))
        return b"MThd" + (6).to_bytes(4, "big") + bytes([0, 1, 0, len(ends), 500 >> 8, 500 & 255]) + b"".join(t.chunk() for t in ends)

    def write(self):
        try:
            self.settle()
            if not self.n["notes"]:
                return
            part = self.at.with_suffix(".part")
            with open(part, "wb") as f:
                f.write(self.whole())
                f.flush()
                os.fsync(f.fileno())
            os.replace(part, self.at)
            self.error = ""
        except OSError as e:
            self.error = str(e)

    def counts(self):
        return {k: self.n[k] + (self.last if k == "cut" else 0) for k in ("notes", "cut", "not_ours", "lost")}
