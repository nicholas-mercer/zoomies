# 1. I hear that it's mine

A brief to build from. Written 31 December 2026 against `a05e109`; line numbers are from there. **Since then:** the mending is built and out, in 1.8.2-beta1, and the blind page is made: [what was done, and what it promises](../first-return/README.md). Neither way of standing out is in any build.

**In one sentence:** a note you throw is due back two bars later, and you can hear that it's yours.

## What is wrong

`throw()` hangs the note on its step with `keep = MUS_KEEP + 1`, "the first time round is this one" (`app/music/music.c:1222`). `yarn()` stays silent while `keep` is above `MUS_KEEP`, and counts it down as it passes (`:1347`, `:1356`). That is right if the step is still to come. But steps are thought of 6 ticks ahead (`MUS_AHEAD`), so by the time of most presses this step has gone by. Then the silent pass is the *next* one, two bars later.

1,800 single notes, nine places, random moments:

| | Presses | 1st return | 2nd | 3rd | 4th | 5th |
| --- | --- | --- | --- | --- | --- | --- |
| Before the step is thought of | 28% | 96% | 97% | 95% | 95% | 0% |
| **After** | **72%** | **0%** | 96% | 96% | 96% | 97% |

The missing few in a hundred are when the tune plays that very note itself. To hear it, with the render from `tools/lab`: `render out=x.wav seed=1 vibe=0 secs=30 do=8.0:key:7`. The note bounces until 0.8 bars after the press, and is next heard at 4.0.

## Part A: mend the return

**Tried on a copy, outside the repository:** if the step has been thought of already, begin at `MUS_KEEP`:

```c
m->keep[step % MUS_STEPS] = (int32_t)(m->step - step) > 0 ? MUS_KEEP : MUS_KEEP + 1u;
```

First return: 97 and 96 in 100. `music_test` and `save_test` pass unedited. In a 30-second render without a thrown note, every event is the same as before.

**That line alone isn't enough.** `app/ui/room.h:680` takes `keep > MUS_KEEP` to mean "just thrown", and writes "you" there. With the line above, the word would go missing in most presses. So "just thrown" needs a mark of its own, for instance the step last thrown by you, beside `treat_t`. It lives in `music_t`, not in `phrase_t`: it isn't saved.

**What must stay true**

- Heard as often as before: four returns, or more while Pancake is cheerful (`music_cheer`). Without that, a late press is last heard after ten bars now, and will be after eight, like an early one.
- `music_air_out` and `music_air_back` (HOME, and HOME again) bring back the same rings.
- The save format, `SAVE_VERSION` and `SAVE_ENGINE` don't change. Loose yarn isn't in a save. `kept()` in `tests/save_test.c` passes **unedited**.
- No more notes at a time than now: still two a step.
- Somebody else's notes (`music_visit`) mend the same way.

## Part B: tell it apart

A return sounds in the tune's voice, at about the same loudness (both around 84 of 127), among 14 to 22 other high notes in those two bars. Two candidates, no more, each a few lines in `yarn()` and `think()`:

- **Room.** On the step where yours comes back, the tune leaves its own note out, or plays it softly.
- **Lift.** The first return is as loud as the press (112), and it fades from there.

Room first: it adds nothing to a full picture. Neither is a new sound, a setting or a knob. Try them in a build of `render`, not in the instrument.

**The comparison.** Three phrases of two to four notes, in BIG ROOM, 3 AM and UNDER THE SOFA, each as *mended*, *room* and *lift*: 27 short files with shuffled names, in the way of `tools/listen/decide.py`. The screen isn't there to help. For each: *"Tap when you hear one of yours come back."* Then, without saying which is which: *"Which would you rather play?"*

**Ship one only if** the owner finds their notes more often than in *mended*, and doesn't like the music less. Otherwise only part A ships. That is a good result too.

## Tests

| What | Where |
| --- | --- |
| A throw at every one of the 24 ticks around a step, asleep and awake: heard at the first return unless the tune has that note, and four returns in all when he isn't cheerful. **Fails today** | `tests/music_test.c`, beside `learns()` |
| Throw, HOME, HOME: the same rings, the same returns | the same |
| "you" appears after an early press and after a late one | `app/tests/yours.txt` |
| Four kept creations, event for event | `tests/save_test.c`, unedited |
| Nothing thrown: every sample as before | `tools/lab/steady.py`. Where keys are thrown it will differ, and each such place is looked at |
| Still in bounds | `tools/lab/lab.py full` |

If part B ships, also: with nobody's yarn about, the tune plays every note it did.

## Also in this change

One sentence in the [manual](../MANUAL.md) (line 34) says a box keeps Pancake's answer "for as long as it still hangs there". It doesn't, and line 164 says so. The code agrees with line 164 (`app/music/music.h`: "Not in it ... yarn in the air"). Correct the first.

Leave the box itself alone. Whether people expect their loose notes in it is a question in [the exercise](../beta/WATCHING.md).

## The owner

1. The comparison above, about ten minutes.
2. On an FM-1, with CI's test package: throw one note, count two bars, eight times. Then a phrase of four, twice, to see that it's still learned.
3. Write down the version and what you heard.

## Done when

- The new test failed before and passes now, and the others pass unedited.
- The owner has chosen between *mended*, *room* and *lift*, and the choice is written down here.
- The release notes say it without promising every return: [what 1.8.2-beta1 said](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.8.2-beta1).
- An FM-1 result is written down, or the notes say there isn't one.

**To take it back:** part A and part B are separate commits. Nothing that was kept is touched by either.

**Not in it:** new voices, colours for the sound, recording what you played, saving loose yarn, a longer life for it, anything about SEQ or HOME.
