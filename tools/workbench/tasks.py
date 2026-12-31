# SPDX-License-Identifier: GPL-3.0-only
"""The checks the Workbench can start: these and no others. Each is a fixed list of words, never a line for a shell, and nothing typed gets into one."""
import collections
import datetime
import os
import shutil
import signal
import subprocess
import threading
import time

from . import ROOT

LOGS = ROOT / "app/build/workbench/checks"


class Task:
    def __init__(self, name, title, cmd, takes, notes, needs=(), modules=(), result=None, tools=()):
        self.name, self.title, self.cmd, self.takes, self.notes, self.needs, self.modules, self.result, self.tools = name, title, cmd, takes, notes, needs, modules, result, tools

    def missing(self):
        """what isn't there that it needs, in words. (Python's own modules are asked for in the python3 it will run with)"""
        out = [f"{n} isn't installed" for n in self.needs if not shutil.which(n)]
        if not (ROOT / "base/tools/fm1_companion.py").is_file():
            out.append("base/ is empty: git submodule update --init --recursive")
        gone = [t for t in self.tools if not (ROOT / "base/.toolchain" / t).exists()]
        if gone:
            out.append(f"base/tools/setup_toolchain.sh --only {','.join(gone)} hasn't been run")
        if self.modules and shutil.which("python3"):
            ask = "import importlib.util as u, sys; print(*[m for m in sys.argv[1:] if not u.find_spec(m)])"
            try:
                gone = subprocess.run(["python3", "-c", ask, *self.modules], capture_output=True, text=True, timeout=20, stdin=subprocess.DEVNULL).stdout.split()
            except (OSError, subprocess.TimeoutExpired):
                gone = []
            out += [f"python3 has no {m}" for m in gone]
        return out


PY = ("python3",)
TASKS = [
    Task("simulator", "Build the simulator", ["sh", "build.sh", "--host"], "under a minute", "Makes app/build/host/zoomies_host, which simulator mode needs. No FM-1, no sound.", ("cc", *PY), ("PIL",)),
    Task("quick-lab", "Quick audio lab", ["python3", "tools/lab/lab.py", "quick"], "about half a minute",
         "The sound, measured: clicks, gates, tuning, timing. Makes sound files and plays none. Uses most of the processor. No FM-1.", ("cc", *PY), ("numpy", "scipy", "PIL"), "app/build/lab/quick/index.html"),
    Task("app-tests", "App tests", ["sh", "tests/run_tests.sh"], "about a minute", "Every test of the instrument, in the simulator. Uses the whole processor. No FM-1.", ("cc", *PY), ("PIL",)),
    Task("site-tests", "Site tests", ["sh", "tests/run_site.sh"], "a few minutes", "Builds the browser version and the website, and tests both. Fetches the published release. No FM-1.", ("cc", "node", *PY), ("PIL",), "app/build/site/index.html", ("zig", "fm1-reader")),
    Task("full-lab", "Full audio lab (long)", ["python3", "tools/lab/lab.py", "full"], "long: it plays twenty minutes in every place",
         "Every knob in every place. Makes many sound files and plays none. Uses most of the processor for all of it. No FM-1.", ("cc", *PY), ("numpy", "scipy", "PIL"), "app/build/lab/full/index.html"),
]


class Run:
    """one task, running. It has a process group of its own, so that ending it ends what it started, and nothing else"""
    LAST = 400

    def __init__(self, task, logs=LOGS, cwd=ROOT):
        self.task, self.tail, self.lines, self.code, self.cancelled = task, collections.deque(maxlen=self.LAST), 0, None, False
        logs.mkdir(parents=True, exist_ok=True)
        self.log = logs / f"{task.name}-{datetime.datetime.now():%Y%m%d-%H%M%S-%f}.log"
        self.t0, self.t1 = time.monotonic(), None
        env = {k: v for k, v in os.environ.items() if k not in ("VIRTUAL_ENV", "PYTHONPATH", "PYTHONHOME")} | {"PYTHONUNBUFFERED": "1"}
        self.p = subprocess.Popen(task.cmd, cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, start_new_session=True)
        self.reader = threading.Thread(target=self.read, name=f"task {task.name}", daemon=True)
        self.reader.start()

    def read(self):
        with open(self.log, "wb") as f:
            while chunk := self.p.stdout.readline(4096):         # (a line without an end is no reason to keep all of it)
                f.write(chunk)
                f.flush()
                self.tail.append(chunk.decode("utf-8", "replace").rstrip("\r\n"))
                self.lines += 1
        self.code = self.p.wait()
        self.t1 = time.monotonic()

    def running(self):
        return self.t1 is None

    def seconds(self):
        return (self.t1 or time.monotonic()) - self.t0

    def signal(self, s):
        try:
            os.killpg(self.p.pid, s)     # (its own group: the leader's number is the group's)
        except (ProcessLookupError, PermissionError):
            pass

    def cancel(self, patience=3.0):
        """asks it to end, and then ends it. Waits: not for the screen's thread"""
        if not self.running():
            return
        self.cancelled = True
        self.signal(signal.SIGTERM)
        self.reader.join(patience)
        if self.reader.is_alive():
            self.signal(signal.SIGKILL)
            self.reader.join(patience)

    def result(self):
        if self.running():
            return "running"
        return "cancelled" if self.cancelled else "passed" if self.code == 0 else f"FAILED (exit {self.code})"
