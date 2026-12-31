# What you throw comes back

31 December 2026, from `main` at `a05e109`. Two things that don't need each other: a defect, mended, and a question for your ears. The first is in the instrument. The second is in no build.

The plan it comes from is step 1 of [the roadmap in PR 44](https://github.com/nicholas-mercer/zoomies/pull/44).

## What was wrong

A white key sounds at once, bounces for most of a bar, and hangs in the loop to come round every two bars. Most often it missed its first time round, so it was next heard after four bars.

Each step is thought of six ticks (a quarter of a sixteenth) early. A key pressed after that belongs to a step whose turn has gone. The turn that was meant to stay silent, because the key itself had just sounded, was then the one two bars later.

Now such a note begins with one turn fewer. From the end of its own step on, a late press and an early one are the same.

| 5,184 single notes: nine places, every tick of a step, white key and visitor, Pancake up and in bed | 1st | 2nd | 3rd | 4th | 5th |
| --- | --- | --- | --- | --- | --- |
| Before | 1,254 | 5,130 | 4,282 | 5,128 | 3,630 |
| Now | 4,286 | 5,130 | 4,282 | 5,128 | 0 |

Of the first returns that still aren't heard now, 70 are the tune's own note and 828 fall where Mr. Pickles is on his way. None is unexplained. (He comes that often because the test looks at only a few bars of each tune. That is not how often you'd meet him.)

## What it promises

**Loose yarn is thought of again two bars after the step you threw it on, four times in all.** More often while Pancake is cheerful, as before. It is **not** always heard. It keeps still, as it always did:

| When | Why |
| --- | --- |
| The tune plays that key on that step itself | One is enough. It goes by the key, so in LASER POINTER the tune's may be an octave off |
| Mr. Pickles is on his way | Everybody stops for him |
| Two of yours are on that step already | Never more than two at once |
| An FM-1 is short of time | `app/load.h` lets fewer notes sound at once. The return is still asked for |

And it ends early when the air is cleared: HOME, a Start from outside, a tune he learned from you, a new tune, a box or a file opened. PLAY only makes it wait. It isn't saved.

What didn't change: the key sounds at once; how many notes there may be at a time; what he learns and answers; saves, and their version. **A late note is gone two bars sooner than it was,** after eight bars and not ten, because it now begins on time.

**"You"** hung on the same number that says how long a note stays. It has a mark of its own now, one bit for each step. So several notes can each have the word, and an early press gets it too: before, it lost it within a few milliseconds. After HOME, and HOME again, the rings are back without the word.

**Not touched:** after 250 days at 124 without a break, the count of ticks starts over and the beat slips. It did before.

## How it was checked

| | |
| --- | --- |
| `tests/music_test.c` | Every tick of a step, as above; thrown again into the same step; four at once, HOME, HOME; past 2³¹ ticks. **Fails without the change** |
| `tests/midi_test.c`, part 10 | Through the real `play.h`: 40, 124 and 220 BPM; white key, USB, jack; our clock and somebody else's; a nap in between; a Start. By our own clock it is back on time to within 12 ms and 0.2%. **Fails without it** |
| `app/tests/returns.txt` | "You", the rings and HOME, on the panel |
| `tests/save_test.c` | Not edited. The four kept creations play as they did |
| `python3 tools/lab/steady.py a05e109 now` | 30 scripts, two loads, the second with the guard at work. 21 are the same to the sample; `returns` can't pass on the old one, which doesn't know `you`; 8 differ, each only after its first thrown note |

`music_t` has four bytes more on an FM-1, for each copy of it. On a Mac the heaviest tick costs the same within what the measure wobbles by. **That is not an FM-1's load,** and nobody has measured it there.

## Your ears: ten minutes

Coming back isn't the same as being known again. Two ideas, against the mended one:

- **Room:** where yours comes round, the tune leaves its own note out
- **Lift:** it comes round as loud as you threw it, and fades from there

```bash
python3 tools/listen/returns.py && open app/build/returns/listen/index.html
```

**Part one, 24 short clips.** A phrase by itself, then the band. Did it come back? Tap when it does. In six of them nothing was thrown. The bounces and Pancake's answer are left out here, or you might know those again and not the return.

**Part two, three times three.** The same bit of playing, whole, three ways. Which would you rather play?

BIG ROOM, 3 AM and UNDER THE SOFA; a phrase of two notes and one of four. Everything compared has one gain, the same from beginning to end, so what is louder in one stays louder. "Untouched" is as it came. Which was which, the seeds, the gains and the exact commands are in `app/build/returns/key/`. Leave that folder shut until you've answered.

Paste back what the page puts together. It looks like this:

```
Zoomies, my notes coming back. Set 0123456789ab
headphones or speakers:
1. yes; tapped at 1.52 2.01; played 1x
...
25. rather B; less crowded
```

**A candidate goes on only if** you know your notes again more often than in the mended one, without saying "yes" more often where nothing was thrown, and you like playing it no less. One person and 24 clips can say "worth building" or "not worth it". They can't say that people in general hear it. If it's a draw, the mending is all there is, and that is fine. Room was put where it has something to leave out, so elsewhere it does less.

**No answers yet.**

## Your FM-1: five minutes

With the test package of this pull request (`zoomies-fm1-test-build`). Save your boxes first. BIG ROOM, ALGORITHM low, headphones if you can.

1. **One note.** Press a white key and count eight beats, about four seconds. Is it back? Did you know it by ear, or by the ring?
2. **Around the beat.** Six more, one at a time: a touch before a beat, on it, a touch after, and three in between. Let each come round once. Which didn't, and was the tune on that note?
3. **Out and in.** Throw two. Hold HOME: gone, and they stay gone for eight beats? Hold HOME again within ten seconds: do both rings come back, and do you hear them?
4. **Teach them.** Four notes, wait for Pancake, the same four again. Is it the tune now?
5. Anything that clicked, stuttered or stayed on.

```
version on the Play page:
1. back: yes / no      by ear / by the ring
2. back: _ of 6        missing when:
3. gone: yes / no      back: yes / no
4. learned: yes / no
5.
```

**No result yet.**

## To take it back

The mending and the listening page are separate commits. Taking out either leaves the other. Nothing anybody has kept depends on them.
