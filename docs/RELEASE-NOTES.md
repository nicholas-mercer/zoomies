# Zoomies 1.1.0-beta1

> **Not out yet,** and nothing before it was. This is the text for the release page, below this box. Before it's published, check against [the hardware test](HARDWARE-TEST-TONIGHT.md), on the draft's own package:
> how many FM-1s and for how long, a box after switching off, the way back to M-VAVE's firmware, and whether anybody has tried the other memory chip. If one of those went wrong, it isn't a release.

**This is a beta, and the first one.** So far it has run on one FM-1, for an evening. Please install it only if you've changed firmware before and have your way back downloaded.

Three cats and a dog who play music together, and let you interfere.

Switch it on and they're already playing. Throw yarn on the white keys. Turn ALGORITHM and it gets silly. Press SEQ when it's good, and pack it in a box.
You can't play a wrong note, and holding HOME takes back the last thing that went wrong.

## What's in it

- **Eight vibes,** from a rainy window to a laser pointer
- **Four knobs that always make sense,** and eight more pages when you want to dig
- **Sixteen boxes,** and your place is remembered when you switch off
- **A song that arranges itself,** or everyone at once if you'd rather
- **Mr. Pickles,** who sleeps through most of it, and then doesn't
- **Ask a cat:** hold GLO, touch anything, and somebody explains it. Nothing changes while you ask
- **Files you can share:** what you make is a tiny file. It opens in a browser, or on another FM-1
- **It plays with others:** clock in, notes and clock out, over USB. Clock from the jack too
- **A household that gets to know you.** Nothing is locked behind it

## Before you install

It replaces what is on your FM-1, and may write over what that firmware saved. Keep a copy of both, in that order:
[Installing Zoomies](https://ifitfitsitsits.cc/install/).

## Which FM-1s

The M-VAVE FM-1. There are two memory chips around, 856014 and B36014, and the build is made for both. Tested so far: 856014, the older one, on one FM-1. **Not tested: B36014.** If yours
has that one, please tell us how it goes, and above all whether a box is still there after switching off.

Installing needs Chrome or Edge on a computer. Playing in a browser works in any recent one. Sharing files with an FM-1 needs Chrome or Edge.

## Good to know

- **There is a short dip in the sound when it saves,** once a minute at the most while you're changing things, and when you pack a box. The FM-1 can't do both at once.
- **Undo is one step.** It covers surprises, vibes, boxes and files. It doesn't cover turning a knob: turn it back.
- **A creation starts from the top,** not from the beat where you saved it. Caught, it goes round exactly. Not caught, it starts the same and then wanders.
- **How well they know you stays on your FM-1.** It isn't in the files.
- **Another box's clock:** start, stop and tempo are followed. "Continue from bar 17" isn't.
- **No Bluetooth.** M-VAVE's chip maker's code for it can't be mixed with ours, for licence reasons.
- **In a browser, clearing the site's data clears your boxes.** Save the ones you love.

## The files

- **`zoomies-1.1.0-beta1.fwsc`** is the one for an FM-1. The installer page gets it for you.
- `zoomies-1.1.0-beta1.rfm1` is for the RemoteFM1 app. It is **not** for an FM-1.
- `zoomies-1.1.0-beta1-app.bin` and `firmware.json` are for tools. `SHA256SUMS` has every file's checksum, and GitHub signed them all as built from this source.

## Something wrong? Something missing?

[Tell us](https://github.com/nicholas-mercer/zoomies/issues/new/choose). Or go back: [the way out](https://ifitfitsitsits.cc/install/#go-back) is the same few minutes.

## Thanks

Charles Vestal for fm1-base and Leo Kuroshita for felucca-bsp, without which none of this would run. G, Pancake, Zed and Mr. Pickles,
who were no help at all.
