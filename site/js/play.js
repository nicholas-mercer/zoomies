// SPDX-License-Identifier: GPL-3.0-only
// The Play page: the instrument in its frame, and carrying creations to and from it or an FM-1. Nothing sounds, asks for MIDI or
// changes a creation until something is pressed that says so.
import { look, looker, fileName, inWords, howItGoes, toLink, inLink, lookInLink } from "./look.js";
import { Zoomies, notOurs, freeBox, whatNow } from "./carry.js";
import { findCompanions } from "../companion/companion.js";
import { zip } from "../companion/zip.js";
import { Keeper, SECONDS, howLong } from "./keep.js";
import { Bridge } from "./bridge.js";
import { views } from "./easy.js";
import { soundOf, toText, soundFileName, readSound, putOn, readShelf, clipsOf, sameSound, differ, named, knobList, MOST } from "./recipe.js";

const $ = (id) => document.getElementById(id);
let here = null, fm1 = null;                             // the two places, when they can be reached
let card = null;                                         // the creation that was chosen, not yet put anywhere
let seen = null;                                         // the boxes, as last looked at in the place chosen
let last = "";                                           // what the last FM-1 said it was running: worth knowing when it stopped answering
const running = (v) => (v === "DEV" ? "a test build of Zoomies. Those all call themselves DEV, so it can't say which" : `Zoomies ${v}`);
let busy = false, opener = null;                         // opener: what was pressed to open a creation, to go back to
let saves = 0, keeps = true;                             // how often the browser's Zoomies has saved, and whether the last one is really in the browser
let missed = false;                                      // a link came in while something else was going on

const bridge = new Bridge();                             // the one way to play the Zoomies in the frame from this page, and to know how it is (bridge.js)
const place = () => (picked("where") === "fm1" ? fm1 : here);
const picked = (name) => document.querySelector(`input[name="${name}"]:checked`).value;
const spot = () => (picked("where") === "fm1" ? "on your FM-1" : "in this browser");
/** what was seen in the boxes is of a Zoomies that was there then: nothing is aimed at it any more */
function unsee() {
  seen = null;
  $("list").replaceChildren();
  $("box").replaceChildren();
  document.querySelector('input[name="to"][value="play"]').checked = true;
}
// (the line may be far from the button that was pressed, under the boxes for one: what happened is brought into view, and never further than that)
function shown(e) { const r = e.getBoundingClientRect(); if (e.textContent && (r.top < 0 || r.bottom > innerHeight)) e.scrollIntoView({ block: "nearest" }); }
function tell(text) { $("by-hand").hidden = true; $("said").textContent = text; $("wrong").textContent = ""; shown($("said")); }
function sorry(text) { $("by-hand").hidden = true; $("wrong").textContent = text; $("said").textContent = ""; shown($("wrong")); }

// ---------------------------------------------------------------------------------- the instrument, and one of it ---
function putFrame() {
  const f = document.createElement("iframe");
  f.title = "Zoomies, the instrument";
  f.src = "../emu/";
  f.allow = "autoplay; midi";
  f.addEventListener("load", () => {
    const body = f.contentDocument && f.contentDocument.body;
    if (here && here.gone) { wentOff(); tell("Zoomies is off."); }     // (Factory reset loads the instrument's page again, by itself)
    bridge.frame(f);
    if (body) new ResizeObserver(() => { f.style.height = `${Math.ceil(body.getBoundingClientRect().height) + 8}px`; }).observe(body);
  });
  $("frame").replaceChildren(f);
}
function start() {
  $("elsewhere").hidden = true;
  if (!navigator.locks) return putFrame();
  // held for as long as this page is open: two instruments would write over each other's boxes
  navigator.locks.request("zoomies-instrument", { ifAvailable: true }, (lock) => {
    if (!lock) { $("elsewhere").hidden = false; return undefined; }
    putFrame();
    return new Promise(() => {});
  });
}
$("retry").addEventListener("click", start);
addEventListener("zoomies-on", (e) => {
  if (here) here.close();
  tryKeeping();
  here = new Zoomies(e.detail.input, e.detail.output, "Zoomies in this browser");
  sound = e.detail.sound;
  bridge.on(sound);
  $("off").disabled = false;
  if (picked("where") === "here") { unsee(); tell(card ? "" : "Zoomies is on."); }
  $("waiting").hidden = true;
  show();
  if (card) toCard();
  if (recipe) aim().then(show, () => {});
});
function wentOff() {
  if (here) here.close();
  here = null;
  onto = null;
  bridge.off();
  soundOff();
  if (picked("where") === "here") unsee();
  show();
}
$("off").addEventListener("click", () => {
  wentOff();
  putFrame();                                            // (the old frame goes, and its sound with it)
  if (keeps) tell("Zoomies is off. Your boxes are still here, and so is your sound as it was last saved.");
  else sorry("Zoomies is off. This browser couldn't save the last changes, so they're gone. Anything it saved before that is still here.");
});
// Can it keep anything? Tried now and at each Switch on, and told by the instrument's frame after every save
function forgetful(yes) { keeps = !yes; $("forgetful").hidden = keeps; }
addEventListener("zoomies-kept", (e) => { saves++; forgetful(!e.detail.ok); });
function tryKeeping() {
  try {
    localStorage.setItem("zoomies-try", "1");
    localStorage.removeItem("zoomies-try");
    forgetful(false);
  } catch { forgetful(true); }
}
tryKeeping();

// --------------------------------------------------------------------------------------------- what can be pressed ---
function show() {
  const usb = picked("where") === "fm1", at = place();
  $("plug").hidden = !usb || !!(fm1 && !fm1.gone);
  $("asleep").hidden = usb || !!here;
  const a = usb ? fm1 && !fm1.gone && fm1 : here;
  $("at").textContent = usb
    ? a ? `You're working with your FM-1. It says it's running ${running(a.version)}.`
      : `No FM-1 is connected.${last ? ` The last one said it was running ${last}.` : ""}`
    : a ? `You're working with Zoomies in this browser. An FM-1 isn't touched.` : "";
  $("at").hidden = !$("at").textContent;
  for (const e of document.querySelectorAll(".whose")) e.textContent = spot();
  for (const id of ["save", "copy", "look", "all", "recipe-save", "ref-keep"]) $(id).disabled = busy || !at;
  for (const e of document.querySelectorAll("#where input, #to input, #box, #file, #ours button, #list button, #connect, #recipe-file, #recipe-shelf button, #recipe-mine-do")) e.disabled = busy;
  $("never").disabled = busy;
  $("off").disabled = busy || !here;
  drawCard();
  drawSound();
  drawRecipe();
  drawRef();
}
async function job(doing, f) {
  if (busy) return;
  const from = document.activeElement;
  busy = true;
  tell(doing);
  show();
  try {
    await f();
  } catch (e) {
    sorry(why(e));
  } finally {
    busy = false;
    if (fm1 && fm1.gone) { fm1.close(); fm1 = null; if (picked("where") === "fm1") unsee(); }
    show();
    if (missed) { missed = false; fromMissed().catch((e) => sorry(why(e))); }
    // (a button that was off for a moment, or has gone, takes the keyboard's place on the page with it)
    if (from !== document.body && document.activeElement === document.body) {
      from.focus();
      if (document.activeElement === document.body) $("file").focus();
    }
  }
}
function why(e) {
  const more = whatNow(e.code, picked("where") === "fm1");
  return more === undefined ? `That didn't work: ${e.message || e}` : `${e.message} ${more}`.trim();
}

// ---------------------------------------------------------------------------------------------------- to a computer ---
function download(bytes, name, type = "application/octet-stream") {
  const a = document.createElement("a"), blob = bytes instanceof Blob ? bytes : new Blob([bytes], { type });
  a.href = URL.createObjectURL(blob);
  a.download = name;
  document.body.append(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 60000);
  return a.href;
}
const save = () => job("Reading what's playing…", async () => {
  const it = await place().playing();
  download(it.bytes, fileName(it));
  tell(`Downloading ${it.name} as ${fileName(it)}.`);
});
$("save").addEventListener("click", save);
$("first").addEventListener("click", save);
// A browser only lets a page copy while a press is fresh, and reading from an FM-1 takes a moment. So it's handed the promise of a link
// where it takes one, and if it takes neither, the link is there to copy by hand
async function copyLink(get) {
  const it = get(), link = it.then((x) => toLink(x.bytes, location.href));
  link.catch(() => {});                                  // (awaited below: this only keeps an early one quiet)
  let ok = false;
  try {
    await navigator.clipboard.write([new ClipboardItem({ "text/plain": link.then((t) => new Blob([t], { type: "text/plain" })) })]);
    ok = true;
  } catch { /* not that way */ }
  const text = await link;
  if (!ok) try { await navigator.clipboard.writeText(text); ok = true; } catch { /* nor that */ }
  const { name } = await it;
  tell(ok ? `Link copied. Anyone who opens it gets ${name}.` : `Your browser wouldn't copy the link to ${name}, so here it is.`);
  if (ok) return;
  $("by-hand").hidden = false;
  $("link").value = text;
}
function byHand() { if (!$("by-hand").hidden) { $("link").focus(); $("link").select(); } }
$("copy").addEventListener("click", async () => {
  await job("Reading what's playing…", () => copyLink(() => place().playing()));
  byHand();
});
$("look").addEventListener("click", () => job("Looking in the boxes…", async () => { const odd = oddOnes(await lookInBoxes()); tell(`Here's what's in them.${odd ? ` Something is in ${odd} that can't be read. It was left alone.` : ""}`); }));
$("all").addEventListener("click", () => job("Reading everything…", async () => {
  const at = place(), playing = await at.anything(), boxes = await lookInBoxes(), odd = oddOnes(boxes);
  if (odd) {                                             // (half a zip would look like a whole one)
    sorry(`No zip was made: ${odd} can't be read, so it wouldn't be everything. Nothing was changed. The others can each be saved from the list, and so can the bytes of what can't be read, for somebody to look into.`);
    return;
  }
  const two = (n) => String(n).padStart(2, "0");
  const files = [{ name: `now-playing-${fileName(playing)}`, data: playing.bytes }];
  boxes.forEach((it, k) => { if (it) files.push({ name: `box-${two(k + 1)}-${fileName(it)}`, data: it.bytes }); });
  const d = new Date();
  download(zip(files, d), `zoomies-${d.getFullYear()}-${two(d.getMonth() + 1)}-${two(d.getDate())}.zip`, "application/zip");
  const n = files.length - 1;
  tell(`Downloading ${n === 0 ? "what's playing" : `what's playing and ${n === 1 ? "one box" : `${n} boxes`}`} ${spot()}, in one zip. ${{ all: `All sixteen boxes could be read${n < 16 ? ", and the rest are empty" : ""}.`,
    none: "No saved boxes were found. If you have packed any, they aren't in it." }[at.found] || "This version can't tell an empty box from one it can't read, so count them against what you packed."}`);
}));
/** the boxes something is in that can't be read, in words, or "" */
function oddOnes(boxes) {
  const k = boxes.flatMap((it, i) => (it && it.odd ? [i + 1] : []));
  return k.length ? `${k.length === 1 ? "box" : "boxes"} ${k.join(", ")}` : "";
}

async function lookInBoxes() {
  try {
    seen = await place().boxes();
  } catch (e) {
    unsee();
    throw e;
  }
  fillBoxes();
  $("list").replaceChildren(...seen.map((it, k) => {
    const li = document.createElement("li");
    const number = document.createElement("b"), what = document.createElement("span");
    number.textContent = k + 1;
    what.textContent = it ? it.name : "empty";
    li.append(number, what);
    if (it) {
      li.className = "full";
      const more = document.createElement("small");
      more.textContent = it.ok ? `${it.vibe}, ${it.caught ? "caught" : "wandering"}` : it.odd ? "Not empty, but Zoomies can't open it." : "This page can't read it. You can still save it.";
      if (it.ok) li.title = inWords(it);
      li.append(more);
      const b = document.createElement("button");
      b.type = "button";
      b.textContent = it.odd ? "Save its bytes" : "Save";
      b.setAttribute("aria-label", it.odd ? `Save the bytes of box ${k + 1}, which can't be read, to this computer` : `Save box ${k + 1}, ${it.name}, to this computer`);
      b.addEventListener("click", () => {
        download(it.bytes, it.file || fileName(it));
        tell(it.odd ? `Downloading ${it.file}. It isn't a creation and can't be opened: it's for somebody to look into, and may hold your music.` : `Downloading ${it.name} as ${fileName(it)}.`);
      });
      const c = document.createElement("button");
      c.type = "button";
      c.textContent = "Copy a link";
      c.setAttribute("aria-label", `Copy a link to box ${k + 1}, ${it.name}`);
      c.addEventListener("click", async () => {
        await copyLink(async () => it);
        byHand();
      });
      li.append(b);
      if (it.ok) li.append(c);
    }
    return li;
  }));
  return seen;
}

// ------------------------------------------------------------------------------------- the sound itself, as a WAV ---
// Of the browser's Zoomies only, whichever one the rest of the page is working with, and only from when somebody presses the button until they stop it,
// switch off or leave. Every Switch on begins without it. What was kept before a switch-off can still be saved, until it's cleared.
let sound = null, keeper = null, starting = false, saving = false, wavAt = "", clock = 0;
function tellSound(text, bad = false) { $("sound-said").textContent = bad ? "" : text; $("sound-wrong").textContent = bad ? text : ""; }
function soundOff() {
  sound = null;
  const early = starting;
  starting = false;                                      // (with its window gone, the start under way may never answer)
  if (!keeper) return;
  if (early || !keeper.take.frames) { keeper.stop(); keeper = null; } else keeper.stop("off");
}
function soundEnded(why) {
  if (why !== "off") tellSound("The browser stopped the recorder. The music isn't affected, and what was kept up to then can still be saved.", true);
  drawSound();
}
function drawSound() {
  const on = !!keeper && keeper.going, kept = !!keeper && !starting, fm1 = picked("where") === "fm1";
  $("sound-start").hidden = kept;
  $("sound-start").disabled = starting || !sound || fm1;
  $("sound-start").textContent = starting ? "Starting…" : "Start keeping the sound";
  $("sound-save").hidden = $("sound-stop").hidden = !kept;
  $("sound-save").disabled = saving || !kept || !keeper.take.frames;
  $("sound-stop").textContent = on ? "Stop and clear" : "Clear it";
  $("keeping").hidden = !on;
  const time = kept ? howLong(keeper.take.seconds) : "", full = kept && keeper.take.frames === keeper.take.room;
  const state = !kept ? (fm1 ? "This is for the Zoomies on this page. It can't record an FM-1." : sound ? "Not keeping anything." : here ? "This browser can't do it. Everything else works." : "Switch Zoomies on first.")
    : !on ? `Stopped. ${time} from before is still here. Save it, or clear it to start again.`
    : `${keeper.paused ? "The browser has paused the sound. " : ""}${full ? `Keeping the last ${time}.` : `Keeping the sound: ${time} so far.`}${fm1 ? " It's the Zoomies on this page, not your FM-1." : ""}`;
  if ($("sound-state").textContent !== state) $("sound-state").textContent = state;
  if (on && !clock) clock = setInterval(drawSound, 1000);
  if (!on && clock) { clearInterval(clock); clock = 0; }
}
$("sound-start").addEventListener("click", async () => {
  if (keeper || !sound) return;
  const from = sound;
  let mine = null;
  starting = true;
  tellSound("");
  try {
    mine = keeper = new Keeper(from, soundEnded);
    drawSound();
    if (!await mine.open(() => keeper === mine)) return;
    starting = false;
    tellSound(`Started. It holds up to ${howLong(SECONDS)}, and then the oldest goes.`);
  } catch (e) {
    if (mine && keeper !== mine) return;                 // (switched off meanwhile: that has been dealt with)
    keeper = null;
    console.warn("the sound can't be kept", e);
    tellSound(e instanceof RangeError ? "There isn't enough memory free to keep the sound. Close a few tabs and try again. The music isn't affected."
      : "The recorder didn't start. Check your connection and try again. The music isn't affected.", true);
  } finally {
    if (!mine || keeper === mine || !keeper) starting = false;
    drawSound();
    if (keeper && keeper === mine && document.activeElement === document.body) $("sound-stop").focus();
  }
});
$("sound-save").addEventListener("click", async () => {
  if (saving || !keeper) return;
  const mine = keeper, two = (n) => String(n).padStart(2, "0");
  saving = true;
  try {
    const it = await mine.wav();
    if (keeper !== mine) return;                         // (cleared meanwhile)
    if (!it.frames) { tellSound("There's nothing to save yet. Give it a moment."); return; }
    await it.file.slice(0, 44).arrayBuffer();            // (a browser that couldn't find room for the file says so only when it's read)
    if (wavAt) URL.revokeObjectURL(wavAt);               // one file at a time is enough to hold on to
    const d = new Date(), name = `zoomies-${d.getFullYear()}-${two(d.getMonth() + 1)}-${two(d.getDate())}-${two(d.getHours())}${two(d.getMinutes())}${two(d.getSeconds())}.wav`;
    wavAt = download(it.file, name);
    const muted = document.querySelector("#frame iframe")?.contentDocument?.getElementById("mute")?.getAttribute("aria-pressed") === "true";
    tellSound([`Downloading ${howLong(it.seconds)} of sound as ${name}.`,
      it.silent ? "There's nothing but silence in it. Is MASTER all the way down?" : mine.going && muted ? "The page is muted, but the file isn't." : "",
      it.holes ? `The page was too busy to hear it all: ${it.missing < it.rate / 10 ? "a moment" : `about ${(it.missing / it.rate).toFixed(1)} seconds`} of it ${it.holes === 1 ? "is a gap" : `is ${it.holes} gaps`} of silence.` : "",
      it.waits ? "The browser paused the sound along the way. The file leaves the wait out." : ""].filter(Boolean).join(" "));
  } catch (e) {
    console.warn("the sound can't be saved", e);
    tellSound("The browser couldn't make the file. It may be short of memory or space. What was kept is still here, so you can try again.", true);
  } finally {
    saving = false;
    drawSound();
  }
});
$("sound-stop").addEventListener("click", () => {
  if (!keeper) return;
  keeper.stop();
  keeper = null;
  tellSound("Stopped and cleared. The music isn't affected.");
  drawSound();
  ($("sound-start").disabled ? $("sound") : $("sound-start")).focus();
});

// ------------------------------------------------------------------------------------------------ just the sound ---
// A recipe that was opened is shown with what it would be put on and what would change, and nothing more. Put on, it goes as a sound note (docs/contracts/sound-only.md):
// only the 28 knobs, to the very Zoomies that was looked at, which takes it only if it is still in that place with the sound the card was drawn from. The tune is
// not sent and not touched. A Zoomies that doesn't say it takes one (1.10.1-beta1 and before) is never sent one: it is offered the old way, by that name, with what
// that loses, and nothing is ever sent the old way unasked.
let recipe = null, onto = null, recipeFrom = null;        // the recipe; what putOn() said about what was playing when it was looked at (with at: where that was, and
                                                         // alone: it takes a sound by itself); what was pressed to open it
let shelved = null, clips = null, previews = null;       // if it came off our shelf: what the shelf says of it, and its two clips made ahead of time (or { stale })
function tellRecipe(text, bad = false) { $("recipe-said").textContent = bad ? "" : text; $("recipe-wrong").textContent = bad ? text : ""; }
function dropRecipe() { hush(); recipe = onto = shelved = clips = null; $("recipe-all").open = false; }
const knobItems = (list) => list.map((k) => { const li = document.createElement("li"); li.textContent = `${k.knob} ${k.at}`; return li; });

// The clips: two short files made ahead of time (tools/recipes/previews.py), the same phrase as the place starts and with this sound. One player, which exists only
// once Play was pressed, and loads nothing before that. It is never on top of the instrument: with Zoomies sounding on this page it won't start, and says what to do.
// It reads nothing from the instrument and sends it nothing, so the tune, the boxes and an FM-1 are as they were.
let player = null, hearing = "";
const sounding = () => !!here && document.querySelector("#frame iframe")?.contentDocument?.getElementById("mute")?.getAttribute("aria-pressed") !== "true";
function tellClips(text) { $("recipe-clips-said").textContent = text; }
function hush(say = "") {
  if (player) { player.pause(); player.removeAttribute("src"); player.load(); }
  const was = hearing;
  hearing = "";
  if (was || say) tellClips(say);
  if (was) drawClips();
}
function drawClips() {
  const ok = !!clips && !clips.stale, world = recipe ? recipe.world.name : "";
  $("recipe-clips").hidden = !clips;
  $("recipe-hear").hidden = !ok;
  if (!clips) return;
  $("recipe-clips-what").textContent = ok
    ? `Two clips made ahead of time${clips.seconds ? `, ${Math.round(clips.seconds)} seconds each` : ""}: the same few bars in ${world}, as the place starts and with this sound. They aren't your tune, and playing one changes nothing.`
    : `The clips for this sound were made from other numbers, or before ${world} was changed, so they aren't offered.`;
  for (const [which, says] of [["before", "Play the place as it starts"], ["after", "Play it with this sound"]]) {
    $(`recipe-hear-${which}`).textContent = hearing === which ? "Stop" : says;
    $(`recipe-hear-${which}`).disabled = busy;
  }
}
function hear(which) {
  if (!clips || clips.stale) return;
  if (hearing === which) { hush("Stopped."); return; }
  if (sounding()) {
    hush();
    tellClips("Zoomies is sounding on this page, and a clip on top of it would tell you nothing. Press Mute on Zoomies first, then this again. Your tune carries on, and nothing in it changes.");
    return;
  }
  if (!player) {
    player = new Audio();
    player.preload = "none";
    player.addEventListener("ended", () => { hearing = ""; tellClips("That was the clip."); drawClips(); });
    player.addEventListener("error", () => { if (hearing) { hearing = ""; tellClips("The clip didn't load. Check your connection and try again. Nothing changed."); drawClips(); } });
    player.addEventListener("timeupdate", () => { if (hearing && sounding()) hush("Stopped the clip: Zoomies is sounding again."); });
  }
  player.src = `../sounds/previews/${clips[which]}`;
  hearing = which;
  tellClips(which === "before" ? `Playing ${recipe.world.name} as it starts.` : `Playing ${recipe.world.name} with ${recipe.name}.`);
  drawClips();
  player.play().catch(() => { if (hearing === which) { hearing = ""; tellClips("The browser wouldn't play the clip. Nothing changed."); drawClips(); } });
}
$("recipe-hear-before").addEventListener("click", () => hear("before"));
$("recipe-hear-after").addEventListener("click", () => hear("after"));
function drawRecipe() {
  $("recipe-card").hidden = !recipe;
  if (!recipe) return;
  const at = place(), usb = picked("where") === "fm1";
  $("recipe-card-name").textContent = recipe.name;
  $("recipe-from").textContent = `A sound made in ${recipe.world.name}, and only for creations in ${recipe.world.name}.${recipe.by ? ` By ${recipe.by}.` : ""}${recipe.notes ? ` ${recipe.notes}` : ""}`;
  $("recipe-about").textContent = shelved
    ? [shelved.intent ? `Meant to be: ${shelved.intent}${/[.!?]$/.test(shelved.intent) ? "" : "."}` : "", shelved.listened ? `Listened to: ${shelved.heard}${/[.!?]$/.test(shelved.heard) ? "" : "."}` : "Not listened to, so it isn't a recommendation.",
      shelved.licence ? `Shared under ${shelved.licence}.` : ""].filter(Boolean).join(" ")
    : "From a file you opened. Nobody at Zoomies has checked or listened to it.";
  $("recipe-lesson").hidden = !(shelved && shelved.teaches);
  if (shelved && shelved.teaches) {                      // an example that shows one thing (docs/contracts/sound-only.md): what, and how to hear it. Nothing here does anything
    const moved = shelved.moves.join(" and "), on = shelved.example ? `the example ${shelved.example}` : `a creation in ${recipe.world.name}`;
    $("recipe-teaches").textContent = `What it shows: ${shelved.teaches}`;
    $("recipe-try").textContent = `To hear it: ${shelved.example ? `open ${shelved.example} under "Try one of ours"` : `play something in ${recipe.world.name}`}, keep that sound as your reference (below), put this sound on, and go back and forth. `
      + `On ${on} only ${moved} ${shelved.moves.length > 1 ? "differ" : "differs"}; on anything else in ${recipe.world.name} the list below says what would. You're comparing over a tune that keeps playing, so give each a few bars.`;
  }
  drawClips();
  $("recipe-onto").textContent = !at ? "" : !onto ? "" : onto.ok ? `It would go on ${onto.name}, which is playing ${spot()} in ${onto.vibe}.` : "";
  const list = onto && onto.ok ? onto.changes : [];
  $("recipe-changes").replaceChildren(...list.map((c) => { const li = document.createElement("li"); li.textContent = `${c.knob} ${c.from} to ${c.to}`; return li; }));
  $("recipe-do").disabled = busy || !at || !onto || !onto.ok || onto.same;
  $("recipe-never").disabled = busy;
  $("recipe-warn").textContent = !at ? (usb ? "Connect your FM-1 first." : "Switch Zoomies on first, up at the top. Nothing changes until you choose here.")
    : !onto ? "" : !onto.ok ? `${onto.why} Nothing changed.` : onto.same ? "What's playing has this sound already."
    : `${list.length === 1 ? "One knob" : `${list.length} knobs`} would change. ${onto.alone
      ? "Only the sound: the tune goes on as it is, with its notes, which of them are yours, the tempo and the key. "
        + `${onto.warn ? `${onto.warn} ` : ""}Hold HOME afterwards if you want the old sound back. Saved to a box it would be called ${onto.becomes}: a name is made from everything in a creation, its sound too.`
      : `The Zoomies ${spot()} is an older one that can't change only the sound. The old way sends the whole creation again: the notes, the tempo and the key stay, but which notes were your own is forgotten, `
        + `yarn still in the air is dropped, a hand on PAWS ON is let go, and a stopped band starts. It would be called ${onto.becomes} then. ${onto.warn ? `${onto.warn} ` : ""}`
        + "Hold HOME afterwards to go back to the creation as it was. Updating the FM-1 gets you the new way."}`;
  $("recipe-do").textContent = onto && onto.ok && !onto.alone ? "Put it on the old way" : "Put this sound on";
}
/** what is playing in the place chosen, and what the recipe would do to it */
async function aim(at = place()) {
  if (!recipe || !at) { onto = null; return; }
  const it = await at.playing();
  onto = { ...await putOn(it, recipe), at, alone: await at.canSound() };
  await sawPlaying(at, it);
}
/** a sound note, sent once. -> "on": it said so. "looked": no answer came, this page looked, and it is on. "asis": no answer, looked, and it is as it was.
 *  "no": it refused, and changed nothing. Throws when it can't be said which (unsure), or it has gone */
async function sendSound(at, o, sound) {
  let took;
  try { took = await at.sound(o.ask); } catch (e) { if (e.code !== "failed") throw e; return "no"; }
  return took ? "on" : await arrived(at, o, sound) ? "looked" : "asis";
}
/** a sound note went out and no answer came: which was it? Looked at, never sent again. -> true: it is on. false: it is as it was. Throws: it can't be said */
async function arrived(at, o, sound) {
  let now;
  try { now = await putOn(await at.playing(), sound); } catch { throw at.unsure(); }
  if (now.ok && now.same) return true;
  if (now.ok && sameSound(now.now, o.now)) return false;
  throw at.unsure();
}
async function chooseSound(name, get, from, shelf = null) {
  dropRecipe();
  recipeFrom = from;
  await job(`Opening ${name}…`, async () => {
    tell("");
    const it = await readSound(await get());
    if (!it.ok) { tellRecipe(`${name} was not opened. ${it.why}`, true); return; }
    if (shelf) previews ??= await fetch("../sounds/previews/previews.json").then((r) => (r.ok ? r.json() : null)).catch(() => null);
    recipe = it.sound;
    shelved = shelf;
    dropMine();
    $("recipe-knobs").replaceChildren(...knobItems(await knobList(recipe)));
    clips = shelf ? await clipsOf(recipe, shelf.file, previews) : null;
    tellClips("");
    tellRecipe("");
    await aim();
  });
  if (recipe) { $("recipe-card").scrollIntoView({ block: "center" }); $("recipe-card").focus({ preventScroll: true }); }
}
// Saving a sound: read once, shown with room for a name of its own, who made it and notes, and downloaded only when asked. The words go through the same
// rules as those of a file that is opened (recipe.js named). Nothing is sent anywhere, and Zoomies is only read
let mine = null;                                         // { sound, of, when, whose }: what was read, the creation it was read from, when and where
function dropMine() { mine = null; $("recipe-mine").hidden = true; $("recipe-mine").reset(); }
$("recipe-save").addEventListener("click", async () => {
  await job("Reading what's playing…", async () => {
    tell("");
    const at = place(), it = await at.playing(), r = await soundOf(it);
    await sawPlaying(at, it);
    dropRecipe();
    dropMine();
    mine = { sound: r, of: r.name, when: timeNow(), whose: spot() };
    $("recipe-mine-what").textContent = `The sound ${mine.of} had ${mine.whose} when this page read it (${mine.when}): its 28 sound knobs, for creations in ${r.world.name} only. The tune isn't in it.`;
    $("recipe-mine-knobs").replaceChildren(...knobItems(await knobList(r)));
    $("recipe-mine").hidden = false;
    tellRecipe("");
  });
  if (mine) { $("recipe-mine").scrollIntoView({ block: "center" }); $("recipe-mine-title").focus({ preventScroll: true }); }
});
$("recipe-mine").addEventListener("submit", (e) => {
  e.preventDefault();
  if (!mine || busy) return;
  const r = named(mine.sound, { name: $("recipe-mine-title").value, by: $("recipe-mine-by").value, notes: $("recipe-mine-notes").value }), of = mine.of;
  download(toText(r), soundFileName(r), "application/json");
  dropMine();
  tellRecipe(`Downloading ${r.name} as ${soundFileName(r)}: the sound ${of} had, for creations in ${r.world.name}. The file has the 28 numbers and your words, and not the tune.`);
  $("recipe-save").focus();
});
$("recipe-mine-never").addEventListener("click", () => { dropMine(); tellRecipe("Cancelled. Nothing was saved, and nothing changed."); $("recipe-save").focus(); });
$("recipe-file").addEventListener("change", () => {
  const f = $("recipe-file").files[0];
  $("recipe-file").value = "";
  if (!f) return;
  chooseSound(f.name, async () => new Uint8Array(await f.slice(0, MOST + 1).arrayBuffer()), $("recipe-file"));
});
$("recipe-never").addEventListener("click", () => { dropRecipe(); tellRecipe("Cancelled. Nothing changed."); show(); (recipeFrom && !recipeFrom.disabled ? recipeFrom : $("recipe-file")).focus(); });
$("recipe-do").addEventListener("click", () => job("Putting the sound on…", async () => {
  tell("");
  const r = recipe, at = place();
  hush();
  const shown = onto;                                    // (what the card said it would do, which is what was agreed to)
  await aim(at);                                         // (what is playing now, not what was playing when the card was drawn)
  if (!onto || !onto.ok || onto.same) { tellRecipe(onto && !onto.ok ? `${onto.why} Nothing changed.` : "Nothing changed.", !!onto && !onto.ok); return; }
  const o = onto, n = o.changes.length, knobs = n === 1 ? "one knob" : `${n} knobs`;
  if (shown && shown.ok && shown.alone !== o.alone) { tellRecipe("This isn't the Zoomies the card was drawn for. Nothing changed. The card shows what it would do here.", true); return; }
  if (!o.alone) {                                        // the old way, which the button said it was
    await at.play({ bytes: o.bytes, name: o.becomes });
    dropRecipe();
    tellRecipe(`${o.name} has the sound ${r.name} now, ${spot()}, and is called ${o.becomes}: ${knobs} changed, the old way. Hold HOME if you want it back as it was.`);
    $("recipe").focus();
    return;
  }
  if (shown && shown.ok && !sameSound(shown.now, o.now)) {         // a knob was turned, or something opened, since the card was drawn: what was agreed to is not what would happen
    tellRecipe(`The sound ${spot()} has changed since this card was drawn. Nothing was put on. The card shows what it would change now: press again if you still want it.`, true);
    return;
  }
  const went = await sendSound(at, o, r);
  if (went === "no") {
    await aim(at).catch(() => { onto = null; });         // it said no, and changed nothing. Why, it says on its screen; here, by looking again
    tellRecipe(onto && !onto.ok ? `${onto.why} Nothing changed.` : onto && !sameSound(onto.now, o.now)
      ? `The sound ${spot()} changed just as this was sent, so it wasn't put on. The card shows what it would change now: press again if you still want it.`
      : `The Zoomies ${spot()} didn't take the sound. Nothing changed.`, true);
    return;
  }
  if (went === "asis") {
    await aim(at).catch(() => { onto = null; });
    tellRecipe(`No answer came, so this page looked: the sound ${spot()} is as it was. Nothing changed. Press again to send it.`, true);
    return;
  }
  sawSound(at, r.world.id, r.knobs, o.vibe);
  dropRecipe();
  tellRecipe(`${o.name} has the sound ${r.name} now, ${spot()}: ${knobs} changed, and the tune went on as it was.${went === "on" ? "" : " (No answer came, so this page looked, and it's on.)"} Hold HOME if you want the old sound back. To keep it, save it to a box.`);
  $("recipe").focus();
}));
// ------------------------------------------------------------------------------------------ a sound to come back to ---
// One reference sound, and the one that was playing when the player last went back to it. Both are 28 numbers and the place they are for: not a tune, not a
// creation, not kept anywhere but in this page's memory, and each belongs to the one connection it was read from (docs/contracts/sound-only.md). Going to and fro
// sends a sound note without the flag for HOME: comparing never takes HOME's memory. What the page says about the instrument's sound is what it last READ, with
// the time: it asks nothing by itself, so knobs turned since are shown only after "Look again" or any other button that reads.
let ref = null;                                          // { at, sound, when }: the reference, a recipe made of what `at` was playing then
let tried = null;                                        // { sound }: what was playing there when the player last went back to the reference
let refSeen = null;                                      // { world, vibe, knobs, when }: what ref.at was playing when this page last read it, or was told it took
let refLose = null;                                      // the knobs the player was told "Back to what I was trying" would lose: pressed again over those, it goes on
const timeNow = () => new Date().toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" });
function tellRef(text, bad = false) { $("ref-said").textContent = bad ? "" : text; $("ref-wrong").textContent = bad ? text : ""; }
function dropRef() { ref = tried = refSeen = refLose = null; $("ref-changes").replaceChildren(); }
function sawSound(at, world, knobs, vibe) { if (ref && ref.at === at) { refSeen = { world, vibe, knobs: [...knobs], when: timeNow() }; if (!sameSound(knobs, refLose)) refLose = null; } }
async function sawPlaying(at, it) { if (ref && ref.at === at) { const r = await soundOf(it); sawSound(at, r.world.id, r.knobs, r.world.name); } }
async function drawRef() {
  if (ref && (ref.at.gone || (ref.at !== here && ref.at !== fm1))) {          // its Zoomies went: switched off, unplugged, reset, or another one connected
    dropRef();
    tellRef("Your reference went with the Zoomies it was kept on. Nothing else changed.");
  }
  const at = place(), mine = !!ref && ref.at === at, r = ref, seen = refSeen;
  $("ref-keep").textContent = ref ? "Replace my reference with this sound" : "Keep this sound as my reference";
  for (const [id, on] of [["ref-go", mine], ["ref-return", mine && !!tried], ["ref-look", mine], ["ref-drop", !!ref]]) { $(id).hidden = !ref; $(id).disabled = busy || !on; }
  $("ref-return").hidden = !tried;
  if (!r) { $("ref-state").textContent = at && at.soundOnly === false ? `The Zoomies ${spot()} is an older one that can't change only its sound, so there's no coming back to a reference on it. Update it first.` : ""; $("ref-changes").replaceChildren(); return; }
  const whose = r.at === here ? "in this browser" : "on your FM-1", what = `Your reference: the sound ${r.sound.name} had in ${r.sound.world.name}, kept at ${r.when} ${whose}.`;
  let list = [], state;
  if (!mine) state = `${what} It belongs to the Zoomies ${whose} and isn't offered ${spot()}. Choose "${r.at === here ? "Zoomies on this page" : "An FM-1 over USB"}" under "Working with" to use it.`;
  else if (!seen) state = `${what} This page hasn't looked at what's playing since.`;
  else if (seen.world !== r.sound.world.id) state = `${what} When this page last looked (${seen.when}), what's playing ${spot()} was in ${seen.vibe}. A sound only goes on in the place it was made in, so go back to ${r.sound.world.name} to use it. It's still kept.`;
  else {
    list = await differ(r.sound.knobs, seen.knobs);
    state = `${what} When this page last looked (${seen.when}), what's playing ${list.length ? `differed from it in ${list.length === 1 ? "one knob" : `${list.length} knobs`}, reference first:` : "had that very sound."}`
      + `${list.length ? "" : " Knobs turned on Zoomies since then show up when you look again."}`;
  }
  if (ref !== r || refSeen !== seen) return;             // (it moved on while the names were fetched: the next drawing says it)
  $("ref-state").textContent = state + (tried && mine ? " The sound you were trying when you last went back is kept too." : "");
  $("ref-changes").replaceChildren(...list.map((c) => { const li = document.createElement("li"); li.textContent = `${c.knob} ${c.from}, now ${c.to}`; return li; }));
}
$("ref-keep").addEventListener("click", async () => {
  await job("Reading what's playing…", async () => {
    tell("");
    const at = place();
    if (!await at.canSound()) { tellRef(`The Zoomies ${spot()} is an older one that can't change only its sound, so there would be no coming back to a reference. Nothing was kept. "Save this sound" still works.`, true); return; }
    const had = ref, sound = await soundOf(await at.playing());
    ref = { at, sound, when: timeNow() };
    tried = refLose = null;
    sawSound(at, sound.world.id, sound.knobs, sound.world.name);
    tellRef(`${had ? "Your reference is now" : "Kept as your reference:"} the sound ${sound.name} has in ${sound.world.name}${had ? ". The one before is forgotten" : ""}. Nothing changed ${spot()}, and nothing was saved: it lasts while this page stays open and connected.`);
  });
  if (ref && !$("ref-go").disabled) $("ref-go").focus();
});
$("ref-look").addEventListener("click", () => job("Looking at what's playing…", async () => {
  tell("");
  await sawPlaying(ref.at, await ref.at.playing());
  tellRef("Looked. Nothing changed.");
}));
$("ref-drop").addEventListener("click", () => { dropRef(); tellRef("Your reference is forgotten. Nothing changed on Zoomies."); show(); $("ref-keep").focus(); });
/** go to `to` (the reference, or what was being tried) on ref.at: only the sound, without HOME's memory. back: to what was being tried */
async function swap(back) {
  const at = ref.at, to = back ? tried.sound : ref.sound, name = back ? "the sound you were trying" : "your reference";
  tell("");
  const it = await at.playing(), o = await putOn(it, to, { keep: false }), cur = await soundOf(it);
  sawSound(at, cur.world.id, cur.knobs, cur.world.name);
  if (!o.ok) { tellRef(`${o.why} Nothing changed.`, true); return; }
  if (o.same) { tellRef(`What's playing has ${name === "your reference" ? "your reference's sound" : "that sound"} already. Nothing changed.`); return; }
  if (back && !sameSound(cur.knobs, ref.sound.knobs) && !sameSound(cur.knobs, refLose)) {       // a knob was turned on the reference: going on would lose that, and nothing kept it
    refLose = cur.knobs;
    const n = (await differ(ref.sound.knobs, cur.knobs)).length;
    tellRef(`The sound was changed after you went back to your reference (${n === 1 ? "one knob" : `${n} knobs`}), and going on would lose that. Nothing changed. Keep it as your reference first, or press "Back to what I was trying" again to let it go.`, true);
    return;
  }
  const went = await sendSound(at, o, to);
  if (went === "no" || went === "asis") {
    await sawPlaying(at, await at.playing()).catch(() => { refSeen = null; });
    tellRef(went === "no" ? `The sound ${spot()} changed just as this was sent, or it is in another place now, so Zoomies didn't take it. Nothing changed. Look at the list and press again.`
      : `No answer came, so this page looked: the sound ${spot()} is as it was. Nothing changed. Press again to send it.`, true);
    return;
  }
  if (!back) tried = sameSound(cur.knobs, ref.sound.knobs) ? tried : { sound: cur };
  sawSound(at, to.world.id, to.knobs, to.world.name);
  const n = o.changes.length;
  tellRef(`${back ? "Back to the sound you were trying" : "Back to your reference"} ${spot()}: ${n === 1 ? "one knob" : `${n} knobs`} changed, and the tune went on as it was.${went === "on" ? "" : " (No answer came, so this page looked, and it's on.)"}`
    + `${back ? "" : " The sound you left is kept, so you can go back to it."} HOME's memory is as it was.`);
}
$("ref-go").addEventListener("click", async () => { await job("Going back to your reference…", () => swap(false)); if (tried && !$("ref-return").disabled) $("ref-return").focus(); });
$("ref-return").addEventListener("click", async () => { await job("Going back to what you were trying…", () => swap(true)); });

// the shelf: ours, in the site itself. A list of files and what each says about itself; nothing is fetched from anywhere else (site/sounds/README.md)
fetch("../sounds/shelf.json").then((r) => (r.ok ? r.json() : [])).then((shelf) => {
  $("recipe-shelf").replaceChildren(...readShelf(shelf).flatMap((s) => {
    const b = document.createElement("button");
    b.type = "button";
    b.textContent = `${s.name} (${s.world}${s.teaches ? ", shows one thing" : ""})`;
    b.dataset.sound = s.file;
    b.addEventListener("click", () => chooseSound(b.textContent, async () => {
      const r = await fetch(`../sounds/${s.file}`);
      if (!r.ok) throw new Error("the sound didn't load. Check your connection and try again.");
      return new Uint8Array(await r.arrayBuffer());
    }, b, s));
    return [b, " "];
  }));
  $("recipe-ours").hidden = !$("recipe-shelf").childElementCount;
  show();
}).catch(() => {});

// ------------------------------------------------------------------------------------------------- from a computer ---
async function choose(name, get) {
  await job(`Opening ${name}…`, async () => {
    const it = await look(await get());
    if (!it.ok) { sorry(`${name} was not opened. ${it.why}`); return; }
    card = it;
    document.querySelector('input[name="to"][value="play"]').checked = true;
    tell("");
  });
  if (card && !$("card").hidden && (place() || !asked)) toCard();
}
function toCard() { $("card").scrollIntoView({ block: "center" }); $("card").focus({ preventScroll: true }); }
$("file").addEventListener("change", () => {
  const f = $("file").files[0];
  $("file").value = "";                                  // (the same one can be chosen again)
  if (!f) return;                                        // the picker was closed: nothing was asked for
  card = null;
  opener = $("file");
  // (nothing longer than a creation can be is read: that is enough to say so)
  choose(f.name, async () => new Uint8Array(await f.slice(0, 4096).arrayBuffer()));
});
function tryOurs(slug) {
  const b = document.querySelector(`#ours button[data-try="${CSS.escape(slug)}"]`);
  if (!b) return Promise.resolve();
  card = null;
  opener = b;
  return choose(b.textContent, async () => {
    const r = await fetch(`../examples/${slug}.zoomies`);
    if (!r.ok) throw new Error("the example didn't load. Check your connection and try again.");
    return new Uint8Array(await r.arrayBuffer());
  });
}
for (const b of document.querySelectorAll("#ours button")) b.addEventListener("click", () => tryOurs(b.dataset.try));

function drawCard() {
  $("card").hidden = !card;
  if (!card) return;
  const at = place(), usb = picked("where") === "fm1", box = picked("to") === "box", chosen = $("box").value !== "", k = +$("box").value;
  const it = seen && chosen && seen[k], no = at ? at.cannot(card) : "";
  $("card-name").textContent = card.name;
  $("card-what").textContent = inWords(card);
  $("card-how").textContent = howItGoes(card);
  $("to-legend").textContent = usb ? "On your FM-1" : "In this browser";
  $("box-pick").hidden = !box || !seen;
  $("first").hidden = box || !at;
  $("first").disabled = busy;
  $("do").textContent = !box ? "Play it now" : !seen || !chosen ? "Put it in a box" : it ? `Replace what's in box ${k + 1}` : `Put it in box ${k + 1}`;
  $("do").disabled = busy || !at || !!no || (box && (!seen || !chosen));
  $("card-warn").textContent = !at ? (usb ? "Connect your FM-1 first." : "Switch Zoomies on first, up at the top. Nothing changes until you choose here.")
    : no ? `${no} Nothing was sent. Update it first, or play this in the browser: choose "Zoomies on this page" above.`
    : box && !seen ? "Looking in the boxes comes first."
    : box && !chosen ? "All sixteen boxes are full. Choose the one to replace, or cancel and save what's in them first."
    : !box ? "This replaces what's playing now. If you'd miss that, save it first. Holding HOME gets it back too, but only until your next big change."
    : it ? `${it.ok ? it.name : "Something this page can't read"} is in box ${k + 1}, and this replaces it. Hold HOME straight afterwards if you want the old one back.`
    : "What's playing now won't change.";
}
function fillBoxes() {
  const was = $("box").value;
  $("box").replaceChildren(...seen.map((it, k) => {
    const o = new Option(`${k + 1}: ${it ? it.name : "empty"}`, k);
    o.disabled = !!(it && it.odd);                       // (the instrument wouldn't take it either)
    return o;
  }));
  const free = freeBox(seen);
  if (free < 0) $("box").prepend(new Option("Choose a box", ""));
  $("box").value = was && !seen[+was] ? was : free < 0 ? "" : String(free);
}
for (const r of document.querySelectorAll('input[name="to"]')) r.addEventListener("change", async () => {
  if (picked("to") === "box" && place()) await job("Looking in the boxes…", async () => { await lookInBoxes(); tell(""); });
  show();
});
$("box").addEventListener("change", show);
$("never").addEventListener("click", () => { done(); tell("Cancelled. Nothing changed."); show(); (opener || $("file")).focus(); });
$("do").addEventListener("click", async () => {
  const it = card, at = place(), k = +$("box").value;
  if (picked("to") === "play") {
    await job(`Sending ${it.name}…`, async () => { await at.play(it); done(); if (recipe) await aim(at).catch(() => { onto = null; }); tell(`${it.name} is playing ${spot()}. Hold HOME if you want the last one back.`); });
  } else {
    await job(`Putting ${it.name} in box ${k + 1}…`, async () => {
      const before = saves;
      try {
        await at.pack(k, it, seen[k]);
      } catch (e) {
        if (e.code === "changed") await lookInBoxes().catch(() => {});
        if (e.code === "unsure") unsee();
        throw e;
      }
      const kept = at !== here || await saved(before);
      done();
      await lookInBoxes().catch(() => {});             // (it is in there, whether or not the list can be had again)
      if (kept) tell(`${it.name} is in box ${k + 1} ${spot()}.`);
      else sorry(`${it.name} is in box ${k + 1}, but this browser couldn't save it. It'll be gone when you close the page, so save it to your computer now.`);
    });
  }
});
function done() { card = null; forget(); $("waiting").hidden = true; }
// the browser's half of keeping: the instrument has it, and a moment later its page has put it in the browser, or couldn't
async function saved(before) {
  for (let t = 0; saves === before && t < 30; t++) await new Promise((r) => setTimeout(r, 100));
  return saves !== before && keeps;
}

// ------------------------------------------------------------------------------------------------------- an FM-1 ---
for (const r of document.querySelectorAll('input[name="where"]')) r.addEventListener("change", () => {
  unsee();
  tell("");
  if (recipe) { onto = null; job("Looking at what's playing…", async () => { tell(""); await aim(); }); }
  if (picked("where") === "fm1" && !navigator.requestMIDIAccess) {
    $("plug-why").textContent = "This browser can't talk to an FM-1. Chrome and Edge on a computer can. You can still save and open files for the Zoomies on this page.";
    $("connect").hidden = true;
  }
  show();
});
$("connect").addEventListener("click", () => job("Looking for your FM-1…", async () => {
  let access;
  try {
    access = await navigator.requestMIDIAccess({ sysex: true });
  } catch (e) {
    if (!["NotAllowedError", "SecurityError", "AbortError"].includes(e.name)) {
      sorry("The browser couldn't start MIDI, so it can't see your FM-1. Close anything else that uses MIDI and press Connect again. If that doesn't help, restart the browser.");
      return;
    }
    sorry("The browser didn't give this page permission to use MIDI, so it can't see your FM-1. You can allow it in the site settings, next to the address, then press Connect again.");
    return;
  }
  const found = await findCompanions(access);
  const ok = found.filter((f) => !notOurs(f.hello));
  if (!ok.length) {
    sorry(found.length ? notOurs(found[0].hello)
      : "No FM-1 answered. Check that your cable carries data as well as power, close anything else that's using the FM-1, such as a DAW or the session recorder, and press Connect again.");
    return;
  }
  if (ok.length > 1) { sorry("There's more than one FM-1 here. Leave one plugged in, so nothing goes to the wrong one."); return; }
  if (fm1) fm1.close();
  const mine = fm1 = new Zoomies(ok[0].input, ok[0].output, "your FM-1");
  unsee();                                               // (it may be another one than before)
  access.addEventListener("statechange", () => {
    if (fm1 !== mine || !mine.gone || busy) return;
    mine.close();
    fm1 = null;
    if (picked("where") === "fm1") { unsee(); sorry("Your FM-1 was unplugged. Plug it in and press Connect again."); }
    show();
  });
  await mine.meet(ok[0].hello);
  if (mine.gone) { sorry("Your FM-1 was unplugged. Plug it in and press Connect again."); return; }
  last = running(mine.version);
  if (recipe) await aim();
  tell(`Connected. Your FM-1 says it's running ${last}.`);
}));

// a link with a creation in it: shown, like a file that was chosen, and nothing more. Dealt with, it leaves the address, or loading the page
// again would bring it back
async function fromLink() {
  if (busy) { missed = true; return; }
  card = null;
  opener = $("file");
  $("waiting").hidden = true;
  await job("Opening the link…", async () => {
    const it = await lookInLink(location.hash);
    tell("");
    if (it.ok) {
      card = it;
      document.querySelector('input[name="to"][value="play"]').checked = true;
    } else if (here) {
      sorry(`This link didn't open. ${it.why}`);
    } else {                                             // (the top of the page is where they are)
      notThis(it);
    }
  });
  if (card && here) toCard();
}
function notThis(it) { ready(`This link didn't open. ${it.why} Nothing changed, and Zoomies plays as it always does.`); }
// the one that came while something else was going on: shown now, and what that had to say stays where it is
async function fromMissed() {
  const it = await lookInLink(location.hash);
  if (busy) { missed = true; return; }
  if (!it.ok) { notThis(it); return; }
  card = it;
  opener = $("file");
  document.querySelector('input[name="to"][value="play"]').checked = true;
  show();
  sayReady();
}
function forget() { if (!missed && inLink(location.hash)) history.replaceState(null, "", location.pathname + location.search); }
function ready(text) { $("waiting").textContent = text; $("waiting").hidden = false; }
addEventListener("hashchange", () => { if (inLink(location.hash)) fromLink().then(sayReady); });

views(bridge);                                           // the panel, or the big controls: two views of the one in the frame
const asked = inLink(location.hash) || new URLSearchParams(location.search).get("try");
start();
show();
looker().catch(() => sorry("Part of this page didn't load, so it can't open creations. Try reloading."));
function sayReady() {
  if (card && !here) ready(`${card.name} is ready. Switch Zoomies on, and you'll get to choose before it replaces anything.`);
}
if (asked) (asked === true ? fromLink() : tryOurs(asked)).then(sayReady);
