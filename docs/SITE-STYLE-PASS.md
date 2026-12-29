# The website: how it looks and how it talks

> The framing, the header and footer, and the About page have changed since. [SITE-REFINEMENT.md](SITE-REFINEMENT.md) has what is true now where the two differ.

29 December 2026. This pass redrew the site as a small musical clubhouse and rewrote its words. The firmware, the instrument, sharing and the save format didn't change.

![Home, before and after](img/site/home-before-after.png)
![Play, before and after](img/site/play-before-after.png)

## How it looks

**Every edge is somewhere a cat could sit.** Sprites sit on panels, shelves, boxes and the footer, and what they're doing belongs with what's under them: Pancake
in a box beside Save, Zed next to Catch and Ask a cat, Mr. Pickles near the drop, G keeping an eye on the footer.

| | |
| --- | --- |
| Rooms | Each page borrows a vibe's ground, soft colour and yarn from `app/vibes.h`. Home and Play are mint, Creations peach, Guide lilac, Install and About gold |
| Pixels | Sprites are drawn at whole multiples only. `--n` in `site/style.css` is how many screen pixels one of theirs gets |
| Outline | One kind, 3 px with a pixel missing at each corner, for buttons, panels, speech and the current page. Paragraphs don't get boxes |
| Cardboard | For things that hold creations: the four examples and your full boxes |
| Yarn | A stepped thread under the header. It's decoration, not a picture of anything playing |
| Movement | A blink or a tail, for twelve seconds, then still. None at all if the visitor asks for less motion |

**Type.** *Zoomies Pixel* is for the name, headings, navigation and buttons. It's ours: `tools/gen_site_face.py` draws it (86 characters, under 2 KB), under GPL-3.0-only like
the rest. Use it at 20, 30, 40 or 50 px, so its pixels stay whole. (Phones get 25 px headings, which is the one exception.) *Barlow* is for reading, and is the instrument's own typeface. It's bundled, under the SIL Open Font License
(`fonts/OFL.txt` in the built site). A pixel face for paragraphs was tried and was too thin to read for long.

## How it talks

- Like a person: contractions, whole sentences, and something you can picture.
- Buttons, errors and warnings say exactly what happens. The jokes stay out of them.
- FM-1 names stay in capitals, next to what they do: "Press SEQ to catch it."
- The pets get a line now and then, with their name on it. Pancake adores you, Zed would like that put back, G complains, and Mr. Pickles heard the word drop.
- No promises we can't check. "Can take up to 30 seconds", not "always saved". "Hasn't been tested on an FM-1", not "coming soon".

| Where | Before | After |
| --- | --- | --- |
| Home | Come play with our strange little household | The pets started a band. |
| Home | Everybody has a job, and you can hear when they stop doing it. | Everyone has a part in the tune. Send one of them to bed and you'll hear what's missing. |
| Creations | Try one opens the Play page and asks before it touches what you have there. | Pick one to try. You'll get a chance to save your current creation before replacing it. |
| Play | Where you are can take half a minute to be remembered while it… | Your current sound saves automatically, but it can take up to 30 seconds while you're playing. |
| Install | Not yet. Zoomies runs in the browser and the simulator, but nobody has played this version on a real FM-1. | Still trying it on the real thing. This build hasn't been tested on an FM-1. |
| About | Source and feedback | A person, three cats and a dog |

## What moved

- **Play** puts the instrument first and sizes it to the window. MIDI ports, keyboard shortcuts, Copy session and Factory reset are under "Keyboard and tools".
- **Guide** has a list of sections that stays beside the text, and folds up on a phone. Old links to its sections still work, and it reads whole without JavaScript.
- **Install** opens with the status and a way to play now. The backup and recovery steps are all still there.
- **About** tells the story, then feedback, source and credits.

![Creations](img/site/creations.png)
![Guide](img/site/guide.png)
![Home, Play, Creations and Guide on a phone](img/site/phones.png)

## What was checked

In a throwaway copy of Chrome with the sound muted. Your own browser, boxes and FM-1 weren't touched.

- All six pages at 1280×800 and 375×812, looked at. Nothing sticks out sideways at 320, 640 (the same as 200% zoom at 1280), 768, 1024, 1366 or 1920 px wide.
- The panel and Mute fit without scrolling at 1280×800, 1366×768 and 1152×720.
- An example cancelled before and after switching on, save, open and play, saving again after opening, into a box, the warning on a full box, every box as a zip, a file that isn't
  ours, a second tab, and an example link from Creations. Cancel puts the keyboard back where it was.
- No sound before Switch on. Nothing asked of any other site. No errors in the console.
- The skip link, keyboard focus, high contrast, less motion, no JavaScript, links into the guide, and the site both at the top of an address and in a folder.
- `./tests/run_tests.sh` passed. `./tests/run_site.sh` passed, 40 checks. The install check now looks for the new wording, and also that nothing links to an installer. New ones: the
  site's own address is only used in metadata, and writing on cardboard has enough contrast.
- The firmware was the same after this pass: `app/` had git tree `dde7b875d3db5b333778ba7a78e66f05601d3c28`.

## What's left

- **Nobody listened.** Everything above was seen or measured, not heard.
- **Only Chrome.** Safari, Firefox, a real phone and a real screen reader still need a go.
- **No FM-1.** Sharing over USB was tested against the simulator. In the browser, only the USB panel's look was checked this time.
- **On an upright phone** the panel is wider than the screen, so you slide it. Sideways fits, but you still scroll to reach the lower keys.
- **The address.** `ifitfitsitsits.cc` is in the site's settings, but DNS, hosting and HTTPS aren't set up. Boxes saved in a browser stay with the address they were made at. [PUBLISHING.md](PUBLISHING.md#on-ifitfitsitsitscc) has the steps.
