#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# A session with an FM-1, written down while you play:  tools/session.sh NAME
# Everything tools/fm1_session.py can do goes through here too (tools/session.sh bundle last), with a Python that can talk MIDI: this checkout's, or the main
# one's if this is a worktree of it. If there is none it makes one in app/build/midi, once, which fetches mido and python-rtmidi from PyPI.
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
main=$(cd "$root" && cd "$(git rev-parse --git-common-dir 2>/dev/null || echo .git)/.." 2>/dev/null && pwd) || main=$root
[ -f "$root/base/tools/fm1_companion.py" ] || { echo "base/ is empty. Once: git -C '$root' submodule update --init --recursive" >&2; exit 1; }
can() { [ -x "$1" ] && "$1" -c 'import sys, mido, rtmidi; sys.exit(sys.version_info < (3, 11))' 2>/dev/null; }
py=
for p in "$root/app/build/midi/bin/python" "$main/app/build/midi/bin/python"; do can "$p" && { py=$p; break; }; done
case ${1:-} in
"" | -h | --help) echo "tools/session.sh NAME [--package FILE.fwsc] [--chip 856014|B36014] [--minutes N]    or: bundle, summary, backup, check, record"; [ -n "${1:-}" ]; exit ;;
bundle | summary | check) py=${py:-python3} ;;
esac
if [ -z "$py" ]; then
    echo "Once: a Python with MIDI, in $root/app/build/midi"
    python3 -c 'import sys; sys.exit(sys.version_info < (3, 11))' || { echo "It needs Python 3.11 or later" >&2; exit 1; }
    python3 -m venv "$root/app/build/midi"
    "$root/app/build/midi/bin/pip" install -q mido==1.3.3 python-rtmidi==1.5.8
    py=$root/app/build/midi/bin/python
fi
case $1 in
bundle | summary | backup | check | record | start) ;;
*) set -- start "$@" ;;
esac
exec "$py" "$root/tools/fm1_session.py" "$@"
