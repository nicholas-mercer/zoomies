# Listening to it

For Nicholas: a quarter of an hour on the computer, and as much on the FM-1 if the first part makes you want to. **Whoever built this can't hear it.** Write down what you'd say to a friend; "boring at 2:10" is worth more than a mark out of ten.

## On the computer first

`app/build/listen-short/index.html` in the worktree: 40 clips, most of 24 seconds. Make it again any time: `sh tools/listen/short.sh`. (The long page from before, a hundred clips, is still in `app/build/listen/`.)

1. **The first half minute.** Two ideas in each place: could you hum the difference? Is it still that place? The clips are ones where the new rhythms changed something; in more than half of all ideas they don't.
2. **More room, or not?** The one that needs an answer. Zed plays about three times as much in RAINY WINDOW and 3 AM as in the released build, and twice as much in SUNBEAM and BLACK FUR. "As it is", "half of Zed", "Mr. Pickles strikes less": which one is the place?
3. **How far it goes.** Is TANGLE at 100 still the same idea?
4. **Lengths.** A groove, or only confusing? Do you hear them meet again?
5. **Teaching.** After "twice", is it your phrase?
6. **The notes alone.** Which would you nod to?
7. **Six minutes.** When did you stop listening?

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
| Black keys 1 to 4, tapped quickly, on the first page and then on MISCHIEF | On the press, and there on letting go. Do you notice? Is it in the way? |
| Hold FX | Is it clear whose notes count now? |
| Change place (PRESETS) while a bass note rings, with the sound dark | Any click? |
| Leave it on for half an hour while you do something else | Did it annoy you? When did you look up? |

**The one question above all:** did you find something you'd keep, that you couldn't have written?

## If something is wrong

Crackling, a hung note, a restart: which place, which minute, what you were turning. `tools/fm1_session.py record` writes the rest down by itself.
How it sounds (the "8-bit" part) is for the next round: say it anyway, but this build only changed what they play, and how hard Mr. Pickles leans on a chord.
