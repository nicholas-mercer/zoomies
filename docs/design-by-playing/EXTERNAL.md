# Zoomies with other instruments

Who plays on which channel, how to give one pet to another synth, how to record all four, and how to stop. The [MicroFreak](#a-microfreak) is the example here because the owner has one. Any synth or DAW that takes notes over MIDI should do.

**What is known, and what isn't:** all of this has been tested with the instrument's own code and with made-up ports on a Mac. **Nobody has yet tried it with a real DAW, a real synth or a real FM-1.** The [table](#five-ways-to-use-it) says which is which, and there is a [ten-minute test](#ten-minutes-with-a-real-one) to change that.

## Who is on which channel

| Channel | Who | Usually | In UNDER THE SOFA |
| --- | --- | --- | --- |
| 1 | Pancake, and your yarn | The tune | Short answers to G |
| 2 | Zed | High sparkles | The same |
| 3 | G | The bass | **The tune, down low** |
| 4 | Mr. Pickles | The chords | The same |

**Notes go out over USB, to a computer.** The FM-1's MIDI jack is an input ([FM-1 manual](https://m.media-amazon.com/images/I/A1WOydif9HL.pdf), p. 11). A USB cable straight from the FM-1 to a synth does nothing: both wait for a computer. So a computer sits in the middle.

**What goes out:** which note, how hard, how long, and a clock. **Not** Zoomies' sound, its slides and growls, PAWS ON, or the knobs. The other instrument plays the same notes with its own sound.

## One pet on another synth

Use the [Workbench](../workbench/README.md) if no DAW is open. With a DAW open, let the DAW do it ([below](#the-workbench-or-a-daw)).

1. Connect the FM-1 and the synth to the computer. Set the synth to listen on the pet's channel, and nothing else: **1** for Pancake.
2. Close the Play page and the DAW. `./tools/workbench.sh`, and choose the FM-1.
3. Press `6`. Choose whose notes, and where to. **Nothing is sent yet.**

![Chosen, and not sending](../workbench/img/gear-off.svg)

4. Turn the synth down, and press **Start sending**. The top line says SENDING on every page.

![Sending](../workbench/img/gear-on.svg)

5. **`x` stops it**, from any page. Each note that is on over there gets its end.

![Stopped](../workbench/img/gear-stopped.svg)

(The pictures are made up: there is no FM-1 and no MicroFreak behind them.)

**It never starts by itself.** Not when the Workbench starts, not after a cable was out, not when another synth is plugged in. It stops when you quit, when either port goes, and when two ports have the same name.

**The clock** is a switch of its own, off to begin with. Switch it on if the synth's arpeggiator or sequencer should keep time. The clock is the FM-1's own, passed on as it comes. If you begin in the middle of a song the synth gets ticks but no Start: press PLAY twice on the FM-1, and Start comes on the next bar. While the FM-1 follows another clock, or naps, it sends none.

### If a note hangs

- **You pressed `x`, quit, or pulled the FM-1's cable:** it shouldn't. If it does, that is a fault: please [write it down](#write-it-down).
- **You pulled the synth's cable:** it can. Nothing can reach a synth that isn't there, and the Workbench says so. Switch the synth off and on. Or plug it in, choose it, and press **All notes off there**: it asks first, because it ends everything on that channel, whoever plays it.

### Loops

Notes go **one way**: from the FM-1 to the synth. The Workbench won't offer the FM-1's own port, or anything else that looks like an FM-1. It can't see further than that. If a DAW listens to the synth and plays to the FM-1, that is a loop, and nothing here can know.

On the FM-1, leave "notes in" at **the jack only**, as it comes (hold FX on any page but PAWS ON to change it). Then nothing the computer sends back counts as a note.

## All four in a DAW

1. Close the Workbench and the Play page. FM-1 on USB, DAW open.
2. Make four MIDI tracks. Each takes its notes from the FM-1's port, one channel each: 1, 2, 3, 4.
3. Give each a sound, or none. No track should send MIDI **to** the FM-1.
4. Decide who keeps time (next part), arm all four, record, and press PLAY on the FM-1.
5. Stop the FM-1 first, then the DAW. Then every note has its end in the recording.

**In Ableton Live 12:** in a track's In/Out section, choose the FM-1 under "MIDI From" and the channel in the chooser below it ([manual, 18](https://www.ableton.com/en/live-manual/12/routing-and-i-o/)). The port needs its Track switch on in the Tempo & MIDI settings.
Other DAWs have the same two choices, port and channel, under other names. We haven't checked theirs, so there are no menu paths for them here.

**Who keeps time?**

| | How | |
| --- | --- | --- |
| The DAW leads | The DAW sends clock to the FM-1. In Live: the Sync switch of its *output* port ([38.3.1](https://www.ableton.com/en/live-manual/12/synchronizing-with-link-tempo-follower-and-midi/)) | The notes fall on the DAW's grid, nearly. Zoomies steers towards the beat and doesn't jump. TEMPO does nothing meanwhile |
| Zoomies leads | The DAW follows. In Live: Sync on the *input* port, then the External Sync toggle (38.3.2) | Whether your DAW writes that tempo down depends on the DAW |
| Nobody | Just record | Right in time, but not on the DAW's grid |

Only one of the two. If each follows the other, neither knows the tempo.

### Without a DAW: a MIDI file

On the Workbench's page 6, **Write the notes to a MIDI file**. It works with and without sending. Files go to `sessions/midi/`, one track for each pet.

- **When it was heard, to the millisecond, not moved to a grid.** The file says 120, and one beat is 500 ticks, so that a tick is a millisecond. That is a ruler, not the tune's tempo, which isn't in the file: working it out from the clock would be a guess. Your DAW should keep the lengths as they are: no warping. To line it up, move the DAW's tempo to the BPM the FM-1 shows.
- **Begun in the middle:** a note that was already on is left out. **Ended in the middle**, or a cable out: what is on gets its end there. Both are counted and said.
- Start and Stop are markers in it. It is written every ten seconds, so a crash costs ten seconds at most.
- It is not the session's log. That one never has your notes, and doesn't go into the file. The MIDI file doesn't go into a zip to share.

## A keyboard, or a drum machine, into the FM-1

**A clock** may come in at the jack or over USB. Zoomies follows its tempo, Start, Stop and Continue. With two clocks, the first one leads. When it stops coming, Zoomies plays on after a second, at the same tempo, and then sends its own clock again.

**Notes** come in at the jack, and over USB only if you say so (hold FX). They are yarn, like the white keys, but **not in everything**:

| | White keys | A keyboard outside |
| --- | --- | --- |
| Which note | The scale's own | Moved to the nearest one in the scale |
| How hard | Always the same | As you play it |
| How long you hold it | | Doesn't matter: a ball of yarn has its own length |
| How many | | Eight each half second. One keyboard at a time, until it has been quiet for two seconds |
| Channel 10 | | Left out: drums |
| Pedals, wheels, pressure, programs | | Read and dropped |
| When the band naps | | Doesn't wake it |

A phrase played twice in the same rhythm becomes the tune, from either.

## The Workbench, or a DAW?

| | The Workbench | A DAW |
| --- | --- | --- |
| Good for | One pet on one synth, now. A MIDI file. Finding out what goes wrong | Everything else: four parts, several synths, sounds, effects |
| Changes | Nothing: the same channel, note and strength | Whatever you like |
| Never hands on | SysEx, controllers, pitch, other channels | Depends on the DAW |
| Stops | When either end goes. You start it again | Depends on the DAW |

**One of the two should have the FM-1, not both.** On a Mac several programs can open the same port. Then notes may arrive twice, and answers to the Workbench's questions go astray. On other systems the second one may not get in at all. The Workbench can't see who else is there.

## A MicroFreak

From [Arturia's manual, 5.0.1](https://dl.arturia.net/products/microfreak/manual/microfreak_Manual_5_0_1_EN.pdf), printed page numbers. Read, not tried.

| On the MicroFreak | Set it to | Why |
| --- | --- | --- |
| Utility > MIDI > Input chan (p. 96, 120) | The pet's channel | "All" would work too, but takes everybody's notes |
| Utility > Sync > Source (p. 96) | Int for notes only. USB if you send the clock | |
| Utility > MIDI > Local (p. 96) | On, as it comes | Off, its own keys are silent |
| Utility > Preset > Velo Amp Mod (p. 67) | About 5 | So that accents are heard. That it goes for notes from outside too is worked out, not read |

**It is one sound.** One preset, one channel or all. Its four paraphonic voices can play Mr. Pickles' chords (channel 4). All four pets into it at once is a heap, not a band.

## Five ways to use it

What "tested" means is in the columns. An empty promise would be worse than a gap.

| | The instrument's own code | Over a Mac's MIDI, made-up ports | A real program | Real gear |
| --- | --- | --- | --- | --- |
| 1. A DAW records four parts | Every note ends, none begins twice, channels apart, an even clock, one Start and one Stop, in all nine places (`route_test.py`). Slow and unplugged computers (`midi_test.c`) | Four tracks written to a file and read by another library (`route_midi_test.py`) | **Not tried** in any DAW | Pending |
| 2. A DAW leads | Tempos 40 to 240, late ticks, Start, Stop, Continue, a second clock, a lost clock, none sent back (`midi_test.c`, `clock.txt`) | Not tried: it would need a real FM-1 | **Not tried** | Pending |
| 3. A drum machine leads | The same code, jack or USB (`midi_test.c`, `clock.txt`) | Can't be: it's the jack | | Pending |
| 4. A keyboard adds notes and phrases | Jack, USB, whose, how many, twice is a tune, held notes, storms, echoes (`midi_test.c`, `visitors.txt`) | Not tried: it would need a real FM-1 | | Pending |
| 5. One pet on another synth | Every message of each channel, once and in order, from the instrument's own code. Repeats, a stuck port, a broken one, both cables, twins (`route_test.py`) | The same while the Workbench reads its numbers. Either end gone, the Workbench killed (`route_midi_test.py`) | The Workbench itself | Pending |

**Computers:** macOS, with made-up ports. The logic also runs on Ubuntu in GitHub's checks, where there is no MIDI port. Linux with real ports, and Windows: not tried.

**How long the Workbench keeps a note:** 0.1 to 0.2 ms more than a direct connection, as a rule, on one Mac. Under heavy load now and then more ([the numbers](../workbench/ARCHITECTURE.md#on-time)). It is an ordinary program on an ordinary computer, so there is no promise. Cables, drivers and the synth come on top.

## Ten minutes with a real one

With a MicroFreak, or any synth with USB. Close the Play page and the DAW. Turn the synth down first.

1. The synth listens on channel **1**. FM-1 in SUNBEAM, playing.
2. `./tools/workbench.sh`, choose the FM-1, `2`, name it `other-gear`, "No steps", **Start recording**.
3. `6`. Pancake, and the synth's port. **Is the synth still silent?** It should be.
4. **Start sending.** Is it the same tune, in time? Listen for a minute.
5. `x` while a note sounds. Does it end?
6. **Start sending** again. Pull the **FM-1's** cable while it plays. Does the synth go quiet within a second or so? Cable in: does it **stay** quiet until you press Start sending?
7. The same with the **synth's** cable. Does the Workbench say that a note may hang? Did one?
8. Channel **4**, on both. Do the chords begin and end together?
9. **Write the notes to a MIDI file**, half a minute, stop. Open it in a DAW, if you have one: four tracks, right notes?
10. **Stop recording**, read the summary. It has a table of what was sent.

### Write it down

| Date, version | Synth, computer | Which step went wrong, or "all fine" | What it did |
| --- | --- | --- | --- |
| | | | |

If something went wrong: on the Workbench's page 5, **Zip to share**. It has the times, the counts and the port's name, and never the notes.
