# Movement and touch

**In 1.9.0-beta1, 31 December 2026.** The owner heard them on a computer and chose **lively**: "I really, really, really, like the lively one". It's the ordinary sound now. No FM-1 had run it when it came out.

- **lively:** the knobs do what they say, all the way round, and the wiggle and the soft notes behave differently. `FEEL_MOVE 2, FEEL_TOUCH 2` in `app/sound/feel.h`.
- **gentle:** only the first half of that. 1 and 1. Not in any release.
- **before:** 1.8.2-beta1's sound, instruction for instruction. 0 and 0.

What was wrong or weak before: [measured](BASELINE.md).

## Hear the three

```bash
python3 tools/feel/listen.py && open app/build/feel/listen/index.html
```

A minute to make, then twelve questions in 15 to 20 minutes. A, B and C are 1.8.2-beta1's sound, gentle and lively, in an order that changes. Copy your answers, and only then open `key.html`. `more.html` has eight more for whoever wants them.

In each question all three are brought to the same loudness, with one gain for the whole clip. "Untouched" is as it came. Seeds are 21001 and on, in order: none was picked.

**Or play them**, in the browser, on this computer only. The names are on them:

```bash
python3 tools/feel/play.py
```

Then open `http://127.0.0.1:8472`. It needs zig: `base/tools/setup_toolchain.sh --only zig,fm1-reader`.

**On an FM-1:** [how to compare them](DEVICE.md).

## What each knob does differently

| Knob | gentle | lively, on top of that | Who it's for |
| --- | --- | --- | --- |
| WHERE | Goes over to the next thing in about 35 ms, instead of jumping | | Pancake, Zed |
| AMOUNT, at brightness | A filter that is open already closes a little to make room for the wiggle. Never in RAINY WINDOW | | Pancake, Zed |
| AMOUNT, at pitch | The first half is heard: 11 cents at 30, where it was 6. All the way up is as it was | | Pancake, Zed |
| SPEED | | Each note is at another point of the wiggle. RUST CLAWS and LASER POINTER open fast and close slowly, UNDER THE SOFA the other way; BLACK FUR, SUNBEAM, 3 AM and UNDER THE SOFA wander. Not in RAINY WINDOW | Pancake, Zed |
| LENGTH | Reaches what a place holds on to: down to a pluck below where the place has it, more of it above | | Pancake, in the places that hold |
| SOFT | | The tone opens as the note arrives, and a string is bowed. In RAINY WINDOW the string is bowed and the tone stays | Pancake, Zed |
| SNAP | | With SOFT up, its bite waits for the note | Pancake, Zed |
| BOUNCY, to the right | LENGTH and TAIL get to nothing at the end, not half way | | Everybody who has them |
| DREAMY, to the left | The same for TAIL, SWIRL, ECHO and ROOMY | | Everybody |

TAIL, BRIGHT and FUZZY are as they were. So are G's and the chords' notes, every note, every rule and every MIDI message, the screen, the pages and what a save holds.

## What happens to creations you have

A save holds where the knobs are, not how it sounds. **So a creation from before can sound different, and nothing in the file says so.** The file itself stays the same to the byte, and in 1.8.2-beta1 it sounds as it did. When this was chosen nobody but the owner had any.

| Your creation has | gentle | lively |
| --- | --- | --- |
| AMOUNT at 0 | The wiggle changes nothing | The same |
| AMOUNT up, WHERE at pitch | Goes further, except all the way up | And each note by itself |
| AMOUNT up, WHERE at brightness | Moves more and a little darker, where the filter was open. RAINY WINDOW: no change | And each note by itself |
| AMOUNT up, WHERE at growl or shape | No change while WHERE is still | Each note by itself |
| LENGTH or BOUNCY away from where the place has it | Changes in the places that hold | The same |
| BOUNCY right or DREAMY left of the middle | Longer or wetter on the way there. The same at the end, where the place holds nothing | The same |
| SOFT above where the place has it | No change | Brighter as it arrives, and strings are bowed. SUNBEAM gets some 3 dB louder with SOFT at 100 |

As each place comes, before anybody turns a knob (`tools/feel/rest.py`; under about 1 dB is next to nothing):

| | gentle | lively |
| --- | --- | --- |
| BIG ROOM | 0.6 dB | 1.8 |
| BLACK FUR | none | 1.2 |
| RUST CLAWS | none | 1.0 |
| SUNBEAM | 0.9 | 1.0 |
| 3 AM | 0.4 | 0.5 |
| TOY BOX | none | none |
| RAINY WINDOW | none | none |
| LASER POINTER | 0.0 | 1.2 |
| UNDER THE SOFA | 1.5 | 1.5 |

"None" is to the last bit, begun from silence. All of it comes from movement: at rest, touch changes nothing anywhere. No level moves by more than 0.2 dB.

## What was repaired, and what is taste

**Can be shown:** WHERE ticked, and in both it ticks 11 to 38 dB less, by place (`tools/feel/faults.py`). In SUNBEAM, 3 AM and UNDER THE SOFA something is left, about as much as when any other knob is turned. The parts of LENGTH, BOUNCY, DREAMY and AMOUNT that did nothing now do something.

**Only an ear can say:** whether that something is nice. Whether a wiggle that closes the filter a little is still BRIGHT. Everything that is only in lively.

## Checks

| | |
| --- | --- |
| The ordinary build is the one chosen, with both at 0 it is the one before, and music and saves are the same code in all three | `python3 tests/feel_test.py`, also in `tests/run_tests.sh` |
| Each place does what is said above, and a box survives there and back | the same |
| Everything the sound promises: gates, levels, PAWS ON and back, everything at once | `sh tests/run_sound.sh`; for the other two, `sh tools/feel/check.sh` |
| PAWS ON IN TIME | `python3 tools/feel/timed.py` |
| Offsets, peaks, clicks, tails, every knob at its ends | `python3 tools/lab/lab.py full --no-pictures`, and `--feel 11` |
| What it costs, on a Mac | `sh tools/feel/cost.sh`: within 5% of the one before |

**Not known:** what it costs on an FM-1, and how it sounds there. RUST CLAWS and 3 AM with everything up are the ones to watch.

Left alone on purpose: a wiggle in time with the beat (it would need a new choice on the screen, and PULSE is there), a wiggle on G or the chords, more SNAP at the top (tried: 2 to 6 dB more at the very top, and a duller note).

## Turning it down, or back

**For whoever plays it:** AMOUNT is how much wiggle, SPEED how quick. SOFT where the place has it, or lower, and the notes start as they always did.

**One place is too much:** in `app/vibes.h` each has its own numbers. `apart`, `drift` and `lean` are the wiggle's, `bloom` the soft notes', and 0 is off.

**An FM-1 can't keep up, or it isn't nice after all:** change the two numbers in `app/sound/feel.h`, and `CHOSEN` in `tests/feel_test.py`. Movement and touch can go back one by one.

**When nobody misses the one before,** take it out: `unifdef -DFEEL_MOVE=2 -DFEEL_TOUCH=2`, no rewriting.
