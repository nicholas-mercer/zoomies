# Ledger: sonic character

Branch `feat/sonic-character`, worktree `zoomies-sonic-character`, from `main` at `e21c13f` (1.4.0-beta1 is `1d8a5eb`; `app/` is the same in both). Draft only: no merge, tag, release, installer change or flashing.
**Whoever built this can't hear it.** Everything here is measured or meant, never heard.

## Decisions
1. The music is not touched: every comparison has the same events, to the frame. The save format is 5, as before.
2. A voice is a source, and then the same body for all: fold, breath, filter, loudness. A new kind of voice is a new source, so every knob goes on meaning what it says.
3. GROWL folds only the round part of a note. Twice the rate was tried against it and lost: `tools/lab/fold.py`.
4. The first try at 3 was 5 to 15 dB cleaner still, and duller: UNDER THE SOFA at GROWL 80 went from 928 to 590 Hz. Put back to 1.4's bite; the noise it cost is still far under what it was.
5. Two families: a **string** (struck, plucked, blown) and a **throat** (sines bent by sines, and a mouth). Why: [SOUND.md](SOUND.md).

6. SHAPE near 80 took the note itself away: the saw and the square were opposite ways up, and met in the middle. That was in 1.4, and is mended.
7. The first string was 123 us for six on this computer, the first throat 133, against 90 for the wave. Half the stiffness stages and the envelopes held in hand: 59, 114 and 71. In 1.4 six waves were 87.
8. SUNBEAM's knobs start elsewhere (SHAPE 30, METAL 14), because a string with METAL 56 is a wire. A tune kept in 1.4 keeps its own knobs, so there it *is* a wire.

## Rounds
| Round | What | Checks |
| --- | --- | --- |
| 1, `a5f4e34` | GROWL's fold. The filter has an envelope of its own. A slow start no longer costs loudness. Vibrato is each note's own, and arrives | events the same in all nine places; `run_sound.sh` passes; `lab.py quick` finds nothing wrong |
| 2, `8ff2910` | The string and the throat, in every world but where the wave was right; G plucks in SUNBEAM and has a body in four more; the chords open to a touch | `contract_test` has a part for the kinds: 2.1 cents apart at most, they end, they take over from each other, everything up is 0.87. `lab.py full`: nothing wrong (it found G leaning 1% to one side in SUNBEAM, since mended) |
| 3, `8ff2910` | FUZZY's left half does something; BRIGHT's right half in the lead's new voices; the LFO is not cut off at a knob's end | every macro moves the sound in each quarter of its turn, in every world: the table in [SOUND.md](SOUND.md) |
| 4, `710e6ed` | G was 1.5 dB too loud in BLACK FUR and RUST CLAWS and made them dark; he was light in SUNBEAM; TOY BOX's string was dull. Set right | 99 held-out pairs: the same events in all of them, no place at rest more than 1 dB from 1.4. `run_tests.sh` passes, `lab.py full` finds nothing wrong, [CI](https://github.com/nicholas-mercer/zoomies/actions/runs/52851681523) builds the FM-1 packages |

| 5, `3f3f4cf` | Nothing new, one mend: a short string is read through six points. `710e6ed` stays as it was, frozen. BRIGHT, BOUNCY and old SUNBEAM tunes looked into and left alone; two ways to save time tried and thrown away; the claims about GROWL, the pool and 3 AM's cost put right | [HANDOFF.md](HANDOFF.md). Host-checked; owner listening and hardware qualification pending |

Out as 1.5.0-beta1 on 30 December 2026, on the owner's word, after a first session on an FM-1.

Next: what the owner says of it, the ten questions, and 3 AM in [DEVICE.md](DEVICE.md).
