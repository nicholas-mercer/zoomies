# Working on Zoomies

Guidance for coding agents and anyone else new to the repository. [CONTRIBUTING.md](CONTRIBUTING.md) is the human version; this adds the rules that are easy to break without noticing.

## What it is

A small generative synthesizer: three cats and a dog play a tune, and the player meddles. One C codebase is the firmware for the M-VAVE FM-1 and, compiled to WebAssembly, the instrument on the website. It is meant to stay simple, warm and a bit silly. You can't play a wrong note and you don't need to know any music. v1 is feature-complete: fix, clarify and polish before adding.

## Where the truth is

| For | Read |
| --- | --- |
| What a player can do | `docs/MANUAL.md` (also the website's Guide page) |
| Installing, backing up, recovery | `docs/INSTALL.md` (also a page) |
| Known limits and what hasn't been verified | `docs/SUPPORT.md`. The one place for these |
| How the parts fit, threading rules | `docs/ARCHITECTURE.md` |
| What must stay true: saves, sound, music, places, PAWS ON, recipes, the browser view | `docs/contracts/` |
| Tests, the lab, measuring an FM-1 | `docs/TESTING.md` |
| Making a release, the website, rollback | `docs/RELEASING.md` |
| The terminal Workbench | `docs/workbench/` |
| Code map | The table in `CONTRIBUTING.md` |

Source comments and tests cite the contracts by path. If you move a doc, move its citations in the same commit.

## Commands

| When | Run |
| --- | --- |
| Any change under `app/`, `tests/`, `tools/` | `./tests/run_tests.sh` (a few minutes, simulator only) |
| Any change under `site/`, `docs/MANUAL.md`, `docs/INSTALL.md`, `docs/SUPPORT.md`, pictures the site uses, or sharing | `./tests/run_site.sh` (needs Zig and fm1-reader: `base/tools/setup_toolchain.sh --only zig,fm1-reader`; Node 22; Chrome, or the button-pressing tests skip and say so) |
| A change that shouldn't alter the sound | `python3 tools/lab/steady.py <last release tag> now` |
| A change to the sound | `python3 tools/lab/lab.py quick` |
| CI's path rules, `fmhub.json` | `python3 tools/what_changed.py --test`, `python3 tests/fmhub_test.py` |

**You probably can't build the FM-1 package locally.** The chip maker's compiler is x86-64 Linux only. GitHub builds it on every pull request that touches the instrument ("Test and build"); check that job after pushing rather than assuming. A simulator pass says nothing about an FM-1's load, flash timing, speaker or feel.

## Rules that protect players

- **The audio interrupt never waits.** No flash, drawing, allocation, locks or I/O in it, and no loop whose length depends on the player. It owns the music (`mus`); the main loop reads a copy and asks for changes through a queue. `docs/ARCHITECTURE.md` has the rest.
- **The music is whole numbers only,** and all luck comes from the seed, the bar and the step. The same creation plays the same notes on every machine. Don't add floating point or a clock to `app/music/`.
- **Saves are a public format.** Version 5, 238 bytes, no spare byte. Creations people made must keep opening: don't change the layout, the meaning of a field, or a place's number. A change to how a kept tune plays needs a new `SAVE_ENGINE`; fixtures under `tests/fixtures/` are never edited. `docs/contracts/saves.md`.
- **A save holds knob positions, not audio.** Changing a voice or a place's hidden sound changes what kept creations sound like. That is an owner decision each time, with a line in the release notes. Never a side effect.
- **A box that can't be read is not empty.** Nothing mends, erases or overwrites it by itself.
- **The page has no second reader.** Anything the website says about a file comes from the C in `app/web.c`. Don't parse creations in JavaScript.
- **It never sends anything twice by itself,** and when it can't tell whether something arrived, it says so.
- **Temporary things stay temporary.** Nothing done on PAWS ON (bends, the room, a finish, a rhythm) goes into a box, a link, undo or a caught tune.
- **`base/` is a pinned submodule** (fm1-base, and felucca-bsp inside it). Don't edit it here, don't bump it in passing, and don't change pinned toolchain versions or checksums.
- **Released words files (`app/web/words/`) are immutable.** Released firmware fetches them by name.
- **The release workflow uses the Firmware Hub's shared builder** so packages are signed as built from source. Don't replace it, and never upload a release asset by hand.

## Sound and feel

- Plain words first: say what a thing does, then be funny if there's room. Text on the 240 × 240 screen must fit; `tests/help_test.py` checks.
- The pets have characters (G proud, Pancake eager, Zed tidy, Mr. Pickles asleep until the drop). Keep their lines theirs.
- Letting go is always safe. Every hold says what it will do before it does it, and a big change can be taken back with HOME.
- No new engines, effects, control layers or pages without an issue first. "Not there, on purpose" is a fine answer.
- Don't claim listening or hardware testing you didn't do. Keep measurements, audio analysis and the owner's feedback apart, and say what each one shows and where it stops.

## When behaviour changes

Update in the same pull request: `docs/MANUAL.md` (and its "Every control" table), the cat's explanation in `app/ui/help.h`, the Play page's words if the browser shows it, the contract it touches, and `docs/RELEASE-NOTES.md`. If a screenshot on the site or README shows the changed screen, regenerate it (`python3 tools/make_readme_pictures.py`; the site's own are in `docs/img/`). `firmware.json`, `app/fm1.toml` and `fmhub.json` describe the project to hubs: keep names, links and descriptions in step.

## Commits and pull requests

- Commit or push only when the owner asks. One topic per branch, through a pull request; never push to `main`.
- Messages say what changes for a player or a contributor, in a plain sentence. No attribution or co-author trailers.
- Don't tag, release, deploy, or install anything on a device unless asked to in that conversation.
- In the pull request, say what you ran and where: **simulator**, **browser**, or **a real FM-1**. Keep what the owner reported from their own testing separate from what you ran, and don't turn either into a bigger claim.

## Keep the tree clean

The repository holds software and durable documentation. Don't commit prompts, session logs, scratch plans, per-sprint handoffs, "tonight" checklists, audition galleries, or before/after picture sets. Put those in the pull request description, or in a local folder outside the repository (`~/Development/zoomies-private-notes/`).

If a piece of knowledge will still be true and useful in six months, it goes in one of the files in the table above, or in a test. A limitation is written once, concretely, in `docs/SUPPORT.md` ("not verified on B36014"), not as a general disclaimer on every page.
