#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The website from a bare checkout, as Vercel builds it (vercel.json, docs/VERCEL-LAUNCH.md): -> app/build/site
#   bash tools/build_vercel.sh
# Everything it fetches is pinned: the submodules by this commit; uv, Zig, Pillow and the screen reader by base/tools/toolchain.lock and
# base/uv.lock, whose hashes are checked before anything is unpacked. It builds the browser version only. The FM-1's installer offers the
# release that site/site.toml names, as GitHub built it, by its SHA-256; it names none, and there is no installer.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT=$PWD
say() { echo "build_vercel: $*"; }
die() { echo "build_vercel: STOPPED: $*" >&2; exit 1; }

# A package of the system's own, only where one is missing (Vercel's image is Amazon Linux, and its builds may use dnf)
system() {
    command -v dnf >/dev/null && [ "$(id -u)" = 0 ] || die "needs $1, and can't install it here"
    say "installing $1"
    dnf install -y -q "$1" >/dev/null || die "dnf could not install $1"
}
command -v git >/dev/null || system git
command -v curl >/dev/null || system curl-minimal
command -v tar >/dev/null || system tar
[ "$(uname -s)" != Linux ] || command -v xz >/dev/null || system xz       # (Zig comes as .tar.xz)

git rev-parse --verify -q HEAD >/dev/null || die "this is not a Git checkout. Import the repository; don't upload the folder"
git submodule update --init --recursive || die "a submodule could not be fetched at the commit this one names"
moved=$(git submodule status --recursive | grep '^[-+U]' || true)
[ -z "$moved" ] || die "not at the recorded commit: $moved"

# The screen reader by its commit. setup_toolchain.sh looks for it in the newest 50 of a branch that moves on, so it would be out of reach
# one day; it still checks what it finds here.
read -r reader url < <(awk '$1 == "fm1-reader" { print $4, $5 }' base/tools/toolchain.lock)
[ -n "${url:-}" ] || die "no fm1-reader in base/tools/toolchain.lock"
R=base/.toolchain/fm1-reader
if [ "$(git -C $R rev-parse HEAD 2>/dev/null || true)" != "$reader" ] || [ ! -d $R/.git ]; then
    rm -rf $R && git init -q $R
    git -C $R fetch -q --depth 1 "$url" "$reader" || die "$url no longer has $reader"
    git -C $R -c advice.detachedHead=false checkout -q FETCH_HEAD
fi
export UV_PYTHON=${UV_PYTHON:-3.13}
base/tools/setup_toolchain.sh --only uv,python,zig,fm1-reader
export PATH="$ROOT/base/.venv/bin:$PATH" FM1_READER="$ROOT/$R/web"
unset ZIG

# Pillow lays out the firmware's digits with FriBiDi, which it takes from the system (on a Mac gen_font.py finds Homebrew's, or says so)
raqm() { python3 -c 'import sys; from PIL import features; sys.exit(not features.check("raqm"))'; }
if [ "$(uname -s)" = Linux ] && ! raqm; then
    system fribidi
    raqm || die "Pillow still can't find FriBiDi"
fi

rm -rf app/build/emu app/build/gen app/build/site
./build.sh --web
[ -s app/build/emu/reader/espeak/espeak.wasm ] || die "the screen reader is not in the browser version"
# A words file that is only made here would be gone with the next words: it has to be in the repository
new=$(git status --porcelain --untracked-files=all -- app/web/words)
[ -z "$new" ] || die "commit the words files first (app/web/words, docs/PUBLISHING.md): $new"
python3 tools/get_release.py
python3 site/build.py
python3 tests/site_test.py
say "done: app/build/site, from $(git rev-parse HEAD)"
