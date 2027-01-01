# The pets' instrument, made for a browser

An optional second view of the Zoomies on the website's Play page: big controls in plain words, for a thumb, a mouse or a keyboard. It is the same instrument
as the FM-1's panel shows, in the same frame, with the same sound. The panel is still what the page opens on, and nothing about it has changed.

**Open it:** the Play page with `?view=easy` on the end, or press "Big controls" above the instrument.

```
./build.sh --web && python3 site/build.py
python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site
```

Then <http://127.0.0.1:8480/play/?view=easy>, or the pull request's preview with `/play/?view=easy`.

| Laptop | Phone (Chrome's made-up one) |
|---|---|
| ![Playing, on a laptop](img/laptop-play.png) | ![Playing, on a phone](img/phone-play.png) |
| ![A performance: room 2 is on](img/laptop-perform.png) | ![A performance, on a phone](img/phone-perform.png) |
| ![Keep and share, by what you want to keep](img/laptop-keep.png) | ![Keep and share, on a phone](img/phone-keep.png) |

## What is in it

| On the page | What it is on an FM-1 | Notes |
|---|---|---|
| Switch on, Play / Pause, Mute | the frame's own buttons; PLAY | the pets' screen is the instrument's own, drawn again |
| Choose a feeling | PRESETS | a changed sound asks first, as TURN AGAIN does |
| Shape the sound: BRIGHT, FUZZY, BOUNCY, DREAMY | KNOB 1 to 4 in the room | the numbers are the instrument's |
| Add notes of your own | the sixteen white keys | pressed, lit, and how many of yours go round |
| Catch this bit | SEQ | |
| Hold to take back | HOME, held | says what it will do before it does; not an undo for every knob |
| Shape a performance | PAWS ON (black key 11) and its three faces | free, in time (with CHOP and SNAG), and THE BAND's room and finish |
| Keep and share, further down | unchanged underneath | now in three parts: the music, the sound, what you played |

**Only on the FM-1's panel:** ALGORITHM, the drop (REC), a new tune or sound (ARP), the boxes on the instrument (SAVE), sending a pet to bed, the five toys on
the black keys, going back four bars (SEQ held), the other pages of knobs, MISCHIEF, tempo and key, octaves, ASK A CAT, MASTER, and MIDI ports. If the panel is
on one of those pages, the big controls say so and rest their sliders and keys until you come back to the room.

How the two views share one instrument is in [CONTRACT.md](CONTRACT.md).

## What was checked, and how

| Checked | By |
|---|---|
| What the instrument says of itself matches what was pressed (36 checks) | `tests/now_test.mjs`: the browser build, no browser |
| One frame, one `AudioContext`, nothing loaded again on a change of view; nothing asked of the instrument while the panel is showing | `tests/easy_test.mjs`, headless Chrome |
| Press, hold, let go; two pointers; pointer cancel; key repeat; window blur; focus moving on; Switch off with a key down | same |
| A key the panel presses shows on the big controls, and each lets go of its own | same |
| A change of view with a note and a gesture held: all let go, no other note, the room stays on | same |
| Sliders, the changed-sound question, catch, take back, the three faces, room, finish, never mind, Stop now | same |
| Starting fails; an instrument that can't say how it is; the browser suspending the sound | same |
| The recorder keeps going through a change of view | same |
| With an FM-1 chosen, the big controls play the page's Zoomies and send the FM-1 nothing; a refused sound and an unanswered one are said as before | same, with a made-up FM-1 |
| 390 by 844 and 844 by 390: nothing off the side, every control at least 44 by 44, a touch holds and a cancelled touch lets go | same, Chrome's device emulation |
| Every test the Play page had before | `tests/play_test.mjs`, `keep_test.mjs`, `share_test.mjs`, `site_test.py`, unchanged but for sharing the made-up FM-1 |

**Not checked by anybody yet:** a real finger on a real phone or tablet; Safari and Firefox; a screen reader reading it aloud; a real FM-1 plugged in while the
big controls play; a beginner using it. The firmware for an FM-1 is not changed: `app/web.c` is compiled into the browser build only.

## Ten minutes, for somebody who has never seen it

Don't explain anything first. Watch, and write down where they stop.

1. **Start.** Open the link. *Do they find Switch on, and does sound come?*
2. **Choose a feeling.** "Make it feel different." *Do they move a slider or change the place? Do they notice the question when a changed place is left?*
3. **Add something.** "Put a few notes of your own in." *Do they find the keys, and see that the notes come round?*
4. **Recognise and remove it.** "Which notes are yours? Take them out." *Do they read the line under the keys, and hold "Hold to take back" long enough? Did it do what it said?*
5. **Shape a performance.** "Make it more exciting for a moment, then give it some room." *Do they open the section, hold something, find Room? Do they know the room is still on?*
6. **Finish.** "End it properly." *Finish on the next bar line, or Stop now? Did they know which was which?*
7. **Keep it.** "You want to carry on with this tomorrow." *Which of the three parts of Keep and share do they pick?*
8. **Return later.** Close the page, open it again, and bring it back. *Did what they kept do what they expected?*

Nobody has done this yet. The view should stay optional until somebody has.

## Turning it off

It is website code, one block of `app/web.c` that no FM-1 build compiles, and `app/web/emu/app_worklet.js`. Reverting the pull request puts the Play page back as
it was. Without the "Big controls" button and `?view=easy`, none of it runs: the page asks the instrument nothing it didn't ask before.
