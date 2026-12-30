# Ledger: sonic character

Branch `feat/sonic-character`, worktree `zoomies-sonic-character`, from `main` at `e21c13f` (1.4.0-beta1 is `1d8a5eb`; `app/` is the same in both). Draft only: no merge, tag, release, installer change or flashing.
**Whoever built this can't hear it.** Everything here is measured or meant, never heard.

## Decisions
1. The music is not touched: every comparison has the same events, to the frame. The save format is 5, as before.
2. A voice is a source, and then the same body for all: fold, breath, filter, loudness. A new kind of voice is a new source, so every knob goes on meaning what it says.
3. GROWL folds only the round part of a note. Twice the rate was tried against it and lost: `tools/lab/fold.py`.
4. The first try at 3 was 5 to 15 dB cleaner still, and duller: UNDER THE SOFA at GROWL 80 went from 928 to 590 Hz. Put back to 1.4's bite; the noise it cost is still far under what it was.
5. Two families: a **string** (struck, plucked, blown) and a **throat** (sines bent by sines, and a mouth). Why: [SOUND.md](SOUND.md).

## Rounds
| Round | What | Checks |
| --- | --- | --- |
| 1 | GROWL's fold. The filter has an envelope of its own. A slow start no longer costs loudness. Vibrato is each note's own, and arrives | events the same in all nine places; `run_sound.sh` passes; `lab.py quick` finds nothing wrong |
