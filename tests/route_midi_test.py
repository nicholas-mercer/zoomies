#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The route and the file over this computer's own MIDI, between ports made for it: a pretend FM-1 that plays what the instrument plays (tests/midi_tape.c), and a pretend synth.
macOS only. No other port is opened, and nothing real gets a note.
    tools/workbench.sh --python tests/route_midi_test.py [SECONDS]      it plays in real time: 20 s, or as long as you say. Leave the computer alone meanwhile"""
import os
import shutil
import signal
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from workbench import links, station  # noqa: E402

SECONDS, fails, TMP = int(sys.argv[1]) if len(sys.argv) > 1 else 20, 0, Path(tempfile.mkdtemp(prefix="route-midi-"))
FM1, SYNTH = f"Pretend FM-1 {os.getpid()}", f"Pretend synth {os.getpid()}"
ENV = {**os.environ, "PYTHONPATH": str(ROOT / "tools")}
SINK = """import sys, time, mido
f = open(sys.argv[2], "a")
def came(m):
    f.write(f"{time.monotonic()} {bytes(m.bytes()).hex()}\\n"); f.flush()
i = mido.open_input(sys.argv[1], virtual=True, callback=came)
print("there", flush=True)
time.sleep(9999)"""
KILLED = """import sys, time
from workbench import links, station
s = station.Station(lambda k, **w: print("on", flush=True) if k == "route" and w["on"] else None, sessions=sys.argv[3])
s.start(); s.do("connect", links.Target("device", sys.argv[1]))
while s.state != "on": time.sleep(0.05)
s.do("route", s.epoch, sys.argv[2], 1, False); time.sleep(9999)"""


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""), flush=True)
    fails += not ok


def until(what, secs=10):
    end = time.monotonic() + secs
    while time.monotonic() < end:
        if what():
            return True
        time.sleep(0.02)
    return False


def start(*a):
    p = subprocess.Popen([sys.executable, *a], stdout=subprocess.PIPE, text=True, env=ENV)
    p.stdout.readline()
    return p


def read(at):
    return [(float(t), bytes.fromhex(b)) for t, b in (x.split() for x in at.read_text().splitlines() if x.count(" ") == 1)] if at.exists() else []


def ringing(msgs):
    on = {}
    for _, b in msgs:
        if b[0] >> 4 in (8, 9):
            on[b[0], b[1]] = 0
            on[b[0] & 15 | 0x90, b[1]] = b[0] >> 4 == 9
    return [k for k, v in on.items() if v]


if sys.platform != "darwin":
    print("  (only on macOS: skipped)")
    sys.exit()
subprocess.run(["cc", "-O2", "-std=gnu99", "-w", "-DPLAT_HOST", "-ffp-contract=off", "-Ibase/include", "-Ibase/device", "-o", str(TMP / "tape"), "tests/midi_tape.c", "app/sound/sound.c", "app/music/music.c", "app/save/creation.c", "-lm"], cwd=ROOT, check=True)
tape = "".join(x for x in subprocess.run([str(TMP / "tape"), "0", str(SECONDS + 30)], capture_output=True, text=True, check=True).stdout.splitlines(True) if " B" not in x)
(TMP / "tape.txt").write_text(tape)
news, sent, got = [], TMP / "sent", TMP / "got"
source = start("-m", "workbench.pretend", FM1, str(TMP / "tape.txt"), str(sent))
sink = start("-c", SINK, SYNTH, str(got))
s = station.Station(lambda kind, **what: news.append((kind, what)), (0.5,) * 40, TMP / "sessions")
s.every = 1.0                            # (as often as it can be set to: the worst case for the notes)
s.start()


def routes(on):
    return [w for k, w in list(news) if k == "route" and w["on"] == on]


def look():
    return (s.ports_ and s.ports_.look()) or {}


def begin(ch=1, clock=True):
    n = len(routes(True))
    s.do("route", s.epoch, SYNTH, ch, clock)
    return until(lambda: len(routes(True)) > n and s.route)


try:
    s.do("connect", links.Target("device", FM1))
    check("the pretend FM-1 answers while it plays", until(lambda: s.state == "on"), (s.state, s.why))
    s.do("outs")
    until(lambda: any(k == "outs" for k, _ in news))
    outs = {o["name"]: o["why_not"] for o in next(w for k, w in news if k == "outs")["outs"]}
    check("its own port isn't offered, the synth is", outs.get(FM1) and outs.get(SYNTH) == "", outs)
    time.sleep(1)
    check("nothing went out before anybody asked", not read(got))
    s.do("take", "notes")
    begin()
    a = time.monotonic() + 0.5
    time.sleep(SECONDS)
    b = time.monotonic() - 0.5
    asked = sum(k == "seen" and w["line"]["kind"] == "sample" for k, w in news)
    want = [x for x in read(sent) if a <= x[0] <= b and (x[1][0] >= 0xF0 or not x[1][0] & 15)]
    have = read(got)
    near = [i for i in range(len(have)) if have[i][0] >= want[0][0]][:20]                # (ticks all look alike: the first one after isn't always that one)
    first = next((i for i in near if [x[1] for x in have[i:i + len(want)]] == [x[1] for x in want]), near[0])
    have = have[first:first + len(want)]
    check(f"{len(want)} messages in {SECONDS} s, while it was asked {asked} times: each one, once, in order", [x[1] for x in have] == [x[1] for x in want] and asked > SECONDS // 2, (len(have), len(want)))
    late = sorted((y[0] - x[0]) * 1000 for x, y in zip(want, have))
    print(f"       from one port to the other: {statistics.median(late):.2f} ms as a rule, 99 of 100 under {late[len(late) * 99 // 100]:.2f}, longest {late[-1]:.2f}")
    check("and nothing was left out", not look().get("lost") and not look().get("too_late") and look().get("notes"), look())
    until(lambda: s.route and look().get("held"), 20)
    s.quiet()
    until(lambda: not s.route)
    time.sleep(0.2)
    n = len(read(got))
    check("stopped: every note has its end. It was begun in the middle of a song, so no Stop is made up", not ringing(read(got)) and all(b[0] not in (0xFA, 0xFC) for _, b in read(got)), (ringing(read(got)), read(got)[-3:]))
    time.sleep(1)
    check("and it is quiet", len(read(got)) == n)
    s.do("take_stop")
    until(lambda: not s.take)
    file = next(w for k, w in reversed(news) if k == "take")["at"]
    import mido
    m = mido.MidiFile(file)
    on = [[x for x in t if x.type == "note_on"] for t in m.tracks[1:]]
    check("another program's reader opens the file: four tracks, a channel each", len(on) == 4 and all({x.channel for x in t} <= {ch} for ch, t in enumerate(on)) and sum(map(len, on)) > 10 and all(sum(x.type == "note_off" for x in t) == len(o) for t, o in zip(m.tracks[1:], on)), [len(x) for x in on])
    begin(clock=False)
    until(lambda: s.route and look().get("held"), 20)
    t0 = time.monotonic()
    source.send_signal(signal.SIGKILL)   # (its port goes, as with a cable)
    source.wait()
    check("the FM-1 gone with notes on: they end over there", until(lambda: not s.route) and until(lambda: not ringing(read(got)), 1), ringing(read(got)))
    print(f"       {read(got)[-1][0] - t0:.2f} s after it went")
    n = len(read(got))
    source = start("-m", "workbench.pretend", FM1, str(TMP / "tape.txt"), str(sent))
    check("it is there again, and plays", until(lambda: s.state == "on", 20))
    time.sleep(2)
    check("nothing goes on by itself", len(read(got)) == n and not s.route)
    begin()
    until(lambda: s.route and look().get("held"), 20)
    s.ports_.p.kill()                    # (the process with the ports, shot down: the one thing nobody can clean up after)
    check("its own process killed: said that notes may hang, and it starts another for the FM-1", until(lambda: not s.route) and "may hang" in routes(False)[-1]["words"] and until(lambda: s.state == "on", 20), routes(False)[-1])
    got.write_text("")
    begin()
    until(lambda: s.route and look().get("held"), 20)
    sink.kill()
    sink.wait()
    check("the synth gone: ended, and it says what may hang", until(lambda: not s.route) and "gone" in routes(False)[-1]["words"], routes(False)[-1])
    sink = start("-c", SINK, SYNTH, str(got))
    n = len(read(got))
    time.sleep(1.5)
    check("it comes back, and gets nothing", len(read(got)) == n and s.state == "on")
finally:
    check("the ports are let go", s.end())
    if not fails:
        got.write_text("")
        whole = start("-c", KILLED, FM1, SYNTH, str(TMP / "killed"))             # (it says a line when it sends)
        until(lambda: ringing(read(got)), 20)
        on = ringing(read(got))
        whole.kill()
        whole.wait()
        check("the whole Workbench killed with a note on: it still gets its end, and then it is quiet", on and until(lambda: not ringing(read(got)), 2), (on, ringing(read(got))))
        n = len(read(got))
        time.sleep(1.5)
        check("and its other process has gone, too", len(read(got)) == n)
    source.kill()
    sink.kill()
    shutil.rmtree(TMP, ignore_errors=True)
print(f"route, over MIDI: {fails} FAILED" if fails else "route, over MIDI: all of it")
sys.exit(fails != 0)
