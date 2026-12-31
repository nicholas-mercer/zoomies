// SPDX-License-Identifier: GPL-3.0-only
// Keeping the sound: the last two minutes of what the browser's Zoomies played, and a WAV of them. It listens beside the instrument and is in nobody's way: if any
// of this fails, the music goes on. Nothing here starts by itself, is written anywhere, or leaves the page. (docs/keep-the-sound/README.md)
export const SECONDS = 120;
const BLOCK = 4096, BUFFERS = 64;                        // frames in one, and how many go round: a megabyte, or six seconds of a page too busy to listen

/** The last so many frames, going round in one piece of memory that is set aside once. Frames are counted on the audio clock, from the first one it is given */
export class Take {
  constructor(rate, seconds = SECONDS) {
    this.rate = rate;
    this.room = Math.round(rate * seconds);
    this.pcm = new Int16Array(this.room * 2);            // left, right, left, right. (Low byte first, as a WAV wants it: so is every browser's machine)
    this.first = null;                                   // the clock at the first frame ever
    this.end = 0;                                        // frames since then
    this.holes = [];                                     // [at, frames] that never arrived and are silence here
    this.waits = [];                                     // where the browser paused the sound, and the music with it
    this.louds = [];                                     // [at, samples] past full, a buffer at a time
  }
  get frames() { return Math.min(this.end, this.room); }
  get seconds() { return this.frames / this.rate; }
  write(pcm) {
    let n = pcm.length / 2;
    if (n > this.room) { this.end += n - this.room; pcm = pcm.subarray((n - this.room) * 2); n = this.room; }
    const at = this.end % this.room, one = Math.min(n, this.room - at);
    this.pcm.set(pcm.subarray(0, one * 2), at * 2);
    this.pcm.set(pcm.subarray(one * 2), 0);
    this.end += n;
    const old = this.end - this.room;                    // what has gone round has no holes to tell of
    while (this.holes.length && this.holes[0][0] + this.holes[0][1] <= old) this.holes.shift();
    while (this.waits.length && this.waits[0] <= old) this.waits.shift();
    while (this.louds.length && this.louds[0][0] <= old) this.louds.shift();
  }
  /** up to this frame of the clock: what is missing is silence of the same length, and is remembered */
  upTo(clock) {
    if (this.first === null) this.first = clock;
    const n = clock - this.first - this.end;
    if (n <= 0) return;
    this.holes.push([this.end, n]);
    if (n >= this.room) { this.pcm.fill(0); this.end += n; this.write(this.pcm.subarray(0, 0)); return; }
    const at = this.end % this.room, one = Math.min(n, this.room - at);
    this.pcm.fill(0, at * 2, (at + one) * 2);
    this.pcm.fill(0, 0, (n - one) * 2);
    this.end += n;
  }
  add({ pcm, from, n, loud }) {
    this.upTo(from);
    this.write(new Int16Array(pcm, 0, n * 2));
    if (loud) this.louds.push([this.end, loud]);
  }
  /** a pause of the whole context: its clock stands still and so does the instrument, so the music joins up again without a seam */
  wait() { if (this.first !== null && this.waits.at(-1) !== this.end) this.waits.push(this.end); }
  /** What there is now, oldest first, as pieces of the ring itself: use them before anything else is written */
  pieces() {
    const n = this.frames, at = this.end % this.room;
    return n < this.room ? [this.pcm.subarray(0, n * 2)] : [this.pcm.subarray(at * 2), this.pcm.subarray(0, at * 2)];
  }
  /** a WAV of it. A Blob copies its parts as it is made, so the ring can go on at once, and there is never a third copy */
  wav() {
    const old = this.end - this.frames, sum = (l) => l.reduce((n, x) => n + x[1], 0);
    return { frames: this.frames, seconds: this.seconds, rate: this.rate, silent: this.pieces().every((p) => p.every((x) => !x)),
      holes: this.holes.length, missing: sum(this.holes.map(([at, n]) => [at, n - Math.max(0, old - at)])), waits: this.waits.length, loud: sum(this.louds),
      file: new Blob([header(this.frames, this.rate), ...this.pieces()], { type: "audio/wav" }) };
  }
}

/** The 44 bytes in front of 16-bit stereo */
export function header(frames, rate) {
  const h = new DataView(new ArrayBuffer(44)), word = (at, s) => { for (let i = 0; i < 4; i++) h.setUint8(at + i, s.charCodeAt(i)); };
  word(0, "RIFF"); h.setUint32(4, 36 + frames * 4, true); word(8, "WAVE");
  word(12, "fmt "); h.setUint32(16, 16, true); h.setUint16(20, 1, true); h.setUint16(22, 2, true);        // plain PCM, two channels
  h.setUint32(24, rate, true); h.setUint32(28, rate * 4, true); h.setUint16(32, 4, true); h.setUint16(34, 16, true);
  word(36, "data"); h.setUint32(40, frames * 4, true);
  return h.buffer;
}

/** "42 seconds", "1 minute 5 seconds": whole ones, never more than there are */
export function howLong(seconds) {
  const s = Math.floor(seconds + 1e-6), m = Math.floor(s / 60), of = (n, what) => `${n} ${what}${n === 1 ? "" : "s"}`;
  return !s ? "less than a second" : [m && of(m, "minute"), s % 60 && of(s % 60, "second")].filter(Boolean).join(" ");
}

/** Listening to one instrument, from open() to stop(). Afterwards its take is still there, for as long as somebody holds on to this */
export class Keeper {
  constructor(sound, ended, seconds = SECONDS) {
    Object.assign(this, { node: sound.node, ac: sound.ac, ended, tap: null, going: false, flushes: new Map(), asked: 0 });
    this.take = new Take(this.ac.sampleRate, seconds);     // (throws if there isn't the memory)
    this.moved = () => {
      if (this.ac.state === "closed") this.stop("closed");
      else if (this.ac.state !== "running") this.take.wait();
    };
  }
  get paused() { return this.going && this.ac.state !== "running"; }
  /** The instrument's own connections stay as they are: this is one more beside them */
  async open(still = () => true) {
    await this.ac.audioWorklet.addModule(new URL("./keep-worklet.js", import.meta.url).href);
    if (!still()) return false;
    // (the instrument's window has its own AudioWorkletNode, and an AudioContext wants the one from its own window)
    const Node = this.node.constructor;
    const tap = this.tap = new Node(this.ac, "zoomies-keep", { numberOfInputs: 1, numberOfOutputs: 1, outputChannelCount: [1], channelCount: 2, channelCountMode: "explicit" });
    tap.port.onmessage = ({ data }) => this.heard(data);
    tap.onprocessorerror = () => this.stop("error");       // (not addEventListener: Chrome before 159 tells only this one)
    for (let i = 0; i < BUFFERS; i++) this.give(new ArrayBuffer(BLOCK * 4));
    this.going = true;
    try {
      tap.connect(this.ac.destination);                  // silence, so that every browser has a reason to run it
      this.node.connect(tap);
    } catch (e) { this.stop(); throw e; }
    this.ac.addEventListener("statechange", this.moved);
    return true;
  }
  give(b) { this.tap.port.postMessage({ take: b }, [b]); }
  heard(m) {
    if (!this.going) return;
    if (m.pcm) { this.take.add(m); this.give(m.pcm); }
    if (m.flushed) { if (this.take.first !== null) this.take.upTo(m.end); this.flushes.get(m.flushed)?.(); }
  }
  /** Everything up to now. A paused audio thread may not answer: then all but the last tenth of a second is here already */
  async wav() {
    if (this.going) {
      const id = ++this.asked;
      await new Promise((ok) => { this.flushes.set(id, ok); this.tap.port.postMessage({ flush: id }); setTimeout(ok, 500); });
      this.flushes.delete(id);
    }
    return this.take.wav();
  }
  stop(why = "") {
    if (!this.going) return;
    this.going = false;
    this.ac.removeEventListener("statechange", this.moved);
    // (the instrument's window may be gone already, and then so are these)
    for (const f of [() => this.node.disconnect(this.tap), () => this.tap.disconnect(), () => this.tap.port.postMessage({ stop: true })]) try { f(); } catch { /* it is */ }
    this.node = this.tap = null;
    for (const f of this.flushes.values()) f();
    if (why && this.ended) this.ended(why);
  }
}
