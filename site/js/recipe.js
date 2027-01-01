// SPDX-License-Identifier: GPL-3.0-only
// A sound recipe: the sound's knobs of one creation, to put on another in the same place. Not a creation: it has no notes, no seed, no tempo and no key, and
// nothing learned. What a knob is called, how many there are, and the creation with other numbers on them all come from the instrument's own code
// (app/web.c), so this file has no idea of the format of a creation. What it does know is its own small file, and it trusts nothing in one.
// docs/character-and-performance/RECIPES.md
import { look, looker } from "./look.js";

export const KIND = "zoomies-sound", VERSION = 1, MOST = 4096, ENDS = ".zoomies-sound";
const NAME = 28, BY = 40, NOTES = 240;
const text = (x, at) => { const m = new Uint8Array(x.memory.buffer, at); return new TextDecoder().decode(m.slice(0, m.indexOf(0))); };
/** words from a file, for showing: one line, nothing a screen can't draw, no longer than there's room for. Only ever put on a page as text */
const words = (s, most) => (typeof s === "string" ? s : "").normalize("NFC").replace(/[\u0000-\u001f\u007f-\u009f\u200b-\u200f\u2028-\u202f\u2066-\u2069\ufeff]/g, " ").replace(/\s+/g, " ").trim().slice(0, most);
const hex = (n) => (n >>> 0).toString(16).padStart(8, "0");

/** the knobs' names, in the order a recipe has them */
export async function knobNames() {
  const x = await looker();
  return Array.from({ length: x.zoomies_look_knobs() }, (_, i) => text(x, x.zoomies_look_knob_name(i)));
}

// The instrument's reader holds one creation at a time, and other parts of the page ask it things too. So whatever is asked of it here is asked in one go, with no
// waiting in between: open() and everything read after it
function open(x, bytes) {
  if (bytes.length > x.zoomies_look_room()) return false;
  new Uint8Array(x.memory.buffer, x.zoomies_look_at(), bytes.length).set(bytes);
  return x.zoomies_look(bytes.length) === 0;
}
const says = (x) => ({ name: text(x, x.zoomies_look_name()), vibe: text(x, x.zoomies_look_vibe()), bpm: x.zoomies_look_bpm(), key: text(x, x.zoomies_look_key()),
  mood: text(x, x.zoomies_look_mood()), caught: !!x.zoomies_look_caught(), song: !!x.zoomies_look_song(), world: x.zoomies_look_vibe_id(),
  knobs: Array.from({ length: x.zoomies_look_knobs() }, (_, i) => x.zoomies_look_knob(i)) });

/** a creation, as look() or a place's playing() has it -> its recipe */
export async function soundOf(it, name = "") {
  const x = await looker();
  if (!open(x, it.bytes)) throw new Error((await look(it.bytes)).why || "It couldn't be read.");
  const on = says(x);
  return { [KIND]: VERSION, name: words(name, NAME) || on.name, world: { id: on.world, name: on.vibe }, engine: x.zoomies_look_engine(), mark: hex(x.zoomies_look_mark(on.world)),
    knobs: on.knobs, by: "", notes: "" };
}
export const toText = (r) => `${JSON.stringify({ ...r, knobs: "@" }, null, 1).replace('"@"', JSON.stringify(r.knobs))}\n`;
export const soundFileName = (r) => (r.name.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "") || "sound") + ENDS;

/** a file's text or bytes -> { ok: true, sound } with only what a recipe has, each field checked; or { ok: false, why } */
export async function readSound(from) {
  const x = await looker(), no = (why) => ({ ok: false, why });
  if (from.length > MOST) return no("It's too big to be a Zoomies sound. Those are a few hundred bytes.");
  let r;
  try {
    r = JSON.parse(typeof from === "string" ? from : new TextDecoder("utf-8", { fatal: true }).decode(from));
  } catch {
    return no(typeof from !== "string" && String.fromCharCode(...from.slice(0, 4)) === "ZOOM" ? "That's a whole creation, not a sound. Open it with \"Open a creation\" above."
      : "It isn't a Zoomies sound. Look for a file that ends in .zoomies-sound.");
  }
  if (!r || typeof r !== "object" || Array.isArray(r) || !Object.hasOwn(r, KIND)) return no("It isn't a Zoomies sound. Look for a file that ends in .zoomies-sound.");
  if (!Number.isInteger(r[KIND]) || r[KIND] < 1) return no("The file says it's a Zoomies sound, but not which kind. It wasn't opened.");
  if (r[KIND] > VERSION) return no("It was made by a newer version of Zoomies than this page.");
  const n = x.zoomies_look_knobs(), id = r.world && typeof r.world === "object" ? r.world.id : undefined;
  if (!Number.isInteger(id) || id < 0 || id >= x.zoomies_look_vibes()) return no("It doesn't say which place it's for, or names one this Zoomies doesn't have.");
  if (!Array.isArray(r.knobs) || r.knobs.length !== n) return no(Array.isArray(r.knobs) && r.knobs.length > n ? "It has more knobs than this Zoomies. It was made by a newer version." : `A sound has ${n} knobs, and this file doesn't.`);
  if (!r.knobs.every((v) => Number.isInteger(v) && v >= 0 && v <= 100)) return no("One of its knobs isn't a number from 0 to 100, so none of it was used.");
  // (only these, made anew: whatever else was in the file goes no further)
  return { ok: true, sound: { [KIND]: VERSION, name: words(r.name, NAME) || "A SOUND", world: { id, name: text(x, x.zoomies_look_vibe_name(id)) },
    engine: Number.isInteger(r.engine) ? r.engine : 0, mark: typeof r.mark === "string" && /^[0-9a-f]{8}$/.test(r.mark) ? r.mark : "", knobs: [...r.knobs],
    by: words(r.by, BY), notes: words(r.notes, NOTES) } };
}

/** what putting it on this creation would do, without doing it: { ok: true, bytes, name, becomes, changes: [{ knob, from, to }], same, warn } or { ok: false, why }.
 *  bytes is the whole creation with the recipe's numbers on its sound knobs, and nothing else touched. becomes: what it is called then. A creation has no name of its
 *  own: the instrument makes one from everything in it, the sound too, so another sound is another name */
export async function putOn(it, sound) {
  const x = await looker(), names = await knobNames();
  if (!open(x, it.bytes)) return { ok: false, why: (await look(it.bytes)).why || "It couldn't be read." };
  const on = says(x), n = on.knobs.length;
  if (on.world !== sound.world.id)
    return { ok: false, why: `This sound was made in ${sound.world.name}, and ${on.name} is in ${on.vibe}. A place has a sound of its own under the knobs, so the same numbers would be another sound there. `
      + `Change the place to ${sound.world.name} first (the white keys on the home page), or open a creation that is in it.` };
  if (sound.knobs.length !== n) return { ok: false, why: `A sound has ${n} knobs, and this one doesn't.` };
  new Uint8Array(x.memory.buffer, x.zoomies_look_sound_at(), n).set(sound.knobs);
  const len = x.zoomies_look_with_sound(n);
  if (!len) return { ok: false, why: "This Zoomies wouldn't take those numbers." };
  const bytes = new Uint8Array(x.memory.buffer, x.zoomies_look_at(), len).slice(), ok = open(x, bytes), after = ok && says(x), mark = hex(x.zoomies_look_mark(on.world));
  if (!ok || ["vibe", "bpm", "key", "mood", "caught", "song", "world"].some((k) => after[k] !== on[k]) || after.knobs.some((v, i) => v !== sound.knobs[i]))
    return { ok: false, why: "Something other than the sound would have changed, so it was left alone. Please tell us about this file." };
  const changes = on.knobs.flatMap((from, i) => (from === sound.knobs[i] ? [] : [{ knob: names[i], from, to: sound.knobs[i] }]));
  return { ok: true, bytes, name: on.name, becomes: after.name, vibe: on.vibe, changes, same: !changes.length,
    warn: sound.mark && sound.mark !== mark ? `${sound.world.name} itself has been changed since this sound was made, so it won't sound quite as it did then.` : "" };
}
