# A sound to come back to

On the Play page, under "Just the sound". You like the sound that is playing: keep it as your **reference**, turn knobs or try other sounds, and come back to it.
Only the sound goes to and fro ([CONTRACT.md](CONTRACT.md)); the tune plays on.

There is **one** reference. It is 28 numbers and the place they are for. It is not a creation, not a box, not a backup and not a recording, and it is kept
nowhere but in the open page.

## The buttons

| Button | What it does |
|---|---|
| **Keep this sound as my reference** | Reads what is playing and remembers its 28 sound knobs and its place. Changes nothing on Zoomies, saves nothing |
| **Go back to my reference** | Puts the reference's sound on what is playing. The sound you leave is remembered as "what I was trying" |
| **Back to what I was trying** | Puts that sound back on. Press the two in turn to compare |
| **Look again** | Reads what is playing and says how it differs from the reference. Changes nothing |
| **Replace my reference with this sound** | The same as Keep, once there is one. The one before is forgotten, and it says so |
| **Forget my reference** | Forgets it. Changes nothing on Zoomies |

## What it is not

**Not a blind A/B test.** The band isn't paused, rewound or played again for the comparison, so you compare over music that keeps moving: the second
listen is of other bars, maybe with other notes. For the same bars twice, the tools for that are [the audition pages](../trust-and-share/README.md)
(`sh tools/audition.sh`) and the two clips on a shelf sound's card.

**Not storage.** To keep a sound for good: "Save this sound" (a file), or SAVE the creation to a box.

## What happens when

| | |
|---|---|
| **Go back, again and again** | The first time sends the reference. After that, if nothing changed, it says the reference is on already and sends nothing |
| **A knob turned after coming back, then "Back to what I was trying"** | That turn is in neither memory, and going on would lose it. The page stops and says so. Keep it as your reference, or press again to let it go |
| **A knob turned while trying, then "Go back"** | Nothing is lost: the sound you leave, with that turn, becomes "what I was trying". What was there before is forgotten: there is one |
| **Keep, with a reference already** | Replaced. "What I was trying" is forgotten with it |
| **A creation opened, a new tune, a box** | The reference stays. It is a sound: it goes on whatever is playing in its place |
| **Another place** (on Zoomies, or a creation from one) | Not put on, and the page says which two places. It is still kept, and works again back in its place |
| **The other Zoomies chosen** (browser or FM-1) | Not offered there, and never moved across. It says whose it is. Choose that one again and it is offered again |
| **HOME on Zoomies, a clean slate** | The reference is the page's, so it stays. HOME's own memory is untouched by going to and fro |
| **Switch off, unplug, Factory reset, Connect again** | Gone, and the page says so. A connection that comes back could be another FM-1, so nothing is carried over to it |
| **The page loaded again or closed** | Gone. Nothing was written down |
| **An older Zoomies** (1.10.1-beta1 or before) | No reference is kept: it can't change only its sound, so there would be no coming back. The page says so |

## What the page says it knows

The line under the heading says how what is playing differs from the reference **when the page last read it**, with the time. The page reads when you
press something that needs it (Keep, Go back, Back, Look again, opening a sound's card, Save this sound) and is told when Zoomies takes a sound from
it. It never asks by itself, so a knob turned on Zoomies is not shown until the next read, and the line says as much. Nothing is polled.

If Zoomies doesn't answer a sound that was sent, the page doesn't guess: it reads what is playing and says which it was, or that it can't tell.
It never sends a sound twice by itself.

## Tested

`tests/play_test.mjs`, in a real Chrome. With a made-up FM-1: every row of the table above except HOME, plus refusal, no answer, and unplugging. With the page's
own Zoomies, for real: keep, put another sound on, back, and back again, each read back from the instrument; on a screen 360 wide from the keyboard; and with
the browser's storage refused. **Not tested:** an FM-1, a phone, Safari, a screen reader. Whether it is good for comparing sounds by ear nobody has tried.
