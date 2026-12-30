#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/fm1_session.py bundle: from folders made here, with no FM-1 and no simulator. It takes only what it should, changes nothing, and says what is wrong."""
import hashlib
import json
import os
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fm1_session as S  # noqa: E402

fails = 0
TUNE = (ROOT / "site/examples/calm.zoomies").read_bytes()
HOME = str(Path.home())
VIBES = ["BIG ROOM, SMALL CAT", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", "UNDER THE SOFA"]
PARAMS = [{"id": 3, "group": "The FM-1", "name": "Times a note had to go", "labels": []}, {"id": 6, "group": "The FM-1", "name": "What plays", "labels": ["the loop", "the living band", "nothing", "four patterns"]},
          *({"id": 20 + i, "group": "Highest load", "name": v, "labels": []} for i, v in enumerate(VIBES)), *({"id": 40 + i, "group": "Blocks too late", "name": v, "labels": []} for i, v in enumerate(VIBES))]
WHO = {"name": "Zoomies", "app_version": "1.3.0-beta1", "identity": "FM-1_6369010300", "version": 3, "services": ["files"], "params": 20, "files": 17}


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""))
    fails += not ok


def line(kind, s, **what):
    return {"t": "2026-12-30T21:00:00.000+01:00", "s": s, "kind": kind, **what}


def reading(s, late=0):
    return line("sample", s, v={str(p["id"]): late if p["id"] == 40 else 1 for p in PARAMS})


def usual():
    return [line("device", 0, device=WHO, params=PARAMS), line("crash report", 0.1, lines=["reset: power on"]), reading(1), line("note", 2, text="the kick swallows G 🐈‍⬛ é"),
            line("copy", 2.1, file="now-210000-123.zoomies", creation=S.creation(TUNE, VIBES)), reading(6, 2), line("gap", 7, why=f"lost {HOME}/secret/port"),
            line("back", 20), line("restart", 20.1, ids=[40]), reading(21), line("end", 22, how="you ended it")]


def session(t, lines, name="session-20261230-210000", tail="", **given):
    at = Path(t) / name
    at.mkdir()
    (at / "session.json").write_text(json.dumps({"began": "2026-12-30T21:00:00+01:00", "commit": "c0ffee", "package": f"{HOME}/Downloads/z.fwsc", "package_sha256": "ab" * 32, "every": 5, "recorder_commit": "beef", **given}))
    (at / "log.jsonl").write_bytes("".join(json.dumps(x) + "\n" for x in lines).encode() + tail.encode())
    (at / "now-210000-123.zoomies").write_bytes(TUNE)
    return at


def run(*a):
    r = subprocess.run([sys.executable, str(ROOT / "tools/fm1_session.py"), "bundle", *map(str, a)], capture_output=True, text=True, encoding="utf-8", timeout=30)
    return r.returncode, r.stdout + r.stderr


def inside(z):
    with zipfile.ZipFile(z) as f:
        return {n: f.read(n) for n in f.namelist()}


def as_it_is(at):
    return {p.name: (hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else "", p.lstat().st_mtime_ns) for p in at.iterdir()}


def refused(what, f):
    try:
        f()
        check(what, False, "taken")
    except SystemExit as e:
        check(what, bool(e.code))


S.connector = None                                       # (a bundle that asked for an FM-1 would fall over here)
with tempfile.TemporaryDirectory() as t:
    t = Path(t)
    at = session(t, usual())
    (at / "box-01.zoomies").write_bytes(TUNE)
    (at / "loud.wav").write_bytes(b"RIFF")
    (at / ".env").write_text("KEY=hunter2")
    was = as_it_is(at)
    code, said = run(at)
    check("asked only to look: says what would be in it, and makes nothing", code == 0 and "Nothing was made" in said and "log.jsonl" in said and "now-210000-123.zoomies" in said and len(list(t.iterdir())) == 1, said)
    code, said = run(at, "--to", t / "a.zip")
    got = inside(t / "a.zip")
    m = json.loads(got["manifest.json"])
    check("the smallest: a manifest, the summary and the log", code == 0 and list(got) == ["manifest.json", "summary.md", "log.jsonl"], list(got))
    check("the session's folder is as it was", as_it_is(at) == was)
    check("no folder of home, box, sound or secret in it", not any(x in b"".join(got.values()) for x in (HOME.encode(), b"box-01", b"loud.wav", b"hunter2", b"/Downloads")))
    check("the owner's notes word for word", "the kick swallows G 🐈‍⬛ é" in got["log.jsonl"].decode() and "the kick swallows G 🐈‍⬛ é" in got["summary.md"].decode())
    log = [json.loads(x) for x in got["log.jsonl"].decode().splitlines()]
    check("every line, in order, same times and all", [(e["kind"], e["t"], e["s"]) for e in log] == [(e["kind"], e["t"], e["s"]) for e in usual()] and log[5]["v"] == usual()[5]["v"])
    check("what the owner says and what the FM-1 says are kept apart", m["the_owner_says"]["commit"] == "c0ffee" and m["the_owner_says"]["package"] == "z.fwsc"
          and m["the_fm1_says"] == [{"name": "Zoomies", "app_version": "1.3.0-beta1", "identity": "FM-1_6369010300"}] and m["which_build_it_was"].startswith("Not proved"))
    check("the gap, the restart and the readings are counted", (m["seen"]["readings"], m["seen"]["gaps"], m["seen"]["restarts"], m["seen"]["notes"]) == (3, 1, 1, 1) and m["seen"]["highest_seconds_between_readings"] == 15, m["seen"])
    check("each file's checksum is right", all(hashlib.sha256(got[f["file"]]).hexdigest() == f["sha256"] for f in m["files"]) and len(m["files"]) == len(got) - 1)
    check("and the original's, to find it again", m["session"]["sha256_of_the_original"]["log.jsonl"] == was["log.jsonl"][0] and m["session"]["folder"] == at.name)
    check("it says what a copy hasn't got", any("tails" in x for x in m["it_cannot_tell"]))
    check("the copy is listed, not taken", m["copies_of_the_tune"][0]["file"] == "now-210000-123.zoomies" and not m["copies_of_the_tune"][0]["in_this_bundle"])
    code, said = run(at, "--to", t / "a.zip")
    check("nothing is written over", code != 0 and "there already" in said and inside(t / "a.zip") == got, said)
    code, said = run(at, "--to", at / "in.zip")
    check("nor into the session's folder", code != 0 and as_it_is(at) == was, said)
    code, said = run(at, "--to", t / "b.zip", "--with", "now-210000-123.zoomies")
    check("a copy goes in when it's asked for", code == 0 and inside(t / "b.zip")["copies/now-210000-123.zoomies"] == TUNE, said)
    run(at, "--to", t / "c.zip")
    check("the same session makes the same zip", (t / "a.zip").read_bytes() == (t / "c.zip").read_bytes())
    for bad in ("box-01.zoomies", "loud.wav", "../a.zip", ".env", str(at / "box-01.zoomies")):
        code, said = run(at, "--to", t / "no.zip", "--with", bad)
        check(f"--with {Path(bad).name}: not one of the log's copies, and nothing is made", code != 0 and not (t / "no.zip").exists(), said)

    # a log that names what isn't its own
    (t / "outside.zoomies").write_bytes(TUNE)
    evil = ["../outside.zoomies", str(t / "outside.zoomies"), "..", "linked.zoomies", "a-folder.zoomies", "fake.zoomies", "gone.zoomies", "C:\\x.zoomies", "a\nb.zoomies", "x\u202e.zoomies"]
    at = session(t, [line("copy", i, file=f, creation=None) for i, f in enumerate(evil)] + [line("end", 99, how="q")], "evil")
    (at / "linked.zoomies").symlink_to(t / "outside.zoomies")
    (at / "a-folder.zoomies").mkdir()
    (at / "fake.zoomies").write_text("root:x:0:0")
    files, m = S.bundle_of(at)
    check("a log can't name its way out: not by .., a whole path, a link, a folder or another file", all("why_not" in x for x in m["copies_of_the_tune"]) and len(m["copies_of_the_tune"]) == len(evil), m["copies_of_the_tune"])
    for f in evil:
        refused(f"and asking for it by name doesn't help: {f!a:.40}", lambda f=f: S.bundle_of(at, [f]))
    code, said = run(at)
    check("a name can't play tricks on the terminal", code == 0 and "\u202e" not in said and "a\nb" not in said)
    check("a folder that was named otherwise isn't told", m["session"]["folder"] == "(another name)")
    os.remove(at / "log.jsonl")
    (at / "log.jsonl").symlink_to(t / "session-20261230-210000/log.jsonl")
    refused("a log that is a link", lambda: S.bundle_of(at))

    # recordings that didn't end well
    at = session(t, usual()[:-1], "cut", tail='{"t": "2026-12-30T21:0')
    files, m = S.bundle_of(at)
    check("the last line cut short: the rest is there, and it says so", len(dict(files)["log.jsonl"].splitlines()) == 10 and any("1 line " in x for x in m["wrong_with_the_recording"]) and any("cut off" in x for x in m["wrong_with_the_recording"]) and m["session"]["ended"] is None, m["wrong_with_the_recording"])
    for odd in ("12\n", '{"kind": "sample"}\n', '{"t": "x", "s": 1, "kind": "copy", "file": 3}\n', '{"t": "x", "s": 1, "kind": "password", "x": "hunter2"}\n', "[" * 5000 + "\n"):
        (at / "log.jsonl").write_text("".join(json.dumps(x) + "\n" for x in usual()[:4]) + odd)
        files, m = S.bundle_of(at)
        check(f"a line that isn't the recorder's: {odd[:30].strip()}", b"hunter2" not in dict(files)["log.jsonl"] and len(dict(files)["log.jsonl"].splitlines()) == 4 and m["wrong_with_the_recording"])
        S.summary(at)                                    # (nor does the summary fall over it)
    (at / "now-210000-123.zoomies").unlink()
    (at / "log.jsonl").write_text("".join(json.dumps(x) + "\n" for x in usual()))
    check("a copy that is gone: said, and the rest goes on", S.bundle_of(at)[1]["copies_of_the_tune"][0]["why_not"] == "missing")
    (at / "log.jsonl").write_text("")
    files, m = S.bundle_of(at)
    check("an empty one", "the log has nothing in it" in m["wrong_with_the_recording"] and dict(files)["log.jsonl"] == b"" and b"Nothing was written" in dict(files)["summary.md"])
    (at / "log.jsonl").unlink()
    check("no log at all", "log.jsonl is missing" in S.bundle_of(at)[1]["wrong_with_the_recording"])
    at = session(t, usual(), "untold")
    (at / "session.json").write_text("{")
    check("a session.json cut short: what the owner said is not made up", S.bundle_of(at)[1]["the_owner_says"]["commit"] == "not written down")
    (t / "nothing").mkdir()
    refused("a folder that is no session", lambda: S.bundle_of(t / "nothing"))
    refused("a folder that isn't there", lambda: S.bundle_of(t / "nowhere"))

    # what people type
    texts = ["same second", "same second", "half a \ud83d character", "猫が寝ている", "a\u2028b", "| table | `code`", "/Users/somebody/Music/x.wav and C:\\Users\\Some.Body\\x and /home/me"]
    at = session(t, [line("note", 1, text=x) for x in texts], "typed")
    files, m = S.bundle_of(at)
    out = [json.loads(x)["text"] for x in dict(files)["log.jsonl"].decode().split("\n") if x]
    check("two notes in one moment are two notes; any writing goes", out[:2] == texts[:2] and out[3:6] == texts[3:6] and m["seen"]["notes"] == 7, out)
    check("names of people's folders don't", not any(x in out[6] for x in ("somebody", "Some.Body", "/me")) and "Music/x.wav" in out[6], out[6])
print(f"bundle: {fails} FAILED" if fails else "bundle: only what it says, and nothing sent")
sys.exit(fails != 0)
