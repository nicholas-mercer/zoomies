#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The website, as built: every link goes somewhere in it, and works at the top of a domain or in a folder; nothing is asked of
another site; words for pictures and controls; colours that can be read; and the address and the installer, when they are given.
    ./build.sh --web && python3 site/build.py && python3 tests/site_test.py"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
import tomllib
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
HOME = tomllib.loads((Path(__file__).resolve().parents[1] / "site/site.toml").read_text())["base_url"]
SITE = ROOT / "app" / "build" / "site"
VOID = {"area", "br", "hr", "img", "input", "link", "meta", "source"}
fails = 0


def check(what, bad):
    global fails
    print(f"  {'FAIL' if bad else 'ok  '} {what}" + (f": {bad}" if bad else ""))
    fails += bool(bad)


class Page(HTMLParser):
    def __init__(self, f):
        super().__init__()
        self.links, self.ids, self.heads, self.said, self.open = [], [], [], [], []
        self.feed(f.read_text(encoding="utf-8"))

    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if "id" in a:
            self.ids.append(a["id"])
        self.links += [a[k] for k in ("href", "src") if k in a]
        if re.fullmatch(r"h[1-6]", tag):
            self.heads.append(int(tag[1]))
        if tag == "img" and not a.get("alt"):
            self.said.append(f"a picture with no words: {a.get('src')}")
        if tag == "svg" and a.get("role") == "img" and not a.get("aria-label"):
            self.said.append("a drawing with no words")
        if tag == "a" and a.get("target"):
            self.said.append("a link that opens a tab")
        if tag not in VOID:
            self.open.append(tag)

    def handle_endtag(self, tag):
        if tag in self.open:
            while self.open.pop() != tag:
                pass


def light(c):
    v = [int(c[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    r, g, b = (x / 12.92 if x <= .03928 else ((x + .055) / 1.055) ** 2.4 for x in v)
    return .2126 * r + .7152 * g + .0722 * b


def contrast(a, b):
    hi, lo = sorted((light(a), light(b)), reverse=True)
    return (hi + .05) / (lo + .05)


def look_over(site, may=()):
    pages = {f: Page(f) for f in sorted(site.rglob("*.html")) if f.parent.name not in ("emu", "installer")}
    dead, away, said = [], set(), []
    for f, p in pages.items():
        where = f.relative_to(site)
        for url in p.links:
            u = urlsplit(url)
            if u.scheme in ("http", "https"):
                away.add(url)
                continue
            if url.startswith("/"):
                dead.append(f"{where}: {url} only works at the top of a domain")
                continue
            to = (f.parent / unquote(u.path)).resolve() if u.path else f
            if to.is_dir():
                to /= "index.html"
            if not to.is_file() or not to.is_relative_to(site.resolve()):
                dead.append(f"{where}: {url}")
            elif u.fragment and to in pages and u.fragment not in pages[to].ids:
                dead.append(f"{where}: {url} (no such place on that page)")
        said += [f"{where}: {x}" for x in p.said]
        if p.heads.count(1) != 1 or any(b - a > 1 for a, b in zip(p.heads, p.heads[1:])):
            said.append(f"{where}: its headings skip about: {p.heads}")
        if len(set(p.ids)) != len(p.ids):
            said.append(f"{where}: two places with one name")
        if p.open:
            said.append(f"{where}: left open: {p.open}")
    return dead, sorted(x for x in away if not x.startswith(tuple(may))), said


def fake_package(f):
    """what make_site.py looks for in a release package, and nothing else: only to see that the page around it is put together"""
    raw = bytearray(b"FELUCCA-LOADER-1".ljust(4096, b"\0"))
    who = tomllib.loads((ROOT / "app" / "fm1.toml").read_text())["id_prefix"] + "010000"
    for i in range(20):
        raw[i * 0x30 + 0x2F] = ord(who[i]) + i + 1 & 0xFF if i < len(who) else 0x7D
    f.write_bytes(raw)


def words_kept():
    """the archive of words files, with the firmware's own generator run twice into one folder, as two versions of Zoomies would"""
    sys.path[:0] = [str(ROOT / "site"), str(ROOT / "base/tools")]
    import build
    import contextlib
    import gen_words
    import io
    bad = []
    with tempfile.TemporaryDirectory() as t:
        t = Path(t)
        made_up = t / "made-up.tsv"               # (not a release: the real words have never changed, so there is no second real file)
        made_up.write_text("# url: https://example.org/words/\nMADE UP FOR A TEST\tnot a real version\n")
        shutil.copytree(ROOT / "app/web/words", t / "kept")
        before = {f.name: f.read_bytes() for f in (t / "kept").glob("*.json")}
        with contextlib.redirect_stdout(io.StringIO()):
            gen_words.main(ROOT / "app/words.tsv", t / "kept", t / "a.h")
            gen_words.main(made_up, t / "kept", t / "b.h")
        new = re.search(r"[0-9a-f]{10}\.json", (t / "b.h").read_text())[0]
        build.keep_words(t / "kept", new, t / "site")
        after = {f.name: f.read_bytes() for f in (t / "site").iterdir()}
        bad += ["an older one is gone or changed"] * any(after.get(n) != b for n, b in before.items())
        bad += ["the new one is missing"] * (new not in after or len(after) != len(before) + 1)

        def refused(what, archive, current):
            try:
                build.keep_words(archive, current, t / what.replace(" ", "-"))
                bad.append(f"{what}: taken")
            except SystemExit:
                pass
        refused("one that is not there", t / "kept", "0123456789.json")
        (t / "kept" / next(iter(before))).write_text('{"format":1,"words":[]}\n')
        refused("an old one with something else in it", t / "kept", new)
    gone = subprocess.run(["git", "log", "--diff-filter=DMR", "--name-only", "--format=", "--", "app/web/words"], cwd=ROOT, capture_output=True, text=True)
    return bad + [f"{x} was changed or deleted once" for x in gone.stdout.split()]


def main():
    known = ("https://www.m-vave.com/download", "https://github.com/hugelton/felucca-bsp/tree/main/tools")
    dead, away, said = look_over(SITE, known + ((HOME,) if HOME else ()))
    check("every link goes somewhere, from any folder", dead)
    check("no page sends anyone somewhere we did not mean to", away)
    check("words, headings and places in order", said)
    text = "\n".join(f.read_text(encoding="utf-8") for f in SITE.rglob("*") if f.suffix in (".html", ".css", ".js") and "emu" not in f.parts)
    check("no page of ours names this computer or an address nobody chose", re.findall(r"localhost|127\.0\.0\.1|nicholas-mercer|github\.io", text))
    told = re.findall(r"<(?:link|meta)[^>]*" + re.escape(HOME) + r"[^>]*>", text) if HOME else []
    check("our own address is only told to other sites: no link, script or picture of a page depends on it",
          [] if not HOME or (told and len(told) == text.count(HOME) and all('rel="canonical"' in x or 'property="og:' in x for x in told)) else ["it does"])
    install = (SITE / "install/index.html").read_text()
    top = install[install.index("<h1"):install.index("<h2")]
    check("no installer without a package: nothing leads to one, and the page opens by saying so, with something to do instead",
          [x for x in ("installer", "firmware") if (SITE / x).exists()] + [x for x in ("installer/", "firmware/") if f'href="../{x}' in text]
          + [f"it does not say: {x}" for x in ("hasn't been tested on an FM-1", "nothing to install yet", 'href="../play/"') if x not in re.sub(r"</?span[^>]*>", "", top).replace("&#x27;", "'")])
    odd = []
    for f in (f for f in SITE.rglob("index.html") if "emu" not in f.parts):
        s = f.read_text()
        body, foot = s[s.index("<body"):s.index("<footer>")], s[s.index("<footer>"):s.index("</footer>")]
        odd += [f"{f.parent.name}: {why}" for why, bad in (
            ("the umbrella name outside the footer", re.search(r"it fits,? it sits", body, re.I)),
            ("the umbrella name not once in the footer", foot.count("If It Fits, It Sits.") != 1),
            ("a footer without its three links", re.findall(r">([^<>]+)</a>", foot) != ["About", "Credits", "License"]),
            ("a home link without a name", 'class="sr">Zoomies home</span></a>' not in body)) if bad]
    check("Zoomies at the top of every page, and the umbrella only in its footer", odd)
    about = (SITE / "about/index.html").read_text()
    check("About has its places, its credits, the licence by name and the non-affiliation",
          [x for x in ('id="source"', 'id="feedback"', 'id="credits"', "Charles Vestal", "Leo Kuroshita", "fm1-reader", "eSpeak NG", "Jeremy Tribby", "version 3 only", "affiliated with")
           if x not in about])
    check("every file a page links to has an ending, so that a host knows what it is",
          [u for f in SITE.rglob("index.html") if "emu" not in f.parts for u in re.findall(r'href="(?!https?:)([^"#?]+)', f.read_text()) if not u.endswith("/") and "." not in u.rsplit("/", 1)[-1]])
    check("nothing plays by itself", re.findall(r"<(?:audio|video)|autoplay(?!; midi)", text))
    dim = []
    for f in SITE.rglob("index.html"):
        m = re.search(r"--ground:(#\w+);--soft:(#\w+);--yarn:(#\w+)", f.read_text())
        if m:
            ground, soft, yarn = m.groups()
            dim += [f"{f.parent.name}: {n} {contrast(c, ground):.1f}" for n, c, least in (("text", "#f8f2e8", 7), ("links", yarn, 4.5), ("edges", soft, 3), ("wrong", "#ffb3a0", 4.5))
                    if contrast(c, ground) < least]
    css = (SITE / "style.css").read_text()
    card, ink = (re.search(rf"--{n}: (#\w+)", css)[1] for n in ("card", "ink"))
    dim += [f"writing on cardboard {contrast(card, ink):.1f}"] if contrast(card, ink) < 4.5 else []
    check("every colour can be read on its room, and on cardboard", dim)
    frame = (SITE / "emu/index.html").read_text()
    named = re.findall(r"[0-9a-f]{10}\.json", " ".join(f.name for f in (SITE / "words").iterdir()))
    check("the screen reader's words are beside the instrument", [] if named and "../words/" in frame else ["they are not"])
    served = [json.loads(f.read_text()) for f in (SITE / "words").iterdir()]
    link = re.search(r'ANN_WORDS_URL "([^"]+)"', (ROOT / "app/build/gen/ann_words.h").read_text())[1]
    check("the words this firmware asks for are at the address it asks", [] if link.startswith(HOME) and (SITE / link[len(HOME):]).is_file()
          and all(w["format"] == 1 and w["words"] for w in served) else [link])
    check("a new words file leaves the old ones, and a changed or missing one stops the build", words_kept())
    conf, fw = (tomllib.loads((ROOT / f).read_text()) for f in ("site/site.toml", "app/fm1.toml"))
    who = [fw["author"].encode(), fw["repo"].split("/")[3].encode()]
    check("no file says who made it, while the source is closed", [] if conf["repo_public"] or conf["source_archive"] else
          [str(f.relative_to(SITE)) for f in SITE.rglob("*") if f.is_file() and any(w.lower() in f.read_bytes().lower() for w in who)])
    vercel = json.loads((ROOT / "vercel.json").read_text())
    check("the host's settings: folders end in a slash, words can be read from anywhere, and nothing stands in for a missing file",
          [] if vercel["trailingSlash"] is True and vercel["outputDirectory"] == "app/build/site" and not {"rewrites", "routes"} & set(vercel)
          and [h["source"] for h in vercel["headers"] if any(x["key"] == "Access-Control-Allow-Origin" for x in h["headers"])] == ["/words/(.*)"] else ["not as it should be"])
    check("licences for what is in it", [x for x in ("licences/SOURCES.txt", "licences/espeak-ng.txt", "licences/zoomies.txt", "licences/fm1-base.txt", "fonts/OFL.txt", "fonts/zoomies-pixel.woff2", "emu/reader/espeak/LICENSE")
                                         if not (SITE / x).is_file()])

    with tempfile.TemporaryDirectory() as t:
        t = Path(t).resolve()
        fake_package(t / "z.fwsc")
        r = subprocess.run([sys.executable, str(ROOT / "site/build.py"), "--out", str(t / "s"), "--base-url", "https://example.org/zoo/",
                            "--package", str(t / "z.fwsc"), "--version", "1.0"], capture_output=True, text=True)
        check("with an address and a package, it builds", r.returncode and r.stderr)
        if not r.returncode:
            home, inst = (t / "s/play/index.html").read_text(), (t / "s/install/index.html").read_text()
            check("the address is in it", [] if '<link rel="canonical" href="https://example.org/zoo/play/">' in home else ["not there"])
            page = (t / "s/installer/index.html").read_text()
            pkg = re.search(r'"pkg": "\.\./(firmware/[^"]+)"', page)
            check("the install page leads to the installer, and that to the package",
                  [] if "../installer/" in inst and "nothing to install yet" not in inst and pkg and (t / "s" / pkg[1]).is_file() else ["it does not"])
            dead, away, said = look_over(t / "s", known + ("https://example.org/zoo/",))
            check("and its links are good too", dead + away + said)
    print(f"the website: {fails} FAILED" if fails else "the website: every door opens")
    return fails != 0


if __name__ == "__main__":
    sys.exit(main())
