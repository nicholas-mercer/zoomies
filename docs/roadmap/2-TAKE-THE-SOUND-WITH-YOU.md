# 2. I can take the sound with me

A brief to build from. Written 31 December 2026 against `a05e109`. Nothing here is built, and it waits for the owner's yes to the first question at the end.

**In one sentence:** in the browser, *Save the last two minutes* gives you a sound file of what you just heard.

A **creation** (a link, a file, a box) is something you can go on playing. A **sound file** is what happened: your timing, your knobs, your paws. It can't be opened in Zoomies again. The page has to say so in a sentence, and never call either one the other.

## Smallest slice

In *Keep and share* on the Play page, under "Save or send", for "Zoomies on this page" only:

> **Keep the sound.** The last two minutes, as a sound file you can play anywhere. It's made here, and isn't sent anywhere.
> [ Save the last two minutes ]

- Less than two minutes yet: the button gives what there is, and says how long it is.
- Switched off, or "An FM-1 over USB" chosen: the button isn't there. The FM-1 gets its own sentence, below.
- Muted: it still keeps what the instrument plays, and says so beside the button.
- The file: WAV, 16 bits, stereo, at the rate the sound really runs at ([how it's made](#what-the-file-is)). About 21 MB for two minutes at 44,100 a second, 23 MB at 48,000. The name follows the creation's: `sleepy-mittens.wav`.

## How

Nothing in `base/` changes. Its page already calls an app's own part with the instrument's node and the audio context, ahead of the mute (`base/web/emu/index.html`, `attach`), and its build picks up `app/web/emu/app.js` and `app_worklet.js` if they exist (`base/tools/build.py`, `emu_parts_out`).

| New or changed | What it does |
| --- | --- |
| `app/web/emu/app_worklet.js` | A second node that only listens: it passes on what it hears, a block at a time |
| `app/web/emu/app.js` | `attach({ node, ac })`: connects it, and keeps the last two minutes going round as 16-bit samples, made [as below](#what-the-file-is) |
| `site/js/emu-port.js` | Hands the page around it a `take()` with the `zoomies-on` event, beside the MIDI pair it hands over now |
| `site/js/play.js`, `site/pages/play.html` | The button, the words, a WAV header, the `download()` that is there |

**What must stay true**

- `take()` answers with a copy: `{ rate, frames, left, right }` or nothing. It changes nothing, and the music doesn't stop.
- The ring's length and the header both go by `ac.sampleRate`, read when it starts. The page asks for 44,100, and a browser or a sound card may give something else.
- The ring is set aside once: rate x 120 x 4 bytes. Switching off lets go of it.
- If the second node can't start, the instrument plays as before and the button isn't there.
- Nothing leaves the computer, and no microphone is asked for. Nothing is written until the button is pressed.

### What the file is

The page's sound is 32-bit floating point. The file is 16-bit whole numbers. So **the file can't be the same as the sound to the sample,** and nothing may call it lossless. It is the sound after this, and nothing else:

| | |
| --- | --- |
| Each sample | `x` that isn't a number becomes 0. Held to -1..1. Then `round(x * 32767)`, halves away from zero, as signed 16 bits, low byte first |
| What that costs | Up to half a step, 1/65,534 of full. No dither: written down, so that it is a choice. Louder than full is clipped, and how many samples were is counted and can be asked for |
| Channels | Two, left then right. One coming in is written to both. More than two isn't expected: then there's no button |
| Rate | `ac.sampleRate`, not converted. The same number in the header, and in bytes a second (rate x 4) |
| Length | Whole frames. The header's two sizes are worked out from them |
| If a block didn't arrive | It is silence of the same length, and the page says there's a gap. Never closed up |

### What it costs

The ring is the smallest part of it. At 44,100, in round numbers:

| | |
| --- | --- |
| All the time | The ring, 21 MB (23 MB at 48,000) |
| While saving | A copy of the ring, so that playing can go on over it, and the file made from that: **up to three times as much, about 64 MB,** for a moment. Building the file in pieces for a `Blob`, straight from the copy, saves a third. On top comes what the browser keeps until the link to the file is let go of: today that is a minute (`download()` in `play.js`), and it should be shorter here |
| Messages | The audio thread works in blocks of 128 frames: 344 a second. A message for each makes garbage there, and that is what stutters. So gather 2,048 to 4,096 frames, hand the buffer over instead of copying it, and use a few buffers in turn. Shared memory would need headers the site doesn't send |
| When the page is busy | Messages queue up, and the queue is memory too. It has a limit; beyond it is a gap, as above |

Measure these on a phone before the button goes in: the most memory while saving, and the longest wait in the audio thread, with and without it.

**If listening costs too much:** the instrument is exact enough to play a session again from its log of buttons, keys and knobs. A minute with 309 of them came out with none of 2,646,016 samples different (floating point against floating point, at 44,100, before any file), in about a second. But the log hasn't got notes from MIDI, creations that were opened, or what was in the boxes at the start. So it is the second choice, and a very good test.

## Tests

| What | Where |
| --- | --- |
| The header, the length, left and right the right way round, loudest and quietest values | `tests/play_test.mjs` |
| Nothing yet, half a minute, and round past two minutes: the right end of it, in order | the same |
| Off, an FM-1 chosen, no second node: no button, and no error | the same |
| **What is in the file is what the instrument gave out, after the conversion above:** ten seconds of a scripted session, converted on their own by the test, and every 16-bit number the same | a new one, with the built `app.wasm` |
| The conversion alone: 0, both ends, just past them, half a step either side, not a number | the same |
| 44,100 and 48,000: ring, header and length go by the rate given | the same |
| A block that never came: silence of its length, and it says so | the same |
| The instrument's page builds with the app's own part in it | `tests/site_test.py` |

By hand, once each in Chrome, Safari and Firefox and on one phone: five minutes of playing with it on, listening for stutter; then save, and open the file in something else.

## On an FM-1

It is an audio input to a computer over USB already (`base/README.md`, "USB audio"), so any recorder should be able to take it. **Nobody has tried it with Zoomies.** First the owner does, with the recorder their computer came with. Then the manual gets a paragraph saying what worked. Recording it from the website would need the browser's microphone permission, so it isn't in here.

## The owner

1. **May the page keep the last two minutes in memory from the moment it's switched on?** Advice: yes. The other way is a button to press first, and then the good bit has already happened. If no: "Start keeping" and "Save", the rest unchanged.
2. Play until something is good, save it, and send it to one person. Did they hear what you heard?
3. The FM-1 try above.

## Done when

- The tests pass, and the one that compares every 16-bit number is in CI.
- The most memory while saving, and what listening costs the audio thread, are written down here for one computer and one phone.
- Three browsers and a phone have been listened to, and the result is written down here.
- In the exercise, people say what the file is and what the link is without mixing them up. If not, the words change first.

**To take it back:** remove the button. Nothing kept depends on it. **Stop if** it makes an ordinary phone stutter and the second choice can't be made to work.

**Not in it:** MP3, trimming, fading, separate pets, video, a place to upload to, firmware. Merging it to `main` publishes it, as with everything on the site, so the merge is the release.
