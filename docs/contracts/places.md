# Places: what a vibe is, and what belongs to it

A place (the screen and the code call it a vibe) is a starting point: colours, a sound behind the knobs, where every knob starts, and the kinds of tune that get made there. Nine exist. PRESETS goes round eight of them.

## Four things that are easy to blur

| | What it is | Where it lives | Who can change it | Saved? |
|---|---|---|---|---|
| **A place** | A starting point: its colours, the hidden half of its sound, the habits of its music, and where every knob starts | `app/vibes.h` and `app/music/worlds.h`, one row each, in the firmware | Only a new firmware | Only its number, in every creation |
| **A sound recipe** | The 28 sound knobs, as numbers 0 to 100. Nothing else | A small JSON file made by the website (`.zoomies-sound`) | The player, by turning knobs or putting a recipe on | Not by itself. Its numbers are part of a creation |
| **A creation** | The whole musical state: the four patterns, the seed, the tune they learned from you, tempo, key, mood, swing, octave, the place, and all 32 knobs | 238 bytes: what plays, sixteen boxes, a `.zoomies` file, a link | The player, by playing | Yes. It is the only thing the FM-1 saves |
| **A recording** | Audio that was heard | A WAV from the website, or USB audio into a computer | Nobody: it is done | Never on the FM-1 |

A place is not a preset: two creations in the same place can sound nothing alike. A recipe is not a creation: it has no notes. A creation is not a recording: it plays on, and differently if it isn't caught.

## How a place is put together

| What | Where | Rule |
| --- | --- | --- |
| Which one it is | `VIBE_*` in `app/vibes.h` | Written in every creation. Never moved, never used again. A new one goes at the end |
| Its name and colours | `VIBES[]` | Free to change. Nothing is saved by name |
| Which eight PRESETS goes through, and in what order | `SHELF[]` | Free to change. A place can leave the shelf and its creations still open |
| Tempo, key, mood, swing, liveliness, where all 32 knobs start, and the sound behind the knobs (`snd_vibe_t`) | `PROFILE[vibe]` | Changing a row changes how kept creations from that place sound. That is a decision each time, never a side effect (see [the sound](sound.md)) |
| What kinds of tune are made there: rhythms, lengths, what G, Zed and Mr. Pickles may do, the groove | A row of `WORLD[]` in `app/music/worlds.h`, in the same order | Only tunes made afterwards change. A kept tune has its notes in it |
| Its corner of the room | `app/ui/room.h` | Free to change |
| What the player made of it | `set` in `app/app.c` | Only choosing a place, or a new tune in a sound you haven't touched, writes there |

The engine never asks which place it is. If a new one seems to need an `if`, what's missing is a field in one of the two tables.

**TOY BOX** is number 5 and off the shelf. It keeps its number, its sound and its name, so a creation kept there still opens as TOY BOX. UNDER THE SOFA, number 8, has its slot on the shelf. It is the only place where G has the tune: `led` in its `WORLD` row.

**The knobs.** BRIGHT, FUZZY, BOUNCY and DREAMY start in the middle in every place, with room both ways. PRESETS chooses a place and sets the knobs once; MOOD changes the notes and nothing else; the knobs change the sound and nothing else. No knob moves by itself.

## The hidden half, and why a recipe stays in its place

What you hear is the place's hidden sound (`snd_vibe_t`: what Pancake and Zed are made of, G's voice, how the chords sit, how dark the room's walls are) with the knobs moving around it. The same 28 numbers in another place are another sound. And the place is one number for two things: it picks the hidden sound *and* the music's habits. So there is no way to carry a place's hidden sound to another place's music without changing how the tune behaves.

That is why a recipe is put on only in the place it was made in. Carrying a sound across places would need a second number in every creation, and the format has no spare byte (238 of 238): that is a new save version with a migration.

## Changing one, or adding one

1. Say in one sentence how it differs from its nearest neighbour. If you can't, it isn't one yet.
2. **Changing:** edit its `PROFILE` row for the sound and its `WORLD` row for the tunes. A changed `PROFILE` row changes what people's kept creations sound like, so say so in the pull request, and use `python3 tools/lab/steady.py <tag> now` to show which places changed and that the others didn't by a sample.
3. **Adding:** a `VIBE_*` at the end, then `VIBES[]`, `PROFILE[]`, a `WORLD[]` row, `SAVE_VIBES` in `app/save/creation.h` (a static assert in `app/play.h` holds the two together), its corner in `app/ui/room.h`, and a slot in `SHELF[]` if it should be on the shelf. An older Zoomies refuses a creation from a place it doesn't know, by its own list (`app/load.h`).
4. **Loudness last.** `python3 tools/lab/lab.py quick` measures every place; a new one should sit with the others and leave the limiter alone.
5. `./tests/run_tests.sh`. It checks that the tables are whole and in bounds, both ends of every knob, that held notes hold and everything stops.
6. Then let somebody hear it, on seeds nobody chose. Numbers don't get a place into a release.

`app/trial.h` holds compile-time switches from when the newer sounds and gestures were tried beside the old ones. Their defaults are the released instrument; a build with any of them changed is not.
