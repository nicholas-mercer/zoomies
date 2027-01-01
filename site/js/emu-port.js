// SPDX-License-Identifier: GPL-3.0-only
// Inside the instrument's frame (site/build.py adds it to emu/index.html). Once it is switched on, the page around it gets its USB
// MIDI as a port pair, shaped like Web MIDI's. Straight from this frame and no other: with several open there is no mixing them up.
import { toDevice, fromDevice } from "./parts/midi.js";

// what is for later goes behind a flap: nothing is taken away, and whatever fm1-base's page does with these it goes on doing
function tidy() {
  const byId = (id) => document.getElementById(id);
  const keys = byId("shortcuts").closest("label"), tools = [byId("cpu"), byId("session"), byId("session-why"), byId("reset"), byId("reset-why")];
  const more = document.createElement("details");
  more.className = "speak";
  more.innerHTML = `<summary><h2>Keyboard and tools</h2></summary>
    <p>Click the panel once, then play from your keyboard: Q to I and A to K are the white keys, 1 to 0 and the minus key are the black ones. P is PLAY, O is REC,
    Z and X change octave, Escape is HOME. The up and down arrows turn SELECT.</p>
    <p class="row"></p>
    <p class="ports">MIDI ports lets your other instruments play this one, and the other way round. Your browser will ask first.</p>
    <p>Copy session puts what you just played on the clipboard as a script, which helps when you report a problem. Factory reset clears your boxes and
    everything else Zoomies has saved in this browser, and can't be undone.</p><p class="row"></p>`;
  const [first, second] = more.querySelectorAll(".row");
  first.append(keys);
  second.append(...tools.slice(1), tools[0]);
  second.classList.add("bar");
  // (the MIDI part adds its button to the bar when the instrument is switched on)
  const bar = byId("mute").closest(".bar"), ports = more.querySelector(".ports");
  new MutationObserver((_, me) => {
    const midi = bar.querySelector(".midi");
    if (midi) { me.disconnect(); ports.after(midi); ports.hidden = false; }
  }).observe(bar, { childList: true });
  ports.hidden = true;
  byId("speak").after(more);
  document.querySelector(".turn").textContent = "The panel is wider than your phone. Slide it sideways by its screen or the grey between the buttons, or turn your phone for bigger controls.";
}
try { tidy(); } catch (e) { console.warn("the instrument's page has changed; its tools stay where they are", e); }

if (parent === self) {
  location.replace("../play/");              // (on its own it would share its boxes with a copy on the Play page)
} else {
  const ears = new Set();
  const input = { name: "Zoomies", state: "connected",
    addEventListener: (t, f) => t === "midimessage" && ears.add(f), removeEventListener: (t, f) => ears.delete(f) };
  const output = { name: "Zoomies", state: "connected", send: (data) => toDevice(data) };
  fromDevice((data) => { for (const f of ears) f({ data }); });
  // What it answers this page is this page's. Out of a MIDI port that somebody picked, to an FM-1, the answers would be questions, and the two would
  // go on answering each other for good. Notes, the clock and any other SysEx go out as before. (The framing: base/docs/COMPANION.md)
  if (self.MIDIOutput) {
    const { send } = MIDIOutput.prototype;
    MIDIOutput.prototype.send = function (data, ...when) {
      if (!(data[0] === 0xf0 && data[1] === 0 && data[2] === 0x32)) send.call(this, data, ...when);
    };
  }
  // fm1-base's page writes what is kept to localStorage, and says nothing if it can't. So it's looked at afterwards, and the page around is told
  const keep = window.saveStore;
  window.saveStore = (store) => {
    keep(store);
    let ok = false;
    try {
      const there = JSON.parse(localStorage.getItem("zoomies-emu-store"));
      ok = Object.entries(store).every(([k, bytes]) => atob(there[k]) === String.fromCharCode(...bytes));
    } catch { /* it isn't there */ }
    parent.dispatchEvent(new CustomEvent("zoomies-kept", { detail: { ok } }));
  };
  // where the sound comes from (app/web/emu/app.js), for keeping it. Nothing listens to it until somebody asks the page to
  let sound = null;
  addEventListener("zoomies-sound", (e) => { sound = e.detail; });
  // how the instrument says it is (app/web/emu/app_worklet.js), as it came: only the Play page's bridge reads it (site/js/bridge.js), and only while it asks
  addEventListener("zoomies-now", (e) => parent.dispatchEvent(new CustomEvent("zoomies-now", { detail: e.detail })));
  const start = document.getElementById("start");
  new MutationObserver((_, me) => {
    if (!start.hidden) return;
    me.disconnect();
    parent.dispatchEvent(new CustomEvent("zoomies-on", { detail: { input, output, sound } }));
  }).observe(start, { attributes: true, attributeFilter: ["hidden"] });
  addEventListener("pagehide", () => { input.state = output.state = "disconnected"; });
}
