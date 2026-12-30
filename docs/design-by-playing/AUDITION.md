# Listening to it

For Nicholas, about 25 minutes on the computer, and as much on the FM-1 if the first part makes you want to. **Whoever built this can't hear it.** Write down what you'd say to a friend; "boring at 2:10" is worth more than a mark out of ten.

## On the computer first

`app/build/listen/index.html` in the worktree. Make it again any time: `sh tools/listen/make.sh`.

1. **Part 1, with your eyes off the labels.** For each place: four beginnings. Could you hum the difference? Which place still repeats itself? (By the numbers BIG ROOM is the likeliest.)
2. **Part 2.** "Gentle": is it the same tune after a minute? "Strong": is it somewhere new, or a mess?
3. **Part 3.** Which would you leave running? Is it 12 against 16 or only confusing?
4. **Part 4.** Flat or played: which one do you nod to? Then the same with the plain sound.
5. **Part 7.** When did you stop listening?

## Before you put it on the FM-1

- **It empties the sixteen boxes, once,** and forgets what was playing. A FRESH START on the screen says so. The pets still know you. Nothing else on the FM-1 is touched. If there's anything in there you like, save every box from the Play page first: this version can't open them, 1.3.0-beta1 can.
- The packages are in the draft PR's "Test and build" run, under Artifacts. Write down the commit. `zoomies.fwsc` is for playing; the two measuring ones are for [the numbers](../implementation/FM1-MEASURING.md).
- Install and go back the way you did last time ([how](../implementation/DEVICE-AUDITION.md)). If it doesn't start: **REC** while switching on is recovery.

## On the FM-1

| Do | Ask yourself |
| --- | --- |
| Switch on, touch nothing for a minute | Did it have an idea, or only a mood? |
| ARP ten times, a few seconds each | How many were really different? Did any make you stop? |
| HOME twice. TANGLE all the way left, eight bars. Then a quarter up | Does left feel like a promise it keeps? |
| LEASH from 16 to 12, then 10. Back to 16 | Did a groove appear that wasn't there? Did you get back? |
| Hold black key 3 (Zed), turn TANGLE all the way up. Let go | Is it clear that it's only Zed? Did you send Zed to bed by accident? |
| SEQ when it's good. Shape the sound. SEQ again | Did it keep what you meant? |
| Too late on purpose: wait four bars, hold SEQ | Did you get it back? |
| Four white keys, uneven. Hands off. The same four again | Did you feel heard the first time? Did you know when it became theirs? |
| One new note in a caught tune | Is that what you wanted a key to do there? |
| REC, and wait for the landing | Is everybody together again? |
| SAVE, a key. Switch off and on. Open it | Is it that one? |
| Black keys 1 to 4, tapped quickly | They act when you let go now. Is that too late? |
| Leave it on for half an hour while you do something else | Did it annoy you? When did you look up? |

**The one question above all:** did you find something you'd keep, that you couldn't have written?

## If something is wrong

Crackling, a hung note, a restart: which place, which minute, what you were turning. `tools/fm1_session.py record` writes the rest down by itself.
How it sounds (the "8-bit" part) is for the next round: say it anyway, but this build only changed what they play, and how hard Mr. Pickles leans on a chord.
