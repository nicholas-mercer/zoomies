# WIGGLE and TOUCH, measured

What 1.8.2-beta1 does, before anything was changed. Everything here is made on a computer by the instrument's own code: numbers, not listening. A knob with little left to do at its end can be quite right.

**Defect:** nobody would want it, and it can be shown. **Weak:** a knob that does next to nothing over part of its turn, where its name says it should. **Meant:** it looked odd, and it is how it was made. **To hear:** a number can't settle it.

| | What | Where | How much | Which |
| --- | --- | --- | --- | --- |
| 1 | WHERE ticks when it is turned under a held note, with AMOUNT up. The wiggle jumps from one thing to the next | All nine places | 14 to 45 dB over what is usual around it. Worst: 3 AM, SUNBEAM | **Defect** |
| 2 | A wiggle on the brightness goes missing when the filter is open already. What would open it further is heard by nobody | BIG ROOM (Zed most), SUNBEAM, 3 AM, TOY BOX, UNDER THE SOFA; every place with BRIGHT up | BRIGHT 85, AMOUNT 50: 0.1 to 1.5 dB of movement in seven places, 3.9 in LASER POINTER, 5.9 in RAINY WINDOW | **Weak** |
| 3 | LENGTH does little for Pancake in the places that hold on to their notes. What is held isn't LENGTH's | BIG ROOM, BLACK FUR, SUNBEAM, RAINY WINDOW, UNDER THE SOFA | A quarter of LENGTH in BIG ROOM's lower half: 1.0 and 1.7 dB apart. In TOY BOX: 6.4 and 8.3 | **Weak** |
| 4 | BOUNCY's last quarter does nothing, because LENGTH and TAIL are at nothing already | RUST CLAWS, TOY BOX, LASER POINTER; 3 AM less so | 1.4 to 1.5 dB for Pancake, after 9 to 13 in the quarter before | **Weak** |
| 5 | DREAMY's first quarter does nothing, for the same reason | RUST CLAWS, TOY BOX, LASER POINTER | 0.0 to 0.3 dB | **Weak** |
| 6 | The first third of AMOUNT isn't heard on the pitch | Wherever WHERE is at pitch | AMOUNT 10, 20, 30: 0.7, 2.8, 6.3 cents either way | **Weak** |
| 7 | SOFT fades in what is left of a pluck, so strings and throats come in dull | SUNBEAM, UNDER THE SOFA | Above 1.5 kHz, SOFT at 100: about 40 and 49 dB under the note | **To hear** |
| 8 | SNAP's bite is over before a soft note has arrived | BIG ROOM, RAINY WINDOW most | BIG ROOM: 3.9 dB of bite with SOFT 0, 1.0 with SOFT 100 | **To hear** |
| 9 | All notes of one pet wiggle together, as one | Everywhere | By design: there is one wiggle | **To hear** |
| 10 | AMOUNT is small in the whole band | Everywhere | 2 dB a quarter at most | **Meant.** G and the chords don't wiggle. Changing that is another proposal |
| 11 | BRIGHT's last quarter is small in open places | BIG ROOM, TOY BOX | 0.3 to 1.1 dB, Pancake alone | **Meant.** The filter has nothing left to let through |
| 12 | A quick wiggle might move in steps | | What isn't the note is 34 to 99 dB under it. Looking four times as often changed nothing | **Not so** |
| 13 | SNAP might be dead with SOFT up | | It adds 5 to 21 dB in eight of nine places with SOFT 100 | **Not so,** but for number 8 |

## How each was looked at

Each knob at 0, 25, 50, 75 and 100, in every place: Pancake alone, Zed alone, everybody. How far apart two neighbours are, by the level of each octave every 12 ms. Two minutes, seed 21:

```bash
python3 tools/feel/survey.py
```

Numbers 1, 2, 6, 8, 12 and 13, each in a scene of its own. The measures are tried on made-up faults first: a sine with a step in it has to tick, one without mustn't. Twenty seconds for the released sound and both experiments:

```bash
python3 tools/feel/faults.py 1 1 2 2
```

| Setting | |
| --- | --- |
| Sound | 44,100 Hz, 24 bits, the FM-1's own `sound.c` built for a Mac |
| Notes | Held notes straight to the sound, no music, no echo and no room. The survey's "everybody" is seed 21 |
| Number 1 | Note 52, AMOUNT 100, SPEED 40. WHERE 10, 40, 60, 90, 10, 60, a second each. The sharpest 3 ms above 2.5 kHz, against the quarter of a second before and after |
| Number 2 | Note 60, SPEED 66, LENGTH and TAIL 100. What is above the note's fifth multiple, against the same note with AMOUNT 0 |
| Number 6 | SUNBEAM, note 69, SPEED 66 |

Results go to `app/build/feel/`, which isn't in git.
