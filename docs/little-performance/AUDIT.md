# What a player can already mean

Read from the code at 5dde8ec (1.11.0-beta1): `app/app.c`, `app/play.h`, `app/music/music.c`, `app/sound/timed.h`, `app/sound/punch.h`. Written before anything was built,
so that nothing is built twice because it is badly explained.

## What each thing does today

"In a save" means a creation, a box, undo and a caught time round (`phrase_t`, and the knobs in `creation_t`). "MIDI" means the notes that go out over USB.

| What | How | It lasts | In a save | MIDI | Changes the notes |
| --- | --- | --- | --- | --- | --- |
| The song | by itself (black key 5: SONG or LOOP) | seven parts, 4 or 8 bars each, round and round | on or off, and the part | yes: whoever rests is silent | no. Who rests is `out`, worked out from the part |
| The song's drop | by itself, at the end of "a breather", two times in three | a bar of build, then two bars | no | yes | no. Everybody starts their pattern over |
| ZOOMIES (ALGORITHM) | knob | until turned back | yes | yes: fewer notes | no. Which steps are let through |
| A pet to bed | black keys 1 to 4 | until called again | yes | yes: that channel stops | no |
| REC, the drop | tap | from the next bar: a bar of build, the slam, two bars livelier | no | yes | no. Everybody starts over; whoever the song has resting plays for two bars |
| Capture (SEQ) | tap; held: earlier times round | until tapped again | yes | yes | holds them as they are; the song's part is held too |
| Stutter, backwards, twice as fast, up (black 6 to 9) | hold | while held | no | yes | no. Which step the tune reads |
| DIVE (black 10) | hold | while held | no | no | no |
| PAWS ON: WOBBLE, SHINE, BLOOM, PUMP | hold a white key there | while held | no | no | no |
| PAWS ON in time: PULSE, SWELL, CHOP, SNAG | the same, after FX | while held; SWELL arrives on a bar line | no | no | no |
| PLAY | tap | until tapped again | no (how it starts is a house rule) | Stop, and every note let go at once | no |
| A sound recipe, or SURPRISE held | the website; ARP held | until undone | the knobs | no | no |
| Yarn, Pancake's answer, a learned tune | white keys | four times round; for good in a caught tune | only what was caught or learned | yes | yes, and HOME takes them out |

## The four intentions

| Intention | What there is | What is missing |
| --- | --- | --- |
| **Make room**: less going on, the pulse and your idea still there | ZOOMIES turned down thins everybody, and stays down: coming back is turning it to where it was, by eye. Beds take one pet out, and stay. LOOP to SONG hands it to the song, which chooses its own moment. CHOP and DIVE change the sound, not who plays | Something that is yours, for now, and that gives the band back as it is by then |
| **Build**: something is coming | SWELL, in time: the sound opens until the bar line. REC: a bar of rising notes and a hush, in every place alike | A way there that is not always the big drop |
| **Bring back**: the band as it is now | Letting go of a PAWS ON key does this for the sound. For who plays there is only turning things back by hand, or REC, which also starts every pattern over | The other half of making room |
| **Finish**: an end that was meant | PLAY stops on the sample it is pressed: whatever was sounding is let go, mid-note and mid-bar, over whichever chord it was. Turning ZOOMIES down and putting pets to bed first makes it quieter, not an ending, and all of that is then in the save | An ending on home, together, with room for the last note |

Rehearsed with `tools/listen/render.c` and seed 17001, stopping with `play:0`: in BIG ROOM at bar 12.4 the stop let go of a chord 0.78 s old, a bass note 0.06 s old and a tune
note in one block; UNDER THE SOFA at the same place cut G's tune 0.19 s into a note. Nothing about the stop knows where the bar or home is. Restarting goes on from the middle of
that bar, which is right for a pause and odd after an ending.

## What was chosen

Two mechanisms, both new, both small, and nothing else:

1. **The room.** One thing over the arrangement, never in it: who rests for now, and how much is let through. Making room is turning it on. Bringing back is turning it off,
   and it lands on a bar line. The way to that bar line is the build, and how much of one it is belongs to the place. So three intentions are one mechanism, and the big way
   of coming back stays what it was: REC.
2. **The ending.** Armed, it waits for a bar line; there the band plays home once, in the place's own manner, and holds it; then it is stopped, as PLAY stops it.

Not built, because they exist: anything for the sound (SWELL, CHOP, BLOOM do it); a second drop; a new way to thin one pet (beds); a way to end by fading (MASTER).
Not built, because they are a different product: scenes, a song editor, a recorded performance in a save.

[CONTRACT.md](CONTRACT.md) says exactly what the two do, and what they never do.
