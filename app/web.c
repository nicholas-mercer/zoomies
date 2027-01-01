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

/* ---------------------------------------------------------------------------------------- how it is, for a page to show ---
 * The website's other view of the instrument (site/js/easy.js, docs/browser-instrument/CONTRACT.md) plays it through the keys, buttons and knobs it has, and shows
 * what it is doing from here: never from what the page itself remembers having pressed. So a press on the panel, a controller or a clock can't leave the page
 * wrong. Both are text (JSON), read by the page's side of the emulator (app/web/emu/app_worklet.js) a few times a second and passed on only when it differs.
 * Nothing here changes anything: every line reads what app.c already has, and says it the way the screen says it. */
static char now_buf[2048];
static uint32_t now_n;
static void now_c(char c) { if (now_n + 1u < sizeof now_buf) now_buf[now_n++] = c; }
static void now_s(const char *s)
{
    for (; s && *s; s++) {
        if (*s == '"' || *s == '\\')
            now_c('\\');
        if ((uint8_t)*s >= 32u && (uint8_t)*s < 127u)
            now_c(*s);
    }
}
static void now_r(const char *s) { for (; *s; s++) now_c(*s); }         /* as it is: a piece of the text itself */
static void now_u(uint32_t v)
{
    char t[10];
    uint32_t n = 0;
    do
        t[n++] = (char)('0' + v % 10u);
    while (v /= 10u);
    while (n)
        now_c(t[--n]);
}
static void now_key(const char *k)                                      /* (the first in its braces has no comma before it) */
{
    if (now_n && now_buf[now_n - 1u] != '{')
        now_c(',');
    now_c('"'); now_s(k); now_c('"'); now_c(':');
}
static void now_num(const char *k, uint32_t v) { now_key(k); now_u(v); }
static void now_str(const char *k, const char *v) { now_key(k); now_c('"'); now_s(v); now_c('"'); }
static void now_list(const char *k, const uint8_t *v, uint32_t n)
{
    uint32_t i;
    now_key(k);
    now_c('[');
    for (i = 0; i < n; i++) {
        if (i)
            now_c(',');
        now_u(v[i]);
    }
    now_c(']');
}
static const char *now_done(void) { now_c('}'); now_buf[now_n] = 0; return now_buf; }

/* what never changes while it is on: which bit is which, and how long a press is a tap */
__attribute__((used, visibility("default"))) const char *zoomies_about(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    now_n = 0;
    now_r("{\"v\":1");
    now_list("white", WHITE, 16);
    now_list("black", BLACK, 11);
    now_key("btn");
    now_c('{');
    now_num("fx", B_FX); now_num("home", B_HOME); now_num("seq", B_SEQ); now_num("play", B_PLAY); now_num("rec", B_REC); now_num("glo", B_GLO);
    now_c('}');
    now_key("enc");
    now_c('{');
    now_num("k1", EN_K1); now_num("preset", EN_PRESET); now_num("algo", EN_ALGO);
    now_c('}');
    now_num("tap", TAP_HOME);            /* HOME let go before this is a tap: it goes somewhere. After it, and before `hold`: never mind */
    now_num("hold", HOLD_MS);
    now_num("slate", SLATE_MS);
    now_num("faces", LEAN_FACES);        /* of PAWS ON: 3 with THE BAND, 4 with YOUR GROOVE */
    return now_done();
}

/* how it is now. What a white key would do is said here and nowhere else (input(), its four branches): a page that offered yarn on the boxes page would pack a box */
__attribute__((used, visibility("default"))) const char *zoomies_now(void)
{
    static const char *const WHO[NWHO] = {[WHO_PANCAKE] = "Pancake", [WHO_ZED] = "Zed", [WHO_G] = "G", [WHO_PICKLES] = "Mr. Pickles"};
    uint32_t now = plat_ms(), page = ui.page, kp = knob_page(), k, some = 0, bed = 0, pct;
    const char *big = "", *small = "", *yours;
    now_n = 0;
    now_r("{\"v\":1");
    now_num("on", ui.playing);
    now_num("page", page);
    now_str("pname", PAGE[page].name ? PAGE[page].name : "");
    now_str("white", page == PAGE_PAWS ? (TRIAL_GROOVE && ui.in_time == 3u ? "groove" : ui.in_time == 2u ? "band" : "bend") : page == PAGE_BOXES ? "box" : page == PAGE_BAND ? "tempo" : page == PAGE_HELP ? "ask" : "yarn");
    now_num("room", page == PAGE_ROOM);
    now_num("macros", kp == PAGE_ROOM && page != PAGE_HELP);     /* the four knobs are the room's own, and a turn is a turn */
    now_str("vibe", VIBES[set.vibe].name);
    now_str("prev", VIBES[shelf_next(set.vibe, -1)].name);
    now_str("next", VIBES[shelf_next(set.vibe, 1)].name);
    now_num("edited", ui.edited);
    now_num("warn", ui.edited && now < ui.warn_until);           /* PRESETS said TURN AGAIN, and a second turn now goes */
    now_num("caught", set.ph.caught);
    now_num("zoom", set.zoom);
    now_key("knobs");
    now_c('[');
    for (k = 0; k < 4u; k++) {
        uint32_t p = kp * 4u + k;
        if (k)
            now_c(',');
        now_r("{\"n\":\"");
        now_s(page == PAGE_RULES ? RULE[k] : PARAM[p].name);
        now_r("\",\"w\":\"");
        now_s(page == PAGE_RULES ? "" : param_what(p));
        now_r("\",\"v\":");
        now_u(knob_value(k));
        now_c('}');
    }
    now_c(']');
    /* PAWS ON: which four, whether it stays by itself, and how far each is held */
    now_num("face", ui.in_time);
    now_num("paws", page == PAGE_PAWS ? (ui.paws_back ? 1u : 2u) : 0u);      /* 1: for as long as black key 11 is held. 2: it stays until HOME */
    now_key("lean");
    now_c('[');
    for (k = 0; k < 4u; k++) {
        if (k)
            now_c(',');
        now_r("{\"n\":\"");
        now_s(LEAN[ui.in_time % LEAN_FACES][k]);
        now_r("\",\"at\":");
        now_u(lean_at(k));
        now_c('}');
    }
    now_c(']');
#if TRIAL_PERFORM
    now_num("space", seen.perf.room);    /* ROOM_*: 0 off, 1 on, 2 on its way back */
    now_num("depth", seen.perf.room == ROOM_ON ? seen.perf.depth : 0u);
    now_key("waits");
    now_c('[');
    for (k = 0; k < NWHO; k++)
        if (seen.perf.room != ROOM_OFF && music_awake(&seen, k) && !music_plays(&seen, k)) {
            if (some++)
                now_c(',');
            now_c('"'); now_s(WHO[k]); now_c('"');
        }
    now_c(']');
    now_num("end", seen.perf.end);       /* END_*: 0 no, 1 on the next bar line, 2 the last notes */
    /* beats to the bar line it is waiting for, from the music's own step: 0 when it waits for none */
    now_num("lands", !seen.playing ? 0u : seen.perf.end == END_ARMED && seen.perf.end_step > seen.step ? (seen.perf.end_step - seen.step + 3u) / 4u
            : seen.perf.room == ROOM_BACK && seen.perf.back > seen.step ? (seen.perf.back - seen.step + 3u) / 4u : 0u);
#endif
#if TRIAL_GROOVE                          /* (docs/borrow-my-groove/CONTRACT.md: what the big controls and the audition page show of it) */
    now_key("groove");
    now_c('{');
    now_num("state", seen.groove.state);                 /* GRV_*: 0 off, 1 it is your turn, 2 one of them answers */
    now_num("way", seen.groove.way);
    k = music_does(&seen.ph, seen.groove.way == GRV_TUNE ? (uint32_t)PAT_TUNE : (uint32_t)PAT_BASS);
    now_str("who", WHO[k]);                              /* who has the pattern that answers, in this place */
    now_num("can", !(seen.bed >> k & 1u) && !(music_awake(&seen, k) && !music_plays(&seen, k)));        /* 0: in bed, or waiting for the room: they answer nothing */
    now_num("taps", seen.groove.heard);                  /* since it was asked for: it goes up with every tap that was taken */
    now_num("n", seen.groove.state == GRV_ANSWER ? seen.groove.n : 0u);
    now_num("bars", seen.groove.state == GRV_ANSWER ? seen.groove.len / 16u : 0u);
    now_num("left", seen.groove.state == GRV_ANSWER && seen.groove.from + GRV_BARS * 16u > seen.step ? (seen.groove.from + GRV_BARS * 16u - seen.step + 15u) / 16u : 0u);   /* bars until it is given back */
    now_num("round", seen.groove.round);
    now_c('}');
#endif
    now_num("beat", seen.playing ? seen.step % 16u / 4u + 1u : 0u);          /* 1..4 of the bar the music is in; 0: there is no beat */
    now_num("led", led);
    for (k = 0; k < NWHO; k++)
        bed |= (uint32_t)!music_awake(&seen, k) << k;
    now_num("bed", bed);
    /* what is yours, and what HOME, held, would do about it next: the very words the screen has */
    yours = yours_says();
    now_str("yours", yours ? yours : "");
    now_num("air", music_aloft(&seen, 0));
    now_num("kept", music_rings(&seen, seen.puts.in));
    now_num("step", next_step());
    now_str("undo", step_says());
    pct = holding(now, &big, &small);
    now_key("hold");
    now_c('{');
    now_num("pct", pct);
    now_str("what", ui.home_t ? "home" : ui.slate_t ? "slate" : ui.arp_t ? "arp" : ui.box_t ? "box" : "");
    now_str("big", big);
    now_str("small", small);
    now_c('}');
    now_key("say");
    now_c('{');
    now_num("id", ui.say_until);         /* another number for every new thing said */
    now_num("live", now < ui.say_until);
    now_str("a", ui.say);
    now_str("b", ui.sub);
    now_c('}');
    now_num("keys", held_keys);          /* what is down right now, whoever pressed it; and what is lit */
    now_num("btn", held_btn);
    now_num("lit", lit_keys);
    return now_done();
}

/* A browser has no environment to look in, and the page's stand-in for one says it looked without saying what it found: the C library
 * then took whatever was in memory for its size, and stopped the instrument at its first sound (when it had been asked for a file
 * before that). So nothing is looked up */
__attribute__((used)) char *getenv(const char *name) { (void)name; return NULL; }
