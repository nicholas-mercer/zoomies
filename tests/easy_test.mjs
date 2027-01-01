// SPDX-License-Identifier: GPL-3.0-only
// The Play page's big controls (site/js/easy.js, docs/contracts/browser.md), pressed in a throwaway, muted Chrome. What it holds them to: there is one instrument
// and changing the view makes no other; what the view shows is what the instrument says, whoever pressed; a press that can't be let go of where it was made is
// let go of; and it plays the Zoomies on the page and never an FM-1 (one made up in the page, tests/fake_fm1.mjs: no MIDI port of this computer is opened).
// Touch here is Chrome's own made-up touch, which is not a finger on a phone.
//   ./build.sh --web && python3 site/build.py && node tests/easy_test.mjs        (Node 22 and Chrome; CHROME=/path/to/it)
import { existsSync, readFileSync } from "node:fs";
import { serve, chrome, pause } from "../tools/measure_site.mjs";
import { FAKE } from "./fake_fm1.mjs";

const root = new URL("..", import.meta.url).pathname;
const where = process.env.CHROME || ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/usr/bin/google-chrome"].find(existsSync);
if (!where) {
  if (process.env.CI) { console.log("the big controls: no Chrome to press them in"); process.exit(1); }
  console.log("the big controls: NOT TESTED, there is no Chrome here (CHROME=/path/to/it)");
  process.exit(0);
}
process.env.CHROME = where;
let fails = 0;
const check = (what, ok, got = "") => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}${ok || got === "" ? "" : `: ${JSON.stringify(got)}`}`); fails += !ok; };

// in the instrument's frame: how many times sound was made, and everything the page around it sent in
const COUNT = `if (self !== top && self.AudioContext && !self.made) {
  self.made = { ac: 0, posts: [], last: null };
  const A = self.AudioContext, N = self.AudioWorkletNode;
  self.AudioContext = class extends A { constructor(...a) { super(...a); made.ac++; made.last = this; } };
  self.AudioWorkletNode = class extends N { constructor(...a) { super(...a); const p = this.port, post = p.postMessage.bind(p);
    p.postMessage = (m, ...r) => { if (m && ["app", "keys", "buttons", "enc"].includes(m.type)) made.posts.push(JSON.parse(JSON.stringify(m))); return post(m, ...r); }; } };
}`;
// on the page: how often the instrument said how it is, and every message to the FM-1
const EARS = `window.heard = 0; addEventListener("zoomies-now", (e) => { if (e.detail && e.detail.now !== undefined) heard++; });
{ const real = navigator.requestMIDIAccess; navigator.requestMIDIAccess = async () => { const a = await real(); for (const o of a.outputs.values()) { const s = o.send; o.send = (d) => { fm.sent = (fm.sent || 0) + 1; return s(d); }; } return a; }; }`;

const server = await serve(`${root}app/build/site`), base = `http://127.0.0.1:${server.address().port}`, c = await chrome();
const WARM = readFileSync(`${root}site/examples/warm.zoomies`);
let open = null;
async function page(at = "", { before = "", everywhere = "", tab = {} } = {}) {
  if (open) await open.close();
  const t = open = await c.tab(tab);
  await t.cdp("Emulation.setFocusEmulationEnabled", { enabled: true });
  await t.cdp("Page.addScriptToEvaluateOnNewDocument", { source: `if (self === top) { ${FAKE} ${EARS} ${before} }` });
  await t.cdp("Page.addScriptToEvaluateOnNewDocument", { source: COUNT + everywhere });
  t.bad = [];
  t.on((m) => { if (m.method === "Runtime.exceptionThrown") t.bad.push(m.params.exceptionDetails.exception?.description || m.params.exceptionDetails.text); });
  await t.cdp("Page.navigate", { url: `${base}/play/${at}` });
  t.until = async (what, ms = 8000) => { for (const end = Date.now() + ms; Date.now() < end; await pause(25)) if (await t.run(`!!(${what})`).catch(() => false)) return true; return false; };
  t.text = (id) => t.run(`document.getElementById("${id}").textContent.trim()`);
  t.press = (sel) => t.run(`document.querySelector(${JSON.stringify(sel)}).click()`);
  t.seen = (sel) => t.run(`(document.querySelector(${JSON.stringify(sel)})?.getClientRects().length || 0) > 0`);
  t.inside = (js) => t.run(`((d, w) => { ${js} })(document.querySelector("#frame iframe").contentDocument, document.querySelector("#frame iframe").contentWindow)`);
  t.ptr = (sel, type, id = 1) => t.run(`document.querySelector(${JSON.stringify(sel)}).dispatchEvent(new PointerEvent("${type}", { pointerId: ${id}, button: 0, bubbles: true, pointerType: "touch" })); 0`);
  t.kbd = (sel, type, o) => t.run(`document.querySelector(${JSON.stringify(sel)}).dispatchEvent(new KeyboardEvent("${type}", Object.assign({ bubbles: true, cancelable: true }, ${JSON.stringify(o)}))); 0`);
  t.down = (sel, yes = true, ms = 2000) => t.until(`(document.querySelector(${JSON.stringify(sel)}).getAttribute("aria-pressed") === "true") === ${yes}`, ms);
  t.says = (id, re, ms = 4000) => t.until(`${re}.test(document.getElementById("${id}").textContent)`, ms);
  t.live = () => t.until(`!document.getElementById("easy-live").hidden && /Playing|Napping/.test(document.getElementById("easy-state-text").textContent)`);
  // (Switch on is off until the instrument's frame has loaded: on a slow computer that is after the page has)
  t.start = async () => { await t.until(`!document.getElementById("easy-on").disabled && document.getElementById("easy-on").getClientRects().length`); await t.press("#easy-on"); };
  t.usb = async () => { await t.press('input[value="fm1"]'); await t.press("#connect"); await pause(50); await t.until(`!document.getElementById("connect").disabled && !document.getElementById("file").disabled`, 12000); };
  await t.until(`document.getElementById("where") && document.readyState === "complete" && document.querySelector("#frame iframe")?.contentDocument?.getElementById("go")`);
  return t;
}
const key = (n) => `#easy-keys button:nth-child(${n})`;
const ids = `(() => { const all = [...document.querySelectorAll("[id]")].map((e) => e.id); return all.filter((x, i) => all.indexOf(x) !== i); })()`;
const easy = `document.getElementById("bench").dataset.view === "easy"`;

try {
  console.log("the big controls:");
  // ---- the page as everybody gets it: nothing has changed until it is asked for
  let t = await page();
  check("the page opens on the FM-1's panel, as it always has", !await t.run(easy) && !await t.seen("#easy") && await t.seen("#frame iframe") && await t.run(`document.getElementById("view-panel").getAttribute("aria-pressed") === "true"`));
  check("no id is on the page twice", (await t.run(ids)).length === 0, await t.run(ids));
  await t.inside(`d.getElementById("go").click()`);
  await t.until(`!document.getElementById("off").disabled`);
  await pause(600);
  check("on the panel, nothing is asked of the instrument that wasn't before", await t.inside(`return w.made.posts.filter((m) => m.type === "app").length`) === 0 && await t.run(`heard`) === 0, await t.inside(`return w.made.posts`));
  await t.run(`document.querySelector("#frame iframe").mark = 1; document.querySelector("#frame iframe").contentWindow.mark = 1; 0`);
  // ---- the other view of the same one
  await t.press("#view-easy");
  check("asked for: the big controls say how the instrument is", await t.live() && /Playing in BIG ROOM, SMALL CAT\./.test(await t.text("easy-state-text")), await t.text("easy-state-text"));
  check("it is the same instrument: the same frame, not loaded again, and sound was made once", await t.run(`document.querySelectorAll("iframe").length === 1 && document.querySelector("#frame iframe").mark === 1 && document.querySelector("#frame iframe").contentWindow.mark === 1`)
    && await t.inside(`return w.made.ac`) === 1 && await t.run(`!document.getElementById("off").disabled`));
  check("the panel is out of the way, and the address says which view this is", !await t.seen("#frame iframe") && await t.seen("#easy-keys") && /[?&]view=easy/.test(await t.run(`location.search`)));
  check("it says whose instrument this is", /Zoomies on this page/.test(await t.run(`document.getElementById("easy").innerText`)) && /never reach an FM-1/.test(await t.run(`document.getElementById("easy").innerText`)), "");
  check("the pets are on it: the instrument's own screen, drawn again", await t.until(`(() => { const x = document.getElementById("easy-screen").getContext("2d").getImageData(0, 0, 240, 240).data; let n = 0; for (let i = 0; i < x.length; i += 4) n += x[i] + x[i + 1] + x[i + 2] > 60; return n > 500; })()`));
  check("the four sliders are the room's knobs, with the instrument's numbers", await t.run(`[...document.querySelectorAll("#easy-knobs label")].map((l) => l.textContent).join() === "BRIGHT,FUZZY,BOUNCY,DREAMY" && [...document.querySelectorAll("#easy-knobs output")].every((o) => /^\\d+$/.test(o.textContent))`));
  check("the beat is shown, from the instrument's own count", await t.until(`document.querySelector("#easy-beat .now")`) && await t.until(`document.querySelector("#easy-beat :nth-child(1).now")`, 4000) && await t.until(`document.querySelector("#easy-beat :nth-child(3).now")`, 4000));

  // ---- notes: pressed, held, let go; two at once; and what the panel presses shows here too
  await t.ptr(key(5), "pointerdown");
  check("a key pressed: the instrument says it is down", await t.down(key(5)));
  await pause(200); await t.ptr(key(5), "pointerup");
  check("let go: it is up, and the note goes round as yours", await t.down(key(5), false) && await t.says("easy-yours", /1 note of yours is going round/), await t.text("easy-yours"));
  await t.ptr(key(3), "pointerdown", 11); await t.ptr(key(8), "pointerdown", 12);
  check("two fingers are two keys", await t.down(key(3)) && await t.down(key(8)));
  await pause(120); await t.ptr(key(3), "pointercancel", 11);
  check("one finger the browser took away lets go of its key only", await t.down(key(3), false) && await t.down(key(8)));
  await t.inside(`d.getElementById("controls").dispatchEvent(new KeyboardEvent("keydown", { code: "KeyQ", bubbles: true, cancelable: true }))`);
  check("a key pressed on the panel shows here, beside the one held here", await t.down(key(1)) && await t.down(key(8)));
  await t.ptr(key(8), "pointerup", 12);
  check("letting go here doesn't let go of the panel's", await t.down(key(8), false) && await t.run(`document.querySelector(${JSON.stringify(key(1))}).getAttribute("aria-pressed") === "true"`));
  await t.inside(`w.dispatchEvent(new KeyboardEvent("keyup", { code: "KeyQ" }))`);
  check("and the panel's comes up when the panel lets go", await t.down(key(1), false));
  // the keyboard
  await t.run(`document.querySelector(${JSON.stringify(key(2))}).focus(); 0`);
  await t.kbd(key(2), "keydown", { key: " ", code: "Space" });
  check("Space on a key holds it", await t.down(key(2)));
  const posts = () => t.inside(`return w.made.posts.filter((m) => m.type === "app" && m.keys !== undefined).length`);
  const before = await posts();
  for (let i = 0; i < 5; i++) await t.kbd(key(2), "keydown", { key: " ", code: "Space", repeat: true });
  await pause(150);
  check("a key held down on the keyboard is one press, however often it repeats", await posts() === before && await t.down(key(2)), [before, await posts()]);
  await t.run(`window.dispatchEvent(new Event("blur")); 0`);
  check("the window loses the keyboard: the key is let go of", await t.down(key(2), false));
  await t.kbd(key(2), "keyup", { key: " ", code: "Space" });
  await t.kbd(key(2), "keydown", { key: "w", code: "KeyW" });
  check("the panel's letters play here too: W is the second key", await t.down(key(2)));
  await pause(100); await t.run(`window.dispatchEvent(new KeyboardEvent("keyup", { key: "w", code: "KeyW" })); 0`);
  check("and it comes up", await t.down(key(2), false));
  await t.run(`document.querySelector(${JSON.stringify(key(9))}).focus(); 0`);
  await t.kbd(key(9), "keydown", { key: "Enter", code: "Enter" });
  const entered = await t.down(key(9));
  await t.run(`document.querySelector("#easy-catch").focus(); 0`);
  check("Enter holds one too, and when the keyboard moves on while it is down it is let go of", entered && await t.down(key(9), false));

  // ---- taking back: HOME held, as the instrument has it
  await pause(300);
  const yours = await t.text("easy-yours");
  await t.ptr("#easy-undo", "pointerdown"); await pause(30); await t.ptr("#easy-undo", "pointerup");
  await pause(900);
  check("the briefest press on Hold to take back changes nothing, and goes nowhere else", !await t.seen("#easy-away") && /going round/.test(await t.text("easy-yours")) && /Playing in BIG ROOM/.test(await t.text("easy-state-text")), [yours, await t.text("easy-yours"), await t.text("easy-state-text")]);
  check("it says what holding would do, in the instrument's words", /removes your \d+ notes?/.test(await t.text("easy-undo-how")), await t.text("easy-undo-how"));
  await t.run(`window.hows = []; new MutationObserver(() => hows.push(document.getElementById("easy-undo-how").textContent)).observe(document.getElementById("easy-undo-how"), { childList: true, characterData: true, subtree: true }); 0`);
  await t.ptr("#easy-undo", "pointerdown");
  check("held: it says to keep holding, and what for", await t.until(`hows.some((h) => /Keep holding: it removes your \\d+ notes?.*\\. Let go now and nothing changes/.test(h))`, 3000), await t.run(`hows`));
  check("and the notes are out when it says so", await t.until(`document.getElementById("easy-yours").textContent.trim() === ""`, 3000), await t.text("easy-yours"));
  await t.ptr("#easy-undo", "pointerup");
  check("let go: still in the room, and the next hold would put them back", await t.says("easy-undo-how", /puts your notes back in/) && !await t.seen("#easy-away"), await t.text("easy-undo-how"));

  // ---- the sound, and the place
  const k0 = +await t.run(`document.querySelector("#easy-knobs output").textContent`);
  await t.run(`(() => { const r = document.getElementById("easy-k0"); r.value = ${k0 + 10}; r.dispatchEvent(new Event("input", { bubbles: true })); })()`);
  check("a slider moved: the knob is turned by clicks, and the number is the instrument's", await t.until(`document.querySelector("#easy-knobs output").textContent === "${k0 + 10}"`) && await t.inside(`return w.made.posts.some((m) => m.type === "enc" && m.n === 5)`)
    && await t.until(`+document.getElementById("easy-k0").value === ${k0 + 10}`), await t.run(`document.querySelector("#easy-knobs output").textContent`));
  await t.press("#easy-next");
  check("leaving a place whose sound was changed: asked first, and still there", await t.says("easy-warn", /leaving drops those changes\. Press again now to go/) && await t.text("easy-vibe-name") === "BIG ROOM, SMALL CAT", await t.text("easy-warn"));
  await t.press("#easy-next");
  check("pressed again: the next place, named by the instrument", await t.until(`document.getElementById("easy-vibe-name").textContent === "BLACK FUR"`) && await t.says("easy-state-text", /Playing in BLACK FUR/) && await t.text("easy-warn") === "", await t.text("easy-vibe-name"));
  check("and the way back is offered", await t.says("easy-undo-how", /back to before the new place/), await t.text("easy-undo-how"));
  await t.press("#easy-catch");
  check("caught: the button and the top line both say so", await t.down("#easy-catch") && await t.says("easy-state-text", /caught/) && /Let it wander/.test(await t.text("easy-catch")), await t.text("easy-state-text"));
  await t.press("#easy-catch");
  check("and let go again", await t.down("#easy-catch", false));

  // ---- a performance
  await t.run(`document.getElementById("easy-perform").open = true; 0`);
  await t.until(`document.querySelectorAll("#easy-faces button").length === 4`);
  const bend = (row, n) => `#easy-bend .lean:nth-child(${row}) .levels button:nth-child(${n})`;
  check("PAWS ON's first face: four things to hold, by the instrument's names", await t.run(`[...document.querySelectorAll("#easy-bend strong")].map((e) => e.textContent).join() === "WOBBLE,SHINE,BLOOM,PUMP"`) && await t.down("#easy-faces button:nth-child(1)"));
  await t.ptr(bend(1, 3), "pointerdown");
  check("one held: the instrument says how far", await t.down(bend(1, 3)));
  await t.ptr(bend(1, 3), "pointerup");
  check("let go: it glides home, and the room is the page again", await t.down(bend(1, 3), false) && !await t.seen("#easy-away") && await t.text("easy-yours") === "", await t.text("easy-yours"));
  await t.press("#easy-faces button:nth-child(2)");
  check("the face in time with the music, with CHOP and SNAG", await t.down("#easy-faces button:nth-child(2)", true, 4000) && await t.until(`[...document.querySelectorAll("#easy-bend strong")].map((e) => e.textContent).join() === "PULSE,SWELL,CHOP,SNAG"`));
  // held, and the view changes under the finger
  await t.ptr(bend(3, 2), "pointerdown"); await t.ptr(key(6), "pointerdown", 21);
  await t.down(bend(3, 2));
  const said = await t.run(`heard`);
  await t.press("#view-panel");
  await pause(700);
  check("back to the panel with things held: everything is let go of", await t.inside(`const p = w.made.posts.filter((m) => m.type === "app" && m.keys !== undefined); return p[p.length - 1].keys === 0 && p[p.length - 1].btn === 0`));
  const quiet = await t.run(`heard`); await pause(500);
  check("and nobody is asking how it is any more", await t.run(`heard`) === quiet && await t.inside(`const p = w.made.posts.filter((m) => m.watch !== undefined); return p[p.length - 1].watch === false`), [said, quiet, await t.run(`heard`)]);
  check("the panel is as it was: the same frame, showing", await t.seen("#frame iframe") && !await t.seen("#easy") && await t.run(`document.querySelector("#frame iframe").contentWindow.mark === 1 && !/view=/.test(location.search)`));
  await t.ptr(bend(3, 2), "pointerup"); await t.ptr(key(6), "pointerup", 21);
  await t.press("#view-easy");
  check("and here again: nothing is down, nothing is bent, the face is the one it was, and no other note was played", await t.live() && await t.down(bend(3, 2), false) && await t.down(key(6), false) && await t.down("#easy-faces button:nth-child(2)")
    && !await t.seen("#easy-away") && /^(1 note of yours is going round.*)?$/.test(await t.text("easy-yours")), await t.text("easy-yours"));

  // the band: room, and a finish
  await t.press("#easy-faces button:nth-child(3)");
  check("THE BAND: asking, not holding", await t.down("#easy-faces button:nth-child(3)", true, 4000) && await t.seen("#easy-band") && !await t.seen("#easy-bend") && await t.says("easy-band-state", /Everybody plays/), await t.text("easy-band-state"));
  await t.press("#easy-room-keys button:nth-child(2)");
  check("Room 2: on, it says who waits, and nothing is held for it", await t.says("easy-band-state", /Room 2 is on: .+ waits?\. The tune plays on/) && await t.down("#easy-room-keys button:nth-child(2)") && await t.says("easy-state-text", /Room 2 is on/), await t.text("easy-band-state"));
  await t.press("#view-panel"); await pause(400); await t.press("#view-easy");
  check("the room stays through a change of view, and the view says so when it is back", await t.live() && await t.says("easy-band-state", /Room 2 is on/) && await t.down("#easy-room-keys button:nth-child(2)"), await t.text("easy-band-state"));
  await t.press("#easy-room-back");
  check("Everybody back: on the bar line, and it says in how many beats", await t.says("easy-band-state", /coming back on the bar line in \d beats?|Everybody plays/), await t.text("easy-band-state"));
  await t.says("easy-band-state", /Everybody plays/, 6000);
  const one = () => t.until(`document.querySelector("#easy-beat :nth-child(1).now")`, 5000);          // (a finish asked for on the first beat has three to go)
  await one();
  await t.press("#easy-finish");
  check("a finish: on the bar line, in so many beats, and Play has become Stop now", await t.says("easy-band-state", /Finishing on the bar line in \d beats?\. Never mind calls it off/) && await t.text("easy-play") === "Stop now" && await t.down("#easy-finish"), await t.text("easy-band-state"));
  await t.press("#easy-never");
  check("never mind: they play on", await t.says("easy-band-state", /Everybody plays/) && await t.until(`document.getElementById("easy-play").textContent === "Pause"`), await t.text("easy-band-state"));
  await one();
  await t.press("#easy-finish"); await t.says("easy-band-state", /Finishing/);
  await t.press("#easy-stop");
  check("Stop now stops at once", await t.says("easy-state-text", /Napping in BLACK FUR/) && await t.text("easy-play") === "Play" && !await t.run(`document.querySelector("#easy-beat .now")`), await t.text("easy-state-text"));
  await t.press("#easy-play");
  check("Play: they play again", await t.says("easy-state-text", /Playing in BLACK FUR/), await t.text("easy-state-text"));

  // your rhythm: the fourth face, up for as long as this page holds it
  const keysDown = () => t.inside(`const p = w.made.posts.filter((m) => m.type === "app" && m.keys !== undefined); return p[p.length - 1].keys`);
  const tapOn = async (sel = "#easy-tap", n = 3) => { for (let i = 0; i < n; i++) { await t.ptr(sel, "pointerdown", 31); await pause(90); await t.ptr(sel, "pointerup", 31); await pause(150); } };
  const mine = await t.text("easy-yours");
  await t.press("#easy-faces button:nth-child(4)");
  check("YOUR GROOVE: the face is up and stays up, it is your turn, and it says what to do", await t.down("#easy-faces button:nth-child(4)", true, 5000) && await t.seen("#easy-groove") && !await t.seen("#easy-band") && !await t.seen("#easy-bend")
    && await t.says("easy-groove-state", /Your turn\. Tap three times or more, then stop/) && await keysDown() !== 0 && !await t.seen("#easy-away"), await t.text("easy-groove-state"));
  await tapOn();
  check("three taps on the one button, and a rest: whoever has the tune plays it, and it says for how long", await t.says("easy-groove-state", /^\S.* is playing your rhythm\. \d bars? left/, 9000), await t.text("easy-groove-state"));
  await tapOn(key(6), 1);
  check("a note key over the answer is a tap too: your turn again, and it is nobody's note going round", await t.says("easy-groove-state", /Your turn/, 3000) && await t.text("easy-yours") === mine, [await t.text("easy-groove-state"), await t.text("easy-yours")]);
  await tapOn();
  await t.says("easy-groove-state", /is playing your rhythm/, 9000);
  await t.press("#easy-play");
  check("paused while it answers: nothing of it is left, and it says a tap wakes them", await t.says("easy-groove-state", /napping\. A tap wakes them/, 3000), await t.text("easy-groove-state"));
  await t.press("#easy-play");
  check("Play: your turn, and the old rhythm is not answered", await t.says("easy-groove-state", /Your turn/, 3000) && (await pause(5000), /Your turn/.test(await t.text("easy-groove-state"))), await t.text("easy-groove-state"));
  await t.press("#easy-groove-leave");
  check("Leave: nothing is held, it says it is off, and the keys are notes again", await t.says("easy-groove-state", /It's off, and the keys are notes/, 3000) && await keysDown() === 0 && await t.down("#easy-faces button:nth-child(4)", false)
    && await t.run(`document.querySelector(${JSON.stringify(key(6))}).getAttribute("aria-disabled") !== "true" && document.getElementById("easy-tap").getAttribute("aria-disabled") === "true"`), [await t.text("easy-groove-state"), await keysDown()]);
  await tapOn(key(6), 1);
  check("and a note key now is a note of yours, going round", await t.until(`/of yours/.test(document.getElementById("easy-yours").textContent)`, 3000), await t.text("easy-yours"));
  await t.press("#easy-faces button:nth-child(4)");
  await t.says("easy-groove-state", /Your turn/, 5000);
  await tapOn();
  await t.says("easy-groove-state", /is playing your rhythm/, 9000);
  await t.press("#view-panel"); await pause(500); await t.press("#view-easy");
  check("a change of view while it answers lets go of the face: it is off when the view is back, and no answer goes on", await t.live() && await t.says("easy-groove-state", /It's off/, 3000) && await keysDown() === 0, [await t.text("easy-groove-state"), await keysDown()]);
  await t.press("#easy-faces button:nth-child(4)");
  await t.says("easy-groove-state", /Your turn/, 5000);
  await t.press("#easy-faces button:nth-child(1)");
  check("another face is leaving too: the four to hold are back, and nothing is held", await t.down("#easy-faces button:nth-child(1)", true, 5000) && await t.seen("#easy-bend") && !await t.seen("#easy-groove") && await keysDown() === 0, await keysDown());

  // ---- a page of the panel's, opened on the panel: the view says its sliders and keys mean something else there
  await t.inside(`d.getElementById("controls").dispatchEvent(new KeyboardEvent("keydown", { code: "Escape", bubbles: true, cancelable: true })); setTimeout(() => w.dispatchEvent(new KeyboardEvent("keyup", { code: "Escape" })), 90)`);
  check("HOME tapped on the panel: the view says the instrument is on another page, and rests its sliders", await t.until(`!document.getElementById("easy-away").hidden`, 3000) && /MISCHIEF page/.test(await t.text("easy-away-text")) && await t.run(`document.getElementById("easy-k0").disabled`), await t.text("easy-away-text"));
  await t.press("#easy-back");
  check("Back to the room: the sliders are the room's again", await t.until(`document.getElementById("easy-away").hidden && !document.getElementById("easy-k0").disabled`, 3000));

  // ---- the browser takes the sound away, and gives it back
  await t.inside(`w.made.last.suspend()`);
  check("the sound is stopped by the browser: it says so, and offers to go on", await t.says("easy-state-text", /browser has paused the sound/) && await t.seen("#easy-resume"), await t.text("easy-state-text"));
  await t.press("#easy-resume");
  check("asked to go on: it plays", await t.says("easy-state-text", /Playing in/) && !await t.seen("#easy-audio"), await t.text("easy-state-text"));

  // ---- keeping the sound goes on through a change of view, with the one sound there is
  await t.press("#sound-start");
  check("keeping the sound: started", await t.until(`!document.getElementById("sound-save").hidden && !document.getElementById("sound-save").disabled`) && /^Keeping the sound/.test(await t.text("sound-state")), await t.text("sound-state"));
  await t.press("#view-panel"); await pause(300); await t.press("#view-easy"); await t.live();
  check("and still keeping after the view changed twice, with sound made once", /^Keeping the sound/.test(await t.text("sound-state")) && await t.seen("#sound-save") && await t.inside(`return w.made.ac`) === 1, await t.text("sound-state"));

  // ---- an FM-1 is chosen further down: the big controls still play the page's own, and say so
  await t.run(`fm.sound = true; fm.version = "1.11.0-test"; fm.files[0] = Uint8Array.from([${[...WARM]}]); 0`);
  await t.usb();
  check("an FM-1 is connected: every label below says whose it is, and what is recorded is still the page's", await t.run(`[...document.querySelectorAll(".whose")].every((e) => e.textContent === "on your FM-1") && document.querySelectorAll(".whose").length >= 4`)
    && /Always the Zoomies on this page/.test(await t.run(`document.querySelector("#keep-played .target").textContent`)) && /your FM-1/.test(await t.text("at")), await t.text("at"));
  const sent = await t.run(`fm.sent || 0`), knobs = () => t.run(`[...document.querySelectorAll("#easy-knobs output")].map((o) => o.textContent).join()`), was = await knobs();
  await t.ptr(key(4), "pointerdown");
  const played = await t.down(key(4));
  await pause(150); await t.ptr(key(4), "pointerup"); await t.down(key(4), false);
  await t.run(`(() => { const r = document.getElementById("easy-k1"); r.value = +r.value + 4; r.dispatchEvent(new Event("input", { bubbles: true })); })()`);
  await t.press("#easy-catch"); await t.down("#easy-catch");
  await pause(300);
  check("the big controls play the page's Zoomies meanwhile, and not one message goes to the FM-1", played && await t.run(`(fm.sent || 0) === ${sent} && fm.wrote.length === 0 && fm.notes.length === 0`) && await knobs() !== was, [sent, await t.run(`fm.sent`)]);
  // a sound the FM-1 won't take, asked for from this view of the page
  const now = await knobs();
  await t.press('#recipe-shelf button[data-sound="warm-wood.zoomies-sound"]'); await pause(30); await t.until(`!document.getElementById("recipe-card").hidden && !document.getElementById("connect").disabled`, 12000);
  await t.run(`fm.no = true; 0`);
  await t.press("#recipe-do"); await t.until(`document.getElementById("recipe-wrong").textContent || document.getElementById("recipe-said").textContent`, 12000);
  check("the FM-1 refuses a sound: said so, nothing changed there, and the Zoomies on the page is as it was", /didn't take the sound\. Nothing changed/.test(await t.text("recipe-wrong")) && await t.run(`fm.took === 0`) && await knobs() === now, await t.text("recipe-wrong") + await t.text("recipe-said"));
  await t.run(`fm.no = false; fm.mute = 5; fm.notes.length = 0; document.getElementById("recipe-wrong").textContent = ""; 0`);
  await t.press("#recipe-do"); await t.until(`fm.took === 1`, 12000); await t.run(`fm.mute = null; 0`);
  check("no answer came: the page looks before it says anything, and the Zoomies on the page is as it was", await t.says("recipe-said", /No answer came, so this page looked, and it's on/, 12000) && await t.run(`fm.took === 1`) && await knobs() === now, await t.text("recipe-said") + await t.text("recipe-wrong"));
  check("nothing went wrong in the page on the way", t.bad.length === 0, t.bad);

  // ---- opened by its address; switched on from here; and switched off
  t = await page("?view=easy");
  check("the address opens the big controls, off: one button, and what it does", await t.run(easy) && await t.seen("#easy-on") && !await t.seen("#easy-live") && /Switch it on/.test(await t.text("easy-why")) && await t.text("easy-on") === "Switch on", await t.text("easy-why"));
  check("nothing plays by itself", await t.inside(`return w.made.ac`) === 0);
  await t.start();
  check("Switch on here is the instrument's own: it plays, once", await t.live() && await t.inside(`return w.made.ac`) === 1 && await t.run(`!document.getElementById("off").disabled`), await t.text("easy-why"));
  await t.ptr(key(7), "pointerdown"); await t.down(key(7));
  await t.press("#off");
  check("switched off with a key down: the view is off again and says so", await t.until(`!document.getElementById("easy-off").hidden && document.getElementById("easy-live").hidden`) && await t.text("easy-on") === "Switch on", await t.text("easy-why"));
  await t.ptr(key(7), "pointerup");
  await t.until(`document.querySelector("#frame iframe")?.contentDocument?.getElementById("go") && !document.getElementById("easy-on").disabled`);
  await t.start();
  check("and on again: nothing is down from before", await t.live() && await t.down(key(7), false) && await t.text("easy-yours") === "", await t.text("easy-yours"));
  check("nothing went wrong in the page on the way", t.bad.length === 0, t.bad);

  // ---- it can't start, and an instrument that can't be played from here
  t = await page("?view=easy", { everywhere: `if (self !== top) self.AudioContext = class { constructor() { throw new Error("no sound here"); } };` });
  await t.start();
  check("sound can't start: it says what the instrument says, and that nothing is playing", await t.says("easy-why", /Nothing is playing\.$/) && (await t.text("easy-why")).length > 25 && await t.seen("#easy-on") && !await t.seen("#easy-live"), await t.text("easy-why"));
  t = await page("?view=easy", { before: `addEventListener("zoomies-on", (e) => { e.detail.sound = null; }, true);` });
  await t.start();
  check("an instrument that doesn't say how it is: the view doesn't guess, and sends you to the panel", await t.says("easy-why", /can't be played from the big controls/) && await t.seen("#easy-to-panel") && !await t.seen("#easy-live") && !await t.seen("#easy-on"), await t.text("easy-why"));
  await t.press("#easy-to-panel");
  check("which is there, and on", await t.seen("#frame iframe") && !await t.seen("#easy") && await t.run(`!document.getElementById("off").disabled`));

  // ---- a phone, upright and on its side (Chrome's made-up one): nothing runs off the side, and everything is big enough for a thumb
  for (const [what, width, height] of [["upright", 390, 844], ["on its side", 844, 390]]) {
    t = await page("?view=easy", { tab: { width, height, phone: true } });
    await t.start(); await t.live();
    await t.run(`document.getElementById("easy-perform").open = true; 0`);
    await t.until(`document.querySelectorAll("#easy-faces button").length === 4`);
    check(`a phone ${what}: nothing runs off the side`, await t.run(`document.documentElement.scrollWidth <= innerWidth + 1`), await t.run(`[document.documentElement.scrollWidth, innerWidth]`));
    const small = await t.run(`[...document.querySelectorAll("#easy button, #easy summary, #views button, #easy input[type=range]")].filter((e) => e.getClientRects().length).map((e) => [e.id || e.textContent.trim().slice(0, 20), Math.round(e.getBoundingClientRect().width), Math.round(e.getBoundingClientRect().height)]).filter(([, w, h]) => w < 44 || h < 44)`);
    check(`a phone ${what}: every control is at least 44 by 44`, small.length === 0, small);
    const at = await t.run(`(() => { const e = document.querySelector(${JSON.stringify(key(6))}); e.scrollIntoView({ block: "center", behavior: "instant" }); const r = e.getBoundingClientRect(); return [r.x + r.width / 2, r.y + r.height / 2]; })()`);
    await t.cdp("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x: at[0], y: at[1], id: 1 }] });
    const touched = await t.down(key(6), true, 5000);
    await pause(150);
    await t.cdp("Input.dispatchTouchEvent", { type: what === "upright" ? "touchEnd" : "touchCancel", touchPoints: [] });
    check(`a phone ${what}: a touch holds a key, and ${what === "upright" ? "lifting" : "a touch the browser takes away"} lets go`, touched && await t.down(key(6), false, 5000), [touched, at, await t.run(`[innerWidth, innerHeight, document.elementFromPoint(${at[0]}, ${at[1]})?.outerHTML.slice(0, 80)]`)]);
    check(`a phone ${what}: the page didn't scroll or zoom under the touch, and nothing went wrong`, t.bad.length === 0, t.bad);
  }
} catch (e) { check("the test ran to its end", false, String(e && e.stack || e)); } finally {
  if (open) await open.close().catch(() => 0);
  await c.close(); server.close();
}
console.log(fails ? `${fails} FAILED` : "the big controls: all as they should be");
process.exit(fails ? 1 : 0);
