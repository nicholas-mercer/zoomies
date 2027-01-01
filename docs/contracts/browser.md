# The browser: one instrument, two views, and a recorder

The Play page shows the same instrument twice, as the FM-1's panel and as Big controls, and can keep the last two minutes of sound. Code: `site/js/`, `app/web.c`, `app/web/emu/`. Tests: `tests/easy_test.mjs`, `now_test.mjs`, `keep_test.mjs`.

The Play page has one Zoomies in it: the browser build of the firmware (`app/build/site/emu/app.wasm`), in one frame, with one `AudioContext`, one
worklet, one recorder and one FM-1 connection owner. The FM-1's panel is one view of it. The **big controls** (`?view=easy`) are another view of the same one.
Changing the view makes no second instrument, loads nothing again, and doesn't stop the band.

## Who owns what

| Thing | Owner | The big controls |
|---|---|---|
| The instrument, its sound, its clock | the frame (`base/web/emu/`, pinned, unchanged) | press its keys, buttons and knobs; read what it says |
| Switch on, Mute | the frame's own buttons | click those buttons; watch them |
| "Only one Zoomies plays" across tabs, Switch off | `site/js/play.js` | unchanged |
| The recorder ("Keep the sound") | `site/js/keep.js` through `play.js` | unchanged; it keeps going through a change of view |
| An FM-1 over USB | `play.js` ("Keep and share") | never touched. The view plays the page's Zoomies only, and says so |
| Which view is showing | `site/js/easy.js`, in the address (`?view=easy`) | nothing is stored in the browser |

## In: the same presses as the panel

| From the page | Goes in as | Where |
|---|---|---|
| a key or button held | `{type:"app", keys, btn}`: whole masks, OR-ed with the panel's own in the worklet | `app/web/emu/app_worklet.js` |
| a knob turned | `{type:"enc", role, n}`: the panel's own message | `base/web/emu/worklet.js` |

Nothing else goes in. There is no "set BRIGHT to 60", no "go to the room", no "catch": a slider sends knob clicks, "Catch this bit" is SEQ tapped, "Hold to take back"
is HOME held, a performance gesture is black key 11 with a white key. Whatever the firmware does with a press on an FM-1, it does here.

`Bridge` (`site/js/bridge.js`) is the only thing on the page that sends them:

- `hold(id, {keys, btn})` / `release(id)`: one finger, one key of the keyboard. What is sent is all holds together.
- `tap({keys, btn})`: a short press, one after another, never two at once.
- `turn(role, n)`: knob clicks.
- `releaseAll()`: on window blur, the page hidden, `pagehide`, Switch off, and every change of view.

## Out: what the instrument says of itself

Two read-only exports in `app/web.c`, which only the browser build compiles:

- `zoomies_about()` once: which bit is which white key, black key, button and knob; how long HOME is a tap, a hold, a clean slate; how many faces PAWS ON has.
- `zoomies_now()`: a JSON line, under 2 KB. The worklet asks about 15 times a second of audio time **only while a view is watching**, and posts it only when it differs.
  Watching stops when the big controls are hidden, the tab is hidden, or the instrument is off.

| Field | Means | Shown as |
|---|---|---|
| `on`, `led` | playing; following an outside clock | the top line, Play / Pause |
| `beat` | 1 to 4 of the bar from the transport's step, 0 when nothing plays | four dots. No beat is drawn that the instrument didn't count |
| `page`, `pname`, `room`, `white`, `macros` | which page the panel is on, and what a white key and the four knobs mean there | "the instrument is on its … page": sliders and keys rest |
| `vibe`, `prev`, `next`, `edited`, `warn` | the place, its neighbours, whether its sound was changed, whether it is asking TURN AGAIN | Choose a feeling, and the warning |
| `knobs[4]` `{n, w, v}` | the four knobs of the current page: name, a few words, value | the sliders' labels and numbers |
| `caught` | the tune is held | Catch this bit |
| `keys`, `lit` | what is down right now, whoever pressed it; what is lit | the keys' pressed and lit states |
| `air`, `kept`, `yours` | notes of yours going round; in the caught tune | the line under the keys |
| `step`, `undo`, `hold{pct, what, big, small}` | what HOME held would do next, in the screen's words, and how far a hold has got | Hold to take back |
| `face`, `paws`, `lean[4]{n, at}` | PAWS ON's face, whether it is open, each gesture's name and how far it is held | Shape a performance |
| `space`, `depth`, `waits[]`, `end`, `lands` | the room, who waits, a finish, beats to the bar line | The band |
| `say{id, live, a, b}` | the line at the foot of the screen | shown while live; read out once |

The page keeps **no truth of its own**. Every label, number and pressed state is drawn from the last `zoomies_now()`. A press on the panel, a MIDI controller or
a clock changes what the big controls show like a press on them does. Two small things are the page's, and both are only about presentation:
a slider shows where it asked to be for half a second after the last move, and the "you've changed the sound" note stays a few seconds after the instrument
stops asking.

## States

| State | How it is known | What the view does |
|---|---|---|
| off | the frame's Switch on is there and enabled | one button, Switch on, which clicks the frame's |
| starting | the frame's Switch on is disabled | "Starting…" |
| failed | the frame's alert has text | shows that text, "Nothing is playing", Switch on again |
| on, ready | `about` and `now` have both arrived | the controls |
| on, unable | the frame handed over no sound node, or `about` didn't parse (an older instrument) | guesses nothing; offers the FM-1's panel |
| suspended | the `AudioContext` isn't `running` | "The browser has paused the sound", and "Let it sound" |
| hidden | `document.hidden`, or the other view | everything let go of; nothing asked |

## What it must never do

- make a second instrument, audio graph, recorder or FM-1 connection;
- read or write the instrument's memory, beyond the two text answers above;
- change `base/` (pinned), a DSP or default sound, a save or sound-note format, or what any physical control does;
- send anything to an FM-1;
- become the page's default as a side effect of another change. It is optional, and making it the default is its own decision.

`tests/now_test.mjs` holds the two answers against what was pressed, with no browser. `tests/easy_test.mjs` presses the view in Chrome.

## Keep the sound

### What is in the file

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

### When things happen

| | |
| --- | --- |
| Start | The recorder is only now fetched and connected, beside the instrument's own two connections, which stay as they are. Until then nothing listens |
| The first frame | The file begins with the first frame that reached the recorder from the instrument. The moment between making the recorder and connecting it is not in the file. |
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

### How

| File | What it does |
| --- | --- |
| `app/web/emu/app.js` | fm1-base's page calls it with the instrument's node and the audio context. It says where they are, and nothing else |
| `site/js/emu-port.js` | Hands that to the page around it, with the MIDI pair |
| `site/js/keep-worklet.js` | The listener on the audio thread: to 16 bits, 4,096 frames at a time. Its own output is silent, and connected only so that every browser runs it |
| `site/js/keep.js` | The ring, the WAV, start and stop |
| `site/js/play.js` | The buttons and the words |

No change in `base/`, no shared memory, no new headers.

#### Memory

| | 44,100 | 48,000 |
| --- | --- | --- |
| All the time while it's on: the ring, set aside once | 21.2 MB | 23.0 MB |
| Buffers going back and forth: 64 of them, six seconds' worth, never more | 1.0 MB | 1.0 MB |
| A saved file, until the next save or for a minute | 21.2 MB | 23.0 MB |
| **At most** | **about 43 MB** | **about 47 MB** |

A `Blob` copies its parts as it is made, straight from the ring, so there's no third copy. Saving again lets go of the file before. At 96,000 it's twice as much. These are sums, not measurements from a phone.
