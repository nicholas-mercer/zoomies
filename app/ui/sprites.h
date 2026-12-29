/* SPDX-License-Identifier: GPL-3.0-only */
/* The household, as pixel art: one character a pixel, 20 x 20. Edit the pictures here.
 * . nothing  b coat  s stripes  o orange patch  i inner ear  e eye  p pupil  n nose  m muzzle  c chest  f feet
 * t tongue  k black patch  l collar  y its bell  u eyelid  w white  r rim: a closed eye
 * l L on Pancake: his bandana, for best; otherwise his bib; on Mr. Pickles, the collar */
#pragma once
#define SPR_W 20
#define SPR_H 20
/* Mr. Guinness: a panther with small curled ears and a white heart on his chest. The lids (u) are not anger, they are his
 * face */
static const char *const SPR_G[SPR_H] = {
    ".b................b.",
    ".bb...bbbbbbbb...bb.",
    ".bib.bbbbbbbbbb.bib.",
    "..biibbbbbbbbbbiib..",
    "..bbbbbbbbbbbbbbbb..",
    "..bbuubbbbbbbbuubb..",
    "..bbepbbbbbbbbpebb..",
    "..bbeebbbnnbbbeebb..",
    "..bbbbbbmnnmbbbbbb..",
    "...bbbbmmmmmmbbbb...",
    "....bbbbmmmmbbbb....",
    "....bbbbbwwbbbbb....",
    "....bbbwwwwwwbbb....",
    "...bbbbbwwwwwbbbb...",
    "...bbbbbbwwwbbbbb...",
    "..bbbbbbbbwbbbbbbb..",
    "..bbbbbbbbbbbbbbbb.b",
    "..bbbbbbbbbwwbbbbb.b",
    "..bbbbbffbbffbbbbbbb",
    "..bbbbbffbbffbbbbbbb",
};
/* and what is inside */
static const char *const SPR_G_SOFT[SPR_H] = {
    ".b................b.",
    ".bb...bbbbbbbb...bb.",
    ".bib.bbbbbbbbbb.bib.",
    "..biibbbbbbbbbbiib..",
    "..bbbbbbbbbbbbbbbb..",
    "..bbbbbbbbbbbbbbbb..",
    "..bbrrbbbbbbbbrrbb..",
    "..brbbrbbnnbbrbbrb..",
    "..bbbbbbmnnmbbbbbb..",
    "...bbbbmmmmmmbbbb...",
    "....bbbbmmmmbbbb....",
    "....bbbbbwwbbbbb....",
    "....bbbwwwwwwbbb....",
    "...bbbbbwwwwwbbbb...",
    "...bbbbbbwwwbbbbb...",
    "..bbbbbbbbwbbbbbbb..",
    "..bbbbbbbbbbbbbbbb.b",
    "..bbbbbbbbbwwbbbbb.b",
    "..bbbbbffbbffbbbbbbb",
    "..bbbbbffbbffbbbbbbb",
};
/* Pancake: big cheeks, a white blaze that leans to one side, a white bib and white mitts */
static const char *const SPR_PANCAKE[SPR_H] = {
    "..b..............b..",
    "..bb............bb..",
    "..bib..........bib..",
    "..biib.sbssbs.biib..",
    "..bbbbssbsbsbsbbbb..",
    ".bbbbbbsbbsbbsbbbbb.",
    ".bbsbbbbbwbbbbbbsbb.",
    ".ssbeebbwwbbbbeebss.",
    ".bbbepbbwwobbbpebbb.",
    ".sbbepbwwnnobbpebbs.",
    ".bbobbbwmmmmmobbobb.",
    "..bbsbbmmwwmmbbsbb..",
    "...bbssssssssssbb...",
    "...sbbllLllLllbbs...",
    "..bbbbwlllLllwbbbb..",
    "..ssbbwwlLllwwbbss..",
    "..bbbbbwwllwwbbbbb.s",
    "..sssbbbwwwwbbbsss.b",
    "..bbbbwwwbbwwwbbbbbs",
    "..bbbbwwwbbwwwbbbbb.",
};
/* and how he looks at you when he is happy, which is mostly */
static const char *const SPR_PANCAKE_LOVE[SPR_H] = {
    "..b..............b..",
    "..bb............bb..",
    "..bib..........bib..",
    "..biib.sbssbs.biib..",
    "..bbbbssbsbsbsbbbb..",
    ".bbbbbbsbbsbbsbbbbb.",
    ".bbsbbbbbwbbbbbbsbb.",
    ".ssbbbbbwwbbbbbbbss.",
    ".bbbkkbbwwobbbkkbbb.",
    ".bbkbbkwwnnobkbbkbb.",
    ".bbobbbwmmmmmobbobb.",
    "..bbsbbmmwwmmbbsbb..",
    "...bbssssssssssbb...",
    "...sbbllLllLllbbs...",
    "..bbbbwlllLllwbbbb..",
    "..ssbbwwlLllwwbbss..",
    "..bbbbbwwllwwbbbbb.s",
    "..sssbbbwwwwbbbsss.b",
    "..bbbbwwwbbwwwbbbbbs",
    "..bbbbwwwbbwwwbbbbb.",
};
/* Zephyr: smaller than the boys, all ears. Lids (u) half down unless something has changed */
static const char *const SPR_ZED[SPR_H] = {
    "....................",
    "...b............b...",
    "...bb..........bb...",
    "...bib........bib...",
    "...biib.bkkb.biib...",
    "...biibbbkkobbiib...",
    "...bbbbskkoobbbbb...",
    "...bbbbskbooobbbb...",
    "...bbuubbboobuubb...",
    "...bbepbbboobpebb...",
    "...bobbbbnnbbboob...",
    "....bobmmmmmmbob....",
    ".....bbmmmmmmbb.....",
    ".....llllyyllll.....",
    "....bbooccccoobb....",
    "....bsbooccoobsb....",
    "....ssbbbccbbbss....",
    "...bbbssbbbbssobb.k.",
    "...sbbbssbbssbobbok.",
    "...bbbbffbbffbbbboo.",
};
/* and her back, for when something has */
static const char *const SPR_ZED_BACK[SPR_H] = {
    "....................",
    "...b............b...",
    "...bb..........bb...",
    "...bbb........bbb...",
    "...bbbb.bkkb.bbbb...",
    "...bbbbbbkkbbbbbb...",
    "...bbbbobkkbbosbb...",
    "...bsbboobkkbbbsb...",
    "...bbsbobbkbbsbbb...",
    "...bbbbbbbkbbbbbb...",
    "...bbbsbbbbbobbbb...",
    "....bbbbbbbbbbbb....",
    ".....bbbbbbbbbb.....",
    ".....llllllllll.....",
    "....bbobbkkbbobb....",
    "....boobskksboob....",
    "...bbobbskksbbobb...",
    "...bsbbosbbsobbsb...",
    "...bboobbbbbbboobb..",
    "..kkookbbbbbbbbbb...",
};

/* running, seen from the side: one body, three pairs of legs. 24 x 14. An 'o' is orange on Zed and coat on the others */
#define RUN_W 24
#define RUN_BODY 10
#define RUN_LEGS 4
#define RUN_H (RUN_BODY + RUN_LEGS)
static const char *const SPR_G_RUN[RUN_BODY] = {
    "bb......................",
    "bb................bb....",
    ".bb..............biibbb.",
    ".bb.............bbbbbbbb",
    "..bb.bbbbbbbbbbbbbbbuubb",
    "...bbbbbbbbbbbbbbbbbepbb",
    "....bbbbbbbbbbbbbbbbbbbn",
    "....bbbbbbbbbbbbbbbbmmmm",
    "....bbbbbbbbbbbbbwwbmmm.",
    "....bbbbbbwwbbbbbwbb....",
};
static const char *const SPR_LEGS[3][RUN_LEGS] = {
    {"...bbbb.........bbbb....", "..bbb.............bbb...", ".bbb...............bbb..", ".ff.................ff.."},
    {"....bbbb.......bbbb.....", "....bb.bb......bb.bb....", "....bb..bb.....bb..bb...", "....ff..ff.....ff..ff..."},
    {"....bbbb......bbbb......", ".....bbbb....bbbb.......", "......bbbb..bbbb........", ".......ff.ffff.ff......."},
};
/* curled up, a cat (stripes and patches where there are any) and the dog: asleep */
#define NAP_W 24
#define NAP_H 11
static const char *const SPR_G_NAP[NAP_H] = {
    ".b......b...............",
    ".bb.bb.bb...............",
    ".bibbbbib...bbbbbbb.....",
    "..bbbbbbb..bbbbbbbbbb...",
    ".bbbbbbbbbbbbbbbbbbbbb..",
    "..brrbbrrbbbbbbbbbbbbbb.",
    "..bbbnnbbbbbbbbbbbbbbbb.",
    "..bbmmmmbbbbbbbbbbbbbbbb",
    "...bbbbbwwbbbbbbbbbbbbbb",
    "..ffbbbbwbbbbbbbbbbbbbb.",
    "..fffbbbbbbbbbbbbbbbbb..",
};
static const char *const SPR_ZED_NAP[NAP_H] = {
    "........................",
    "..b....b................",
    "..bb..bb...ssbssb.......",
    "..bibkbib.bsbbosbsb.....",
    "..bbbkoobbbbsboosbbsb...",
    ".bssbbossbbobbsbboobsb..",
    ".bbbbnnbbobbsboobbsbobb.",
    ".bbmmmmmbblbboobbsbboob.",
    "..bmmmmccllbbssbbbobbsb.",
    ".kkbsbbsbbobbsbbssbbsbb.",
    "..kbbsbboobbsbbbsbbbbb..",
};
static const char *const SPR_ZED_RUN[RUN_BODY] = {
    "kk................b...b.",
    "kb................bb.bb.",
    ".bb..............bbibbib",
    ".bs.............bbbkobbb",
    "..bb.bsobsbosbsoblbbuubb",
    "...bbosbbsoosoosblbbepbb",
    "....bbbsobsoosbbsblbbbbn",
    "....booboobbsobbbbsbmmmm",
    "....bbbsbbbbobbsbbbbmmm.",
    "....bbbbccccccccbbbb....",
};
static const char *const SPR_PANCAKE_RUN[RUN_BODY] = {
    "kk................b...b.",
    "sb................bb.bb.",
    ".ss..............bbibbib",
    ".bb.............bsbsbbbb",
    "..ss.bsbbsbbsbbsbsbbeebb",
    "...bbbsbbsbbsbbssbbbepww",
    "....bbsbbsbbsbbsbbsbbbwn",
    "....bbsbbsbbsbbbsblmmmmm",
    "....bbbbbbbbbbbblLwwmmm.",
    "....oowwwwwwoobbwlwb....",
};
/* asleep on his back, all belly: the paws, two ways, and the rest of him */
#define KNEAD 4
static const char *const SPR_PANCAKE_PAWS[2][KNEAD] = {
    {"........................", ".........ww......ww.....",
     ".........bb......bb.....", "..b...b..sbb....bbs....."},
    {".................ww.....", ".................bb.....",
     ".........ww......bb.....", "..b...b..sbb....bbs....."},
};
static const char *const SPR_PANCAKE_NAP[NAP_H - KNEAD] = {
    "..bb.bbb.bbwwwwwwbbb....",
    ".bbsbsbbbbwwowwoowwbb...",
    ".bbbbbbbbwwooowwooowwbb.",
    ".bkkbwbkkbwwwoowwwowwbsb",
    ".bbbwwnbbbsbbwwwwbbsbbsb",
    ".bommmmbbbsbbsbbsbbsbbb.",
    "wwwbwwbbsbbsbbsbbsbbbb.k",
};
/* Mr. Pickles: seventy pounds at ten months, so he gets pictures of his own size. A white blaze, one ear that never decided,
 * a purple and pink collar, freckles on his chest. The tail wags (two ways); asleep, he runs (two ways) */
#define DOG_W 26
#define DOG_H 24
#define DOG_TAIL 4
static const char *const SPR_PICKLES[DOG_H - DOG_TAIL] = {
    "...................bbb....",
    "....bbb...bbbbbb..bbibb...",
    "..bbbbbbbbbbbbbbbbbbiib...",
    ".bbbbibbbbbbwwbbbbbbbbb...",
    ".bbbibbbbbbbwwbbbbbbbbb...",
    ".bb.bbbbbbbbwwbbbbbbbb....",
    ".bb..bbbeebbwwbbeebbb.....",
    ".bb..bbbepbwwwwbpebbb.....",
    ".b...bbbepbwwwwbpebbb.....",
    ".....bbbbbwwwwwwbbbbb.....",
    ".....bbbbwwnnnnwwbbbb.....",
    ".....bbbbwmnnnnmwbbbb.....",
    "......bbbmmmnnmmmbbb......",
    "......bbbmmkkkkmmbbb......",
    ".......bbwwwttwwwbb.......",
    "......lllllLLyLLlllll.....",
    ".....bbbwwwwwwwwwwbbb.....",
    ".....bbbbwwwswwwwbbbb.....",
    "....bbbbbwwwwwswwbbbbb....",
    "....bbbbbbwwwwwwbbbbbb....",
};
static const char *const SPR_PICKLES_TAIL[2][DOG_TAIL] = {
    {"....bbbbbbbwwwwbbbbbbb...w",
     "....bbbbbbbbbbbbbbbbbb..b.",
     "...bbbbbffbbbbffbbbbbbbb..",
     "...bbbbffffbbffffbbbbbb..."},
    {"....bbbbbbbwwwwbbbbbbb....",
     "....bbbbbbbbbbbbbbbbbb....",
     "...bbbbbffbbbbffbbbbbbbbbw",
     "...bbbbffffbbffffbbbbbb..."},
};
#define LAP_W 30
#define LAP_H 16
#define LAP_LEGS 4
static const char *const SPR_PICKLES_RUN[LAP_H - LAP_LEGS] = {
    "......................bbbb....",
    "w....................bbbbbbb..",
    "bb................bbbbbbbbbwb.",
    ".bb..............bbibbbeebwww.",
    "..bb............bbbibbbepwwwnn",
    "...bbbbbbbbbbbbb.bbbbbbbbwwmnn",
    "...bbbbbbbbbbbbbbllbbbbbmmmmmm",
    "...bbbbbbbbbbbbbbbllwbbbmmkkk.",
    "...bbbbbbbbbbbbbbbbLLwwwttt...",
    "...bbbbbbbbbbbbbbbbwwwww.tt...",
    "...bbbbbbbbbbbbbbbwwwwb.......",
    "...bbbbbbbwwwwwwwbwwwbb.......",
};
static const char *const SPR_PICKLES_LEGS[3][LAP_LEGS] = {
    {"..bbbb............bbbbb.......",
     ".bbb................bbbb......",
     "bbb..................bbbb.....",
     "ff.....................fff...."},
    {"...bbbbb.........bbbbb........",
     "...bbb.bb........bb.bb........",
     "...bb...bb......bb...bb.......",
     "...ff...ff......ff...ff......."},
    {"....bbbbb.......bbbbb.........",
     "......bbbb....bbbbb...........",
     "........bbb..bbb..............",
     ".........fff.fff.............."},
};
#define FLOP_W 32
#define FLOP_H 12
static const char *const SPR_PICKLES_NAP[FLOP_H - 1] = {
    "............bbbbbbbb............",
    ".........bbbbbbbbbbbbbbb........",
    "..bbbbb.bbbbbbbbbbbbbbbbbb......",
    ".bbbbbbbllbbbbbbbbbbbbbbbbb.....",
    ".bibbbbbbllbbbbbbbbbbbbbbbbb....",
    "bbiibbbbbbllbbbbbbbbbbbbbbbbb...",
    "bbibbrrbbbbLLwbbbbbbbbbbbbbbbb..",
    ".bbbwbbbbbbLLwwbbbbbbbbwwbbbbbb.",
    "..bwwwbbbbbwwwwwbbbbbwwwwbbbbbb.",
    ".nnwwwmmmbwwwwwbbbbbwwwwwbbbbbbw",
    ".nnwmmmmttwwbbbbbbb....bbbbbbb.b",
};
static const char *const SPR_PICKLES_KICK[2][1] = {
    {"..mmmmm.ttffbbbbb.....ffffbbb..."},
    {"..mmmmm.tt.ffbbbbb...ffffbbbb..."},
};
