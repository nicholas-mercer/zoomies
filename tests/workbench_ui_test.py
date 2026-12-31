#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Workbench as it is used: keys, buttons, a cable out, a window shut. No FM-1 is touched: the demo, a simulator, or a pretend one on a port of its own.
    tools/workbench.sh --python tests/workbench_ui_test.py [CASE ...]        each case is a program of its own, four at a time"""
import asyncio
import os
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from textual.widgets import Button, DataTable, Input, OptionList, Select, Static, Switch  # noqa: E402
from workbench import S, dialogs, links, replay, tasks  # noqa: E402
from workbench.app import Workbench  # noqa: E402

SET, fails, TMP = (S.C.PARAMS, S.C.PQ_SET), 0, None


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""), flush=True)
    fails += not ok


class Cable(links.Demo):
    out = deaf = False
    asked = []

    def send(self, pkt):
        Cable.asked.append(links.what_is(pkt) or pkt)
        if Cable.out:
            return False
        if Cable.deaf and links.what_is(pkt) == SET:
            self.device.answer(pkt)
            return True
        return super().send(pkt)


class Bench(links.Target):
    """the demo, and a cable that can come out"""
    def __init__(self):
        super().__init__("demo")
        self.device = links.Pretend()

    def connect(self, ports):
        if Cable.out:
            raise S.C.CompanionError("notfound", "no FM-1 found")
        return Cable(self.device)


QUICK = [tasks.Task("hello", "Say hello", ["sh", "-c", "echo hello"], "no time", "Nothing."), tasks.Task("long", "Take long", ["sh", "-c", "echo begun; sleep 96"], "long", "Nothing."),
         tasks.Task("lacking", "Can't", ["sh", "-c", "true"], "", "Nothing.", ("no-such-program",))]


def app(begin=None, **kw):
    return Workbench(begin, TMP / "sessions", every=kw.pop("every", 0.2), waits=kw.pop("waits", (0.1,) * 40), tasks_=QUICK, **kw)


async def until(p, what, secs=8):
    end = time.monotonic() + secs
    while time.monotonic() < end:
        try:
            if what():
                return True
        except Exception:                # (not there yet)
            pass
        await p.pause(0.05)
    return False


def text(a, name):
    return str(a.screen_stack[0].query_one(name, Static).content)


async def on(p, a):
    return await until(p, lambda: a.state == "on" and a.picture.readings > 1)


# ------------------------------------------------------------------------------------------------------- the cases ---
async def nothing():
    """no FM-1: it starts, connects to nothing, and says so"""
    a = app()
    a.station.ports = lambda: type("P", (), {"list": lambda self: []})()
    async with a.run_test(size=(80, 24)) as p:
        await until(p, lambda: a.screen.asked)
        check("it asks what to look at", isinstance(a.screen, dialogs.Connect))
        words = " ".join(str(o.prompt) for o in a.screen.query_one(OptionList).options)
        check("no FM-1: said, and the rest is offered", "No FM-1 on USB" in words and "Demo" in words)
        await p.press("escape")
        check("nothing is connected by itself", a.station.guard is None and "NOT CONNECTED" in text(a, "#top"))
        await p.press("2")
        await p.pause(0.6)
        check("nothing to record: the button says why", a.query_one("#start", Button).disabled and "live" in str(a.query_one("#start", Button).label))
        await p.press("d")
        await until(p, lambda: a.screen.asked and a.screen.query_one(OptionList).has_focus)
        await p.press("enter")
        check("Enter opens the demo, and the top says it's made up", await on(p, a) and "DEMO, made-up" in text(a, "#top"), text(a, "#top"))
    a.finish()


async def ports():
    """several, one with a long name: each by its whole name, none by itself"""
    a, asked = app(), []
    long = "Zoomies FM-1 " + "with a very long name indeed " * 5
    found = [{"name": n, "out": n, "likely": k, "why_not": w} for n, k, w in (("Zoomies FM-1", True, ""), (long, True, ""), ("Twin [red]FM-1", True, "two have this name"), ("Synth", False, ""))]
    a.station.ports = lambda: type("P", (), {"list": lambda self: found})()
    async with a.run_test(size=(80, 24)) as p:
        await until(p, lambda: a.screen.asked)
        box = a.screen.query_one(OptionList)
        check("four ports are listed, and none is opened", sum(str(o.id).startswith("port ") for o in box.options) == 4 and a.station.target is None)
        check("the twin can't be chosen", next(o for o in box.options if "Twin" in str(o.id)).disabled)
        a.go = asked.append
        box.highlighted = [o.id for o in box.options].index("port " + long)
        await p.press("enter")
        await p.pause()
        check("the one that was chosen, whole", len(asked) == 1 and asked[0].name == long and asked[0].mode == "device")
    a.finish()


async def record():
    """a session with steps, by keys and by mouse"""
    a = app(Bench())
    async with a.run_test(size=(80, 24)) as p:
        await on(p, a)
        await p.press("c")
        check("no marks without a recording", not a.rec)
        await p.press("2")
        await p.pause(0.2)
        a.query_one("#name", Input).value = "Bad Name"
        a.query_one("#start", Button).press()
        await p.pause(0.2)
        check("a name that won't do: not started", not a.rec and not a.starting)
        a.query_one("#name", Input).value = "by-hand"
        a.query_one("#start", Button).focus()
        await p.press("enter")
        check("Enter starts it, and the top says so", await until(p, lambda: a.rec and a.rec.readings > 1) and await until(p, lambda: "REC" in text(a, "#top")))
        at = a.rec_at
        await p.press("c", "n")
        await p.pause(0.2)
        await p.press(*"cat q", "enter")
        check("a note may have any letter in it", await until(p, lambda: "your note: cat q" in [w for _, _, w, _ in a.rec.feed]))
        await p.click("#next")
        await p.pause(0.2)
        await p.click("#skip")
        check("one step done, one skipped", await until(p, lambda: a.walk.done == [True, False]), a.walk.done)
        for n, tab in enumerate(("overview", "session", "inspector", "checks", "results"), 1):
            await p.press(str(n))
            await p.pause(0.15)
            check(f"{n} turns to {tab}", a.query_one("#tabs").active == tab and a.focused is not None)
        await p.press("4")
        await p.pause(0.7)
        check("no checks while recording", a.query_one("#t-start", Button).disabled and "Not while recording" in text(a, "#task"))
        await p.press("p")
        check("paused, and the top says it", await until(p, lambda: a.state == "paused") and await until(p, lambda: "PAUSED" in text(a, "#top")))
        await p.press("p")
        await until(p, lambda: a.state == "on")
        await p.press("q")
        check("quitting asks first", isinstance(a.screen, dialogs.Confirm))
        await p.press("escape", "2")
        await p.pause(0.2)
        a.query_one("#stop", Button).press()
        check("the end, with what wasn't done", await until(p, lambda: isinstance(a.screen, dialogs.Ended)) and gone_in(a.screen.left))
        a.screen.query_one("#bundle", Button).press()
        await until(p, lambda: isinstance(a.screen, dialogs.Bundle) and a.screen.files)
        check("what is in the bundle, before it is made", "log.jsonl" in str(a.screen.query_one("#inside", Static).content) and not list(at.parent.glob("*.zip")))
        a.reveal = lambda at: None
        a.screen.query_one("#make", Button).press()
        check("made where it said", await until(p, lambda: (at.parent / (at.name + ".zip")).is_file()))
    a.finish()
    kinds = [e["kind"] for e in replay.read(at)[1]]
    check("the log has all of it", {"device", "sample", "mark", "note", "gap", "back", "end"} <= set(kinds), kinds)
    notes = [e["text"] for e in replay.read(at)[1] if e["kind"] == "note"]
    check("what was skipped and left out is in it", any("skipped" in n for n in notes) and any("not done" in n for n in notes), notes)
    r = subprocess.run([sys.executable, str(ROOT / "tools/fm1_session.py"), "bundle", str(at)], capture_output=True, text=True)
    check("the command line takes it", r.returncode == 0, r.stderr)


def gone_in(left):
    return len(left) == 7


async def cable():
    """a cable out: stale, lost, back as another connection, and the recording goes on"""
    a = app(Bench(), waits=(0.3,) * 40)
    async with a.run_test(size=(80, 24)) as p:
        await on(p, a)
        a.query_one("#guide", Select).value = ""
        a.action_tab("session")
        a.query_one("#start", Button).press()
        await until(p, lambda: a.rec and a.rec.readings > 1)
        await p.press("3")
        await p.pause(0.3)
        a.query_one("#control", Switch).value = True
        check("control mode is on the top line", await until(p, lambda: a.armed and "CONTROL MODE" in text(a, "#top")))
        epoch, Cable.out = a.epoch, True
        check("lost, in words", await until(p, lambda: "LOST" in text(a, "#top")))
        check("control mode is over", await until(p, lambda: not a.armed and not a.query_one("#control", Switch).value))
        await p.press("c")
        check("marks still count", await until(p, lambda: a.rec.marks == 1))
        check("old readings are called stale", await until(p, lambda: "STALE" in text(a, "#top"), 6), text(a, "#top"))
        Cable.out = False
        check("back, as another connection", await until(p, lambda: a.state == "on" and a.epoch == epoch + 1))
        check("the same recording goes on, in two stretches", await until(p, lambda: a.rec and a.rec.stretches == 2 and a.rec.gaps == 1))
        a.leave()
    at = a.rec_at
    check("shut down: the recording has its end", a.finish() and replay.read(at)[1][-1]["kind"] == "end" and (at / "summary.md").is_file())


async def change():
    """one number changed: nothing while typing, one packet by the button, and an answer that got lost"""
    a = app(Bench())
    async with a.run_test(size=(110, 40)) as p:
        await on(p, a)
        await p.press("slash")
        await p.pause(0.2)
        await p.press(*"pretend")
        t = a.query_one("#numbers", DataTable)
        check("the filter leaves one", await until(p, lambda: t.row_count == 1))
        await p.pause(0.6)
        check("not without control mode", a.query_one("#change", Button).disabled)
        a.query_one("#control", Switch).value = True
        await until(p, lambda: not a.query_one("#change", Button).disabled)

        async def to(value):
            a.query_one("#change", Button).press()
            await until(p, lambda: isinstance(a.screen, dialogs.Change))
            await p.press(*value)
            await p.press("enter")
            await p.pause(0.1)
        await to("999")
        check("out of range: the button stays off", a.screen.query_one("#send", Button).disabled)
        await p.press("escape")
        await to("64")
        check("typing and Enter send nothing", isinstance(a.screen, dialogs.Change) and SET not in Cable.asked)
        await p.press("enter")
        check("the button does, once", await until(p, lambda: "DONE" in text(a, "#outcome")) and Cable.asked.count(SET) == 1 and a.target.device.knob == 64)
        Cable.deaf = True
        await until(p, lambda: a.picture.value("Only in this demo", "Pretend knob") == 64)
        await to("65")
        await p.press("enter")
        check("no answer: not known, in words", await until(p, lambda: "NOT KNOWN" in text(a, "#outcome")))
        await p.pause(0.5)
        check("and it isn't sent again", Cable.asked.count(SET) == 2, Cable.asked.count(SET))
        a.query_one("#filter", Input).value = "load now"
        await until(p, lambda: t.row_count == 1 and a.number() and a.number()["id"] == 1)
        await p.pause(0.6)
        check("what is read only can't be changed", a.query_one("#change", Button).disabled)
    a.finish()


async def old():
    """an old session: looked through, never live, and nothing goes out"""
    a = app(Bench())
    async with a.run_test(size=(80, 24)) as p:
        await on(p, a)
        a.station.do("record", "old")
        await until(p, lambda: a.rec and a.rec.readings > 4)
        a.station.do("stop")
        await until(p, lambda: isinstance(a.screen, dialogs.Ended))
        at = a.screen.at
        await p.press("escape")
        a.open_session(at)
        check("the top says it isn't live", await until(p, lambda: "RECORDED SESSION, not live" in text(a, "#top")))
        await until(p, lambda: a.station.state == "off")
        n = len(Cable.asked)
        await p.press("left_square_bracket")
        check("one reading back", a.replay.n == len(a.replay.stops) - 2)
        await p.press("right_square_bracket", "r", "p", "c", "3")
        await p.pause(0.7)
        check("no control mode here", a.query_one("#control", Switch).disabled and a.query_one("#change", Button).disabled)
        a.station.do("set", links.PRETEND, 50, 51, a.epoch)
        a.station.do("ask_log")
        a.station.do("read")
        await p.pause(0.4)
        check("whatever is pressed, nothing is sent: there is no connection", len(Cable.asked) == n and a.station.guard is None)
        a.action_tab("overview")
        a.query_one("#r-first", Button).press()
        await until(p, lambda: a.replay.n == 0)
        a.query_one("#r-play", Button).press()
        check("it plays to its end", await until(p, lambda: a.replay.n == len(a.replay.stops) - 1 and not a.playing))
        a.open_session(TMP / "nowhere")
        await p.pause(0.3)
        check("a folder that isn't one leaves things as they are", a.mode == "recorded" and a.replay.at == at)
    a.finish()


async def checks():
    """a check: run, cancelled, or not possible"""
    a = app(Bench())
    async with a.run_test(size=(80, 24)) as p:
        await on(p, a)
        await p.press("4")
        start, box = a.query_one("#t-start", Button), a.query_one("#tasks", OptionList)
        await until(p, lambda: not start.disabled)
        start.press()
        check("it says how it ended, and what it said", await until(p, lambda: "Say hello: passed" in text(a, "#t-state") and "hello" in text(a, "#tail")))
        box.highlighted = 2
        check("what it lacks is said", await until(p, lambda: "no-such-program isn't installed" in text(a, "#task")) and start.disabled)
        box.highlighted = 1
        await until(p, lambda: a.task().name == "long" and not start.disabled)
        start.press()
        await until(p, lambda: a.run_ and a.run_.task.name == "long" and a.run_.lines)
        await p.press("2")
        check("no recording while a check runs", await until(p, lambda: a.query_one("#start", Button).disabled and "check" in str(a.query_one("#start", Button).label)))
        child = a.run_.p
        await p.press("4")
        await until(p, lambda: not a.query_one("#t-cancel", Button).disabled)
        a.query_one("#t-cancel", Button).press()
        check("cancelled, and its process is gone", await until(p, lambda: a.run_.result() == "cancelled") and child.poll() is not None)
    a.finish()


async def sizes():
    """small, large, and changed on the way; no colour, no fine marks"""
    a = app(Bench(), plain=True)
    async with a.run_test(size=(80, 24)) as p:
        await on(p, a)
        for w, h in ((80, 24), (140, 50), (60, 18), (100, 30)):
            await p.resize_terminal(w, h)
            for n in "12345":
                await p.press(n)
                await p.pause(0.05)
            top = a.query_one("#top")
            check(f"{w} by {h}: every page, and the top line is there", top.region.height == 2 and top.region.width == w and a.query_one("#tabs").region.bottom <= h)
        await p.press("question_mark")
        await p.pause(0.3)
        check("help", isinstance(a.screen, dialogs.Reader))
        await p.press("escape")
        await p.press("1")
        await p.pause(0.6)
        check("plain marks only", all(ord(c) < 128 for c in text(a, "#load") + text(a, "#top")), text(a, "#load"))
        check("unvisited places are not 0", "BLACK FUR" in text(a, "#places") and any(x.split()[-4:] == ["-"] * 4 for x in text(a, "#places").splitlines() if "BLACK FUR" in x), text(a, "#places"))
    a.finish()


# ---- as a program, in a terminal of its own
def terminal(*args, env=None):
    import pty
    pid, fd = pty.fork()
    if not pid:
        import fcntl
        import struct
        import termios
        fcntl.ioctl(1, termios.TIOCSWINSZ, struct.pack("HHHH", 24, 80, 0, 0))
        os.environ.update({"TERM": "xterm-256color", **(env or {})})
        os.chdir(ROOT)
        os.execv(sys.executable, [sys.executable, *args])
    return pid, fd


def pump(fd, secs, what=None):
    """what it draws has to be read, or it stands still"""
    import select
    out, end, shut_ = b"", time.monotonic() + secs, False
    while time.monotonic() < end and not (what and what()):
        if shut_:                        # (Linux says so with an error, a moment before the program itself is gone)
            time.sleep(0.05)
        elif select.select([fd], [], [], 0.05)[0]:
            try:
                out += os.read(fd, 65536)
            except OSError:
                shut_ = True
    return out


async def shut():
    """a window that is shut, or a kill: the recording gets its end and the simulator goes"""
    for name, how in (("hang up", signal.SIGHUP), ("terminate", signal.SIGTERM)):
        at, key = TMP / name.replace(" ", "-"), "--simulator" if links.HOST.is_file() else "--demo"
        pid, fd = terminal("-m", "workbench", key, "--sessions", str(at), env={"PYTHONPATH": str(ROOT / "tools"), "NO_COLOR": "1"})
        pump(fd, 5)
        os.write(fd, b"2")
        pump(fd, 1)
        os.write(fd, b"\r")
        logs = lambda: list(at.glob("practice/*/log.jsonl"))         # noqa: E731
        pump(fd, 10, lambda: logs() and '"sample"' in logs()[0].read_text())
        kids = subprocess.run(["pgrep", "-P", str(pid)], capture_output=True, text=True).stdout.split()
        os.kill(pid, how)
        done = []
        pump(fd, 10, lambda: done.append(os.waitpid(pid, os.WNOHANG)) or done[-1][0])
        os.close(fd)
        ended = bool(done and done[-1][0])
        if not ended:
            os.kill(pid, signal.SIGKILL)
            os.waitpid(pid, 0)
        check(f"{name}: it goes", ended)
        check(f"{name}: the recording has its end and its summary", logs() and replay.read(logs()[0].parent)[1][-1]["kind"] == "end" and (logs()[0].parent / "summary.md").is_file(), logs())
        check(f"{name}: no child is left", not any(subprocess.run(["ps", "-p", k], capture_output=True).returncode == 0 for k in kids), kids)


async def midi():
    """the real way in, through this computer's MIDI, to a pretend FM-1 on a port of its own. No other port is opened"""
    if sys.platform != "darwin":
        print("  (only tried on macOS: skipped)")
        return
    name = f"Pretend FM-1 {os.getpid()}"
    q = subprocess.Popen([sys.executable, "-m", "workbench.pretend", name], stdout=subprocess.PIPE, text=True, env={**os.environ, "PYTHONPATH": str(ROOT / "tools")})
    q.stdout.readline()
    a = app(waits=(0.5,) * 40)
    try:
        async with a.run_test(size=(80, 24)) as p:
            await until(p, lambda: a.screen.asked and any(x["name"] == name for x in a.screen.found))
            box = a.screen.query_one(OptionList)
            check("it is in the list", ("port " + name) in [o.id for o in box.options])
            box.highlighted = [o.id for o in box.options].index("port " + name)
            await p.press("enter")
            check("it answers over MIDI", await on(p, a) and a.mode == "device", (a.state, a.why))
            check("its handshake and its name are read", a.picture.about["device"]["identity"] == "FM-1_0")
            await p.press("3")
            a.query_one("#hear", Switch).value = True
            check("ordinary MIDI is heard, when asked to", await until(p, lambda: "note_on" in text(a, "#traffic"), 5))
            q.kill()
            q.wait(5)
            check("its port goes: lost", await until(p, lambda: a.state == "lost", 10))
            q2 = subprocess.Popen(q.args, stdout=subprocess.PIPE, text=True, env={**os.environ, "PYTHONPATH": str(ROOT / "tools")})
            try:
                check("it is there again: back by itself", await until(p, lambda: a.state == "on" and a.epoch == 2, 15), (a.state, a.why))
            finally:
                q2.terminate()
                q2.wait(5)
    finally:
        if q.poll() is None:
            q.kill()
        check("the port is let go", a.finish())


CASES = [nothing, ports, record, cable, change, old, checks, sizes, shut, midi]


def main():
    global TMP
    want = sys.argv[1:]
    if len(want) == 1:
        TMP = Path(tempfile.mkdtemp(prefix="workbench-ui-"))
        asyncio.run(next(c for c in CASES if c.__name__ == want[0])())
        shutil.rmtree(TMP, ignore_errors=True)
        sys.exit(fails != 0)

    def one(c):
        try:
            r = subprocess.run([sys.executable, __file__, c], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=90, stdin=subprocess.DEVNULL)
            return c, r.returncode, r.stdout
        except subprocess.TimeoutExpired as e:
            return c, 1, f"{(e.stdout or b'').decode() if isinstance(e.stdout, bytes) else e.stdout}\n  FAIL it hung"
    bad = 0
    with ThreadPoolExecutor(4) as pool:
        for c, code, out in pool.map(one, want or [c.__name__ for c in CASES]):
            print(f"{c}:\n{out.rstrip()}")
            bad += code != 0
    print(f"workbench, its screen: {bad} cases FAILED" if bad else "workbench, its screen: every case passed")
    sys.exit(bad != 0)


if __name__ == "__main__":
    main()
