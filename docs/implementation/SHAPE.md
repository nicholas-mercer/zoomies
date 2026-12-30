# The shape of the music, in numbers

Printed by `app/build/sound/shape_test report` (built by `./tests/run_tests.sh`). The same every time. Host only: it reads the events, it doesn't
listen. The numbers say what happens, never whether it's good.

## The engine of v1.1.0-beta1

Rhythms of the tune, two bars, in 2,000 seeds at ZOOMIES 40: drive 36 (0% with a gap of 6 to 12 sixteenths), slow 30 (79% with a gap of 6 to 12 sixteenths), jagged 36 (11% with a gap of 6 to 12 sixteenths), gentle 30 (32% with a gap of 6 to 12 sixteenths).
Steps of 32 away from home, 100 seeds, Zed up: 2.2 after 40 bars, 2.4 after 640. Home itself changed in 0.
Steps of 32 away from home, 100 seeds, Zed in bed: 12.4 after 40 bars, 16.9 after 640. Home itself changed in 0.

88 bars of the song, 25 seeds a vibe. Alike: steps of 32 where the tune does the same as two bars before, or as the first time all of it played.
| Vibe | Alike: two bars before | Alike: the start | Longest gap | Beats on the chord | Bass off the root | Chord changes in one time round | Chord notes move |
| --- | --- | --- | --- | --- | --- | --- | --- |
| BIG ROOM, SMALL CAT | 29.3 | 23.9 | 5.6 | 49% | 0% | 0 of 250 | 4.2 |
| BLACK FUR | 30.1 | 28.3 | 8.6 | 60% | 0% | 0 of 250 | 4.1 |
| RUST CLAWS | 10.1 | 12.9 | 6.5 | 58% | 0% | 0 of 250 | 2.1 |
| SUNBEAM | 30.1 | 26.7 | 7.0 | 53% | 0% | 0 of 250 | 3.5 |
| 3 AM | 28.9 | 24.4 | 5.6 | 60% | 0% | 0 of 250 | 4.1 |
| TOY BOX | 28.6 | 23.9 | 7.4 | 53% | 0% | 0 of 250 | 3.5 |
| RAINY WINDOW | 30.6 | 28.5 | 9.2 | 51% | 0% | 0 of 250 | 3.8 |
| LASER POINTER | 27.1 | 20.9 | 6.3 | 48% | 0% | 0 of 250 | 4.2 |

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
Steps of 32 away from home, 100 seeds, Zed up: 2.2 after 40 bars, 2.4 after 640. Home itself changed in 0.
Steps of 32 away from home, 100 seeds, Zed in bed: 12.4 after 40 bars, 16.9 after 640. Home itself changed in 0.

88 bars of the song, 25 seeds a vibe. Alike: steps of 32 where the tune does the same as two bars before, or as the first time all of it played.
| Vibe | Alike: two bars before | Alike: the start | Longest gap | Beats on the chord | Bass off the root | Chord changes in one time round | Chord notes move |
| --- | --- | --- | --- | --- | --- | --- | --- |
| BIG ROOM, SMALL CAT | 28.2 | 24.5 | 15.0 | 49% | 11% | 125 of 250 | 1.0 |
| BLACK FUR | 29.6 | 28.2 | 15.0 | 59% | 0% | 125 of 250 | 0.4 |
| RUST CLAWS | 9.6 | 11.9 | 17.2 | 56% | 5% | 125 of 250 | 0.6 |
| SUNBEAM | 29.2 | 26.7 | 15.0 | 51% | 12% | 125 of 250 | 0.9 |
| 3 AM | 28.0 | 24.8 | 15.0 | 59% | 0% | 125 of 250 | 0.4 |
| TOY BOX | 27.6 | 24.0 | 15.0 | 51% | 12% | 125 of 250 | 0.9 |
| RAINY WINDOW | 29.9 | 28.6 | 15.0 | 52% | 0% | 125 of 250 | 2.8 |
| LASER POINTER | 26.0 | 21.6 | 15.0 | 47% | 5% | 125 of 250 | 1.0 |

Notes of the tune in a bar, by part of the song: waking up 5.2, finding their feet 5.4, everybody 5.9, a breather 2.5, zoomies 7.2, just the cats 5.9, settling down 4.5.

What moved, and what it means: about seven times as many rhythms for drive, a rest at the end of every loop, a bass that leaves the root now and then, and chords that move
less and change every other time round. The longest gap is now the ending of the night, a bar, so that column no longer says much about the tune. **The tune against itself has hardly moved** (28.2 of 32 steps
the same as two bars before, it was 29.3): most of the song is still one two-bar loop, on purpose. If it still feels like it doesn't go anywhere, more parts that develop it are where to look next.
