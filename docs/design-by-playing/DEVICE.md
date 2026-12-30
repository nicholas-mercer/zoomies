# This build on an FM-1

**Installed and playing on one FM-1 since 30 December 2026** ([the first figures](LEDGER.md#observations-from-the-device)). The rest of this is still to do, by Nicholas, when he wants to. No test or script in this repository looks for an FM-1 unless you start one that says so.

## The files

From one "Test and build" run on GitHub, for one commit. A result belongs to that commit and no other.

Commit **`fea9c93`**, [run 52832214231](https://github.com/nicholas-mercer/zoomies/actions/runs/52832214231), under Artifacts. A second run of the same commit made the same bytes. `app/` last changed in `379dc58`; later commits are documents and tools, and build the same firmware.

| Package | Artifact | For | SHA-256 |
| --- | --- | --- | --- |
| `zoomies.fwsc` | `zoomies-fm1-test-build` | **Playing** | `0230e1ead8ff3df1d0b41df4d7359d0affce440c1be549444faa8598f0ff02ef` |
| `zoomies-measuring.fwsc` | `zoomies-fm1-measuring-builds` | Measuring, both cores | `83bcf3c6c44fa4ba426f83d63e22acb0ec5e19afaff37d08e2eec0c6136d27eb` |
| `zoomies-measuring-one-core.fwsc` | the same | Measuring, one core | `1ea1e66d4362f7a81771e113a14adb55336235ecbedf05d8c0e4d4dde482796c` |

Each is 616,895 bytes and calls itself `FM-1_636900`, as every test build does: the checksum is the only way to tell them apart.

Test builds: not signed, for your own FM-1. Check a file before you install it: `shasum -a 256 zoomies.fwsc`.

## Before

1. **It empties the sixteen boxes, once,** and forgets what was playing. In 1.3.0-beta1, save every box you like from the Play page. This build can't open them; 1.3.0-beta1 can. The pets still know you, and nothing else on the FM-1 is touched.
2. **Going back costs the saving:** 1.3.0-beta1 plays after this, but can't keep boxes or its place. [Why](../implementation/COMPATIBILITY.md). It's here: [1.3.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.3.0-beta1). Installing, and going back: [as last time](../implementation/DEVICE-AUDITION.md).
3. If it doesn't start: **REC** while switching on is recovery.

## First: play it (half an hour, the ordinary build)

[The list](AUDITION.md#on-the-fm-1). No cable needed. If it's no fun, stop here: that's the result.

## Then: load and stack (an evening, the measuring builds)

[FM1-MEASURING.md](../implementation/FM1-MEASURING.md) has the steps. For this engine, these are the ones that matter:

| | Set | For | Write down |
| --- | --- | --- | --- |
| 1 | Each place as it comes | 1 min each | Own work, longest block, late blocks |
| 2 | LASER POINTER: ALGORITHM and every TANGLE full, LEASH 31, LEAP and TRIP full, yarn all the time | 5 min | The same, and "Times a note had to go" |
| 3 | RAINY WINDOW: LENGTH, TAIL, WIDE, GROWL full. All six voices ring and take each other over | 3 min | The same |
| 4 | PRESETS round and round while it plays, REC in between | 1 min | Late blocks. Any click? |
| 5 | 3 AM, untouched | 8 h, overnight | Does it still play? Late blocks, stack |

One reading for each, then off and on: the counters only go up.

## If you like: let me see what it sounds like

A recording says what a report can't: clicks, hiss, how the speaker and converters differ from the lab. Only if you want to, and only by your hand.

1. The FM-1's audio output into whatever you record with, at 44,100 or 48,000, 24 bits, no effects, nothing "enhanced". Leave some room at the top.
2. First 10 seconds of nothing, with MASTER where it will stay: that is the hiss.
3. SUNBEAM as it comes, TANGLE at 0, SEQ, one minute. Then the same with BRIGHT down and FUZZY at 0: there a click has nowhere to hide.
4. Name the file by the commit and the place. Put it anywhere on this Mac and say where. Nothing is sent anywhere.

What can be compared then: hiss, offset, clicks, brightness, tempo against the lab's render of the same place. **Not** sample against sample: your tune is another seed, and its clock is its own.
