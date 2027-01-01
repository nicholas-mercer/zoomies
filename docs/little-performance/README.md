# A little performance: room, build, return and finish

**In the ordinary build since 1.12.0-beta1** (1 January 2027), on the owner's word that it works on his FM-1, before anybody had listened to it. It began as an experiment
behind `TRIAL_PERFORM` in `app/trial.h`, which is now 1. With that at 0 the instrument is 1.11.0-beta1 to the sample and to the MIDI message, which
`tests/perform_test.py` asks every time. What follows was written while it was an experiment; where it says "experiment", read "how it came about".

- [AUDIT.md](AUDIT.md): what a player can already mean with the controls there are, and what is missing.
- [CONTRACT.md](CONTRACT.md): what the two new things do, what they never do, every edge, and the three mappings held against each other.

## What it is

Two things to ask the band for.

**Room.** Some of the band wait and less of the rest is let through, for as long as you say. The tune never waits. Say back, and everybody is there on the next bar
line; the way to that bar line is the build. So making room, building and bringing back are one thing, used in two directions.

**Finish.** The band plays on to the next bar line, lands on home once, in the place's own manner, holds it, and stops. PLAY still stops at once, always.

Neither writes anything into the tune, a save, a box or a shared link.

## To hear it: one command

```bash
python3 tools/perform/audition.py
```

It builds the browser's Zoomies with the experiment in it, renders the clips, and serves one page at `http://127.0.0.1:8377/`, on this computer only. Needs what
`./build.sh --web` needs and a C compiler. About two minutes the first time.

A quarter of an hour, in the page's own order:

1. **Play it** (5 minutes). The instrument, and beside it a panel with Room 1 to 4, Everybody back, Finish and Never mind, for a mouse, one finger or the keys
   1 to 4, 0, F and N. It says what is armed and in how many beats it lands. It can also keep the sound as a WAV.
2. **Things to try** (5 minutes). Nine of them, with boxes to tick.
3. **Listen blind** (5 minutes). Six pairs: LASER POINTER (rhythmic), UNDER THE SOFA (led by the bass), RAINY WINDOW (sparse and held), each with a room-and-back and an
   ending. In every pair the seed is the same and a hand does the same thing at the same off-the-beat moment: once with today's keys (pets sent to bed and called up; PLAY),
   once with the new ask. X and Y are shuffled on every load. A tick box plays both at the same loudness, by one gain for each whole clip. Four questions a pair: which
   felt done on purpose, in which you could tell what was asked, which you would rather play, and whether either kept you waiting. "Show which was which" then adds
   what the notes say. "Save my answers" writes a file here and sends nothing.

What the notes say about those twelve clips, which is not whether they are good:

| Place | Today's keys | The new ask |
| --- | --- | --- |
| LASER POINTER, room | 4 presses; the pets come back in the middle of the bar | 2 presses; back on the bar line |
| UNDER THE SOFA, room | 4 presses; back in the middle of the bar | 2 presses; back on the bar line |
| RAINY WINDOW, room | 4 presses; back in the middle of the bar | 2 presses; back on the bar line |
| LASER POINTER, end | quiet at once, in bar 12.6; nothing cut short in this take | quiet 1.0 s after the ask, on bar 13 |
| UNDER THE SOFA, end | 2 notes and a chord cut off | none cut; quiet 3.8 s after the ask |
| RAINY WINDOW, end | 2 notes and a chord cut off, one with 0.38 s still to go | none cut; quiet 8.4 s after the ask |

The last row is the one to be suspicious of: two bars of last chord at 70 BPM may be an ending, or may be a wait.

## On the FM-1

Two packages are built by CI for this branch, as the artifact `zoomies-fm1-EXPERIMENT-little-performance`: `zoomies-trial-perform.fwsc`, and the same timing itself,
`zoomies-trial-perform-measuring.fwsc`. Each says `TRIAL perform` and `perform=1` and its commit when a computer asks. `PACKAGES.json` beside them has their sizes and
SHA-256. They are built, and have never run on an FM-1.

**Ten minutes with one, if you want to** (nothing here is needed before the listening):

1. Put `zoomies-trial-perform.fwsc` on the way you put a test build on. The Workbench should show `TRIAL perform`.
2. Let it play. Press FX four times: SPACE, PAWS ON, IN TIME, THE BAND. The screen should say `1-4 tap: ROOM. 13-16: FINISH`.
3. Tap white key 2. The screen says `ROOM 2` and who waits, and their lights go dark. It stays. Tap white 2 again: `COMING BACK`, then `EVERYBODY`.
4. Tap white 4, then press HOME. You are on the first page, the room is still on, and a white key throws yarn into it. FX four times and white 4 again brings them back.
5. Back on THE BAND, tap white 14. `FINISH`. Tap it again before the bar line: `PLAYING ON`.
6. Tap white 14 and wait. Last notes, then `THE END`, and the PLAY light goes out. Press PLAY: it goes on.
7. Tap white 14 and press PLAY at once. It stops there and then.
8. With a synth or a computer on USB: is any note left hanging after `THE END`?
9. Does it click, stall or drop notes anywhere it did not before? If you have the time, the measuring package and the Workbench's load page for a few minutes of 3 AM
   with a room going on and off.

**For somebody who has never played it** (five minutes, and only if there is such a person): start it, say nothing but "make some space for yourself, then bring them back, then
end it", and watch. What they press first, and whether they say "it's over" or "did it crash" at the end, is the result.

## What it costs

| | |
| --- | --- |
| RAM | 128 bytes on the FM-1, from CI's build at 339136f: 51,264 of 98,304 against the ordinary build's 51,136. (32 of them in `music_t`, which it has twice; the rest is the screen's line of who waits and what it remembers to say.) None in a save |
| A tick of the music | on this Mac, LASER POINTER at ZOOMIES 100: within a few nanoseconds of what it was, and inside the run-to-run noise (`perform_test cost`). That says nothing about an FM-1 |
| Notes at once | an ending asks for at most six (the tune, G, one of Zed's, three of Mr. Pickles'), which an ordinary bar does too. The room only ever asks for fewer. The load guard and the six notes it protects are untouched |
| Flash | 5,388 bytes, from the same build: an image of 251,804 against 246,416. The package file is the same size either way, as it is padded |
| Flash writes | none more: it keeps nothing |

## What was checked, and what was not

Checked here and in CI: the engine against every MIDI message it sends, in all nine places (`tests/perform_test.c`); the ordinary build against 1.11.0-beta1, whole
simulator and renderer; the experiment unused against the ordinary build; the third face, the controllers and a file read over USB mid-room, in the experiment's simulator;
the audition page with a mouse, with keys and with a made-up finger, each by itself, and a recording through an ending (`tests/perform_test.mjs`).

Not checked by anybody: how any of it sounds. An FM-1. A real phone. A screen reader. Somebody who has never played Zoomies. Safari or Firefox (the page test runs in Chrome).

## What I would do with it

- **The ending: keep.** It is the one with evidence that does not need ears: nothing is cut, it is on home, and a synth on the other end is told properly. Its open
  question is only how long each place holds.
- **The room: listen to the four depths.** They stay four by the owner's choice. My guess was that two would be heard: some of them wait, and only the tune. The build on
  the way back is the least certain part of all, and may not be heard as one.
- **Drop nothing yet.** Nothing here has been listened to.

## Decided

By the owner, on 2027-01-01, before listening:

1. Both stay, to the next round.
2. Four rooms, as built.
3. On the FM-1 the room lives on THE BAND as a tap that stays until the same key is tapped again. HOME, FX and yarn are free while it is on. (Built after this answer;
   it was held before.)
4. RAINY WINDOW's last chord is two bars, as built.

Still nobody has listened, and nothing is on by default anywhere. No existing key does anything new.
