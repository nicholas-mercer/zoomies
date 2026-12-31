# The lab

The FM-1's own music and sound code, run on a computer and measured. Nothing leaves the computer, and it never looks for an FM-1.

```sh
pip install -r tools/lab/requirements.txt     # numpy, scipy; matplotlib for the pictures
```
```sh
python3 tools/lab/lab.py quick
```
```sh
python3 tools/lab/lab.py full
```

| | Takes | What |
| --- | --- | --- |
| `quick` | 10 s | Every place for 20 seconds, one note three ways in each, every sudden thing there is, the beat, folding back, and whether the measures themselves work. CI runs it on every push, numbers only |
| `full` | a minute and a half | That, and all 28 knobs at 0, 50 and 100 in all nine places (756 renders), folding back on 57 notes, and 20 minutes of each place |
| `full --minutes 480` | a night | Eight hours of each place |
| `keep` | at once | Later runs say what moved since this one |
| `python3 tools/lab/steady.py A B` | under a minute | Are two builds the same, sample for sample, with the load held still? [Why held still](../performance/README.md#the-same-render-twice-and-not-the-same) |
| `sh tools/lab/turns.sh` | under a minute | What starting, changing place and a dropped block cost here. Run it by itself |
| `sh tools/listen/short.sh` | a minute | The page to **listen** to: 40 clips, `app/build/listen-short/index.html` |

It writes `app/build/lab/quick/` (or `full/`): `index.html` to read, `report.json` for scripts (`schema` 1), the WAVs in 24 bits as they came, every event with its frame, the pictures, and which commit, compiler and versions made it. It ends with 1 if something is wrong.

## Three kinds of answer

- **Wrong:** a sum that isn't a number, the end of the scale reached, an offset over 0.01, a gate open after a stop, sound that goes on after it, six seconds of nothing while it plays, a beat over 1 ms off, a note out of tune or never let go, the same render twice and not the same. These fail.
- **To look at:** a corner in the wave where there's no reason for one, a render that moved since the kept one. These don't fail.
- **Only described:** level, brightness, width, how full. Loud, dark, empty and rough can all be right.

**What it can't say:** whether it's good. And nothing about an FM-1: not its load, its converters, its speaker or its timing.

## Is the measure any good?

Every measure is first tried on something made for it, and on something that only looks like it: an offset and a low note; a hole and a quiet note; a click and a saw's own edges; a careless saw and a clean, bright one. Fifteen of them, on every run; one that fails is a fault like any other.

**Clicks are hard to see in music.** The report puts steps of known sizes into the real renders and says how big one must be to be found. In a full mix that's 0.03 to 0.3 of full scale: a saw has edges of its own. So a mix with no corners in it proves little, and the page says so. That's why there's a scene of dark, smooth voices, where 16 sudden things happen one at a time; there most places show a step of 0.01.

## What it found

| | |
| --- | --- |
| **Changing place under a bass note clicked,** up to 79 times the usual step | G has two kinds of voice, and one was swapped for the other in the middle of the wave. He ducks for 10 ms now. The released 1.3.0-beta1 has the same swap in its code |
| **A note taking over a ringing voice from the other ear clicked,** up to 28 times | Its place jumped. It glides for 3 ms now. The lab missed it at first, because it listened to both ears as one; reading the code found it. It listens to each now, and finds the old fault in every place |
| A long note went on after everybody stopped | PLAY closes every gate now |
| Folding back | [SOUND.md](SOUND.md#the-next-round-cheap-things-to-try-in-this-order): GROWL |
| Nothing else | 756 knob renders, 3 hours of music: no sum went wrong, nothing reached the end of the scale. Highest true peak -1.25 dBFS |

Two of its own mistakes were found the same way: a millisecond that was 44 frames and not 44.1, and drift counted as jitter.

After those fixes ordinary music is the same to the last bit until the first voice is taken over; from there it differs by less than -64 dBFS.

## The same again?

On one computer with one compiler, to the last bit, and `keep` compares that way. With another compiler or computer, sums round differently: there it compares notes and levels to 0.5 dB. The **notes** are whole numbers and the same everywhere.
