# The vibes

What each of the eight is for, how it is put together, and how to add one or make one better. On the branch of [the living band](LIVING-BAND.md) only, until that is merged.

> **Everything below about how a vibe sounds is what was meant.** Whoever wrote these profiles could not hear them. They were worked out from what the code does and checked with measurements.
> The directions are proposals too: nobody has approved them yet. What has been heard is in [the log](#what-has-been-heard).

## Who they are

| Vibe | What it's for | How it moves | Its sound | Space | The cats | How it develops | What would spoil it |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **BIG ROOM, SMALL CAT** | To feel small in something huge, and moved | 126. G always between the beats, everything leaning on the pulse | A long, wide line that sings while it's held | A large room, dotted echo, and all of it ducks with the beat | Everybody's up from the first bar. G never lands on the beat | Builds, climbs, and Mr. Pickles comes through | Being small, dry or timid |
| **BLACK FUR** | Weight. Something large is asleep | 78, felt in halves. Few notes | A low growl, over a bass that slides | Dark and low, not wide | G does the walking. Zed mostly keeps quiet | Hardly: a new phrase every other time | Sparkle, or hurry |
| **RUST CLAWS** | Trouble. A machine about to come apart | 104, uneven, hammered, some swing | Grit, and a clang that isn't in tune with itself | A short, hard room | Zed ticks and clanks. Mr. Pickles stamps his chords | Gets stuck, jerks loose | Politeness, or mush: the grit is meant, a blur isn't |
| **SUNBEAM** | An afternoon with nothing in it | 88, swung, a little late | A soft bell, round and plucked | A small, warm room | Everybody leans on everybody. Mr. Pickles plays round chords and lets go | Wanders and comes home | Tension, or a straight beat |
| **3 AM** | Being wide awake, alone | 108, but mostly gaps. The same short thought again, then nothing | One thin, hollow voice, close up | Almost none: one slap off the wall. Dry | Zed is the clock. G is a heartbeat. Mr. Pickles is hardly there | Obsesses. It never lands softly | A lush pad, or four on the floor |
| **TOY BOX** | To grin | 132, little hops, oom-pah, a new chord every bar | A music box: high, plucked, gone at once | Next to none | Zed runs into the next bar. Mr. Pickles plays the pah | Quick changes, runs, silly returns | Anything that hangs in the air |
| **RAINY WINDOW** | Staying in | 70. Long notes with room round them | Soft at the front, low, warm, and it stays | A big, dark room with long tails | Zed drips. G holds one note. Mr. Pickles hardly moves | So slowly you notice afterwards | Bounce, or a sharp edge |
| **LASER POINTER** | Not being able to stop | 138, straight sixteenths, one bar round and round | Narrow, resonant, snapped shut | Tight, near mono | G pulses under it. Zed joins late | The chord stays, and what changes is where it bites | A long note, or a rest |

**BIG ROOM against 3 AM.** Both were a wide saw over the same pad. Now one is wide, held, and never without its chords; the other is narrow, short, and has nothing under it. One breathes with the beat, the other
ticks. **TOY BOX against RAINY WINDOW.** One is all beginnings: high, plucked, a chord a bar. The other is all endings: low, slow to arrive, a chord for two bars or more.

**The one that's least sure is 3 AM.** *Alone* (close, dry, ticking) is in the build. *Weightless* (soft, far away, floating) is only on the listening page. It would sit nearer RAINY WINDOW.

## Listen for

| Vibe | The question |
| --- | --- |
| BIG ROOM | Do the first ten seconds feel large before anything has happened? Does the long note carry, or does it lie there? |
| BLACK FUR | Can you nod to it at half speed? Is there weight on a small speaker, or only on headphones? |
| RUST CLAWS | Is the clang a character, or a mistake? Would you leave it on for five minutes? |
| SUNBEAM | Does it lean back? Do the chords let go in time? |
| 3 AM | Are the gaps tense, or empty? Does the clock keep you there, or drive you out? |
| TOY BOX | Does it make you smile the third time? Is the top too sharp? |
| RAINY WINDOW | Would you read a book to it? Is it ever in a hurry? |
| LASER POINTER | Is it hypnotic after three minutes, or only the same? |

## Why they were alike

Measured on the build before (`5435f35`), with `tools/listen/apart.py`. One unit is as far as two seeds of the same vibe are from each other.

- **The band played much the same music in all of them.** There were four "feels" for eight vibes. With one seed, BIG ROOM, 3 AM and LASER POINTER had the same home tune, and all eight the same order of parts for the whole evening.
- **One pad for everybody**, with the same filter. Zed's bell and Pancake shared one shape. Four basses were nearly a sine.
- **No note was ever held.** The band planned how long each note was. MIDI got that; the FM-1's own voices only faded, all alike.

| BIG ROOM, 3 AM, TOY BOX and RAINY WINDOW, in the same key, tempo and mood | Before | Now |
| --- | --- | --- |
| The closest two, tone / time | BIG ROOM and 3 AM, 1.2 / 1.2 | BIG ROOM and RAINY WINDOW, 2.1 / 2.4 |
| All four **through BIG ROOM's sound**: clips taken for another vibe | 12 of 24 | 2 of 24 |

All eight as they come, on six seeds that weren't used while tuning: 48 of 48 clips are nearest their own vibe. **That says they differ. It doesn't say anybody will like it.** BIG ROOM and RUST CLAWS are still close in tone (1.0) and far
apart in time (2.5).

## How a vibe is put together

| What | Where | Rule |
| --- | --- | --- |
| Which one it is | `VIBE_*` in `app/vibes.h` | Written in every creation. Never moved, never used again; a new one goes at the end |
| Its name and colours | `VIBES[]` | Free to change |
| The order PRESETS goes in | `SHELF[]` | Free to change. Nothing else depends on it |
| Tempo, key, mood, swing, ZOOMIES, all the knobs, and the sound behind the knobs (`snd_vibe_t`) | `PROFILE[look][vibe]` | A **look**. A creation says which it was made with. A public one never changes |
| How the band behaves: rhythms, breath, shapes, who rests, G's figures, Zed's habits, chords held or played, touch | A row in `app/music/manners.h`, `MANNER_*` | A creation's mind says which. A public row never changes |
| What the player made of it | `set` in `app/app.c` | Only choosing a vibe, or a new tune in a sound you haven't touched, writes there |

The engine never asks which vibe it is. If a new one needs an `if`, what's missing is a field.

**Held notes.** A note now has a length inside too (`snd_note()`, `snd_bass()`), the same as over MIDI. LENGTH and TAIL still shape it. What the vibe adds is how much a note **stays** while it's held (`lead.hold`) and how firmly it's
**let go** (`lead.cut`). With both at 0 it sounds as it did before, and the first look has them at 0. SOFT delays the letting go, or a slow attack would leave nothing of a short note. No extra voices, no extra memory in the blocks.

**The knobs.** BRIGHT, FUZZY, BOUNCY and DREAMY start in the middle in every vibe, with room both ways. PRESETS chooses a world and sets the knobs once; MOOD changes the notes and nothing else; the knobs change the sound and nothing else.
No knob moves by itself.

## Making one better, or adding one

1. **Write its row in the table above first**, with what would spoil it. If you can't say how it differs from its nearest neighbour in one sentence, it isn't one yet.
2. **The manner.** Copy the nearest row in `manners.h` to the end, with a new `MANNER_*` in `band.h`. Until a build has been public you may change a row instead. Start with `gap`, `rest`, `touch` and the chords: they carry most of it.
3. **The profile.** Before a release: change its row in the newest look. After: add a look (`NLOOKS`, `SAVE_LOOKS`, `LOOK_NOW`), with all eight in it. For a new vibe: a `VIBE_*` at the end, `VIBES`, `SHELF`, a row in **every** look
   (older ones can repeat the newest), `SAVE_VIBES`, and its corner of the room in `app/ui/room.h`.
4. **Loudness last.** Render it and set `trim` until it's within 1 LU of the others (about −17 LUFS):
   ```bash
   tools/listen/make.sh
   ```
   `app/build/listen/levels.md` has every clip. The limiter should be at work 0% of the time as it comes.
5. **Is it another one?** `python3 tools/listen/apart.py A=a1.wav,a2.wav,... B=b1.wav,...`, six seeds each, then again at one key, tempo and mood (`render key= bpm= mood= swing=`). Under 1.5 in both numbers, somebody will call them the same.
6. **Is it still itself after ten minutes?** Give it a line in `stays_itself()` in `tests/band_test.c`.
7. `./tests/run_tests.sh`. It checks that the tables are whole and in bounds, both ends of every knob, that held notes hold and everything stops, and that the first look plays what it always did.
8. **Then let somebody hear it**, without the names, on seeds nobody chose. Write what they said below. Numbers don't get a vibe into a release.

## What has been heard

| When | Build | Who | What they said |
| --- | --- | --- | --- |
| 2026-12-30 | `5435f35`, before this | Nicholas | "Worlds better", most results feel unique. 3 AM, TOY BOX and RAINY WINDOW too alike. Not proud of the sounds yet |
| | This one | Nobody yet | |

## Still open

- Whether any of it is attractive. That takes ears.
- A real FM-1: load, stacks, and how it sounds on its own speaker. [The measuring evening](FM1-MEASURING.md) has the steps.
- RAINY WINDOW gets very quiet while you dive (−37 dB, the others −23 to −32).
