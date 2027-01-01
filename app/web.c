/* SPDX-License-Identifier: GPL-3.0-only */
/* For the website only (app.h APP_WEB; the FM-1's build never sees it): what is in a creation file, asked of the same code
 * that opens one on the FM-1, so no page has its own idea of the format. It plays nothing and changes nothing.
 * The file's bytes go in zoomies_look_at(), then zoomies_look(n) says SAVE_OK or why not, then the rest say what it is */
static uint8_t look_buf[sizeof file_buf];
static creation_t look;

__attribute__((used, visibility("default"))) uint8_t *zoomies_look_at(void) { return look_buf; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_room(void) { return sizeof look_buf; }
__attribute__((used, visibility("default"))) int zoomies_look(uint32_t n)
{
    return n > sizeof look_buf ? SAVE_FOREIGN : file_read(look_buf, n, &look);
}
__attribute__((used, visibility("default"))) const char *zoomies_look_name(void) { return title(&look); }
__attribute__((used, visibility("default"))) const char *zoomies_look_vibe(void) { return VIBES[look.vibe % NVIBES].name; }
__attribute__((used, visibility("default"))) const char *zoomies_look_key(void) { return KEY_NAME[look.key % 12u]; }
__attribute__((used, visibility("default"))) const char *zoomies_look_mood(void) { return MOOD_NAME[look.mood % NMOODS]; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_caught(void) { return look.ph.caught; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_bpm(void) { return (look.bpm10 + 5u) / 10u; }
/* which engine plays it (save/creation.h SAVE_ENGINE): an FM-1 says which one it has (load.h "What plays") */
__attribute__((used, visibility("default"))) uint32_t zoomies_look_engine(void) { return SAVE_ENGINE; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_song(void) { return look.ph.caught && look.ph.song && !look.ph.held; }

/* A sound recipe (site/js/recipe.js, docs/character-and-performance/RECIPES.md): the sound's knobs of the creation that was looked at, which are all of them before the
 * mischief, and the same creation with other numbers on those knobs. Nothing but those bytes and the check sum differs in what comes back: the notes, the seed, who has learned
 * what, the tempo and the key are the creation's, and a recipe has none. This is the website's; an FM-1 only ever gets a whole creation, as it always did */
#define LOOK_KNOBS ((uint32_t)P_TANGLE)
static uint8_t look_sound[NPARAM];
__attribute__((used, visibility("default"))) uint32_t zoomies_look_vibe_id(void) { return look.vibe; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_vibes(void) { return NVIBES; }
__attribute__((used, visibility("default"))) const char *zoomies_look_vibe_name(uint32_t v) { return v < NVIBES ? VIBES[v].name : ""; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_knobs(void) { return LOOK_KNOBS; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_knob(uint32_t i) { return i < NPARAM ? look.p[i] : 0u; }
__attribute__((used, visibility("default"))) const char *zoomies_look_knob_name(uint32_t i) { return i < NPARAM ? PARAM[i].name : ""; }
/* whom a sound knob touches, a bit each: 1 Pancake, 2 Zed, 4 G, 8 Mr. Pickles (sound/params.h, which tests/contract_test.c holds the sound to). So a page that
 * explains a knob says who follows it from here, and not from a list of its own that could claim more */
#include "sound/params.h"
__attribute__((used, visibility("default"))) uint32_t zoomies_look_knob_who(uint32_t i) { return i < LOOK_KNOBS ? SND_PARAM[i].who : 0u; }
/* what this build's place is made of under the knobs (vibes.h, snd_vibe_t), as a number: when a place's hidden sound is changed, its number changes, and a recipe made
 * before says so instead of sounding different without a word */
__attribute__((used, visibility("default"))) uint32_t zoomies_look_mark(uint32_t v)
{
    return v < NVIBES ? save_crc((const uint8_t *)&profile(v)->snd, sizeof(snd_vibe_t)) : 0u;      /* (a constant's bytes, as the compiler laid them down: the same in every copy of one build) */
}
__attribute__((used, visibility("default"))) uint8_t *zoomies_look_sound_at(void) { return look_sound; }
/* -> the file's length, now in zoomies_look_at(); 0: not that many knobs, or one of them is no number a knob can be, and nothing was changed */
__attribute__((used, visibility("default"))) uint32_t zoomies_look_with_sound(uint32_t n)
{
    creation_t c = look;
    uint32_t i;
    if (n != LOOK_KNOBS)
        return 0;
    for (i = 0; i < n; i++)
        if (look_sound[i] > 100u)
            return 0;
    memcpy(c.p, look_sound, n);
    if (!creation_good(&c))
        return 0;
    look = c;
    return file_write(&look, look_buf);
}

/* The same, as a sound note (save/creation.h): "only these knobs, for what is playing in this place with that sound". The place and the sound it is to replace are
 * the looked-at creation's, which is what the page read from the instrument a moment ago; keep: HOME may take it back. -> its length, in zoomies_look_at(); 0: not
 * that many knobs, or one is no number a knob can be. The note is read back by the reader an FM-1 uses before it is handed over, so the page can't make one
 * that an instrument of this build would refuse for its shape. The looked-at creation is as it was */
__attribute__((used, visibility("default"))) uint32_t zoomies_look_sound_ask(uint32_t n, uint32_t keep)
{
    sound_ask_t a, b;
    uint32_t i;
    if (n != SOUND_KNOBS)
        return 0;
    for (i = 0; i < n; i++)
        if (look_sound[i] > 100u)
            return 0;
    a.world = look.vibe;
    a.flags = keep ? SOUND_KEEP : 0u;
    a.base = sound_sum(look.p);
    memcpy(a.p, look_sound, n);
    n = sound_write(&a, look_buf);
    return sound_read(look_buf, n, &b) == SAVE_OK && sound_fits(&b, &look) == SOUND_FITS ? n : 0u;
}
/* 1: what was looked at last was no creation but a sound note, whole and readable (for a page that is handed a file and wants to say what it is) */
__attribute__((used, visibility("default"))) uint32_t zoomies_look_is_sound(uint32_t n)
{
    sound_ask_t a;
    return n <= sizeof look_buf && sound_read(look_buf, n, &a) == SAVE_OK;
}

/* A browser has no environment to look in, and the page's stand-in for one says it looked without saying what it found: the C library
 * then took whatever was in memory for its size, and stopped the instrument at its first sound (when it had been asked for a file
 * before that). So nothing is looked up */
__attribute__((used)) char *getenv(const char *name) { (void)name; return NULL; }
