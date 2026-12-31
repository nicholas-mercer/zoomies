#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A build that times itself, for docs/implementation/FM1-MEASURING.md: a copy of app/ with app/measure.h turned on and the stacks marked. The
ordinary build is left alone, and never has any of it.

    python3 tools/measuring_build.py                    # the FM-1: app/build/measuring/zoomies-measuring.fwsc (needs what ./build.sh needs)
    python3 tools/measuring_build.py --one-core         # the same on one core: zoomies-measuring-one-core.fwsc
    python3 tools/measuring_build.py --sliced           # the trial's (docs/performance/TRIAL.md): zoomies-measuring-sliced.fwsc. A save rubs flash out in bites of a
                                                        # millisecond, with interrupts let in between. In no other build, and never in a release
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


def commit():
    """the one this is built from, with a + behind it if app/ or base has changes of its own; "unknown" outside a checkout"""
    def git(*a):
        return subprocess.run(["git", "-C", str(ROOT), *a], capture_output=True, text=True)
    head = git("rev-parse", "HEAD").stdout.strip()
    return head + "+" * bool(git("status", "--porcelain", "--", "app", "base").stdout.strip()) if head else "unknown"


def main():
    one, sliced, host = "--one-core" in sys.argv, "--sliced" in sys.argv, "--host" in sys.argv
    if set(sys.argv[1:]) - {"--one-core", "--sliced", "--host"}:
        raise SystemExit(__doc__)
    if "FM1B_ERASE_SLICED" in os.environ:
        raise SystemExit("FM1B_ERASE_SLICED is set in the environment, where base/tools/build.py would take it for any build. Unset it: --sliced asks for it")
    out = ROOT / "app" / "build" / "measuring"
    app = out / ("app-sliced" if sliced else "app")
    shutil.rmtree(app, ignore_errors=True)
    shutil.copytree(ROOT / "app", app, ignore=shutil.ignore_patterns("build", "tests"))
    swap(app / "measure.h", "#define ZOOMIES_MEASURE 0", "#define ZOOMIES_MEASURE 1")
    # it says what it is, and which commit's, when a computer asks (base/docs/COMPANION.md, extras). The ordinary build says neither
    swap(app / "app.h", '#define APP_NAME "ZOOMIES"', f'#define APP_NAME "ZOOMIES"\n#define APP_COMPANION_EXTRAS "build=measuring;cores={1 if one else 2};{"erase=sliced;" if sliced else ""}commit={commit()}"'
         + ("\n#define FM1B_ERASE_SLICED 1" if sliced else ""))
    if sliced:                           # .. and one number more: did the chip pause when it was told to? If not, this is the other build under another name
        load = app / "load.h"
        swap(load, "2u * NWHEN + 3u)", "2u * NWHEN + 4u)")
        swap(load, 'SAVE[3] = {"Longest from block to block", "Saves", "Longest save"}', 'SAVE[4] = {"Longest from block to block", "Saves", "Longest save", "Rub-outs that did not pause"}')
        swap(load, "? saving.n : saving.most);", "? saving.n : i == 2u * NWHEN + 2u ? saving.most : plat_flash_held());")
    toml = app / "fm1.toml"
    swap(toml, "companion = true", "crash_history = true               # (marks the stacks)\ncompanion = true")
    if one:
        toml.write_text(re.sub(r"^cpu2(_fallback)? = true.*\n", "", toml.read_text(), flags=re.M))
    subprocess.run([sys.executable, ROOT / "base/tools/build.py", app, *(["--host"] if host else [])], check=True, env={**os.environ})
    if host:
        print(app / "build/host/zoomies_host")
        return
    if (b"fl_erase_window_ram" in (app / "build/zoomies.elf").read_bytes()) != sliced:       # (the function's name, in the program just linked)
        raise SystemExit("the rub-out in bites is " + ("not in this build, and was asked for" if sliced else "in this build, and nobody asked for it"))
    to = out / f"zoomies-measuring{'-one-core' if one else ''}{'-sliced' if sliced else ''}.fwsc"
    shutil.copy(app / "build/zoomies.fwsc", to)
    print(to)


if __name__ == "__main__":
    main()
