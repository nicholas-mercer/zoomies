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

Of the first returns that still aren't heard now, 70 are the tune's own note and 828 fall where Mr. Pickles is on his way. **Those 828 are the drop's rule and not a second mistake:** the test plays each of them again from the same moment without him, and each is then heard, or the tune has that key. (He comes that often because the test looks at only a few bars of each tune. That is not how often you'd meet him.)

## What it promises

**Loose yarn is thought of again two bars after the step you threw it on, four times in all.** More often while Pancake is cheerful, as before. It is **not** always heard. It keeps still, as it always did:

| When | Why |
| --- | --- |
| The tune plays that key on that step itself | One is enough. It goes by the key, so in LASER POINTER the tune's may be an octave off |
| Mr. Pickles is on his way | Everybody stops for him: [the drop](#the-drop) |
| Two thrown notes are on that step already | A rule of the music's: [two different limits](#two-different-limits) |
| An FM-1 is short of time | Not the music's doing: [the same place](#two-different-limits) |

And it ends early when the air is cleared: HOME, a Start from outside, a tune he learned from you, a new tune, a box or a file opened. PLAY only makes it wait. It isn't saved.

### The drop

None of this is new, and none of it is changed here.

REC asks for him, and in SONG he also comes by himself. He gets up on the next bar line. **That one bar is his:** nobody else plays, only a run that climbs, and then nothing, so that the landing has something to land in. Your returns are part of what goes quiet.

| While he is on his way | |
| --- | --- |
| A return, yours or Pancake's | Silent. **That turn is gone, not put off:** one of the four is used up. The others come when they would have |
| A key you press | Sounds at once, bounces, and hangs in the loop like any other. **Except in the last eighth before he lands:** the whole output is muted there (a quarter of a second at 124), so you don't hear the key's beginning. It still goes out over MIDI, and it still comes round |
| What still bounces | Goes on, up to that last eighth |
| Before he gets up, and from the landing on | As always |

**What the screen says:** MR. PICKLES, *has heard something*, from REC until he lands; then *!!!*. Your rings stay and so does *yours 3*, so it's plain they aren't lost. A ring turns solid white when it sounds, and in his bar it doesn't: it only gets a size smaller. **Nothing says that a turn was left out, or why.** Whether it should is a question for after you've played it.

### Two different limits

| | Two on a step | Short of time |
| --- | --- | --- |
| Where | `yarn()` in `app/music/music.c` | `app/load.h`, and the voices in `app/sound/sound.c` |
| What it counts | Thrown notes on one sixteenth: bounces, returns, Pancake's answers. Bounces go first | Everything on the six voices, whoever plays it |
| When | Always, on every machine, the same each time | Only when a block of sound takes more than 88% of the time there is. Then 5, 4, at least 3 voices |
| What goes | The third note is never asked for, and isn't sent over MIDI. That turn is used up | The note **is** asked for, and sent over MIDI. It takes the quietest voice, so something is cut short: perhaps the return, perhaps another |
| How you'd know | Two notes of yours are heard on that very step | *Times a note had to go* went up. It counts how often the limit was lowered, not notes |

### HOME, and HOME again

The first takes yours and Pancake's out of the air. The second, within ten seconds, puts back every ring: the same key, on the same step, still yours or still his, with as many turns to go. Three things stay away on purpose. **"You",** because that means *just thrown*, and they weren't. What was still bouncing. And what Pancake remembers of the phrase, so putting it back doesn't count as showing it to him.

### What didn't change

The key sounds at once; how many notes there may be at a time; what he learns and answers; saves, and their version. **A late note is gone two bars sooner than it was,** after eight bars and not ten, because it now begins on time.

**"You"** hung on the same number that says how long a note stays. It has a mark of its own now, one bit for each step. So several notes can each have the word, and an early press gets it too: before, it lost it within a few milliseconds. After HOME, and HOME again, the rings are back without the word.

**Not touched:** after 250 days at 124 without a break, the count of ticks starts over and the beat slips. It did before.

## How it was checked

| | |
| --- | --- |
| `tests/music_test.c` | Every tick of a step, as above; thrown again into the same step; four at once, HOME, HOME; past 2³¹ ticks. **Fails without the change.** And the rules that were there already: every one of the 828 without him; a drop on a first return in nine places; two on a step; whose the rings are after HOME, HOME. Each of these fails if its rule is taken out |
| `tests/midi_test.c`, part 10 | Through the real `play.h`: 40, 124 and 220 BPM; white key, USB, jack; our clock and somebody else's; a nap in between; a Start. By our own clock it is back on time to within 12 ms and 0.2%. **Fails without it** |
| `app/tests/returns.txt`, `drops.txt` | "You", the rings and HOME, on the panel. Step 5 below, as you'd play it |
| `tests/save_test.c` | Not edited. The four kept creations play as they did |
| `python3 tools/lab/steady.py a05e109 now` | Before `drops.txt` was written: 30 scripts, two loads, the second with the guard at work. 21 are the same to the sample; `returns` can't pass on the old one, which doesn't know `you`; 8 differ, each only after its first thrown note |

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

## Your FM-1: about eight minutes

With the test package of this pull request. **Save your boxes first.** BIG ROOM, ALGORITHM low, headphones if you can.

1. **One note.** Press a white key and count eight beats, about four seconds. Is it back? Did you know it by ear, or by the ring?
2. **Around the beat.** Six more, one at a time: a touch before a beat, on it, a touch after, and three in between. Let each come round once. Which didn't, and was the tune on that note?
3. **Out and in.** Throw two. Hold HOME: gone, and they stay gone for eight beats? Hold HOME again within ten seconds: do both rings come back, without "you", and do you hear them?
4. **Teach them.** Four notes, wait for Pancake, the same four again. Is it the tune now?
5. **A phrase, and the drop.** Black key 2, so that Pancake sleeps and only you have a tune. Black key 5 until it says LOOP. Now count bars of four:

   | Bar | You | What should happen |
   | --- | --- | --- |
   | 1 | Three white keys, on 1, 2 and 3 | You hear them, and they bounce |
   | 2 | REC, on 2 or so | MR. PICKLES, *has heard something* |
   | 3 | Nothing | He's up, and a run climbs. **Your three would come now, and don't.** The rings stay and don't turn white |
   | 4 | Nothing | The landing |
   | 5 | Listen | **Your phrase** |
   | 7, 9 | Listen | Again, and then no more |

   Then once more with Pancake up, and once more pressing one key while Mr. Pickles is sitting there: do you hear it at once? If REC was a bar early or late, the phrase comes in another bar: that is no fault, try again.
6. Anything that clicked, stuttered or stayed on.

```
version on the Play page:
1. back: yes / no      by ear / by the ring
2. back: _ of 6        missing when:
3. gone: yes / no      back: yes / no      "you" on them: yes / no
4. learned: yes / no
5. quiet in bar 3: yes / no      back in bar 5: yes / no      times after the drop:
   I thought they were lost: yes / no      right as it is / should wait for him / should play through him
   key while he sits there: heard / not
6.
```

### Played on 31 December 2026

The owner's FM-1, the test build of `75e7b01` (`zoomies.fwsc` sha256 `aad74189…4e66`), ten minutes in BIG ROOM, BLACK FUR, RUST CLAWS, SUNBEAM and 3 AM. FX, pets in and out of bed, several drops, the knobs of every page.

- **What they said:** all fine, sounding much better than before, and nothing wrong but a few clicks
- **What the FM-1 said:** highest load 81%, no voice taken away, both cores on, no crash. 12 blocks too late. All 11 clicks they marked have one, to within the five seconds between readings
- **Likely saves,** as [measured before](../performance/README.md): interrupts were off for up to 17.4 ms. This build doesn't say when it saves, so it isn't shown here
- **Not answered yet:** the numbered questions above, one by one. "All fine" isn't counted as a yes to any of them


## What comes of it

Two questions, answered apart, and the second can't make up for the first:

| | Known again (part one) | Rather played (part two) | Then |
| --- | --- | --- | --- |
| Neither idea is known better than the mended one | no | whatever | The mending, by itself |
| One is known better, and liked no less | yes | as much, or more | That one, as a change of its own |
| One is known better, and liked less | yes | less | The mending, by itself. The idea is written down |
| Both are known better | yes | | The one you'd rather play; if that's a draw, Room, which adds nothing |

"Known better" is more taps at the right moment **and** not more "yes" where nothing was thrown. Until then neither idea goes in, and the drop, the two limits and HOME stay as they are.

## To take it back

The mending and the listening page are separate commits. Taking out either leaves the other. Nothing anybody has kept depends on them.
