# Ask a cat

What changed in the help, the words and the gestures, and how it was checked. No sound, music, MIDI, pet, save-format or release code
changed for it.

![Before and after, the four speakers, and what each page says](img/help/sheet.png)

## The gesture

Hold GLO to ask, let go to read, tap to go back.

| Do this | It does this |
| --- | --- |
| Tap GLO | THE BAND. From THE BAND: help. From help: exactly the page you came from |
| Hold GLO, touch something | Its card, at once. The touch does nothing else |
| Hold GLO alone, 0.7 s | Help opens with a welcome card, and stays when you let go |
| Touch something in help | Its card, however often you press it |
| Hold GLO alone in help, 0.7 s | GLO's own card |

- GLO being down is enough to make a touch a question. Nothing waits to find out, and no other control waits for anything new.
- THE BAND now opens as GLO is let go, up to 0.7 s after it was pressed.
- What you press as a question stays one until you let go of it, even if help has closed by then.
- A performance key held since before keeps its effect until you let go of it. A longer hold still being counted (HOME, ARP, SEL,
  PLAY, a box) is called off when help opens.
- Knobs are read all the time and thrown away in help, so nothing is played back afterwards.
- A clock coming in still starts, stops and leads. Saving goes on.
- Asking marks "hold GLO" as tried, so the room stops suggesting it. That is the only thing help writes down.

### What had to move

| Before | Now | Why |
| --- | --- | --- |
| GLO held 1.2 s: the vibe's tempo, key, mood and swing | **Hold any white key at THE BAND, 1.2 s** | The keys there already set the tempo, and the page says so in words. HOME held takes it back, which it did not before |
| The same press again did the thing | It explains it again | "Nothing changes" had an exception |
| Help closed by itself after 40 s | It never does | Reading time is yours |
| Help always went back to the room | Back to the page you asked from | You asked because you were using it |

Nothing is on a double tap.

**MASTER cannot be asked about.** The FM-1 gives the app its level and not its movement, so it always sets the volume.

## The words

A card says what the control does to the music, then how to work it. A remark comes last, if there is room. A coloured line says how
it is right now, from the real state, looked up once so it does not change while you read.

| | Before | Now |
| --- | --- | --- |
| KNOB 1 to 4 | One card for all of them | One each, 36 in all. BRIGHT: "The filter. Left: dark and soft. Right: sparkle! Turn it slowly while we loop. Sunbeam acquired." |
| TAIL | (the same card) | G: "The quiet end of each note. Left: it stops. Right: it hangs on for seconds. I was comfortable." |
| White keys | Yarn, on every page | Yarn; at THE BAND the tempo; at the boxes, whether that box is empty or full, and what is in it |
| A failed save | "could not save. Trying again" | "older saves are safe. Trying again" |
| PRESETS, with a changed sound | "this sound is changed, and would go" | "leaving drops your sound changes" |
| WIGGLE | "movement" | "how the sound moves by itself" |

"Older saves are safe" holds because each save goes to a second copy, and the first is left alone until the new one is whole.
`tests/save_test.c` cuts the power at every page of a save to check that.

### Whose words

`ASK` in `app/ui/help.h` is the loop's, and doesn't change. Where the living band means something else, `ASK_ELSE` has another card for it, and a few more for where the tune is G's: white keys, SEQ, TANGLE, LEASH; then how loud
Pancake and G are, and black keys 1 and 2. Which one you get goes by **the tune that's playing**, not by the build: an old creation keeps the explanation it had. The words file for screen readers holds none of the cards, so it didn't change.

### What has a card

| | Cards |
| --- | --- |
| Knobs 1 to 4: the room, TONE, CLAWS, TOUCH, WIGGLE, SPACE, THE CREW, MISCHIEF, THE BAND | 36. The boxes use the room's, and the household THE CREW's |
| SELECT, ALGORITHM, PRESETS | 3 |
| White keys: yarn, tempo, an empty box, a full box | 4 |
| Buttons | 14 |
| Black keys, counted from the left | 11 |
| Welcome | 1. It suggests the next thing you have not tried |

The cards, the "Now" lines and the hints share one place each (`app/ui/help.h`, `HINT` in `app/app.c`). The screen reader is given the
same card: name, explanation, how it is, the way out, once.

## Checked

| | |
| --- | --- |
| `tests/help_test.py` | 38 scripts, 634 checks. Every knob, button and key, from every page: the right card, and back to the right page. Each held control let go after help has closed. Several at once, a clock starting and stopping, a full and an empty box, a save that fails, the screen reader |
| The same 50 seconds, twice | Once left alone, once with everything asked about from the room, the boxes and THE BAND, long holds included. The same 630 MIDI messages went out, and 21 values were the same afterwards, among them every sound control, the tune, tempo, boxes and how well the pets know you |
| `app/tests/help.txt` | A tap at 600 ms, help from 700 ms, open after 90 s, and every line measured against its card |
| `./tests/run_tests.sh` | All passed |
| `./build.sh --host`, `--web`, `--rfm1` | Built. `app.wasm` 259,175 bytes (253,717 before), the package 330,429 (324,388 before) |
| Screens | Every card looked at in the simulator, 240 x 240 |

Not checked, because it needs hands:

- Whether 0.7 s feels right on the real GLO button, and whether anyone opens help when they meant THE BAND.
- Whether holding GLO and reaching for KNOB 4 is comfortable with one hand.
- Whether someone who has never seen it finds "hold GLO", and whether the jokes last.
- How it sounds in a real screen reader. The words sent were checked, not listened to.

## Try it: three minutes

In a browser, Shift+Enter on GLO holds it down, and again lets it go.

1. Let it play. Hold GLO and turn KNOB 1. The sound stays put, and Pancake explains. Let go and read.
2. Tap GLO. You are back. Now turn KNOB 1 for real.
3. Tap a white key. Hold GLO and press SEQ, and Zed explains. Tap GLO, then press SEQ.
4. Press ENV. Hold GLO and turn KNOB 3, for G. Tap GLO: still at TOUCH.
5. Press SAVE. Hold GLO and press any white key: nothing is packed. Tap GLO, and press an empty one.
6. Tap GLO, turn TEMPO, then hold a white key until it says "AS THE VIBE HAS IT".
7. Hold GLO and press REC. Then go and do it.
