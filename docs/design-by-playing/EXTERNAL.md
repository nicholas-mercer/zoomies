# With another synth: a first try with a MicroFreak

**Nobody has done this yet with Zoomies.** It's put together from the two manuals and from what our code sends; what is only worked out from them is marked so. Nothing to buy: it needs the FM-1, a MicroFreak, a Mac and the USB cables they came with.

## What can and can't work

- **A cable between the two is not enough.** The FM-1's MIDI jack is an input ([FM-1 manual](https://m.media-amazon.com/images/I/A1WOydif9HL.pdf), p. 11), so its notes only come out over USB. Both ends of a USB cable between them would be waiting for a computer: Zoomies doesn't act as one in this build, and the
  MicroFreak doesn't either [worked out from its manual, p. 7]. So the Mac sits in the middle and hands the notes on.
- **One MicroFreak is one sound.** It has one preset and listens on one channel, or on all of them ([MicroFreak manual 5.0.1](https://dl.arturia.net/products/microfreak/manual/microfreak_Manual_5_0_1_EN.pdf), p. 96, 120). It can play one of our four at a time, or its four paraphonic voices can play the chords; those share one filter
  (p. 10). All four pets into it at once is a heap, not a band.
- **What it gets:** which note, how hard, how long, and a clock. Not our slides, growls or knobs.

## Setting it up

1. FM-1 and MicroFreak both to the Mac, by USB.
2. On the MicroFreak: `Utility > MIDI > Input Chan` to **1**. Set it, whatever it says: how it leaves the factory isn't in the manual. `Utility > Preset > Velo Amp Mod` to about **5**, so that accents are heard (p. 67; that it goes for notes from outside too is worked out, not read).
3. On the Mac, something has to pass notes from "FM-1" to "MicroFreak". Audio MIDI Setup can't do that by itself. A DAW you already have can: one MIDI track, input FM-1 on channel 1, output MicroFreak, monitoring on.
   Free routers exist ([Mididash](https://github.com/tiagolr/mididash/releases), for one); we haven't installed or tried any.
4. **One direction only.** Don't pass the MicroFreak's MIDI back to the FM-1, or anything back to where it came from. If notes double or never end, that is a loop: unplug one, then look at monitoring, "thru", and the MicroFreak's Local setting (p. 120).
5. Turn the FM-1's own sound down with MASTER, or keep it under the other.

## Whose notes come in

**Hold FX** for a second: the jack only (as it comes), jack and USB, nobody's, and round again. It's kept. With the Mac in the middle, leave it at *the jack only* unless you're playing from the Mac: then nothing the Mac sends back can be taken for you, however late.

## What to try, in this order

| | Channel | On the MicroFreak | Listen for |
| --- | --- | --- | --- |
| 1 | 1, in SUNBEAM: Pancake has the tune | One voice, a short sound | Do the accents and the holes carry it without our sound? |
| 2 | 4: Mr. Pickles' chords | Paraphonic on | Three notes at a time, let go together |
| 3 | 3, in UNDER THE SOFA: there G has the tune | One voice, low | Is it still a tune, on another instrument? |
| 4 | Your own keyboard, or the MicroFreak's, **into** the FM-1. Take the first route away before you do this. Into the jack it just works; through the Mac, hold FX until it says jack and USB | | Play four notes, wait, play them again: it becomes the tune |

After each, press PLAY to nap, and pull the FM-1's cable once while it plays: does any note hang on the MicroFreak? Zoomies sends the end of every note while it's connected. With the cable out it can't, so the router or the synth has to.

## About loops

As it comes, notes over USB don't count at all, so there's no loop to make. With USB on, Zoomies doesn't take a note for yours if it has just sent that same one (within 0.3 s). Sent back later than that, it can't tell: in the test, 376 of 849 of its own notes half a second late were taken for a visitor's.
Even then it stays bounded: one keyboard at a time, eight notes each half second, never the tempo or the key.
