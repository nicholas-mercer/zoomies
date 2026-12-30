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

## The second sprint: prove it, vary it, measure it (30 December 2026)

Brief: consolidate before sound design. No merge, tag, release, installer or live-site change, no FM-1. One delegated worker, for the leads.

8. A new idea is named by its night, so it can't be one that was played. Every third night one part still returns to its first idea.
9. Learning a phrase needs the same keys in about the same rhythm, and two different keys.
10. Black keys act on the press; only on MISCHIEF, where a hold means something, on letting go.
11. Notes from outside: the jack only, unless FX is held. Kept in a spare byte of the place, no new format.
12. Four rhythm families widened. A tenth tried and dropped. Fuller quiet places left as they are, with clips both ways: taste is the owner's.
13. The sound's contract is what the code does, tried. Refactored only where something was missing: one table of knob ranges, a stop that closes every gate, a silence that is always the same, and the two clicks.
14. `tests/fixtures/v5/` still opens and plays event for event as it did: kept tunes hold their notes, not a recipe. *Fresh* ideas from a seed changed, so two of the site's four examples were made again.

| When | What | Result |
| --- | --- | --- |
| `3667f14` | CI | all four jobs passed |
| the old engine | tries meant to break it | 738 of 1,728 new ideas weren't new; one key hammered was learned; the chords' LEASH left a stale round to go back to |
| seeds 201 to 600 | which rhythms are alike | GALLOP, off-beat, pulse, pickup: 12 to 30% different ones |
| seeds 11001 to 11480, 12001 to 12024 | held out: old against new | HANDOFF.md |
| knob table | nine places rendered before and after | the same to the last bit |
| the lab, first run | six faults | five were the lab's own (44 frames for a millisecond, drift for jitter, windows); then a real click: place changes under a bass note |
| reading for SOUND.md | a voice taken over from the other ear | a second click, which the lab had missed. Mended both; the lab finds both in the old code |
| `379dc58` | `sh tests/run_tests.sh`, `lab.py quick`, `lab.py full` | all passed; nothing wrong |
| CI on `6d4b7af`, `379dc58` | simulator with the lab, FM-1 and Vercel builds passed; the site job failed: two examples weren't what their recipes make any more | made again in `fea9c93` |
| CI on `fea9c93` | all four jobs, two runs | passed, and the same three packages byte for byte |

## Observations from the device

**This engine, 30 December 2026.** The ordinary build of `fea9c93` (checksum checked), installed over 1.3.0-beta1 by the owner with `fm1_install.py`: "that worked great, no issues". One reading of `params` soon after, in BIG ROOM: load now 51%, highest 56%, six notes at once, none had to go, both cores working, **2 blocks too late**.
When those two came isn't known; the first start writes to flash, which stops everything for longer than a block, and a reading later in the session would tell. No other place, no long run, no stack figures and no musical verdict yet.

**Before it,** the released 1.3.0-beta1:
only what the owner said: he has installed and played the newer firmware; "things sound very cool, but fresh ideas sometimes feel too similar"; an "8-bit" impression, which is about sound and is for later. No load, stack or long-run figures for that build.

## To resume
```sh
cd ~/Development/zoomies-design-by-playing && git status && sh tests/run_tests.sh && python3 tools/lab/lab.py quick
```
