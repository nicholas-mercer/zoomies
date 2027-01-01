# Sounds to try

Sound recipes the Play page offers under "Just the sound". What a recipe is: [docs/character-and-performance/RECIPES.md](../../docs/character-and-performance/RECIPES.md).

The first two here are sketches made from numbers by `site/make_sounds.mjs`. The owner listened to their clips afterwards and kept them, so they are marked
`"listened": true` with who and to what; a third was listened to and taken off. Kept is not the same as recommended, and the page doesn't say it is. Three more each move a knob or two to show what it does, and nobody has listened to those:
[docs/explore/EXAMPLES.md](../../docs/explore/EXAMPLES.md). What the card shows and how the clips in `previews/` are made: [docs/trust-and-share/RECIPES.md](../../docs/trust-and-share/RECIPES.md).

## Adding one

1. Make it on the Play page: get a sound you like, then "Save this sound". Open the file in a text editor and fill in `by` and `notes`.
2. Put the file here and add an entry to `shelf.json`, after ours:

```json
{
 "file": "your-sound.zoomies-sound",
 "name": "AS IN THE FILE",
 "world": "THE PLACE IT IS FOR, AS IN THE FILE",
 "by": "the name you want shown, or nothing",
 "licence": "CC0-1.0",
 "listened": true,
 "heard": "Who listened, and on what: Sam, on an FM-1 through headphones",
 "intent": "One line: what it is meant to be",
 "source": "Where it came from, and where its maker said it may be here: a link to the issue or pull request",
 "notes": "As in the file"
}
```

   `file` is lower-case letters, digits and dashes. Leave `heard` out and `listened` false if nobody has listened: the page then says so. One without the other is refused.

3. Check it. This renders nothing and sends nothing anywhere:

```bash
./build.sh --web && python3 site/build.py && node site/make_sounds.mjs --check && node tests/share_test.mjs
```

4. Optional: its two clips, the place as it starts and with the sound. Needs ffmpeg, numpy and scipy. Listen to the page it makes, then commit `previews/`:

```bash
python3 tools/recipes/previews.py --page && open app/build/recipes/index.html
```

   Without this step the sound is offered without clips, which is fine. If a sound or its place changes later, step 3 says its clips are stale, and this makes them again.

## Before adding somebody else's

- **Ask, and keep the answer.** The person who made it has to say, in writing, that it may be published here under CC0-1.0. Link that in the pull request.
- **Credit as they ask.** `by` is their choice: a name, a handle, or empty. Never an email address, and never a real name they didn't give for this.
- **Only their own.** A recipe is 28 numbers and a few words. Numbers copied from another instrument's preset, or a name that is somebody's trademark, don't go in.
- **`listened` means a person heard it** on an FM-1 or in the browser, and `heard` says who and on what. If not, it is `false` and the page will say so. Whoever wrote the numbers
  can't mark their own sketch listened by having rendered it.
- **Words are shown to everybody.** `name`, `by` and `notes` are read by the maintainers before merging, like any other text on the site.

A recipe can't run anything. The page reads numbers from it, checks each, and shows its words as plain text.
