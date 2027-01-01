// SPDX-License-Identifier: GPL-3.0-only
// The shelf (site/sounds/). Our own sketches are made here: each is the sound of one of our example creations with a few knobs moved, by the numbers below and not by
// ear. `heard` is there only where a person listened afterwards and said to keep it: who, and to what. A third sketch, DUST BUNNY, was listened to and taken off
// (it is tests/fixtures/dust-bunny.zoomies-sound now, for the tests that open a file). A sound somebody gave is a file and an entry in shelf.json written by hand (site/sounds/README.md): it is kept as it is, and checked.
//   ./build.sh --web && python3 site/build.py && node site/make_sounds.mjs            writes our sketches and shelf.json, with anybody else's entries after ours
//   node site/make_sounds.mjs --check                                                 the sketches are what this makes; every entry is whole and honest; and the clips
//                                                                                     of site/sounds/previews/ are still of these sounds. Renders nothing
//   node site/make_sounds.mjs --marks                                                 what this Zoomies is, for tools/recipes/previews.py
import { existsSync, readFileSync, writeFileSync } from "node:fs";

const root = new URL("..", import.meta.url).pathname, site = `${root}app/build/site`, out = `${root}site/sounds`;
const { look, looker } = await import(`${site}/js/look.js`);
const { soundOf, toText, knobNames, readSound, readShelf, clipsOf, marks, whoFollows } = await import(`${site}/js/recipe.js`);
await looker(readFileSync(`${site}/emu/app.wasm`));
if (process.argv.includes("--marks")) {
  console.log(JSON.stringify(await marks()));
  process.exit(0);
}
const BY = "the Zoomies project", SAYS = "A sketch made by numbers. Nobody has listened to it yet.", KEPT = "A sketch made by numbers. Listened to afterwards, and kept.";
const OWNER = "The owner of Zoomies, to the two clips on this card, 31 December 2026. Kept";
// intent: what the moved knobs are for, in the knobs' own terms. It is what was aimed at, not what anybody heard
const SKETCH = [
  { file: "soft-rain", name: "SOFT RAIN", from: "calm", move: { BRIGHT: -8, SOFT: 15, TAIL: 12, ROOMY: 10, ECHO: 6 }, intent: "Darker and slower to arrive, longer to leave, with more room and echo", heard: OWNER },
  { file: "warm-wood", name: "WARM WOOD", from: "warm", move: { METAL: -15, SHAPE: -10, SNAP: 12, GRIT: 6 }, intent: "Less bell and more knock: a rounder note with a harder front and a little dirt", heard: OWNER },
  // Examples that show one thing each (docs/contracts/sound-only.md): one knob, or two that do the same job, moved far enough to notice. teaches: what happens, in plain
  // words first, and only then the word other instruments have for it. It says who follows the knob only as app/sound/params.h does (checked below). Nobody has
  // listened to these: they have no `heard`, so the page says so, and only a person who listened may add one
  { file: "creep-in", name: "CREEP IN", from: "warm", move: { SOFT: 50 }, intent: "One knob, to show what SOFT does: notes that fade in instead of landing",
    teaches: "Notes fade in instead of landing all at once, so the same tune feels gentler and a little behind the beat. Only Pancake and Zed follow SOFT: G's bass and Mr. Pickles' chord arrive as before. On other instruments this is the attack." },
  { file: "slow-sway", name: "SLOW SWAY", from: "calm", move: { AMOUNT: 40, SPEED: 30 }, intent: "Two knobs, to show the slow wobble: reaching further, and a little faster",
    teaches: "Long notes seem to move by themselves: a slow wobble opens and closes their brightness. AMOUNT is how far it reaches and SPEED how fast; WHERE says what it moves. Only Pancake and Zed follow AMOUNT and SPEED. On other instruments: an LFO, its depth and its rate." },
  { file: "bare-floor", name: "BARE FLOOR", from: "playful", move: { ROOMY: -40, ECHO: -20 }, intent: "Two knobs, to show what less space does: notes that stop sooner and stand apart",
    teaches: "Less room and less echo around everybody, so each note stops sooner and there is quiet between the notes: the tune sounds closer and busier parts get clearer. The whole band follows ROOMY and ECHO. On other instruments: a drier mix, with less reverb and delay." },
];
const EXAMPLES = JSON.parse(readFileSync(`${root}site/examples/examples.json`, "utf8"));
const names = await knobNames(), ours = [], checking = process.argv.includes("--check"), wrong = [];
for (const s of SKETCH) {
  const r = await soundOf(await look(new Uint8Array(readFileSync(`${root}site/examples/${s.from}.zoomies`))), s.name);
  for (const [k, by] of Object.entries(s.move)) {
    const i = names.indexOf(k);
    if (i < 0) throw new Error(`no knob called ${k}`);
    r.knobs[i] = Math.max(0, Math.min(100, r.knobs[i] + by));
  }
  r.by = BY, r.notes = s.heard ? KEPT : SAYS;
  const text = toText(r), f = `${out}/${s.file}.zoomies-sound`;
  if (!(await readSound(text)).ok) throw new Error(`${s.file} doesn't read back`);
  if (checking) { if (readFileSync(f, "utf8") !== text) wrong.push(`${s.file}.zoomies-sound is not what this makes`); } else writeFileSync(f, text);
  const moved = Object.keys(s.move);
  if (s.teaches) {                       // what it says of who follows a knob is what the instrument's table says, for every knob it moves: no more, no fewer
    const who = new Set(await Promise.all(moved.map(whoFollows)));
    if (who.size !== 1 || ![...who][0]) throw new Error(`${s.file}: its knobs are not all followed by the same pets, so one sentence can't say who`);
    const them = [...who][0], says = them === "the whole band" ? /The whole band follows/ : new RegExp(`Only ${them} follow`);
    if (!says.test(s.teaches)) throw new Error(`${s.file}: ${moved.join(" and ")} ${moved.length > 1 ? "are" : "is"} followed by ${them}, and its words don't say so`);
    if (!moved.every((k) => s.teaches.includes(k))) throw new Error(`${s.file}: its words don't name the knob it moves`);
  }
  ours.push({ file: `${s.file}.zoomies-sound`, name: r.name, world: r.world.name, by: BY, licence: "CC0-1.0", listened: !!s.heard, ...(s.heard ? { heard: s.heard } : {}), intent: s.intent,
    source: `Made for this shelf by site/make_sounds.mjs: the sound of the example ${s.from}.zoomies with ${moved.length === 1 ? "1 knob" : `${moved.length} knobs`} moved by numbers`, notes: s.heard ? KEPT : SAYS,
    ...(s.teaches ? { teaches: s.teaches, moves: moved, example: EXAMPLES.find((e) => e.slug === s.from).name } : {}) });
}
// anybody else's: as they are in shelf.json, after ours
const was = existsSync(`${out}/shelf.json`) ? JSON.parse(readFileSync(`${out}/shelf.json`, "utf8")) : [];
const given = (Array.isArray(was) ? was : []).filter((s) => s && !ours.some((o) => o.file === s.file));
const shelf = [...ours, ...given], list = `${JSON.stringify(shelf, null, 1)}\n`;
if (!checking) {
  writeFileSync(`${out}/shelf.json`, list);
  console.log(`sounds: ${ours.length} of ours written, ${given.length} given kept. If a sound or its place changed, its clips are stale now: python3 tools/recipes/previews.py`);
  process.exit(0);
}
if (readFileSync(`${out}/shelf.json`, "utf8") !== list) wrong.push("shelf.json is not what this makes of our sketches and the entries given");
// every entry: the page would offer it as it is written, its file opens, and it says of itself what the file says. Nothing is "listened" on a bare yes
const offered = readShelf(shelf);
if (offered.length !== shelf.length) wrong.push(`${shelf.length - offered.length} entries would not be offered: a file name that isn't lower-case-and-dashes.zoomies-sound, or more than twelve`);
const previews = existsSync(`${out}/previews/previews.json`) ? JSON.parse(readFileSync(`${out}/previews/previews.json`, "utf8")) : null;
let clipped = 0;
for (const s of shelf) {
  const o = offered.find((x) => x.file === s.file), no = (why) => wrong.push(`${s.file}: ${why}`);
  if (!o || !existsSync(`${out}/${s.file}`)) { no("no such file, or not offered"); continue; }
  const r = await readSound(new Uint8Array(readFileSync(`${out}/${s.file}`)));
  if (!r.ok) { no(r.why); continue; }
  if (String(s.moves ?? []) !== String(o.moves) || (o.teaches && !o.moves.length)) no("its moves would not be shown as written: up to four knob names in capitals, and at least one with teaches");
  if (o.teaches && o.moves.some((k) => !names.includes(k))) no("it says it moves a knob this Zoomies doesn't have");
  for (const k of ["name", "world", "by", "licence", "intent", "source", "notes", "heard", "teaches", "example"])
    if ((s[k] ?? "") !== o[k]) no(`its ${k} would be shown differently from how it is written (too long, more than a line, or something a screen can't draw)`);
  if (o.name !== r.sound.name || o.world !== r.sound.world.name) no(`the shelf calls it ${o.name} in ${o.world}, and the file ${r.sound.name} in ${r.sound.world.name}`);
  if (!o.licence || !o.source) no("it needs a licence and a source: where it came from, and where its maker said it may be here");
  if (typeof s.listened !== "boolean") no("listened is true or false");
  if (s.listened === true && !o.heard) no("listened is true, and heard doesn't say who listened and on what");
  if (s.listened !== true && o.heard) no("heard says somebody listened, and listened is not true");
  const c = await clipsOf(r.sound, s.file, previews);
  if (c && c.stale) no("its clips are of other numbers, of its place before that changed, or of another engine: python3 tools/recipes/previews.py");
  else if (c && !(existsSync(`${out}/previews/${c.before}`) && existsSync(`${out}/previews/${c.after}`))) no("a clip's file is missing: python3 tools/recipes/previews.py");
  else if (c) clipped++;
}
for (const f of previews ? Object.keys(previews.clips || {}) : []) if (!shelf.some((s) => s.file === f)) wrong.push(`previews.json has clips for ${f}, which is not on the shelf`);
for (const w of wrong) console.log(`  ${w}`);
console.log(`sounds: ${wrong.length ? "NOT as they should be" : `${shelf.length} on the shelf as site/make_sounds.mjs makes and checks them, ${clipped} with clips that are still theirs`}`);
process.exit(wrong.length ? 1 : 0);
