# Screen polish

29 December 2026, on top of the [version 1 candidate](V1-CANDIDATE.md), not committed. Only the screen changed: no sound, save, MIDI or
control does anything different. It has run in the simulator and the browser, never on an FM-1.

![Before and after, twice their size](img/ui/sheet.png)

Each picture is the simulator's own 240 x 240 screen, from the same script run on both builds, enlarged by whole pixels. The originals
are in [img/ui](img/ui).

## What was wrong

- **The rough labels were in the letters, not the browser.** The page already enlarges the screen by a whole number without smoothing.
  But fm1-base fits its letters to pixels up and down only. An upright 1.5 pixels wide was spread over two or three grey columns,
  differently on each side of an H. The labels were also the lightest weight, in the dimmest colour.
- **The title had 3 clear rows above it and 7 under it,** so it hung from the line and not over its own words.
- "Not saved" hid "following the clock". The drop shook the words with the room. Running paws were cut off by the line.

## Two treatments

Both ran in the real renderer, with the same MISCHIEF moment and poses.

| | A, kept | B, dropped |
| --- | --- | --- |
| Labels | Capitals, Bold 14 | Title case, SemiBold 15 |
| Title | Bold 22 | SemiBold 20, title case |
| Floor | A ledge the pets sit on, and the foot under it | Pets 5 pixels over a thin separate line |

B was narrower, but quieter at native size, and its pets hovered. The less condensed Barlow was only tried as a still, not in the firmware:
its capitals had to go down to 13 pixels (9 rows tall) to fit a column.

## Letters

Still Barlow Semi Condensed, from the files fm1-base already has (SIL Open Font License 1.1, `base/assets/fonts/Barlow-OFL.txt`). No
font was added. `tools/gen_type.py` stretches each letter by less than a pixel so its uprights start on a pixel and are a whole number wide.
It writes `app/ui/type.h`, which is kept, so a build needs nothing new. Running it twice gives the same file.

| Role | Face | Capitals | For |
| --- | --- | --- | --- |
| `UI_LABEL` | Bold 14 | 11 rows | Knob names |
| `UI_TITLE` | Bold 22 | 16 rows | Where you are, and a value. Digits are all 12 wide, so a value stands still |
| `UI_TEXT` | SemiBold 13 | 9 rows | Explanations and status |
| `UI_BODY` | SemiBold 15 | 11 rows | ASK A CAT |

The big tempo and key on THE BAND, and the clock in 3 AM, keep fm1-base's large face. So do its own screens (crash, update, calibration),
which are untouched.

## Space

The numbers have names at the top of `app/ui/room.h`: 8 pixels at the edge, 4 between things that belong together. The build stops if the
foot's lines or a label and its ball get closer than that.

| | Before | Now |
| --- | --- | --- |
| Clear rows from floor to title | 3 | 6 |
| Clear rows from title to the line under it | 7 | 5 |
| Knob columns | 60 apart, PANCAKE 3 pixels from the glass | 58 apart, 6 from it |
| Page dots | Beside the subtitle, gone if it was long | Beside the title, always there |
| Status | Two places for three states | One place each |

The tune's height range went from 6 to 5.5 pixels a step to make room.

## Colour and movement

- Words are now each vibe's soft colour taken halfway to white. Contrast with the background is 10.3 to 11.1 in all eight; it was 4.6
  to 5.9. The soft colour itself is left for scenery.
- White still means "being touched" or "sounding now". Red still means something went wrong, and always has words.
- In Mr. Pickles' drop the room jumps and the words do not. Over 60 pictures of a drop, the knobs' strip never changed and the foot changed
  once, when its words did.

Three phrases are shorter, to fit: "following clock", "ALGORITHM: calm to chaos", and Mr. Pickles' "shadow" (was "your shadow").

## Checked

| | |
| --- | --- |
| `./tests/run_tests.sh` | All passed |
| Words that fit | `expect toowide 0` in `app/tests/help.txt` now covers every knob name against the glass and its neighbour, titles beside a value, every vibe, page, explanation and help line, the household's words, and the three states at once |
| Looked at | Every page, all eight vibes, a value at each end, playing and paused, boxes empty and full, the drop, all three states together |
| `./build.sh --web` | Built, and seen in a browser at an exact 2x and at the page's usual size, from a separate address with nothing saved |

`app.wasm` went from 257,023 to 253,717 bytes, because old faces are no longer linked. The new letters are 33,158 bytes. On the FM-1 the
sum may differ, since fm1-base's own screens keep some of the old ones.

## Not done, or not perfect

- **Not seen on the FM-1's glass,** whose brightness and pixel shape will change how the weights look. No device build here (no compiler),
  so its size and drawing speed are not measured.
- Round and slanted letters (S, A, W) still have grey edges. Only uprights are fitted.
- At the page's usual size the browser shrinks the picture to fit the panel, which softens it a little.
- In ROOM a long hint still takes the place of the paws.
- `tools/gen_type.py` needs the FreeType library, and does not write fm1-base's trimmed or packed fonts.
