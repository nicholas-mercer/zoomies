# Research: what Zoomies should become next

29 December 2026, from commit `72fdbaf`. Research and design only. Nothing here is built, and no date is promised.

## In short

**Zoomies is very good at not falling apart, and doesn't yet go anywhere.** The tune drifts and Zed brings it home. After 640 bars it's no further from where it began than after 40. Nothing you play changes it. That steadiness is worth keeping. What's missing is a band that answers, a tune that develops, and a reason to notice when it comes back.

**Sharing is nearly finished already.** The website can read an FM-1's boxes, check a file and put it anywhere safely. A creation is so small that the whole thing fits in a link. One button is the missing piece, with no accounts, no server and no new firmware.

**One real FM-1 has been measured, at up to 75% load on two cores.** That's enough to be careful and not enough to promise anything.

## Do these first

1. **[Measure](ROADMAP.md#1-measure-the-music-and-the-machine).** One session with an FM-1, and a script that says how much the music repeats. Everything after it depends on knowing.
2. **[Let the band answer](ROADMAP.md#2-the-band-answers-what-you-play).** Play three notes and stop; Pancake throws them back changed. Built out of yarn, so it needs no new save format.
3. **[Share a link](ROADMAP.md#3-share-a-creation-as-a-link).** Website only, so it can go ahead by itself.

Before a wider release, settle the [reliability questions](ROADMAP.md#urgent-and-separate) first. They aren't features.

## The strongest findings

| Finding | Evidence |
| --- | --- |
| The tune never develops: home changed by itself in 0 of 800 runs | The unchanged engine, run on a computer |
| What you play never changes the tune: 0 of 200 | Same |
| Answering the player already exists on the FM-1, in at least four firmwares | Their documents; one checked in source |
| A complete creation makes a 296-character link | Made from the site's own four files |
| The browser build repeats itself exactly, and renders 20 seconds in half a second or less on this Mac | Measured |
| A community library for an FM-1 firmware already exists (FRASIL's) | Its public page |
| Plugging in an FM-1 can't open a website | Chrome's documentation |
| Every idea that adds sound lands on the busier core | Read in the source |

## What to read

| File | For |
| --- | --- |
| **[ROADMAP.md](ROADMAP.md)** | The ten, ranked, each with a full brief. **Start here to build something** |
| [SHARING.md](SHARING.md) | Links, plugging in, the shelf, and why not a library |
| [ENGINE-AND-EFFECT.md](ENGINE-AND-EFFECT.md) | Themes, answers, harmony, silence, and three signature effects |
| [BASELINE.md](BASELINE.md) | What the code does today, with line numbers, and where documents are out of date |
| [FIRMWARE-COHORT.md](FIRMWARE-COHORT.md) | 25 other firmwares, how they were chosen, and what they teach |
| [VALIDATION.md](VALIDATION.md) | Limits, tests, listening, open questions, and what to say no to |

## If you're starting a session from here

- Read the item's brief, then the baseline section it rests on. Check line numbers: they're from `72fdbaf`.
- [CONTRIBUTING.md](../../CONTRIBUTING.md) has the rules of the house. The one that bites: changing what a seed sounds like needs a new save version.
- Items 5 to 10 share [one format change](ENGINE-AND-EFFECT.md#compatibility-once). Don't make several.
- Build the smallest slice, then listen, before building the rest.

## What this research can't tell you

- **I heard nothing.** No firmware was installed or played, Zoomies included. Musical claims are reasoned, not judged by ear.
- What other firmwares do comes from their own documents. Only one behaviour was checked in source, and some documents disagree with the released version.
- No FM-1 was touched. Hardware facts come from this repository's records of one unit.
- Every cost marked "estimated" is a guess from reading code.
- The repetition figures and the render times came from small scripts outside the repository, run against unchanged code. They say nothing about FM-1 speed.
- Not tested: links in real chat apps, any phone, Firefox or Safari, the sharing page with a real FM-1, reading a QR code.
- Novation's sharing was read through search results only. SHRUB and FM-1+VA are closed, so they're noted and not compared.
- The roadmap's scores are one opinion with the arithmetic shown.
