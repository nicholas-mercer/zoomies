# The trial: a save that lets the sound in between

Two measuring builds that differ in one thing: how a save rubs out its 4 KB of flash. **Nobody has run B on any FM-1.** It's an extra measuring build, off everywhere else, and in no release.

| | Package | A save |
| --- | --- | --- |
| **A** | `zoomies-measuring.fwsc` | Rubs out in one go, interrupts off for 8 to 17 ms. As the release does |
| **B** | `zoomies-measuring-sliced.fwsc` | Rubs out in bites of 1 ms, and lets interrupts in after each (`FM1B_ERASE_SLICED`) |

## Read this first: B probably won't sound better

Before every save Zoomies fades the sound out, and it lets it back in when the save is done. Both builds do that. In the model, that hides the late blocks: they fall in the silence. So **what you hear as a click may be the short silence, not the late block.** B's save takes longer, because sound is worked out in between, so its silence is longer:

| In the model, a save of your place | A | B |
| --- | --- | --- |
| Load 60%: under half as loud for | 57 ms | 74 ms |
| Load 79% | 59 ms | 107 ms |
| Blocks left out by one save, at 60% | 1.9 | 0 |

So this trial answers one question: **does this chip pause when it's told to, and are the boxes whole afterwards?** If yes, the build that could mend what you hear is a third one, with the pauses and without the fade. That one isn't made. If no, saves have to come less often, or at a better moment ([below](#if-not-this)).

`late_test trial` prints the whole table. It's a model: a page is taken as 0.7 or 2 ms, and a rub-out as anything from 8 to 17.

## Is it safe enough?

**For your boxes, yes, with a backup first and on the 856014 chip.** What isn't known is whether the FM-1 keeps running while the chip pauses. If it doesn't, expect a restart or a freeze.

| What could go wrong | What there is against it |
| --- | --- |
| It goes off in the middle | A save writes over the older of two copies, never the one in use. The header goes last, and all of it is read back. Tested at about 500 moments of a save, in bites and whole, switched off and restarted: always the old boxes or the new ones |
| The chip never pauses | It's noticed within 0.1 ms, and the rest is waited out as in A. "Rub-outs that did not pause" counts it |
| The chip says it's done and isn't | The 4 KB is looked at. Not blank: rubbed out again, whole |
| It restarts while the chip is paused | The start sees the pause and lets it finish. If the chip doesn't show that it's paused, the next save fails and says NOT SAVED, until it's switched off and on. The boxes before it stay |
| The program can't be read while the chip is paused | **Nothing.** The program and the sound run from the same chip, between the bites. The 856014's datasheet says that works. Nobody has seen it on an FM-1 |
| The B36014 chip | The base has no datasheet for its pause. If it ignores the command, B does as A does. **Don't run B on one** |
| It can't start any more | B never writes where the program is. Two failed starts give safe mode, which can still be installed to. Installing rubs out the old way |

The tests run the base's own code on a made-up chip (`tests/chip.h`, `tests/save_test.c`, `tests/late_test.c`). Good code on a made-up chip says nothing about the real one.

## What you need

The FM-1 you've been testing with, a charged battery, its cable, headphones, and over an hour. Close the Play page, the DAW and anything else that talks to it.

**Headphones in the FM-1, not in the Mac,** and don't choose the FM-1 as the Mac's sound input or output. While a computer takes its sound over USB, B rubs out in bites of 0.2 ms, which takes several times as long, and the two builds can't be compared.

Once, a folder with this branch in it:

```bash
git -C ~/Development/zoomies fetch origin && git -C ~/Development/zoomies worktree add --detach ../zoomies-trial origin/trial/sliced-erase && git -C ~/Development/zoomies-trial submodule update --init --recursive
```

Both packages come from one run on GitHub. The pull request has the command that fetches them into `~/Development/zoomies-trial/packages`, and their checksums. Compare them:

```bash
shasum -a 256 ~/Development/zoomies-trial/packages/*.fwsc
```

All the commands below start from there:

```bash
cd ~/Development/zoomies-trial
```

## 1. Back up every box

```bash
./tools/session.sh backup --to ~/Desktop/boxes-before
```

Read what it says at the end, and count the files against the SAVE screen. **If it says NOT A COMPLETE BACKUP, stop here.** You also need one empty box. If there is none, stop too: the trial writes over a box ten times.

## 2. Four rounds: A, B, B, A

The same each time, some 12 minutes. Same place, same knobs, same power.

1. **Switch off, wait five seconds, switch on.** Then install.

   For A:

   ```bash
   ~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_install.py packages/zoomies-measuring.fwsc
   ```

   For B:

   ```bash
   ~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_install.py packages/zoomies-measuring-sliced.fwsc
   ```

2. Ask which it is. B says `erase=sliced`, A doesn't. Both call themselves `FM-1_636900`.

   ```bash
   ~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_companion.py info
   ```

3. PRESETS to **BIG ROOM**, knobs as they come. PLAY, so that they nap, and wait ten seconds: then it's saved. Switch off, five seconds, switch on: the counters start at nothing.
4. Start the recorder.

   For A:

   ```bash
   ./tools/session.sh trial-a --package packages/zoomies-measuring.fwsc
   ```

   For B:

   ```bash
   ./tools/session.sh trial-b --package packages/zoomies-measuring-sliced.fwsc
   ```

5. Hold a long chord or let it play, but **no knobs**. Pack the **empty** box, and then that same box nine times more, 15 seconds apart. Type `s` each time. If you hear anything at that moment, `c` and a word: `c: click`, `c: a hole`, `c: nothing`.
6. A minute of nothing, then `log`, then `q`.

**After the first B,** back up again and compare. Only the box you packed, what's playing, and the lists of them (`REPORT.txt`, `SHA256SUMS`) may differ:

```bash
./tools/session.sh backup --to ~/Desktop/boxes-after-b
```

```bash
diff -rq ~/Desktop/boxes-before/* ~/Desktop/boxes-after-b/*
```

### Stop, and go back to the release, if

- it restarts or freezes (switch it off; if it answers, type `log` first)
- it says NOT SAVED or BOX NOT SAVED (switch off and on before you do anything else)
- a box is crossed out, or one is missing
- "Rub-outs that did not pause" goes up with every save. Then the chip doesn't pause, B is A under another name, and that's the answer

## 3. Off in the middle, only if all of that went well

During the second B, after its recording has ended. Pack the same box and switch off as it says it's packed. Five seconds, switch on, look at the SAVE screen. Five times. That box may hold the old tune or the new one. **All the others have to be there.** Then back up once more, to `~/Desktop/boxes-after-off`, and compare as before.

You'll mostly miss the moment, as a save takes about a tenth of a second. The tests on the computer hit it everywhere; this is to see that nothing surprising happens on a real one.

## 4. Going back

Switch off, five seconds, on. Then install **1.8.1-beta1** from [the website](https://ifitfitsitsits.cc/install/). It says `FM-1_6369010801` afterwards. The save format is the same, so your boxes stay. Count them. If one is missing, it's in `boxes-before`, and the Play page puts it back ([how](../MANUAL.md#back-up-your-boxes)).

**If it won't start:** off and on. Then on with **REC** held, and [If something goes wrong](../INSTALL.md#if-something-goes-wrong). Never OCT− and OCT+.

## What to send back

The four `sessions/trial-…` folders (the recorder prints a line to paste), what `diff` said, and in your own words: what a save sounded like on A, and on B. If you know the memory chip, which it is and how you know.

| In the summary | A, expected | B, if it works |
| --- | --- | --- |
| Left out, by when: A save | 2 or 3 for each save | 0, or nearly |
| Too late, by when: A save | About one for every two saves | 0, or nearly |
| Saving: Longest from block to block | 14 to 23 ms | Under 8 ms |
| Saving: Rub-outs that did not pause | Not there | 0 |
| Saving: Longest save | | Longer than A's. That's meant to be |

If the two A's differ as much as A and B do, there's nothing to report. **A place that works harder isn't a fair test of this:** writing the pages still holds interrupts off, up to 2 ms each, in both builds. In the model that alone makes blocks late from about 65% load on, so in RUST CLAWS B wouldn't be 0 either.

## If not this

Neither of these risks anything new in flash. In both, a box you pack is still saved at once. What's at stake is your place: the tune that's playing and where the knobs are.

| | Fewer clicks | Lost if it's switched off |
| --- | --- | --- |
| Until 1.8.1-beta1 | Your place, ten seconds after you leave things alone, a minute apart at least | About a minute; two if you never stop turning knobs |
| **Since 1.8.2-beta1:** every five minutes at most | About a fifth | Up to five minutes |
| Only at NAP, or when you pack a box | None while it plays, but for boxes | Everything since then. Some people never press NAP |
| Wait for a quiet moment, two minutes at most | As many, harder to hear. In busy places there may be no quiet moment | Two minutes more |

In the session of 31 December, eight of the eleven clicks came 60 to 120 seconds apart, which is how the first line spaces its saves. Two of the other three were beside a save you marked. That was noticed after seeing the data, and that build doesn't say when it saves.
