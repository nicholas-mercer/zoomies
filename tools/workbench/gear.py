# SPDX-License-Identifier: GPL-3.0-only
"""The computer's MIDI ports, and everything that has to be on time. It is a program of its own, and the only one of ours that opens a port:

    the Workbench: Station -> Guard -> FarLink, Far   | a line of JSON each way |   Gear -> Ports, Route, Take

In the Workbench's own process a note had to wait whenever the screen was being drawn, up to 170 ms (measured, docs/workbench/ARCHITECTURE.md). Here nothing is drawn. And if
the Workbench dies, however it dies, its end of the line closes: then the notes that are on over there still get their ends."""
import collections
import gc
import json
import os
import queue
import subprocess
import sys
import threading
import time

from . import ROOT, S, links, route, take

C = S.C
LOOK = 0.5                               # seconds between looks at whether both ends are still there. A port that goes away says nothing, and sending to it is no error
GOOD = ("you stopped it", "the Workbench was closed", "another one was begun", "you disconnected", "another connection was chosen", "you asked for silence there")


def ended(r, unknown=False):
    """a Route that is over -> what there is to say about it"""
    n = r.counts()
    return {"to": r.to, "channel": r.channel, "clock": r.clock, "why": r.why, "words": route.in_words(r, unknown), "counts": n,
            "loud": unknown or bool(n["undelivered"] or n["lost"] or n["too_late"]) or r.why not in GOOD}


class Gear:
    """ports, and one route and one file at most, both from the FM-1 that is open. tell(kind, what): ended (a route, by itself), took (a file, by itself), gone (the FM-1)"""
    def __init__(self, ports, tell):
        self.ports, self.tell, self.link, self.r, self.k = ports, tell, None, None, None
        self.lock, self.look_at = threading.RLock(), 0

    def list(self):
        return self.ports.list()

    def outs(self):
        return self.ports.outs(self.link.pair if self.link else ())

    def open(self, name):
        with self.lock:
            self.shut("another connection was chosen")
            self.link = self.ports.open(name)
            return self.link

    def shut(self, why):
        """lets the FM-1 go. -> (the route that was on, the file), as stop and take_stop give them"""
        with self.lock:
            out = self.stop(why), self.take_stop(why)
            if self.link:
                self.link.taps = ()
                self.link.close()
                self.link = None
            return out

    def tap(self):
        if self.link:
            self.link.taps = tuple(x.hear for x in (self.r, self.k) if x)

    # ---- notes to another instrument
    def begin(self, to, channel, clock):
        with self.lock:
            self.stop("another one was begun")
            if not self.link or self.ports.there(self.link.pair[0]) != 1:
                raise C.CompanionError("notfound", "two ports have the FM-1's name, or none has it now")
            port = self.ports.open_out(to, self.link.pair)
            self.r = route.Route(route.Outlet(port, channel, clock), to, self.over)
            self.r.start()
            self.look_at = time.monotonic() + LOOK
            self.tap()

    def over(self, r):                   # (on the route's thread, at its very end)
        threading.Thread(target=self.by_itself, args=(r,), daemon=True).start()

    def by_itself(self, r):
        with self.lock:
            if r is self.r:
                self.tell("ended", self.stop(r.why))

    def quiet(self, why="you stopped it"):
        """from any thread, at once. The rest is told when it's done"""
        r = self.r
        if r:
            r.halt(why)

    def stop(self, why, reachable=True):
        """-> what there is to say about it, or None: there was none"""
        with self.lock:
            r = self.r
            if not r:
                return None
            r.halt(why, reachable)
            r.join(route.PATIENCE)
            self.r = None
            self.tap()
            return ended(r, r.is_alive())

    def silence(self, to, channel):
        out = route.Outlet(self.ports.open_out(to, self.link.pair if self.link else ()), channel)
        try:
            out.silence()
        finally:
            out.close()

    # ---- notes into a file
    def take(self, folder, name):
        with self.lock:
            if self.k:
                raise OSError("there is one already")
            if not self.link:
                raise OSError("no FM-1 is open")
            self.k = take.Take(folder, name)
            self.k.start()
            self.look_at = time.monotonic() + LOOK
            self.tap()
            return str(self.k.at)

    def take_stop(self, why):
        with self.lock:
            k = self.k
            if not k:
                return None
            k.end(why)
            k.join(5)
            self.k = None
            self.tap()
            n, error = k.counts(), "the disk didn't take it in time" if k.is_alive() else k.error
            made = not error and n["notes"] > 0
            words = f"{why}. " + (f"It could not be written: {error}" if error else "No note came, so there is no file" if not made else f"{n['notes']} note{'s' * (n['notes'] != 1)}"
                                  + (f". {n['cut']} got their end from here" if n["cut"] else "") + (f". {n['lost']} messages found no room" if n["lost"] else ""))
            return {"at": str(k.at), "made": made, "words": words, "counts": n, "error": error}

    def end(self):
        self.shut("the Workbench was closed")

    # ---- every so often
    def look(self):
        """how the route goes, in numbers, or None"""
        r = self.r
        return r.look() if r else None

    def mind(self):
        with self.lock:
            if not (self.r or self.k) or not self.link or time.monotonic() < self.look_at:
                return
            self.look_at = time.monotonic() + LOOK
            if self.k and self.k.full:
                self.tell("took", self.take_stop("the file is full"))
            here = self.ports.there(self.link.pair[0])
            if self.r:
                there = self.ports.there(self.r.to, out=True)
                why = "the other instrument's port is gone" if not there else "two ports have the other instrument's name now" if there > 1 else "the FM-1's port is gone" if not here else \
                    "two ports have the FM-1's name now" if here > 1 else ""
                if why:
                    self.tell("ended", self.stop(why, reachable=bool(there)))
            if not here:
                if self.k:
                    self.tell("took", self.take_stop("the FM-1's port is gone"))
                self.tell("gone", {"why": "the FM-1's port is gone"})


# ------------------------------------------------------------------------------------------ the program of its own ---
def serve():
    """a line in: [number, what, arguments]. A line out: {"re": number, "ok" or "error": ...}, or {what: ...} without being asked"""
    out, jobs = queue.Queue(5000), queue.Queue()

    def say(x):
        try:
            out.put_nowait(x)            # (never waits: a note may be behind whoever says this)
        except queue.Full:
            pass

    def write():
        try:
            while True:
                sys.stdout.write(json.dumps(out.get()) + "\n")
                sys.stdout.flush()
        except OSError:                  # (nobody reads any more: listen says so, too)
            pass
    threading.Thread(target=write, daemon=True).start()
    try:
        gear = Gear(links.Ports(), lambda kind, what: say({kind: what}))
    except Exception as e:
        say({"broken": f"{type(e).__name__}: {e}"})
        time.sleep(0.5)
        return

    def listen():
        try:
            for line in sys.stdin:
                n, what, a = json.loads(line)
                if what == "quiet":      # (not in line behind anything)
                    gear.quiet(*a)
                else:
                    jobs.put((n, what, a))
        finally:
            gear.quiet("the Workbench is gone")
            jobs.put(None)
    threading.Thread(target=listen, daemon=True).start()
    say({"there": True})
    sys.setswitchinterval(0.001)
    gc.collect()
    gc.freeze()                          # (what is here now stays, so Python needn't look through it again and again)
    hearing, told, link = False, 0, None

    def do(what, a):
        nonlocal link, hearing
        if what == "open":
            link = gear.open(*a)
            link.hear = hearing
            link.got = lambda pkt: say({"sx": pkt.hex()})
            return link.pair
        if what == "sx":
            return bool(link and link.send(bytes.fromhex(a[0])))
        if what == "shut":
            link = None
            return gear.shut(*a)
        if what == "hear":
            hearing = a[0]
            if link:
                link.hear = hearing
            return None
        if what not in ("list", "outs", "begin", "stop", "silence", "take", "take_stop"):
            raise ValueError(what)
        return getattr(gear, what)(*a)
    while True:
        try:
            job = jobs.get(timeout=0.1 if gear.r or gear.k or hearing else 60)
        except queue.Empty:
            job = ()
        if job is None:
            break
        if job:
            try:
                say({"re": job[0], "ok": do(*job[1:])})
            except Exception as e:       # (rtmidi has errors of its own)
                say({"re": job[0], "error": str(e) or type(e).__name__, "code": getattr(e, "code", "failed")})
        try:
            gear.mind()
        except Exception as e:           # (if the ports can't be looked at, nobody knows where the notes go)
            why = f"the ports couldn't be looked at any more ({e})"
            for kind, x in (("ended", gear.stop(why)), ("took", gear.take_stop(why))):
                if x:
                    say({kind: x})
        if time.monotonic() - told > 0.25:
            told = time.monotonic()
            if gear.r:
                say({"look": gear.look()})
            if link and hearing:
                some = [link.heard.popleft() for _ in range(len(link.heard))]
                say({"midi": [link.ticks, some[-20:]]})
    gear.shut("the Workbench is gone")
    os._exit(0)                          # (a driver that hangs doesn't keep it here)


# ------------------------------------------------------------------------------------------ the Workbench's end of it ---
class FarLink:
    """the FM-1's port, as the Guard and the Client want one"""
    def __init__(self, far, name, pair):
        self.far, self.name, self.pair, self.q, self.gone = far, name, tuple(pair), queue.Queue(), ""
        self.heard, self.ticks, self._hear = collections.deque(maxlen=200), 0, False

    @property
    def hear(self):
        return self._hear

    @hear.setter
    def hear(self, on):
        self._hear = on
        self.far.ask("hear", on)

    def send(self, pkt):
        return not self.gone and self.far.ask("sx", bytes(pkt).hex())

    def read(self, timeout):
        try:
            p = None if self.gone and self.q.empty() else self.q.get(timeout=max(timeout, 0))
        except queue.Empty:
            return None
        if p is None:
            raise C.CompanionError("silent", self.gone or "the port is gone")
        return p

    def drain(self):
        while not self.q.empty() and not self.gone:
            self.q.get_nowait()

    def lose(self, why):
        self.gone = why
        self.q.put(None)

    def close(self):
        if self.far.link is self:
            self.far.link = None
            if not self.far.dead:
                self.far.shut("the connection was closed")


class Far:
    """a Gear in another process, asked from the Station's thread. (quiet: from any.) tell as Gear's"""
    CMD = [sys.executable, "-m", "workbench.gear"]

    def __init__(self, tell):
        self.tell, self.link, self.dead, self.n, self.seen = tell, None, "", 0, None
        self.replies, self.lock, self.up = queue.Queue(), threading.Lock(), threading.Event()
        env = {**os.environ, "PYTHONPATH": str(ROOT / "tools"), "PYTHONUNBUFFERED": "1"}
        # (a session of its own: Ctrl-C in the terminal is for the Workbench, which then ends this one)
        self.p = subprocess.Popen(self.CMD, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, bufsize=1, start_new_session=True)
        threading.Thread(target=self.listen, name="gear", daemon=True).start()
        self.up.wait(20)
        if self.dead or not self.up.is_set():
            self.end()
            raise C.CompanionError("usage", f"real MIDI isn't available here ({self.dead or 'it did not start'}). The demo and the simulator are")

    def listen(self):
        for line in self.p.stdout:
            try:
                x = json.loads(line)
            except ValueError:           # (a library that prints)
                continue
            link = self.link
            if "sx" in x:
                if link:
                    link.q.put(bytes.fromhex(x["sx"]))
            elif "re" in x:
                self.replies.put(x)
            elif "look" in x:
                self.seen = x["look"]
            elif "midi" in x:
                if link:
                    link.ticks = x["midi"][0]
                    link.heard.extend(tuple(h) for h in x["midi"][1])
            elif "there" in x:
                self.up.set()
            elif "broken" in x:
                self.dead = x["broken"]
            elif "gone" in x:
                if link:
                    link.lose(x["gone"]["why"])
                self.tell("gone", x["gone"])
            else:
                for kind, what in x.items():
                    self.tell(kind, what)
        self.dead = self.dead or "the part of the Workbench that has the MIDI ports stopped"
        self.up.set()
        self.replies.put(None)
        if self.link:
            self.link.lose(self.dead)
        self.tell("dead", {"why": self.dead})

    def put(self, n, what, a):
        with self.lock:
            self.p.stdin.write(json.dumps([n, what, a]) + "\n")
            self.p.stdin.flush()

    def ask(self, what, *a, patience=12.0):
        if self.dead:
            raise C.CompanionError("silent", self.dead)
        self.n += 1
        try:
            self.put(self.n, what, a)
            end = time.monotonic() + patience
            while True:
                x = self.replies.get(timeout=max(end - time.monotonic(), 0))
                if x is None:
                    raise C.CompanionError("silent", self.dead)
                if x["re"] == self.n:    # (an answer to one that nobody waits for any more is passed over)
                    break
        except (OSError, ValueError, queue.Empty):
            raise C.CompanionError("silent", self.dead or "the MIDI driver doesn't answer") from None
        if "error" in x:
            raise C.CompanionError(x["code"], x["error"])
        return x["ok"]

    def quiet(self, why="you stopped it"):
        try:
            self.put(0, "quiet", [why])
        except (OSError, ValueError):
            pass

    def open(self, name):
        pair = self.ask("open", name)
        self.link = FarLink(self, name, pair)
        return self.link

    def look(self):
        return self.seen

    def list(self):
        return self.ask("list")

    def outs(self):
        return self.ask("outs")

    def begin(self, to, channel, clock):
        self.seen = None
        self.ask("begin", to, channel, clock)

    def stop(self, why):
        return self.ask("stop", why)

    def shut(self, why):
        return self.ask("shut", why)

    def silence(self, to, channel):
        self.ask("silence", to, channel)

    def take(self, folder, name):
        return self.ask("take", str(folder), name)

    def take_stop(self, why):
        return self.ask("take_stop", why)

    def end(self):
        """closes our end of the line. It ends its notes and goes"""
        try:
            self.p.stdin.close()
        except OSError:
            pass
        try:
            self.p.wait(4)
        except subprocess.TimeoutExpired:
            self.p.kill()
            self.p.wait(2)


if __name__ == "__main__":
    serve()
