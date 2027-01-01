// SPDX-License-Identifier: GPL-3.0-only
// The listener on the audio thread, there only while somebody keeps the sound (keep.js). It turns what it hears into 16 bits and hands it to the page 4,096
// frames at a time, in buffers the page gave it and gives back. It makes none of its own, never waits, and its own output stays silent.

/** One sample as the file has it: not a number is 0, held to -1..1, times 32767, rounded with halves away from zero */
function to16(x) {
  if (!(x > -1)) return x <= -1 ? -32767 : 0;            // (NaN is neither)
  if (x >= 1) return 32767;
  return x < 0 ? -Math.floor(0.5 - x * 32767) : Math.floor(x * 32767 + 0.5);
}

class Keep extends AudioWorkletProcessor {
  constructor() {
    super();
    this.free = [];                                      // empty buffers, left and right in turn
    this.now = null;                                     // the one being filled
    this.from = this.n = this.next = this.loud = 0;      // its first frame on the context's clock, how many are in it, the frame due next, samples past full
    this.on = true;
    this.heard = false;                                  // whether the instrument's wire has reached here yet
    this.port.onmessage = ({ data: m }) => {
      if (m.take) this.free.push(new Int16Array(m.take));
      if (m.flush) { this.give(); this.port.postMessage({ flushed: m.flush, end: this.next }); }
      if (m.stop) { this.on = false; this.free = []; this.now = null; }
    };
  }
  give() {
    if (!this.now || !this.n) return;
    const b = this.now.buffer;
    this.port.postMessage({ pcm: b, from: this.from, n: this.n, loud: this.loud }, [b]);
    this.now = null;
    this.n = this.loud = 0;
  }
  process(inputs, outputs) {
    if (!this.on) return false;
    const n = outputs[0][0].length, l = inputs[0][0], r = inputs[0][1] || l;      // (nothing coming in at all is silence)
    // .. but not before anything ever has. This runs from the moment it is made, and the page connects the instrument to it a moment later (keep.js open(): two calls,
    // and a busy page can be slow between them). What came before that is not silence the instrument played: the take begins with the first frame that arrived
    if (!this.heard && !l) return true;
    this.heard = true;
    if (currentFrame !== this.next) this.give();         // never joined over a hole: the page sees where the next one begins
    this.next = currentFrame + n;
    for (let i = 0; i < n; i++) {
      if (!this.now) {
        // None left: the page has been busy for seconds. These frames are lost, and the next buffer's first frame says how many
        if (!(this.now = this.free.pop() || null)) return true;
        this.from = currentFrame + i;
      }
      const a = l ? l[i] : 0, b = r ? r[i] : 0, at = this.n * 2;
      if (a > 1 || a < -1) this.loud++;
      if (b > 1 || b < -1) this.loud++;
      this.now[at] = to16(a);
      this.now[at + 1] = to16(b);
      if (++this.n * 2 === this.now.length) this.give();
    }
    return true;
  }
}
registerProcessor("zoomies-keep", Keep);
