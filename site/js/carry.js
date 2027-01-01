// SPDX-License-Identifier: GPL-3.0-only
// Carrying creations to and from a Zoomies: the one in this browser, or an FM-1 on USB. Both answer the same protocol
// (base/docs/COMPANION.md) through the same client (companion.js), so there is one way of doing it. File 0 is what is playing, 1 to
// 16 the boxes. Zoomies checks a creation whole before it touches anything, and answers for a box only once it is kept.
import { Companion, CompanionError, crc32, decode, FILES } from "../companion/companion.js";
import { look } from "./look.js";

export const BOXES = 16;
const COMMIT = 5, MAY_WRITE = 2;                         // (COMPANION.md: a file's last message, and the flag of one that can be written)
const PLAYS = 6, VIBES = "Highest load";                 // (app/load.h: the number called "What plays", and the group with a line for each vibe)
const SAVED = 7, FOUND = ["none", "all", "some", "later", "lost"];       // (the same: "Saved boxes")
export class CarryError extends Error {
  constructor(code, msg) { super(msg); this.code = code; }
}

export class Zoomies {
  /** a MIDI port pair, Web MIDI's or the browser's own Zoomies'. what: how to call it in a sentence ("your FM-1") */
  constructor(input, output, what, { timeout = 2500, tries = 2 } = {}) {
    this.input = input;
    this.output = output;
    this.what = what;
    this.version = "";                                   // as it says itself, once it was asked
    this.can = null;                                     // what it has, as far as it says: { engines, vibes }
    this.numbers = true;                                 // it can be asked for one, as far as is known
    this.soundOnly = null;                               // it takes a sound by itself (docs/contracts/sound-only.md): true, false, or null: not asked yet
    this.found = "";                                     // how it found its boxes, when last looked at: FOUND, or "" from one that doesn't say
    this.left = this.asked = false;
    // a cable out and in again is the same port to a browser, and maybe another FM-1: once gone, this one stays gone
    this.watch = () => { this.left ||= this.input.state === "disconnected" || this.output.state === "disconnected"; };
    for (const p of [input, output]) p.addEventListener?.("statechange", this.watch);
    // asked: the message after which it keeps a creation has gone out. Before that nothing can have changed
    const send = (d) => { output.send(d); const m = decode(d); this.asked ||= !!m && m.cmd === FILES && m.body[0] === COMMIT; };
    this.c = new Companion(input, { send }, { timeout, tries });
  }
  close() {
    this.c.close();
    for (const p of [this.input, this.output]) p.removeEventListener?.("statechange", this.watch);
  }
  get gone() { this.watch(); return this.left; }

  /** who it is, and what it has. hello: its answer to that */
  async meet(hello) {
    this.version = hello.appVersion;
    this.soundOnly = hello.extras?.sound === "1";
    this.numbers = hello.services.includes("parameters");
    try {
      const all = hello.services.includes("parameters") ? await this.c.params() : [];
      const vibes = all.filter((p) => p.group === VIBES).map((p) => p.name), plays = all.find((p) => p.id === PLAYS);
      if (vibes.length && all.length === hello.params) this.can = { vibes, engines: plays ? plays.labels.length : 1 };      // (no such line: from before there were two)
    } catch { /* then it isn't known, and what it answers to a creation decides */ }
  }
  /** why it can't have this one, only where what it says of itself proves it. "": nothing against it, which is no promise */
  cannot(it) {
    if (!this.can) return "";
    if (it.engine >= this.can.engines) return `This one needs a newer Zoomies than the one on ${this.what}.`;
    return this.can.vibes.includes(it.vibe) ? "" : `The Zoomies on ${this.what} doesn't have ${it.vibe}.`;
  }

  async run(job) {
    if (this.gone) throw new CarryError("gone", `${cap(this.what)} isn't there any more.`);
    try {
      return await job();
    } catch (e) {
      if (e instanceof CarryError) throw e;
      if (this.gone) throw new CarryError("gone", `${cap(this.what)} disconnected.`);
      if (e instanceof CompanionError && e.code === "silent") throw new CarryError("silent", `${cap(this.what)} stopped answering.`);
      if (e instanceof CompanionError && e.code === "busy") throw new CarryError("busy", `${cap(this.what)} is busy. Give it a moment and try again.`);
      throw new CarryError("failed", `${cap(this.what)} turned it down.`);
    }
  }
  /** what is there. One this page can't read is still whole, so it can be kept: { ok: false, bytes, name, why } */
  async open(i) {
    for (let k = 1; ; k++) {
      try {
        const bytes = await this.c.read(i), it = await look(bytes);
        return it.ok ? it : { ...it, bytes, name: "NOT READABLE HERE" };
      } catch (e) {                                      // (the tune may move on between its checksum and its bytes: then once more)
        if (!(e instanceof CompanionError) || e.code !== "failed") throw e;
        if (k === 5) throw new CarryError("unread", `What came back from ${this.what} wasn't whole.`);
      }
    }
  }
  anything() { return this.run(() => this.open(0)); }
  playing() {
    return this.run(async () => {
      const it = await this.open(0);
      if (!it.ok) throw new CarryError("unread", `What came back couldn't be read. ${it.why}`);
      return it;
    });
  }

  /** the sixteen: null an empty one, else what is in it, as open() has it. One the instrument itself can't read is { ok: false, odd: true, bytes, name, file, why }:
   *  not empty, and no creation either. found says how sure an empty one is */
  boxes() {
    return this.run(async () => {
      const files = await this.c.files(), out = [];
      if (files.length !== BOXES + 1) throw new CarryError("failed", `${cap(this.what)} doesn't have boxes this page can read.`);
      this.found = this.numbers ? FOUND[(await this.c.get([SAVED])).get(SAVED)] || "" : "";
      if (this.found === "lost")
        throw new CarryError("lost", `Boxes were packed on ${this.what}, and it can't read any of them.`);
      if (files.some((f) => f.index && !(f.flags & MAY_WRITE) && !f.size))      // (it calls them empty, and they are not)
        throw new CarryError("later", `The boxes on ${this.what} were packed by a later Zoomies than the one it's running, so it can't open them.`);
      for (const f of files.slice(1)) {
        const it = f.size ? await this.open(f.index) : null;
        out.push(it && !(f.flags & MAY_WRITE) ? { ok: false, odd: true, bytes: it.bytes, name: "CAN'T BE READ", file: `box-${String(f.index).padStart(2, "0")}.unread`, why: it.why } : it);
      }
      return out;
    });
  }
  async crcOf(i) {
    const f = (await this.c.files())[i];
    return f && f.size ? (await this.c.sum(i)).crc : null;
  }

  /** -> null: it said it has it. Else what came instead, if it may have it all the same. Throws when it surely has not */
  async put(i, it) {
    this.asked = false;
    try {
      await this.c.write(i, it.bytes);
      return null;
    } catch (e) {
      const no = e instanceof CompanionError && e.code !== "silent" && !/out of order/.test(e.message);       // (out of order: asked twice, as the first answer got lost)
      if (no || !this.asked) throw e;
      return e;
    }
  }
  unsure() {
    return new CarryError("unsure", this.gone ? `${cap(this.what)} disconnected before it could say whether it has it.` : `${cap(this.what)} didn't say whether it has it.`);
  }

  /** does it take a sound by itself? It says so when asked who it is (sound=1 among its tags); one that doesn't say it is never sent one. Asked once a connection */
  async canSound() {
    if (this.soundOnly === null) this.soundOnly = (await this.run(() => this.c.hello())).extras?.sound === "1";
    return this.soundOnly;
  }
  /** only its sound: a sound note (recipe.js putOn().ask), made from what this same Zoomies was playing a moment ago. -> true: it said it has it. false: it
   *  didn't say, and may have it or not: look at what is playing. Throws when it surely has not ("failed": it refused, and changed nothing). Sent once, whatever
   *  comes back: the protocol underneath may repeat a frame whose answer got lost, and a commit that comes twice is done once (base/docs/COMPANION.md) */
  sound(ask) {
    return this.run(async () => {
      if (!await this.canSound()) throw new CarryError("old", `The Zoomies on ${this.what} can't take a sound by itself.`);
      return !await this.put(0, { bytes: ask });
    });
  }
  /** on now, in place of what is playing. HOME, held, undoes it over there */
  play(it) {
    return this.run(async () => {
      if (await this.put(0, it) && !await this.c.sum(0).then((s) => s.crc === crc32(it.bytes), () => false)) throw this.unsure();
    });
  }
  /** into box k (0..15). was: what the player was told is in it (null: empty); if it is not that any more, nothing is done */
  pack(k, it, was) {
    return this.run(async () => {
      const crc = crc32(it.bytes), before = was ? crc32(was.bytes) : null;
      if (await this.crcOf(k + 1) !== before)
        throw new CarryError("changed", `Box ${k + 1} has changed since you looked, so it was left alone.`);
      const lost = await this.put(k + 1, it);
      let now;
      try { now = await this.crcOf(k + 1); } catch { if (lost) throw this.unsure(); return; }        // (it answers for a box only once it's kept)
      if (now === crc) return;
      if (lost && now === before) throw new CarryError("asis", `${cap(this.what)} didn't take it.`);
      throw this.unsure();
    });
  }
}
/** the box to offer: the first empty one, or -1: none is, and which one goes is the player's to say */
export const freeBox = (seen) => seen.findIndex((it) => !it);
/** what to do about an error of these, and what is sure. usb: it was an FM-1 */
export function whatNow(code, usb) {
  return { gone: `Nothing was changed. ${usb ? "Plug it in and press Connect again." : "Switch it on again."}`,
    silent: `Nothing was changed. ${usb ? "Close anything else that's talking to it, such as a DAW or the session recorder, then try again." : "Try again, or switch it off and on."}`,
    busy: "", unsure: `It may have arrived all the same. ${usb ? "Look at its screen and in its boxes" : "Look in the boxes"} before you send it again.`,
    unread: "Try again. If that doesn't help, reload this page.",
    old: "Nothing was changed.",
    failed: "Nothing was changed. Its screen says why. If that's \"from a later Zoomies\", it needs an update first.",
    asis: "The box is as it was, so you can try again.", changed: "Check the list and choose again.",
    lost: "They were left alone. Don't hold a key on its SAVE page: that begins sixteen new boxes. What's playing can still be saved by itself.",
    later: "They're still there, and come back with an update. This page left them alone." }[code];
}
export const cap = (s) => s[0].toUpperCase() + s.slice(1);

/** an answer to "who are you" -> why it won't do, or "" */
export function notOurs(hello) {
  if (!hello.name.toUpperCase().startsWith("ZOOMIES")) return `That FM-1 is running ${hello.name || "something else"}, not Zoomies.`;
  return hello.services.includes("files") ? "" : "That FM-1 has an older Zoomies that can't share creations. Update it first.";
}
