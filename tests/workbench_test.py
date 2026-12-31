#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/workbench without its screen: nothing is sent that nobody asked for, a change goes out once, what was recorded stays. No FM-1, and no Textual either."""
import json
import os
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from workbench import S, guide, links, metrics, replay, station, tasks  # noqa: E402
from workbench.picture import Picture, bars, commit_of  # noqa: E402

C, SET, fails = S.C, (S.C.PARAMS, S.C.PQ_SET), 0
TMP = Path(tempfile.mkdtemp(prefix="workbench-test-"))


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""), flush=True)
    fails += not ok


class Faulty(links.Demo):
    """the demo, and what can go wrong with a cable. asked: everything that got out"""
    asked, opened, dead, deaf = [], 0, False, False

    def __init__(self, pretend):
        super().__init__(pretend)
        Faulty.opened += 1

    def send(self, pkt):
        Faulty.asked.append(links.what_is(pkt) or pkt)
        if Faulty.dead:
            return False
        if Faulty.deaf and links.what_is(pkt) == SET:            # (it is taken, and the answer is lost)
            self.device.answer(pkt)
            return True
        return super().send(pkt)


class Bench(links.Target):
    def __init__(self, mode="demo"):
        super().__init__(mode)
        self.device, self.opened = links.Pretend(), []

    def connect(self, ports):
        if Faulty.dead:
            raise C.CompanionError("notfound", "no FM-1 found")
        link = Faulty(self.device)
        self.opened.append(link)
        return link


class Desk:
    """a Station, and its news"""
    def __init__(self, name, waits=(0.05,) * 3, every=0.1):
        self.news = []
        self.s = station.Station(lambda kind, **what: self.news.append((kind, what)), waits, TMP / name)
        self.s.every = every
        self.s.start()

    def all(self, kind):
        return [w for k, w in list(self.news) if k == kind]

    def until(self, what, secs=8):
        end = time.monotonic() + secs
        while time.monotonic() < end:
            if what():
                return True
            time.sleep(0.01)
        return False

    def on(self, target):
        n = self.s.epoch
        self.s.do("connect", target)
        return self.until(lambda: self.s.state == "on" and self.s.epoch > n and self.read(1))

    def read(self, n):
        have = sum(w["line"]["kind"] == "sample" for w in self.all("seen"))
        return self.until(lambda: sum(w["line"]["kind"] == "sample" for w in self.all("seen")) >= have + n)

    def record(self, name):
        self.s.do("record", name)
        self.until(lambda: self.s.log)
        return self.s.at

    def set(self, *a):
        n = len(self.all("write"))
        self.s.do("set", *a)
        self.until(lambda: len(self.all("write")) > n)
        return self.all("write")[-1]


def kinds(at):
    return [json.loads(x)["kind"] for x in open(Path(at) / "log.jsonl")]


def cli(*a):
    r = subprocess.run([sys.executable, str(ROOT / "tools/fm1_session.py"), *map(str, a)], capture_output=True, text=True, timeout=30)
    return r.returncode, r.stdout + r.stderr


# ---- the guard
g = links.Guard(links.Demo(), station.threading.Event())
bad = 0
for pkt in (C.INST.frame(C.PARAMS, bytes([C.PQ_SET, 1, 0, 0, 0, 0, 0])), C.INST.frame(C.FILES, bytes([C.OP_DELETE, 1, 0])), C.INST.frame(C.FILES, bytes([C.OP_BEGIN, 1, 0]) + bytes(8)),
            C.INST.UPGRADE, C.INST.FAST_HELLO, links.ASK_LOG, b"\x90\x40\x40"):
    try:
        g.send(pkt)
    except links.Forbidden:
        bad += 1
check("nothing but questions gets out: no change, delete, write, update, log or note", bad == 7 and g.sent == 0, (bad, g.sent))
g.allow(links.ASK_LOG)
g.send(links.ASK_LOG)
try:
    g.send(links.ASK_LOG)
    check("what is allowed is allowed once", False)
except links.Forbidden:
    check("what is allowed is allowed once", True)

# ---- watching, recording, a gap, another build
Faulty.asked.clear()
d, t = Desk("one"), Bench()
check("the demo answers", d.on(t))
at = d.record("cable")
d.read(2)
d.s.do("write", "mark", S.now(), {"mark": "a click", "text": ""})
d.s.do("arm", d.s.epoch)
d.until(lambda: d.s.armed)
epoch, Faulty.dead = d.s.epoch, True
check("a cable out is noticed", d.until(lambda: d.s.state == "lost"))
Faulty.dead = False
check("it comes back, as another connection, and may not be changed any more", d.until(lambda: d.s.state == "on") and d.s.epoch == epoch + 1 and d.s.armed is None)
d.read(1)
t.device.who = ("FM-1_OTHER", "ZOOMIES DEMO", "9.9", "")
Faulty.dead = True
d.until(lambda: d.s.state == "lost")
Faulty.dead = False
d.until(lambda: d.s.state == "on")
d.read(2)
n, sent = len(Faulty.asked), d.s.epoch
d.s.do("pause")
d.until(lambda: d.s.state == "paused")
n = len(Faulty.asked)
time.sleep(0.4)
check("paused: it isn't asked anything", len(Faulty.asked) == n)
d.s.do("write", "note", S.now(), {"text": "while paused"})
d.s.do("resume")
d.until(lambda: d.s.state == "on")
d.read(1)
d.s.last_words = lambda: ["guide: not done: the rest"]
d.s.do("stop")
d.until(lambda: d.all("recorded"))
got = kinds(at)
check("the recording has the gaps, the other build, the note and the end", got.count("gap") == 3 and got.count("back") == 3 and got.count("device") == 2 and got[-2:] == ["note", "end"], got)
check("every line is one the recorder's reader understands", S.read_log((at / "log.jsonl").read_bytes())[1] == 0)
check("it only ever asked", all(a in links.QUESTIONS for a in Faulty.asked), set(Faulty.asked) - links.QUESTIONS)
code, said = cli("summary", at)
check("the command line reads it", code == 0 and "made up by the Workbench's demo" in (at / "summary.md").read_text(), said)
code, said = cli("bundle", at, "--to", TMP / "x.zip")
check("and bundles it", code == 0 and (TMP / "x.zip").is_file(), said)
check("practice isn't among the real ones", at.parent.name == "practice")

# ---- it doesn't come back
at = d.record("gone")
d.read(1)
Faulty.dead = True
check("it gives up, and the recording has its end and a summary", d.until(lambda: d.s.state == "gone" and len(d.all("recorded")) == 2) and kinds(at)[-1] == "end" and "did not come back" in (at / "summary.md").read_text())
Faulty.dead = False

# ---- changing a number
def sets():
    return Faulty.asked.count(SET)


t = Bench()
d.on(t)
e, k = d.s.epoch, links.PRETEND
check("not without control mode", d.set(k, 50, 60, e)["outcome"] == "refused" and sets() == 0)
d.s.do("arm", e)
w = d.set(k, 50, 60, e)
check("done, once, and the FM-1 says so", w["outcome"] == "done" and w["now"] == 60 and sets() == 1 and t.device.knob == 60, w)
check("refused: read only, out of range, changed meanwhile, another connection", [d.set(*a)["outcome"] for a in ((1, 0, 5, e), (k, 60, 101, e), (k, 50, 70, e), (k, 60, 70, e - 1))] == ["refused"] * 4 and sets() == 1)
Faulty.deaf = True
w = d.set(k, 60, 70, e)
time.sleep(0.3)
check("no answer: not known, and never sent again", w["outcome"] == "unknown" and w["now"] == 70 and sets() == 2, (w, sets()))
Faulty.deaf, normal = False, t.device.number
t.device.number = lambda op, b, z: bytes([op, 3]) + b[:6] if op == C.PQ_SET else normal(op, b, z)
check("the FM-1 says no: known", d.set(k, 70, 71, e)["outcome"] == "rejected" and sets() == 3)
t.device.number = normal
t.device.who = ("FM-1_SWAPPED", "ZOOMIES DEMO", "1", "")
check("another one answers: nothing is sent", d.set(k, 70, 72, e)["outcome"] == "refused" and sets() == 3 and d.s.armed is None)

# ---- not a Zoomies, and one that says nonsense
t = Bench()
t.device.who = ("FM-1_X", "OTHER", "1", "")
d.on(t)
n = len(Faulty.asked)
d.read(2)
check("another firmware: its numbers are read, its files are left alone", (C.FILES, C.OP_READ) not in Faulty.asked[n:])
at = d.record("closing")
d.read(1)
d.s.do("write", "note", S.now(), {"text": "last thing"})
check("closing lets go, and the recording has its end", d.s.end() and kinds(at)[-1] == "end" and "last thing" in (at / "log.jsonl").read_text())

# ---- the simulator
if links.HOST.is_file():
    d = Desk("sim")
    check("the simulator answers", d.on(links.Target("simulator")), d.news[-3:])
    child, folder = d.s.guard.link.p, d.s.target.folder
    at = d.record("sim")
    d.read(1)
    d.s.do("hands", "next place")
    d.read(2)
    d.s.do("copy")
    d.until(lambda: "copy" in kinds(at))
    child.kill()
    check("it is killed: it comes back by itself", d.until(lambda: d.s.state == "on" and d.s.epoch == 2 and d.read(1)))
    second = d.s.guard.link.p
    check("closing ends the simulator and takes its folder away", d.s.end() and second.poll() is not None and not Path(folder).exists())
    r = replay.Replay(at)
    p = r.picture
    check("what it recorded: two places, one gap, a copy", len(p.seen) == 2 and p.gaps == 1 and "copy" in kinds(at) and replay.kind_of(r.given) == "simulator", (p.seen, p.gaps))
    code, said = cli("bundle", at)
    check("its tune is left out of a bundle unless asked for", code == 0 and "left out" in said, said)
else:
    print("  (no simulator: ./build.sh --host. Its tests were skipped)")

# ---- an old session
for name in ("send", "allow", "Guard", "Station", "Target"):
    check(f"replay has no {name}", not hasattr(replay, name) and not hasattr(replay.Replay, name))
r = replay.Replay(at)
last, first = r.picture.readings, r.go(0).readings
check("back to the first reading, and to the end again", first == 1 and r.go(9999).readings == last == len(r.stops), (first, last))
check("sessions are listed, with what they are from", {s["kind"] for s in replay.sessions(TMP / "one/practice", TMP / "sim/practice")} >= {"demo, made up"})
try:
    replay.Replay(TMP)
    check("a folder that isn't one: said", False)
except ValueError:
    check("a folder that isn't one: said", True)

# ---- what is known, and what isn't
ps = [{"id": 1, "group": "The FM-1", "name": "Load now", "labels": [], "unit": "%"}] + [{"id": i + v, "group": gr, "name": n, "labels": [], "unit": ""} for i, gr in ((20, S.HIGHEST), (40, S.LATE)) for v, n in enumerate("AB")]
who = {"name": "ZOOMIES", "app_version": "DEV", "identity": "X", "version": 3, "services": [], "params": 5, "files": 17, "extras": {}}


def line(kind, s, **what):
    return {"t": "2026-12-30T21:00:00.000+01:00", "s": s, "kind": kind, **what}


def reading(s, load, late, world=0):
    return line("sample", s, v={"1": load, "20": load, "21": 0, "40": late, "41": 0}, world=world, ms=3)


p = Picture(5)
check("nothing read is not 0", p.value("The FM-1", "Load now") is None and p.said("The FM-1", "Load now") == "nothing read")
for x in (line("device", 0, device=who, params=ps), reading(0, 50, 3), reading(5, 52, 4), reading(20, 50, 4), line("gap", 21, why="cable"), line("back", 30), reading(31, 50, 9), line("restart", 40, ids=[40]), reading(40, 9, 0)):
    p.hear(x)
check("a place nobody went to has nothing, not 0", p.places()[1][2:] == (None, None, None, None) and p.shown(ps[2]) == "not observed", p.places())
check("late blocks are counted within a stretch, never across a gap or a restart", p.late_since() == 1 and p.stretches == 3 and p.gaps == 1 and p.restarts == 1, (p.late_since(), p.stretches))
check("missing readings are counted", p.missing == 2, p.missing)
check("a number this build hasn't got: said", p.said("The FM-1", "Cores") == "not in this build")
check("a history has holes where nothing was heard", bars([v for _, v in p.load], 9, True).count(" ") == 3, bars([v for _, v in p.load], 9, True))
check("a commit is never made up", commit_of(p.about, {})[-1][0] == "not known" and commit_of(p.about, {"tag": "v1", "commit": "c" * 40})[0][0] == "worked out, likely"
      and commit_of({"device": {**who, "extras": {"commit": "abc"}}}, {}) == [("the FM-1 says", "commit abc")])
for i in range(5000):
    p.hear(reading(50 + i, 50, 0))
check("its memory has an end", len(p.load) == 720 and len(p.feed) <= 200)
d1, d2 = (links.Pretend(clock=iter([0, *[300] * 99]).__next__) for _ in "12")
check("the demo is the same each time", [d1.value(x[0]) for x in d1.params] == [d2.value(x[0]) for x in d2.params])
check("and says what every number means", all(metrics.about({"group": d1.groups[x[1]], "name": x[2]}) != metrics.UNKNOWN for x in d1.params))

# ---- ports, without any
class Names:
    ins, outs = ["IAC Bus", "Zoomies FM-1 2", "Zoomies FM-1", "Twin", "Twin"], ["IAC Bus", "Zoomies FM-1", "Zoomies FM-1 2", "Twin"]
    mido = type("M", (), {"get_input_names": staticmethod(lambda: Names.ins)})

    def output_names(self):
        return self.outs


ports = links.Ports.__new__(links.Ports)
ports.backend = Names()
found = ports.list()
check("what looks like an FM-1 first, twins never", [x["name"] for x in found][:2] == ["Zoomies FM-1 2", "Zoomies FM-1"] and [x["why_not"] != "" for x in found if x["name"] == "Twin"] == [True], found)
opened, links.PortsLink, was = [], lambda b, i, o: opened.append((i, o)), links.PortsLink
ports.open("Zoomies FM-1")
links.PortsLink = was
check("a port is opened by its whole name", opened == [("Zoomies FM-1", "Zoomies FM-1")], opened)

# ---- a guide
check("the guides, and which is offered first", [x["name"] for x in guide.all_guides()] == ["first-session", "in-time", "play-acceptance"])
said, now = [], [0]
gd = guide.all_guides()[0]
w = guide.Walk(gd, said.append, lambda: now[0])
w.next()
w.next(skipped=True)
check("steps: begun, done, skipped, and what was left out", said[:4] == [f"guide: step 1 of 8, {gd['step'][0]['title']}: begun", f"guide: step 1 of 8, {gd['step'][0]['title']}: done", f"guide: step 2 of 8, {gd['step'][1]['title']}: begun", f"guide: step 2 of 8, {gd['step'][1]['title']}: skipped"]
      and gd["step"][1]["title"] in w.last_words()[0] and gd["step"][0]["title"] not in w.last_words()[0], said)
(TMP / "bad.toml").write_text('title = "x"\n[[step]]\ntitle = "a"\ndo = "b"\nminutes = 1\nmark = "z"\n')
try:
    guide.load(TMP / "bad.toml")
    check("a mistake in a guide is found at once", False)
except ValueError:
    check("a mistake in a guide is found at once", True)

# ---- checks
check("checks are fixed lists of words", all(isinstance(t.cmd, list) and t.cmd[0] in ("sh", "python3") and (ROOT / t.cmd[1]).is_file() for t in tasks.TASKS))
r = tasks.Run(tasks.Task("t", "t", ["sh", "-c", "echo hello; exit 3"], "", ""), TMP / "logs")
r.reader.join(5)
check("what it said, and how it ended", list(r.tail) == ["hello"] and r.result() == "FAILED (exit 3)" and r.log.read_text() == "hello\n", (r.tail, r.result()))
r = tasks.Run(tasks.Task("t", "t", ["sh", "-c", "trap '' TERM; sleep 98 & echo $!; wait; sleep 97"], "", ""), TMP / "logs")
end = time.monotonic() + 5
while not r.tail and time.monotonic() < end:
    time.sleep(0.01)
r.cancel(0.3)
time.sleep(0.1)
gone = subprocess.run(["ps", "-p", r.tail[0], "-o", "stat="], capture_output=True, text=True).stdout.strip()
check("cancelled: its children too, though it won't listen, and the log stays", r.result() == "cancelled" and (not gone or gone.startswith("Z")) and r.log.read_text().strip() == r.tail[0], (r.result(), gone))

# ---- killed outright
code = f"""import sys, time; sys.path.insert(0, {str(ROOT / 'tools')!r})
from workbench import links, station
s = station.Station(lambda k, **w: print(w['at'], flush=True) if k == 'recording' else None, sessions={str(TMP / 'killed')!r}); s.every = .1; s.start()
s.do('connect', links.Target('demo')); s.do('record', 'cut'); time.sleep(60)"""
q = subprocess.Popen([sys.executable, "-c", code], stdout=subprocess.PIPE, text=True)
at = Path(q.stdout.readline().strip())
end = time.monotonic() + 8
while kinds(at).count("sample") < 3 and time.monotonic() < end:
    time.sleep(0.05)
os.kill(q.pid, signal.SIGKILL)
q.wait()
code, said = cli("summary", at)
check("killed outright: what it had is there, and the command line sums it up", code == 0 and "cut off" in (at / "summary.md").read_text() and replay.Replay(at).picture.readings >= 3, said)

import shutil  # noqa: E402
shutil.rmtree(TMP, ignore_errors=True)
print(f"workbench: {fails} FAILED" if fails else "workbench: it asks, and nothing more")
sys.exit(fails != 0)
