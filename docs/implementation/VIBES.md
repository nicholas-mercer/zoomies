# The vibes

> **History.** How each place *plays* is described here as the living band did it. On this branch that comes from `app/music/worlds.h`, and the looks are gone: the sounds are those of the last one.

What each of the eight is for, how it is put together, and how to add one or make one better. On the branch of [the living band](LIVING-BAND.md) only, until that is merged.

> **Everything below about how a vibe sounds is what was meant.** Whoever wrote these profiles could not hear them. They were worked out from what the code does and checked with measurements.
> The directions of the four worlds below are Nicholas's; whether the build gets there is not known. What has been heard is in [the log](#what-has-been-heard).

## The four worlds

The third look (`LOOK_WORLDS`). Each is one plan for sound, playing, cats and room together.

**The fourth look (`LOOK_WHOLE`) changes one thing: where the tune is G's, it is the same tune in every key.** The rule: *when G carries the tune, turning KEY moves all of it by the same amount. No note goes up or down an octave by itself.*

- **What was wrong.** `low()` in `music.c` lifts a bass note under 33 by an octave, one note at a time. That's right for a bass under somebody else's tune. G's tune turns around the key's low root, which is 31 in G and 32 in G♯, so about four notes in ten jumped,
  and one step in four went the other way. In A, the vibe's own key, it was 7 in 100: the ones that dip under home.
- **What's meant to be there and stays:** the height the tune is written at (`DIM_REG`), the notes it is fitted to the chords with, the weight on the one, and his last word, now below home when it says "the bottom drops out".
- **How:** the manner has `.whole`, and then `g_note()` plays what the page says. The bass voice and MIDI both get that. Every other bass, in every vibe, still goes through `low()`.
- **How low:** 22 at the lowest in 12 keys, 5 moods and 12 seeds, some far from home; 19 can happen. G and G♯ are now the lowest keys, just under A, and not two of the highest.
- **The way not taken:** all of it an octave up in G and G♯. Easier to hear on a small speaker, but then the two lowest keys are the two highest and he isn't under the sofa any more. `sh tools/listen/line.sh` makes both, and what was there before.
- **Not changed, and known:** a walking bass that isn't the tune can still jump at 33, in any vibe.

| | **BIG ROOM, SMALL CAT** | **3 AM** | **UNDER THE SOFA** (working name) | **RAINY WINDOW** |
| --- | --- | --- | --- | --- |
| Feeling | Dance alone, and feel it | A small creative moment, late: warm, curious, a little lonely | Heavy and strange, and you want to go nearer | Staying in. **Protected: he likes it as it is** |
| G's part | Rolls between the beats and pulls forward | Sways; two bars that say a thing and turn it over | **He has the tune.** Short ones, long ones that open, then nothing | One long note |
| Tune and chords | A line with body; chords wide and slow to open | A soft, damped, hollow key; short warm chords | Something small answers from far off, or doesn't dare | Slow to arrive, long to leave |
| Rhythm | 124, straight, everything leaning on the pulse | 94, swung a little, small syncopations, gaps | 92, swung and dragging, a trip into the strong beats | 70, hardly any |
| Harmony | Moody, F, open voicings | Midnight, E♭, sevenths | Spooky, A, rare light | Cozy, B♭ |
| Development | Tension, a landing, something new after it, home | Another go at the same idea: replies, dressed up, left hanging | He leads, rests, and the room has it for a phrase | So slowly you notice afterwards |
| Space | Wide and deep, moves with the pulse; the bass stays in the middle | Close, some depth | Close and dark; only the upper part of his voice goes out into the room | Big and dark |
| Loudness | Room left for the landings | Soft, accents that mean something | Weight from the middle of his voice, not from more sub | Quiet on purpose, never gone |
| The room | Nested frames that open with each new chord, light at the far end, a floor that glows with his notes | A lamp, a window that answers Zed, a clock a minute further each chapter | From the floor: the sofa gives and his shadow swells with his notes, eyes open while he means it | Slower rain; Zed's drip lands on the sill |
| What would spoil it | A wall of sound, a build that is only louder, beams | Tape hiss, wrong notes on purpose, a drum loop; being SUNBEAM | Another dark preset; a sub nobody can hear; horror | Bounce, a sharp edge, or anybody improving it |

**The nearest neighbours.** SUNBEAM leans back and lets its chords ring; 3 AM leans in, plays short, and answers itself. BLACK FUR sleeps, RUST CLAWS breaks, LASER POINTER can't stop; UNDER THE SOFA **speaks**: it is the only one where the bass has the tune.

**Other names for UNDER THE SOFA:** TWO GREEN EYES, HEAVY PAWS. The name is one string in `VIBES[]`; nothing is saved by it.

**TOY BOX** left the shelf in this look. It keeps its number (5), its sound and its name: one kept from before is still TOY BOX, and in an older look its shelf still has it. The new one is number 8, so neither can be taken for the other.

## All of them, as the second look had them

What the four above were before, and what the other four still are. **The rows for BIG ROOM and 3 AM are history**: `LOOK_OWN` keeps them for tunes made then.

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

## Listen for

| Vibe | The question |
| --- | --- |
| BIG ROOM | Do you want to move before the first landing? Is it large, or only wide? |
| BLACK FUR | Can you nod to it at half speed? Is there weight on a small speaker, or only on headphones? |
| RUST CLAWS | Is the clang a character, or a mistake? Would you leave it on for five minutes? |
| SUNBEAM | Does it lean back? Do the chords let go in time? |
| 3 AM | Is it somebody making something, or background? Could you take it for SUNBEAM? |
| UNDER THE SOFA | Would you hum what G plays? On a small speaker too? Is it a character, or only dark? |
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

The third look, on six seeds that weren't used while tuning: 48 of 48 clips are nearest their own world, as they come and also with one key, tempo, mood and swing for all.
As they come, 3 AM is 1.7 / 1.3 from SUNBEAM (tone / time). With key, tempo, mood and swing taken away it is 1.0 / 1.1: **those two are still the pair to listen to.** (A first try was at 0.9 / 0.8, so 3 AM got a shorter, hollower key.)
UNDER THE SOFA is nearest to RUST CLAWS in tone (1.1, but 3.1 in time) and to BLACK FUR in time (0.9, but 3.5 in tone).

## How a vibe is put together

| What | Where | Rule |
| --- | --- | --- |
| Which one it is | `VIBE_*` in `app/vibes.h` | Written in every creation. Never moved, never used again; a new one goes at the end |
| Its name and colours | `VIBES[]` | Free to change |
| The order PRESETS goes in, and which eight | `SHELF[look][]` | The newest look's is free to change. A vibe can leave it and still open |
| Tempo, key, mood, swing, ZOOMIES, all the knobs, and the sound behind the knobs (`snd_vibe_t`) | `PROFILE[look][vibe]` | A **look**. A creation says which it was made with. A public one never changes |
| How the band behaves: rhythms, breath, shapes, who rests, G's figures, Zed's habits, chords held or played, touch | A row in `app/music/manners.h`, `MANNER_*` | A creation's mind says which. A public row never changes |
| What the player made of it | `set` in `app/app.c` | Only choosing a vibe, or a new tune in a sound you haven't touched, writes there |

The engine never asks which vibe it is. If a new one needs an `if`, what's missing is a field.

**Held notes.** A note now has a length inside too (`snd_note()`, `snd_bass()`), the same as over MIDI. LENGTH and TAIL still shape it. What the vibe adds is how much a note **stays** while it's held (`lead.hold`) and how firmly it's
**let go** (`lead.cut`). With both at 0 it sounds as it did before, and the first look has them at 0. SOFT delays the letting go, or a slow attack would leave nothing of a short note. No extra voices, no extra memory in the blocks.

**G's voice** (`snd_vibe_t.voice`, `bass_voice()` in `app/sound/sound.c`). New in the third look, and 0 for everybody else. G was one oscillator and a filter: turned up, he was only louder and lower. For a tune he needs an upper half.
So: two saws a little apart (`twin`), a mouth that opens while a note is held (`talk`) and so not on a short one, a start from below (`scoop`), and a soft clip (`drive`), all over a clean low sine that stays in the middle and is never driven.
`room` sends some of the upper half, never the sine, to the echoes. FUZZY pushes the clip, BOUNCY shortens him and sharpens the start. It replaces his old code for a note, it isn't added to it. On one Mac a block with G in it took 14.8 µs with the voice and 15.3 with the old one: no dearer *there*. The FM-1 is unmeasured.

**`deep`** is how far DIVE closes the filter. RAINY WINDOW starts so dark that the usual 4.2 octaves nearly silenced it (−36 dB). With 2.4 it is −25, the others −19 to −22. Nothing else in it changed.

**Three more ways to play** (`manners.h`), which over MIDI are heard too: `front` gives the tune to G; `slur` ties or shortens his longer notes; `pair` makes his second bar another figure. And one bass part (rolls) and two for Zed (replies in the longest gap; plucks).

**The room moves with what was played.** `heard()` in `app/ui/heard.h` looks in the main loop's own copy of the music for G's and Zed's last notes and the last chord: at most 32 steps, once a strip, nothing in the audio interrupt. `seen_as_heard()` in
`tests/band_test.c` checks that it agrees with what was played, tick for tick.

**The knobs.** BRIGHT, FUZZY, BOUNCY and DREAMY start in the middle in every vibe, with room both ways. PRESETS chooses a world and sets the knobs once; MOOD changes the notes and nothing else; the knobs change the sound and nothing else.
No knob moves by itself. FUZZY does little below 25: it takes away what grit there is, and then there is none.

## Making one better, or adding one

1. **Write its row in the table above first**, with what would spoil it. If you can't say how it differs from its nearest neighbour in one sentence, it isn't one yet.
2. **The manner.** Copy the nearest row in `manners.h` to the end, with a new `MANNER_*` in `band.h`. Until a build has been public you may change a row instead. Start with `gap`, `rest`, `touch` and the chords: they carry most of it.
3. **The profile.** Before a release: change its row in the newest look. After: add a look (`NLOOKS`, `SAVE_LOOKS`, `LOOK_NOW`), with a row for each vibe that changes; the rest fall back to the look before. For a new vibe: a `VIBE_*` at the end, `VIBES`, the newest look's `SHELF`, a row in the newest look,
   `SAVE_VIBES`, and its corner of the room in `app/ui/room.h`.
4. **Loudness last.** Render it and set `trim` until it's within 1 LU of the others (about −17 LUFS):
   ```bash
   tools/listen/make.sh
   ```
   `app/build/listen/levels.md` has every clip. The limiter should be at work 0% of the time as it comes.
5. **Is it another one?** `python3 tools/listen/apart.py A=a1.wav,a2.wav,... B=b1.wav,...`, six seeds each, then again at one key, tempo and mood (`render key= bpm= mood= swing=`). Under 1.5 in both numbers, somebody will call them the same.
6. **Is it still itself after ten minutes?** Give it a line in `stays_itself()` in `tests/band_test.c`.
7. `./tests/run_tests.sh`. It checks that the tables are whole and in bounds, both ends of every knob, that held notes hold and everything stops, and that the first three looks play what they always did.
8. **Then let somebody hear it**, without the names, on seeds nobody chose. Write what they said below. Numbers don't get a vibe into a release.

## What has been heard

| When | Build | Who | What they said |
| --- | --- | --- | --- |
| 2026-12-30 | `5435f35`, before this | Nicholas | "Worlds better", most results feel unique. 3 AM, TOY BOX and RAINY WINDOW too alike. Not proud of the sounds yet |
| 2026-12-30 | `d8de7c0`, the second look | Nicholas | "The new demos sound much better and more distinct. This is a major improvement worth preserving." RAINY WINDOW: likes it already. 3 AM and TOY BOX: other directions wanted |
| 2026-12-30 | `44c47f9`, the third look, on a computer | Nicholas | "They sound better, and there will be further tweaks." Which ones isn't said yet. An FM-1 is next: [the afternoon](DEVICE-AUDITION.md) |
| | The fourth look: G's tune whole in every key | Nobody yet | |

## Still open

- Whether any of it is attractive. That takes ears.
- A real FM-1: load, stacks, and how it sounds on its own speaker. [The measuring evening](FM1-MEASURING.md) has the steps.
- Whether UNDER THE SOFA is its name.
- The picture and the sound together: still pictures and a test say they agree, nobody has watched it with sound.
