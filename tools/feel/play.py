#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The ordinary instrument, the one before and gentle in the browser, to play: on this computer only.

    python3 tools/feel/play.py          then open http://127.0.0.1:8472. A minute the first time; ctrl-C ends it

Needs what ./build.sh --web needs: base/tools/setup_toolchain.sh --only zig,fm1-reader. All three keep their boxes in one place, so a creation made in one is there in the next:
close one before opening another. That is not where the website keeps yours. Not blind: the names are on them."""
import functools
import http.server
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WEB = ROOT / "app/build/feel/web"
SAY = {"ordinary": "Zoomies as it is", "before": "the sound of 1.8.2-beta1", "gentle": "half way: FEEL_MOVE 1, FEEL_TOUCH 1"}


class Quiet(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cache-Control", "no-store")            # (after another build, not the one from before)
        super().end_headers()

    def log_message(self, *a):
        pass


def main():
    to = WEB / "play"
    shutil.rmtree(to, ignore_errors=True)
    for name in SAY:
        print("building", name, flush=True)
        cmd = [sys.executable, "base/tools/build.py", "app", "--web"] if name == "ordinary" else [sys.executable, "tools/feel/build.py", name, "--web"]
        done = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
        if done.returncode:
            sys.exit(done.stdout + done.stderr)
        shutil.copytree(ROOT / "app/build/emu" if name == "ordinary" else WEB / name / "app/build/emu", to / name, ignore=shutil.ignore_patterns("o2"))
        page = to / name / "index.html"
        page.write_text(page.read_text().replace("<title>", f"<title>{name.upper()}: ", 1))
    (to / "index.html").write_text("""<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width"><title>Zoomies: movement and touch</title>
<style>:root{color-scheme:light dark}body{font:17px/1.6 system-ui,sans-serif;max-width:640px;margin:3rem auto;padding:0 16px}a{color:inherit}li{padding:.4rem 0}</style><h1>Movement and touch, to play</h1><ul>"""
                                   + "".join(f'<li><a href="{n}/index.html"><b>{n}</b></a>: {w}</li>' for n, w in SAY.items())
                                   + "</ul><p>Pack a creation in a box in one, close it, and open the same box in another: the same knobs, another feel. Gentle isn't in any release.</p></html>")
    print("http://127.0.0.1:8472", flush=True)
    try:
        http.server.ThreadingHTTPServer(("127.0.0.1", 8472), functools.partial(Quiet, directory=str(to))).serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
