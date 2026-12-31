# SPDX-License-Identifier: GPL-3.0-only
"""The screen. It shows a Picture and hands jobs to the Station; it never touches a link itself. Slow things (files, zips, checks) are done on other threads."""
import os
import subprocess
import sys
import time
from pathlib import Path

from rich.text import Text
from textual import on, work
from textual.app import App, ComposeResult, SystemCommand
from textual.binding import Binding
from textual.containers import Horizontal, ItemGrid, VerticalScroll
from textual.message import Message
from textual.theme import Theme
from textual.widgets import Button, DataTable, Footer, Input, Label, OptionList, Select, Static, Switch, TabbedContent, TabPane
from textual.widgets.option_list import Option

from . import ROOT, S, dialogs, guide, links, metrics, replay, route, tasks
from .picture import Picture, bars, commit_of
from .station import Station

THEME = Theme(name="zoomies", primary="#d9a066", secondary="#7fb7a6", accent="#e8b84a", foreground="#f8f2e8", background="#17100a", surface="#21170e", panel="#332416",
              warning="#e8b84a", error="#ff9d85", success="#93c47d", dark=True)
SAYS = {"off": "NOT CONNECTED", "connecting": "CONNECTING", "on": "CONNECTED", "paused": "PAUSED", "lost": "LOST, LOOKING AGAIN", "gone": "GONE", "unsupported": "NOT A ZOOMIES"}
MODES = {"none": "nothing chosen", "device": "FM-1", "simulator": "SIMULATOR, not an FM-1", "demo": "DEMO, made-up numbers", "recorded": "RECORDED SESSION, not live"}
BAD, WARN, GOOD, QUIET, HOT = "bold #ff9d85", "bold #e8b84a", "#93c47d", "#b09a80", "bold #d9a066"


def clock(s):
    return f"{int(s // 3600)}:{int(s // 60 % 60):02d}:{int(s % 60):02d}" if s >= 3600 else S.minutes(max(s, 0))


class News(Message):
    """from the Station's thread"""
    def __init__(self, kind, what):
        super().__init__()
        self.kind, self.what = kind, what


class Workbench(App):
    TITLE, CSS_PATH = "Zoomies Workbench", "app.tcss"
    HORIZONTAL_BREAKPOINTS = [(0, "-narrow"), (100, "-wide")]
    VERTICAL_BREAKPOINTS = [(0, "-short"), (34, "-tall")]
    BINDINGS = [*(Binding(str(n), f"tab('{x}')", x.title(), show=False) for n, x in enumerate(("overview", "session", "inspector", "checks", "results", "gear"), 1)),      # (the tabs have the numbers on them)
                ("d", "connect", "Connect"), ("p", "pause", "Pause"), Binding("r", "read", "Read now", show=False), Binding("slash", "filter", "Filter", show=False), Binding("escape", "leave_input", "Out of a field", show=False), ("c", "mark('c')", "Click!"), ("w", "mark('w')", "World"), ("k", "mark('k')", "Knobs"), ("s", "mark('s')", "Save"),
                ("x", "stop_sending", "STOP SENDING"), ("n", "note", "Note"), ("left_square_bracket", "step(-1)", "Back"), ("right_square_bracket", "step(1)", "On"), ("question_mark", "help", "Help"), ("q", "quit", "Quit")]

    def __init__(self, begin=None, sessions=None, plain=False, waits=S.WAITS, every=None, tasks_=tasks.TASKS):
        """begin: a Target, a session's folder, or None: it asks"""
        super().__init__()
        self.station = Station(self.news, waits, **({"sessions": sessions} if sessions else {}))
        self.station.every = every or self.station.every
        self.begin, self.plain, self.folders, self.tasks = begin, plain, [self.station.sessions, self.station.sessions / "practice"], tasks_
        self.mode, self.state, self.why, self.epoch, self.target, self.release = "none", "off", "", 0, None, {}
        self.picture, self.heard_at, self.replay, self.playing = Picture(self.station.every), None, None, False
        self.rec = self.rec_at = self.rec_t0 = self.walk = None
        self.starting = self.armed = self.leaving = False
        self.run_, self.missing, self.dirty, self.rows, self.found = None, {}, True, None, []
        self.guides = guide.all_guides()
        self.sending = self.taking = self.took = None    # what goes to another instrument, what goes into a file, the last file. None of it is ever begun by itself
        self.refused, self.gear_says, self.file_says = [], "", ""

    def news(self, kind, **what):        # (on the Station's thread. post_message is the one thing that may be called from there)
        self.post_message(News(kind, what))

    # ------------------------------------------------------------------------------------------------- what it is ---
    def compose(self) -> ComposeResult:
        yield Static(id="top")
        with TabbedContent(id="tabs"):
            with TabPane("1 Overview", id="overview"), VerticalScroll():
                with Horizontal(id="replaybar", classes="row"):
                    yield Button("|<", id="r-first", tooltip="To its first reading")
                    yield Button("Back [", id="r-back")
                    yield Button("Play", id="r-play", tooltip="Ten readings a second. It only moves through the file")
                    yield Button("On ]", id="r-on")
                    yield Button(">|", id="r-last", tooltip="To the end")
                    yield Static("", id="r-where")
                with ItemGrid(id="panels", min_column_width=57, stretch_height=False):
                    yield self.panel("who", "Who it is")
                    yield self.panel("load", "How hard it works")
                    yield self.panel("places", "Places")
                    yield self.panel("feed", "What happened")
            with TabPane("2 Session", id="session"), VerticalScroll():
                with VerticalScroll(id="idle", can_focus=False):
                    yield Label("A recording: the numbers every five seconds, and your notes, in a new folder.", classes="title")
                    yield Input("first-session", placeholder="its name: small letters, numbers and -", id="name", max_length=41)
                    yield Select([(g["title"], g["name"]) for g in self.guides] + [("No steps: just record", "")], value=self.guides[0]["name"], allow_blank=False, id="guide")
                    yield Static("", id="before", markup=False)
                    yield Button("Start recording", id="start", variant="primary")
                with VerticalScroll(id="recording", can_focus=False):
                    yield Static("", id="step", markup=False)
                    with Horizontal(classes="row", id="steprow"):
                        yield Button("Done, next step", id="next", variant="primary")
                        yield Button("Skip this step", id="skip")
                        yield Button("Ask for its log", id="asklog", tooltip="Its last crash, and the longest its interrupts were off. Asking sets that longest gap back to nothing on the FM-1")
                    with Horizontal(classes="row marks"):
                        yield Button("Heard a CLICK (c)", id="mark-c", variant="warning")
                        yield Button("Another WORLD (w)", id="mark-w")
                        yield Button("KNOBS moved (k)", id="mark-k")
                        yield Button("SAVED (s)", id="mark-s")
                    yield Input(placeholder="a note, Enter. It gets the time you press Enter", id="note")
                    with Horizontal(classes="row"):
                        yield Button("MIDI or clock", id="mark-m")
                        yield Button("Cable", id="mark-x")
                        yield Button("Keep a copy of the tune", id="copy", tooltip="Reads what is playing into the session's folder. It isn't shared unless you choose it")
                    with Horizontal(classes="row"):
                        yield Button("Pause asking (p)", id="pause", tooltip="The FM-1 plays on. Only the questions stop")
                        yield Button("Stop recording", id="stop", variant="error")
                    yield Static("", id="live")
            with TabPane("3 Inspector", id="inspector"), VerticalScroll():
                yield Input(placeholder="filter ( / ): a name, a group, a number", id="filter")
                yield DataTable(id="numbers", cursor_type="row", zebra_stripes=True)
                yield Static("", id="detail", markup=False)
                with Horizontal(classes="row"):
                    yield Switch(id="control", tooltip="Allows changes, to this connection only")
                    yield Label("Control mode: off", id="controlsays")
                    yield Button("Change this number ...", id="change", disabled=True)
                yield Static("", id="outcome", markup=False)
                with Horizontal(classes="row"):
                    yield Switch(id="hear", tooltip="Shows notes and knobs that come in on the same port. It sends none on")
                    yield Label("Listen to ordinary MIDI")
                yield self.panel("traffic", "Asked and answered")
            with TabPane("4 Checks", id="checks"), VerticalScroll():
                yield OptionList(*[Option(Text(t.title), id=t.name) for t in self.tasks], id="tasks")
                yield Static("", id="task", markup=False)
                with Horizontal(classes="row"):
                    yield Button("Start", id="t-start", variant="primary")
                    yield Button("Cancel", id="t-cancel", variant="error", disabled=True)
                    yield Button("Open the report", id="t-report", disabled=True)
                    yield Button("Show its log", id="t-log", disabled=True)
                yield Static("", id="t-state")
                yield self.panel("tail", "What it says")
            with TabPane("5 Results", id="results"), VerticalScroll():
                yield DataTable(id="sessions", cursor_type="row", zebra_stripes=True)
                yield Static("", id="chosen", markup=False)
                with Horizontal(classes="row"):
                    yield Button("Read the summary", id="s-summary", variant="primary")
                    yield Button("Look through it", id="s-replay")
                    yield Button("Zip to share", id="s-bundle")
                    yield Button("Show the folder", id="s-reveal")
                yield Input(placeholder="sessions somewhere else? The folder they are in, Enter", id="elsewhere")
            with TabPane("6 Other gear", id="gear"), VerticalScroll():
                yield Static("", id="g-state", markup=False)
                with Horizontal(classes="row pick"):
                    yield Label("Whose notes")
                    yield Select([(f"{ch}  {who}: {usually}", ch) for ch, who, usually, _ in route.CAST], prompt="choose a pet", id="g-who")
                with Horizontal(classes="row pick"):
                    yield Label("To")
                    yield Select([], prompt="choose the other instrument", id="g-to")
                with Horizontal(classes="row"):
                    yield Switch(id="g-clock", tooltip="Only if the other one should keep time with Zoomies, for an arpeggio, say")
                    yield Label("The clock too, with Start and Stop")
                with Horizontal(classes="row", id="g-go"):
                    yield Button("Start sending", id="g-start", variant="primary")
                    yield Button("STOP SENDING (x)", id="g-stop", variant="error")
                    yield Button("Look for ports again", id="g-look")
                    yield Button("All notes off there ...", id="g-silence", tooltip="If a note hangs on the other instrument. It asks first")
                yield Static("", id="g-ports", markup=False)
                yield self.panel("g-count", "Handed on")
                with Horizontal(classes="row", id="g-file"):
                    yield Button("Write the notes to a MIDI file", id="g-take")
                    yield Button("Show the file", id="g-show", disabled=True)
                    yield Static("", id="g-took", markup=False)
        yield Footer(show_command_palette=False)

    @staticmethod
    def panel(name, title):
        w = Static("", id=name, classes="panel", markup=False)
        w.border_title = title
        return w

    def on_mount(self):
        self.register_theme(THEME)
        self.theme = "zoomies"
        self.set_class(self.plain, "-ascii")
        self.query_one("#numbers", DataTable).add_columns(*[(x, x) for x in ("no.", "group", "name", "value", "range", "may be")])
        self.query_one("#sessions", DataTable).add_columns("began", "name", "from", "readings", "minutes", "ended")
        self.station.start()
        self.set_interval(0.5, self.tick)
        self.set_interval(0.1, self.play_on)
        self.show_guide()
        self.list_sessions()
        if isinstance(self.begin, links.Target):
            self.go(self.begin)
        elif self.begin:
            self.open_session(self.begin)
        else:
            self.action_connect()
        self.tick()

    def get_system_commands(self, screen):
        yield from super().get_system_commands(screen)
        yield SystemCommand("Connect", "An FM-1, the simulator, the demo or an old session", self.action_connect)
        yield SystemCommand("Disconnect", "Lets go of the port. A recording is ended first", self.action_disconnect)
        for s in (2, 5, 10, 30):
            yield SystemCommand(f"Read every {s} seconds", "Expert: five is what the recorder does. What asking costs an FM-1 was never measured", lambda s=s: self.set_every(s), discover=False)
        if self.mode == "simulator" and self.state == "on":
            yield SystemCommand("Simulator: turn PRESETS", "The simulator's own knob, one place on", lambda: self.station.do("hands", "next place"))
            yield SystemCommand("Simulator: play four notes", "On the simulator's own keys", lambda: self.station.do("hands", "play"))

    # ------------------------------------------------------------------------------------------------------- news ---
    def on_news(self, m):
        if not self.screen_stack:        # (it is closing, and there is nothing to show it on)
            return
        getattr(self, "news_" + m.kind)(**m.what)
        self.dirty = True
        if m.kind not in ("seen", "kept"):
            self.refresh_bindings()
            self.tick()                  # (what it is, and whether it's recording, shows at once)

    def news_ports(self, ports, error):
        if isinstance(self.screen, dialogs.Connect):
            self.screen.ports(ports, error)

    def news_state(self, state, why, epoch, target):
        if self.mode == "recorded":
            return
        if state == "connecting" or target is not self.target:
            self.picture, self.heard_at, self.release = Picture(self.station.every), None, {}
        if state != self.state and state in ("lost", "gone", "unsupported"):
            self.notify(why, title=SAYS[state], severity="error", timeout=10, markup=False)
        elif why and state == "on":
            self.notify(why, severity="warning", markup=False)
        self.state, self.why, self.epoch, self.target = state, why, epoch, target
        if state == "on":
            self.station.do("outs")      # (which ports are the FM-1's own is known now. Names only)
        if state != "on" or epoch != getattr(self, "armed_at", epoch):
            self.disarm()
        self.rows = None

    def news_release(self, release):
        self.release = release

    def news_seen(self, line):
        if self.mode == "recorded":
            return
        self.picture.hear(line)
        if line["kind"] == "sample":
            self.heard_at = time.monotonic()
        elif line["kind"] == "device":
            self.rows = None

    def news_kept(self, line):
        if self.rec:
            self.rec.hear(line)

    def news_recording(self, at):
        self.starting, self.rec, self.rec_at, self.rec_t0 = False, Picture(self.station.every), at, time.monotonic()
        g = next((g for g in self.guides if g["name"] == self.query_one("#guide", Select).value), None)
        self.walk = guide.Walk(g, lambda text: self.station.do("write", "note", S.now(), {"text": text}), time.monotonic) if g else None
        self.station.last_words = self.walk.last_words if self.walk else list
        if self.query_one("#tabs", TabbedContent).active == "session":           # (never into the note by itself: c, w, k and s are keys)
            self.action_tab("session")

    def news_recorded(self, at, how, error):
        self.starting = False
        if not at:
            self.notify(error, title="Not recording", severity="error", markup=False)
            return
        rec, walk = self.rec, self.walk
        self.rec = self.rec_at = self.walk = None
        self.station.last_words = list
        self.list_sessions()
        if not self.leaving:
            self.push_screen(dialogs.Ended(at, how, error, walk.left() if walk else [], rec or Picture()), lambda what: self.after(what, at))

    def news_outs(self, outs, error):
        box = self.screen_stack[0].query_one("#g-to", Select)
        was, can = box.value, [o for o in outs if not o["why_not"]]
        box.set_options([(Text(links.printable(o["name"]) + ("  (goes round inside this computer?)" if o["careful"] else "")), o["name"]) for o in can])
        if was in [o["name"] for o in can]:              # (gone means nothing is chosen, not the next best)
            box.value = was
        self.refused = [f"Not offered: {links.printable(o['name'])}: {o['why_not']}" for o in outs if o["why_not"]] + ([f"No ports: {error}"] if error else [] if can else ["No other instrument is there. Is it on, and on USB?"])

    def news_route(self, on, to, channel, clock, words, counts, loud):
        self.sending = {"to": to, "channel": channel, "clock": clock} if on else None
        self.gear_says = "" if on else f"{words[:1].upper()}{words[1:]}."
        if not on:
            self.last_counts = counts
            self.station.do("outs")
            if not self.leaving:
                self.notify(self.gear_says, title="Not sending any more" if counts else "Not sending", severity="warning" if loud else "information", timeout=10, markup=False)

    def news_take(self, on, at, words, counts, error):
        self.taken_at = time.monotonic()
        self.taking, self.file_says = at if on else None, "" if on else f"{words[:1].upper()}{words[1:]}."
        if not on:
            self.took = at or self.took
            if not self.leaving:
                self.notify(self.file_says + (f"\n{at}" if at else ""), title="The MIDI file", severity="error" if error else "information", timeout=10, markup=False)

    def news_said(self, text, bad):
        self.notify(text, severity="error" if bad else "information", markup=False)

    def news_armed(self, on):
        self.armed, self.armed_at = on, self.epoch
        self.query_one("#control", Switch).value = on

    def news_write(self, outcome, why, id, old, new, now):
        p = self.picture.names.get(str(id), {"name": id})
        word = {"done": "DONE", "rejected": "THE FM-1 SAID NO", "refused": "NOT SENT", "unknown": "NOT KNOWN whether it was taken"}[outcome]
        self.query_one("#outcome", Static).update(f"{p['name']}, {old} to {new}: {word}. {why[:1].upper()}{why[1:]}.")
        self.notify(f"{p['name']}: {why}", title=word, severity="information" if outcome == "done" else "warning" if outcome == "refused" else "error", timeout=10, markup=False)

    # ---------------------------------------------------------------------------------------------- what is drawn ---
    def tick(self):
        """twice a second: what is on the screen, from what is known. How often the FM-1 is asked has nothing to do with it"""
        if not self.is_running or self.leaving:
            return
        root = self.screen_stack[0]
        root.query_one("#top", Static).update(self.top())
        tab = root.query_one("#tabs", TabbedContent).active
        if self.dirty or tab in ("session", "inspector", "checks", "gear"):
            self.dirty = False
            getattr(self, "draw_" + (tab or "overview"))(root)

    def age(self):
        return None if self.heard_at is None else time.monotonic() - self.heard_at

    def stale(self):
        a = self.age()
        return a is not None and a > 2 * self.station.every + 2

    def top(self):
        out, target = Text(no_wrap=True, overflow="ellipsis"), links.printable(self.target.name) if self.target else ""
        out.append(" ZOOMIES WORKBENCH ", "bold #17100a on #d9a066")
        out.append(f"  {MODES[self.mode]}", HOT if self.mode == "device" else WARN)
        if self.mode == "recorded":
            out.append(f"  {self.replay.at.name}")
            t, s = self.replay.when()
            out.append(f"\n At {t[11:19]}, {clock(s)} into it. Nothing is connected", QUIET)
            return out
        if self.mode == "device":
            out.append(f"  {target}")
        out.append("\n ")
        out.append(SAYS[self.state], GOOD if self.state == "on" else QUIET if self.state == "off" else WARN if self.state in ("connecting", "paused") else BAD)
        a = self.age()
        if self.state != "off":
            out.append("  |  ")
            out.append("nothing read yet" if a is None else f"STALE: last reading {clock(a)} ago" if self.stale() else f"read {a:.0f} s ago", BAD if a is not None and self.stale() else QUIET)
        out.append("  |  ")
        if self.rec:
            out.append("(REC)" if self.plain else "● REC", BAD)
            out.append(f" {clock(time.monotonic() - self.rec_t0)} {self.rec_at.name}")
        else:
            out.append("not recording", QUIET)
        if self.sending:
            out.append(f"  |  SENDING {self.sending['channel']} -> {links.printable(self.sending['to'])}", BAD)
        if self.taking:
            out.append("  |  NOTES TO A FILE", WARN)
        if self.armed:
            out.append("  |  CONTROL MODE", BAD)
        if self.run_ and self.run_.running():
            out.append(f"  |  check running {clock(self.run_.seconds())}", WARN)
        return out

    def draw_overview(self, root):
        p, out = self.picture, Text()
        root.query_one("#replaybar").display = self.mode == "recorded"
        if self.mode == "recorded":
            r = self.replay
            root.query_one("#r-where", Static).update(Text(f"reading {r.n + 1} of {len(r.stops)}" + (f". {r.bad} lines couldn't be read" if r.bad else "")))
        if p.about:
            d = p.about["device"]
            row(out, "It says", f"{d['name']} {d['app_version']}")
            row(out, "Identity", d["identity"])
            row(out, "Build", "not Zoomies: only its numbers are shown, in the Inspector" if not p.is_zoomies() else "a measuring one" if p.is_measuring() else "an ordinary one, not a measuring one")
            for who, what in commit_of(p.about, self.release if self.mode != "recorded" else self.replay.given.get("worked_out") or {}):
                row(out, "Commit", f"{what} ({who})")
            row(out, "Can do", f"{len(p.about['params'])} numbers, {sum(map(metrics.writable, p.about['params']))} that can be changed; {d['files']} files")
        else:
            out.append({"off": "Nothing is connected. Press d.", "connecting": "Asking who it is ...", "unsupported": self.why, "gone": self.why}.get(self.state, "Nothing read yet."))
        root.query_one("#who", Static).update(out)

        out = Text()
        for name in ("Load now", "Notes at once", "Times a note had to go", "Cores"):
            how, over, _ = metrics.KNOWN[("The FM-1", name)]
            row(out, name, p.said("The FM-1", name), f"{how} {over}", 23)
        if p.value("The FM-1", "Cores") == 1:
            row(out, "Second core off", p.said("The FM-1", "Second core off because"), "", 23)
        if p.is_zoomies() and p.sample:
            boxes = p.value("The FM-1", "Saved boxes")
            says = "it doesn't say. One it can't read, it calls empty" if boxes is None else p.said("The FM-1", "Saved boxes") + (f" ({p.said('The FM-1', 'Boxes that can\'t be read')} of 16)" if boxes == 2 else "")
            row(out, "Saved boxes", says, "", 23, bad=(boxes or 0) > 1)
        if p.sample:
            out.append(("Load, 0 to 100%, a mark a reading:\n"), QUIET)
            out.append(bars([v for _, v in p.load], 44, self.plain) + "\n", HOT)
        if p.began is not None:
            out.append(f"Watched for {clock(p.last_s - p.began)}, {p.readings} readings, one every {p.every:g} s", QUIET)
        root.query_one("#load", Static).update(out)

        out = Text()
        if p.now:
            n = p.now
            out.append(f"Now: {n['name']}, {n['bpm']:g} bpm, {n['key']} {n['mood']}" + (", caught" if n["caught"] else "") + "\n", HOT)
        out.append(f"{'':21}{'seen':>7}{'highest':>8}{'late':>6}{'new late':>9}\n", QUIET)
        for name, here, on_, high, late, new in p.places():
            out.append(("> " if here else "  ") + f"{name:19.19}", HOT if here else "")
            out.append(f"{'-' if on_ is None else clock(on_):>7}{'-' if high is None else f'{high}%':>8}{'-' if late is None else late:>6}{'-' if new is None else f'+{new}':>9}\n", BAD if new else "")
        out.append("Highest load and late blocks: since it was switched on. New: while watched.\n- is not observed. It is not 0, and no pass.", QUIET)
        root.query_one("#places", Static).update(out)

        out = Text()
        for t, s, words, loud in list(p.feed)[-12:][::-1]:
            out.append(f"{t[11:19]} ", QUIET)
            out.append(words + "\n", WARN if loud else "")
        root.query_one("#feed", Static).update(out or Text("Nothing yet."))

    def draw_session(self, root):
        on_, rec = bool(self.rec), self.rec
        root.query_one("#idle").display, root.query_one("#recording").display = not on_, on_
        if not on_:
            why = self.cannot_record()
            b = root.query_one("#start", Button)
            b.disabled, b.label = bool(why) or self.starting, "Starting ..." if self.starting else f"Start recording: {why}" if why else "Start recording"
            return
        w = self.walk
        root.query_one("#steprow").display = bool(w and not w.over)
        if w and not w.over:
            step, n = w.step, len(w.guide["step"])
            more = w.guide["step"][w.at + 1]["title"] if w.at + 1 < n else "the end"
            root.query_one("#step", Static).update(f"STEP {w.at + 1} OF {n}: {step['title']}   {clock(w.seconds())}" + (f" of about {clock(step['minutes'] * 60)}" if step["minutes"] else "") + f"\n{step['do']}"
                + (f"\nWhen you've done it, press {step['mark']}." if "mark" in step else "") + f"\nThen: {more}")
            root.query_one("#asklog").display = step.get("ask") == "log"
        else:
            root.query_one("#step", Static).update("Every step is behind you. Stop when you like." if w else "Recording. Mark what you do and what you hear.")
        root.query_one("#pause", Button).label = "Go on asking (p)" if self.state == "paused" else "Pause asking (p)"
        root.query_one("#pause").disabled = self.state not in ("on", "paused")
        out = Text()
        row(out, "Folder", str(self.rec_at))
        row(out, "So far", f"{rec.readings} readings, about {rec.missing} missing, {rec.gaps} gaps, {rec.restarts} restarts, {rec.marks} marks")
        gained = [f"{rec.names[i]['group']}, {rec.names[i]['name']} +{n}" for i, n in rec.gained.items() if i in rec.names]
        row(out, "Counters", "; ".join(gained) or "none has moved")
        seen = [name for name, _, on, *_ in rec.places() if on is not None]
        row(out, "Places", (", ".join(seen) or "none seen yet") + f". Not visited: {len(rec.places()) - len(seen)}")
        for t, _, words, loud in list(rec.feed)[-4:][::-1]:
            row(out, t[11:19], words, bad=loud)
        root.query_one("#live", Static).update(out)

    def busy(self):
        """is there something going on that a check would disturb?"""
        return bool(self.rec or self.starting or self.sending or self.taking)

    def cannot_record(self):
        return "look at something live first" if self.mode in ("none", "recorded") else "nothing answers" if self.state != "on" else "a check is running, and would disturb it" if self.run_ and self.run_.running() else ""

    def draw_inspector(self, root):
        table, p, want = root.query_one("#numbers", DataTable), self.picture, root.query_one("#filter", Input).value.lower().split()
        ps = [x for x in (p.about["params"] if p.about else []) if all(w in f"{x['id']} {x['group']} {x['name']}".lower() for w in want)]
        key = tuple(x["id"] for x in ps), id(p.about)
        if key != self.rows:
            self.rows, row_ = key, table.cursor_row
            table.clear()
            for x in ps:
                table.add_row(str(x["id"]), Text(x["group"]), Text(x["name"]), "", Text(metrics.range_of(x)[:28]), "changed" if metrics.writable(x) else "read only", key=str(x["id"]))
            if ps:
                table.move_cursor(row=min(row_, len(ps) - 1))
        for x in ps:
            v = p.shown(x)
            if table.get_cell(str(x["id"]), "value") != v:
                table.update_cell(str(x["id"]), "value", v, update_width=True)
        x, can = self.number(), any(map(metrics.writable, p.about["params"])) if p.about else False
        if x:
            how, over, words = metrics.about(x)
            root.query_one("#detail", Static).update(f"{x['group']}, {x['name']}: {how}{' ' + over if over else ''}. {words}")
        else:
            root.query_one("#detail", Static).update("Nothing by that name." if p.about else "Nothing is connected.")
        live = self.mode in ("device", "simulator", "demo") and self.state == "on"
        root.query_one("#control", Switch).disabled = not (live and can)
        root.query_one("#controlsays", Label).update(Text("Control mode: ON, for this connection only" if self.armed else "Control mode: off. A recorded session can't be changed" if self.mode == "recorded" else
                                                     "Control mode: off" if can or not p.about else "Control mode: this firmware has no number that can be changed"))
        root.query_one("#change", Button).disabled = not (live and self.armed and x and metrics.writable(x))
        link = self.station.guard.link if self.station.guard and self.mode == "device" else None
        root.query_one("#hear", Switch).disabled = link is None
        out = Text()
        if link and link.hear:
            out.append(f"MIDI coming in ({link.ticks} clock ticks, not listed):\n", QUIET)
            for t, words in list(link.heard)[-8:][::-1]:
                out.append(f"{time.strftime('%H:%M:%S', time.localtime(t))}  {words}\n")
        guard = self.station.guard if self.mode != "recorded" else None
        for t, way, words, n in (list(guard.seen)[-14:][::-1] if guard else []):
            out.append(f"{time.strftime('%H:%M:%S', time.localtime(t))} {'->' if way == 'out' else '<-'} {words}, {n} bytes\n", "" if way == "out" else QUIET)
        root.query_one("#traffic", Static).update(out or Text("Nothing is connected, so nothing is sent."))

    def draw_checks(self, root):
        t, r = self.task(), self.run_
        gone = self.missing.get(t.name) if t else None
        busy = r is not None and r.running()
        if t:
            root.query_one("#task", Static).update(f"{t.notes}\nTakes {t.takes}. Runs: {' '.join(t.cmd)}" + ("\nLooking whether everything it needs is here ..." if gone is None else f"\nCan't run yet: {'; '.join(gone)}" if gone else "")
                                                   + ("\nNot while recording or sending: it would disturb the timing." if self.busy() else ""))
        root.query_one("#t-start", Button).disabled = not t or bool(gone) or gone is None or busy or self.busy()
        root.query_one("#t-cancel", Button).disabled = not busy
        root.query_one("#t-log", Button).disabled = r is None
        root.query_one("#t-report", Button).disabled = not (t and t.result and (ROOT / t.result).is_file() and not busy)
        out = Text()
        if r:
            word = r.result()
            out.append(f"{r.task.title}: {word}", WARN if busy or r.cancelled else GOOD if r.code == 0 else BAD)
            out.append(f"  {clock(r.seconds())}, {r.lines} lines. All of them: {r.log}", QUIET)
        root.query_one("#t-state", Static).update(out)
        root.query_one("#tail", Static).update(Text("\n".join(list(r.tail)[-30:]) if r else "Nothing was started."))

    def draw_results(self, root):
        s = self.session_()
        root.query_one("#chosen", Static).update(str(s["at"]) if s else "No sessions yet. Record one, or give a folder below.")
        for b in ("summary", "replay", "bundle", "reveal"):
            root.query_one(f"#s-{b}", Button).disabled = not s

    # ------------------------------------------------------------------------------------------------ other gear ---
    def cannot_send(self):
        return "it needs a real FM-1 (d)" if self.mode != "device" else "nothing answers" if self.state not in ("on", "paused") else "a check is running, and would disturb it" if self.run_ and self.run_.running() else ""

    def draw_gear(self, root):
        s, who, to = self.sending, root.query_one("#g-who", Select), root.query_one("#g-to", Select)
        why = self.cannot_send() or ("whose notes?" if who.is_blank() else "to which one?" if to.is_blank() else "")
        out = Text()
        if s:
            ch, name, usually, sofa = route.CAST[s["channel"] - 1]
            out.append(f"SENDING  {name} (channel {ch}) -> {links.printable(s['to'])}" + (", with the clock" if s["clock"] else ", notes only"), BAD)
            now = self.picture.now
            out.append(f"\nHere this pet has {sofa if now and now['name'] == route.SOFA else usually}. " + "Set the other one to listen on that channel. Going on to another one: stop first.", QUIET)
        else:
            out.append("NOT SENDING", "bold")
            out.append(". Nothing goes to another instrument until you press Start sending.", QUIET)
            out.append("\n" + self.gear_says, WARN)
        root.query_one("#g-state", Static).update(out)
        for w in (who, to, root.query_one("#g-clock"), root.query_one("#g-look")):
            w.disabled = bool(s)
        go, stop, silence = (root.query_one("#g-" + x, Button) for x in ("start", "stop", "silence"))
        go.disabled, stop.disabled, silence.disabled = bool(s or why), not s, bool(s) or to.is_blank() or who.is_blank() or self.mode == "recorded"
        go.label = f"Start sending: {why}" if why and not s else "Start sending"
        root.query_one("#g-ports", Static).update("\n".join(self.refused))
        n, out = (self.station.ports_ and self.station.ports_.look()) if s else getattr(self, "last_counts", None), Text()
        if n:
            row(out, "Notes", n["notes"], f"{n['held']} on now" if "held" in n else "", 18)
            if (s or {}).get("clock") or n["clocks"]:
                row(out, "Clock", n["clocks"], "ticks, 24 a beat" if n["clocks"] else "none has come: it naps, or follows another clock itself", 18)
            row(out, "Left out", n["lost"] + n["too_late"], "no room, or too late to be music", 18, bad=bool(n["lost"] + n["too_late"]))
            usual = f", {n['ms']:.1f} as a rule" if n.get("ms") is not None else ""
            row(out, "Time in here", f"{n['worst_ms']} ms", f"at the longest{usual}. Without the cables and the other instrument", 18)
        out.append("Notes only: Zoomies' own sound, PAWS ON and the knobs aren't in them. MIDI has no answers, so whether anything arrives, only your ears can say.", QUIET)
        root.query_one("#g-count", Static).update(out)
        b = root.query_one("#g-take", Button)
        b.label = "Stop writing" if self.taking else "Write the notes to a MIDI file"
        b.disabled = not self.taking and bool(self.cannot_send())
        root.query_one("#g-show", Button).disabled = not self.took or bool(self.taking)
        root.query_one("#g-took", Static).update(f"All four pets, {clock(time.monotonic() - self.taken_at)}: {self.taking.name}" if self.taking else self.file_says)

    @on(Button.Pressed, "#gear Button")
    def gear_button(self, e):
        b, who, to = e.button.id, self.query_one("#g-who", Select), self.query_one("#g-to", Select)
        if b == "g-start" and not (self.sending or self.cannot_send() or who.is_blank() or to.is_blank()):
            self.station.do("route", self.epoch, to.value, who.value, self.query_one("#g-clock", Switch).value)
        elif b == "g-stop":
            self.action_stop_sending()
        elif b == "g-look":
            self.station.do("outs")
        elif b == "g-take":
            self.station.do(*(["take_stop"] if self.taking else ["take", "notes"]))
        elif b == "g-show":
            self.reveal(self.took)
        elif b == "g-silence" and not (self.sending or who.is_blank() or to.is_blank()):
            port, ch = to.value, who.value
            self.push_screen(dialogs.Confirm(f"This sends \"all notes off\" and \"all sound off\" to {links.printable(port)}, channel {ch}. It also ends what anybody else is playing there on that channel.", "Send it, once"),
                             lambda yes: self.station.do("silence", port, ch) if yes else None)

    def action_stop_sending(self):
        self.station.quiet()

    # ------------------------------------------------------------------------------------------------- connecting ---
    def action_connect(self):
        if not isinstance(self.screen, dialogs.Connect):
            self.push_screen(dialogs.Connect(lambda: self.station.do("ports")), self.chosen)

    def chosen(self, what):
        if what == "recorded":
            self.action_tab("results")
        elif what:
            self.ask_first("connects to something else", lambda: self.go(what))

    def ask_first(self, what, then):
        """a recording under way is not ended by accident"""
        if not self.rec:
            then()
        else:
            self.push_screen(dialogs.Confirm(f"A recording is under way. This ends it, properly, and {what}. What was recorded is kept.", "End it"), lambda yes: then() if yes else None)

    def go(self, target):
        self.mode, self.target, self.replay, self.playing, self.state, self.why = target.mode, target, None, False, "connecting", ""
        self.picture, self.heard_at, self.release = Picture(self.station.every), None, {}
        self.station.do("connect", target)
        self.dirty = True
        self.tick()

    def action_disconnect(self):
        def off():
            self.station.do("disconnect")
        self.ask_first("disconnects", off)

    def set_every(self, s):
        if self.rec:
            self.notify("Not while recording: the summary goes by one pace", severity="warning")
            return
        self.station.do("every", s)
        self.picture.every = s

    def action_read(self):
        self.station.do("read")

    def action_pause(self):
        self.station.do("resume" if self.state == "paused" else "pause")

    # ---- an old session
    @work(thread=True, exclusive=True, group="open")
    def open_session(self, at):
        try:
            r = replay.Replay(at)
        except (ValueError, OSError) as e:
            self.call_from_thread(self.notify, str(e), title="Can't be looked through", severity="error", markup=False)
            return
        self.call_from_thread(self.look_through, r)

    def look_through(self, r):
        self.station.do("disconnect")    # (first of all: with an old session on the screen, nothing is connected)
        self.disarm()
        self.mode, self.state, self.target, self.replay, self.picture, self.rows = "recorded", "off", None, r, r.picture, None
        self.action_tab("overview")
        self.dirty = True

    def step(self, n):
        if self.mode == "recorded":
            self.picture, self.dirty = self.replay.go(n), True

    def action_step(self, by):
        self.playing = False
        if self.replay:
            self.step(self.replay.n + by)

    def play_on(self):
        if self.playing and self.mode == "recorded":
            self.step(self.replay.n + 1)
            self.playing = self.replay.n + 1 < len(self.replay.stops)
            self.query_one("#r-play", Button).label = "Stop" if self.playing else "Play"

    @on(Button.Pressed, "#replaybar Button")
    def replay_button(self, e):
        what, last = e.button.id[2:], len(self.replay.stops) - 1
        self.playing = what == "play" and not self.playing
        self.query_one("#r-play", Button).label = "Stop" if self.playing else "Play"
        if what == "play" and self.playing and self.replay.n == last:
            self.step(0)
        elif what != "play":
            self.step({"first": 0, "back": self.replay.n - 1, "on": self.replay.n + 1, "last": last}[what])

    # -------------------------------------------------------------------------------------------------- recording ---
    @on(Select.Changed, "#guide")
    def show_guide(self):
        g = next((g for g in self.guides if g["name"] == self.query_one("#guide", Select).value), None)
        self.query_one("#before", Static).update(g["note"] + "\nFirst:\n" + "\n".join(f"  {n}. {x}" for n, x in enumerate(g["before"], 1)) if g else "No steps. Marks and notes work the same.")

    @on(Button.Pressed, "#start")
    @on(Input.Submitted, "#name")
    def start_recording(self):
        name, why = self.query_one("#name", Input).value.strip(), self.cannot_record()
        if self.rec or self.starting:
            return
        if not S.re.fullmatch(r"[a-z0-9][a-z0-9-]{0,40}", name):
            why = "its name: small letters, numbers and -, like first-look"
        if why:
            self.notify(why, title="Not recording", severity="warning", markup=False)
            return
        self.starting = True
        self.station.do("record", name)

    def action_mark(self, letter, words=""):
        if self.rec:
            self.station.do("write", "mark", S.now(), {"mark": S.MARKS[letter], "text": words})
            self.notify(f"marked: {S.MARKS[letter]}", timeout=2)

    def action_note(self):
        self.action_tab("session")
        self.call_after_refresh(self.screen_stack[0].query_one("#note").focus)

    @on(Input.Submitted, "#note")
    def noted(self, e):
        if self.rec and e.value.strip():
            self.station.do("write", "note", S.now(), {"text": e.value.strip()})
            e.input.value = ""
            self.notify("noted", timeout=2)

    @on(Button.Pressed, "#recording Button")
    def recording_button(self, e):
        b = e.button.id
        if b.startswith("mark-"):
            self.action_mark(b[5:])
        elif b in ("next", "skip") and self.walk:
            self.walk.next(b == "skip")
        elif b == "pause":
            self.action_pause()
        elif b == "stop":
            self.station.do("stop")
        elif b == "copy":
            self.station.do("copy")
        elif b == "asklog":
            self.station.do("ask_log")
        self.dirty = True
        self.tick()

    def after(self, what, at):
        if what == "summary":
            self.read_summary(at)
        elif what == "reveal":
            self.reveal(at)
        elif what == "bundle":
            self.bundle(at)

    # -------------------------------------------------------------------------------------------------- inspector ---
    def number(self):
        """the parameter the cursor is on"""
        t = self.screen_stack[0].query_one("#numbers", DataTable)
        return self.picture.names.get(t.coordinate_to_cell_key((t.cursor_row, 0)).row_key.value) if t.row_count and t.is_valid_row_index(t.cursor_row) else None

    @on(Input.Changed, "#filter")
    @on(DataTable.RowHighlighted, "#numbers")
    def look_at_number(self):
        self.dirty = True

    @on(Switch.Changed, "#control")
    def control(self, e):
        if e.value and not self.armed:
            self.station.do("arm", self.epoch)
        elif not e.value and self.armed:
            self.disarm()
            self.station.do("arm", None)

    def disarm(self):
        self.armed = False
        self.screen_stack[0].query_one("#control", Switch).value = False

    @on(Switch.Changed, "#hear")
    def hear(self, e):
        self.station.do("hear", e.value)

    @on(Button.Pressed, "#change")
    def change(self):
        p, epoch, sample = self.number(), self.epoch, self.picture.sample
        if not (p and self.armed and sample and self.mode != "recorded"):
            return
        old, d = sample["v"].get(str(p["id"])), self.picture.about["device"]
        who = f"{MODES[self.mode]}: {links.printable(self.target.name)}, {d['name']} {d['app_version']} ({d['identity']})"
        self.push_screen(dialogs.Change(who, p, old), lambda new: self.station.do("set", p["id"], old, new, epoch) if new is not None else None)

    # ----------------------------------------------------------------------------------------------------- checks ---
    def task(self):
        o = self.screen_stack[0].query_one("#tasks", OptionList).highlighted_option
        return next((t for t in self.tasks if o and t.name == o.id), None)

    @on(OptionList.OptionHighlighted, "#tasks")
    def look_at_task(self):
        t = self.task()
        if t:
            self.needs(t)

    @work(thread=True, group="needs")
    def needs(self, t):
        gone = t.missing()
        self.call_from_thread(self.missing.__setitem__, t.name, gone)

    @on(Button.Pressed, "#t-start")
    def start_task(self):
        t = self.task()
        if t and not (self.busy() or self.run_ and self.run_.running()):
            try:
                self.run_ = tasks.Run(t)
            except OSError as e:
                self.notify(str(e), title="It didn't start", severity="error", markup=False)

    @on(Button.Pressed, "#t-cancel")
    def cancel_task(self):
        if self.run_:
            self.end_task(self.run_)

    @work(thread=True)
    def end_task(self, run):
        run.cancel()                     # (it waits for it to go)

    @on(Button.Pressed, "#t-report")
    def open_report(self):
        self.open_file(ROOT / self.task().result)

    @on(Button.Pressed, "#t-log")
    def show_log(self):
        self.reveal(self.run_.log)

    # ---------------------------------------------------------------------------------------------------- results ---
    @work(thread=True, exclusive=True, group="list")
    def list_sessions(self):
        self.call_from_thread(self.show_sessions, replay.sessions(*self.folders))

    def show_sessions(self, found):
        t = self.screen_stack[0].query_one("#sessions", DataTable)
        self.found = found
        t.clear()
        for s in found:
            t.add_row(Text(s["when"]), Text(s["name"]), s["kind"], str(s["readings"]), f"{s['minutes']:.1f}", Text(str(s["ended"])))
        self.dirty = True

    def session_(self):
        t = self.screen_stack[0].query_one("#sessions", DataTable)
        return self.found[t.cursor_row] if self.found and 0 <= t.cursor_row < len(self.found) else None

    @on(DataTable.RowHighlighted, "#sessions")
    def look_at_session(self):
        self.dirty = True

    @on(DataTable.RowSelected, "#sessions")
    def enter_session(self):
        if s := self.session_():
            self.read_summary(s["at"])

    @on(Button.Pressed, "#results Button")
    def session_button(self, e):
        s = self.session_()
        if not s:
            return
        if e.button.id == "s-replay":
            self.ask_first("opens the old one", lambda: self.open_session(s["at"]))
        else:
            self.after(e.button.id[2:], s["at"])

    @on(Input.Submitted, "#elsewhere")
    def elsewhere(self, e):
        at = Path(e.value.strip()).expanduser()
        if not at.is_dir():
            self.notify(f"no folder: {at}", severity="warning", markup=False)
            return
        at = at.parent if (at / "log.jsonl").is_file() else at
        self.folders = [*dict.fromkeys([*self.folders, at])]
        self.list_sessions()

    @work(thread=True)
    def read_summary(self, at):
        """made again from the log, as `session.sh summary` does, but written nowhere"""
        try:
            given, log, _ = replay.read(at)
            text = S.summary_of(given, log)
        except Exception as e:           # (a log somebody else wrote can be wrong in any way)
            text = f"It can't be summed up: {type(e).__name__}: {e}"
        self.call_from_thread(self.push_screen, dialogs.Reader(str(at), text))

    def bundle(self, at):
        def made(to):
            if to:
                self.notify(f"{to}\nIt hasn't been sent anywhere.", title="Made", timeout=12, markup=False)
                self.reveal(to)
        self.push_screen(dialogs.Bundle(at), made)

    def reveal(self, at):
        at = Path(at)
        self.launch(["open", "-R", str(at)] if sys.platform == "darwin" else ["xdg-open", str(at if at.is_dir() else at.parent)], at)

    def open_file(self, at):
        self.launch(["open" if sys.platform == "darwin" else "xdg-open", str(at)], at)

    @work(thread=True)
    def launch(self, cmd, at):
        try:
            ok = subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=15).returncode == 0
        except (OSError, subprocess.TimeoutExpired):
            ok = False
        if not ok:
            self.call_from_thread(self.notify, f"It is here: {at}", title="It couldn't be opened", severity="warning", timeout=12, markup=False)

    # ------------------------------------------------------------------------------------------------------- keys ---
    def check_action(self, action, parameters):
        if action in ("mark", "note"):
            return bool(self.rec)
        if action == "stop_sending":
            return bool(self.sending)
        if action == "step":
            return self.mode == "recorded"
        if action in ("pause", "read"):
            return self.state in (("on", "paused") if action == "pause" else ("on",))
        return True

    def action_tab(self, name):
        """turns to it, and puts the focus on what it is for. (Focus left behind in the old one would turn back to it)"""
        root = self.screen_stack[0]
        root.set_focus(None)
        root.query_one("#tabs", TabbedContent).active = name
        self.dirty = True
        self.tick()                      # (a button that is off can't have the focus)
        first = {"overview": "#overview VerticalScroll", "session": ("#next" if self.walk and not self.walk.over else "#mark-c") if self.rec else "#guide" if self.cannot_record() else "#start", "inspector": "#numbers", "checks": "#tasks", "results": "#sessions", "gear": "#g-stop" if self.sending else "#g-who"}[name]
        self.call_after_refresh(lambda: root.query(first).first().focus(scroll_visible=False))

    @on(TabbedContent.TabActivated)
    def turned(self):
        self.dirty = True
        if self.screen_stack[0].query_one("#tabs", TabbedContent).active == "gear" and not self.sending:
            self.station.do("outs")
        self.tick()

    def action_filter(self):
        self.action_tab("inspector")
        self.call_after_refresh(self.screen_stack[0].query_one("#filter").focus)

    def action_leave_input(self):
        """so that letters are keys again"""
        if isinstance(self.focused, Input):
            self.query_one("Tabs").focus()

    def action_help(self):
        self.push_screen(dialogs.Reader("Help", dialogs.help_text()))

    async def action_quit(self):
        if self.rec or self.run_ and self.run_.running():
            what = " and ".join(x for x, y in (("ends the recording, properly", self.rec), ("cancels the check that is running", self.run_ and self.run_.running())) if y)
            self.push_screen(dialogs.Confirm(f"Quitting {what}. What was recorded is kept.", "Quit"), lambda yes: self.leave() if yes else None)
        else:
            self.leave()

    def leave(self):
        self.leaving = True
        self.exit()

    def finish(self):
        """after the screen is gone, however it went: the recording gets its end, the port and the children are let go. -> False: something hung"""
        self.leaving = True
        ok = self.station.end()
        if self.run_:
            self.run_.cancel()
        return ok


def row(out, name, value, more="", width=12, bad=False):
    out.append(f"{name:<{width}}", QUIET)
    out.append(str(value), WARN if bad else "bold")
    out.append(f"  {more}\n" if more else "\n", QUIET)


def is_plain():
    """a terminal that may lack the finer marks"""
    return os.environ.get("TERM") in ("linux", "vt100", "vt220", "dumb") or "utf" not in (sys.stdout.encoding or "").lower()
