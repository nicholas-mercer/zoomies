# Just the sound

A sound recipe is the 28 sound knobs of one creation, as a small file. The website's Play page can save one from what is playing, and put one on another creation
in the same place. The tune stays. Nothing about the FM-1's firmware changes for it, and nothing new is saved on the FM-1.

It is on the Play page under "Keep and share", as **Just the sound**. It works with an FM-1 over USB or Bluetooth and with the instrument in the page.

## Why a whole creation isn't enough

A `.zoomies` file is the whole thing: notes, seed, what Pancake learned, tempo, key, place, every knob. Opening one replaces all of that. So "I like how this one
sounds and want it on the tune I'm working on" had no answer: you could have the sound with its tune, or your tune with its sound. `tests/share_test.mjs` shows it
both ways: opening a whole creation changes the seed and the patterns; putting a recipe on changes 28 bytes and the check sum, and nothing else in the 250.

## What is in one

```json
{
 "zoomies-sound": 1,
 "name": "SOFT RAIN",
 "world": { "id": 6, "name": "RAINY WINDOW" },
 "engine": 3,
 "mark": "7a859bd2",
 "knobs": [42,50,50,70,24,20,0,12,0,0,8,0,53,66,84,4,8,16,0,42,52,84,94,0,80,66,60,54],
 "by": "the Zoomies project",
 "notes": "A sketch made by numbers. Nobody has listened to it yet."
}
```

- `knobs`: BRIGHT to PICKLES, in the instrument's own order, each 0 to 100. The names and the count come from the instrument's code (`app/web.c`), not from a list in
  the page.
- `world.id` is what counts. `world.name` is for people reading the file; the page shows the name this Zoomies has for that number.
- `mark` is a check sum of the place's hidden sound as it was in the firmware that made the recipe. If the place has been changed since, the page says so and
  still lets you put it on.
- `name`, `by` and `notes` are words for people. A file ends in `.zoomies-sound` and is a few hundred bytes.

Not in one: TANGLE, NOSY, PLAYFUL and LEASH. Those four change what is played, so they are music, and they stay the creation's own.

**It is the whole band's sound, not one pet's.** A recipe for only Pancake's knobs was considered and left out: the knobs are not laid out by pet (BRIGHT, FUZZY and
the space knobs are everybody's), so a per-pet recipe would be a guess at which knobs are "his". All 28 or none is something the page can say truthfully.

## What the page checks before anything is used

`site/js/recipe.js`, `readSound`. A file that fails any of these is not used at all, and the page says which in plain words.

| | |
|---|---|
| Size | At most 4,096 bytes |
| Shape | UTF-8 JSON, an object, with `zoomies-sound` as a whole number. A `.zoomies` file dropped here by mistake is told apart and pointed to the right button |
| Version | 1. A higher number: "made by a newer version of Zoomies than this page" |
| Place | A whole number this Zoomies has a place for |
| Knobs | Exactly as many as this Zoomies has (28), each a whole number 0 to 100. One bad number and none is used |
| Everything else | Dropped. Only the seven fields above are carried on, each made anew |
| Words | One line, control and direction characters taken out, cut to 28, 40 and 240 characters, and only ever put on the page as text |

Then, before it offers to apply (`putOn`):

- **The same place, or not at all.** A recipe made in 3 AM is refused on a creation in SUNBEAM, with how to get there. Why: [CONTRACT.md](CONTRACT.md).
- The new creation is made by the instrument's own code, which refuses numbers it wouldn't take and seals it with its own check sum.
- It is read back, and place, tempo, key, mood, caught or not, and song or not are held against the one before. If anything but the sound moved, it is left alone.
- The card shows which knobs would change, from what to what, the target's name, and Cancel beside Put it on.

## What putting one on does, and doesn't

It sends the changed creation to the instrument the way opening a creation always has (file 0 of the companion protocol). No new message, no new firmware.

**Later:** a Zoomies after 1.10.1-beta1 is sent only the 28 numbers, as a sound note, and keeps its rings
([docs/explore/CONTRACT.md](../explore/CONTRACT.md)). What is said here and below is the old way, still offered by name for an older one.

**Kept:** the seed, all four patterns and their lengths, where each one is, what was learned, tempo, key, mood, swing, octave, the place, the four mischief knobs,
caught or not.

**Changed, and the page says so before you press:**

- **Its name.** A creation has no name of its own. The instrument makes one from everything in it, the sound too, so another sound is another name. The card shows
  the name it would have.
- **Which notes were your own.** The rings on notes you threw are forgotten, as they are whenever a creation comes in from outside. The notes themselves stay.
- **HOME takes it back**, as with anything that came in.

Nothing is written to a box. To keep it, save it to one as usual.

## The shelf

(Since 31 December 2026 there are two, listened to by the owner and kept: [docs/trust-and-share/RECIPES.md](../trust-and-share/RECIPES.md).)
`site/sounds/` has three sketches and a list of them, `shelf.json`. The page offers them as "a sketch of ours". They were made from numbers by `site/make_sounds.mjs`,
each is marked `"listened": false`, and the page says nobody has listened to them. They are there so the buttons have something to open, and as the shape a shared
shelf could take. [site/sounds/README.md](../../site/sounds/README.md) has the template and what to ask before adding somebody's sound.

There is no uploading, no account and no server. A sound gets on the shelf by a pull request.

**Since then:** a shelf sound's card says what it is meant to be and whether anybody listened, and offers two clips made ahead of time: the place as it starts, and
with the sound. [docs/trust-and-share/RECIPES.md](../trust-and-share/RECIPES.md)

## Tested

- `tests/share_test.mjs`, without a browser: a recipe out and in again is the same; each refusal above; only the knob bytes and the check sum differ after putting
  one on; the simulator takes the result and plays on with the same seed and patterns; the shelf's files are what `make_sounds.mjs` makes and each applies in its place.
- `tests/play_test.mjs`, in a real Chrome: the buttons, the card, Cancel, a wrong place, a broken file, a newer version, with a made-up FM-1 and with the
  instrument in the page.
- Not tested: a real FM-1, Safari, a phone.

## Not done

- **A sound across places.** Needs the creation to say whose hidden sound it uses, apart from whose music. That is a new save version with a migration, and a
  decision about what a place is. Not started.
- **Recipes on the FM-1 itself.** It has no files and no spare byte. The website is where they live.
- **In the Workbench.** The terminal app doesn't know about them yet.
