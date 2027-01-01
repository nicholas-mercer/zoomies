# Release notes

What changed for somebody playing, newest first, and what each version does with the boxes you already have. Every release, with its files and checksums, is on [the releases page](https://github.com/nicholas-mercer/zoomies/releases). When a new one is made, its section here is the text for its release page.

**These are betas.** They've been installed and played on a real FM-1 before going out. What hasn't been checked yet is in [SUPPORT.md](SUPPORT.md). If something is worse than it was, [tell us](https://github.com/nicholas-mercer/zoomies/issues/new/choose); the version before is still there to go back to.

**Your boxes:** from 1.4.0-beta1 or newer they stay, and open the same way. Save every box to your computer first anyway: [how](MANUAL.md#back-up-your-boxes). **From 1.3.0-beta1 or older, the sixteen boxes are emptied, once:** the band makes music another way now and can't play those tunes. How well the pets know you stays.

**Press PLAY before you switch off,** and give it a few seconds. That saves where you are.

## 1.13.0-beta1

1 January 2027.

**Tap a rhythm, and the tune plays it back.** Press FX five times: SPACE, PAWS ON, IN TIME, THE BAND, and now YOUR GROOVE. There every white key is a tap. You don't need a tune: one key will do.

- **Tap three times or more, then rest.** Leave the very end of the bar free: the screen shows the bar as sixteen steps, and the one to leave. When the next bar begins, whoever has the tune plays its own notes on your taps, for eight bars. The screen says who, and counts the bars down
- **Tap again and it's your turn.** Take as long as you like before you start: it isn't a timer
- **HOME leaves,** and so does FX or any other page's button. The white keys are yarn again, and no answer comes later
- **PLAY still stops at once.** If the band naps, a tap wakes them and is your first tap
- **Nobody answers** if whoever has the tune is in bed. The screen says so
- **Nothing of it is kept:** not in a box, a link, undo or a caught tune
- **In a browser,** the Play page's Big controls have it too: "Your rhythm", and a Tap button
- **From outside,** controller 22 above 0 asks for it and 0 leaves

The eight bars, the three taps and the rest at the bar's end are first choices, and may change if they feel wrong in people's hands.

**One thing moved:** on PAWS ON, FX now goes round four faces.

**Fixed: a note that hung over MIDI.** A key played while the band napped stayed on at a synth until PLAY was pressed again. Now it ends when it is over.

The sounds of the places, the saves and everything else are 1.12.0-beta1's.

## Earlier

| | |
| --- | --- |
| [1.12.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.12.0-beta1) | Room for the tune, and a finish: ROOM and FINISH on THE BAND, behind FX on PAWS ON |
| [1.11.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.11.0-beta1) | A sound goes on from the website and the tune plays on; a sound to come back to |
| [1.10.1-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.10.1-beta1) | RUST CLAWS' chords no longer vanish on one loudspeaker. Creations kept there sound a little different |
| [1.10.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.10.0-beta1) | BIG ROOM, 3 AM and UNDER THE SOFA sound more like themselves, so creations kept there do too. PAWS ON in time gets CHOP and SNAG. Sound recipes |
| [1.9.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.9.0-beta1) | The WIGGLE and TOUCH pages come alive. Every place sounds a little different from the start |
| [1.8.2-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.8.2-beta1) | Thrown notes come back two bars on. Your place is saved five minutes apart while you play, so the dip is rarer |
| [1.8.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.8.0-beta1) | PAWS ON in time: PULSE and SWELL |
| [1.7.2-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.7.2-beta1) | A box that can't be read is crossed out, not called empty |
| [1.7.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.7.0-beta1) | Rings on your own notes, HOME takes them out, PAWS ON |
| [1.5.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.5.0-beta1) | String and throat voices |
| [1.4.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.4.0-beta1) | Four patterns, TANGLE and LEASH. The save format since. **Empties older boxes, once** |

## In every release

- `zoomies-VERSION.fwsc` is the one for an FM-1. [The install page](https://ifitfitsitsits.cc/install/) gets it for you.
- `zoomies-VERSION.rfm1` is for the RemoteFM1 app. It is **not** for an FM-1.
- `zoomies-VERSION-app.bin` and `firmware.json` are for tools. `SHA256SUMS` has every file's checksum, and GitHub signed them all as built from this source.
