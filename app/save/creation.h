/* SPDX-License-Identifier: GPL-3.0-only */
/* A creation, and how everything kept is written down: byte by byte, little end first, with a version, never as a C struct.
 *
 *   a creation  CREATION_BYTES of controls and patterns: all of music/music.h's phrase_t. What that leaves out, this leaves out
 *   a file      "ZOOM", version, engine, u16 length, a creation, CRC-32 of all before it. What the companion sends and takes
 *   the boxes   "ZBOX", version, 16, u16 CREATION_BYTES, then for each box a byte (1: something in it) and a creation. An empty one is all zeros
 *   your place  "ZSET", version, starts asleep, u16 tried, moods off, engine, 0 0, a creation
 *   a sound note "ZSND", 1, engine, u16 36, place, flags, 0 0, u32 CRC-32 of the sound it is to replace, the SOUND_KNOBS sound knobs, CRC-32 of all before it.
 *               Never kept anywhere: a computer's request to change the sound of what is playing and nothing else (docs/contracts/sound-only.md)
 *
 * Flash keeps the last two, each in two copies with a CRC-32 of the platform's (base/device/storage.c). Everything read is checked whole, bounds too,
 * before any of it is used, and what is not ours to read is called what it is: from an older Zoomies, from a later one, damaged, or not ours at all.
 *
 * This is version 5, and there is no other. Versions 1 to 4 (to 1.3.0-beta1) held tunes that this engine cannot play, and are not opened. */
#pragma once
#include "../music/music.h"
#include "../sound/sound.h"

#define SAVE_VERSION 5u
#define SAVE_ENGINE 3u                   /* four patterns. 1 and 2 were the loop and the living band */
#define SAVE_VIBES 9u                    /* what vibe may be: play.h checks it against vibes.h */
#define NBOXES 16u
#define CREATION_BYTES 238u              /* the most there is room for: sixteen of them in one object of flash (3840) */
#define FILE_BYTES (8u + CREATION_BYTES + 4u)
#define BOXES_BYTES (8u + NBOXES * (1u + CREATION_BYTES))
#define PLACE_BYTES (12u + CREATION_BYTES)

typedef struct {
    phrase_t ph;
    uint16_t bpm10;
    uint8_t vibe, zoom, key, mood, swing, own;   /* own: tempo, key, mood and swing are the player's, a new vibe leaves them */
    int8_t octave;
    uint8_t p[NPARAM];
} creation_t;

enum { NOTES_JACK, NOTES_ALL, NOTES_NONE, NNOTES_IN };  /* whose notes from outside are yarn: play.h */
typedef struct { uint8_t asleep, moods_off, notes; uint16_t tried; } prefs_t;   /* the player's, not a song's */

enum { SAVE_OK, SAVE_SHORT, SAVE_FOREIGN, SAVE_NEWER, SAVE_DAMAGED, SAVE_BOUNDS, SAVE_OLDER };   /* why something was not read */

int creation_good(const creation_t *c);
void creation_fresh(creation_t *c, uint32_t world);      /* the tune its seed gives, in this world; who is in bed, and the song, stay */
uint32_t file_write(const creation_t *c, uint8_t *to);   /* FILE_BYTES */
int file_read(const uint8_t *from, uint32_t n, creation_t *c);           /* c is untouched unless SAVE_OK */
uint32_t boxes_write(const creation_t *box, const uint8_t *full, uint8_t *to);
/* what is in a box. BOX_ODD: something, but no creation this one can read. Why isn't known (its checksum was good), so it is called neither damaged nor
 * empty: box then holds its BOX_BYTES as they were found, to be written back so. Copy such a one with memcpy, as a whole creation_t */
enum { BOX_EMPTY, BOX_FULL, BOX_ODD };
#define BOX_BYTES (1u + CREATION_BYTES)
int boxes_read(const uint8_t *from, uint32_t n, creation_t *box, uint8_t *full);
uint32_t place_write(const creation_t *c, const prefs_t *pr, uint8_t *to);
int place_read(const uint8_t *from, uint32_t n, creation_t *c, prefs_t *pr);
uint32_t save_crc(const uint8_t *p, uint32_t n);         /* zlib's CRC-32 */

/* Only the sound (docs/contracts/sound-only.md). The knobs before the mischief are the sound's, and a note has those and no others */
#define SOUND_KNOBS ((uint32_t)P_TANGLE)
#define SOUND_VERSION 1u
#define SOUND_BYTES (16u + SOUND_KNOBS + 4u)
#define SOUND_KEEP 1u                    /* flags: HOME may take it back. (No other bit means anything yet, and a note with one set is not read) */
typedef struct { uint8_t world, flags, p[SOUND_KNOBS]; uint32_t base; } sound_ask_t;     /* base: sound_sum of the sound the asker saw */
enum { SOUND_FITS, SOUND_ELSEWHERE, SOUND_MOVED };       /* sound_fits: yes; it is for another place; the sound is not the one the asker saw any more */
int sound_is(const uint8_t *from, uint32_t n);           /* 1: it says it is a sound note (and may still be a bad one) */
uint32_t sound_write(const sound_ask_t *a, uint8_t *to); /* SOUND_BYTES */
int sound_read(const uint8_t *from, uint32_t n, sound_ask_t *a);         /* SAVE_*; a is untouched unless SAVE_OK */
uint32_t sound_sum(const uint8_t *p);                    /* of a creation's p: its sound knobs and nothing else */
int sound_fits(const sound_ask_t *a, const creation_t *now);
