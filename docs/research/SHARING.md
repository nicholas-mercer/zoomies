# Making something and passing it on

Research and design only, 29 December 2026. Nothing here is built.

## The recommendation

**Add one button: "Copy a link".** The whole creation goes in the link itself.

A Zoomies creation is 196 bytes. Written so it can sit in a web address, that's 262 characters, and the finished link is **296**. It needs no account, database or upload, and costs nothing to run. The person who opens it gets the card the Play page already has, hears the creation in the browser, and can put it on their own FM-1.

Almost everything else already exists. This is website work. **The FM-1's firmware doesn't have to change.**

After that, in order: a smoother "Open your boxes" when an FM-1 is plugged in, then a small shelf of other people's creations that you choose by hand, then possibly a QR code on the FM-1's own screen. A hosted community library is worth waiting on.

## What's already there

All read in the source.

| You want to | Today | Where |
| --- | --- | --- |
| Reach an FM-1 from the site | Choose "An FM-1 over USB", press Connect | [play.js](../../site/js/play.js), `connect` |
| See its sixteen boxes by name | "Look in the boxes" | `lookInBoxes()` |
| Take one | Save beside each box, a `.zoomies` file | same |
| Take everything | "Save every box", one zip | `all` |
| Check a file before it touches anything | The instrument's own C, running in the page | [look.js](../../site/js/look.js), [web.c](../../app/web.c) |
| Put one in the browser's Zoomies or an FM-1 | Play now, or choose a box; warns what it replaces | `drawCard()`, [carry.js](../../site/js/carry.js) |
| Survive a pulled cable or lost answer | Whole or not at all | `pack()`; [share_test.mjs](../../tests/share_test.mjs) |
| Open a chosen creation from a link | `/play/?try=calm`, for the site's own four | end of `play.js` |
| Show creations | Four, made by a repeatable recipe | [make_examples.py](../../site/make_examples.py) |

The gaps are small: you can't share without handling a file, the page forgets an FM-1 it has already been allowed to use, and there's no way to show someone else's creation.

One thing is unproved. The documents record the sharing page tested against a simulated FM-1, and list **a real FM-1 on a real cable as not tested**. Test that before building on it.

## What a creation is

The complete creation is the right thing to share, and the only one worth supporting now.

| In the file | Not in the file |
| --- | --- |
| The tune as it stands, all 32 steps | How the pets feel about you (it stays on your instrument) |
| Every sound knob, the vibe, tempo, key, mood, swing, octave | Echoes still ringing |
| Who's in bed, song or loop, ZOOMIES | Yarn in the air, held keys, a drop under way |
| Yarn that has settled in the loop | The volume |
| Whether it's caught, and in which part of the song | Undo, and whether it starts asleep |
| The seed, for what comes next | A title, a name or a date. **There's nothing about you in it** |

### Will they hear what I heard?

| You share | They get | Say on the card |
| --- | --- | --- |
| A **caught** loop | The same notes, who plays and the same part of the song, for as long as it's caught | **Caught.** Plays just as it was kept |
| One that's **still wandering** | The same tune and sound at the start. Then their pets take it somewhere else | **Still wandering.** Starts here, then goes its own way |

Three honest limits:

- A creation opened over a running instrument joins at the beat it's on. The same loop can start from a different place in its cycle.
- The notes are the same on an FM-1 and in a browser. The sound is made by different maths, so it's very close, not identical. Nobody has compared the two by ear for this research.
- An incoming clock sets the tempo.

I rendered each of the site's four examples twice in the browser build, from a fresh start for 20 seconds. All four gave the same sound and the same MIDI both times, including the three that aren't caught. That shows one build repeats itself; it doesn't compare browsers.

The file has a "caught" flag but the site doesn't show it. It needs one small reader in `app/web.c`, which only the website build includes.

### Not worth sharing by themselves

| Piece | Why not now |
| --- | --- |
| A sound without a tune | Useful one day, but needs a new format, a new way to apply it, and an answer to "what happens to mine?". You can already open a creation and tap ARP: a new tune, with the same sound |
| A tune without a sound | Half of what makes it recognisable is the sound |
| A bare seed | Loses every change you made. 239 of 240 caught loops in the save test would have come back as another tune |
| All sixteen boxes in one link | About 4,000 characters. The zip does it better |
| A recording | A big file and a different promise. The browser instrument plays the real thing |

## The first version

### A journey

1. Sam has caught something on an FM-1. They plug it in and open the Play page.
2. They press Connect. The browser asks about MIDI, and they allow it. The page shows the sixteen boxes by name.
3. Beside COZY LOAF are two buttons: **Save** and **Copy a link**. Sam copies the link and pastes it into a message.
4. Alex opens it on a phone. The page says: *COZY LOAF. Toy Box, 132 bpm, C sunny. Caught: it plays just as it was kept.* Nothing sounds yet.
5. Alex switches Zoomies on and presses **Play it now**, turns some knobs, and presses SEQ to let the boys at it.
6. Alex has an FM-1 at home. On a computer, they open the same link, connect, and put it in box 5, which the page says is empty. What was playing carries on.

### How the link works

`https://ifitfitsitsits.cc/play/#z=` and then the file in URL-safe base64.

- The part after `#` is **not sent to the server** ([MDN on fragments](https://developer.mozilla.org/en-US/docs/Web/URI/Reference/Fragment)). The site's host never sees the creation.
- It is still public to anyone who has the link. You can't take a link back once it's sent.
- The page decodes it, refuses anything too long before reading further, and gives the bytes to `look()`, exactly as if a file had been chosen. The checksum and every limit are checked by the same C code.
- Opening a link only shows the card. It never plays, saves or replaces.
- A chat app's preview picture will be the Play page's ordinary one, because the server can't see which creation it is.

Packing it smaller gains little: ordinary compression got the four examples to between 183 and 193 bytes.

**No title or name in the first version.** The instrument already names every creation from its contents, and the same creation always has the same name. A name typed into a link could be changed by anyone who passes it on, so it would look like proof and be none. Credit belongs on the shelf, where a person checks it. If people ask for a note in a link, add a short one labelled "note with this link", shown as plain text.

### What "preview" can mean

Three meanings, in the order I'd offer them:

1. **See it.** Name, vibe, tempo, key, caught or wandering. Exists, apart from the last one.
2. **Play it in the browser before it goes on your FM-1.** The FM-1 carries on untouched. This is the best preview there is and works today. Putting a creation in a box doesn't interrupt either instrument.
3. **Hear a bit without replacing the browser's own tune.** This needs a second copy of the instrument for a moment. It's affordable: on this Mac, in Node, the site's build made 20 seconds of sound in 0.32 to 0.50 seconds, using 32 MB of memory. It would be a short excerpt, made in the background and then played while the page's instrument is paused. **Phones and Safari are unmeasured.** Leave it for the shelf, where hearing several in a row matters.

### Protecting what's there

The current page warns before replacing and suggests saving first. For a creation from someone else, go one step further: if something is playing, choose **Put it in a box** and the first empty box to begin with. If all sixteen are full, don't choose one for them.

## Plugging in

| Situation | Can it work? | What Zoomies should do |
| --- | --- | --- |
| The page is open, permission was given before, an FM-1 is plugged in | Yes. A page can ask whether it already has permission without a pop-up ([MDN](https://developer.mozilla.org/en-US/docs/Web/API/Navigator/requestMIDIAccess)) and is told when a MIDI device arrives | Recognise it and offer **Open your boxes** |
| Someone opens the page for the first time | Yes, after they press Connect and the browser asks. Chrome asks for all MIDI use since version 124 ([Chrome](https://developer.chrome.com/blog/web-midi-permission-prompt)) | Keep today's button. Never ask on arrival |
| Plugging in the FM-1 opens the website | **No.** A USB device can't open a page | Say so nowhere; just print the address in the guide |
| Plugging it in shows a notification to click | Only in Chrome's family, with the browser running, and only if the device announces a web address in its USB description ([Chrome](https://developer.chrome.com/docs/capabilities/usb)). It is on by default in [Chromium's current source](https://chromium.googlesource.com/chromium/src/+/main/chrome/browser/browser_features.cc) | **Defer.** The FM-1 base has no such description, so it means changing how the FM-1 introduces itself over USB, beside audio and MIDI, on every system. Too much risk for a shortcut |

The page asks the instrument who it is before saying anything (`findCompanions()`), and talks only to FM-1s. Recognising one must read its name and nothing else until the player presses **Open your boxes**.

| Browser | Web MIDI | What the page should do |
| --- | --- | --- |
| Chrome, Edge | Yes | Everything |
| Firefox on a computer | Yes, through a permission add-on it offers to install ([Mozilla](https://developer.mozilla.org/en-US/docs/Mozilla/Firefox/Releases/108)) | It may already work, because the page tests for the feature. **Untested here.** Don't promise it |
| Chrome on Android | Listed as supported ([Can I use data](https://github.com/Fyrd/caniuse/blob/main/features-json/midi.json)) | Untested with an FM-1 |
| Safari, all iPhones and iPads | No (same data) | Say it plainly. Links, files and the browser instrument don't need MIDI |

If the FM-1 is unplugged, today's page notices and says what to do. Keep that. If two pages have it open, answers can cross; the browser instrument already uses a lock for one page at a time, and the USB side should do the same.

## Four ways to share

| | Files (today) | Link | A shelf chosen by you | Hosted library |
| --- | --- | --- | --- | --- |
| For the sender | Save, find, attach | Copy, paste | Fill in a short form | Make an account |
| Stored | With the people | In the link | In the repository | In a database |
| Size limit | None that matters | 296 characters now. About 370 if a creation grew to its 238-byte limit | None that matters | None |
| Running cost | None | None | None: static files | Hosting, mail, backups |
| Your time | None | None | Minutes for each one | Constant |
| Taking it back | Impossible | Impossible | Possible, from the next build | Possible, and must be prompt |
| Main risk | People lose files | An app might cut or mangle a long link | You become the queue | Moderation, privacy, abuse, security |
| Verdict | Keep | **First** | **Second** | Wait |

### Compatibility

- A newer Zoomies must open every older link for good. Copy real version 1 links into the tests now.
- An older FM-1 refuses a newer creation and says to update. It changes nothing.
- The website is always current, so the page can open a creation that a connected FM-1 can't. When creations reach version 2, check the FM-1's version **before** offering to send.
- Version 1 creations should go on being written as version 1 for as long as they use nothing newer. That keeps old links and old instruments useful for longest.
- Retuning a vibe changes shared creations too: the file keeps the knob positions, and takes the vibe's filter range, feel and bass pattern from the firmware. Treat those numbers as part of the format.

### Safety

- Only bytes go to the checker, never a web address to fetch. That keeps a link from making the page load something else.
- Text is put on the page as text. The current code does this with `textContent`; keep it.
- A valid creation is still a stranger's sound settings. The limiter and the sound tests cover extremes, and nothing plays until it's asked to.
- Connecting reads. It never uploads. The page should go on saying "Your creations aren't sent anywhere else."

## Putting people on the site

A shelf on the Creations page, called something like **Found in other people's boxes**. Every one is put there by you.

**Sending one in.** Exporting and publishing stay separate. After "Copy a link" there's a quiet second line: *Want us to put it on the site?* It opens a short GitHub form, like the two already in use, with the link filled in ([GitHub allows this](https://docs.github.com/en/issues/tracking-your-work-with-issues/using-issues/creating-an-issue)). A link is text, so nobody has to zip a file for GitHub any more. The person reads it and presses submit themselves.

| Asked for | Rule |
| --- | --- |
| The link | Required. Must open |
| What to call you | Optional. Any name, or "someone's cat". GitHub shows their account on the public form, so say that **before** they go there |
| One or two lines about it | Optional, up to 140 characters |
| One link of yours | Optional, `https` only |
| "I made this. Zoomies' site may show it, and people may open it, change it and share it" | Required tick |
| "I know this form is public" | Required tick |

Don't ask for an email address, age, location or real name.

**Choosing.** You open it, listen, check the words and link, and add two things to the repository: the 196-byte file and a few lines in a list. Then the ordinary build:

- fails unless the file is 196 bytes, passes the instrument's own check, and its name isn't already taken;
- treats every word as text, limits its length, and allows only `https` links, marked so search engines don't follow them;
- draws the picture from the simulator, so nobody uploads images.

Publish by merging, as now. Start with one new creation when there's a good one. No counts, likes, rankings or dates that make it look neglected.

**Taking one down.** On request, without a reason. It goes from the site with the next build. **It stays in the repository's public history**, and copies people already have can't be recalled. The form must say so. If that's a problem for someone, don't publish theirs. A name can be changed or removed the same way.

**Someone without GitHub.** They can send you a link however they already talk to you, and you can add it with their clear yes. If that happens often, that's the evidence for something better.

## What others do

| Who | How | Tells us |
| --- | --- | --- |
| [FRASIL River](https://river.frasilsynth.com/), for an FM-1 firmware | Backs up scenes from an FM-1 in the browser, with a community library, artists and bookmarks. An account needs an email and password | **The closest match.** Community sharing on the FM-1 already exists. It also shows how much comes with it: accounts, privacy and cookie pages |
| [Tuna](https://github.com/delirioux/tuna), another FM-1 firmware | Each piece has a code and a link that plays it in the browser | Links that open in an FM-1's browser version aren't new. A Tuna link names one of its pieces; from what its README says, it doesn't carry a player's edits |
| [MANIFOLD](https://github.com/stets43/Manifold) | A seed is a piece to replay or share | Seeds are common |
| [Aisling's editor](https://aisling.stephen8n.com/editor/) | Edits in the browser, or on the FM-1 over USB | Browser editing over USB is common here |
| [BeepBox](https://github.com/johnnesky/beepbox) | The whole song is in the address | Proves the self-contained link over many years, with songs far longer than ours |
| [Strudel](https://strudel.cc/technical-manual/project-start/) | Short links from a database, or the whole code in a long one. Its manual says the short ones aren't guaranteed | A good reason to choose the long kind |
| [PICO-8](https://www.lexaloffle.com/dl/docs/pico-8_manual.html) | A cartridge is a picture with the program inside, or a post on its forum | A shared thing can be charming in itself |
| [Patchstorage](https://patchstorage.com/) | 18,041 patches from 2,484 people for 113 platforms, on its front page that day | A big library is a big undertaking, and a place to point people rather than rebuild |
| Novation Components | Browser editing and sending packs over MIDI ([guide](https://support.novationmusic.com/hc/en-gb/articles/4411798472082-Circuit-Components-guide)) | Established. I read this through search results, not the pages, so take the detail lightly |

I found no hardware instrument that shows a playable QR code of what it's playing. The search was short and that proves nothing.

### What could be Zoomies' own

Each part exists somewhere. Together they make something with its own character:

- The gift is **alive**. A caught loop stays as you left it. A wandering one becomes theirs.
- It's the actual thing, not a recording or a reference to one, and small enough to be the link.
- It arrives with a silly name and a cat sitting in the box.
- Nobody has to join anything.

## What it takes

| Piece | Website | FM-1 firmware |
| --- | --- | --- |
| Copy a link, open a link | Yes | None |
| "Caught" or "still wandering" on the card | Yes, with one reader in `app/web.c` (website build only) | None |
| Remember a permitted FM-1, "Open your boxes" | Yes | None |
| Start with an empty box | Yes | None |
| The shelf and its form | Yes | None |
| Hear an excerpt | Yes, in the background | None |
| **QR code on the FM-1** | A shorter address helps | Yes: a new screen, a QR drawer, a way to reach it, a card and spoken words |

The QR idea is already in [PLAN.md](../PLAN.md) line 374. By the QR standard's sizes, 296 characters need a 61 × 61 code. With its margin that's 69 squares, or 207 of the screen's 240 pixels at 3 pixels each. It fits; whether a phone reads it at that size is **unknown**. If it does, you could share from the sofa with no computer, on any phone. That's the delightful version, and the first firmware step worth taking.

## In stages

| Stage | What | Go on when |
| --- | --- | --- |
| 0 | Test today's page on a real FM-1: look, save, put back, unplug halfway | It's whole or not at all, on a real cable |
| 1 | **Copy a link.** Open it. Caught or wandering | People pass links around without being asked to |
| 2 | Open your boxes on plugging in. An empty box to begin with | The connection isn't what people get stuck on |
| 3 | The shelf: three to six creations from people who said yes | You enjoy keeping it, and there's more than you can fit |
| 4 | QR on the FM-1; hearing excerpts on the shelf | A phone reads the code off a real screen |
| Later | A hosted library | See below |

**Why wait on a library.** It would bring accounts, private data, moderation, removal requests, abuse, mail, backups and a bill to a site that today is plain files. Nobody has yet asked for one. FRASIL's exists, so it wouldn't be a first either. Look again if the shelf has more good submissions than you can handle for two or three months running, or if people keep asking to search.

## Done means

**Stage 1**
- A link made from the browser and one made from an FM-1's box open byte for byte the same as the file.
- It survives being pasted into the messaging apps your friends actually use, and opened on an iPhone, an Android phone, and Chrome, Firefox and Safari on a computer.
- Cut, changed, too long, foreign and newer links are each refused in plain words, and change nothing.
- Opening one makes no sound and saves nothing before a button is pressed.
- The network panel shows no request containing the creation.
- Works by keyboard and screen reader: "Link copied" is spoken, and if copying isn't allowed, the link is shown selected.
- Real version 1 links are in the tests for good.

**Stage 2**
- With permission already given, plugging in offers the boxes without another question. Without it, nothing pops up.
- Two FM-1s, another firmware, other MIDI gear and a pulled cable each get a clear sentence.

**Stage 3**
- No entry can be built without its recorded yes. A broken file, long text or a `javascript:` link stops the build.
- Removing one takes one change and leaves no dead link behind.

## Still to find out

1. Does the present page work with a real FM-1 over a cable? **First.**
2. Which chat apps shorten, wrap or break a 296-character link?
3. Does the browser instrument start properly on an iPhone when opened from inside a chat app?
4. How long does an excerpt take on an ordinary phone, and does 32 MB more memory matter there?
5. Can a phone read a 61-square code from the FM-1's screen?
6. What wording should cover other people reusing a shared creation? The form's sentence is a suggestion, not legal advice.
