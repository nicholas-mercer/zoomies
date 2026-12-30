# Ledger: design music by playing

Branch `feat/design-by-playing`, worktree `zoomies-design-by-playing`, from `main` at `26194ca`. Draft only: no merge, tag, release, installer change or flashing.
Other worktrees (`zoomies-companion`, `zoomies-living-band`) and the untracked `docs/research/` in the main checkout are left alone.

## Decisions
1. Clean replacement, four interacting patterns (DESIGN.md 3). Provisional choices are marked so below.
2. Save format 5, one engine, nothing older is opened. A creation is 238 bytes: the most 16 boxes allow in one 3,840-byte object, so no new flash region is needed.
3. Notes that come in over MIDI are yarn. No note-in setting on the front panel yet.
4. The pets' own file keeps its format, so they still know him after the clean start.
5. Zed's tidying needs Zed: with her in bed, patterns drift and don't come home. (Provisional)

## Checks
| When | What | Result |
| --- | --- | --- |
| baseline `26194ca` | `sh tests/run_tests.sh` in this worktree | all passed, 87 s |

## Observations from the device
Only what the owner said: he has installed and played the newer firmware; "things sound very cool, but fresh ideas sometimes feel too similar"; an "8-bit" impression, which is about sound and is for later. No load, stack or long-run figures for that build.

## To resume
```sh
cd ~/Development/zoomies-design-by-playing && git status && sh tests/run_tests.sh
```
