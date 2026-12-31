# The Workbench

A window in your terminal for an FM-1 with Zoomies on it: who it is, how hard it works, a recorded session with steps, and the project's own checks. It works without an FM-1, too.

```bash
./tools/workbench.sh
```

The first time, it says what it fetches (Textual for the screen, python-rtmidi for MIDI) and puts that into `app/build/workbench/venv`. About a minute, no sudo, and your own Python stays as it is. After that it starts at once, and installs nothing until what it needs changes. To take it all away, delete that folder.

**It plays nothing, turns nothing and saves nothing on your FM-1.** It can hand the FM-1's notes on to [another instrument](#other-gear), once you press the button. It has two buttons that do more than ask, and both say so: [the FM-1's own log](#the-fm-1s-own-log) and [control mode](#inspector).

Every picture here is the demo: **made-up numbers**, no measurement of anything.

## What to look at

![The list of things to connect to](img/connect.svg)

| | What it is | What its numbers are worth |
| --- | --- | --- |
| **FM-1** | A real one, over USB. You choose its port; it never takes the first it finds | Measurements |
| **Simulator** | The instrument's own code on this computer. Build it once: `./build.sh --host`, or under Checks | What the code does. Nothing about how an FM-1 keeps up: its load is your computer's |
| **Demo** | Made up in this program, the same each time. Needs nothing | Nothing. For looking around |
| **Recorded session** | An old one, read from its folder. Nothing is connected while you look | What was measured then |

The top line always says which it is, whether it's being recorded, and how old the last reading is. `d` brings the list back.

## Overview

![Identity, load, places and what happened](img/overview.svg)

- **A dash is not a 0.** It means nobody saw it, and a place nobody went to hasn't passed anything.
- **Highest load** and **late** count since the FM-1 was switched on. **New late** is only what came while you watched, and never across a gap or a restart.
- **Commit:** a measuring build says its own. For a release it is worked out from the version, and marked likely. For any other build it isn't known, and says so.

What each number means: `?` in the Workbench, or [the long version](../performance/README.md#what-the-numbers-mean).

## Session

![A recording with its steps](img/session.svg)

A name, with steps or without, **Start recording**. The steps are those of [the first session](../performance/README.md#the-first-session), one at a time. You do them; the Workbench only shows them and writes down when each was done or skipped.

| Key | |
| --- | --- |
| `c` | Heard a click. At once: the time counts |
| `w` `k` `s` | Another world, knobs, a save |
| `n` | To the note. Enter keeps it; Escape gets you out |
| `p` | Pause asking, and go on. **The FM-1 plays on and counts on.** Only the questions stop, so what happens meanwhile can't be put to a moment |

The cable came out? It looks for three minutes, on the same port only, and the recording goes on as a new stretch. Closed the window? The recording gets its end first. Even after a crash of the Workbench, what was written stays, and `./tools/session.sh summary DIR` sums it up.

It is the recorder's own folder: `sessions/NAME-DATE-TIME/`, and `./tools/session.sh` reads it like any other. Recordings of the demo and the simulator go to `sessions/practice/`, so `last` on the command line is always an FM-1.

### The FM-1's own log

The last step offers it: its last crash, and the longest its interrupts were off. **Asking sets that longest gap back to nothing on the FM-1.** So nothing asks for it by itself.

## Results

Every session, the newest first. Read its summary, look through it reading by reading (`[` and `]`), show its folder, or make **a zip to share**. The zip's window lists what goes in and where it goes. Your tunes stay out unless you pick one, your notes go in word for word, and nothing is sent anywhere.

![An old session, looked through](img/recorded.svg)

## Inspector

![Every number, with its meaning](img/inspector.svg)

Every number the firmware has, with its range, and what was asked and answered. `/` filters.

**Control mode** can change a number, if the firmware has one that can be changed. **No Zoomies has, so far:** all of its numbers are read only, and the switch stays off. The demo has one made-up knob to try it on. Then: old and new are shown, only the button sends, and it is sent once. No answer means *not known*, and it isn't sent again. Any reconnect ends control mode.

**Listen to ordinary MIDI** shows notes and knobs that come in on the same port. It sends none on.

## Other gear

One pet's notes, to another synth on the same computer. Choose whose, choose where, **Start sending**. `x` stops it from any page. All four pets can also go into a MIDI file.

![Sending one pet to another synth. Made up, like all of these](img/gear-on.svg)

It starts only by that button: not by itself at the start, not after a cable was out. When it stops, each note that is on over there gets its end, as long as there is a cable to send it through. [From the first cable to a hanging note](../design-by-playing/EXTERNAL.md), with a MicroFreak as the example.

It needs a real FM-1. No check can start while it sends, because that would disturb the timing.

## Checks

![The checks that can be started](img/checks.svg)

The project's own: build the simulator, the quick lab, the app's tests, the site's, the full lab. Each says what it needs and how long it takes. None uses an FM-1 or plays a sound. None can start while you record, and you can't record while one runs: it would disturb the timing. Logs are in `app/build/workbench/checks/`.

## Five minutes with a real FM-1

**No results from this list have been written down yet.** Back up your boxes first if you haven't: `./tools/session.sh backup --to ~/Desktop/boxes`

1. Close the Play page, the DAW and any recorder. FM-1 on USB, switched on, playing.
2. `./tools/workbench.sh`. Is your FM-1 in the list, under a name you know? Is **nothing** connected yet? Choose it.
3. The version on the Overview: is it the one you installed? Turn PRESETS: does the place follow within five seconds?
4. Listen for a minute while it reads. Any click that isn't there with the Workbench closed? (What asking costs an FM-1 has never been measured.)
5. `2`, **Start recording**. Press `c` once, `n` and a word, then **Skip this step** once.
6. Cable out, count to ten, cable in. Does it say LOST, then go on by itself in the same recording?
7. **Stop recording**, then **Read the summary**. Two stretches, your mark, your note?
8. `q`. Does the Play page connect again right after?

Worth writing down: the version, what `4` sounded like, and anything that needed a second try.

## What it can't do

- **One program at a time.** The Play page, a DAW and the recorder can all want the FM-1's port. On a Mac several can have it open at once, and then answers go astray; on other systems the second one may not get in. The Workbench can't see who else is there.
- **Two FM-1s with the same version look the same.** There is no serial number to ask for. It goes back to the port of the same name and checks the firmware there. That is why control mode ends with every reconnect. Two ports with one name are refused.
- A counter moved some time in the five seconds before its reading. Not closer.
- It hands on one channel to one port, and changes nothing on the way. For more, use a DAW.
- It plays no test notes, installs nothing and puts no boxes on. Use [the website](https://ifitfitsitsits.cc/) or `session.sh` for that.
- If it is killed outright (`kill -9`) while a check runs, that check runs on to its end.

## Where it has been tried

| | |
| --- | --- |
| macOS 26, Apple's MIDI, a **pretend** FM-1 on a virtual port | Connect, read, listen, port gone, port back |
| macOS 26, Apple's MIDI, a pretend FM-1 that plays and a **pretend** synth | Sending, stopping, either port gone and back, the Workbench killed, a MIDI file. **No real synth yet** |
| macOS 26, the simulator and the demo, 60x18 to 140x50 | All of it |
| Ubuntu, in GitHub's checks | The demo and the simulator. No MIDI port there |
| **A real FM-1** | The owner reported on 31 December 2026 that it works fine there. No recording or details came with that, so whether the readings can be heard, and how a pulled cable goes, are still open |
| Real MIDI on Linux; Windows | Not tried. The launcher is a shell script, so Windows would need WSL |
| Screen readers | Not tried, so nothing is promised. Nothing is said by colour alone, `NO_COLOR` works, and `--plain` keeps to simple marks |

It needs Python 3.11 or later, and takes 3.12 first if it's there: python-rtmidi has nothing ready made for later ones and would have to be compiled. If that fails, all but the real FM-1 still works, and it says so. On Linux, compiling needs `libasound2-dev`.
