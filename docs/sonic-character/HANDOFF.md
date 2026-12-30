# Handoff: sonic character

**Released as 1.5.0-beta1** on 30 December 2026, on the owner's word ("pretty solid so far"), after playing `3f3f4cf` on an FM-1: [what it read](DEVICE.md#what-an-fm-1-has-said). What follows was written before that. 3 AM on an FM-1, the two late blocks and the ten questions are still open.

PR [nicholas-mercer/zoomies#26](https://github.com/nicholas-mercer/zoomies/pull/26), from `main` at `e21c13f`. Whoever built this can't hear it.

What was built and what is known about it: [SOUND.md](SOUND.md). On an FM-1: [DEVICE.md](DEVICE.md). How it went: [LEDGER.md](LEDGER.md).

## Which build

| | 1.4.0-beta1 | First candidate, frozen | **Refined candidate: test this one** |
| --- | --- | --- | --- |
| Source | `1d8a5eb` | `710e6ed` | **`3f3f4cf`** |
| Differs in sound by | | Everything in SOUND.md | One thing: strings from note 82 up |
| CI run, all four jobs passed | [52843766291](https://github.com/nicholas-mercer/zoomies/actions/runs/52843766291) | [52851681523](https://github.com/nicholas-mercer/zoomies/actions/runs/52851681523) | [52854065747](https://github.com/nicholas-mercer/zoomies/actions/runs/52854065747) |
| Image, static RAM, pool (bytes) | 216,632, 46,856, 211,212 | 225,428, 49,260, 264,460 | 225,704, 49,260, 264,460 |
| Of | 581 KB, 98,304, 344,064 | | |

Commits after `3f3f4cf` change documents and tools, not `app/`. The pool grew by 53,248 bytes, and the strings' lines (13 of 1,024 floats) are exactly that. They are a fifth of what is used now. Room in the pool says nothing about time.

## Do this

1. **Listen: ten questions, 25 clips, a quarter of an hour.** `app/build/decide/index.html` in the worktree, or make it again:

```bash
sh tools/listen/decide.sh
```

   The page puts your answers together to copy. No answer is no answer, not a yes. The long page (95 clips, frozen at `710e6ed`) is in `app/build/listen-character-710e6ed/`.

2. **Then the FM-1,** if you like what you hear: [DEVICE.md](DEVICE.md).

## What this round did

| Looked at | Verdict | Done |
| --- | --- | --- |
| Strings above note 93 | **A defect.** Not thin in level: from note 96 everything but the fundamental was gone in a tenth of a second, though ten partials still fit | Mended: note 100's second partial, over a second, from -42 to -16 dB. Pitch and everything below note 82 as they were. A test guards it, and fails on `710e6ed` |
| BRIGHT's last quarter in BIG ROOM, 3 AM, TOY BOX | **What a filter does** when there is nothing above it left to let through | Nothing. One idea to hear, question 9: it is in no build |
| SUNBEAM quieter with BOUNCY up | **A tradeoff.** The whole curve falls evenly. In 1.4 G didn't follow BOUNCY at all; now his pluck gets shorter. Pancake is 3 dB louder there than in 1.4 | Nothing. Questions 6 and 7 |
| Old SUNBEAM tunes sound wiry | **To hear.** METAL 56 stretches a string's second partial by a semitone; the 14 it starts with now, by a sixteenth of one. That is METAL's job on a string, and steep | Nothing is changed in a saved tune. Question 10. If it bothers you: METAL to 15, SHAPE to 30 |
| What the throat costs | **Real work, not waste.** Up to nine sines a sample | Two rearrangements tried, the same to the last bit, and neither saved anything in 3 AM: thrown away |

Checked for `3f3f4cf`: `run_tests.sh`, `lab.py full`, the site's examples, CI with the FM-1 build. Against `710e6ed`, 99 renders: the same events in all, every sample the same in 71; the rest differ by strings up high. In ordinary music that is 33 dB or more under the whole, and 50 in RAINY WINDOW.

## To decide

- **Yours, by ear:** the ten questions. The ones that could send work back: 1 (GROWL), 4 (3 AM), 6 (G's pluck).
- **An FM-1's:** does 3 AM fit? The second core's share doubled there on this computer.
- **Later, and only then:** a version. By the tags there are it would be v1.5.0-beta1. Nothing here says it's ready.
