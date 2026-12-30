// SPDX-License-Identifier: GPL-3.0-only
// What is in a .zoomies file. The answer comes from the instrument's own code (app/web.c, inside emu/app.wasm), the same that
// opens one on an FM-1, so there is no second reading of the format here to disagree with it. It makes no sound.
export const WHY = [
  "",
  "Part of the file is missing. Ask for it again, or try another copy.",
  "It isn't a Zoomies creation. Look for a file that ends in .zoomies.",
  "It was made by a newer version of Zoomies than this one.",
  "The file is damaged. If you have another copy, try that one.",
  "The file is intact, but what's inside doesn't add up to a creation.",
];
// the same, of a creation that came in a link
export const WHY_LINK = [
  "",
  "Part of the link is missing. Some apps cut long links short, so ask for it again, or for the file.",
  "There's no Zoomies creation in this link.",
  "It was made by a newer version of Zoomies than this one.",
  "The link got changed on its way here. Ask for it again, or for the file.",
  "The link is intact, but what's inside doesn't add up to a creation.",
];
export const TOO_BIG = "It's too big to be a Zoomies creation. Those are only 196 bytes.";

let ready = null;
async function start(source) {
  let bytes = source;
  if (!bytes) {
    const r = await fetch(new URL("../emu/app.wasm", import.meta.url));
    if (!r.ok) throw new Error(`app.wasm: ${r.status}`);
    bytes = await r.arrayBuffer();
  }
  let mem;
  const wasi = {
    clock_time_get: (id, prec, out) => { new DataView(mem.buffer).setBigUint64(out, 0n, true); return 0; },
    fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; },
    fd_prestat_get: () => 8,
  };
  const any = (known) => new Proxy(known, { get: (t, k) => t[k] || (() => 0) });
  const { instance } = await WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: any(wasi), env: any({}) });
  mem = instance.exports.memory;
  if (instance.exports._initialize) instance.exports._initialize();
  return instance.exports;
}
/** source: app.wasm's bytes (the tests), or nothing: the site's own */
export function looker(source) {
  ready ||= start(source).catch((e) => { ready = null; throw e; });
  return ready;
}

/** bytes -> { ok: true, bytes, name, vibe, bpm, key, mood, caught, song, engine, earlier } or { ok: false, why } */
export async function look(bytes, WHY_NOT = WHY) {
  const x = await looker();
  if (bytes.length > x.zoomies_look_room()) return { ok: false, why: TOO_BIG };
  new Uint8Array(x.memory.buffer, x.zoomies_look_at(), bytes.length).set(bytes);
  let no = x.zoomies_look(bytes.length);
  if (no === 1 && bytes.length && String.fromCharCode(...bytes.slice(0, 4)) !== "ZOOM") no = 2;   // (short, and never ours)
  if (no) return { ok: false, why: WHY_NOT[no] || WHY_NOT[2] };
  const text = (at) => {
    const m = new Uint8Array(x.memory.buffer, at);
    return new TextDecoder().decode(m.slice(0, m.indexOf(0)));
  };
  return { ok: true, bytes, name: text(x.zoomies_look_name()), vibe: text(x.zoomies_look_vibe()), bpm: x.zoomies_look_bpm(),
    key: text(x.zoomies_look_key()), mood: text(x.zoomies_look_mood()), caught: !!x.zoomies_look_caught(),
    song: !!x.zoomies_look_song(), engine: x.zoomies_look_engine(), earlier: !!x.zoomies_look_earlier() };
}

// ------------------------------------------------------------------------------------------------------- in a link ---
// The whole creation, after the #: that part of an address is never sent to a server. It's the file's own bytes in the alphabet that
// addresses can carry (base64url), so a link is as good as the file, and is checked by the same code.
const MARK = "#z=";
/** page: the Play page's address, whatever else is in it */
export function toLink(bytes, page) {
  const u = new URL(page);
  u.search = u.hash = "";
  return u.href + MARK + btoa(String.fromCharCode(...bytes)).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
}
export const inLink = (hash) => hash.startsWith(MARK);
/** what comes after the # -> as look() answers. Nothing longer than the instrument would read is decoded at all */
export async function lookInLink(hash) {
  const room = (await looker()).zoomies_look_room(), no = (n) => ({ ok: false, why: WHY_LINK[n] });
  if (hash.length > MARK.length + Math.ceil(room * 4 / 3) + 2) return { ok: false, why: "It's too long to be a link to a Zoomies creation." };
  const text = hash.slice(MARK.length).replace(/=+$/, "");
  if (!text || !/^[\w-]+$/.test(text)) return no(2);
  if (text.length % 4 === 1) return no(1);
  return look(Uint8Array.from(atob(text.replace(/-/g, "+").replace(/_/g, "/")), (c) => c.charCodeAt(0)), WHY_LINK);
}
export const fileName = (it) => it.name.toLowerCase().replace(/[^a-z0-9]+/g, "-") + ".zoomies";
export const inWords = (it) => `${it.vibe}, ${it.bpm} bpm, ${it.key} ${it.mood.toLowerCase()}`;
export const howItGoes = (it) => (!it.caught ? "Still wandering: it starts here, then goes its own way."
  : it.song ? "Caught: the notes stay as they were kept, and the song decides who plays them." : "Caught: it plays just as it was kept.");
/** which band, and whether its vibe sounds otherwise in a new tune: two tunes can both say BIG ROOM and not be alike */
export const whoPlays = (it) => (!it.engine ? "Played by the earlier band, with the notes and sound it was made with."
  : it.earlier ? `Played by the new band, in an earlier sound of ${it.vibe}. It keeps that.` : "Played by the new band.");
