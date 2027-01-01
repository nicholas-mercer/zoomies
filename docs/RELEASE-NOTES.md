# Zoomies 1.12.0-beta1

> The text for the [release page](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.12.0-beta1), below this box. Published 1 January 2027.
> What 1.11.0-beta1 said is on [its own page](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.11.0-beta1).

**This is a beta.** Its owner says it works on his FM-1, without details. That was a test build of the change, not this package. **Nobody has listened to how each place makes room or finishes:** those are first guesses, and may change. Its tests pass in the simulator, where what it plays is 1.11.0-beta1's to the sample until you ask for either. If something is worse than it was, [please say so](https://github.com/nicholas-mercer/zoomies/issues), and 1.11.0-beta1 is still there to go back to.

**Your boxes from 1.4.0-beta1 or newer should stay.** They are saved the same way. Save every box to your computer first anyway: [how](https://github.com/nicholas-mercer/zoomies/blob/main/docs/MANUAL.md#back-up-your-boxes).

**From 1.3.0-beta1 or older, it empties your sixteen boxes, once.** Those tunes can't be played by the way the pets make music now. How well the pets know you stays. And going back to one of those doesn't work well: it plays, but **it can't keep your place or your boxes** until you install a newer one again.

## New since 1.11.0-beta1

**Room for the tune, and a finish.** Press FX four times: SPACE, PAWS ON, IN TIME, and now THE BAND. There the white keys ask the band for two things.

- **ROOM, white keys 1 to 4.** Tap one: some of the band wait, and the tune has room. Further right, more of them wait. It stays, on every page, so press HOME and throw yarn into it. Tap the same key again and everybody is back on the next bar line
- **FINISH, white keys 13 to 16.** Tap one: the band plays to the next bar line, lands on home, holds it, and stops. Tap again first: never mind. Until now the only ending was PLAY, which stops wherever it is
- **PLAY still stops at once,** whatever else is going on. After a finish it goes on from that bar line, with the same tune
- **The tune never waits, and a pet in bed stays in bed.** Nothing of either is in a box, a link or undo
- **Over MIDI** a finish lets go of every note and then sends one Stop. From outside, controller 20 is the room (0 to 4) and controller 21 the finish

**One thing moved:** on PAWS ON, FX now goes round three faces. From IN TIME, press FX twice to get back to NOT IN TIME.

**A room can be forgotten.** Away from THE BAND, the only sign that one is on is the dark lights of the pets who wait. PLAY clears it, and so does REC's drop.

The sounds of the places, the saves and everything else are 1.11.0-beta1's. Nothing plays differently until you ask for room or a finish.

**Coming from 1.10.1-beta1 or older?** [What 1.11.0-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.11.0-beta1): a sound goes on from the website and the tune plays on.

**Coming from 1.10.0-beta1 or older?** [What 1.10.1-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.10.1-beta1): RUST CLAWS' chords no longer vanish on one speaker.

**Coming from 1.9.0-beta1 or older?** [What 1.10.0-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.10.0-beta1): BIG ROOM, 3 AM and UNDER THE SOFA sound more like themselves, and PAWS ON in time has CHOP and SNAG.

**Coming from 1.8.2-beta1 or older?** [What 1.9.0-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.9.0-beta1): the WIGGLE and TOUCH pages come alive, and the other places sound a little different from the start too.

**Coming from 1.8.1-beta1 or older?** It saves less often while it plays now, every five minutes at most. **Press PLAY and wait a few seconds before you switch off,** or up to five minutes of knobs and tune can be gone. Boxes save the moment you pack them. [What else 1.8.2-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.8.2-beta1).

**Coming from 1.7.2-beta1 or older?** [What 1.8.0-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.8.0-beta1): press FX on the PAWS ON page, and the white keys bend the sound in time with the music.

[How to play](https://github.com/nicholas-mercer/zoomies/blob/main/docs/MANUAL.md) has all of it.

Three cats and a dog who play music together, and let you interfere.

Switch it on and they're already playing. Throw yarn on the white keys. Turn ALGORITHM and it gets silly. Press SEQ when it's good, and pack it in a box.
You can't play a wrong note, and holding HOME takes back the last thing that went wrong.

## What's in it

- **Eight vibes,** from a rainy window to a laser pointer
- **Four knobs that always make sense,** and more pages when you want to dig
- **Sixteen boxes,** and your place is remembered when you switch off
- **A song that arranges itself,** or everyone at once if you'd rather
- **Mr. Pickles,** who sleeps through most of it, and then doesn't
- **Ask a cat:** hold GLO, touch anything, and somebody explains it. Nothing changes while you ask
- **Files you can share:** what you make is a tiny file. It opens in a browser, or on another FM-1
- **It plays with others:** clock and notes in, at the jack or over USB. Notes and clock out, over USB
- **A household that gets to know you.** Nothing is locked behind it

## Before you install

It replaces what is on your FM-1, and may write over what that firmware saved. Keep a copy of both, in that order:
[Installing Zoomies](https://ifitfitsitsits.cc/install/).

## Which FM-1s

The M-VAVE FM-1. There are two memory chips around, 856014 and B36014, and the build is made for both. Everything so far was tried on 856014, the older one, on one FM-1. **B36014: never.** If yours
has that one, please tell us how it goes, and above all whether a box is still there after switching off.

Installing needs Chrome or Edge on a computer. Playing in a browser works in any recent one. Sharing files with an FM-1 needs Chrome or Edge.

## Good to know

- **There is a short dip in the sound when it saves,** every five minutes at the most while you're changing things, and when you pack a box. The FM-1 can't do both at once.
- **Undo is one step,** apart from notes of yours, which come out a handful at a time. It covers surprises, vibes, boxes and files. It doesn't cover turning a knob: turn it back.
- **A creation starts from the top,** not from the beat where you saved it. Caught, everybody's pattern stays as it is. Not caught, it starts the same and then wanders.
- **On MIDI, a channel is a player:** in UNDER THE SOFA the tune is G's, on channel 3. Slides and growls aren't sent.
- **How well they know you stays on your FM-1.** It isn't in the files.
- **Another box's clock:** start, stop and tempo are followed. "Continue from bar 17" isn't.
- **No Bluetooth.** M-VAVE's chip maker's code for it can't be mixed with ours, for licence reasons.
- **In a browser, clearing the site's data clears your boxes.** Save the ones you love.

## The files

- **`zoomies-1.11.0-beta1.fwsc`** is the one for an FM-1. The installer page gets it for you.
- `zoomies-1.11.0-beta1.rfm1` is for the RemoteFM1 app. It is **not** for an FM-1.
- `zoomies-1.11.0-beta1-app.bin` and `firmware.json` are for tools. `SHA256SUMS` has every file's checksum, and GitHub signed them all as built from this source.

## Something wrong? Something missing?

[Tell us](https://github.com/nicholas-mercer/zoomies/issues/new/choose). Or go back: [the way out](https://ifitfitsitsits.cc/install/#go-back) is the same few minutes.

## Thanks

Charles Vestal for fm1-base and Leo Kuroshita for felucca-bsp, without which none of this would run. G, Pancake, Zed and Mr. Pickles,
who were no help at all.
