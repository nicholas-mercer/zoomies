// SPDX-License-Identifier: GPL-3.0-only
// The app's own part of the instrument's page (base/tools/build.py, emu_parts_out). It hands over where the sound comes from, ahead of the page's Mute, and
// does nothing with it: only the website's Play page listens (site/js/emu-port.js), and only once somebody asks it to keep the sound.
export function attach({ node, ac }) {
  window.dispatchEvent(new CustomEvent("zoomies-sound", { detail: { node, ac } }));
}
