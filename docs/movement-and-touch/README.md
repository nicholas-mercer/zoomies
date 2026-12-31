# Movement and touch

**Two experiments with how WIGGLE and TOUCH answer a hand. Neither is in a release, and the ordinary build has nothing of them.** Its sound is 1.8.2-beta1's, instruction for instruction. Nobody has listened yet, so nothing here says that either is better. Whoever plays it decides.

- **gentle:** the knobs do what they say, all the way round. As a place comes, little or nothing changes.
- **lively:** that, and the wiggle and the soft notes behave differently. As a place comes, seven of nine sound a little different.

What was wrong or weak before: [measured](BASELINE.md).

## Listen first

```bash
python3 tools/feel/listen.py && open app/build/feel/listen/index.html
```

A minute to make, then twelve questions in 15 to 20 minutes. A, B and C are the released sound and the two experiments, in an order that changes. Copy your answers, and only then open `key.html`. `more.html` has eight more for whoever wants them.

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

A save holds where the knobs are, not how it sounds. **So with either experiment, an old creation can sound different, and nothing in the file says so.** It goes both ways: the file stays the same to the byte, and in the ordinary build it sounds as it did.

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

**Can be shown:** WHERE ticked, and in both experiments it ticks 11 to 38 dB less, by place (`tools/feel/faults.py`). In SUNBEAM, 3 AM and UNDER THE SOFA something is left, about as much as when any other knob is turned. The parts of LENGTH, BOUNCY, DREAMY and AMOUNT that did nothing now do something.

**Only an ear can say:** whether that something is nice. Whether a wiggle that closes the filter a little is still BRIGHT. Everything that is only in lively.

## Checks

| | |
| --- | --- |
| The ordinary build has none of it, and music and saves are the same code in all three | `python3 tests/feel_test.py`, also in `tests/run_tests.sh` |
| Each place does what is said above, and a box survives there and back | the same |
| Everything the ordinary sound promises: gates, levels, PAWS ON and back, everything at once | `sh tools/feel/check.sh` |
| PAWS ON IN TIME | `python3 tools/feel/timed.py` |
| Offsets, peaks, clicks, tails, every knob at its ends | `python3 tools/lab/lab.py full --no-pictures --feel 11`, and `22` |
| What it costs, on a Mac | `sh tools/feel/cost.sh`: within 5% of the ordinary one |

**Not known:** what either costs on an FM-1, and how it sounds there. RUST CLAWS and 3 AM with everything up are the ones to watch.

Left alone on purpose: a wiggle in time with the beat (it would need a new choice on the screen, and PULSE is there), a wiggle on G or the chords, more SNAP at the top (tried: 2 to 6 dB more at the very top, and a duller note).

## If you choose one

Movement and touch are two switches, so you can take one from each: `gentle` movement with `lively` touch is `python3 tools/feel/build.py 1 2`. That pair hasn't been through `check.sh`.

**To make it the ordinary sound,** one commit on this branch, or after it's merged:

1. In `app/sound/feel.h`, change the two numbers.
2. In `tests/feel_test.py`, change "in app/ both are off" and "not a line of them" to the new numbers.
3. `sh tests/run_sound.sh`, `python3 tests/feel_test.py`. `tests/timed_test.py` compares with 1.7.2-beta1 sample for sample: that part has to go, or be told the sound changed on purpose.
4. Say in the release notes which creations sound different: the table above.
5. When nobody misses the old one, take out what isn't chosen: `unifdef`, no rewriting.

**To drop one:** leave its number at 0 and take its lines out the same way. **To drop both:** keep [the measurements](BASELINE.md) and `tools/feel/`, or close the pull request. Nothing else depends on it.

**If you like most of lively but not one thing,** say which. In `app/vibes.h` each place has its own numbers: `apart`, `drift` and `lean` for the wiggle, `bloom` for the soft notes, and 0 is off.
