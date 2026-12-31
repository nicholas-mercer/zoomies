#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/fm1_session.py against the simulator, and against an FM-1 that stops answering: it only asks, it keeps what it has, and it gives up."""
import argparse
import concurrent.futures
import json
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
sys.path.insert(0, str(ROOT / "tools"))
import share_test as fm1  # noqa: E402
import fm1_session as S  # noqa: E402

OUT = ROOT / "app/build/session"
shutil.rmtree(OUT, ignore_errors=True)
OUT.mkdir(parents=True)
TOOL, SHA = [sys.executable, "-u", str(ROOT / "tools/fm1_session.py")], "ab" * 32
READS = {(0x60, None), (0x61, S.C.OP_LIST), (0x61, S.C.OP_READ), (0x61, S.C.OP_SUM), (0x62, S.C.PQ_INFO), (0x62, S.C.PQ_LABELS),
         (0x62, S.C.PQ_GROUP), (0x62, S.C.PQ_GET)}
asked = []


class Watched(S.C.ServeLink):
    """the simulator, and what was asked of it"""
    dead = mute = False

    def send(self, pkt):
        if self.dead:
            return False
        d = S.C.decode(pkt)
        asked.append((d[0], d[1][0] if d[1] else None) if d else pkt)
        return super().send(pkt)

    def read(self, timeout):
        if self.mute or self.dead:
            time.sleep(min(timeout, 0.02))
            return None
        return super().read(timeout)


def sim():
    d = OUT / "sim"
    d.mkdir(exist_ok=True)
    link = Watched([str(fm1.HOST), "--serve", str(d)])
    link.run(600)
    return link


def session(name, connect, waits=(0, 0, 0)):
    at = OUT / name
    at.mkdir()
    (at / "session.json").write_text(json.dumps({"began": S.now(), "commit": "c0ffee", "package": None, "package_sha256": SHA, "every": 1}))
    return S.Session(at, connect, 0.05, waits)


def log(at):
    return [json.loads(x) for x in open(Path(at) / "log.jsonl")]


def kinds(at):
    return [e["kind"] for e in log(at)]


# what it asks: only questions. And what it is asked to keep
links = []
s = session("reads", lambda: links.append(sim()) or links[-1])
for text in ("the kick swallows G", "+that chord"):
    s.typed.put((S.now(), text))
s.typed.put((S.now(), "q"))
s.end(s.run())
S.summary(s.at)
got = log(s.at)
fm1.check("it only ever asks", all(a in READS or a == S.LOG + b"\xF7" for a in asked), [a for a in asked if a not in READS])
fm1.check("every number is in a reading", len(next(e for e in got if e["kind"] == "sample")["v"]) == 26)
fm1.check("both notes are there", [e["text"] for e in got if e["kind"] == "note"] == ["the kick swallows G", "that chord"])
copy = next(e for e in got if e["kind"] == "copy")
fm1.check("the copy is a creation, and says what plays", copy["creation"] and copy["creation"]["version"] == 5 and copy["creation"]["vibe"].startswith("BIG ROOM"), copy)
text = (s.at / "summary.md").read_text()
fm1.check("the summary has the notes, the copy and the vibes", all(x in text for x in ("that chord", copy["file"], "UNDER THE SOFA", "four patterns", "ordinary one", SHA)), text)

# names are asked for once; a cable out, notes meanwhile, back again; then for good
asked.clear()
links.clear()
s = session("cable", lambda: links.append(sim()) or links[-1])
s.open()
s.sample()
n = asked.count((0x62, S.C.PQ_INFO))
links[0].dead = True
s.typed.put((S.now(), "+it went quiet"))
fm1.check("it comes back", s.lost("a test") is True)
s.sample()
fm1.check("what the numbers are called is asked once", asked.count((0x62, S.C.PQ_INFO)) == n, asked.count((0x62, S.C.PQ_INFO)))
fm1.check("the gap, and the note in it", [k for k in kinds(s.at) if k in ("gap", "note", "no copy", "back")] == ["gap", "note", "no copy", "back"], kinds(s.at))
s.last = {i: 9999 for i in s.last}
s.sample()
fm1.check("counters that start over are noticed", kinds(s.at)[-2:] == ["restart", "sample"], kinds(s.at))
tries = []


def gone():
    tries.append(1)
    raise S.C.CompanionError("notfound", "no FM-1 found")


s.connect = gone
links[-1].mute = True
s.c.timeout = 0.1
t = time.monotonic()
s.waits, begun = (0, 0, 0), len(tries)
try:
    s.sample()
    fm1.check("silence is noticed", False)
except S.LOST as e:
    fm1.check("silence is noticed", time.monotonic() - t < 2 and s.lost(e) is False)
fm1.check("and it stops looking", len(tries) - begun == 3, len(tries))
s.end("it did not come back")
S.summary(s.at)
fm1.check("the summary says so", "did not come back" in (s.at / "summary.md").read_text())
with open(s.at / "log.jsonl", "a") as f:
    f.write('{"t": "20')
S.summary(s.at)
fm1.check("a log cut short still has a summary", "nothing from here on" in (s.at / "summary.md").read_text())
s = session("never", gone)
fm1.check("no FM-1 at all: it says so", s.run().startswith("never found"))
s.end("never found")
S.summary(s.at)

# what is on, marks, and what is only asked when it is told to
asked.clear()
links.clear()
s = session("worlds", lambda: links.append(sim()) or links[-1])
s.open()
s.sample()
fm1.check("the log that starts counters over isn't asked for", S.LOG + b"\xF7" not in asked and "crash report" not in kinds(s.at))
for text in ("w", "c: on the downbeat", "C", "care to c: more"):
    s.typed.put((S.now(), text))
links[0].cmd("turn 2 1")
links[0].run(400)
s.wait(0.01)
s.sample()
s.sample()
got = log(s.at)
worlds = [e["now"]["name"] for e in got if e["kind"] == "now"]
fm1.check("it says where it is, and that it moved", worlds == ["BIG ROOM, SMALL CAT", "BLACK FUR"], worlds)
fm1.check("a reading says it, too, and how long the answer took", [e["world"] for e in got if e["kind"] == "sample"] == [0, 1, 1] and all(e["ms"] >= 0 for e in got if e["kind"] == "sample"))
fm1.check("where the knobs are, and no notes of the tune", len(got[-1]) and all(set(e["now"]) == set(S.NOW) and len(e["now"]["knobs"]) == 28 and max(e["now"]["knobs"]) <= 100 for e in got if e["kind"] == "now"))
fm1.check("marks are marks, and notes are notes", [(e["kind"], e.get("mark"), e["text"]) for e in got if e["kind"] in ("mark", "note")] == [
    ("mark", "another world", ""), ("mark", "a click", "on the downbeat"), ("mark", "a click", ""), ("note", None, "care to c: more")])
s.typed.put((S.now(), "log"))
s.wait(0.01)
fm1.check("typed, it is", S.LOG + b"\xF7" in asked and kinds(s.at)[-1] == "crash report")
s.end("you ended it")
S.summary(s.at)
text = (s.at / "summary.md").read_text()
fm1.check("where nobody went is not a pass", "| RUST CLAWS | **not visited** | - | - |" in text and "| BLACK FUR | 0:00 | " in text, text)

# a session made up here, line by line: a late block, a restart, a counter at its end. No FM-1 said any of this
ps = [{"id": 3, "group": "The FM-1", "name": "Times a note had to go", "labels": [], "max": 9999}] + [
    {"id": i + v, "group": g, "name": n, "labels": [], "max": 9999} for i, g in ((20, S.HIGHEST), (40, S.LATE)) for v, n in enumerate(("A", "B", "C"))]


def line(kind, s, **what):
    return {"t": f"2026-12-30T21:{int(s // 60):02d}:{int(s % 60):02d}.000+01:00", "s": s, "kind": kind, **what}


def reading(s, world, a, b, late_a, late_b):
    return line("sample", s, v={"3": 0, "20": a, "21": b, "22": 0, "40": late_a, "41": late_b, "42": 0}, world=world, ms=4)


def on(s, world, knob):
    return line("now", s, now={"world": world, "name": "ABC"[world], "seed": 7, "bpm": 90.0, "key": "C", "mood": "COZY", "caught": False, "asleep": [], "knobs": [knob] * 28})


made = [line("device", 0, device={"name": "ZOOMIES", "app_version": "1.6.0-beta1", "identity": "FM-1_6369010600", "version": 3, "services": [], "params": 7, "files": 17, "extras": {}}, params=ps),
        on(0, 0, 1), reading(0, 0, 60, 0, 2, 0), reading(5, 0, 60, 0, 2, 0), on(10, 0, 2), reading(10, 0, 61, 0, 2, 0), reading(15, 0, 61, 0, 2, 0), line("mark", 17, mark="a click", text=""), reading(20, 0, 61, 0, 3, 0),
        on(25, 1, 2), reading(25, 1, 61, 40, 3, 0), reading(30, 1, 61, 50, 3, 9999), line("gap", 33, why="cable"), line("back", 40), reading(41, 1, 61, 50, 3, 9999), reading(46, 1, 61, 50, 3, 9999),
        line("restart", 50, ids=[40]), reading(50, 1, 0, 30, 0, 1), reading(75, 1, 0, 30, 0, 1), line("end", 76, how="you ended it")]
given = {**S.GIVEN, "began": "now", "every": 5, "name": "made-up", "package_sha256": SHA, "worked_out": {"tag": "v1.6.0-beta1", "commit": "c" * 40, "package_sha256": "cd" * 32}}
fm1.check("every line of it is one the recorder could have written", all(map(S.understood, made)), [e for e in made if not S.understood(e)])
text = S.summary_of(given, made)
fm1.check("three stretches, never added up", [len(r) for r in S.stretches(made)] == [7, 2, 2] and "**3 stretches.**" in text, text)
fm1.check("how long it was where", S.been(S.stretches(made)[0], 5) == {0: 20, 1: 5, None: 5}, S.been(S.stretches(made)[0], 5))
fm1.check("readings missing belong to no place", S.been(S.stretches(made)[2], 5) == {None: 25})
fm1.check("a late block: when, after what, and what you wrote", "Blocks too late, A: 2 → 3, some time in the 5.0 s before this reading. Last change: knobs moved, seen 10 s before it; you wrote \"a click\" at 0:17" in text, text)
fm1.check("nothing is made of the restart: 1 after 9999 is not a late block", text.split("## Every late block")[1].split("##")[0].count(" → ") == 2, text)
fm1.check("a counter at its end is said to be", "| B | 0:05 | 0, 50 | 0, 9999 (at its limit) |" in text, text)
fm1.check("the package given isn't the release's: said", "don't agree" in text and "Likely, not proved" in text)
fm1.check("the longest its interrupts were off", S.longest_hold(["no crash recorded", "gap 00004268 late 00000002 tick 00000010"]) == 17000 and S.longest_hold(["gap boot"]) is None)
fm1.check("a release is known by its number, anything else isn't", S.release_of("DEV") == {} and S.release_of("1.6.0; rm") == {} and S.release_of("99.99.99") == {})

# older builds, and a Zoomies whose tunes it can't read
s = session("older", lambda: links.append(sim()) or links[-1])
s.open()
s.c.read_ = s.c.file_op
s.c.file_op = lambda op, i, body=b"": (0, bytes(4) + b"ZOOM\x04" + bytes(100))
s.sample()
s.sample()
got = log(s.at)
fm1.check("a tune it can't read: said once, and the readings go on", kinds(s.at).count("no world") == 1 and [e["world"] for e in got if e["kind"] == "sample"] == [None, None], kinds(s.at))
s.end("q")
S.summary(s.at)
fm1.check("and then no place is said to have been left out", "not visited" not in (s.at / "summary.md").read_text() and "not known" in (s.at / "summary.md").read_text())


# ports, without any: two FM-1s, two of one name, none, and one that doesn't answer
class Ports:
    def __init__(self, names, there):
        self.names, self.there, self.open_now = names, there, 0

    def input_names(self):
        return list(dict.fromkeys(self.names))
    output_names = input_names

    def open(self, name, out):
        self.open_now += 1
        return argparse.Namespace(name=name, close=lambda: setattr(self, "open_now", self.open_now - 1))


def stops(names, there, port=None):
    p, shake = Ports(names, there), S.C.INST.handshake
    p.mido = argparse.Namespace(get_input_names=lambda: names)
    S.C.INST.handshake = lambda link, tries=3: link.name in there
    try:
        S.only_one(p, port)
        return "", p.open_now
    except SystemExit as e:
        return str(e), p.open_now
    finally:
        S.C.INST.handshake = shake


two = ["Zoomies FM-1", "Zoomies FM-1 2"]
fm1.check("two that answer: it asks which, and lets go of both", "more than one" in stops(two, two)[0] and stops(two, two)[1] == 0, stops(two, two))
fm1.check("one of two answers, or one is asked for: fine", stops(two, two[:1]) == ("", 0) and stops(two, two, "FM-1 2") == ("", 0))
fm1.check("two of the same name can't be told apart", "Unplug one" in stops(two[:1] * 2, two)[0])
fm1.check("why nothing is found", "on USB" in S.not_there(Ports([], []), None) and "Close the Play page" in S.not_there(Ports(two, []), None) and "'x'" in S.not_there(Ports(two, []), "x"))

# the short way, as it is used
box = OUT / "short"
sim_cmd = f"{fm1.HOST} --serve {OUT / 'sim'}"
p = subprocess.Popen(TOOL + ["start", "first-look", "--every", "1", "--to", str(box), "--serve-cmd", sim_cmd], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
at = Path(p.stdout.readline().strip())
end = time.monotonic() + 20
while time.monotonic() < end and (not (at / "log.jsonl").exists() or kinds(at).count("sample") < 2):
    time.sleep(0.1)
p.send_signal(signal.SIGHUP)
said = p.communicate(timeout=20)[0]
text = (at / "summary.md").read_text()
fm1.check("a name is all it needs, a window that is shut is an end, and it says what to paste", at.name.startswith("first-look-") and kinds(at)[-1] == "end" and f"Read the FM-1 session in {at}" in said, (said, kinds(at)))
fm1.check("a simulator is called one, and what nobody said isn't made up", "simulator, not an FM-1" in text and "Commit `not written down`" in text and json.loads((at / "session.json").read_text())["worked_out"] == {}, text)
r = subprocess.run(TOOL + ["start", "first-look", "--to", str(OUT / "none"), "--serve-cmd", "false"], capture_output=True, text=True)
fm1.check("nothing there: it says so, and leaves no folder", r.returncode != 0 and "not as Zoomies does" in r.stderr and not (OUT / "none").exists(), r.stdout + r.stderr)
for bad in ("../x", "First Look", ""):
    fm1.check(f"not a name: {bad!r}", subprocess.run(TOOL + ["start", bad, "--serve-cmd", "false"], capture_output=True).returncode == 2)

# as it is used: typed at, and Ctrl-C
box = OUT / "typed"
sim_cmd = f"{fm1.HOST} --serve {OUT / 'sim'}"
p = subprocess.Popen(TOOL + ["record", "--package", SHA, "--commit", "c0ffee", "--every", "1", "--to", str(box), "--serve-cmd", sim_cmd], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
at = Path(p.stdout.readline().strip())
p.stdin.write("+ from the keyboard\n")
p.stdin.flush()
end = time.monotonic() + 20
while time.monotonic() < end and kinds(at).count("sample") < 2:
    time.sleep(0.1)
p.send_signal(signal.SIGINT)
p.wait(20)
fm1.check("Ctrl-C ends it well", p.returncode == 0 and kinds(at)[-1] == "end" and (at / "summary.md").exists() and "Ctrl-C" in (at / "summary.md").read_text(), (p.returncode, kinds(at)))
fm1.check("the note and the copy are in it", "note" in kinds(at) and len(list(at.glob("now-*.zoomies"))) == 1, kinds(at))

# a port that never lets go, and keeps Python to itself meanwhile, as python-rtmidi's did once: then no signal and no thread of ours is heard any more
STUCK = """
import ctypes, os, runpy, sys
tool, flag, sys.argv = sys.argv[1], sys.argv[2], sys.argv[1:2] + sys.argv[3:]
sys.path.insert(0, os.path.join(os.path.dirname(tool), "..", "base", "tools"))
import fm1_companion as C
send = C.ServeLink.send
def cut(self, pkt):
    if os.path.exists(flag):
        self.p.kill()
        self.p.wait()
        raise OSError("the cable, in a test")
    return send(self, pkt)
def close(self):
    while True:
        ctypes.PyDLL(None).sleep(1000)
C.ServeLink.send, C.ServeLink.close = cut, close
runpy.run_path(tool, run_name="__main__")
"""


def stuck(name, end):
    """a session whose port never closes, ended by end(process, flag) -> (its exit code or None: it never ended, its folder, what it said)"""
    box, flag = OUT / name, OUT / (name + ".flag")
    flag.with_suffix(".sim").mkdir()
    p = subprocess.Popen([sys.executable, "-u", "-c", STUCK, TOOL[-1], str(flag), "start", name, "--every", "1", "--to", str(box), "--serve-cmd", f"{fm1.HOST} --serve {flag.with_suffix('.sim')}"],
                         stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    at = Path(p.stdout.readline().strip())
    end_by = time.monotonic() + 20
    while time.monotonic() < end_by and (not (at / "log.jsonl").exists() or "sample" not in kinds(at)):
        time.sleep(0.05)
    end(p, flag)
    try:
        said = p.communicate(timeout=15)[0]
        return p.returncode, at, said
    except subprocess.TimeoutExpired:
        p.kill()
        return None, at, p.communicate()[0]


def typed_q(p, flag):
    p.stdin.write("q\n")
    p.stdin.flush()


with concurrent.futures.ThreadPoolExecutor() as both:
    q, cable = both.submit(stuck, "stuck-end", typed_q), both.submit(stuck, "stuck-lost", lambda p, flag: flag.touch())
code, at, said = q.result()
fm1.check("a port that never closes: q still ends it", code == 0 and kinds(at)[-1] == "end", (code, said))
fm1.check("with its summary, and what to paste", (at / "summary.md").exists() and "you ended it" in (at / "summary.md").read_text() and f"Read the FM-1 session in {at}" in said, said)
code, at, said = cable.result()
fm1.check("nor when the cable was out: it ends by itself", code == 1 and kinds(at)[-1] == "gap", (code, kinds(at), said))
fm1.check("and there is a summary then, too, and it said where", (at / "summary.md").exists() and f"Read the FM-1 session in {at}" in said, said)

# and how a real one is closed, so that it does let go: the callback first, and what it uses is kept until the port is shut
class Port:
    """python-rtmidi's MidiIn, as far as closing goes"""
    __slots__ = "did", "used"

    def __init__(self):
        self.did, self.used = [], ["what the callback uses"]

    def cancel_callback(self):
        used, self.used = self.used, None
        self.did.append("off" if sys.getrefcount(used) > 2 else "off, and what it uses is gone")          # (more than here: somebody still has it)

    def close_port(self):
        self.did.append("shut")

    def delete(self):
        self.did.append("gone")


port = Port()
S.close_input(argparse.Namespace(_rt=port))
fm1.check("a real port: its callback is off before it is shut, and what that uses is kept", port.did == ["off", "shut", "gone"], port.did)

# every box out, and in again
link = sim()
c = S.C.Client(link)
now = c.read(0)
c.write(3, now)
c.write(16, (ROOT / "site/examples/wild.zoomies").read_bytes())
link.run(2000)
asked.clear()
S.connector = lambda a: lambda: link
d = OUT / "backup"
ok = S.backup(argparse.Namespace(to=d)) == 0
at = sorted(d.iterdir())[0]
fm1.check("a backup has every box and what plays", ok and all(a in READS for a in asked) and {f.name for f in at.glob("*.zoomies")} == {"now-playing.zoomies", "box-03.zoomies", "box-16.zoomies"}, asked)
fm1.check("box 3 as it went in", (at / "box-03.zoomies").read_bytes() == now)
r = subprocess.run(TOOL + ["check", str(at)], capture_output=True, text=True)
fm1.check("the instrument opens all of it", r.returncode == 0 and "3 of 3 open" in r.stdout, r.stdout + r.stderr)
broken = bytearray((at / "box-03.zoomies").read_bytes())
broken[40] ^= 1
(at / "box-03.zoomies").write_bytes(broken)
r = subprocess.run(TOOL + ["check", str(at)], capture_output=True, text=True)
fm1.check("and not one that is damaged", r.returncode == 1 and "2 of 3 open" in r.stdout, r.stdout + r.stderr)
print(f"session: {fm1.fails} FAILED" if fm1.fails else "session: it only reads, and it keeps what it read")
sys.exit(fm1.fails != 0)
