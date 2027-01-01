#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""An FM-1 package, a simulator or a browser version with the experiments of app/trial.h in it, for playing them against the ordinary one. A copy of app/ is changed, never
app/ itself, and what comes of it says what it is and can't be taken for a release (docs/character-and-performance/README.md).

    python3 tools/trial/build.py finalist               app/build/trial/fm1/zoomies-trial-finalist.fwsc (needs what ./build.sh needs): the three candidate worlds, CHOP and SNAG
    python3 tools/trial/build.py worlds                 only the three candidate worlds
    python3 tools/trial/build.py punch                  only CHOP and SNAG
    python3 tools/trial/build.py mono                   the ordinary build, and RUST CLAWS' chords kept on one loudspeaker: an experiment (docs/trust-and-share/MONO.md)
    python3 tools/trial/build.py perform                the ordinary build, and the room and the ending (TRIAL_PERFORM 1): an experiment (docs/little-performance/README.md)
    python3 tools/trial/build.py groove                 the ordinary build, and the audition's second way, where the low pattern answers (TRIAL_GROOVE 2): an experiment (docs/borrow-my-groove/README.md)
    python3 tools/trial/build.py finalist --measuring   the same, timing itself (docs/implementation/FM1-MEASURING.md): zoomies-trial-finalist-measuring.fwsc
    python3 tools/trial/build.py finalist --host | --web   the simulator; the browser version
    python3 tools/trial/build.py 2 0                    TRIAL_WORLDS 2 (only 3 AM) and TRIAL_PUNCH 0, or any other two

The ordinary instrument, which these are held against, is ./build.sh. Each package is put down in app/build/trial/fm1/PACKAGES.json: what is in it, the commit, its size and
its SHA-256."""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from measuring_build import commit, swap  # noqa: E402

NAMED = {"finalist": (7, 1), "worlds": (7, 0), "punch": (0, 1), "before": (0, 0), "mono": (15, 1), "perform": (15, 1), "groove": (15, 1)}       # (mono: what the ordinary build is. finalist: 1.10.0-beta1's sound, RUST CLAWS as it was. before: 1.9.0-beta1's)


def prepare(name, worlds, punch, measuring=False, where="fm1", perform=0, groove=0):
    """-> the changed copy of app/, and the commit it says it is of"""
    app = ROOT / "app/build/trial" / where / (name + "-measuring" * measuring) / "app"
    of = os.environ.get("TRIAL_COMMIT") or commit()      # (TRIAL_COMMIT: for a build in a place that has the files and no checkout)
    shutil.rmtree(app, ignore_errors=True)
    shutil.copytree(ROOT / "app", app, ignore=shutil.ignore_patterns("build", "tests"))
    for k, v in (("TRIAL_WORLDS", worlds), ("TRIAL_PUNCH", punch), ("TRIAL_PERFORM", perform), ("TRIAL_GROOVE", groove)):
        is_ = re.search(rf"^#define {k} \d+$", (app / "trial.h").read_text(), re.M)
        if is_ and is_.group(0) != f"#define {k} {v}":
            swap(app / "trial.h", is_.group(0), f"#define {k} {v}")
        elif not is_:
            sys.exit(f"app/trial.h has no {k}")
    # what a computer is told when it asks (base/docs/COMPANION.md), where an ordinary build says DEV, or a release its number: the Workbench and the website show both
    swap(app / "app.h", '#define APP_NAME "ZOOMIES"', f'#define APP_NAME "ZOOMIES"\n#define APP_VERSION "TRIAL {name}"\n'
         f'#define APP_BUILD_TAGS "{"build=measuring;cores=2;" if measuring else ""}trial={name};worlds={worlds};punch={punch};{"perform=1;" if perform else ""}{f"groove={groove};" if groove else ""}commit={of}"')
    if measuring:                        # (as tools/measuring_build.py does it)
        swap(app / "measure.h", "#define ZOOMIES_MEASURE 0", "#define ZOOMIES_MEASURE 1")
        swap(app / "fm1.toml", "companion = true", "crash_history = true               # (marks the stacks)\ncompanion = true")
    return app, of


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    flags = set(sys.argv[1:]) - set(args)
    if flags - {"--measuring", "--host", "--web"} or len(flags) > 1 or not (len(args) == 1 and args[0] in NAMED or len(args) == 2 and args[0] in map(str, range(16)) and args[1] in ("0", "1")):
        raise SystemExit(__doc__)
    worlds, punch = NAMED[args[0]] if len(args) == 1 else map(int, args)
    name = args[0] if len(args) == 1 else f"w{worlds}p{punch}"
    how = next((f[2:] for f in flags if f != "--measuring"), "fm1")
    groove = 2 * int(name == "groove")         # (2: the audition's. The ordinary build's 1 is ./build.sh; the older names here are from before it, and have none)
    perform = int(name == "perform" or groove)
    app, of = prepare(name, worlds, punch, "--measuring" in flags, how, perform, groove)
    subprocess.run([sys.executable, ROOT / "base/tools/build.py", app, *([f"--{how}"] if how != "fm1" else [])], check=True, env={**os.environ})
    if how == "web":                     # its page says what it is, at the top and in its tab: nobody should take it for the website's
        page = app / "build/emu/index.html"
        says = f"EXPERIMENTAL, not a release: ZOOMIES TRIAL {name} ({'borrow my groove' if groove else 'the room and the ending' if perform else f'candidate worlds {worlds}, CHOP and SNAG {punch}'}), from {of[:12]}{'+' if of.endswith('+') else ''}"
        swap(page, "<title>ZOOMIES in the browser</title>", f"<title>TRIAL {name}: ZOOMIES, experimental</title>")
        text = page.read_text()
        at = text.index(">", text.index("<body")) + 1
        page.write_text(text[:at] + f'<p id="trial" role="note" style="margin:0;padding:.5rem 1rem;background:#7a2d12;color:#fff;font:600 14px/1.4 system-ui,sans-serif">{says}</p>' + text[at:])
    if how != "fm1":
        return print(app / "build")
    if f"trial={name};".encode() not in (app / "build/zoomies.elf").read_bytes():
        raise SystemExit("it doesn't say what it is")
    to = ROOT / "app/build/trial/fm1" / f"zoomies-trial-{name}{'-measuring' if flags else ''}.fwsc"
    shutil.copy(app / "build/zoomies.fwsc", to)
    book = to.parent / "PACKAGES.json"
    all_ = json.loads(book.read_text()) if book.exists() else {}
    all_[to.name] = {"what": f"EXPERIMENTAL, not a release: TRIAL {name}" + (", timing itself" if flags else ""), "worlds": worlds, "punch": punch, **({"perform": 1} if perform else {}), **({"groove": groove} if groove else {}), "measuring": bool(flags), "commit": of,
                     "bytes": to.stat().st_size, "sha256": hashlib.sha256(to.read_bytes()).hexdigest()}
    book.write_text(json.dumps(dict(sorted(all_.items())), indent=1) + "\n")
    print(to)


if __name__ == "__main__":
    main()
