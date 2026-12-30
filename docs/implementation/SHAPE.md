# The shape of the music, in numbers

> **History.** These are numbers of the loop and the living band, which this branch doesn't have any more. `shape_test` went with them. The new ones: [the handoff](../design-by-playing/HANDOFF.md).

Printed by `app/build/sound/shape_test report` (built by `./tests/run_tests.sh`). The same every time. Host only: it reads the events, it doesn't
listen. The numbers say what happens, never whether it's good.

**Three things to know before reading them** (corrected 2026-12-30):

- "Alike" counts the steps of 32 where the tune does the same, **and two rests are the same**. A tune with five notes in two bars is alike in some 25 of 32 steps
  whatever it plays. In brackets is the honest one: only the steps where at least one of the two has a note. It goes by the name of the note (not its octave, length or
  loudness) and only by the tune. Bass, chords, Zed: not in it.
- "28.2 of 32" is **BIG ROOM, SMALL CAT's row only**, one vibe of eight and one player of four. It was quoted as if it were the instrument.
- The second "steps away from home" was measured on tunes **without** the new ways: the code never asked for them. It does now, and the lines below are from that. The
  conclusion is the same, and is now measured: 2.0 and 2.2, not 2.2 and 2.4.

What it can't see at all, [LIVING-BAND.md](LIVING-BAND.md) measures with `tools/listen/study.c`: everyone's part, octaves, what comes back, and music that is known to be too much the same, or without sense.

## The engine of v1.1.0-beta1

Rhythms of the tune, two bars, in 2,000 seeds at ZOOMIES 40: drive 36 (0% with a gap of 6 to 12 sixteenths), slow 30 (79% with a gap of 6 to 12 sixteenths), jagged 36 (11% with a gap of 6 to 12 sixteenths), gentle 30 (32% with a gap of 6 to 12 sixteenths).
Steps of 32 away from home, 100 seeds, Zed up: 2.2 after 40 bars, 2.4 after 640. Home itself changed in 0.
Steps of 32 away from home, 100 seeds, Zed in bed: 12.4 after 40 bars, 16.9 after 640. Home itself changed in 0.

88 bars of the song, 25 seeds a vibe. Alike: steps of 32 where the tune does the same as two bars before, or as the first time all of it played.
| Vibe | Alike: two bars before | Alike: the start | Longest gap | Beats on the chord | Bass off the root | Chord changes in one time round | Chord notes move |
| --- | --- | --- | --- | --- | --- | --- | --- |
| BIG ROOM, SMALL CAT | 29.3 (82%) | 23.9 (46%) | 5.6 | 49% | 0% | 0 of 250 | 4.2 |
| BLACK FUR | 30.1 (74%) | 28.3 (46%) | 8.6 | 60% | 0% | 0 of 250 | 4.1 |
| RUST CLAWS | 10.1 (7%) | 12.9 (12%) | 6.5 | 58% | 0% | 0 of 250 | 2.1 |
| SUNBEAM | 30.1 (82%) | 26.7 (50%) | 7.0 | 53% | 0% | 0 of 250 | 3.5 |
| 3 AM | 28.9 (78%) | 24.4 (47%) | 5.6 | 60% | 0% | 0 of 250 | 4.1 |
| TOY BOX | 28.6 (74%) | 23.9 (40%) | 7.4 | 53% | 0% | 0 of 250 | 3.5 |
| RAINY WINDOW | 30.6 (78%) | 28.5 (48%) | 9.2 | 51% | 0% | 0 of 250 | 3.8 |
| LASER POINTER | 27.1 (72%) | 20.9 (39%) | 6.3 | 48% | 0% | 0 of 250 | 4.2 |

Notes of the tune in a bar, by part of the song: waking up 5.2, finding their feet 5.3, everybody 5.8, a breather 2.5, zoomies 7.2, just the cats 5.7, settling down 5.0.

### Against the research ([pull request 9](https://github.com/nicholas-mercer/zoomies/pull/9))

| It said | Here |
| --- | --- |
| 36 and 30 rhythms for a feel | The same |
| About 2 steps of 32 from home with Zed up, after 40 bars and after 640 | The same: 2.2 and 2.4 |
| About 10 with her in bed after 40 bars, levelling near 13 | Further: 12.4, then 16.9. Other seeds and one vibe's settings; the conclusion holds |
| Home never changes by itself | The same: 0 of 100 |
| 54% of beats on the chord | 48% to 60%, by vibe |
| The bass is always on the root | Yes, in every vibe |
| The breather could play the first half of the tune twice (item 5's first slice) | **Nobody would hear it.** Pancake plays the tune, and he rests in the breather. The 2.5 notes a bar there are the build before the drop. It has to happen in another part |
| SEQ and REC act on the way down | Yes (`input()`) |
| A creation has four spare bytes and four spare bits, and a reader refuses them unless 0 | Yes (`get()` in `creation.c`). In a box, the old reader then takes that box for an **empty** one, so the boxes as a whole need the new version too |

## New tunes, with everything up to 1.2.4-beta1

`shape_test report new`. Read it against the first table: tunes made before are still that one.

Rhythms of the tune, two bars, in 2,000 seeds at ZOOMIES 40: drive 249 (1% with a gap of 6 to 12 sixteenths), slow 45 (82% with a gap of 6 to 12 sixteenths), jagged 563 (31% with a gap of 6 to 12 sixteenths), gentle 161 (100% with a gap of 6 to 12 sixteenths).
Steps of 32 away from home, 100 seeds, Zed up: 2.0 after 40 bars, 2.2 after 640. Home itself changed in 0.
Steps of 32 away from home, 100 seeds, Zed in bed: 11.6 after 40 bars, 15.9 after 640. Home itself changed in 0.

88 bars of the song, 25 seeds a vibe. Alike: steps of 32 where the tune does the same as two bars before, or as the first time all of it played.
| Vibe | Alike: two bars before | Alike: the start | Longest gap | Beats on the chord | Bass off the root | Chord changes in one time round | Chord notes move |
| --- | --- | --- | --- | --- | --- | --- | --- |
| BIG ROOM, SMALL CAT | 28.2 (74%) | 24.5 (49%) | 15.0 | 49% | 11% | 125 of 250 | 1.0 |
| BLACK FUR | 29.6 (67%) | 28.2 (45%) | 15.0 | 59% | 0% | 125 of 250 | 0.4 |
| RUST CLAWS | 9.6 (6%) | 11.9 (11%) | 17.2 | 56% | 5% | 125 of 250 | 0.6 |
| SUNBEAM | 29.2 (74%) | 26.7 (50%) | 15.0 | 51% | 12% | 125 of 250 | 0.9 |
| 3 AM | 28.0 (72%) | 24.8 (49%) | 15.0 | 59% | 0% | 125 of 250 | 0.4 |
| TOY BOX | 27.6 (67%) | 24.0 (40%) | 15.0 | 51% | 12% | 125 of 250 | 0.9 |
| RAINY WINDOW | 29.9 (69%) | 28.6 (49%) | 15.0 | 52% | 0% | 125 of 250 | 2.8 |
| LASER POINTER | 26.0 (66%) | 21.6 (42%) | 15.0 | 47% | 5% | 125 of 250 | 1.0 |

Notes of the tune in a bar, by part of the song: waking up 5.2, finding their feet 5.4, everybody 5.9, a breather 2.5, zoomies 7.2, just the cats 5.9, settling down 4.5.

What moved, and what it means: about seven times as many rhythms for drive, a rest at the end of every loop, a bass that leaves the root now and then, and chords that move
less and change every other time round. The longest gap is now the ending of the night, a bar, so that column no longer says much about the tune. **The tune against itself has hardly moved** (in BIG ROOM 28.2 of 32 steps
the same as two bars before, it was 29.3; without the shared rests 74% of its notes, it was 82%): most of the song is still one two-bar loop, on purpose. If it still feels like it doesn't go anywhere, more parts that develop it are where to look next.
