# SPDX-License-Identifier: GPL-3.0-only
"""One pet's notes, handed on to one other instrument, and only while somebody wants it. Nothing here knows about the screen, or how a port is opened.

    the MIDI library's thread     hear(): looks, and puts it in a queue that has an end. It never sends and never waits
    the Route's own thread        sends, remembers which notes it has to end, and ends them. A slow port holds up this one and nobody else
    whoever stops it              halt(): from any thread, at once

A Route is started once and never again. After it ended somebody has to make a new one, so nothing that is plugged in later can get notes by itself."""
import collections
import statistics
import threading
import time

# Who plays on which channel. The instrument decides that (app/play.h play_events), and tests/route_test.py holds this list against it.
# (channel as people count, who, usually, in UNDER THE SOFA)
CAST = [(1, "Pancake, and your yarn", "the tune", "short answers to G"), (2, "Zed", "high sparkles", "high sparkles"), (3, "G", "the bass", "the tune, down low"), (4, "Mr. Pickles", "the chords", "the chords")]
SOFA = "UNDER THE SOFA"

ROOM, ENDINGS = 256, 64                  # messages that may wait, and how many of those places are only for the ends of notes
LATE = 0.25                              # seconds. A note that waited longer isn't played any more: it would be in the wrong place
HELD = 64                                # notes that may be on at once
PATIENCE = 2.0                           # seconds to wait for a port that doesn't take anything
CLOCK, START, CONTINUE, STOP = 0xF8, 0xFA, 0xFB, 0xFC
COUNTS = ("notes", "ends", "clocks", "starts_and_stops", "lost", "too_late", "not_ours", "let_go", "undelivered", "worst_ms")


class Forbidden(Exception):
    """something was about to go to the other instrument that is none of its business. A mistake in this program"""


class Outlet:
    """the only way to another instrument: notes on one channel; a clock, if that was chosen; and one reset, if somebody asks for it. port: write(bytes), close()"""
    def __init__(self, port, channel, clock=False):
        if channel not in range(1, 17):
            raise ValueError("a channel is 1 to 16")
        self.port, self.channel, self.clock = port, channel, clock

    def send(self, b):
        b = bytes(b)
        note = len(b) == 3 and b[0] >> 4 in (8, 9) and (b[0] & 15) + 1 == self.channel and b[1] < 128 and b[2] < 128
        if not note and not (self.clock and len(b) == 1 and b[0] in (CLOCK, START, CONTINUE, STOP)):
            raise Forbidden(f"not sent: {b[:8].hex(' ')}")
        self.port.write(b)

    def silence(self):
        """all notes off, then all sound off, on this channel: also what somebody else plays there. Never by itself"""
        for what in (123, 120):
            self.port.write(bytes([0xB0 | self.channel - 1, what, 0]))

    def close(self):
        self.port.close()


class Route(threading.Thread):
    def __init__(self, outlet, to, over=lambda route: None):
        """over(route): called once, on its own thread, when it has ended"""
        super().__init__(name="route", daemon=True)
        self.outlet, self.to, self.over = outlet, to, over
        self.channel, self.clock = outlet.channel, outlet.clock
        self.q, self.cond = collections.deque(), threading.Condition()
        self.why, self.reachable, self.hole, self.hole_stop = None, True, False, False
        self.held = collections.Counter()                # note -> how many times it is on over there, because of us
        self.playing = False                             # we told it to start, and not yet to stop
        self.n = collections.Counter()
        self.ages = collections.deque(maxlen=200)        # seconds from here to there, of the last notes

    # ------------------------------------------------------------------------------- from the MIDI library's thread ---
    def hear(self, t, b):
        """t: time.monotonic() when it came"""
        st = b[0]
        if st >= 0xF0:
            if not self.clock or st not in (CLOCK, START, CONTINUE, STOP):
                return
            ending = st == STOP
        else:
            if (st & 15) + 1 != self.channel or len(b) != 3 or not (st >> 4 in (8, 9) or st >> 4 == 11 and b[1] == 123):
                return
            ending = st >> 4 != 9 or not b[2]
        with self.cond:
            if self.why is not None:
                return
            if len(self.q) >= (ROOM if ending else ROOM - ENDINGS):
                self.n["lost"] += 1
                if ending:               # (the end of something is lost: then everything we have on is ended, as soon as there is a way)
                    self.hole, self.hole_stop = True, self.hole_stop or st == STOP
            else:
                self.q.append((t, bytes(b)))
            self.cond.notify()

    # ------------------------------------------------------------------------------------------- from any thread ---
    def halt(self, why, reachable=True):
        """the end, at once: what waits is forgotten, what is on is let go. The first reason counts"""
        with self.cond:
            if self.why is None:
                self.why, self.reachable = why, reachable
                self.q.clear()
            elif not reachable:
                self.reachable = False
            self.cond.notify()

    def look(self):
        """how it goes, in numbers. {held, ms, + COUNTS}"""
        ages = list(self.ages)
        return {**{k: self.n[k] for k in COUNTS}, "held": sum(list(self.held.values())), "ms": statistics.median(ages) * 1000 if ages else None}

    def counts(self):
        return {k: self.n[k] for k in COUNTS}

    # --------------------------------------------------------------------------------------------- on its own thread ---
    def run(self):
        try:
            while True:
                with self.cond:
                    while not self.q and not self.hole and self.why is None:
                        self.cond.wait()
                    if self.why is not None:
                        break
                    hole, stop = self.hole, self.hole_stop
                    some = list(self.q) if hole else [self.q.popleft()]
                    if hole:
                        self.q.clear()
                        self.hole = self.hole_stop = False
                for t, b in some:
                    if self.why is None:
                        self.hand_on(t, b, hole)
                if hole and self.why is None:
                    self.let_go()
                    if stop:
                        self.transport(STOP)
        except Exception as e:           # (the port's own errors can be anything)
            self.halt(f"the port didn't take a message ({type(e).__name__}: {e})")
        try:
            if self.reachable:
                self.let_go()
                if self.playing:
                    self.transport(STOP)
        except Exception:
            pass
        self.n["undelivered"] = sum(self.held.values())
        try:
            self.outlet.close()
        except Exception:                # (what is gone can't be closed)
            pass
        self.over(self)

    def hand_on(self, t, b, only_endings=False):
        age, st = time.monotonic() - t, b[0]
        if st >= 0xF0:
            if st == CLOCK and (only_endings or age > LATE):             # (a heap of old ticks at once would be another tempo)
                self.n["too_late"] += 1
            else:
                self.transport(st)
            return
        if st >> 4 == 11:                # (Zoomies sends this when a USB connection begins, and at no other time)
            self.halt("the FM-1 began a new USB connection")
            return
        note = b[1]
        if st >> 4 == 9 and b[2]:
            if only_endings or age > LATE:
                self.n["too_late"] += 1
            elif sum(self.held.values()) >= HELD:
                self.n["lost"] += 1
            else:
                self.held[note] += 1     # (first: if sending goes wrong halfway, it still gets its end)
                self.outlet.send(b)
                self.n["notes"] += 1
                self.took(t)
        elif self.held[note] > 0:
            self.outlet.send(b)
            self.drop(note)
            self.n["ends"] += 1
            self.took(t)
        else:
            self.n["not_ours"] += 1      # (it began before we did, or was left out: over there it isn't on because of us)

    def took(self, t):
        age = time.monotonic() - t
        self.ages.append(age)
        self.n["worst_ms"] = max(self.n["worst_ms"], round(age * 1000))

    def drop(self, note):
        self.held[note] -= 1
        if not self.held[note]:
            del self.held[note]

    def transport(self, st):
        self.outlet.send(bytes([st]))
        self.n["clocks" if st == CLOCK else "starts_and_stops"] += 1
        self.playing = st in (START, CONTINUE) or st == CLOCK and self.playing

    def let_go(self):
        """an end for each note that is on because of us, as often as it was begun. Nobody else's"""
        for note in list(self.held):
            while self.held[note] > 0:
                self.outlet.send(bytes([0x80 | self.channel - 1, note, 0]))
                self.drop(note)
                self.n["let_go"] += 1


def in_words(route, unknown=False):
    """how it ended, as far as anybody can know. MIDI has no answers: sent is all that can be said"""
    n, why = route.n, route.why or "it is still on"
    if unknown:
        return f"{why}. The port took nothing for {PATIENCE:g} s, so it isn't known whether the last notes got their end"
    if n["undelivered"]:
        k = n["undelivered"]
        return f"{why}. {k} note{'s' * (k > 1)} may hang over there: {'their' if k > 1 else 'its'} end could not be sent"
    return why + (f". {n['let_go']} note{'s' * (n['let_go'] > 1)} that {'were' if n['let_go'] > 1 else 'was'} on got an end from here" if n["let_go"] else ". Nothing of ours was left on")
