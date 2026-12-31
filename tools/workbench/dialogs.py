# SPDX-License-Identifier: GPL-3.0-only
"""The windows that open on top: what to connect to, a change to confirm, a session's end, its summary, its bundle, help."""
from pathlib import Path

from textual import on, work
from textual.app import ComposeResult
from textual.containers import Horizontal, VerticalScroll
from textual.screen import ModalScreen
from textual.widgets import Button, Input, Label, Markdown, OptionList, SelectionList, Static
from textual.widgets.option_list import Option
from rich.text import Text

from . import S, metrics
from .links import HOST, Target, printable


class Dialog(ModalScreen):
    BINDINGS = [("escape", "close", "Close")]

    def action_close(self):
        self.dismiss(None)


class Confirm(Dialog):
    def __init__(self, question, yes, no="Go back"):
        super().__init__()
        self.question, self.yes, self.no = question, yes, no

    def compose(self) -> ComposeResult:
        with VerticalScroll(classes="box small"):
            yield Static(self.question, markup=False)
            with Horizontal(classes="row"):
                yield Button(self.no, id="no")
                yield Button(self.yes, id="yes", variant="warning")

    @on(Button.Pressed)
    def pressed(self, e):
        self.dismiss(e.button.id == "yes")


class Connect(Dialog):
    """-> a Target, "recorded", or None. Nothing is opened while this is up: ports are only listed by their names"""
    BINDINGS = [("escape", "close", "Close"), ("r", "rescan", "Look again")]

    def __init__(self, ask_ports):
        super().__init__()
        self.ask_ports, self.found, self.error, self.asked = ask_ports, [], "", False

    def compose(self) -> ComposeResult:
        with VerticalScroll(classes="box"):
            yield Label("What do you want to look at?", classes="title")
            yield OptionList(id="choices")
            yield Static("", id="about", markup=False)
            with Horizontal(classes="row"):
                yield Button("Open", id="open", variant="primary")
                yield Button("Look for ports again", id="rescan")
                yield Button("Close", id="close")

    def on_mount(self):
        self.fill()
        self.action_rescan()
        self.query_one("#choices").focus()

    def action_rescan(self):
        self.asked = False
        self.ask_ports()

    def ports(self, found, error):       # (the app hands them on when they come)
        self.found, self.error, self.asked = found, error, True
        self.fill()

    def fill(self):
        box = self.query_one("#choices", OptionList)
        was = box.highlighted_option.id if box.highlighted_option else None
        likely, others = [p for p in self.found if p["likely"]], [p for p in self.found if not p["likely"]]
        out = [Option(Text("Demo: made-up numbers, always the same. Needs nothing"), id="demo"),
               Option(Text("Simulator: the instrument's own code, on this computer" + ("" if HOST.is_file() else " (not built yet: see Checks)")), id="simulator", disabled=not HOST.is_file()),
               Option(Text("Recorded session: look through an old one"), id="recorded"), None]
        if not self.asked:
            out.append(Option(Text("Looking for MIDI ports ..."), disabled=True))
        elif self.error:
            out.append(Option(Text(f"No real FM-1: {self.error}"), disabled=True))
        elif not likely:
            out.append(Option(Text("No FM-1 on USB. Is it on, and is the cable one that carries data?"), disabled=True))
        for group, word in ((likely, "FM-1: "), (others, "Another MIDI port: ")):
            out += [Option(Text(word + printable(p["name"]) + (f"  ({p['why_not']})" if p["why_not"] else "")), id="port " + p["name"], disabled=bool(p["why_not"])) for p in group]
        box.clear_options()
        box.add_options(out)
        ids = [o.id for o in box.options]
        box.highlighted = ids.index(was) if was and was in ids else 0

    @on(OptionList.OptionHighlighted)
    def tell(self, e):
        i = e.option.id or ""
        self.query_one("#about", Static).update(
            "Every number is invented by this program. Good for looking around, and for the walkthrough." if i == "demo" else
            "The real code, but not a real FM-1: it says nothing about how an FM-1 keeps up. Its load is this computer's." if i == "simulator" else
            "Reads files only. Nothing is connected, and nothing can be sent." if i == "recorded" else
            "This doesn't look like an FM-1. Opening it sends one question to find out." if i.startswith("port ") and not S.C.INST.PORT_RE.search(i[5:]) else
            "Opening it asks who it is, then for its numbers every five seconds. It plays, turns and saves nothing. Close the Play page, the recorder and the DAW first: only one program gets the answers." if i.startswith("port ") else "")

    @on(OptionList.OptionSelected)
    def chosen(self, e):
        self.take(e.option.id)

    def take(self, i):
        self.dismiss("recorded" if i == "recorded" else Target("device", i[5:]) if i.startswith("port ") else Target(i))

    @on(Button.Pressed)
    def pressed(self, e):
        if e.button.id == "open":
            o = self.query_one("#choices", OptionList).highlighted_option
            if o and o.id and not o.disabled:
                self.take(o.id)
        elif e.button.id == "rescan":
            self.action_rescan()
        else:
            self.dismiss(None)


class Change(Dialog):
    """one number, and what it would be. -> the new value, or None. Nothing is sent while typing, nor by Enter: only by the button"""
    def __init__(self, target, p, old):
        super().__init__()
        self.target, self.p, self.old = target, p, old

    def compose(self) -> ComposeResult:
        p = self.p
        with VerticalScroll(classes="box"):
            yield Label("Change one number", classes="title")
            yield Static(f"On:     {self.target}\nWhat:   {p['group']}, {p['name']} (number {p['id']})\nNow:    {metrics.shown(p, self.old)}\nRange:  {metrics.range_of(p)}"
                         + ("\n        " + ", ".join(f"{p['min'] + k} = {w}" for k, w in enumerate(p["labels"])) if p.get("labels") else "")
                         + "\nKept?   The firmware doesn't say whether it stays after switching off. Take it that it may.", markup=False)
            yield Input(placeholder="the new value, a whole number", id="new")
            yield Static("Type a value.", id="says", markup=False)
            with Horizontal(classes="row"):
                yield Button("Don't", id="no")
                yield Button("Send it, once", id="send", variant="warning", disabled=True)

    def on_mount(self):
        self.query_one("#new").focus()

    def value(self):
        try:
            v = int(self.query_one("#new", Input).value.strip())
        except ValueError:
            return None
        return v if self.p["min"] <= v <= self.p["max"] and v != self.old else None

    @on(Input.Changed)
    def typed(self):
        v = self.value()
        self.query_one("#send").disabled = v is None
        self.query_one("#says", Static).update(f"{metrics.shown(self.p, self.old)}  ->  {metrics.shown(self.p, v)}. Nothing is sent yet." if v is not None else "A whole number in the range, and another one than now.")

    @on(Input.Submitted)
    def entered(self):
        if self.value() is not None:
            self.query_one("#send").focus()

    @on(Button.Pressed)
    def pressed(self, e):
        self.dismiss(self.value() if e.button.id == "send" else None)


class Ended(Dialog):
    """a recording is over. -> what to do next: summary, reveal, bundle, or None"""
    def __init__(self, at, how, error, left, picture):
        super().__init__()
        self.at, self.how, self.error, self.left, self.picture = at, how, error, left, picture

    def compose(self) -> ComposeResult:
        p = self.picture
        with VerticalScroll(classes="box"):
            yield Label("The recording is over", classes="title")
            yield Static(f"Ended: {self.how}\nIn: {self.at}\n\n{p.readings} readings, {p.missing} missing, {p.gaps} gaps, {p.restarts} restarts, {p.marks} marks."
                         + (f"\nLate blocks counted meanwhile: {p.late_since()}." if p.readings else "")
                         + (f"\n\nNot done: {'; '.join(self.left)}" if self.left else "") + (f"\n\nERROR: {self.error}" if self.error else ""), markup=False)
            with Horizontal(classes="row"):
                yield Button("Read the summary", id="summary", variant="primary", disabled=bool(self.error))
                yield Button("Show folder", id="reveal")
                yield Button("Zip to share", id="bundle")
                yield Button("Close", id="close")

    @on(Button.Pressed)
    def pressed(self, e):
        self.dismiss(None if e.button.id == "close" else e.button.id)


class Reader(Dialog):
    """a page of words"""
    def __init__(self, title, text):
        super().__init__()
        self.heading, self.text = title, text

    def compose(self) -> ComposeResult:
        with VerticalScroll(classes="box tall", id="page"):
            yield Label(Text(self.heading), classes="title")
            yield Markdown(self.text, open_links=False)
            yield Button("Close", id="close")

    def on_mount(self):
        self.query_one("#page").focus()

    @on(Button.Pressed)
    def pressed(self):
        self.dismiss(None)


class Bundle(Dialog):
    """the recorder's own zip: what would be in it, and where it goes. Made here, sent nowhere. -> the zip, or None"""
    def __init__(self, at):
        super().__init__()
        self.at, self.files = Path(at), None

    def compose(self) -> ComposeResult:
        with VerticalScroll(classes="box tall"):
            yield Label("A zip to show somebody", classes="title")
            yield Static("Looking ...", id="inside", markup=False)
            yield SelectionList(id="copies")
            yield Label("Where it goes (it is never written over anything):")
            yield Input(str(self.at.parent / (self.at.name + ".zip")), id="to")
            yield Static("", id="says", markup=False)
            with Horizontal(classes="row"):
                yield Button("Make the zip", id="make", variant="primary", disabled=True)
                yield Button("Close", id="close")

    def on_mount(self):
        self.query_one("#copies").display = False
        self.look(())

    @work(thread=True, exclusive=True)
    def look(self, wanted):
        try:
            files, m = S.bundle_of(self.at, wanted)
        except (SystemExit, OSError, ValueError) as e:
            self.app.call_from_thread(self.show, None, str(e))
            return
        self.app.call_from_thread(self.show, files, m)

    def show(self, files, m):
        if not self.is_mounted:
            return
        self.files = files
        self.query_one("#make").disabled = files is None
        if files is None:
            self.query_one("#inside", Static).update(f"It can't be made: {m}")
            return
        n = m["seen"]
        self.query_one("#inside", Static).update("In it:\n" + "\n".join(f"  {a:30} {len(b):>8} bytes" for a, b in files)
            + f"\n\n{n['readings']} readings, and your {n['notes']} notes and {n['marks']} marks word for word. Read it before you share it.\nNothing is sent anywhere. The folder stays as it is."
            + "".join(f"\nNote: {w}" for w in m["wrong_with_the_recording"]))
        box, can = self.query_one("#copies", SelectionList), [c for c in m["copies_of_the_tune"] if "why_not" not in c]
        if can and not box.option_count:
            box.border_title = "Your tunes: left out unless you choose one"
            box.add_options([(Text(c["file"]), c["file"]) for c in can])
            box.display = True

    @on(SelectionList.SelectedChanged)
    def chosen(self, e):
        self.query_one("#make").disabled = True
        self.look(tuple(e.selection_list.selected))

    @on(Button.Pressed)
    def pressed(self, e):
        if e.button.id == "close":
            self.dismiss(None)
        elif self.files:
            self.query_one("#make").disabled = True
            self.make(self.files, self.query_one("#to", Input).value.strip())

    @work(thread=True)
    def make(self, files, to):
        try:
            made = S.make_zip(files, to, self.at)
        except (SystemExit, OSError, ValueError) as e:
            self.app.call_from_thread(self.failed, str(e).replace("--to: ", ""))
            return
        self.app.call_from_thread(self.dismiss, made)

    def failed(self, why):
        self.query_one("#says", Static).update(f"Not made: {why}")
        self.query_one("#make").disabled = False


HELP = """
**It looks, and writes down. It plays nothing, turns nothing and saves nothing on your FM-1.** Page 6 can hand its notes on to another instrument, once you press Start sending. The two exceptions on the FM-1 are buttons that say so: asking for the FM-1's own log, and changing a number in control mode. (No Zoomies has a number that can be changed so far.)

| Key | |
| --- | --- |
| 1 to 6 | Overview, Session, Inspector, Checks, Results, Other gear |
| x | Stop sending notes to another instrument, from any page |
| d | Connect to something else, or look at an old session |
| r / p | Read now / pause and go on |
| c w k s | While recording: a click, another world, knobs, a save |
| n | While recording: to the note |
| / | Filter the Inspector's numbers |
| [ and ] | In a recorded session: one reading back, one on |
| Escape | Out of a field, so that letters are keys again; closes a window |
| Tab, arrows, Enter | Everything else |
| Ctrl+P | All commands |
| q | Quit. A recording is ended properly first |

## Pausing isn't stopping the FM-1

Pause stops the questions. The FM-1 plays on and its counters count on, so what happens meanwhile can't be put to a moment.

## One program at a time

The Play page, the recorder, a DAW and this can all open the FM-1's port, or keep each other out. If two of them ask, answers go astray. Close the others.

## Other gear (6)

1. Connect the FM-1 (`d`). Set the other instrument to listen on the pet's channel: 1 Pancake and your yarn, 2 Zed, 3 G, 4 Mr. Pickles.
2. Choose whose notes, and to which port. Choosing sends nothing.
3. **Start sending.** The top line says so on every page. **x** stops it, and each note that is on over there gets its end.

It also stops when either cable comes out, and **never starts again by itself**. If the *other* instrument's cable comes out, a note may hang on it: switch it off and on, or plug it in, choose it and press "All notes off there". That one asks first, because it ends everything on that channel.

One direction only: don't send the other one's notes back to the FM-1. This program can refuse the FM-1's own port, but it can't see a loop that goes through a DAW.

**Write the notes to a MIDI file** takes all four pets, a track each, in real time. The file is notes, not sound. It says 120, which is a ruler and not the tune's tempo: switch off your DAW's warping or tempo import.

If your DAW is open, let the DAW do this instead: one of the two should have the FM-1.

## What the numbers mean

"Not observed" is not 0, and a place nobody went to hasn't passed anything.

"""


def help_text():
    return HELP + "\n".join(f"- **{group}{', ' + name if name else ''}** ({how}{' ' + over if over else ''}). {words}" for (group, name), (how, over, words) in metrics.KNOWN.items())
