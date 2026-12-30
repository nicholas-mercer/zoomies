#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The FM-1 release the website offers: the one site/site.toml names, from its public GitHub release, and only if it is byte for byte
the one that was approved. Names none: says so, and there is no installer. Python alone.

    python3 tools/get_release.py            # -> app/build/release/zoomies-X.Y.Z.fwsc, which site/build.py then looks for
"""
import hashlib
import re
import sys
import time
import tomllib
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
KEPT = ROOT / "app" / "build" / "release"
MOST = 4 << 20                                    # (the FM-1's whole flash is 1 MB, so this is not a package)


def named(conf):
    """(version, SHA-256) from site.toml, or None: no installer. Half an answer stops the build"""
    version, sha = conf.get("release", ""), conf.get("release_sha256", "")
    if not version and not sha:
        return None
    if not re.fullmatch(r"\d{1,2}\.\d{1,2}(\.\d{1,2})?(-[A-Za-z0-9]+)?", version):       # (as .github/workflows/release.yml takes them)
        raise SystemExit(f"site.toml release {version!r}: a version such as 1.1.0 or 1.1.0-beta1, without the v")
    if not re.fullmatch(r"[0-9a-f]{64}", sha):
        raise SystemExit("site.toml release_sha256: the 64 letters and digits beside the .fwsc in the release's SHA256SUMS")
    if not conf["repo_public"]:
        raise SystemExit("site.toml: a release needs repo_public = true. People who get the firmware have to be able to get its source")
    return version, sha


def right(data, sha, what):
    got = hashlib.sha256(data).hexdigest()
    if got != sha:
        raise SystemExit(f"{what}: NOT the approved release. Its SHA-256 is {got}, and site.toml says {sha}")
    return data


def kept(version, sha, folder=KEPT):
    """the package, checked again each time it is used"""
    f = folder / f"zoomies-{version}.fwsc"
    if not f.is_file():
        raise SystemExit(f"site.toml names release {version}, and it isn't here yet: python3 tools/get_release.py")
    right(f.read_bytes(), sha, f)
    return f


def get(version, sha, repo, folder=KEPT):
    f = folder / f"zoomies-{version}.fwsc"
    if f.is_file() and hashlib.sha256(f.read_bytes()).hexdigest() == sha:
        return f
    url = f"{repo}/releases/download/v{version}/{f.name}"
    for again in (2, 5, 0):
        try:
            with urllib.request.urlopen(url, timeout=60) as r:
                data = r.read(MOST + 1)
            break
        except (urllib.error.URLError, OSError) as e:
            gone = isinstance(e, urllib.error.HTTPError) and e.code < 500
            if gone or not again:
                raise SystemExit(f"{url}: {e}. Is the release published, not a draft, and the repository public?")
            time.sleep(again)
    right(data, sha, url)
    folder.mkdir(parents=True, exist_ok=True)
    f.write_bytes(data)
    return f


if __name__ == "__main__":
    want = named(tomllib.loads((ROOT / "site" / "site.toml").read_text()))
    if not want:
        sys.exit(print("release: site.toml names none, so the website has no installer"))
    print(f"release: {get(*want, tomllib.loads((ROOT / 'app' / 'fm1.toml').read_text())['repo'])}, as approved")
