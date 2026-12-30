#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The website, as built: every link goes somewhere in it, and works at the top of a domain or in a folder; nothing is asked of
another site; words for pictures and controls; colours that can be read; and the address and the installer, when they are given.
    ./build.sh --web && python3 site/build.py && python3 tests/site_test.py"""
import hashlib
import html
import json
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import tomllib
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import get_release  # noqa: E402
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
            top = f.name == "404.html"                    # (the host shows it at any depth, so its links do start from the top)
            if url.startswith("/") != top and not url.startswith("#"):
                dead.append(f"{where}: {url} only works {'from one depth' if top else 'at the top of a domain'}")
                continue
            to = ((site if top else f.parent) / unquote(u.path).lstrip("/" if top else "")).resolve() if u.path else f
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


def approved():
    """the release the site offers: the very file somebody approved, or the build stops (tools/get_release.py), from a folder that stands in for GitHub"""
    bad, version, data = [], "1.1.0-beta1", b"a package" * 99
    sha = hashlib.sha256(data).hexdigest()
    conf = {"release": version, "release_sha256": sha, "repo_public": True}
    bad += ["it names one that nobody named"] * (get_release.named({"release": "", "release_sha256": "", "repo_public": False}) is not None)
    bad += ["a whole answer is not taken"] * (get_release.named(conf) != (version, sha))
    with tempfile.TemporaryDirectory() as t:
        t = Path(t)
        there = t / "repo/releases/download" / f"v{version}" / f"zoomies-{version}.fwsc"
        there.parent.mkdir(parents=True)
        there.write_bytes(data)
        repo = (t / "repo").as_uri()

        def refused(what, fn, *a):
            try:
                fn(*a)
                bad.append(f"{what}: taken")
            except SystemExit:
                pass
        refused("a version without its checksum", get_release.named, {**conf, "release_sha256": ""})
        refused("a checksum without its version", get_release.named, {**conf, "release": ""})
        refused("a version with something else in it", get_release.named, {**conf, "release": "1.1/../x"})
        refused("a release of a closed repository", get_release.named, {**conf, "repo_public": False})
        refused("one that was not fetched", get_release.kept, version, sha, t / "kept")
        bad += ["the approved one is not taken"] * (get_release.get(version, sha, repo, t / "kept").read_bytes() != data)
        get_release.kept(version, sha, t / "kept")
        (t / "kept" / there.name).write_bytes(data + b"!")
        refused("one that was changed after it was fetched", get_release.kept, version, sha, t / "kept")
        bad += ["a changed one is not fetched again"] * (get_release.get(version, sha, repo, t / "kept").read_bytes() != data)
        there.write_bytes(data[:-1])
        refused("another file under its name", get_release.get, version, sha, repo, t / "new")
        bad += ["another file is kept"] * (t / "new").exists()
    return bad


def png_size(b):
    return struct.unpack(">II", b[16:24]) if b[:8] == b"\x89PNG\r\n\x1a\n" else None


def found(site, home):
    """what a search engine and a shared link are told: one address for each page, words of its own, and nothing that isn't so"""
    bad, seen = [], {"title": {}, "description": {}}
    pages = {f.parent.relative_to(site).as_posix().replace(".", "", 1): f.read_text(encoding="utf-8") for f in site.rglob("index.html")
             if f.relative_to(site).parts[0] not in ("emu", "installer")}
    want = {home + (p + "/" if p else "") for p in pages}
    for p, s in pages.items():
        here, head = home + (p + "/" if p else ""), s[:s.index("</head>")]
        meta = {k: html.unescape(v) for k, v in re.findall(r'<meta (?:name|property)="([^"]+)" content="([^"]*)"', head)}
        told = {"title": html.unescape(re.search(r"<title>(.*?)</title>", head)[1]), "description": meta.get("description", "")}
        for k, v in told.items():
            if v in seen[k]:
                bad.append(f"/{p}: the same {k} as /{seen[k][v]}")
            seen[k][v] = p
        bad += [f"/{p}: {why}" for why, wrong in (
            ("a title that is missing, or too long to be read whole", not 15 <= len(told["title"]) <= 75), ("a description too short or too long", not 60 <= len(told["description"]) <= 200),
            ("not one canonical address, its own", re.findall(r'rel="canonical" href="([^"]+)"', head) != [here]), ("another address in og:url", meta.get("og:url") != here),
            ("its card isn't where it says", not meta.get("og:image", "").startswith(home) or not (site / meta["og:image"][len(home):]).is_file()),
            ("kept out of search", "robots" in meta), ("no name of the thing in its title", "Zoomies" not in told["title"])) if wrong]
        if "og:image" in meta and png_size((site / meta["og:image"][len(home):]).read_bytes()) != (int(meta["og:image:width"]), int(meta["og:image:height"])):
            bad.append(f"/{p}: its card isn't the size it says")
        data = [json.loads(x) for x in re.findall(r'<script type="application/ld\+json">(.*?)</script>', s)]
        if data != ([] if p else [{"@context": "https://schema.org", "@type": "WebSite", "name": "Zoomies", "url": home}]):
            bad.append(f"/{p}: structured data that isn't just the site's name: ratings, offers and people need something true behind them first")
    listed = [x.text for x in ElementTree.parse(site / "sitemap.xml").getroot().iter("{http://www.sitemaps.org/schemas/sitemap/0.9}loc")]
    bad += ["the sitemap isn't exactly the pages"] * (sorted(listed) != sorted(want))
    robots = (site / "robots.txt").read_text()
    bad += ["robots.txt doesn't name the sitemap, or closes something: a page behind it can't say noindex"] * (f"Sitemap: {home}sitemap.xml" not in robots or "Disallow" in robots)
    lost = (site / "404.html").read_text()
    bad += ["404.html wants to be found"] * ('name="robots" content="noindex"' not in lost or "canonical" in lost)
    bad += ["the instrument on its own wants to be found"] * ('name="robots" content="noindex"' not in (site / "emu/index.html").read_text())
    ico = (site / "favicon.ico").read_bytes()
    bad += ["an icon that isn't one"] * (ico[:4] != b"\0\0\1\0" or png_size(ico[22:]) != (32, 32) or png_size((site / "icon-120.png").read_bytes()) != (120, 120)
                                         or png_size((site / "apple-touch-icon.png").read_bytes()) != (180, 180))
    return bad


def main():
    known = ("https://www.m-vave.com/download", "https://github.com/hugelton/felucca-bsp/tree/main/tools")
    conf, fw = (tomllib.loads((ROOT / f).read_text()) for f in ("site/site.toml", "app/fm1.toml"))
    ours = (fw["repo"],) if conf["repo_public"] else ()       # (once anyone can open it, it's where the source and the feedback are)
    dead, away, said = look_over(SITE, known + ours + ((HOME,) if HOME else ()))
    check("every link goes somewhere, from any folder", dead)
    check("no page sends anyone somewhere we did not mean to", away)
    check("words, headings and places in order", said)
    text = "\n".join(f.read_text(encoding="utf-8") for f in SITE.rglob("*") if f.suffix in (".html", ".css", ".js") and "emu" not in f.parts)
    check("no page of ours names this computer or an address nobody chose", re.findall(r"localhost|127\.0\.0\.1|nicholas-mercer|github\.io", text.replace(ours[0].removeprefix("https://"), "") if ours else text))
    told = re.findall(r"<(?:link|meta)[^>]*" + re.escape(HOME) + r"[^>]*>", text) if HOME else []
    check("our own address is only told to other sites: no link, script or picture of a page depends on it",
          [] if not HOME or (told and len(told) + text.count(f'"@type": "WebSite", "name": "Zoomies", "url": "{HOME}"') == text.count(HOME)
                              and all('rel="canonical"' in x or 'property="og:' in x for x in told)) else ["it does"])
    check("search and shared links: a title, description and address for each page, the sitemap, the card and the icons", found(SITE, HOME) if HOME else [])
    heavy = [f"{f.relative_to(SITE)}: {f.stat().st_size // 1000} KB" for f in SITE.rglob("*.png") if f.stat().st_size > 16000]
    heavy += [f"{f.parent.name or 'front'}: {f.stat().st_size // 1000} KB, {n} drawn pieces" for f in SITE.rglob("index.html") if "emu" not in f.parts
              for n in [f.read_text().count("<path")] if n > 600 or f.stat().st_size > 100000]
    check("no picture as the simulator leaves it (173 KB each), and no drawing in thousands of pieces", heavy)
    install = (SITE / "install/index.html").read_text()
    top = install[install.index("<h1"):install.index("<h2")]
    named = get_release.named(conf)
    if named:
        page = (SITE / "installer/index.html").read_text() if (SITE / "installer/index.html").is_file() else ""
        pkg = re.search(r'"pkg": "\.\./(firmware/[^"]+)"', page)
        check(f"the installer is up, with the release that was approved ({named[0]}) and no other",
              [] if pkg and hashlib.sha256((SITE / pkg[1]).read_bytes()).hexdigest() == named[1] and 'href="../installer/"' in install and named[0] in install
              and "nothing to install yet" not in install else ["it is not"])
    else:
        check("no installer without a package: nothing leads to one, and the page opens by saying so, with something to do instead",
              [x for x in ("installer", "firmware") if (SITE / x).exists()] + [x for x in ("installer/", "firmware/") if f'href="../{x}' in text]
              + [f"it does not say: {x}" for x in ("still testing it", "nothing to install yet", 'href="../play/"') if x not in re.sub(r"</?span[^>]*>", "", top).replace("&#x27;", "'")])
    check("only the release that was approved can be offered: not half named, not changed, not another file, not from a closed repository", approved())
    odd = []
    for f in (f for f in SITE.rglob("index.html") if not {"emu", "installer"} & set(f.parts)):       # (those two are fm1-base's own pages)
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
    who = [fw["author"].encode(), fw["repo"].split("/")[3].encode()]
    check("no file says who made it, while the source is closed", [] if conf["repo_public"] or conf["source_archive"] else
          [str(f.relative_to(SITE)) for f in SITE.rglob("*") if f.is_file() and any(w.lower() in f.read_bytes().lower() for w in who)])
    vercel = json.loads((ROOT / "vercel.json").read_text())
    check("the host's settings: folders end in a slash, words can be read from anywhere, and nothing stands in for a missing file",
          [] if vercel["trailingSlash"] is True and vercel["outputDirectory"] == "app/build/site" and not {"rewrites", "routes"} & set(vercel)
          and [h["source"] for h in vercel["headers"] if any(x["key"] == "Access-Control-Allow-Origin" for x in h["headers"])] == ["/words/(.*)"] else ["not as it should be"])
    hidden = [h["source"] for h in vercel["headers"] if {"key": "X-Robots-Tag", "value": "noindex"} in h["headers"] and "has" not in h]
    aside = [h for h in vercel["headers"] if "has" in h]
    check("the host keeps only the parts and the *.vercel.app copies out of search, and caches nothing for good",
          [p for p in ("/", "/play/", "/creations/", "/guide/", "/install/", "/about/", "/img/card.png", "/favicon.ico", "/robots.txt", "/sitemap.xml") if any(re.fullmatch(x, p) for x in hidden)]
          + [p for p in ("/emu/", "/words/0c305c9e45.json", "/licences/zoomies.txt", "/examples/calm.zoomies") if not any(re.fullmatch(x, p) for x in hidden)]
          + [h["source"] for h in aside if not all(x["type"] == "host" and x["value"].endswith(r"\.vercel\.app") for x in h["has"])]
          + [h["source"] for h in vercel["headers"] for x in h["headers"] if x["key"] == "Cache-Control"])
    check("licences for what is in it", [x for x in ("licences/SOURCES.txt", "licences/espeak-ng.txt", "licences/zoomies.txt", "licences/fm1-base.txt", "fonts/OFL.txt", "fonts/zoomies-pixel.woff2", "emu/reader/espeak/LICENSE")
                                         if not (SITE / x).is_file()])

    with tempfile.TemporaryDirectory() as t:
        t = Path(t).resolve()
        fake_package(t / "z.fwsc")
        raw = bytearray((t / "z.fwsc").read_bytes())     # what a push makes: the same with a development identity
        who = fw["id_prefix"] + "00"
        for i in range(20):
            raw[i * 0x30 + 0x2F] = ord(who[i]) + i + 1 & 0xFF if i < len(who) else 0x7D
        (t / "dev.fwsc").write_bytes(raw)
        r = subprocess.run([sys.executable, str(ROOT / "site/build.py"), "--out", str(t / "d"), "--package", str(t / "dev.fwsc"), "--version", "1.0"], capture_output=True, text=True)
        check("a development package is turned away before anything is built, with the tool that takes it", [] if r.returncode and "fm1_install.py" in r.stderr and not (t / "d").exists() else [r.stderr])
        r = subprocess.run([sys.executable, str(ROOT / "site/build.py"), "--out", str(t / "s"), "--base-url", "https://example.org/zoo/",
                            "--package", str(t / "z.fwsc"), "--version", "1.0-beta1", "--repo-public"], capture_output=True, text=True)
        check("with an address and a package, it builds", r.returncode and r.stderr)
        if not r.returncode:
            home, inst = (t / "s/play/index.html").read_text(), (t / "s/install/index.html").read_text()
            check("the address is in it", [] if '<link rel="canonical" href="https://example.org/zoo/play/">' in home else ["not there"])
            page = (t / "s/installer/index.html").read_text()
            pkg = re.search(r'"pkg": "\.\./(firmware/[^"]+)"', page)
            check("the install page leads to the installer, and that to the package",
                  [] if "../installer/" in inst and "nothing to install yet" not in inst and pkg and (t / "s" / pkg[1]).is_file()
                  and "This is a beta" in inst and f'{fw["repo"]}/releases/tag/v1.0-beta1"' in inst and f'{fw["repo"]}/tree/v1.0-beta1' in (t / "s/licences/SOURCES.txt").read_text() else ["it does not"])
            dead, away, said = look_over(t / "s", known + (fw["repo"], "https://example.org/zoo/"))
            check("and its links are good too", dead + away + said)
        r = subprocess.run([sys.executable, str(ROOT / "site/build.py"), "--out", str(t / "p"), "--repo-public"], capture_output=True, text=True)
        if r.returncode:
            check("with a public repository, it builds", [r.stderr])
        else:
            dead, away, said = look_over(t / "p", known + (HOME,))
            files = [u[len(fw["repo"]):].partition("/blob/main/")[2].partition("#")[0] for u in away if "/blob/main/" in u]
            check("the day the repository opens: source, feedback and nothing else lead there, and every file they name is in it",
                  dead + said + [u for u in away if not (u + "/").startswith(fw["repo"] + "/")] + [x for x in files if not (ROOT / x).is_file()]
                  + [x for x in ("", "/issues/new/choose") if fw["repo"] + x not in away] + ["not public yet"] * ("Source: not public yet" in (t / "p/licences/SOURCES.txt").read_text()))
    print(f"the website: {fails} FAILED" if fails else "the website: every door opens")
    return fails != 0


if __name__ == "__main__":
    sys.exit(main())
