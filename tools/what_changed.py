#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Which jobs of "Test and build" a change needs (.github/workflows/test.yml). A release is never asked: a tag is always built and tested whole.

    python3 tools/what_changed.py pull_request     for the merge GitHub has checked out; or push, or anything else for everything
    python3 tools/what_changed.py --test

It says site=, workbench= and instrument=, true or false. Only what is named below may leave a job out: a file nobody thought of gets them all."""
import re
import subprocess
import sys

# words, pages, and what puts the website together. (The site's two jobs always run for these: they build and look at the pages)
SITE = [r"docs/.*", r"[A-Z-]+\.md", r"LICENSE", r"\.github/ISSUE_TEMPLATE/.*", r"site/.*", r"vercel\.json", r"tools/(get_release\.py|build_vercel\.sh|measure_site\.mjs|make_readme_pictures\.py)",
        r"tests/(site_test\.py|play_test\.mjs|easy_test\.mjs|now_test\.mjs|fake_fm1\.mjs|keep_test\.mjs|share_test\.mjs|run_site\.sh)"]
# .. but these are read by the instrument's tests or its build too
NOT = [r"site/examples/.*", r"site/make_examples\.py", r"docs/img/room\.png"]
MANUAL = r"docs/MANUAL\.md"                                        # tests/route_test.py reads its table: the workbench job has that one


def needs(files):
    is_ = lambda f, them: any(re.fullmatch(x, f) for x in them)  # noqa: E731
    instrument = not files or any(not is_(f, SITE) or is_(f, NOT) for f in files)
    return {"site": True, "workbench": instrument or any(is_(f, [MANUAL]) for f in files), "instrument": instrument}


ALL = {"site": True, "workbench": True, "instrument": True}
NONE = dict.fromkeys(ALL, False)


def git(*a):
    r = subprocess.run(["git", *a], capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else None


def what(event):
    if event not in ("pull_request", "push") or not git("rev-parse", "-q", "--verify", "HEAD^2"):
        return ALL, "not a merge, or asked for by hand"
    if event == "push" and git("rev-parse", "HEAD^{tree}") == git("rev-parse", "HEAD^2^{tree}"):
        return NONE, "the same files as the pull request had, which ran its own"
    files = git("diff", "--name-only", "--no-renames", "HEAD^1", "HEAD")
    return (ALL, "git can't say") if files is None else (needs(files.split("\n") if files else []), files)


def test():
    site, bench = {**NONE, "site": True}, {**NONE, "site": True, "workbench": True}
    for files, want in ((["docs/PLAN.md", "README.md", "site/site.toml"], site), (["site/js/home.js", "vercel.json"], site), (["site/js/keep-worklet.js", "tests/keep_test.mjs"], site), (["app/web/emu/app.js"], ALL), (["docs/MANUAL.md"], bench), (["app/sound/sound.c"], ALL), (["base"], ALL),
                        (["docs/PLAN.md", "app/app.h"], ALL), (["site/examples/calm.zoomies"], ALL), (["docs/img/room.png"], ALL), ([".github/workflows/test.yml"], ALL), (["something/new"], ALL),
                        (["build.sh"], ALL), (["tests/run_tests.sh"], ALL), (["tools/trial/build.py"], ALL), (["app/trial/worlds.h", "docs/character-and-performance/README.md"], ALL), (["tests/trial_test.py"], ALL),
                        (["site/js/easy.js", "tests/easy_test.mjs", "tests/now_test.mjs", "tests/fake_fm1.mjs", "docs/browser-instrument/CONTRACT.md"], site), (["app/web/emu/app_worklet.js"], ALL),
                        (["site/sounds/shelf.json", "site/js/recipe.js", "site/make_sounds.mjs"], site), (["app/music/groove.h", "tests/groove_test.py", "tools/groove/probe.c", "docs/borrow-my-groove/README.md"], ALL), (["app/web.c"], ALL), (["tools/workbench/app.py"], ALL), ([], ALL)):
        assert needs(files) == want, (files, needs(files))
    print("what_changed: as it should")


if __name__ == "__main__":
    if sys.argv[1:] == ["--test"]:
        sys.exit(test())
    jobs, why = what(sys.argv[1] if len(sys.argv) > 1 else "")
    print(why, file=sys.stderr)
    print("\n".join(f"{k}={str(v).lower()}" for k, v in jobs.items()))
