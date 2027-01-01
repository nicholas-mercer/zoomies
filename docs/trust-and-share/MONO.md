# One loudspeaker: what is left

The last sprint found, by reading the numbers, that RUST CLAWS' and TOY BOX's chords would vanish on one loudspeaker
([WORLDS.md](../character-and-performance/WORLDS.md), "Found on the way"). This is that finding rendered, measured and made listenable, with one experiment beside it.

> **What the owner found and chose, 31 December 2026**, after listening to the page below and to his FM-1:
>
> - **An FM-1's own speaker has RUST CLAWS' chords.** Heard on his, running 1.10.0-beta1, PICKLES up and the others down. So that speaker does not add left
>   and right, and nothing was wrong there. Heard, not measured, on one FM-1.
> - **The experiment is RUST CLAWS' sound now** (`TRIAL_WORLDS` 15 in `app/trial.h`), for the places that do add the two: a browser or a phone on one
>   speaker, a recording played on one. He took it as it is, and the chords in the echo and the room are fine by him.
> - **It is 1.10.1-beta1's,** on his word (1 January 2027). 1.10.0-beta1 has RUST CLAWS as it was. TOY BOX is as it was and stays so.
>
> The rest of this page is as it was written before he listened: "as it is" means 1.10.0-beta1's, and "the experiment" is what he chose.

```bash
python3 tools/mono/check.py && open app/build/mono/index.html
```

About a minute. Needs `numpy` and `scipy` (`tools/lab/requirements.txt`), and no ffmpeg. It prints the table below and makes one page with every clip four ways: both
sides as rendered, left alone, right alone, and the two added. Nothing is made louder. The untouched 24-bit files are linked beside each.

## What was found

**It is exact cancellation, not a loss at some pitches.** In those two places Mr. Pickles' chords are two saws a note, and each ear gets one minus the other
(`chord.cross` −1.0 in `app/vibes.h`; `pads()` in `app/sound/sound.c`). The left is the right upside down, sample for sample. Added, they are exactly nothing: every sample is 0 (the tables say 120 dB, which is only where the
measurement stops counting).

Two things follow that nobody had written down:

- **The echo and the room have never heard these chords, on headphones either.** Both are fed what the two sides share (`0.5f * (l + r)` in `sound.c`), and these
  chords share nothing. In RUST CLAWS and TOY BOX Mr. Pickles is always dry. Turning ECHO and ROOMY all the way up changes his chords by not one sample.
- **SWIRL brings some of them back.** It crosses the two sides with different delays. With SWIRL a tenth of the way up the chords alone lose 27 dB where left and right
  are added, at a third 17 dB, all the way 7 dB. Both places start with SWIRL at nothing, and DREAMY above the middle raises it (at 75: 19 dB). So "gone" is true with the
  knobs where these places start, and for as long as SWIRL stays down.

What that does to the music, with left and right added and halved:

| dB lost | chords alone | one phrase, all four | its own music | chords under the phrase: two ears → one speaker |
|---|---|---|---|---|
| **RUST CLAWS** | **gone** | 4.7 | 4.2 | 2.0 → not there |
| **TOY BOX** (off the shelf) | **gone** | 5.0 | 3.7 | 1.6 → not there |
| BLACK FUR | 10.1 | 0.8 | 1.8 | 8.7 → 18.0 |
| UNDER THE SOFA | 1.9 | 0.5 | 0.6 | 6.0 → 7.4 |
| LASER POINTER | 1.6 | 1.1 | 1.3 | 1.1 → 1.6 |
| BIG ROOM | 1.3 | 1.0 | 1.2 | 5.0 → 5.4 |
| RAINY WINDOW | 0.3 | 0.6 | 1.1 | 9.9 → 10.5 |
| SUNBEAM, 3 AM | 0.3 | 0.2, 0.3 | 0.4 | 3.8 → 3.9, 2.1 → 2.3 |

"Its own music" is 24 seconds from seed 16001 with a key thrown at bar 4 and the tune caught at bar 6, the same in every place. The phrase is the sixteen beats of
`tools/trial/common.py`. In RUST CLAWS the chords are the second loudest thing there is, 2 dB under the whole band. On one speaker the harmony is simply missing, and
what is left is the tune, the sparkle and G.

With the knobs elsewhere RUST CLAWS' own music loses 13.6 dB with PICKLES all the way up, 3.6 dry and narrow, 3.8 wide and wet (SWIRL all the way). So it is worst
exactly when somebody turns the chords up to hear them.

**BLACK FUR is the same idea done by half** (`cross` −0.5): its chords lose 10 dB evenly at every pitch, and are still there. That is a side-heavy sound, which is a
choice, and nothing here calls it a fault. **No other place is affected.** Every place loses 2 to 4 dB with WIDE, SWIRL and ROOMY all the way up, as anything wide does.

## Which speakers add left and right

This is the part that can't all be proved from here.

| Where it plays | What happens to left and right | How sure |
|---|---|---|
| The website in a browser, into one speaker | The browser adds them and halves: that is what Web Audio's down-mix to one channel is | By its specification. Not tried on a phone |
| A phone's one speaker, a small Bluetooth speaker | Usually added. Some phones play only one side, some have two small speakers | Not measured. It differs by device |
| A saved WAV ("Keep the sound"), sent to somebody | Stereo in the file; whatever plays it decides | As above |
| FM-1, USB audio into a computer | Two channels, 16 bits; nothing in the firmware's way out adds them (`app/app.c`, `base/bsp/chip/usb.c`) | Read in the code, not traced packet by packet |
| FM-1, headphones | The firmware gives a separate chip left and right (`base/bsp/boards/fm1/fm1_audio.h`). Two channels as far as the code goes; the jack's wiring is not in it | Read in the code as far as that chip |
| **FM-1, its own loudspeaker** | **Since heard: it has the chords, so it doesn't add them (above).** Before that: not known. Nothing on the firmware's way out adds left and right. How the board joins them for its one speaker is wiring: it could add them, play one side, or something else | **Nobody has measured it.** If it plays one side only, RUST CLAWS loses nothing there |

Zoomies has no Bluetooth audio (`ble = false` in `app/fm1.toml`), so that is not a way out.

So the claim that stands is: wherever left and right are added, RUST CLAWS and TOY BOX have no chords while SWIRL is down. Whether an FM-1's own speaker is such a
place takes two minutes with one: a fresh RUST CLAWS (SWIRL at nothing, DREAMY in the middle), PICKLES all the way up, the other three pets down, headphones out. If the
chords are there, the speaker doesn't add. The listening page does the same for a phone.

## The experiment: half of it, for RUST CLAWS only

One number, in one place (in no ordinary build when this was written; the ordinary one since he chose it): `chord.cross` −1.0 → −0.5 (`app/trial/worlds.h`, `TRIAL_WORLDS` bit 8). That is what BLACK FUR has always had, so it is
a sound the instrument already makes, and no new code. The chords are then 10 dB down where left and right are added (a tenth of their power, about a third as strong).

| RUST CLAWS | as it is | the experiment |
|---|---|---|
| Chords alone, lost on one speaker | gone | 10.0 dB |
| One phrase, all four | 4.7 dB | 3.1 dB |
| Its own music | 4.2 dB | 2.8 dB |
| Chords under the phrase, one speaker | not there | 9.8 dB |
| PICKLES all the way up | 13.6 dB | 8.0 dB |
| Chords in each ear | −19.8 dB | −21.9 dB |

**What it gives up.** Each ear has its saw and half of the other upside down, where it had all of it. The chords are 2.1 dB quieter in each ear, and the beating between
the two saws no longer falls all the way to silence. Left and right are still far more opposite than alike (−0.8 where they were −1). Whether that is still "a clang out
of tune with itself" or has gone polite is the one thing this can't say, and the only thing that matters. Nothing was turned up to make up for it.

**And one thing it adds, which is more than a number:** the chords now share something between the sides, so the echo and the room hear them for the first time. Where
RUST CLAWS starts (ECHO 18, ROOMY 30) that is faint. With ECHO and ROOMY all the way up, the chords alone have a tail about 45 dB down two seconds after they stop, where
there was silence. SNAG, which replays the echo's memory, would catch them too. RUST CLAWS is meant to have "a short hard room"; whether chords in it are right is for ears.

Other numbers for `cross`, if half is too much or too little (chords alone): −0.8 loses 19 dB, −0.65 loses 14, −0.5 loses 10, −0.35 loses 7, −0.2 loses 5.

**Nothing else moves.** With the experiment built in, every other place is the same to the sample, and RUST CLAWS plays the same notes (`tests/mono_test.py`).

**If it were ever made the ordinary sound:** every creation kept in RUST CLAWS would sound different, in a box, in a file, in a link. Their bytes would not change. A
sound recipe made in RUST CLAWS before would say the place has been changed since. That is a release with its own number and a line in its notes, as the three places of
1.10.0-beta1 were, and it is the owner's to decide after listening. TOY BOX is left as it is: it is off the shelf and only kept so that old creations stay as they were.

## Playing the experiment

| What | Command | What it says it is |
|---|---|---|
| In the simulator or a browser | `python3 tools/trial/build.py mono --host`, or `--web` | TRIAL mono |
| On an FM-1 | `python3 tools/trial/build.py mono` (the same instrument as `./build.sh` since he chose it, under a trial's name) | TRIAL mono, with its commit; size and SHA-256 in `PACKAGES.json` beside it |

It is the ordinary 1.10 instrument with that one number changed. It is not a release, and no installer offers it.

## What is tested, and what is not

`tests/mono_test.py` (a few seconds, nothing to install, part of `tests/run_tests.sh`):

- The check calls a sound that cancels but for a thousandth "gone", and leaves alone two noises with nothing in common, a half-opposite pair, and a plain mono sound.
- Added into one loudspeaker, chords are gone in RUST CLAWS and TOY BOX and in no other place. A third place would fail, so that it is noticed and written down here.
- The experiment keeps RUST CLAWS' chords, differs in RUST CLAWS only, and plays the same notes.

**No build fails for being wide.** There is no threshold on how alike left and right must be: only "gone" (40 dB or more) is a verdict, and only where it is news.
Everything else is a number on the listening page.

Not tested: any phone, and the new RUST CLAWS on an FM-1. The owner has heard the speaker and the experiment (top of this page).
