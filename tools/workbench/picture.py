# SPDX-License-Identifier: GPL-3.0-only
"""What is known, put together from the lines a Watch writes (fm1_session.py LINES). The same for a live FM-1, a recording under way, and an old session."""
import collections

from . import S, metrics

KEEP, FEED = 720, 200                    # readings (an hour at five seconds), and lines of news


class Picture:
    def __init__(self, every=5.0):
        self.every, self.about, self.sample, self.before, self.now = every, None, None, None, None
        self.load = collections.deque(maxlen=KEEP)       # (s, percent), or (s, None) where nothing was heard
        self.feed = collections.deque(maxlen=FEED)       # (t, s, words, loud)
        self.first, self.gained, self.been, self.seen = {}, {}, {}, set()
        self.readings = self.missing = self.gaps = self.restarts = self.marks = self.stretches = 0
        self.began = self.last_s = None
        self.names, self.by = {}, {}

    # ---- what the lines say
    def hear(self, line):
        self.began = line["s"] if self.began is None else self.began
        self.last_s = max(line["s"], self.last_s or 0)
        getattr(self, "on_" + line["kind"].replace(" ", "_"), lambda line: None)(line)

    def news(self, line, words, loud=False):
        self.feed.append((line["t"], line["s"], words, loud))

    def on_device(self, line):
        self.about, self.before, self.now = {"device": line["device"], "params": line["params"]}, None, None
        self.names = {str(p["id"]): p for p in line["params"]}
        self.by = {(p["group"], p["name"]): str(p["id"]) for p in line["params"]}
        self.sample = None
        d = line["device"]
        self.news(line, f"{d['name']} {d['app_version']} ({d['identity']}), {len(line['params'])} numbers")

    def on_sample(self, line):
        self.readings += 1
        a = self.before
        if a:
            long = line["s"] - a["s"]
            self.missing += max(round(long / self.every) - 1, 0)
            for i, v in line["v"].items():
                p, was = self.names.get(i), a["v"].get(i)
                if p and was is not None and S.counts_up(p) and v > was:
                    self.gained[i] = self.gained.get(i, 0) + v - was
                    if p["group"] != S.HIGHEST:
                        self.news(line, f"{p['group']}, {p['name']}: {was} -> {v}", loud=True)
            if line.get("world") is not None and line.get("world") == a.get("world") and long <= 3 * self.every + 2:
                self.been[line["world"]] = self.been.get(line["world"], 0) + long
        else:
            self.stretches += 1
        for i, v in line["v"].items():
            self.first.setdefault(i, v)
        if line.get("world") is not None:
            self.seen.add(line["world"])
        self.before = self.sample = line
        at = self.by.get(("The FM-1", "Load now"))
        if at in line["v"]:
            self.load.append((line["s"], line["v"][at]))

    def on_now(self, line):
        n, was, self.now = line["now"], self.now, line["now"]
        if not was or n["world"] != was["world"]:
            self.news(line, f"place: {n['name']}, {n['bpm']:g} bpm, {n['key']} {n['mood']}")
        elif n["knobs"] != was["knobs"]:
            self.news(line, "knobs moved")
        elif n["seed"] != was["seed"]:
            self.news(line, "another tune")

    def cut(self, line):
        self.before = None               # (nobody knows what the counters did meanwhile)
        self.load.append((line["s"], None))

    def on_gap(self, line):
        self.gaps += 1
        self.cut(line)
        self.news(line, f"nothing from here on: {line['why']}", loud=True)

    def on_back(self, line):
        self.cut(line)
        self.news(line, "answers again")

    def on_restart(self, line):
        self.restarts += 1
        self.cut(line)
        self.news(line, "its counters started over: it restarted, or was switched off and on", loud=True)

    def on_mark(self, line):
        self.marks += 1
        self.news(line, f"your mark: {line['mark']}" + (f", {line['text']}" if line["text"] else ""))

    def on_note(self, line):
        self.news(line, f"your note: {line['text']}")

    def on_copy(self, line):
        self.news(line, f"copy of the tune: {line['file']}")

    def on_no_world(self, line):
        self.news(line, f"where it is can't be read: {line['why']}")

    def on_crash_report(self, line):
        gap = S.longest_hold(line["lines"])
        self.news(line, "its own log: " + (f"{len(line['lines'])} lines" + (f", interrupts off for {gap / 1000:.1f} ms at most since it was last asked" if gap is not None else "") if line["lines"] else "no answer"))

    def on_route(self, line):
        self.news(line, S.in_other_words(line), loud=bool(set(line.get("counts") or ()) and any(line["counts"].get(k) for k in ("lost", "too_late", "undelivered"))))

    def on_take(self, line):
        self.news(line, S.in_other_words(line))

    def on_end(self, line):
        self.news(line, f"the end: {line['how']}")

    # ---- what can be asked of it
    def value(self, group, name):
        """the last reading's, or None: this build hasn't got it, or nothing was read yet"""
        i = self.by.get((group, name))
        return self.sample["v"].get(i) if self.sample and i else None

    def said(self, group, name):
        i = self.by.get((group, name))
        return ("not in this build" if self.about else "nothing read") if i is None else metrics.shown(self.names[i], self.value(group, name))

    def visited(self, k):
        """was anybody in the k-th place? Its own counters tell of a visit before we looked, too"""
        name = S.vibe_names(self.about)[k]
        return k in self.seen or bool(self.value(S.HIGHEST, name)) or bool(self.value(S.LATE, name))

    def shown(self, p):
        """a number's last value, in words. A 0 of a place nobody went to is no reading of it"""
        names = S.vibe_names(self.about)
        if self.sample and p["group"] in (S.HIGHEST, S.LATE) and p["name"] in names and not self.visited(names.index(p["name"])):
            return "not observed"
        return metrics.shown(p, self.sample["v"].get(str(p["id"])) if self.sample else None)

    def is_zoomies(self):
        return bool(self.about) and self.about["device"]["name"].upper().startswith("ZOOMIES")

    def is_measuring(self):
        return bool(self.about) and any(p["id"] >= 100 for p in self.about["params"])

    def places(self):
        """[(name, here now, seconds seen on or None, highest, late, late since we look)]. None: nobody saw it, which is not 0 and no pass"""
        out = []
        for k, name in enumerate(S.vibe_names(self.about) if self.about else []):
            high, late = self.value(S.HIGHEST, name), self.value(S.LATE, name)
            visited = self.visited(k)
            here = bool(self.sample) and self.sample.get("world") == k
            out.append((name, here, self.been.get(k, 0) if k in self.seen else None, high if visited else None, late if visited else None, self.gained.get(self.by.get((S.LATE, name)), 0) if k in self.seen else None))
        return out

    def late_since(self):
        """late blocks counted while somebody looked, all places"""
        return sum(n for i, n in self.gained.items() if self.names.get(i, {}).get("group") == S.LATE)


def commit_of(about, release):
    """[(who says so, what)]: which commit this is, and how anybody would know"""
    extras = about["device"].get("extras") or {}
    out = [("the FM-1 says", f"{k} {v}") for k, v in extras.items() if k in ("build", "commit")]
    if release:
        out.append(("worked out, likely", f"release {release['tag']}" + (f", commit {release['commit'][:7]}" if release.get("commit") else "")))
    if not extras.get("commit"):
        out.append(("not known", "it doesn't say" + ("" if release else ", and test builds share a name")))
    return out


def bars(values, width, ascii_only=False):
    """a load history as text, 0 to 100%, oldest left. A gap is a space"""
    marks = "_.-=+*#%" if ascii_only else "▁▂▃▄▅▆▇█"
    return "".join(" " if v is None else marks[max(0, min(int(v * len(marks) / 100), len(marks) - 1))] for v in list(values)[-width:])
