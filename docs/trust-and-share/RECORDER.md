# The recorder's test that failed one run in six

"Keep the sound" has a test that holds a saved file, number for number, against a second listener on the same wire (`tests/keep_test.mjs`). It failed once in six runs
on this computer and once in CI, and passed when run again. Nobody had written down which line failed. It was a real fault in the recorder, and a small one.

## Finding it

| Tried | Result |
|---|---|
| The browser half, 7 times, nothing else running | 7 passed |
| The same, 6 times, beside the site's other tests as `tests/run_site.sh` runs them | 6 passed |
| The page's own thread 4 times slower (`KEEP_SLOW=4`), once | passed |
| 8 and 16 times slower, 10 runs | 4 failed, all on the same line: "each of N numbers what the other listener heard" |

So running it again and again proved nothing, and slowing the page's thread (not the audio thread) brought it out. A failing run then said why, once the test was made to
report it: the file's first sound was in what the other listener heard, 768 frames into it, and the file had **zeros** before that sound where the other listener had
the instrument.

## What was wrong

The recorder is made, then connected to the loudspeaker, then the instrument is connected to it: three calls in `site/js/keep.js` `open()`. It runs from the moment
it is made. If the audio thread comes round between those calls, it hears nothing and wrote that down as silence: two audio blocks of it, 6 ms, in the run that was
looked at. A busy page makes the gap longer and likelier.

It is a fault in what is kept, not only in the test: the file began with silence nobody played. It is very short and at the very front, which is why nobody heard it
and why only a number-for-number comparison caught it.

## The fix

`site/js/keep-worklet.js`: nothing is kept before the first frame that arrives from the instrument. After that, nothing coming in is silence, as before. Five lines, in
the recorder only. Starting only when pressed, Mute not being in the file, nothing leaving the page, two minutes at most, and the instrument's own sound are all as they
were; the test that what you hear is the same with and without the recorder still passes.

## So that it stays fixed

- **Without a browser:** a listener given five blocks of nothing and then sound keeps nothing until the sound, begins there, and still keeps later silence as silence.
- **In Chrome, on purpose:** the instrument's wire is held back a fifth of a second. The file must begin with what was played. On the old recorder both of these fail
  every time, so this no longer depends on a computer being busy.
- **The comparison itself no longer waits "long enough".** It used to look at the second listener's notes 300 ms after the save. Now it waits until that listener has
  told of a frame later than the file, however long a busy page takes to read it. And it asks that the notes be of one frame after another only over the stretch the
  file covers: that listener, too, is made first and connected a moment later, which showed up once while testing the fix.
- **When it doesn't fit, it says where:** where the file's first sound is in what was heard, what the file has before it, and how far the two agree.

After the fix: 8 of 8 runs with the page 8 and 16 times slower, and the ordinary run.

## What is still not known

- Whether the run that failed in CI failed for this reason. Its log wasn't kept. This is the only line that failed in 24 runs here before the fix, and it fails for a cause that fits
  "now and then, on a busy machine".
- Firefox, Safari and a phone start their audio threads differently. The rule in the recorder doesn't depend on which, but only Chrome ran it.
- The slow runs slow the page's thread. A slow audio thread was not tried; the file would have a hole there, which it says, and the test would say where.
