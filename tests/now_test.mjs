// SPDX-License-Identifier: GPL-3.0-only
// What the instrument says of itself to the page around it (app/web.c: zoomies_about, zoomies_now; docs/browser-instrument/CONTRACT.md), asked of the browser's
// own build with no browser: keys, buttons and knobs go in where the panel's go, time passes, and what it says is held against what was done. Nothing here
// reaches into its memory for anything but the two answers.
//   ./build.sh --web && python3 site/build.py && node tests/now_test.mjs
import { readFileSync } from "node:fs";

const site = new URL("../app/build/site", import.meta.url).pathname;
let fails = 0;
const check = (what, ok, got = "") => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}${ok || got === "" ? "" : `: ${JSON.stringify(got)}`}`); fails += !ok; };
const bare = (k) => new Proxy(k, { get: (t, p) => t[p] || (() => 0) });

async function one() {
  const { instance: { exports: x } } = await WebAssembly.instantiate(readFileSync(`${site}/emu/app.wasm`), { wasi_snapshot_preview1: bare({ fd_prestat_get: () => 8 }), env: bare({}) });
  x._initialize?.();
  x.web_master(2800); x.web_boot();
  const text = (at) => { const m = new Uint8Array(x.memory.buffer, at, 2048), end = m.indexOf(0); return new TextDecoder().decode(m.slice(0, end < 0 ? 2048 : end)); };
  const z = { x, run: (ms) => { for (let i = 0; i < ms * 44.1 / 128; i++) x.web_render(128); }, raw: () => text(x.zoomies_now()), now: () => JSON.parse(text(x.zoomies_now())), about: () => JSON.parse(text(x.zoomies_about())) };
  z.run(3000);
  return z;
}

console.log("what the instrument says of itself:");
{
  const z = await one(), a = z.about(), x = z.x;
  let s = z.now();
  check("which bit is which: sixteen white keys, eleven black, six buttons, and none twice", a.v === 1 && a.white.length === 16 && a.black.length === 11 && new Set([...a.white, ...a.black]).size === 27
    && ["fx", "home", "seq", "play", "rec", "glo"].every((b) => Number.isInteger(a.btn[b])) && new Set(Object.values(a.btn)).size === 6 && a.faces === 4, a);
  check("how long HOME takes is the instrument's to say", a.tap > 0 && a.hold > a.tap && a.slate > a.hold, [a.tap, a.hold, a.slate]);
  check("switched on: playing, in the room, in the first place, nothing caught", s.v === 1 && s.on === 1 && s.room === 1 && s.white === "yarn" && s.caught === 0 && s.vibe === "BIG ROOM, SMALL CAT" && s.macros === 1, s);
  check("the four knobs are the room's, by name, with a word on each", s.knobs.map((k) => k.n).join() === "BRIGHT,FUZZY,BOUNCY,DREAMY" && s.knobs.every((k) => k.v >= 0 && k.v <= 100 && k.w.length > 3), s.knobs);
  check("the places on either side are named", s.prev.length > 2 && s.next.length > 2 && s.prev !== s.vibe && s.next !== s.vibe, [s.prev, s.next]);
  check("nothing to take back, nothing held, no notes of yours", s.step === 0 && s.hold.what === "" && s.air === 0 && s.kept === 0 && s.keys === 0, s);
  check("it fits, with room to spare", z.raw().length < 1500, z.raw().length);

  // the beat is the transport's: it moves while playing
  const beats = new Set();
  for (let i = 0; i < 40; i++) { z.run(100); beats.add(z.now().beat); }
  check("the beat goes 1 2 3 4 while they play", [1, 2, 3, 4].every((b) => beats.has(b)), [...beats]);

  // a note of your own
  x.web_keys(1 << a.white[4]); z.run(60);
  check("a key that is down is said to be down", z.now().keys === 1 << a.white[4], z.now().keys);
  z.run(60); x.web_keys(0); z.run(600);
  s = z.now();
  check("a note thrown in goes round, and can be taken back", s.air === 1 && s.keys === 0 && s.step > 0 && /your 1 note/.test(s.undo), s);
  // HOME held: it says what, how far, and does it
  x.web_buttons(1 << a.btn.home); z.run(a.tap + 150);
  s = z.now();
  check("HOME held: what it will do, and how far along", s.hold.what === "home" && s.hold.pct > 0 && s.hold.pct < 100 && /your 1 note/.test(s.hold.small), s.hold);
  z.run(a.hold - a.tap); x.web_buttons(0); z.run(120);
  s = z.now();
  check("and it did it: the note is out, the room is still the page, and it can be put back", s.air === 0 && s.room === 1 && s.hold.what === "" && /back in/.test(s.undo), s);
  // let go early: nothing
  x.web_keys(1 << a.white[6]); z.run(100); x.web_keys(0); z.run(300);
  x.web_buttons(1 << a.btn.home); z.run(a.tap + 80); x.web_buttons(0); z.run(150);
  s = z.now();
  check("HOME let go of early: nothing changed", s.air === 1 && s.room === 1, s);

  // a knob
  const was = s.knobs[0].v;
  x.web_enc(a.enc.k1, 3); z.run(60);
  s = z.now();
  check("three clicks of the first knob are six, and it is an edited place now", s.knobs[0].v === was + 6 && s.edited === 1, s.knobs[0]);
  // the changed-sound safeguard
  x.web_enc(a.enc.preset, 1); z.run(60);
  s = z.now();
  check("leaving a changed place: asked once, and still there", s.warn === 1 && s.vibe === "BIG ROOM, SMALL CAT", s);
  z.run(3000);
  s = z.now();
  check("left alone, the asking passes and nothing moved", s.warn === 0 && s.vibe === "BIG ROOM, SMALL CAT" && s.knobs[0].v === was + 6, s);
  x.web_enc(a.enc.preset, 1); z.run(60); x.web_enc(a.enc.preset, 1); z.run(100);
  s = z.now();
  check("asked twice: the next place, with its own sound, and a way back", s.vibe === "BLACK FUR" && s.warn === 0 && s.edited === 0 && /before the new place/.test(s.undo), s);

  // catch
  x.web_buttons(1 << a.btn.seq); z.run(80); x.web_buttons(0); z.run(100);
  check("SEQ tapped: caught", z.now().caught === 1);
  x.web_buttons(1 << a.btn.seq); z.run(80); x.web_buttons(0); z.run(100);
  check("and again: let go", z.now().caught === 0);

  // PLAY
  x.web_buttons(1 << a.btn.play); z.run(80); x.web_buttons(0); z.run(200);
  s = z.now();
  check("PLAY tapped: napping, and no beat is claimed", s.on === 0 && s.beat === 0, s);
  x.web_buttons(1 << a.btn.play); z.run(80); x.web_buttons(0); z.run(200);
  check("and again: playing", z.now().on === 1);
}
{
  // PAWS ON: black key 11 for as long as it is held, its faces on FX, and THE BAND
  const z = await one(), a = z.about(), x = z.x, b11 = 1 << a.black[10];
  let s = z.now();
  check("PAWS ON's first face bends freely", s.face === 0 && s.paws === 0 && s.lean.map((l) => l.n).join() === "WOBBLE,SHINE,BLOOM,PUMP", s.lean);
  x.web_keys(b11 | 1 << a.white[2]); z.run(120);
  s = z.now();
  check("black key 11 with a white key: PAWS ON is held, and the first bend is three far", s.paws === 1 && s.white === "bend" && s.lean[0].at === 3 && s.lean[1].at === 0, s);
  x.web_keys(0); z.run(200);
  s = z.now();
  check("let go: back in the room, nothing bent, and no note was played", s.room === 1 && s.paws === 0 && s.lean.every((l) => l.at === 0) && s.air === 0, s);
  const face = () => { x.web_keys(b11); z.run(60); x.web_buttons(1 << a.btn.fx); z.run(80); x.web_buttons(0); z.run(60); const n = z.now(); x.web_keys(0); z.run(60); return n; };
  s = face();
  check("FX with it: the face in time with the music", s.face === 1 && s.lean.map((l) => l.n).join() === "PULSE,SWELL,CHOP,SNAG", s);
  s = face();
  check("and again: THE BAND, where the keys ask for room and a finish", s.face === 2 && s.white === "band", s);
  s = z.now();
  check("the face stays when PAWS ON is let go of", s.face === 2 && s.room === 1 && s.paws === 0, s);
  const tap = (w) => { x.web_keys(b11 | 1 << a.white[w]); z.run(80); x.web_keys(0); z.run(250); return z.now(); };
  s = tap(1);
  check("room 2: it is on, it says who waits, and it stays with nothing held", s.space === 1 && s.depth === 2 && s.waits.length >= 1 && s.room === 1 && s.keys === 0, s);
  z.run(2000);
  check("and it is still on two seconds later", z.now().space === 1 && z.now().depth === 2);
  s = tap(1);
  check("the same key again: everybody comes back, and it says in how many beats", s.space === 2 && s.lands >= 1 && s.lands <= 4, s);
  z.run(4000);
  check("after the bar line: everybody plays", z.now().space === 0, z.now().space);
  s = tap(12);
  check("a finish: on the bar line, and it says in how many beats", s.end === 1 && s.lands >= 1 && s.lands <= 4 && s.on === 1, s);
  s = tap(12);
  check("never mind: called off, and they play on", s.end === 0 && s.on === 1, s);
  // YOUR GROOVE, the fourth face: on for as long as the face is up, and what it says of itself is what the big controls show
  s = face();
  check("FX again: YOUR GROOVE, where the keys are taps", s.face === 3 && s.white === "groove" && s.paws === 1, s);
  check("let go: the face is remembered, the room is the page, and it is off", z.now().face === 3 && z.now().room === 1 && z.now().groove.state === 0 && z.now().white === "yarn", z.now());
  x.web_keys(b11); z.run(300);
  s = z.now();
  check("held up again: it is your turn, with no taps, and it says who has the tune", s.groove.state === 1 && s.groove.n === 0 && s.groove.way === 2 && typeof s.groove.who === "string" && s.groove.who.length > 0 && s.groove.can === 1, s.groove);
  for (let i = 0; i < 3; i++) { x.web_keys(b11 | 1 << a.white[5]); z.run(80); x.web_keys(b11); z.run(170); }
  const thrown = z.now().air;
  z.run(5000);
  s = z.now();
  check("three taps and a rest: it answers, says how many bars are left, and none of the taps was yarn", s.groove.state === 2 && s.groove.left >= 1 && s.groove.left <= 8 && s.groove.round === 1 && thrown === 0, [s.groove, thrown]);
  x.web_keys(0); z.run(300);
  s = z.now();
  check("let go while it answers: off at once, in the room, and no answer five seconds later", s.groove.state === 0 && s.room === 1 && s.white === "yarn" && (z.run(5000), z.now().groove.state === 0 && z.now().groove.round === 0), s.groove);
  face(); face();
  s = face();
  check("and FX three times more is THE BAND again", s.face === 2 && s.white === "band", s);
  tap(12); z.run(14000);
  s = z.now();
  check("a finish left alone ends: nobody plays, and it says THE END", s.on === 0 && s.end === 0 && s.say.a === "THE END", s);
  // another page: the knobs and keys say they mean something else
  x.web_buttons(1 << a.btn.fx); z.run(80); x.web_buttons(0); z.run(150);
  s = z.now();
  check("FX alone is another page, and it says so: not the room, other knobs", s.room === 0 && s.macros === 0 && s.pname.length > 0, s);
  x.web_buttons(1 << a.btn.home); z.run(80); x.web_buttons(0); z.run(150);
  check("HOME tapped: the room again", z.now().room === 1, z.now());
}
console.log(fails ? `${fails} FAILED` : "what it says of itself: all as it should be");
process.exit(fails ? 1 : 0);
