/* SPDX-License-Identifier: GPL-3.0-only */
/* The household, as pixel art: one character a pixel, 20 x 20. Edit the pictures here.
 * . nothing  b coat  s stripes  o orange patch  i inner ear  e eye  p pupil  n nose  m muzzle  c chest  f feet
 * t tongue */
#pragma once
#define SPR_W 20
#define SPR_H 20
static const char *const SPR_G[SPR_H] = {
    "..b..............b..",
    "..bb............bb..",
    "..bib..........bib..",
    "..biib.bbbbbb.biib..",
    "..bbbbbbbbbbbbbbbb..",
    ".bbbbbbbbbbbbbbbbbb.",
    ".bbbbbbbbbbbbbbbbbb.",
    ".bbbeebbbbbbbbeebbb.",
    ".bbbepbbbbbbbbpebbb.",
    ".bbbeebbbnnbbbeebbb.",
    "..bbbbbbmmmmbbbbbb..",
    "...bbbbbbmmbbbbbb...",
    "....bbbbbbbbbbbb....",
    "...bbbbbbbbbbbbbb...",
    "..bbbbbbccccbbbbbb..",
    "..bbbbbbccccbbbbbb..",
    "..bbbbbbbccbbbbbbb.b",
    "..bbbbbbbbbbbbbbbb.b",
    "..bbbbbffbbffbbbbbbb",
    "..bbbbbffbbffbbbbbbb",
};
static const char *const SPR_PANCAKE[SPR_H] = {
    "..b..............b..",
    "..bb............bb..",
    "..bib..........bib..",
    "..biib.bbssbb.biib..",
    "..bbbbbsbssbsbbbbb..",
    ".bbbbbbsbssbsbbbbbb.",
    ".bbbbbbbbbbbbbbbbbb.",
    ".ssbeebbbbbbbbeebss.",
    ".bbbepbbbbbbbbpebbb.",
    ".ssbeebbbnnbbbeebss.",
    "..bbbbbbmmmmbbbbbb..",
    "...bbbbbbmmbbbbbb...",
    "....bbbbbbbbbbbb....",
    "...ssbbbbbbbbbbss...",
    "..bbbbbbccccbbbbbb..",
    "..sssbbbccccbbbsss..",
    "..bbbbbbbccbbbbbbb.b",
    "..sssbbbbbbbbbbsss.b",
    "..bbbbbffbbffbbbbbbb",
    "..bbbbbffbbffbbbbbbb",
};
static const char *const SPR_ZED[SPR_H] = {
    "..b..............b..",
    "..bb............bb..",
    "..bib..........bib..",
    "..biib.bbbboo.oiio..",
    "..bbbbbsbbbooooooo..",
    ".bbbbbbsbssbooooooo.",
    ".bbbbbbbbbbbboooooo.",
    ".ssbeebbbbbbbbeeooo.",
    ".bbbepbbbbbbbbpebbb.",
    ".ssbeebbbnnbbbeebss.",
    "..booobbmmmmbbbbbb..",
    "...oooobbmmbbbbbb...",
    "....bbbbbbbbbbbb....",
    "...bbbbbbbbbooooo...",
    "..bbbbbbccccbooooo..",
    "..sssbbbccccbboooo..",
    "..bbbbbbbccbbbbbbb.b",
    "..ssbbbbbbbbbbbbss.b",
    "..oooobffbbffbbbbbbb",
    "..oooobffbbffbbbbbbb",
};
static const char *const SPR_PICKLES[SPR_H] = {
    "....................",
    "....................",
    "...bbbbbbbbbbbbbb...",
    "bb.bbbbbbbbbbbbbb.bb",
    "bbbbbbbbbbbbbbbbbbbb",
    "bbbbbbbbbbbbbbbbbbbb",
    "ibbbbbbbbbbbbbbbbbbi",
    "ibbbeebbbbbbbbeebbbi",
    ".bbbepbbmmmmbbpebbb.",
    "..bbbbmmmnnmmmbbbb..",
    "..bbbmmmnnnnmmmbbb..",
    "..bbbmmmmmmmmmmbbb..",
    "...bbbmmttttmmbbb...",
    "..bbbbbbttttbbbbbb..",
    ".bbbbbbccccccbbbbbb.",
    ".bbbbbbccccccbbbbbb.",
    ".bbbbbbbccccbbbbbbb.",
    ".bbbbbbbbccbbbbbbbb.",
    ".bbbbbffbbbbffbbbbb.",
    ".bbbbbffbbbbffbbbbb.",
};

/* running, seen from the side: one body, three pairs of legs. 24 x 14. An 'o' is orange on Zed and coat on the others */
#define RUN_W 24
#define RUN_BODY 10
#define RUN_LEGS 4
#define RUN_H (RUN_BODY + RUN_LEGS)
static const char *const SPR_RUN[RUN_BODY] = {
    "bb................b...b.",
    "sb................bb.bb.",
    ".bb..............bbibbib",
    ".sb.............bbbbbbbb",
    "..bb.bbsbbsbbsobbbooeebb",
    "...bbbbsbbsoosoobbbbepbb",
    "....bbbsbbsoosbbbsbbbbbn",
    "....bbbbbbbbbbbbbbsbmmmm",
    "....bbbbbbbbbbbbbbbbmmm.",
    "....bbbbccccccccbbbb....",
};
static const char *const SPR_LEGS[3][RUN_LEGS] = {
    {"...bbbb.........bbbb....", "..bbb.............bbb...", ".bbb...............bbb..", ".ff.................ff.."},
    {"....bbbb.......bbbb.....", "....bb.bb......bb.bb....", "....bb..bb.....bb..bb...", "....ff..ff.....ff..ff..."},
    {"....bbbb......bbbb......", ".....bbbb....bbbb.......", "......bbbb..bbbb........", ".......ff.ffff.ff......."},
};
/* and the dog, who shares the legs */
static const char *const SPR_DOG[RUN_BODY] = {
    "................bbbbbb..",
    "...............bbbbbbbb.",
    "b..............ibbeebbbb",
    "bb.............ibbepbbbn",
    ".bbbbbbbbbbbbbbibbbmmmmm",
    "..bbbbbbbbbbbbbbbbbmmmmm",
    "..bbbbbbbbbbbbbbbbbmttm.",
    "..bbbbbbbbbbbbbbbbb.tt..",
    "..bbbbbbbbbbbbbbbcc.....",
    "..bbbbbbbbbbbbbccc......",
};
/* curled up, a cat (stripes and patches where there are any) and the dog: asleep */
#define NAP_W 24
#define NAP_H 11
static const char *const SPR_NAP[NAP_H] = {
    "..b.....b...............",
    "..bb...bb...............",
    "..bib.bib..bbsbbsbbb....",
    "..bbbbbbb.bbbsbbsbbsbb..",
    ".bbbbbbbbbbbbbbbbbbsbbb.",
    ".beebbbeebbboobbbbbbbbb.",
    ".bbbbnbbbbbooooobbbbbbbb",
    ".bbmmmmmbbbbooobbbbbbbbb",
    "..bbmmmbbccbbbbbbbbbbsbb",
    "..ffbbbbffccbbbbbbbssbb.",
    "..ffbbbbffbbbbsbbsbbbb..",
};
static const char *const SPR_DOG_NAP[NAP_H] = {
    "..........bbbbbbbb......",
    "..bbbbbb.bbbbbbbbbbbb...",
    ".ibbbbbbibbbbbbbbbbbbb..",
    ".ibeebeebibbbbbbbbbbbbb.",
    ".ibbbbbbbibbbbbbbbbbbbb.",
    ".ibbmmmbbibbbbbbbbbbbbbb",
    "..bmnnnmbbbbbbbbbbbbbbbb",
    "..mmmmmmmccbbbbbbbbbbbbb",
    "..mmmttmmcccbbbbbbbbbb.b",
    "....fftffffccbbbbbffff..",
    "....fffffffbbbbbbbffff..",
};
