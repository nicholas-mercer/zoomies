// SPDX-License-Identifier: GPL-3.0-only
// An FM-1 made up in the page, for the tests that press the Play page's buttons (play_test.mjs, easy_test.mjs): no MIDI port of this computer is ever opened.
// the FM-1: base/docs/COMPANION.md's answers, from a list of files. window.fm says what it has and how it misbehaves; fm.wrote is what it kept
export const FAKE = `window.fm = { version: "1.3.0-beta1", name: "Zoomies", engines: 4, sofa: true, files: new Array(17).fill(null), wrote: [], mute: null, no: false, sound: false, notes: [], took: 0, many: 1, deny: "", later: false, found: null, odd: 0 };
navigator.requestMIDIAccess = async () => {
  if (fm.deny) throw new DOMException("no", fm.deny);
  const C = await import("/companion/companion.js"), enc = (s) => [...new TextEncoder().encode(s), 0], p16 = (v) => [v & 255, v >> 8 & 255], p32 = (v) => [...p16(v), ...p16(v >>> 16)];
  const access = new EventTarget(); access.inputs = new Map(); access.outputs = new Map();
  const VIBES = ["BIG ROOM, SMALL CAT", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", ...(fm.sofa ? ["UNDER THE SOFA"] : [])];
  const params = [...(fm.engines > 1 ? [{ id: 6, g: 0, name: "What plays", labels: ["the loop", "the living band", "nothing", "four patterns"].slice(0, fm.engines) }] : []), ...VIBES.map((name, i) => ({ id: 20 + i, g: 1, name, labels: [] }))];
  // fm.found: how it says it found its boxes (app/load.h), null: from before it did. fm.odd: a box it can't read
  for (let n = 0; n < fm.many; n++) {
    const input = new EventTarget(), output = new EventTarget();
    Object.assign(input, { id: "i" + n, name: "FM-1 " + n, state: "connected", open: async () => 0 });
    Object.assign(output, { id: "o" + n, name: "FM-1 " + n, state: "connected", open: async () => 0 });
    let coming = null;
    const answer = (m) => {
      const b = m.body, op = b[0], i = b[1] | b[2] << 8, f = fm.files[i];
      if (m.cmd === 0x60) return [1, ...p32(7), ...p16(256), ...p16(512), ...p16(17), ...p16(params.length), ...enc("FM-1_TEST"), ...enc(fm.name), ...enc(fm.version), ...enc(fm.sound ? "sound=1;" : "")];
      if (m.cmd === 0x62) {
        if (op === 2) return b[1] < 2 ? [2, 0, b[1], 2, ...enc(["The FM-1", "Highest load"][b[1]])] : [2, 1, b[1], 2];
        const p = params[i];
        if (op === 0) return p ? [0, 0, ...p16(i), ...p16(params.length), ...p16(p.id), p.labels.length ? 1 : 0, p.g, 1, ...p32(0), ...p32(1), ...p32(0), ...p16(p.labels.length), ...enc(p.name), 0] : [0, 1, ...p16(i), ...p16(params.length)];
        if (op === 1) return [1, 0, ...p16(i), 0, 0, p.labels.length, ...p.labels.flatMap(enc)];
        if (op === 3 && fm.found !== null && (b[1] | b[2] << 8) === 7) return [3, 0, 1, 7, 0, ...p32(fm.found)];
        if (op === 3) return [3, 2, 0];
        return [op, 4];
      }
      const ok = (...x) => [op, 0, ...p16(i), ...x];
      if (op === 0) return ok(...p16(17), 2, (fm.later && i) || (fm.odd && i === fm.odd) || (fm.found === 4 && i) ? 9 : 15, ...p32(f && !(fm.later && i) ? f.length : 0), ...p32(512), ...enc("f" + i));
      if (op === 1) { const at = b[3] | b[4] << 8; return ok(...p32(at), ...f.slice(at, at + 256)); }
      if (op === 2) return f ? ok(...p32(f.length), ...p32(C.crc32(f))) : [op, 2, ...p16(i)];
      if (op === 3) { coming = []; return ok(...p32(0)); }
      if (op === 4) { coming.push(...b.slice(7)); return ok(...p32(coming.length)); }
      if (op === 5) { if (!coming) return [op, 7, ...p16(i)]; const c = Uint8Array.from(coming); coming = null; if (fm.no) return [op, 6, ...p16(i)];
        if (String.fromCharCode(...c.slice(0, 4)) === "ZSND") {      // a sound note (docs/contracts/sound-only.md): taken only by one that says it takes them, for this place, over the sound it names
          const f0 = fm.files[0], said = (c[12] | c[13] << 8 | c[14] << 16 | c[15] << 24) >>> 0;
          fm.notes.push([...c]);
          if (!fm.sound || i || c.length !== 48 || c[8] !== f0[18] || said !== C.crc32(f0.slice(214, 242))) return [op, 6, ...p16(i)];
          const n = f0.slice(), sum = (n.set(c.slice(16, 44), 214), C.crc32(n.slice(0, -4)));
          n.set([sum & 255, sum >> 8 & 255, sum >> 16 & 255, sum >>> 24], n.length - 4);
          fm.files[0] = n; fm.took++;
          return ok(...p32(c.length), ...p32(C.crc32(c)));
        }
        fm.files[i] = c; fm.wrote.push(i); return ok(...p32(c.length), ...p32(C.crc32(c))); }
    };
    output.send = (d) => {
      if (output.state !== "connected") throw new Error("gone");
      const m = C.decode(Uint8Array.from(d)); if (!m) return;
      const a = answer(m);
      if (fm.unplugAt === m.body[0] && m.cmd === 0x61) { fm.unplugAt = null; fm.unplug(); return; }
      if (fm.mute !== null && m.cmd === 0x61 && m.body[0] >= fm.mute) return;
      setTimeout(() => { if (input.state !== "connected") return; const e = new Event("midimessage"); e.data = C.frame(m.cmd, a); input.dispatchEvent(e); }, 1);
    };
    access.inputs.set("i" + n, input); access.outputs.set("o" + n, output);
    fm.unplug = () => { input.state = output.state = "disconnected"; for (const p of [input, output]) p.dispatchEvent(new Event("statechange")); access.dispatchEvent(new Event("statechange")); };
    fm.plug = () => { input.state = output.state = "connected"; for (const p of [input, output]) p.dispatchEvent(new Event("statechange")); access.dispatchEvent(new Event("statechange")); };
  }
  return access;
};`;
