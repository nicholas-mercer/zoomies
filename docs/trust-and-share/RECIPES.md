# Hearing a sound before putting it on

[Just the sound](../character-and-performance/RECIPES.md) let the Play page put 28 knobs on another creation. To find out what a sound on the shelf was, you had to put
it on. Now its card says what it is, and offers two short clips. The file format, the checks and the way a sound is put on are as they were.

## What the card says now

For a sound off the shelf, from `site/sounds/shelf.json`:

- **Which place it is for**, and that it only goes on creations in that place.
- **Who made it**, as they asked to be named, and the licence it is shared under.
- **What it is meant to be** (`intent`): one line about what the moved knobs are for. It is what was aimed at, not what anybody heard.
- **Whether a person listened to it.** "Not listened to, so it isn't a recommendation", or "Listened to:" with who and on what. The page says "listened" only when
  the entry has `"listened": true` **and** a `heard` line. A bare yes is not enough, and the check refuses an entry that has one without the other.

For a file you opened yourself: "From a file you opened. Nobody at Zoomies has checked or listened to it."

When this was written all three sketches were numbers nobody had heard. On 31 December 2026 the owner listened to their clips: SOFT RAIN and WARM WOOD are kept and
say "Listened to: The owner of Zoomies, to the two clips on this card"; DUST BUNNY was taken off the shelf (its file is a test's now, `tests/fixtures/`).

## The two clips

Each shelf sound has two clips of eleven seconds: **the place as it starts**, and **the place with this sound**. Both are the same sixteen beats (an A minor phrase
written for this project, `tools/trial/common.py`), rendered by the instrument's own sound code, in the place's own room, with nothing after: no gain and no limiter.
Only the 28 knobs differ, so if one is louder, the sound is louder.

They are a generic phrase, **not your tune**, and the card says so. They show what the knobs do to the place, not what your creation will sound like.

How they behave:

- Nothing is fetched or made until a Play button is pressed. There is one player; pressing the other clip moves it there, pressing the same one stops it.
- **Never on top of the instrument.** With Zoomies sounding on the page, Play doesn't start: it says to press Mute on Zoomies first. Your tune carries on, muted, and
  nothing in it changes. If Zoomies sounds again while a clip plays, the clip stops. (With an FM-1 the page can't know what you hear, so it plays.)
- Playing a clip reads nothing from the instrument and sends it nothing. No creation is opened, no box written, no port or permission asked for.
- Cancel and "Put this sound on" both stop the clip first. Cancel, the target's name, and the explicit button are as before.

**Clips that are no longer true are not played.** Each pair is put down with the place, the place's mark, the engine and the knobs it was made of
(`site/sounds/previews/previews.json`). The page plays it only if all four still match this Zoomies (`clipsOf` in `site/js/recipe.js`); otherwise it says the clips are
out of date and offers none. `node site/make_sounds.mjs --check`, which the site's tests run, fails on a stale pair, so whoever changes a place's sound or a shelf
sound is told to make them again. It renders nothing: no test makes audio.

What that can't see: a change to the sound code that moves no place's numbers and not the engine number. Make the clips again with any release that changes the sound.

## Making them

A maintainer's task, by hand, when the shelf or a place changes:

```bash
./build.sh --web && python3 site/build.py
python3 tools/recipes/previews.py --page && open app/build/recipes/index.html
```

It needs ffmpeg, numpy, scipy and node. It writes six AAC files, 762 KB together, and the page above to listen to them before committing. The site goes from 3.0 to
3.8 MB; a visitor downloads a clip only by pressing Play. Twelve sounds at most get clips. An AAC file isn't the same to the byte from one ffmpeg to the next, so the
SHA-256 of each untouched WAV is put down beside it.

## What putting a sound on still changes, and why this didn't fix it

**Since [Explore without losing your place](../explore/README.md) this is the old way**, used only for a Zoomies from 1.10.1-beta1 or before, and only when
asked. A newer one takes a sound note ([the contract](../explore/CONTRACT.md)): the rings stay, and HOME takes back the sound alone. The name still changes,
as it is made from the sound too. What follows is as it was written.

A sound goes on by sending the whole creation again with other numbers on its knobs, the way opening a creation always has. So:

- **Its name changes.** A creation has no name of its own: the instrument makes one from everything in it, the sound too.
- **Which notes were your own is forgotten.** The rings on notes you threw go, as whenever a creation comes in from outside. The notes stay.
- **HOME takes it back**: the old sound under the old name, with the same tune. Now tested against the simulator (`tests/share_test.mjs`). HOME does not bring the
  rings back.

Keeping the name and the rings would take a new message to the instrument ("only these 28 numbers") or a change to what a creation file holds. Neither was in this
sprint, on purpose. The card says all three before anything is pressed.

A sound is not a recording, and not an engine of its own. It is 28 numbers that mean something only in the place they were made for, in a Zoomies that has that place.

## Adding a sound

[site/sounds/README.md](../../site/sounds/README.md): a file, one entry with where it came from and who said it may be here, optionally its clips, and one command
that checks it. No uploading, no accounts, no ratings, nothing sent anywhere. Nothing is marked listened until a person says they listened.

## Tested

- `tests/share_test.mjs` (no browser): the shelf's words are cut to size and only ever text; a file name that could be an address is not offered; "listened" needs
  who and on what; clips of other numbers, another place, an older place or another engine are stale; a clip's name can only be one of ours; HOME after a sound.
- `tests/play_test.mjs` (a real Chrome, 360 wide, Play pressed from the keyboard): the card's facts; nothing fetched before Play; one player; stop; Cancel and Put on
  stop it; an FM-1 is sent nothing by a clip; not on top of a sounding Zoomies, and Mute lets it; stale and missing clips.
- **Not tested:** a phone, Safari, a real FM-1, a screen reader. Chrome's phone emulation is not a phone.
