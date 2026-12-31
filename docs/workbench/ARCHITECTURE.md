# How the Workbench is put together

It is a screen on top of the recorder, `tools/fm1_session.py`, which was split a little so that both use the same parts. The command line works as before, and needs no Textual.

```
app.py, dialogs.py        the screen (Textual). Holds no link
      | jobs in, news out
station.py                the one owner of the connection: a thread, one question at a time
      | S.Watch           asks, and hands on what it hears      (fm1_session.py)
      | S.Log, S.summary  writes a recording, sums it up        (fm1_session.py)
links.py                  Guard, and behind it: a MIDI port, the simulator, or the demo
      | C.Client          the companion protocol                (base/tools/fm1_companion.py, as it is)
gear.py                   the MIDI ports, in a process of its own: the FM-1's, and the other instrument's
      | route.py          one channel to one other port. Outlet is the only way out there
      | take.py           the notes as a MIDI file

picture.py                lines in, what is known out. The same for live, recording and replay
replay.py                 an old session. Reads files, has no link
guide.py, guides/*.toml   steps, as data
metrics.py                what the numbers mean
tasks.py                  the checks, each in a process group of its own
```

Nothing below the first line knows about Textual, so `tests/workbench_test.py` runs with plain Python.

## What holds it together

- **One thread asks.** The screen puts jobs in (`station.do("read")`) and gets news by `post_message`, the one Textual call made from another thread. CoreMIDI tells the thread that came first what was plugged in, so that thread lists the ports, too.
- **The Guard is the only way out.** It lets the eight kinds of question through, and nothing else, except one exact packet allowed just before: the log, or one change. A mistake elsewhere ends in `Forbidden`, not on the FM-1.
- **A change is sent once.** `Client.set` asks again when no answer comes, so it isn't used. Every connection has a number (`epoch`); a change carries the one it was meant for, and before sending, the FM-1 is asked again who it is and what the value is.
- **Waits have an end.** Two seconds for an answer (two tries of one), ten for the simulator. A blocked question can't be cancelled, so `end()` lets it run out and takes no new one. If a driver never comes back, the program ends anyway; the log is on the disk line by line.
- **Reading and drawing are apart.** Every five seconds it asks, twice a second it draws.
- **Memory has an end.** 720 readings, 200 lines of news, 300 packets, 400 lines of a check. The log on the disk has all of it.
- **"None" isn't 0.** `Picture` gives None for what nobody saw, and the screen shows a dash or words.

## Notes to another instrument

Two ways out, and they never meet. Questions to the FM-1 go through the **Guard**, as before. Notes to another instrument go through an **Outlet**, which has a port of its own and lets through notes on one channel, the clock if it was chosen, and nothing else. SysEx is sorted out before either: it goes to whoever asked the question, never to a tap.

- **Who does what.** The MIDI library's thread puts a message in the route's queue and never sends. The route's own thread sends. The Station says begin and stop, and asks questions meanwhile as always. The screen only hands in jobs, except `quiet()`, which stops a route without waiting behind a question.
- **A Route ends once.** It has no way to begin again. A new one needs the button, and the number of the connection (`epoch`) the button was pressed for.
- **Notes are counted** by how often they were begun over there, before each is sent. An end for a note we didn't begin isn't sent. At the end each gets as many ends as it had beginnings. No "all notes off": others may play on that instrument.
- **The queue has an end:** 256, and the last 64 places are for the ends of notes. If even an end finds no room, everything we have on is ended. A note older than a quarter of a second isn't played.
- **Ports are looked at twice a second,** by their whole names. Sending to a port that is gone is no error on a Mac, so nothing else would tell.
  A port that goes and comes back within that half second isn't noticed, unless it's the FM-1's: Zoomies says "all notes off" when a USB connection begins, and that ends the route.
- **The FM-1 itself** holds back other messages while it sends an answer, so notes and answers can't get mixed up. What that costs in time on a real one isn't measured.

### On time

At first all of this was in the Workbench's own process. There a note waited whenever the screen was drawn. So the ports have a process of their own now, with no screen in it.

What a note took longer than on a direct connection between the same ports, 31 December 2026, one Mac that was busy with other things (load 7 to 15), macOS 26, Python 3.12, 20 seconds each, pages turned all the time:

| | As a rule | 99 of 100 under | Longest |
| --- | --- | --- | --- |
| In the Workbench's process | 0.1 ms | 165 ms | 174 ms |
| In its own | 0.1 ms | 21 ms | 99 ms |
| .. and without making new MIDI objects to look for ports | 0.1 ms | 0.7 ms | 0.7 ms |

Those are some 130 notes each, once. The last one again with nobody touching the pages was no better: 99 of 100 under 3.8 ms, the longest 8.5. So read them as sizes, not as promises. Under the same load single ticks still took 34 and 197 ms now and then, from sending to arriving. `tests/route_midi_test.py` measures it again. An ordinary computer promises nothing.

It has another use: if the Workbench is killed, its end of the line closes, and the notes still get their ends. If *that* process is killed, nobody can end them, and the Workbench says so.

### In a session's log

`route` (begun, ended, on already, still on, all notes off) with channel, port and counts, and `take` with the file's name. Never a note. An older recorder's `summary` leaves those lines out and counts them as not understood.

## A new number

The firmware names it, so it's in the Inspector already. To explain it, add a line to `KNOWN` in `metrics.py`, under its group and name: how it behaves, over what time, and words for the help. To put it on the Overview, add its name to the tuple in `draw_overview`. If it counts up, `counts_up` in `fm1_session.py` has to know, or a restart isn't noticed and gains aren't counted.

## A new guide

A new file in `guides/`, like `first-session.toml`:

```toml
title = "An hour by itself"
note = "Nobody touches it."
before = ["Switch off and on."]

[[step]]
title = "Leave it"
minutes = 60
do = "BIG ROOM. Keep the computer awake."
mark = "w"        # may be left out: a letter from MARKS in fm1_session.py
```

It is in the list the next time the Workbench starts. A mistake in it stops the start, with the step's number. A guide can only show and offer. It can't do anything to an FM-1, on purpose.

## A new check

A `Task` in `tasks.py`: a fixed list of words, what it needs, how long it takes. No line for a shell, and nothing typed goes into it.

## Versions

Everything is pinned in `tools/workbench/requirements.txt` (the screen) and `requirements-midi.txt` (the same MIDI libraries as `session.sh`). They are apart so that a MIDI library that won't install doesn't take the demo with it. `tools/workbench.sh` compares both files with what it last installed, and only then installs again. No firmware build uses any of it.

## Tests

| | |
| --- | --- |
| `python3 tests/workbench_test.py` | The backend: the guard, gaps, changes, replay, shutting down, killing. Also part of `tests/run_tests.sh` |
| `tools/workbench.sh --python tests/workbench_ui_test.py` | The screen, by keys and buttons. On a Mac also over real MIDI, to a pretend FM-1 on a port of its own |
| `python3 tests/route_test.py` | Notes to another instrument, and the MIDI file, with made-up ports and what the instrument really sends (`tests/midi_tape.c`). Also part of `tests/run_tests.sh` |
| `tools/workbench.sh --python tests/route_midi_test.py` | The same over a Mac's own MIDI, to a pretend synth, in real time. Under a minute. Not in GitHub's checks: there is no MIDI port |
| `tools/workbench.sh --python -m workbench.pretend` | That pretend FM-1, to try device mode by hand |
| `tools/workbench.sh --python -m workbench.pictures` | Makes the walkthrough's pictures again |

## Left out, on purpose

Test notes, changing notes or channels on the way, more than one route, putting files on an FM-1, pitch bend and controllers, installing. The recorder's `--package`, `--commit` and `--chip` aren't asked for here either: the summary says "not written down", and the command line still has them.

One thing was added to a session's files: `made_up` in `session.json`, and a line in the summary and the bundle's manifest that says so. Older sessions read as before.
