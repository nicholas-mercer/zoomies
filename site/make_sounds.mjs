// SPDX-License-Identifier: GPL-3.0-only
// The sketches on the shelf (site/sounds/): each is the sound of one of our example creations with a few knobs moved, by the numbers below and by nobody's ear.
//   ./build.sh --web && python3 site/build.py && node site/make_sounds.mjs            writes site/sounds/*.zoomies-sound and shelf.json
//   node site/make_sounds.mjs --check                                                 makes them again and compares
import { readFileSync, writeFileSync } from "node:fs";

const root = new URL("..", import.meta.url).pathname, site = `${root}app/build/site`, out = `${root}site/sounds`;
const { look, looker } = await import(`${site}/js/look.js`);
const { soundOf, toText, knobNames, readSound } = await import(`${site}/js/recipe.js`);
await looker(readFileSync(`${site}/emu/app.wasm`));
const BY = "the Zoomies project", SAYS = "A sketch made by numbers. Nobody has listened to it yet.";
const SKETCH = [
  { file: "soft-rain", name: "SOFT RAIN", from: "calm", move: { BRIGHT: -8, SOFT: 15, TAIL: 12, ROOMY: 10, ECHO: 6 } },
  { file: "warm-wood", name: "WARM WOOD", from: "warm", move: { METAL: -15, SHAPE: -10, SNAP: 12, GRIT: 6 } },
  { file: "dust-bunny", name: "DUST BUNNY", from: "playful", move: { GROWL: 10, AIR: 12, LENGTH: -10, ECHO: -8 } },
];
const names = await knobNames(), shelf = [];
let off = 0;
for (const s of SKETCH) {
  const r = await soundOf(await look(new Uint8Array(readFileSync(`${root}site/examples/${s.from}.zoomies`))), s.name);
  for (const [k, by] of Object.entries(s.move)) {
    const i = names.indexOf(k);
    if (i < 0) throw new Error(`no knob called ${k}`);
    r.knobs[i] = Math.max(0, Math.min(100, r.knobs[i] + by));
  }
  r.by = BY, r.notes = SAYS;
  const text = toText(r), f = `${out}/${s.file}.zoomies-sound`;
  if (!(await readSound(text)).ok) throw new Error(`${s.file} doesn't read back`);
  if (process.argv.includes("--check")) off += readFileSync(f, "utf8") !== text;
  else writeFileSync(f, text);
  shelf.push({ file: `${s.file}.zoomies-sound`, name: r.name, world: r.world.name, by: BY, licence: "CC0-1.0", listened: false, notes: SAYS });
}
const list = `${JSON.stringify(shelf, null, 1)}\n`;
if (process.argv.includes("--check")) {
  off += readFileSync(`${out}/shelf.json`, "utf8") !== list;
  console.log(`sounds: ${off ? "NOT what site/make_sounds.mjs makes" : "as site/make_sounds.mjs makes them"}`);
  process.exit(off ? 1 : 0);
}
writeFileSync(`${out}/shelf.json`, list);
console.log(`sounds: ${shelf.length} written`);
