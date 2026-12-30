#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A build that times itself, for docs/implementation/FM1-MEASURING.md: a copy of app/ with app/measure.h turned on and the stacks marked. The
ordinary build is left alone, and never has any of it.

    python3 tools/measuring_build.py                    # the FM-1: app/build/measuring/zoomies-measuring.fwsc (needs what ./build.sh needs)
    python3 tools/measuring_build.py --one-core         # the same on one core: zoomies-measuring-one-core.fwsc
    python3 tools/measuring_build.py --host             # the simulator, to see that it runs. Its times are this computer's, not an FM-1's
"""
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def swap(f, what, to):
    s = f.read_text()
    if s.count(what) != 1:
        raise SystemExit(f"{f.name}: {what!r} is not there once")
    f.write_text(s.replace(what, to))


def main():
    one, host = "--one-core" in sys.argv, "--host" in sys.argv
    if set(sys.argv[1:]) - {"--one-core", "--host"}:
        raise SystemExit(__doc__)
    out = ROOT / "app" / "build" / "measuring"
    app = out / "app"
    shutil.rmtree(app, ignore_errors=True)
    shutil.copytree(ROOT / "app", app, ignore=shutil.ignore_patterns("build", "tests"))
    swap(app / "measure.h", "#define ZOOMIES_MEASURE 0", "#define ZOOMIES_MEASURE 1")
    toml = app / "fm1.toml"
    swap(toml, "companion = true", "crash_history = true               # (marks the stacks)\ncompanion = true")
    if one:
        toml.write_text(re.sub(r"^cpu2(_fallback)? = true.*\n", "", toml.read_text(), flags=re.M))
    subprocess.run([sys.executable, ROOT / "base/tools/build.py", app, *(["--host"] if host else [])], check=True, env={**os.environ})
    if host:
        print(app / "build/host/zoomies_host")
        return
    to = out / f"zoomies-measuring{'-one-core' if one else ''}.fwsc"
    shutil.copy(app / "build/zoomies.fwsc", to)
    print(to)


if __name__ == "__main__":
    main()
