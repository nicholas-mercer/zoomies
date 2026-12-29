# Quieter framing, a footer that belongs, and a new About

29 December 2026. Same pixel world, less furniture. It builds on [SITE-STYLE-PASS.md](SITE-STYLE-PASS.md).

![Home, before and after](img/site/refined-home.png)
![About, before and after](img/site/refined-about.png)

## What changed

| | Before | Now |
| --- | --- | --- |
| Header | Tagline under the logo, current page as a filled block | The box and a bigger wordmark, current page underlined. One line of navigation on most phones |
| Framing | The same 3 px outline on nearly everything, and 6 px floors | A full outline for buttons and warnings, a faint one for screens and speech, plain fills for side notes, nothing where space does it |
| Home | Two gaps stacked above the headline, a floor across the window, steps at uneven heights | One gap, a floor only under the room, and pets, pictures, names and words in shared rows |
| The crew | Four long shelves | No shelves, and everyone's feet at one height |
| Creations | Space under the words in some crates | Title level with the picture, buttons at the bottom of every crate |
| Play | Save and Open in two big boxes | The same buttons, words and messages without the boxes |
| Guide, Install | Heavy floors and wide gaps | A thin line, closer together. No words were cut |
| Footer | A long gap, a cat, a floor and two lines of small print | "A little thing from If It Fits, It Sits." and About, Credits, License |

The page heights at 1280 px wide, for what they say about the gaps: Home 2436 to 2042, Creations 1967 to 1759, Play 1958 to 1750. Type sizes stayed as they were, except
the step names on Home and the small navigation on phones.

![Creations, before and after](img/site/refined-creations.png)
![Home, Play, Creations and About on a phone](img/site/refined-phones.png)

## About, as it reads now

**The pets are real. Their qualifications are questionable.**

> I like music. I like making things with code. I also live with three cats and a dog who are absolutely convinced everything is their business.
>
> So now they have a synthesizer.
>
> G has the bass. Pancake chases the melody. Zed tries to keep everyone behaving. Mr. Pickles sleeps through most of it, then makes a spectacular entrance.
>
> Zoomies is for those times when you want to make something without deciding what it is first. Turn it on, follow your ears, and meddle until something makes you grin. Keep that bit. See what happens next.
>
> No grand plan. Just a little instrument, some code, and four very involved supervisors.

**G:** I approved none of this.

Then Play and Guide, Source, Feedback and Credits. `#source`, `#feedback` and `#credits` still work. Nobody else's credit was touched, and the
non-affiliation line is under Credits.

## The firmware, one line

`app/words.tsv` now says `https://ifitfitsitsits.cc/words/`, which is where a screen reader looks for an FM-1's words. The browser and RemoteFM1 versions were rebuilt with it, and the new
address was found inside the `.rfm1`. Nothing else in `app/` changed. The new sizes and hashes are in [PUBLIC-V1-HANDOFF.md](PUBLIC-V1-HANDOFF.md). The version for a real FM-1 still
can't be built on this Mac, and nothing was put on one.

## What was checked

In a throwaway copy of Chrome, with the sound off:

- All six pages at 1280×800 and 375×812, and every page's ending side by side with the old one. Home, Play and About also in a window 560 px tall.
- Nothing sticks out sideways at 320, 640 (200% zoom at 1280), 768, 1024, 1366 or 1920 px. This caught About's pets being too wide at 320, which is fixed.
- Creations: an example cancelled before and after switching on, played, saved, opened again, put in a box, the warning on a full box, every box as a zip, a file that isn't ours. Cancel
  puts the keyboard back where it was. The same again with the site at the top of an address.
- Focus on the navigation and footer, the skip link, high contrast, less motion, links into the guide, and the tools and boxes both open and closed.
- `./tests/run_tests.sh` passed. `./tests/run_site.sh` passed, 42 checks. Two are new: the umbrella name appears once per page and only in the footer, and About keeps its places, credits, license name and
  non-affiliation line.

Not checked: how any of it sounds, Safari, Firefox, a real phone, a screen reader, or an FM-1.

## Before it goes public

**The address.** DNS, hosting and HTTPS for `ifitfitsitsits.cc` aren't set up, and now the firmware depends on it too.

**Old words files.** Git used to ignore `app/web/words/`, so a site built on GitHub would have dropped the file an older release asks for. It doesn't any more: the file goes in with the next commit.

**Who it's from.** The built site was searched for your name, email, username and this computer's folders, and has none of them. These still point to a person once they're public:

- Every commit's author name and email
- The repository's owner, which is also in the links in the README, CONTRIBUTING, the release notes, `firmware.json` and `app/fm1.toml`
- The Source and Feedback links, once `repo_public` is on
- Release signatures, which name the repository
- The site's fallback address on GitHub, and possibly the domain's registration record

None of that was changed. Hiding it would mean a different owner for the repository and a fresh history, decided before it opens.
