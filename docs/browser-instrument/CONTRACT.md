# One instrument, two views: the contract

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
| An FM-1 over USB or Bluetooth | `play.js` ("Keep and share") | never touched. The view plays the page's Zoomies only, and says so |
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
- be the page's default before the owner says so.

`tests/now_test.mjs` holds the two answers against what was pressed, with no browser. `tests/easy_test.mjs` presses the view in Chrome.
