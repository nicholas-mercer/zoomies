// SPDX-License-Identifier: GPL-3.0-only
// The list of what's on a long page: folded away on a phone, where it would be most of the screen, and it marks where you are. Without
// this it is simply open.
const index = document.querySelector(".index");
if (index) {
  if (matchMedia("(max-width: 61.99rem)").matches) index.open = false;
  const links = new Map([...index.querySelectorAll("a")].map((a) => [a.hash.slice(1), a]));
  const heads = [...links.keys()].map((id) => document.getElementById(id));
  let due = 0;
  const mark = () => {
    due = 0;
    const last = innerHeight + scrollY > document.documentElement.scrollHeight - 4;
    const at = last ? heads.at(-1) : heads.filter((h) => h.getBoundingClientRect().top < innerHeight / 3).at(-1);
    for (const [id, a] of links) if (at && id === at.id) a.setAttribute("aria-current", "true"); else a.removeAttribute("aria-current");
  };
  addEventListener("scroll", () => { due ||= requestAnimationFrame(mark); }, { passive: true });
  mark();
}
