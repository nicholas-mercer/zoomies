# Explore without losing your place

One sprint, four rounds, on `feat/explore-keep-your-place` from `main` at 480dc49 (1.10.1-beta1). Start a tune, add your own notes, try other sounds, come
back to the one you liked, save and reopen, without the tune being reset on the way. Not a sound or effects sprint: no knob, place, engine, timing or note
was changed.

**Released as 1.11.0-beta1 on 1 January 2027**, on the owner's word that the test build ran fine on his FM-1; which steps of the exercise below he did wasn't said.
What follows is as it was handed over, before that.

| # | Commit | What | Where |
|---|---|---|---|
| 1 | ca42058 | A Zoomies takes a **sound note**: 28 sound knobs and nothing else | firmware, [CONTRACT.md](CONTRACT.md) |
| 2 | 89f4857 | The Play page puts a sound on that way; the old way is offered by name, only to an older Zoomies, never by itself | website |
| 3 | 2736d44 | **One sound to come back to** on the Play page | website, [REFERENCE.md](REFERENCE.md) |
| 4 | 8d930a3 | "Save this sound" shows what was read and takes a name, a maker and notes; every card lists all 28 numbers | website |
| 5 | 1958bb0 | Three shelf sounds that each show one thing, marked not listened to | website, [EXAMPLES.md](EXAMPLES.md) |
| 6 | this one | This note, pictures, older notes brought up to date | words |

Each commit builds and passes its own tests. None is a release.

## What changed for a player

Before, putting a sound on sent the whole creation again. That forgot which notes were yours, dropped yarn in the air, let go of PAWS ON, started a
stopped band, and made HOME a reset of the tune too. Measured, not supposed: `tests/sound_only_test.py` shows rings 2 → 0 and the rest.

Now, on a Zoomies that says it can (`sound=1`):

- **A sound goes on and the tune plays on.** Your rings, yarn, who is resting, PAWS ON, and a stopped band all stay as they are.
- **HOME takes back the sound alone**, once. The display says `OLD SOUND` / `NEW SOUND`.
- **It is refused, whole, when it doesn't fit**: another place, or a knob turned since the page last read. The display says `SOUND NOT PUT ON`, the page says
  why, and nothing changed.
- **An answer that never comes is said to be unknown.** The page looks once and tells you which sound is playing. It never sends a second time by itself.
- **An older Zoomies** (1.10.1-beta1 and before) is never sent a sound note. The page says it is older and offers "Put it on the old way" with what that
  loses, to press or not.

![A sound to come back to, with two knobs different](img/reference.png)

The reference is one sound, kept in the open page only. It is not a box, a backup or a blind A/B test: the band doesn't stop, so you compare over music that
keeps moving.

![Save this sound](img/save-sound.png) ![An example that shows one thing](img/example-card.png)

## The new request, in short

Full text: [CONTRACT.md](CONTRACT.md).

| | |
|---|---|
| What | 48 bytes, `ZSND`, written to file 0 like a creation: version 1, engine 3, place, flags, check sum of the sound the asker saw, 28 knobs, CRC-32 |
| Can carry | BRIGHT to PICKLES. Not the four mischief knobs, not notes, tempo, key, place, mutes or gestures |
| Fits only | the place that is playing, over the sound the asker last read. Else refused with nothing changed (status 6, "the flash refused") |
| Applied | all 28 in one piece between two audio blocks. The same sound again is a no-op |
| Answer | the ordinary commit answer. A repeat of the commit is "out of order" (7), and is not applied twice |
| HOME | with flag bit 0: one step, the sound alone. Without (the reference going to and fro): HOME's memory is left alone |
| Kept | in memory like a turned knob; in a box or through power-off only by the saves that were already there |
| Says so | `sound=1;` in the hello's extras. The measuring, trial and feel builds keep their own tags after it |
| Boxes | a sound note to a box (files 1 to 16) is refused |

**Backward compatibility.** The creation file, the box format and the flash layout are untouched: a 1.10.1 box opens in this build and the other way. An older
website with this firmware works as before (it sends whole creations). This website with older firmware works as before too, behind one more button press.
No version number was bumped and no migration added.

## What was checked

| Check | Result |
|---|---|
| `python3 tools/lab/steady.py v1.10.1-beta1 now` | 32 scripts, 49 minutes, 44,974 MIDI messages, at both loads: **every sample and message the same** as 1.10.1-beta1 when no sound note is sent |
| `tests/sound_only_test.py` | the note, 19 malformed or mismatched ones refused with nothing changed, duplicate commit, HOME, PAWS ON, stopped band, box, power-off; MIDI out identical to the millisecond with and without a note |
| `tests/save_test.c` | round trip; every single flipped bit and every truncation refused |
| `tests/share_test.mjs` | the website against the real simulator: sent once, refused, lost answer, lost commit, never to an older one; save, link, reopen |
| `tests/play_test.mjs` | the page in Chrome with a made-up FM-1 and with the real wasm instrument: capable and older, refusal, unplug, the whole life of a reference, 360-wide with the keyboard, storage refused, markup and control characters in a name |
| `./tests/run_tests.sh`, `./tests/run_site.sh` | pass |
| CI on the pull request, at 1c18099 | simulator, site, workbench, FM-1 build and Vercel: all pass |

**Not checked.** Nothing ran on an FM-1: its response time, its load while a note arrives, and a cable pulled mid-note are in the exercise below. Web MIDI
in Chrome on a real port, Safari, Firefox, a phone and a screen reader were not tried. Nobody has listened to the three examples.

**Cost on the FM-1.** The note is applied with the existing `snd_set`, HOME reuses the memory it already had, and no queue was added: a note arrives through
the file transfer that was there. CI's FM-1 build at 1c18099 against 1.10.1-beta1's (3a46428): the image is 246,416 B, up 928 B; RAM `.data+.bss` 51,136 B of 98,304, unchanged; RAM code 3,668 B, unchanged; pool unchanged.

**The Workbench** was not changed. It doesn't put sounds on, and of the hello's tags it reads only `build` and `commit`.

## Trying it

```bash
git fetch origin && git switch feat/explore-keep-your-place && git submodule update --init
```

```bash
./build.sh --web && python3 site/build.py && python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site
```

Then <http://127.0.0.1:8480/play/>. The pull request also has a Vercel preview (behind your Vercel sign-in). The browser's Zoomies is this branch's
instrument, so it takes sound notes. An FM-1 needs CI's `zoomies-fm1-test-build` from the pull request, put on by you.

## Ten minutes

In the browser first (steps 1 to 5), then step 6 with an FM-1 if you choose to put the test build on one.

1. **A tune with your own notes.** Play page, "Here", start it, open HAUNTED BISCUIT under "Try one of ours". Throw a few notes and let one be caught.
   *You should see rings on yours.*
2. **Keep, and try.** Under "Just the sound": "Keep this sound as my reference". Open SLOW SWAY from the shelf, "Put this sound on". Then turn one sound
   knob by hand. *The tune and the rings carry on; the page says 2 knobs changed.*
3. **Compare and come back.** "Look again", then "Go back to my reference" and "Back to what I was trying" a few times. *The band never stops, your rings
   stay, and the list says which knobs differ.* Hold HOME once after putting a sound on: `OLD SOUND`, same tune.
4. **Recovery.** Open WARM WOOD, a sound for another place: *it can't be put on, and the card says which two places.* Open SLOW SWAY's card, turn a
   sound knob on Zoomies, then press "Put this sound on": *it says the sound changed since it looked; nothing changed.* Switch Zoomies off and on with the
   page's own buttons: *the reference is gone and the page says so.*
5. **Save and reopen.** "Save this sound", give it a name, download, open the file again: *same 28 numbers, your words as plain text.* Save the creation
   to a box and as a file, open each: *the sound you chose comes back with the tune.*
6. **On an FM-1** (test build). Connect, repeat 2 and 3. *Is the sound there at once? Any click or late note as it lands? Does PAWS ON stay under your hand?*
   Pull the cable in the middle of "Put this sound on": *the page says it doesn't know, the FM-1 keeps playing.* With 1.10.1-beta1 on it instead: *the
   page says it is older and offers only the old way.*

## Yours to decide

1. **The firmware half.** (a) Keep it for the next release as it is. (b) Try the test build on an FM-1 first, then decide. (c) Website half only for now:
   that needs nothing removed, since the page falls back by itself on older firmware. *Recommended: b.* The simulator says it is safe; only an FM-1 can
   say how it feels as a note lands.
2. **Refusal wording on the protocol.** A note that doesn't fit is answered with the file transfer's status 6, whose fixed text is "the flash refused".
   The page shows its own reason instead. (a) Leave it. (b) Ask for a new status in fm1-base, which is a pinned dependency and was not touched.
   *Recommended: a.*
3. **The three examples.** (a) Listen and keep those that teach something. (b) Leave them marked unlistened. (c) Take them off. *Recommended: a*, five
   minutes with step 2 above.
4. **The Workbench.** It could put a sound on the same way. Not started. (a) Not now. (b) Next. *Recommended: a*, until the FM-1 has said yes to 1.

## Not done, on purpose

No SEL modifier, new knob, engine or effect; no history beyond HOME's one step; no scenes; no recipe that crosses places; no upload or community shelf;
no new flash or creation format; no sound tuning, CPU, save-interval or sliced-flash change; nothing personal stored on the FM-1 (a sound's name, maker
and notes live only in its file).
