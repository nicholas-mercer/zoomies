# The plan for the next ten

29 December 2026. Built from the research in [pull request 9](https://github.com/nicholas-mercer/zoomies/pull/9), checked against the code first ([what held and what didn't](SHAPE.md)). Where
each candidate stands: [STACK.md](STACK.md).

## The stack

One line of pull requests, each on top of the one before, each with a version of its own and everything passing.

| | Version | What a player gets | Saved format |
| --- | --- | --- | --- |
| 1 | 1.1.1-beta1 | Nothing: a baseline, and a build that times itself | As it was |
| 2 | 1.1.2-beta1 | Copy a link. Website only | As it was |
| 3 | 1.1.3-beta1 | Pancake answers | As it was |
| 4 | 1.1.4-beta1 | Hold SEQ: catch what just happened | As it was |
| 5 | 1.2.0-beta1 | The tune develops, and comes home | **Version 2, once** |
| 6 | 1.2.1-beta1 | G leads into the next chord | One more way |
| 7 | 1.2.2-beta1 | Phrases that breathe | One more way |
| 8 | 1.2.3-beta1 | Smoother chords, and one that leaves | One more way |
| 9 | 1.2.4-beta1 | A night with an ending | One more way |
| — | none | Put It Back, the effect | Waits for [the measuring](FM1-MEASURING.md) |

The effect is last, not ninth: its cost is unknown, and no sound effect goes in an ordinary build before an FM-1 has said there's room. The night comes before it because it costs no sound.

## Keeping old creations as they are

Each creation will say which **ways** of playing it was made with: one bit for each musical behaviour that changes what a saved creation sounds like. None set means it plays as v1.1.0-beta1 does, note for
note, and it goes on being written as version 1. A bit's meaning never changes. Doing the same thing differently later is another bit.

So each candidate's creations play the same in every later one, and candidates 5 to 9 can be released one at a time. The other choice was to hold all five back and release them
together behind one number. That is simpler to explain, but one weak feature would hold up four good ones, and the browser version goes public with **every** merge to main, so
creations would be out there before the number was settled. Candidate 5 writes the contract down in full.

## Rules for all of them

- A tune nobody touches, made before the change, gives the same events after it: `tests/shape_test.c`, against files and seeds from v1.1.0-beta1. Those lines are never edited.
- Integer arithmetic, no waiting, no loop whose length depends on the player, no new voices.
- No new knob and no new page.
- Nothing is called measured, heard or liked that wasn't.
