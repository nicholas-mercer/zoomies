# What is already made stays as it is

The contract from version 5 on. `tests/save_test.c`, `tests/share_test.py` and `tests/share_test.mjs` hold the code to it.

## Version 5

One engine, one format. A creation is 238 bytes: the four patterns as they are and as they were at home, their lengths and TANGLEs, where each one is, the chords, the bar, the seed that luck goes by, and every knob. A file is that with
"ZOOM", a version, an engine and a checksum: 250 bytes. `app/save/creation.h` has the layout.

1. **The notes are kept, not a recipe for them.** So worlds, premises and new ideas may get better, and what is kept doesn't change.
2. **What happens to a kept tune afterwards does go by the code:** how it strays, how a step becomes a note over a chord, when it sounds. A change to that is another `SAVE_ENGINE`, once a build with this one is public.
   `kept()` in `tests/save_test.c` plays four creations from this version's beginning (`tests/fixtures/v5/`) for 64 bars and compares every event.
3. **What can't be read is called what it is:** cut short, not ours, from an older Zoomies, from a newer one, damaged, or nonsense under a good checksum. Nothing is changed by any of them, and nothing is cut down to fit.
4. A newer Zoomies' boxes in flash are left alone, and can't be written over by this one.
5. **A box that can't be read isn't an empty one** (from 1.7.2-beta1). Its bytes stay as they were found, also when other boxes are packed. Only a key held for it writes over it. The format is the same, byte for byte.
   [What is told apart, and what can't be](../box-integrity/README.md).

## What came before is let go of, once

Versions 1 to 4 (everything to 1.3.0-beta1) held a loop or the living band's mind. This engine can play neither. The owner decided on 2026-12-30 that nothing needs to be carried over: there were no other users and nothing worth keeping.

**On the first start** over an older Zoomies: it says A FRESH START, begins a new tune, and writes its own two objects anew: *your place* (what was playing, whether it starts asleep) and *the sixteen boxes*, now empty. That happens once.
The household (how well the pets know you) has a format of its own, which hasn't changed, and stays. It touches nothing else: not the FM-1's calibration, its settings, the bootloader or any other firmware's data.

**1.5.0-beta1 saves exactly as 1.4.0-beta1 does,** so boxes should open in either, each with its own sound. (The same code reads and writes them. Not tried on an FM-1.)

**1.6.0-beta1 saves as 1.5.0-beta1 does.** One spare bit of "what you have tried" is used, for a new hint; boxes and creations are untouched. (Not tried on an FM-1 yet.)

**1.6.1-beta1, 1.6.2-beta1, 1.7.0-beta1, 1.7.1-beta1, 1.7.2-beta1, 1.8.0-beta1, 1.8.1-beta1, 1.8.2-beta1, 1.9.0-beta1, 1.10.0-beta1, 1.10.1-beta1, 1.11.0-beta1 and 1.12.0-beta1 save as 1.6.0-beta1 does.** Nothing about the format changed. (From 1.8.2-beta1 on, your place is saved less often while it plays. In 1.9.0-beta1 the same knobs can sound different, in 1.10.0-beta1 BIG ROOM, 3 AM and UNDER THE SOFA do, and in 1.10.1-beta1 RUST CLAWS does.) (1.11.0-beta1 takes a sound note, which changes the 28 sound knobs of what is playing and nothing in a box: [the contract](../explore/CONTRACT.md).) (1.12.0-beta1's room and finish are in no save at all: [the contract](../little-performance/CONTRACT.md).) (None of these packages has a recorded check on an FM-1.)

**To go back** to 1.3.0-beta1, install that again. It will call this version's boxes "from a later Zoomies" and leave them alone. **It can't save any of its own either, nor its place,** and boxes can't be put back into it: it writes over nothing newer, and there's no way yet to clear that. (Read in its code, and its reader tried on this version's boxes. Not tried on an FM-1.)

## Tests that went with it

| Gone | Why | What holds the same promise now |
| --- | --- | --- |
| `tests/band_test.c`, `tests/shape_test.c` | They tested the living band, its looks, and the loop's ways, note for note | `tests/music_test.c`: locks, lengths, limits, anchors, learning, every key and mood, wrap-around |
| Openings of versions 1 to 4, looks and ways in `save_test.c` and `share_test.mjs` | There is nothing left that could play them | Each of those files is refused by name, and nothing is changed by looking |
| `app/tests/looks.txt` | One look a vibe now | `app/tests/shelf.txt` |

`tests/fixtures/v1`, `v124` and `dev0-*` are still the files those builds wrote. They are only used to check that they are refused.

<details><summary>The contract from 1.2.0-beta1 to 1.3.0-beta1, for the record</summary>

The contract for every candidate from 1.2.0-beta1 on. `tests/save_test.c`, `tests/shape_test.c` and `tests/share_test.mjs` hold the code to it.

## Ways

A creation says which **ways** it is played: one byte, a bit for each thing the band has learned since v1.1.0-beta1 that changes how a creation sounds (`WAY_*` in `app/music/music.h`).

| Bit | Way | Since | What it does |
| --- | --- | --- | --- |
| 0 | `WAY_THEME` | 1.2.0-beta1 | The tune is developed in two parts of the song, and comes home |
| 1 | `WAY_LEAD` | 1.2.1-beta1 | G plays a note on the way to the next chord, the eighth before it |
| 2 | `WAY_BREATH` | 1.2.2-beta1 | A rest at the end of the loop, from when the tune is knitted |
| 3 | `WAY_CHORDS` | 1.2.3-beta1 | Each voice of the chords goes to the nearest note, and the third chord is another every other time round |
| 4 | `WAY_NIGHT` | 1.2.4-beta1 | The song is 48 bars with an ending, then starts from waking up, with the tune as it was |

1. **No bits: it plays as v1.1.0-beta1 played it**, event for event.
2. **A creation keeps its bits for good.** Opening it, saving it, catching it, changing its vibe or sound, undo, a box, a file, a link: none of them changes its ways. Nothing upgrades quietly.
3. **Only a new tune gets new ways:** ARP, a clean slate, or the very first start.
4. **What a bit does never changes** once a build with it has been public, and a merge to `main` is public. To do the same thing otherwise is another bit. There are eight. If they run out, that is a version 3, with more room.
5. What isn't part of a creation needs no bit: Pancake's answers become yarn, and holding SEQ gives an ordinary caught loop.

## What is written

The bytes are the same as before: 184 for a creation, 196 for a file. The ways are in the first of the four spare bytes (byte 20 of a creation), which had to be 0.

| | Version 1 | Version 2 |
| --- | --- | --- |
| Written when | No ways | Any way. For the boxes: any box that has something in it with a way |
| The byte | 0, or it is refused | In a file and in your place, never 0, or they are refused. In the boxes, old and new lie side by side |

So anything an older Zoomies can play is still written the way it can read.

## Version 3: another engine

Since 1.3.0-beta1, with [the living band](LIVING-BAND.md). A creation also says which **engine** plays it: byte 21, the second of the four that were spare.

| Byte 21 | Engine | The 96 bytes where the loop is |
| --- | --- | --- |
| 0 | The loop, with its ways | The loop: 32 stitches. As versions 1 and 2, and still written as those |
| 1 | The living band. Its ways are 0 | Its mind: `band_pack()` in `app/music/band.c`, every bit of it checked when read |

A creation, a file, a box and a link are as long as they were. Version 3 is written only where an engine isn't 0; for the boxes, if any of them is. **An older Zoomies says "from a later Zoomies" and touches nothing.**
A known version with an engine or ways this build doesn't know is told apart the same way. Every combination of ways that was public has its tapes (`tests/fixtures/v124/events.txt`, made with 1.2.4-beta1's own sources).
Once a build with an engine is public, what it makes of a mind never changes: that would be engine 2.

## Version 4: another look

Since 1.3.0-beta1 too. A creation also says which **look** its vibe had: byte 22, the third of the four that were spare. The look is what the vibe was when the tune was made: its sound, its knobs, and how the band behaves in it
([the vibes](VIBES.md)).

| Byte 22 | Look | Written as |
| --- | --- | --- |
| 0 | As every release to 1.2.4-beta1 had them, and the first build of the living band | Version 1, 2 or 3, as before |
| 1 | Each vibe with a sound and a manner of its own (`d8de7c0`) | Version 4 |
| 2 | Three of them anew, and vibe 8 (`44c47f9`) | Version 4 |
| 3 | The same, but in UNDER THE SOFA G's tune is whole in every key | Version 4 |

1. **A loop always has look 0.** Everything made with a public release reads the same settings it always did.
2. **What was made while trying the first living band plays as it did**, bit for bit: those are version 3, look 0. So does what was made with looks 1 and 2. `earlier_looks()` in `tests/band_test.c` holds the code to all three, with numbers made by those builds' own code (`5435f35`, `d8de7c0`, `44c47f9`), and to look 3 as 1.3.0-beta1 came out with it.
3. **The earlier builds of this branch can't open what this one makes.** They say "from a later Zoomies" and touch nothing. The boxes are one file: with one new tune in them, an earlier build opens none until it's updated. **Save the boxes from the Play page before going back.**
4. A tune gets the new look when it's a new tune (ARP, a clean slate), or when you turn PRESETS on a tune of the band's that isn't caught, because that makes it afresh. HOME brings the old one back. A caught tune, and a loop, keep the look they have.
   With a sound you've changed yourself, ARP keeps the sound and its look.
5. A look or a vibe this build doesn't have is "from a later Zoomies", never damage.
6. The vibes are kept by number (`VIBE_*`). The order on the PRESETS knob is another table, one a look, and can change.
7. **TOY BOX is number 5 for good.** Since look 2 it isn't on the shelf, and what took its place is number 8, which looks 0 and 1 don't have: a creation that says so is refused. An old TOY BOX keeps its name, sound and colours.
8. **Look 3 is there because look 2 was heard.** A tune of `44c47f9` in UNDER THE SOFA keeps the notes it had, the ones that jump an octave too: somebody may have boxed one *because* of how it went. To hear it whole, make it anew:
   turn PRESETS away and back if it isn't caught, or tap ARP for another tune. Nothing turns one into the other quietly. In the other seven vibes looks 2 and 3 are the same notes and the same sound; the number is still 3, so `44c47f9` can't open them.

## Who opens what

| | v1.1.0-beta1 to 1.1.4-beta1 | This one, and later |
| --- | --- | --- |
| A creation with no ways | Opens | Opens, plays the same |
| One with ways it knows | "From a later Zoomies: update first". Nothing changes | Opens, plays the same |
| One with a way it doesn't know, or a later version | The same | The same: refused, before anything playing or saved is touched |
| Boxes in flash with one like that among them | "A LATER ZOOMIES". None are touched, and they are there again after an update | The same |
| Saves from before version 1 | Open | Open, with no ways |

**The boxes are versioned as a whole for a reason.** v1.1.0-beta1 reads each box by itself and takes one it can't make sense of for an empty box. It would then write that emptiness back. With version 2 on the lid it leaves all of them alone.

## Catch, undo, and the browser

- **Catch** keeps the loop as you hear it. What the song was doing to the tune at that moment is written into the loop, and a caught loop is played with nothing done to it.
- **Undo** and **holding SEQ** bring the ways back with the rest.
- **The browser** runs the same C code, so there's one reader. A link holds the same bytes as a file.
- **The website is ahead of the FM-1** after a merge and before a release. A tune made on it then may not open on an FM-1 with an older Zoomies. The FM-1 says so and changes nothing.
  The site's own examples are made with the ways of the release people install, 1.2.4-beta1 (`WAYS` in `site/make_examples.py`), and never with later ones, so that it opens them. 1.1.0-beta1 doesn't: it says they're from a later Zoomies.

## Adding a way

1. The bit in `music.h`, in `WAYS_KNOWN` and `WAYS_NOW`, and a row above.
2. Everything it does behind `m->ways & WAY_...`. No other use of the engine's own luck (`rng`) when it is off.
3. `./tests/run_tests.sh`. `tests/fixtures/v1/events.txt` passes unedited. Once a way is public, a fixture of a creation with it goes in, and is never edited either.

</details>
