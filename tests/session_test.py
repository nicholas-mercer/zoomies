#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/fm1_session.py against the simulator, and against an FM-1 that stops answering: it only asks, it keeps what it has, and it gives up."""
import argparse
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
fm1.check("every number is in a reading", len(next(e for e in got if e["kind"] == "sample")["v"]) == 24)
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
