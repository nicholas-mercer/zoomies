# Keep the sound

31 December 2026, from `main` at `1744ac7` (1.9.0-beta1). On the Play page you can keep what you just played as a WAV file. It's the website only: nothing in the instrument, its sound or its saves is different, and `app.wasm` is the
same to the byte.

A **creation** (a link, a file, a box) can be played on and changed. A **sound file** is a recording of what happened: your timing, your knobs, your paws. Zoomies can't open it again.

| Off | On |
| --- | --- |
| ![Not keeping anything, and a button to start](off.png) | ![Keeping the sound, with Save the sound, and Stop and clear](on.png) |

While it's on, a link beside Switch off says so, up by the instrument: ![Keeping the sound](indicator.png)

**It starts only when you press the button.** Never by itself, never remembered for the next visit, and every Switch on begins without it. Whether it should start with the instrument one day is the owner's decision, and isn't made.

## Try it

```bash
sh tests/run_site.sh
```

```bash
python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site
```

Then <http://127.0.0.1:8480/play/>, or the pull request's own preview. Switch on, scroll to *Keep the sound*, press **Start keeping the sound**, play, press **Save the sound**. The file is wherever your browser puts downloads. Double-click it, or send it to somebody.

### Five minutes for the owner

1. **Start keeping**, then play for half a minute: yarn, a knob, PAWS ON with a white key or two. **Save.** The page says how long the file is. Open it in something else: is it what you played, and does it click anywhere you didn't hear one?
2. Play on until it says *Keeping the last 2 minutes*, do something you'd know again, and save once more. The music shouldn't stumble as you press.
3. **Stop and clear.** Save is gone, and so is the link beside Switch off.
4. The same on a phone, half a minute is enough. Does it stutter with it on, and not without? Where did the file go, and does it open there?
5. Send one to a person who has never seen Zoomies. Did it play?

## What is in the file

**Where it listens:** at the instrument's own output, after its limiter, after MASTER, and after the change of rate if the browser doesn't run at 44,100. That is before the page's Mute.

- **MASTER counts, Mute doesn't.** A muted page still gives a file with sound, and says so. With MASTER all the way down the file is silent, and it says that too.
- It isn't what left the speakers: the computer's volume, its own effects and its conversions come later.
- It can't hear a microphone, another tab, the computer, the built-in reading voice, or an FM-1. No permission is asked for.

| | |
| --- | --- |
| File | WAV, plain PCM, 16 bits, stereo, low byte first. `zoomies-2026-12-31-174205.wav`, by your clock |
| Rate | The one the browser runs at, in the header too. Nothing is converted for the file |
| A sample | Not a number becomes 0. Held to -1..1, times 32,767, rounded with halves away from zero. So it's off by up to half a step from the browser's floating point: not lossless. No dither |
| Louder than full | Clipped, as a speaker would |
| Changed otherwise | Nothing: no levelling, fading or trimming |
| Length | At most 120 seconds, whole frames, and what the page says is rounded down |

## When things happen

| | |
| --- | --- |
| Start | The recorder is only now fetched and connected, beside the instrument's own two connections, which stay as they are. Until then nothing listens |
| The first frame | The file begins with the first frame that reached the recorder from the instrument. The moment between making the recorder and connecting it is not in the file. (Until 2027-01 a busy page could put a few milliseconds of silence there: [what was wrong](../trust-and-share/RECORDER.md)) |
| Save | A copy of what there is. It goes on keeping, and nothing is used up |
| Past two minutes | The oldest goes |
| Stop and clear | Disconnected, and its memory let go of |
| Switch off, Factory reset | It stops. **What was kept is still there to save** until you clear it or leave. All but the last tenth of a second or so. Switching on again doesn't start it |
| Working with an FM-1 | It goes on with the Zoomies on this page and says that it isn't your FM-1. It can be saved and stopped, not started |
| The browser pauses the sound (a call, a locked phone) | The instrument stands still too, and so does the recording. The file leaves the wait out, joins where the music did, and the page says so |
| The page was too busy for some seconds | Those frames are lost. The file has silence there of exactly that length, never a hidden cut, and the page says how much |
| The recorder can't start, runs out of memory, or breaks | The page says so. The music goes on |
| The file can't be made | It says so, and what was kept is still there. If the browser itself refuses the download, a page isn't told: press Save again |
| Closing or reloading the page | Gone. It's never in this browser's storage, in a creation, or in the zip of your boxes |

## How

| File | What it does |
| --- | --- |
| `app/web/emu/app.js` | fm1-base's page calls it with the instrument's node and the audio context. It says where they are, and nothing else |
| `site/js/emu-port.js` | Hands that to the page around it, with the MIDI pair |
| `site/js/keep-worklet.js` | The listener on the audio thread: to 16 bits, 4,096 frames at a time. Its own output is silent, and connected only so that every browser runs it |
| `site/js/keep.js` | The ring, the WAV, start and stop |
| `site/js/play.js` | The buttons and the words |

No change in `base/`, no shared memory, no new headers.

### Memory

| | 44,100 | 48,000 |
| --- | --- | --- |
| All the time while it's on: the ring, set aside once | 21.2 MB | 23.0 MB |
| Buffers going back and forth: 64 of them, six seconds' worth, never more | 1.0 MB | 1.0 MB |
| A saved file, until the next save or for a minute | 21.2 MB | 23.0 MB |
| **At most** | **about 43 MB** | **about 47 MB** |

A `Blob` copies its parts as it is made, straight from the ring, so there's no third copy. Saving again lets go of the file before. At 96,000 it's twice as much. These are sums, not what a phone was seen to use.

### The audio thread

A block of 128 frames has 2,902 microseconds. On this Mac, in Node, 30 seconds of the instrument took 166 of them on average, and the listener 7: about 0.25% of the time there is. It makes no buffers of its own, and
sends eleven messages a second. The longest single block isn't given: the Mac was busy with other things, and both had outliers. **A phone hasn't been measured.**

## What was checked

`tests/keep_test.mjs`, in CI with the site's tests:

- The ring and the WAV: empty, short, exactly full, past it, saved while it goes on, a hole, a pause, awkward samples.
- 131 seconds of the built `app.wasm`, with keys, knobs, MASTER, REC and PAWS ON: the file is the last 120, all 10,584,000 numbers.
- In Chrome with the real buttons: every number against a second listener that shares no code with the first. That what comes out is the same with and without it. All of the table above except a phone's own pauses.
- A known tone at 44,100, 48,000 and 96,000, in Chrome's offline renderer.
- The instrument's wire arriving a fifth of a second late, made on purpose, in Chrome and without a browser: the file begins with what was played.
- `KEEP_SLOW=8 node tests/keep_test.mjs browser` runs the browser half with the page's own thread eight times slower, which is how the start was found out.

By hand on this Mac, 31 December 2026, muted, past two minutes, three real downloads each. Two saves one after the other agreed on every number they share:

| | Engine | At |
| --- | --- | --- |
| Chrome 159 | the real one | 44,100 |
| Chromium 139 | Playwright's build, with the tests only, not past two minutes | 44,100 |
| Firefox 146 | Playwright's build | 44,100 |
| WebKit 26.5 | Playwright's build. **Not Safari itself** | 44,100 |

### Not tried yet

- [ ] Safari on a Mac: start, save, open the file
- [ ] An iPhone: start, half a minute, save. Where does the file go? Lock it for ten seconds and unlock: does the page say it paused, and does the file join up?
- [ ] An Android phone: the same, and does it stutter
- [ ] The released Firefox: start, save, open
- [ ] Any phone past two minutes, in another tab for a while, and saved then
- [ ] A real sound card that insists on 48,000 (the tests' 48,000 is Chrome's offline renderer)
- [ ] Listening. Everything here compared numbers, with the sound off
