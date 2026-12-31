# SPDX-License-Identifier: GPL-3.0-only
"""The one owner of the connection. Everything asked of an FM-1 is asked by this one thread, one thing at a time, so nothing competes for an answer.

Others put jobs in (do) and get news out (tell(what, **more), called on this thread). It asks for the numbers by itself every so many seconds, as the recorder
does, and with the recorder's own Watch. A recording is the same readings, written down with the recorder's own Log.

News:  ports(ports, error)   state(state, why, epoch, target)   seen(line, live)   kept(line)   recording(at)   recorded(at, how, error)   write(outcome, ...)   said(text)
States: off, connecting, on, paused, lost (it looks again by itself), gone (it doesn't), unsupported"""
import queue
import struct
import threading
import time
from pathlib import Path

from . import ROOT, S, links

C = S.C
EVERY = 5.0                              # seconds between readings, as the recorder has it. What asking costs an FM-1 has never been measured
BROKEN = (*S.LOST, struct.error, IndexError)     # no answer, or one that makes no sense
SESSIONS = ROOT / "sessions"
PAUSED = "paused in the Workbench. The FM-1 itself went on"


class Station(threading.Thread):
    def __init__(self, tell, waits=S.WAITS, sessions=SESSIONS):
        super().__init__(name="station", daemon=True)
        self.tell, self.waits, self.sessions = tell, waits, Path(sessions)
        self.jobs, self.stop = queue.Queue(), threading.Event()
        self.state, self.why, self.epoch, self.target, self.watch, self.guard = "off", "", 0, None, None, None
        self.every, self.due, self.tries, self.ports_ = EVERY, None, 0, None
        self.t0, self.armed, self.hearing = time.monotonic(), None, False
        self.log = self.at = self.given = None           # the recording, if there is one
        self.last_words = list           # -> [notes] to write down when a recording ends, however it does (guide.py)

    # ------------------------------------------------------------------------------------------- from any thread ---
    def do(self, job, *args):
        self.jobs.put((job, args))

    def end(self, seconds=8.0):
        """lets go of everything. -> False: it hung, and only the end of the program will do it"""
        self.stop.set()                  # (the Guard sees it, so a question under way is the last one)
        self.jobs.put(None)
        if self.is_alive():
            self.join(seconds)
        return not self.is_alive()

    # --------------------------------------------------------------------------------------------- on its thread ---
    def run(self):
        try:
            while not self.stop.is_set():
                left = None if self.due is None else max(self.due - time.monotonic(), 0)
                try:
                    job = self.jobs.get(timeout=left)
                except queue.Empty:
                    self.tick()
                    continue
                if job:
                    try:
                        getattr(self, "job_" + job[0])(*job[1])
                    except BROKEN as e:
                        self.lost(e)
                    except Exception as e:               # (a job that fails is not the end of the others)
                        self.tell("said", text=f"{job[0]}: {type(e).__name__}: {e}", bad=True)
        finally:
            while not self.jobs.empty():                 # (what somebody noted just before still goes in)
                job = self.jobs.get_nowait()
                if job and job[0] == "write":
                    self.job_write(*job[1])
            self.stop_recording("the Workbench was closed")
            self.let_go()

    def tick(self):
        """what is due: a reading, or another look for one that is gone"""
        self.due = None
        try:
            if self.state == "on":
                began = time.monotonic()
                self.reading()
                self.due = max(began + self.every, time.monotonic())     # (never two at once to catch up)
            elif self.state == "lost":
                self.look_again()
        except BROKEN as e:
            self.lost(e)
        except Exception as e:           # (a mistake of ours. Better to let go than to ask on)
            self.tell("said", text=f"{type(e).__name__}: {e}", bad=True)
            self.job_disconnect("the Workbench made a mistake")

    def become(self, state, why=""):
        self.state, self.why = state, str(why)
        self.tell("state", state=state, why=self.why, epoch=self.epoch, target=self.target)

    def heard(self, kind, **what):
        """the Watch's write: to whoever looks, and into the recording"""
        t = what.pop("t", None) or S.now()
        line = {"t": t, "s": round(time.monotonic() - self.t0, 2), "kind": kind, **what}
        if kind == "sample":
            line["v"] = {str(k): v for k, v in what["v"].items()}        # (as it will be in the log)
        self.tell("seen", line=line)
        if self.log:
            try:
                self.tell("kept", line=self.log.write(kind, t=t, **what))
                full = self.log.full()
            except (OSError, ValueError) as e:                           # (a full disk is not a lost cable)
                self.stop_recording(f"it could not be written: {e}")
                return
            if full:
                self.stop_recording("the log is full")

    # ---- finding it
    def ports(self):
        if self.ports_ is None:
            try:
                self.ports_ = links.Ports()
            except ImportError as e:
                raise C.CompanionError("usage", f"real MIDI isn't available here ({e}). The demo and the simulator are") from None
        return self.ports_

    def job_ports(self):
        try:
            self.tell("ports", ports=self.ports().list(), error="")
        except Exception as e:           # (rtmidi's own errors, too: no ALSA, say)
            self.tell("ports", ports=[], error=str(e))

    def job_connect(self, target):
        self.job_disconnect("another connection was chosen")
        self.target, self.tries = target, 0
        self.become("connecting")
        self.watch = S.Watch(self.link, self.heard, say=lambda text: self.tell("said", text=text.strip(), bad=False))
        self.watch.identity = None       # (what a port said it is, whether or not it's a Zoomies)
        try:
            self.open()
        except BROKEN as e:
            self.watch.close()
            self.guard = None
            self.become("unsupported" if self.watch.identity else "gone", self.excuse(e))

    def link(self):
        """for the Watch: a new link, with the guard in front. A real port has to answer as an FM-1 first"""
        self.watch.identity = None
        link = self.target.connect(self.ports)
        guard = links.Guard(link, self.stop)
        if self.target.mode == "device":
            link.hear = self.hearing
            try:
                ident = C.INST.handshake(guard, 2)
            except BaseException:
                link.close()
                raise
            if not ident:
                link.close()
                raise C.CompanionError("silent", "there is a port, but nothing answers on it. Close the Play page, the installer, the DAW and any other recorder; then the cable out and in again")
            self.watch.identity = ident.text
        self.guard = guard
        return guard

    def excuse(self, e):
        who = self.watch and self.watch.identity
        return f"it answers as {who}, but not as Zoomies does ({e}). Another firmware, or an old one: there is nothing more to see here" if who else str(e)

    def open(self):
        """finds it, asks who it is, and what its numbers are called"""
        self.armed = None                # (whoever is there now, nobody said it may be changed)
        before = self.watch.about
        self.watch.open()
        if not self.watch.about["device"]["name"].upper().startswith("ZOOMIES"):
            self.watch.looks = False     # (another firmware's first file is none of our business)
        self.epoch += 1
        self.become("on", "it came back as another build" if before and before is not self.watch.about else "")
        self.tell("release", release=S.release_of(self.watch.about["device"]["app_version"]))
        self.due = time.monotonic()

    def lost(self, why):
        if self.stop.is_set() or self.state not in ("on", "paused", "lost"):
            if self.state != "off" and not self.stop.is_set():
                self.tell("said", text=str(why), bad=True)
            return
        self.armed = None
        if self.state != "lost":
            self.watch.close()
            self.guard, self.tries = None, 0
            if self.state == "on":       # (paused already is a gap)
                self.heard("gap", why=str(why))
            self.become("lost", why)
        self.next_try()

    def next_try(self):
        if self.tries >= len(self.waits):
            self.due = None
            self.stop_recording("it did not come back")
            self.become("gone", "it did not come back. Connect again when it's there")
            return
        self.due = time.monotonic() + self.waits[self.tries]
        self.tries += 1

    def look_again(self):
        try:
            self.open()
        except BROKEN:
            self.watch.close()
            self.guard = None
            self.next_try()
            return
        self.heard("back")

    def let_go(self):
        if self.watch:
            self.watch.close()
        if self.target:
            self.target.forget()
        self.watch = self.guard = self.target = self.armed = self.due = None

    def job_disconnect(self, why="you disconnected"):
        self.stop_recording(why)
        self.let_go()
        if self.state != "off":
            self.become("off")

    # ---- reading
    def reading(self):
        if self.target.mode == "simulator":
            self.guard.link.advance()
        self.watch.sample()

    def job_read(self):
        if self.state == "on":
            self.due = time.monotonic()

    def job_every(self, seconds):
        self.every = max(float(seconds), 1.0)
        self.job_read()

    def job_pause(self):
        """stops asking. The FM-1 goes on playing: nothing is sent to it"""
        if self.state == "on":
            self.due = self.armed = None
            self.heard("gap", why=PAUSED)
            self.become("paused")

    def job_resume(self):
        if self.state == "paused":
            self.watch.c.hello()         # (still the same one? If it's gone, it's lost now and not five seconds later)
            self.heard("back")
            self.become("on")
            self.due = time.monotonic()

    def job_ask_log(self):
        """the FM-1's own log. Asking sets back the longest gap it remembers, so nothing here does it by itself"""
        if self.state != "on":
            return
        self.guard.allow(links.ASK_LOG)
        self.heard("crash report", lines=S.crash_report(self.guard))

    def job_hands(self, what):
        if self.state == "on" and self.target.mode == "simulator":
            self.guard.link.advance()
            self.guard.link.hands(what)
            self.job_read()

    def job_hear(self, on):
        """ordinary MIDI that comes in on the same port: only listened to, never sent on"""
        self.hearing = bool(on)
        if self.guard and isinstance(self.guard.link, links.PortsLink):
            self.guard.link.hear = self.hearing

    # ---- changing one number
    def job_arm(self, epoch):
        """allows changes, to this connection only: any reconnect ends it"""
        self.armed = epoch if self.state == "on" and epoch == self.epoch else None
        self.tell("armed", on=self.armed is not None)

    def job_set(self, pid, old, new, epoch):
        """one number, sent once. The outcome is done, rejected (the FM-1 said no), refused (never sent) or unknown (sent, and no answer: never sent again)"""
        def told(outcome, why, now=None):
            self.tell("write", outcome=outcome, why=why, id=pid, old=old, new=new, now=now)
        if self.state != "on" or self.armed is None or self.armed != epoch or epoch != self.epoch:
            return told("refused", "the connection isn't the one this was meant for. Nothing was sent")
        p = next((p for p in self.watch.about["params"] if p["id"] == pid), None)
        if not p or p["flags"] & 1:
            return told("refused", "the firmware says it can only be read. Nothing was sent")
        if type(new) is not int or not p["min"] <= new <= p["max"]:
            return told("refused", f"it goes from {p['min']} to {p['max']}. Nothing was sent")
        try:
            h, was = self.watch.c.hello(), self.watch.c.get([pid]).get(pid)
        except BROKEN as e:
            told("refused", f"it stopped answering before anything was sent ({e})")
            raise
        if any(h[k] != v for k, v in self.watch.about["device"].items()):
            self.armed = None
            told("refused", "another FM-1, or another build, answers now. Nothing was sent")
            raise C.CompanionError("silent", "another one answers")
        if was != old:
            return told("refused", f"it had changed meanwhile, to {was}. Nothing was sent", was)
        body = bytes([C.PQ_SET]) + struct.pack("<Hi", pid, new)
        self.guard.drain()
        self.guard.allow(C.INST.frame(C.PARAMS, body))
        try:                             # (Client.set asks again when no answer comes. This must not)
            b = C.Client(self.guard, timeout=2.0, tries=1).request(C.PARAMS, body, match=lambda a: len(a) >= 2 and a[0] == C.PQ_SET)
        except BROKEN as e:
            self.guard.allowed = None
            try:
                now = self.watch.c.get([pid]).get(pid)
            except BROKEN:
                told("unknown", f"it was sent once, and no answer came ({e}). It may have been taken or not. It isn't sent again")
                raise
            return told("unknown", f"it was sent once, and no answer came. It isn't sent again. Read afterwards, it says {now}", now)
        self.job_read()
        if b[1] != C.ST_OK:
            return told("rejected", f"the FM-1 said no: {C.STATUS[b[1]] if b[1] < len(C.STATUS) else b[1]}")
        got = struct.unpack_from("<Hi", b, 2) if len(b) >= 8 else (None, None)
        if got[0] != pid:
            return told("unknown", "it answered, but about something else")
        told("done", "it says so itself" if got[1] == new else f"it took {got[1]} instead", got[1])

    # ---- writing down
    def job_record(self, name):
        if self.log or self.state != "on":
            return self.tell("recorded", at=None, how="", error="there is a recording already" if self.log else "nothing is connected")
        practice, about = self.target.mode != "device", self.watch.about
        try:                             # (practice has a folder of its own, so that "last" at the command line is always an FM-1)
            at = S.new_folder(self.sessions / "practice" if practice else self.sessions, name)
            self.given = S.given_for(name, self.every, practice) | {"made_up": self.target.mode == "demo", "recorded_with": "the Workbench"}
            S.keep(at, self.given)
            self.log, self.at = S.Log(at), at
        except OSError as e:
            return self.tell("recorded", at=None, how="", error=f"no folder could be made: {e}")
        self.tell("recording", at=at)
        self.tell("kept", line=self.log.write("device", **about))
        self.watch.now = None            # (so that the next reading says where it is)
        self.job_read()

    def job_write(self, kind, t, what):
        """a mark or a note, with the time it was made. Also while the FM-1 is gone, or nobody asks it"""
        if self.log:
            self.heard(kind, t=t, **what)

    def job_copy(self):
        """what is playing, into the recording's folder. Only when somebody asks for it"""
        if self.log and self.state == "on":
            self.watch.snapshot(self.at)

    def job_stop(self):
        self.stop_recording("you ended it")

    def stop_recording(self, how):
        if not self.log:
            return
        log, at, given, error = self.log, self.at, self.given, ""
        self.log = self.at = self.given = None
        try:
            try:
                for text in self.last_words():
                    self.tell("kept", line=log.write("note", text=text))
                self.tell("kept", line=log.write("end", how=how))
            finally:
                log.close()
            if self.watch and self.watch.about:
                given["worked_out"] = S.release_of(self.watch.about["device"]["app_version"])
                S.keep(at, given)
            S.summary(at)
        except (OSError, ValueError) as e:
            error = f"the end of it could not be written ({e}). What was written before is still there"
        self.tell("recorded", at=at, how=how, error=error)
