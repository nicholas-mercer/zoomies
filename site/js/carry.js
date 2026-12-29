// SPDX-License-Identifier: GPL-3.0-only
// Carrying creations to and from a Zoomies: the one in this browser, or an FM-1 on USB. Both answer the same protocol
// (base/docs/COMPANION.md) through the same client (companion.js), so there is one way of doing it. File 0 is what is playing, 1 to
// 16 the boxes. Zoomies checks a creation whole before it touches anything, and answers for a box only once it is kept.
import { Companion, CompanionError, crc32 } from "../companion/companion.js";
import { look } from "./look.js";

export const BOXES = 16;
export class CarryError extends Error {
  constructor(code, msg) { super(msg); this.code = code; }
}

export class Zoomies {
  /** a MIDI port pair, Web MIDI's or the browser's own Zoomies'. what: how to call it in a sentence ("your FM-1") */
  constructor(input, output, what, { timeout = 2500, tries = 2 } = {}) {
    this.input = input;
    this.output = output;
    this.what = what;
    this.c = new Companion(input, output, { timeout, tries });
  }
  close() { this.c.close(); }
  get gone() { return this.input.state === "disconnected" || this.output.state === "disconnected"; }

  async run(job) {
    if (this.gone) throw new CarryError("gone", `${cap(this.what)} isn't there any more.`);
    try {
      return await job();
    } catch (e) {
      if (e instanceof CarryError) throw e;
      if (this.gone) throw new CarryError("gone", `${cap(this.what)} disconnected.`);
      if (e instanceof CompanionError && e.code === "silent") throw new CarryError("silent", `${cap(this.what)} stopped answering.`);
      if (e instanceof CompanionError && e.code === "busy") throw new CarryError("busy", `${cap(this.what)} is busy. Give it a moment and try again.`);
      if (e instanceof CompanionError && /out of order/.test(e.message))        // asked twice: the first answer got lost
        throw new CarryError("unsure", `An answer from ${this.what} got lost on the way.`);
      throw new CarryError("failed", `${cap(this.what)} turned it down.`);
    }
  }
  async open(i) {
    const it = await look(await this.c.read(i));
    if (!it.ok) throw new CarryError("unread", `What came back couldn't be read. ${it.why}`);
    return it;
  }
  playing() { return this.run(() => this.open(0)); }

  /** the sixteen: null an empty one, else what is in it */
  boxes() {
    return this.run(async () => {
      const files = await this.c.files(), out = [];
      if (files.length !== BOXES + 1) throw new CarryError("failed", `${cap(this.what)} doesn't have boxes this page can read.`);
      for (const f of files.slice(1)) out.push(f.size ? await this.open(f.index) : null);
      return out;
    });
  }
  async crcOf(i) {
    const f = (await this.c.files())[i];
    return f && f.size ? (await this.c.sum(i)).crc : null;
  }

  /** on now, in place of what is playing. HOME, held, undoes it over there */
  play(it) {
    return this.run(async () => {
      try {
        await this.c.write(0, it.bytes);
      } catch (e) {
        // asked twice because the first answer got lost? Then the second says no, though it is playing
        if (await this.c.sum(0).then((s) => s.crc === crc32(it.bytes), () => false)) return;
        throw e;
      }
    });
  }
  /** into box k (0..15). was: what the player was told is in it (null: empty); if it is not that any more, nothing is done */
  pack(k, it, was) {
    return this.run(async () => {
      const crc = crc32(it.bytes);
      if (await this.crcOf(k + 1) !== (was ? crc32(was.bytes) : null))
        throw new CarryError("changed", `Box ${k + 1} has changed since you looked, so it was left alone.`);
      let no = null;
      try { await this.c.write(k + 1, it.bytes); } catch (e) { no = e; }
      if (await this.crcOf(k + 1) !== crc) throw no || new CarryError("failed", `${cap(this.what)} didn't keep it.`);
    });
  }
}
export const cap = (s) => s[0].toUpperCase() + s.slice(1);

/** an answer to "who are you" -> why it won't do, or "" */
export function notOurs(hello) {
  if (!hello.name.toUpperCase().startsWith("ZOOMIES")) return `That FM-1 is running ${hello.name || "something else"}, not Zoomies.`;
  return hello.services.includes("files") ? "" : "That FM-1 has an older Zoomies that can't share creations. Update it first.";
}
