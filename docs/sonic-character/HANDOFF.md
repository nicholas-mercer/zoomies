# Handoff: sonic character

Draft PR [nicholas-mercer/zoomies#26](https://github.com/nicholas-mercer/zoomies/pull/26), from `main` at `e21c13f`. Not merged, tagged or released; the site's installer still offers 1.4.0-beta1.
**Nobody has listened to it, and no FM-1 has run it.** What was wrong, what was built and every figure: [SOUND.md](SOUND.md). How it went: [LEDGER.md](LEDGER.md).

## Listen first (20 minutes, no FM-1)

```bash
sh tools/listen/character.sh
```

Then open `app/build/listen-character/index.html`. 95 clips, nearly all beside 1.4.0-beta1 with the same notes.

1. **The four unnamed pairs,** before anything else. Which would you leave on?
2. **The nine places.** Is each still that place? Most changed: SUNBEAM, BLACK FUR, 3 AM, TOY BOX.
3. **One at a time, dry.** Would you play it by itself?
4. The rest, if you're still curious.

## Then on the FM-1

Code commit **`710e6ed`**, [run 52851681523](https://github.com/nicholas-mercer/zoomies/actions/runs/52851681523), under Artifacts. Later commits on the branch are documents only.

| Package | For | SHA-256 |
| --- | --- | --- |
| `zoomies.fwsc` | Playing | `fd398014549f18756ef280fe0c0c49e95e6cbf2b731b681e3ad82557f25292ae` |
| `zoomies-measuring.fwsc` | Measuring, both cores | `8633d2189003cb86ffab433cfad289c1eb0a2ece3048c01822479e7558325f49` |
| `zoomies-measuring-one-core.fwsc` | Measuring, one core | `3b3fbda163c40f265a309e2ee574ec81e09ca40c0b28f903962d72db9700c2b9` |

**Nothing should reset.** The save format is 1.4's, so boxes, pets and settings stay, and 1.4.0-beta1 should open them again if you go back. No FM-1 has tried either, so save the boxes you like first. **Your saved tunes play the same notes and sound different.** One saved in SUNBEAM keeps its old knobs: turn METAL down if it's too wiry.
Installing and going back: [as last time](../implementation/DEVICE-AUDITION.md). If it doesn't start: **REC** while switching on.

| Do | What it settles |
| --- | --- |
| 3 AM and BLACK FUR, five minutes each, with the measuring build. Longest block, late blocks | The dearest voices. This is the one that could send work back |
| BIG ROOM the same way. It was 56% with 2 late blocks | Whether it's better or worse than 1.4 |
| SUNBEAM: a low bass note, then BOUNCY left and right | Does G's string have weight on the real speaker? |
| FUZZY slowly from left to right, everywhere | Is the left half worth having? |
| PRESETS round and round while it plays | Any click between two kinds of voice? |

## Round by round

| Round | Head | What it can do now | Checked | Cost | Clips | Not known |
| --- | --- | --- | --- | --- | --- | --- |
| 1. Signal | `a5f4e34` | GROWL without the stray notes; envelopes that don't fight | Sound suite, quick lab | In the total | GROWL | Does it still snarl? |
| 2 and 3. Two families, and knobs | `8ff2910` | String and throat; FUZZY both ways; SHAPE mended | All tests, full lab, CI | Image 225,344, RAM 49,256, pool 264,460 bytes | Dry, knobs | Do they please? |
| 4. The worlds | `710e6ed` | G at the right level, a brighter TOY BOX | All tests, full lab, held-out seeds, CI | Image 225,428, RAM 49,260, pool the same | Places, unnamed, long | Load on an FM-1 |

1.4.0-beta1 was: image 216,632 bytes, RAM 46,856 of 98,304, pool 211,212 of 344,064. The strings' lines are nearly all of the pool.

Held-out seeds: 99 pairs, nine places, the big knobs at rest and at their ends. **The same events in all 99.** With the knobs at rest, no place moved by more than 1 dB. No clip went over -1 dB.

## Weak spots

- **SUNBEAM with BOUNCY right up** is 3 dB quieter than it was: a short pluck has little in it. Zed is 1.6 dB quieter there too.
- **TOY BOX** is a little darker than in 1.4, even after brightening the string.
- **BLACK FUR with BRIGHT right down** is 2 dB louder and darker: G has more body than before.
- **BRIGHT's last quarter** still does almost nothing in three places.
- **3 AM** costs this computer about half as much again as in 1.4.
- **The highest notes** of a string (above 93) are thin.
- Nothing was done to the drop, the echo or the room.

## Next

Yours: listen, then the two dear places on the FM-1. If both are good, the next version by the tags there are would be **v1.5.0-beta1**. No tag was made.

## Doing it again

```bash
sh tests/run_tests.sh
```

```bash
python3 tools/lab/lab.py full --minutes 10
```

What a voice costs: `tools/lab/voices.c` says how to build it. The fold against the real thing: `python3 tools/lab/fold.py`.
