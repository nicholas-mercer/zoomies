# Just the sound: recipes, and a sound to come back to

A sound recipe (`.zoomies-sound`) is 28 knob positions for one place. It is not a recording and not a creation: it changes the sound and the tune plays on. Code: `app/web.c`, `site/js/recipe.js`, `app_file_*` in `app/app.c`. Tests: `tests/sound_only_test.py`, `tests/share_test.mjs`, `tests/play_test.mjs`.

## The request an instrument answers

### Why it exists

Without it, a sound can only be put on by sending the whole creation again with other numbers on its knobs (file 0 of the companion protocol). The instrument then does what
it does for any creation that comes in (`app_file_commit` → `become` → `apply(0)` → `play_become(&set, 0)`), and that, measured in `tests/sound_only_test.py`:

| Lost or reset by the old way | Why |
|---|---|
| Which notes are your own (the rings) | `play_become` is told "nobody knows whose notes are whose" |
| Yarn still in the air, and Pancake's pending answer | the music is replaced by the file's, which has neither |
| Up to a round trip of the tune | the file is what was playing when it was *read*, and it is played from there |
| Hands on PAWS ON | `apply` lets go of every gesture (`lean_drop`) |
| The ten seconds in which HOME puts notes back | `apply` ends them (`ui.out_t`) |
| A stopped band stays stopped | a creation that comes in starts playing |
| HOME's memory | it is taken for the whole creation before, and going back to it is a musical reset too |

### The request

A **sound note**, 48 bytes, little end first, written to file 0 ("what is playing") the way a creation is: begin, data, commit, with the protocol's CRC-32 over it.

| At | Bytes | What |
|---|---|---|
| 0 | 4 | `ZSND` |
| 4 | 1 | version, 1 |
| 5 | 1 | engine (`SAVE_ENGINE`, 3) |
| 6 | 2 | length of what follows before the check sum, 36 |
| 8 | 1 | the place it is for (`vibe`, 0 to 8) |
| 9 | 1 | flags. Bit 0: HOME may take this back. All other bits 0 |
| 10 | 2 | 0 |
| 12 | 4 | CRC-32 of the 28 knobs the asker last read from this instrument: the sound it believes is playing |
| 16 | 28 | BRIGHT to PICKLES, each 0 to 100 |
| 44 | 4 | CRC-32 of bytes 0 to 43 |

**Accepted fields: those, and no others.** The four mischief knobs (TANGLE, LEAP, TRIP, LEASH) are music and cannot be sent. PAWS ON gestures are not in it:
they were never part of a creation.

**Checked whole before one knob moves**, in this order, and any failure changes nothing at all:

1. Size, tag, check sum, version, engine, length, the unused bits and bytes, every knob 0 to 100, the place a number this Zoomies has (`sound_read`, shared by
   the FM-1 and the page).
2. The place is the one playing now. A sound means something only in the place it was made for ([places](places.md#the-hidden-half-and-why-a-recipe-stays-in-its-place)).
3. The 28 knobs playing now are the ones the asker said it saw. If a knob was turned, a box opened or another sound put on since, it is refused: the asker
   looks again and shows the player what would change *now*.

The hidden sound of the place (its "mark") is not checked by the instrument. It is the page's to warn about, as before.

### Who it applies to

The instrument that receives it, and what that instrument is playing when the commit arrives. There is no device number in it. What keeps a late request off
the wrong instrument:

- The page makes a note from what it read over **one connection** and sends it over that same connection. A connection that went away stays gone (`carry.js`,
  `gone`); plugging in again is a new one, and nothing made for the old one is sent on it.
- The note names the place and the sound it was made against. Another instrument, or this one later, takes it only if it is in that place with exactly that
  sound, and then it does exactly what the player was shown.

**The tune is deliberately not part of the check.** An uncaught tune changes all the time, and a sound that could only go on a tune that stood still could
never go on. Tempo, key, the seed, who is awake, caught or not: none of it is looked at, and none of it is touched.

### What happens when it is taken

In the main loop, where every file from a computer is handled: never in the audio interrupt, no flash, no allocation, no waiting.

- `set.p[0..27]` become the note's numbers, and the 28 targets of the sound are handed over **together, with the interrupt held off** (`plat_lock`): the audio
  sees the old 28 or the new 28 at its next block, never a mix. From there each glides as any knob does (about 35 ms).
- Nothing is asked of the music. No `play_become`, no command in the queue: the seed, patterns and where each is, what was learned, rings, yarn in the air,
  a pending answer, caught or not, tempo, key, whether it plays, and the input rules are not read and not written.
- **A hand on PAWS ON stays on.** The base moves under it; the gesture goes on from the new base, and letting go comes back to the new base.
  A creation read, saved or shared meanwhile has the base numbers, as always.
- The pets are not told (no mood changes: moods can get into the music).
- It counts as a change for "your place", which is written on its usual schedule, exactly as after a knob is turned. **No box is written.** Keeping it is
  SAVE, as ever.

**The same sound again is nothing.** If the 28 numbers are the ones playing, the answer is "taken" and not one byte, message, save timer or HOME step changes.

### The answer

The commit's own answer, as for any file: **0, it is on**, or **6, it was refused and nothing changed** (the FM-1's screen says which: another place, or the
sound was changed meanwhile). The page then reads what is playing again to say why in its own words.

**No answer is not a no.** If the commit's answer is lost, the page says it doesn't know, reads what is playing, and tells the player which it was. It never
sends the note a second time by itself. The transport underneath may repeat a *frame* whose answer didn't come: a data frame again is not written twice, and a
commit again is answered "out of order" and does nothing (`base/docs/COMPANION.md`), so one press is one change at most. And a note sent twice on purpose is
refused the second time, because the sound it was made against is no longer the one playing.

### HOME

The one undo step there is stays one.

- A note with flag bit 0 (**the page's "Put this sound on"**) takes HOME's memory for **the sound alone**: the 28 numbers from before. Hold HOME: "back to
  before the new sound". It puts those 28 back through the same door, and nothing else: no rewind, the rings stay, a stopped band stays stopped. Hold again:
  the new sound is back.
- A note without it (**going to the reference and back, Round 2**) doesn't touch HOME's memory at all. Comparing ten times leaves what HOME would do exactly
  as it was.
- Notes of your own still go first, as before: thrown after the sound, they come out before the sound goes back.
- Whatever took HOME's memory before is replaced, as by any big change. Anything that takes it afterwards (a new tune, a box, a place, a creation from a
  computer) replaces this.
- HOME shows what it will do before it does it, and letting go in time still cancels. If a sound arrives while HOME is held, it does nothing and says so.
- Knob turns are not undone by HOME, as before. Nothing else about HOME changed.

### Older Zoomies

A Zoomies that can do this says so: `sound=1` in the tags of its answer to "who are you" (`APP_COMPANION_EXTRAS`, which was empty before). The page asks
first and sends a sound note only to one that says it. To 1.10.1-beta1 and earlier it offers the old way under its own name, with its losses listed, or
nothing. It never falls back by itself.

(An older Zoomies that is sent a note anyway, by a tool, answers 6 and says "NOT OPENED: that is not one of ours". Nothing changes.)

The file list is as it was: seventeen files. Nothing about a `.zoomies` file, a box, a link or the flash changed, and `SAVE_VERSION` is still 5.

## A recipe file

### What is in one

```json
{
 "zoomies-sound": 1,
 "name": "SOFT RAIN",
 "world": { "id": 6, "name": "RAINY WINDOW" },
 "engine": 3,
 "mark": "7a859bd2",
 "knobs": [42,50,50,70,24,20,0,12,0,0,8,0,53,66,84,4,8,16,0,42,52,84,94,0,80,66,60,54],
 "by": "the Zoomies project",
 "notes": "Rain on the glass, and nothing in a hurry."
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

### What the page checks before anything is used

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

- **The same place, or not at all.** A recipe made in 3 AM is refused on a creation in SUNBEAM, with how to get there. Why: [places](places.md#the-hidden-half-and-why-a-recipe-stays-in-its-place).
- The new creation is made by the instrument's own code, which refuses numbers it wouldn't take and seals it with its own check sum.
- It is read back, and place, tempo, key, mood, caught or not, and song or not are held against the one before. If anything but the sound moved, it is left alone.
- The card shows which knobs would change, from what to what, the target's name, and Cancel beside Put it on.

### What putting one on does, and doesn't

A Zoomies from 1.11.0-beta1 on is sent only the 28 numbers, as a sound note (above), and keeps its rings. What is said here and below is the older way, still offered by name for an older Zoomies.

**Kept:** the seed, all four patterns and their lengths, where each one is, what was learned, tempo, key, mood, swing, octave, the place, the four mischief knobs,
caught or not.

**Changed, and the page says so before you press:**

- **Its name.** A creation has no name of its own. The instrument makes one from everything in it, the sound too, so another sound is another name. The card shows
  the name it would have.
- **Which notes were your own.** The rings on notes you threw are forgotten, as they are whenever a creation comes in from outside. The notes themselves stay.
- **HOME takes it back**, as with anything that came in.

Nothing is written to a box. To keep it, save it to one as usual.

### The shelf

`site/sounds/` has a few sounds of ours and a list of them, `shelf.json`. Each entry says what the sound is for and whether a person has listened to it: nothing is marked listened until somebody says they did. They are written by `site/make_sounds.mjs`. [site/sounds/README.md](../../site/sounds/README.md) has the template and what to ask before adding somebody's sound.

There is no uploading, no account and no server. A sound gets on the shelf by a pull request.

## The shelf's clips

### The two clips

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

### Making them

A maintainer's task, by hand, when the shelf or a place changes:

```bash
./build.sh --web && python3 site/build.py
python3 tools/recipes/previews.py --page && open app/build/recipes/index.html
```

It needs ffmpeg, numpy, scipy and node. It writes two AAC files for each sound, and the page above to listen to them before committing. A visitor downloads a clip only by pressing Play. Twelve sounds at most get clips. An AAC file isn't the same to the byte from one ffmpeg to the next, so the
SHA-256 of each untouched WAV is put down beside it.

### Adding a sound

[site/sounds/README.md](../../site/sounds/README.md): a file, one entry with where it came from and who said it may be here, optionally its clips, and one command
that checks it. No uploading, no accounts, no ratings, nothing sent anywhere. Nothing is marked listened until a person says they listened.

## A sound to come back to

On the Play page, under "Just the sound". You like the sound that is playing: keep it as your **reference**, turn knobs or try other sounds, and come back to it.
Only the sound goes to and fro; the tune plays on.

There is **one** reference. It is 28 numbers and the place they are for. It is not a creation, not a box, not a backup and not a recording, and it is kept
nowhere but in the open page.

### The buttons

| Button | What it does |
|---|---|
| **Keep this sound as my reference** | Reads what is playing and remembers its 28 sound knobs and its place. Changes nothing on Zoomies, saves nothing |
| **Go back to my reference** | Puts the reference's sound on what is playing. The sound you leave is remembered as "what I was trying" |
| **Back to what I was trying** | Puts that sound back on. Press the two in turn to compare |
| **Look again** | Reads what is playing and says how it differs from the reference. Changes nothing |
| **Replace my reference with this sound** | The same as Keep, once there is one. The one before is forgotten, and it says so |
| **Forget my reference** | Forgets it. Changes nothing on Zoomies |

### What it is not

**Not a blind A/B test.** The band isn't paused, rewound or played again for the comparison, so you compare over music that keeps moving: the second
listen is of other bars, maybe with other notes. For the same bars twice, use `sh tools/audition.sh` or the two clips on a shelf sound's card.

**Not storage.** To keep a sound for good: "Save this sound" (a file), or SAVE the creation to a box.

### What happens when

| | |
|---|---|
| **Go back, again and again** | The first time sends the reference. After that, if nothing changed, it says the reference is on already and sends nothing |
| **A knob turned after coming back, then "Back to what I was trying"** | That turn is in neither memory, and going on would lose it. The page stops and says so. Keep it as your reference, or press again to let it go |
| **A knob turned while trying, then "Go back"** | Nothing is lost: the sound you leave, with that turn, becomes "what I was trying". What was there before is forgotten: there is one |
| **Keep, with a reference already** | Replaced. "What I was trying" is forgotten with it |
| **A creation opened, a new tune, a box** | The reference stays. It is a sound: it goes on whatever is playing in its place |
| **Another place** (on Zoomies, or a creation from one) | Not put on, and the page says which two places. It is still kept, and works again back in its place |
| **The other Zoomies chosen** (browser or FM-1) | Not offered there, and never moved across. It says whose it is. Choose that one again and it is offered again |
| **HOME on Zoomies, a clean slate** | The reference is the page's, so it stays. HOME's own memory is untouched by going to and fro |
| **Switch off, unplug, Factory reset, Connect again** | Gone, and the page says so. A connection that comes back could be another FM-1, so nothing is carried over to it |
| **The page loaded again or closed** | Gone. Nothing was written down |
| **An older Zoomies** (1.10.1-beta1 or before) | No reference is kept: it can't change only its sound, so there would be no coming back. The page says so |

### What the page says it knows

The line under the heading says how what is playing differs from the reference **when the page last read it**, with the time. The page reads when you
press something that needs it (Keep, Go back, Back, Look again, opening a sound's card, Save this sound) and is told when Zoomies takes a sound from
it. It never asks by itself, so a knob turned on Zoomies is not shown until the next read, and the line says as much. Nothing is polled.

If Zoomies doesn't answer a sound that was sent, the page doesn't guess: it reads what is playing and says which it was, or that it can't tell.
It never sends a sound twice by itself.
