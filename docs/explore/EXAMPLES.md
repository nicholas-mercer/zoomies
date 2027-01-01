# Examples that show one thing

Round 4 of [Explore without losing your place](README.md). Three sounds on the shelf under "Just the sound" that each move one knob, or two that do one job,
so that putting one on and going back to your reference ([REFERENCE.md](REFERENCE.md)) shows what that knob does. They are there for the curious; nothing
on the page asks you to read them.

| Sound | Made from | Moved | What it is meant to show |
|---|---|---|---|
| CREEP IN | FANCY WHISKERS (SUNBEAM) | SOFT +50 | notes that fade in instead of landing: the attack |
| SLOW SWAY | HAUNTED BISCUIT (RAINY WINDOW) | AMOUNT +40, SPEED +30 | the slow wobble: an LFO's depth and rate |
| BARE FLOOR | FUZZY TOEBEANS (UNDER THE SOFA) | ROOMY −40, ECHO −20 | less space: a drier mix |

## What they are

- **Recipes like any other.** 28 knobs for one place, made by `site/make_sounds.mjs` from one of our own examples with only the knobs above moved. They go on
  through the sound note of [CONTRACT.md](CONTRACT.md): the tune, your notes, who is resting and PAWS ON stay as they are, and HOME takes the sound back.
  No new knob, place, engine or file format.
- **Nobody has listened to them.** The numbers were chosen by reading the knobs' ranges, not by ear. Each is `"listened": false` on the shelf and says
  "Nobody has listened to it yet" in its file; the card says "Not listened to, so it isn't a recommendation". They have no clips: clips are made for sounds
  somebody kept. What it would take to change that is the same as for any sketch ([site/sounds/README.md](../../site/sounds/README.md)): a person listens,
  and the entry then says who and to what. A test passing is not that.
- **Words only.** Opening a card shows two extra sentences: what it shows, and how to hear it with the reference. It plays nothing, sends nothing and starts
  nothing. The button on the shelf ends ", shows one thing".

## What keeps the words true

- Who follows a knob ("Only Pancake and Zed follow SOFT") is not written from memory: `make_sounds.mjs` asks the instrument's own table
  (`app/sound/params.h` through `zoomies_look_knob_who`) and refuses to write the shelf when the words say more or fewer.
- `tests/share_test.mjs` holds each example to being one of our examples with only the knobs it names moved, to saying nobody has listened in both the list
  and the file, and to having no clips. What a shelf may say under `teaches`, `moves` and `example` is cut to size and shown as text like every other word.
- `tests/play_test.mjs` opens the cards on a 360-wide screen: the words are there, nothing is played or fetched beyond the sound's own file, and a kept
  sketch shows none of it.

## What is not known

Whether each move is far enough to hear on an FM-1's own speaker, or too far to be pleasant, is for a person to say. If one of them teaches nothing when
heard, take it off the shelf: delete its entry in `SKETCH` in `site/make_sounds.mjs`, run it, and lower the counts in the two tests.
