# What is what

Four things that are easy to blur. The code keeps them apart already; this page says where.

| | What it is | Where it lives | Who can change it | Saved? |
|---|---|---|---|---|
| **A place** (a world, a vibe) | A starting point: its colours, the hidden half of its sound, the habits of its music, and where every knob starts | `app/vibes.h`, one row each, in the firmware | Nobody but a new firmware | Only its number, `vibe`, in every creation |
| **A sound recipe** | The 28 sound knobs, as numbers 0 to 100. Nothing else | A small JSON file made by the website | The player, by turning knobs, or by putting a recipe on | Not by itself. Its numbers are part of a creation |
| **A creation** | The whole musical state: the four patterns, the seed, what Pancake learned, tempo, key, mood, swing, octave, the place, and all 32 knobs | 238 bytes: what plays, sixteen boxes, a `.zoomies` file, a link | The player, by playing | Yes: this is the only thing the FM-1 saves |
| **A recording** | Audio that was heard | A WAV from the website, or USB audio into a computer | Nobody: it is done | Never on the FM-1 |

A place is not a preset: two creations in the same place can sound nothing alike. A recipe is not a creation: it has no notes. A creation is not a recording: it plays
on, and differently if it isn't caught.

## The hidden half, and why a recipe stays in its place

What you hear is the place's hidden sound (`snd_vibe_t`: what Pancake and Zed are made of, G's voice, how the chords sit, how dark the room's walls are) with the knobs
moving around it. The same 28 numbers in another place are another sound. And `vibe` is one number for two things: it picks the hidden sound *and* the music's habits
(`mus.feel`, `app/music/worlds.h`). So there is no way today to carry a place's hidden sound to another place's music without changing the tune's behaviour.

That is why a recipe is put on only in the place it was made in. Carrying a sound across places would need a second number in every creation, "whose sound", beside
"whose music". The format has no spare byte (238 of 238), so that is a new save version with a migration, which this sprint was told not to do. It is a decision for the
owner, not a small change: see "Not done" in [RECIPES.md](RECIPES.md).

## Who owns what while it plays

- **The audio interrupt** owns the music (`mus`, `app/play.h`) and everything inside `app/sound/sound.c`: voices, echo, room, limiter, and the two new gestures' state.
- **The second core** renders four of the six voices inside `snd_render`, and owns nothing.
- **The main loop** owns the screen, the keys, the knobs as the player set them (`set`, a `creation_t`), undo, and flash. It tells the interrupt things through a queue
  (`play_ask`), hands over a whole creation at once (`play_become`), and says how far a hand is down on PAWS ON (`snd_lean`). It never reaches into the sound.
- **Flash** is written by the main loop only, and a save dips the audio for a moment. Nothing in this sprint saves anything new or more often.

## One saved creation, followed through

1. The main loop keeps `set`. A knob writes `set.p[i]` and calls `snd_set`; a note thrown reaches the music through `play_ask`.
2. To save, it takes the music as it is now (`play_look`), folds it into a `creation_t`, and writes 238 bytes little end first with a version (5), an engine (3) and a
   CRC-32 (`app/save/creation.c`). A box is that plus a byte; "your place" is that plus a few preferences.
3. To a computer it is file 0 of the companion protocol: 250 bytes, the same ones. The website asks the instrument's own code what is in them (`app/web.c`, compiled
   into the browser version only), so no page has a second reader that could disagree.
4. Coming back, the bytes are checked whole before any is used. File 0 means "play this now": the one before is kept for HOME, and the creation is handed to the
   interrupt in one piece.
5. A PAWS ON gesture, old or new, is in none of this. It moves what is heard, never `set`, and a creation read while a hand is down is the knobs' creation to the byte
   (`tests/timed_test.py`, `tests/trial_test.py`).

## Budgets

Numbers for the FM-1 are the build's own; none was measured on a device in this sprint. See the table in [README.md](README.md).

| | Limit | Used by `main` | Left |
|---|---|---|---|
| App slot in flash | 581,564 B | 242,732 B image | 338,832 B |
| RAM for code | 32,768 B | 3,668 B | 29,100 B |
| RAM, data and bss | 98,304 B | 51,056 B | 47,248 B |
| Pool | 344,064 B | 264,460 B | 79,604 B |
| A creation | 238 B | 238 B | 0 |
| Kept in flash | your place, and sixteen boxes in one 3,840 B object | all of it | 0 |

Time is the tighter budget and the one a computer can't tell: a block is 256 frames, 5.8 ms, and above 88% of that the instrument plays a note fewer for a while
(`app/load.h`). The simulator's load is the computer's, not an FM-1's. `tools/lab/steady.py` holds the load still so that two builds can be compared note for note;
`tools/measuring_build.py` and `tools/trial/build.py --measuring` make packages that time themselves on the real thing.

What this sprint kept to: one synthesis architecture, no change to how notes are made, no new page on the FM-1, one new small section on the website, no change to the
save format, two gestures kept of two built, one new algorithm (SNAG's), no new buffer.
