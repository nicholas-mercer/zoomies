# This candidate on an FM-1

**The runs below haven't been done.** By Nicholas, when he wants to: about an hour and a half with the measuring builds, or half an hour without. A number belongs to one build, one place and one start.

## What an FM-1 has said

30 December 2026, `3f3f4cf`, a free session: `params` once at the end. Which of the packages was on it, how long it played and what was saved meanwhile weren't written down.

| | Highest load | Blocks too late |
| --- | --- | --- |
| BIG ROOM | 60% | 2 |
| BLACK FUR | 68% | 2 |
| RUST CLAWS | 79% | 1 |
| The other six, **3 AM among them** | not read | not read |

Load at that moment 42%, both cores, six notes at once, no note had to go. "Pretty solid so far."

- BIG ROOM's two late blocks are there again, as with 1.4's engine (56% and 2). One in each place, or two, whatever the load: that looks more like something that happens now and then, a save or a change of place, than like too much to work out. **It isn't shown.** A, B and C below would show it. Since then a measuring build has said [when blocks are late](../performance/README.md#the-late-blocks): at saves, on the build it ran.
- RUST CLAWS reads highest here, and was among the cheap ones on the computer. So the computer's order of places doesn't hold on an FM-1, and 3 AM can't be guessed from it.

## The files

All made by GitHub, 616,895 bytes each, and all call themselves `FM-1_636900`: only the checksum tells them apart. Test builds, not signed. On this Mac, in the worktree under `app/build/`:

| File | For | SHA-256 |
| --- | --- | --- |
| `packages-3f3f4cf/zoomies.fwsc` | **Playing** | `217bfb510921bed7c167ff46eaec2e54a1055edc42d61cb4241d5134011082d2` |
| `packages-3f3f4cf/zoomies-measuring.fwsc` | Measuring | `01a8376f54ab1368bd6a5f160fe1ca7d2a788bf42494a0bbcc995328c40ba54b` |
| `packages-3f3f4cf/zoomies-measuring-one-core.fwsc` | One core | `d235cac20d69c03c0e538c31885bdebcacc27730dde8c001a0f8078d5973a492` |
| `packages-1.4-1d8a5eb/zoomies-measuring.fwsc` | **1.4, to compare** | `83bcf3c6c44fa4ba426f83d63e22acb0ec5e19afaff37d08e2eec0c6136d27eb` |
| `packages-1.4-1d8a5eb/zoomies-measuring-one-core.fwsc` | The same, one core | `1ea1e66d4362f7a81771e113a14adb55336235ecbedf05d8c0e4d4dde482796c` |

On GitHub they are under Artifacts of [run 52854065747](https://github.com/nicholas-mercer/zoomies/actions/runs/52854065747) and [run 52843766291](https://github.com/nicholas-mercer/zoomies/actions/runs/52843766291). The first candidate's (`710e6ed`) stay in `packages-710e6ed/`; nothing needs them.

Save the boxes you like first. The save format is the same, so nothing should be lost either way; no FM-1 has shown that yet. Installing and going back: [as last time](../implementation/DEVICE-AUDITION.md). If it doesn't start: **REC** while switching on.

## Two late blocks

BIG ROOM on 1.4's engine once read 56% at the highest and **2 blocks too late**. Nobody knows when they came: at the first start, during a save, or while it played. They are not this candidate's, and they are not explained. So here late blocks are counted **three times** each run:

- **A,** 20 seconds after switching on, before you touch anything: what starting costs.
- **B,** at the end of playing, with nothing saved, no place changed and no box opened meanwhile.
- **C,** after packing one empty box: what a save costs.

B less A is the music's. C less B is the save's. Zoomies also keeps your place by itself soon after a change, so set everything up, wait a minute, and only then switch off and on.

## A run

One for each line of the table, first with 1.4's measuring build, then with this one's. The same tune in both: seed and knobs come from the box or place, so don't press ARP.

1. Set up the line. Wait a minute. Switch off, wait five seconds, on.
2. 20 seconds: `python3 base/tools/fm1_companion.py params`. That's **A**.
3. Five minutes of playing, hands off unless the line says otherwise. `params`: **B**.
4. Pack an empty box. Ten seconds. `params`: **C**.

| | Set up | Why |
| --- | --- | --- |
| 1 | BIG ROOM as it comes | The two late blocks |
| 2 | **3 AM as it comes** | The dearest on this computer |
| 3 | **3 AM: ALGORITHM, WIDE, METAL, GROWL, LENGTH, TAIL full** | Six throats at once |
| 4 | BLACK FUR as it comes, then the same knobs full | The other throat |
| 5 | SUNBEAM: ALGORITHM, WIDE, LENGTH, TAIL full; the octave down | Six long strings, and G's: memory rather than sums |
| 6 | SUNBEAM, the octave all the way up | The strings that were mended. Listen: any whistle? |
| 7 | PRESETS one step every four beats for two minutes, REC now and then | Going from one kind of voice to another. Any click? (Place changes are saved: B less A is not only music here) |
| 8 | Lines 2 and 3 with the **one-core** builds | What happens if the second core can't. Fewer notes is meant to happen; silence or a restart isn't |

Lines 2, 3 and 1 are enough to decide with.

## Write down

Build (first 8 of the checksum), line, and for A, B and C: highest load, longest block (µs), late blocks. Once at B: this core's voices, chords and bass, waiting for the second core, effects; notes at once; times a note had to go; cores in use. Once at the very end: what is left of the main, interrupt and second core's stacks.

"Second core's" is how long the first **waited**, not how long the second worked. A block has 5,805 µs. The measuring build itself costs a little: compare it only with the other measuring build.

## What it would mean

These lines are guesses until there are figures; move them if they turn out wrong, and say so.

| At B less A, two cores | Then |
| --- | --- |
| No late block, highest load under 80%, no note had to go | It fits |
| Late blocks in line 3 only | It fits as it comes; the throat needs a limit somewhere. Bring the figures |
| Late blocks or lost notes in line 2 | Not to be adopted like this |
| Late blocks in line 1, in 1.4 as well | An old fault, to be looked at by itself |
