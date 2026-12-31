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
- The file: WAV, 16 bits, stereo, 44,100 a second. About 21 MB for two minutes. The name follows the creation's: `sleepy-mittens.wav`.

## How

Nothing in `base/` changes. Its page already calls an app's own part with the instrument's node and the audio context, ahead of the mute (`base/web/emu/index.html`, `attach`), and its build picks up `app/web/emu/app.js` and `app_worklet.js` if they exist (`base/tools/build.py`, `emu_parts_out`).

| New or changed | What it does |
| --- | --- |
| `app/web/emu/app_worklet.js` | A second node that only listens: it passes on what it hears, a block at a time |
| `app/web/emu/app.js` | `attach({ node, ac })`: connects it, and keeps the last two minutes going round as 16-bit samples |
| `site/js/emu-port.js` | Hands the page around it a `take()` with the `zoomies-on` event, beside the MIDI pair it hands over now |
| `site/js/play.js`, `site/pages/play.html` | The button, the words, a WAV header, the `download()` that is there |

**What must stay true**

- `take()` answers with a copy: `{ rate, frames, left, right }` or nothing. It changes nothing, and the music doesn't stop.
- The rate in the header is the audio context's own, not one assumed.
- Memory is set aside once, about 21 MB. Switching off lets go of it.
- If the second node can't start, the instrument plays as before and the button isn't there.
- Nothing leaves the computer, and no microphone is asked for. Nothing is written until the button is pressed.

**If listening costs too much:** the instrument is exact enough to play a session again from its log of buttons, keys and knobs. A minute with 309 of them came out with none of 2,646,016 samples different, in about a second. But the log hasn't got notes from MIDI, creations that were opened, or what was in the boxes at the start. So it is the second choice, and a very good test.

## Tests

| What | Where |
| --- | --- |
| The header, the length, left and right the right way round, loudest and quietest values | `tests/play_test.mjs` |
| Nothing yet, half a minute, and round past two minutes: the right end of it, in order | the same |
| Off, an FM-1 chosen, no second node: no button, and no error | the same |
| **What is in the file is what the instrument gave out**, sample for sample, for ten seconds of a scripted session | a new one, with the built `app.wasm` |
| The instrument's page builds with the app's own part in it | `tests/site_test.py` |

By hand, once each in Chrome, Safari and Firefox and on one phone: five minutes of playing with it on, listening for stutter; then save, and open the file in something else.

## On an FM-1

It is an audio input to a computer over USB already (`base/README.md`, "USB audio"), so any recorder should be able to take it. **Nobody has tried it with Zoomies.** First the owner does, with the recorder their computer came with. Then the manual gets a paragraph saying what worked. Recording it from the website would need the browser's microphone permission, so it isn't in here.

## The owner

1. **May the page keep the last two minutes in memory from the moment it's switched on?** Advice: yes. The other way is a button to press first, and then the good bit has already happened. If no: "Start keeping" and "Save", the rest unchanged.
2. Play until something is good, save it, and send it to one person. Did they hear what you heard?
3. The FM-1 try above.

## Done when

- The tests pass, and the sample-for-sample one is in CI.
- Three browsers and a phone have been listened to, and the result is written down here.
- In the exercise, people say what the file is and what the link is without mixing them up. If not, the words change first.

**To take it back:** remove the button. Nothing kept depends on it. **Stop if** it makes an ordinary phone stutter and the second choice can't be made to work.

**Not in it:** MP3, trimming, fading, separate pets, video, a place to upload to, firmware. Merging it to `main` publishes it, as with everything on the site, so the merge is the release.
