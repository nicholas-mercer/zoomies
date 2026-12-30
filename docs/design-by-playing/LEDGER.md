# Ledger: design music by playing

Branch `feat/design-by-playing`, worktree `zoomies-design-by-playing`, from `main` at `26194ca`. Draft only: no merge, tag, release, installer change or flashing.
Other worktrees (`zoomies-companion`, `zoomies-living-band`) and the untracked `docs/research/` in the main checkout are left alone.

## Decisions
1. Clean replacement, four interacting patterns (DESIGN.md 3). Provisional choices are marked so below.
2. Save format 5, one engine, nothing older is opened. A creation is 238 bytes: the most 16 boxes allow in one 3,840-byte object, so no new flash region is needed.
3. Notes that come in over MIDI are yarn. No note-in setting on the front panel yet.
4. The pets' own file keeps its format, so they still know him after the clean start.
5. Zed's tidying needs Zed: with her in bed, patterns drift and don't come home. (Provisional)
6. The four examples on the site were made again by their recipes, in the new format. `playful` moved from TOY BOX, which isn't on the knob, to UNDER THE SOFA.
7. The engine froze at `0e97bfa`: `tests/fixtures/v5/` was made with it, and is what later builds are held to.

## Checks
| When | What | Result |
| --- | --- | --- |
| baseline `26194ca` | `sh tests/run_tests.sh` in this worktree | all passed, 87 s |
| `3ee44bf` | the new engine, saves, controls and MIDI in: its own tests with sanitizers, and the simulator scripts | passed. The companion's tests not yet moved over |
| `8a7b673` | website, recorder, tools and their tests moved to format 5 | share, help, session, bundle and measuring tests pass |
| before `0e97bfa` | study on seeds 7001 to 7024 | less alike; but by place, higher and much fuller than the baseline. Put right, and new held-out seeds (8001 on) from then |
| `0e97bfa` | `sh tests/run_tests.sh`, whole | all passed |
| `0e97bfa` | study on seeds 8001 to 8024; the comparison page, 104 clips | HANDOFF.md. Limiter at work at most 2% of any clip |
| CI on `2d82937` | simulator and web build passed; the FM-1 build failed (`string.h`, which it doesn't have), and two of the website's sharing checks (they masked the wrong three bytes) | put right in `096fe4c` and `4a19568` |

Not run here, as this computer has no zig or docker: the web build, `share_test.mjs`, `play_test.mjs`, the site's tests and the FM-1 packages. CI runs them.

## Observations from the device
Only what the owner said: he has installed and played the newer firmware; "things sound very cool, but fresh ideas sometimes feel too similar"; an "8-bit" impression, which is about sound and is for later. No load, stack or long-run figures for that build.

## To resume
```sh
cd ~/Development/zoomies-design-by-playing && git status && sh tests/run_tests.sh
```
