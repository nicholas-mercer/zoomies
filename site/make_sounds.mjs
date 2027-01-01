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
const { soundOf, toText, knobNames, readSound, readShelf, clipsOf, marks } = await import(`${site}/js/recipe.js`);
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
];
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
  ours.push({ file: `${s.file}.zoomies-sound`, name: r.name, world: r.world.name, by: BY, licence: "CC0-1.0", listened: !!s.heard, ...(s.heard ? { heard: s.heard } : {}), intent: s.intent,
    source: `Made for this shelf by site/make_sounds.mjs: the sound of the example ${s.from}.zoomies with ${Object.keys(s.move).length} knobs moved by numbers`, notes: s.heard ? KEPT : SAYS });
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
  for (const k of ["name", "world", "by", "licence", "intent", "source", "notes", "heard"])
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
