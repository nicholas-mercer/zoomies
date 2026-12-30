/* SPDX-License-Identifier: GPL-3.0-only */
/* A creation, and how everything kept is written down: byte by byte, little end first, with a version, never as a C struct.
 *
 *   a creation  CREATION_BYTES of controls and phrase. What music/music.h's phrase_t leaves out, this leaves out
 *   a file      "ZOOM", version, 0, u16 length, a creation, CRC-32 of all before it. What the companion sends and takes
 *   the boxes   "ZBOX", version, 16, u16 CREATION_BYTES, then for each box a byte (1: something in it) and a creation
 *   your place  "ZSET", version, starts asleep, u16 tried, moods off, 0 0 0, a creation
 *
 * Flash keeps the last two, each in two copies with a CRC-32 of the platform's (base/device/storage.c). Everything read is
 * checked whole, bounds too, before any of it is used. Builds before version 1 kept C structs ("ZM06"): still read. */
#pragma once
#include "../music/music.h"
#include "../sound/sound.h"

#define SAVE_VERSION 4u                  /* the latest there is. 1: as v1.1.0-beta1. 2: the same bytes, with the ways it is played (music.h WAY_*) in the first
                                          * spare one. 3: the same bytes, with the engine that plays it (music.h ENGINE_*) in the second spare one,
                                          * and for the band a mind where the loop was. 4: the same bytes, with the look its vibe had (vibes.h LOOK_*) in the third.
                                          * Each is written as the oldest it can be. A new way is a new bit, not a new version */
#define SAVE_VIBES 9u                    /* what vibe may be: play.h checks it against vibes.h */
#define SAVE_FIRST_VIBES 8u              /* those there were from the start. A later one has no look before the third (vibes.h look_of) */
#define SAVE_LOOKS 3u                    /* and what look */
#define NBOXES 16u
#define CREATION_BYTES 184u
#define FILE_BYTES (8u + CREATION_BYTES + 4u)
#define BOXES_BYTES (8u + NBOXES * (1u + CREATION_BYTES))
#define PLACE_BYTES (12u + CREATION_BYTES)

typedef struct {
    phrase_t ph;
    uint16_t bpm10;
    uint8_t vibe, zoom, key, mood, swing, own;   /* own: tempo, key, mood and swing are the player's, a new vibe leaves them */
    uint8_t look;                        /* which PROFILE of its vibe it was made with (vibes.h). The first is 0, and a loop has no other */
    int8_t octave;
    uint8_t p[NPARAM];
} creation_t;

typedef struct { uint8_t asleep, moods_off; uint16_t tried; } prefs_t;   /* the player's, not a song's */

enum { SAVE_OK, SAVE_SHORT, SAVE_FOREIGN, SAVE_NEWER, SAVE_DAMAGED, SAVE_BOUNDS };      /* why something was not read */

int creation_good(const creation_t *c);
void creation_fresh(creation_t *c, uint32_t feel);       /* the phrase its seed gives, in this feel; who is in bed, and the song, stay */
uint32_t file_write(const creation_t *c, uint8_t *to);   /* FILE_BYTES */
int file_read(const uint8_t *from, uint32_t n, creation_t *c);           /* c is untouched unless SAVE_OK */
uint32_t boxes_write(const creation_t *box, const uint8_t *full, uint8_t *to);
int boxes_read(const uint8_t *from, uint32_t n, creation_t *box, uint8_t *full, const uint8_t *feels);
uint32_t place_write(const creation_t *c, const prefs_t *pr, uint8_t *to);
int place_read(const uint8_t *from, uint32_t n, creation_t *c, prefs_t *pr, const uint8_t *feels);   /* feels: each vibe's, for old saves */
uint32_t save_crc(const uint8_t *p, uint32_t n);         /* zlib's CRC-32 */
