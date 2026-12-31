#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""An FM-1 package, a simulator or a browser version with one of the experiments of app/sound/feel.h in it: for playing them against the ordinary one. A copy of app/ is
changed, never app/ itself, and what comes of it says what it is and can't be taken for a release (docs/movement-and-touch/README.md).

    python3 tools/feel/build.py gentle                  app/build/feel/fm1/zoomies-trial-gentle.fwsc (needs what ./build.sh needs)
    python3 tools/feel/build.py lively --measuring      the same, timing itself (docs/implementation/FM1-MEASURING.md): zoomies-trial-lively-measuring.fwsc
    python3 tools/feel/build.py gentle --host | --web   the simulator; the browser version
    python3 tools/feel/build.py 2 1                     FEEL_MOVE 2 and FEEL_TOUCH 1, or any other two"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from measuring_build import commit, swap  # noqa: E402

NAMED = {"gentle": (1, 1), "lively": (2, 2)}


def prepare(name, move, touch, measuring=False, where="fm1"):
    """-> the changed copy of app/"""
    app = ROOT / "app/build/feel" / where / (name + "-measuring" * measuring) / "app"
    shutil.rmtree(app, ignore_errors=True)
    shutil.copytree(ROOT / "app", app, ignore=shutil.ignore_patterns("build", "tests"))
    swap(app / "sound/feel.h", "#define FEEL_MOVE 0", f"#define FEEL_MOVE {move}")
    swap(app / "sound/feel.h", "#define FEEL_TOUCH 0", f"#define FEEL_TOUCH {touch}")
    # what a computer is told when it asks (base/docs/COMPANION.md), where an ordinary build says DEV, or a release its number: the Workbench and the recorder show both
    swap(app / "app.h", '#define APP_NAME "ZOOMIES"', f'#define APP_NAME "ZOOMIES"\n#define APP_VERSION "TRIAL {name}"\n'
         f'#define APP_COMPANION_EXTRAS "{"build=measuring;cores=2;" if measuring else ""}feel={name};move={move};touch={touch};commit={commit()}"')
    if measuring:                        # (as tools/measuring_build.py does it)
        swap(app / "measure.h", "#define ZOOMIES_MEASURE 0", "#define ZOOMIES_MEASURE 1")
        swap(app / "fm1.toml", "companion = true", "crash_history = true               # (marks the stacks)\ncompanion = true")
    return app


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    flags = set(sys.argv[1:]) - set(args)
    if flags - {"--measuring", "--host", "--web"} or len(flags) > 1 or not (len(args) == 1 and args[0] in NAMED or len(args) == 2 and all(a in "012" and len(a) == 1 for a in args)):
        raise SystemExit(__doc__)
    move, touch = NAMED[args[0]] if len(args) == 1 else map(int, args)
    if not move and not touch:
        raise SystemExit("0 0 is the ordinary instrument: ./build.sh")
    name = args[0] if len(args) == 1 else f"m{move}t{touch}"
    how = next((f[2:] for f in flags if f != "--measuring"), "fm1")
    app = prepare(name, move, touch, "--measuring" in flags, how)
    subprocess.run([sys.executable, ROOT / "base/tools/build.py", app, *([f"--{how}"] if how != "fm1" else [])], check=True, env={**os.environ})
    if how != "fm1":
        return print(app / "build")
    if f"feel={name};".encode() not in (app / "build/zoomies.elf").read_bytes():
        raise SystemExit("it doesn't say what it is")
    to = ROOT / "app/build/feel/fm1" / f"zoomies-trial-{name}{'-measuring' if flags else ''}.fwsc"
    shutil.copy(app / "build/zoomies.fwsc", to)
    print(to)


if __name__ == "__main__":
    main()
