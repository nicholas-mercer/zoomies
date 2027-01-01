# Sounds to try

Sound recipes the Play page offers under "Just the sound". What a recipe is: [docs/character-and-performance/RECIPES.md](../../docs/character-and-performance/RECIPES.md).

The three here are sketches made from numbers by `site/make_sounds.mjs`. **Nobody has listened to them.** They are marked `"listened": false` and the page says so.
They are not recommendations.

## Adding one

1. Make it on the Play page: get a sound you like, then "Save just the sound". Open the file in a text editor and fill in `by` and `notes`.
2. Put the file here and add it to `shelf.json`:

```json
{
 "file": "your-sound.zoomies-sound",
 "name": "AS IN THE FILE",
 "world": "THE PLACE IT IS FOR",
 "by": "the name you want shown, or nothing",
 "licence": "CC0-1.0",
 "listened": true,
 "notes": "One line: what it is good for, and on what it was listened to"
}
```

3. `node site/make_sounds.mjs --check` and `node tests/share_test.mjs`. Every file on the shelf has to open and apply in its place.

## Before adding somebody else's

- **Ask, and keep the answer.** The person who made it has to say, in writing, that it may be published here under CC0-1.0. Link that in the pull request.
- **Credit as they ask.** `by` is their choice: a name, a handle, or empty. Never an email address, and never a real name they didn't give for this.
- **Only their own.** A recipe is 28 numbers and a few words. Numbers copied from another instrument's preset, or a name that is somebody's trademark, don't go in.
- **`listened` means a person heard it** on an FM-1 or in the browser, and `notes` says which. If not, it is `false` and the page will say so.
- **Words are shown to everybody.** `name`, `by` and `notes` are read by the maintainers before merging, like any other text on the site.

A recipe can't run anything. The page reads numbers from it, checks each, and shows its words as plain text.
