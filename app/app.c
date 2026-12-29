/* SPDX-License-Identifier: GPL-3.0-only */
/* Zoomies: the controls, what is kept, and the screen. docs/PLAN.md has the design. Part of fm1-base's single compile,
 * after the platform: its gfx.c and announce.c are in scope. */
#include "play.h"
#include "ui/room.h"

#define HOLD_MS 550u

static const struct { const char *name, *what; } PARAM[NPARAM] = {   /* plain words, and the real ones under them */
    {"BRIGHT", "opens the filter"}, {"FUZZY", "fold, drive and noise"}, {"BOUNCY", "short and snappy"}, {"DREAMY", "soft and far away"},
    {"SHAPE", "waveform"}, {"WIDE", "detune"}, {"METAL", "FM"}, {"UNDER", "bass level"},
    {"GROWL", "wavefold"}, {"GRIT", "drive"}, {"AIR", "noise"}, {"SQUELCH", "resonance"},
    {"SOFT", "attack"}, {"LENGTH", "decay"}, {"TAIL", "release"}, {"SNAP", "filter envelope"},
    {"SPEED", "LFO rate"}, {"AMOUNT", "LFO depth"}, {"WHERE", 0}, {"SWIRL", "chorus"},
    {"ECHO", "delay"}, {"GAP", 0}, {"ROOMY", "reverb"}, {"PUMP", "ducks on the beat"},
};
static const char *const PAGE[NPARAM / 4] = {0, "TONE", "CLAWS", "TOUCH", "WIGGLE", "SPACE"};   /* 0: the room */
#define NPAGES (NPARAM / 4u)

/* everything that is kept: where you were, whole */
#define SET_MAGIC 0x5A4D3032u            /* "ZM02": saved settings of another shape are ignored */
typedef struct {
    uint32_t magic, seed;
    uint8_t vibe, zoom, asleep;          /* asleep: waits for a key at power-on */
    int8_t octave;
    uint8_t p[NPARAM];
} settings_t;
static settings_t set, before;           /* before: what undo goes back to */
static uint8_t can_undo;
static uint32_t save_at;                 /* when to autosave, 0 for nothing to save */

static struct {
    uint32_t keys, btn;
    uint32_t home_t, arp_t;              /* when they went down, 0 once dealt with */
    char title[32];
    uint32_t title_until, turned_until, warn_until;
    uint8_t page, turned, edited, playing;
} ui;
static music_t seen;                     /* the music, as last looked at */
static float fade;

/* ---------------------------------------------------------------- sound --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port))    /* not used yet, but its queue must not fill */
        ;
    fade += (1.0f - fade) * 0.004f;      /* it comes up over a second or two, not all at once */
    play_render(lr, n, (float)master_q12 / 4096.0f * fade);
}

void app_panic(void)
{
    mus.playing = 0;
    snd_silence();
}

/* ------------------------------------------------------------- settings --- */
static void touched(void) { save_at = plat_ms() + 2000u; }

static void send_params(void)
{
    uint32_t i;
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)set.p[i] / 100.0f);
}

static void take_vibe(uint32_t v)        /* its sound and its liveliness; the pattern stays */
{
    set.vibe = (uint8_t)v;
    set.zoom = VIBES[v].zoom;
    memcpy(set.p, VIBES[v].p, NPARAM);
    ui.edited = 0;
}

static void apply(void)                  /* the music and the sound as set says, but not the pattern */
{
    play_ask(CMD_VIBE, set.vibe);
    play_ask(CMD_ZOOM, set.zoom);
    play_ask(CMD_OCTAVE, (uint32_t)(set.octave + 2));
    send_params();
}

static int settings_good(void)
{
    uint32_t i;
    if (set.magic != SET_MAGIC || set.vibe >= NVIBES || set.zoom > 100u || set.asleep > 1u || set.octave < -2 || set.octave > 2)
        return 0;
    for (i = 0; i < NPARAM; i++)
        if (set.p[i] > 100u)
            return 0;
    return 1;
}

void app_init(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || !settings_good()) {
        memset(&set, 0, sizeof set);
        set.magic = SET_MAGIC;
        set.seed = 7;
        take_vibe(0);
    }
    ui.edited = memcmp(set.p, VIBES[set.vibe].p, NPARAM) != 0;
    ui.playing = !set.asleep;
    play_init(set.seed, set.vibe);
    mus.playing = ui.playing;
    apply();
}

/* ------------------------------------------------------------------- UI --- */
void app_say(const char *a, const char *b)   /* a few words at the top of the room, and to a screen reader */
{
    uint32_t n = 0;
    while (*a && n < sizeof ui.title - 2u)
        ui.title[n++] = *a++;
    if (b && *b) {
        ui.title[n++] = ' ';
        while (*b && n < sizeof ui.title - 1u)
            ui.title[n++] = *b++;
    }
    ui.title[n] = 0;
    ui.title_until = plat_ms() + 1300u;
    ui.turned_until = 0;
    if (ann_on())
        ann_say(ui.title, 0, ANN_NOW);
}

static const char *num(uint32_t v)       /* 0..100 */
{
    static char t[4];
    uint32_t n = 0;
    if (v >= 100u)
        t[n++] = '1';
    if (v >= 10u)
        t[n++] = (char)('0' + v / 10u % 10u);
    t[n++] = (char)('0' + v % 10u);
    t[n] = 0;
    return t;
}

static const char *param_what(uint32_t p)
{
    static const char *const WHERE[4] = {"LFO moves the filter", "LFO moves the pitch", "LFO moves the growl", "LFO moves the shape"};
    static const char *const GAP[6] = {"sixteenths", "triplets", "eighths", "dotted eighths", "a beat", "a beat and a half"};
    if (p == P_WHERE)
        return WHERE[set.p[p] * 399u / 10000u];
    if (p == P_GAP)
        return GAP[set.p[p] * 599u / 10000u];
    return PARAM[p].what;
}

static void turn(uint32_t k, int32_t d)
{
    uint32_t p = ui.page * 4u + k, now = plat_ms();
    set.p[p] = (uint8_t)clamp(set.p[p] + d * 2, 0, 100);
    snd_set(p, (float)set.p[p] / 100.0f);
    ui.edited = 1;
    ui.turned = (uint8_t)k;
    ui.turned_until = now + 1400u;
    ui.title_until = 0;
    touched();
    if (ann_on())
        ann_say(PARAM[p].name, num(set.p[p]), ANN_NOW);
}

static void go_page(uint32_t p)
{
    ui.page = (uint8_t)p;
    ui.turned_until = 0;
    app_say(PAGE[p] ? PAGE[p] : VIBES[set.vibe].name, "");
}

static void keep_for_undo(void)
{
    before = set;
    can_undo = 1;
}

static void undo(void)
{
    settings_t t = set;
    if (!can_undo) {
        app_say("NOTHING TO UNDO", "");
        return;
    }
    set = before;
    before = t;                          /* so undo again puts it back */
    if (set.seed != t.seed)
        play_ask(CMD_SEED, set.seed);
    apply();
    ui.edited = memcmp(set.p, VIBES[set.vibe].p, NPARAM) != 0;
    touched();
    app_say("UNDONE", "");
}

static void change_vibe(int32_t d)
{
    uint32_t now = plat_ms();
    if (ui.edited && now >= ui.warn_until) {     /* your sound is not thrown away by a bump */
        ui.warn_until = now + 2500u;
        app_say("EDITED, TURN AGAIN", "");
        return;
    }
    keep_for_undo();
    take_vibe((set.vibe + NVIBES + (d > 0 ? 1u : NVIBES - 1u)) % NVIBES);
    apply();
    touched();
    ui.page = 0;
    app_say(VIBES[set.vibe].name, "");
}

static uint32_t chance(void)             /* no two presses fall on the same moment */
{
    static uint32_t s = 0x2545F491u;
    s ^= plat_ms() * 2654435761u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s ? s : 1u;
}

static void surprise_notes(void)
{
    keep_for_undo();
    set.seed = chance();
    play_ask(CMD_SEED, set.seed);
    touched();
    app_say("NEW YARN", "");
}

static void surprise_sound(void)         /* a stretch of the vibe, not a leap out of it */
{
    uint32_t i;
    keep_for_undo();
    for (i = 0; i < NPARAM; i++)
        if (i < 4u)
            set.p[i] = 50;
        else if (i == P_WHERE || i == P_GAP)
            set.p[i] = (uint8_t)(chance() % 101u);
        else if (i == P_UNDER || i == P_PUMP)
            set.p[i] = VIBES[set.vibe].p[i];
        else
            set.p[i] = (uint8_t)clamp(VIBES[set.vibe].p[i] + (int32_t)(chance() % 71u) - 35, 0, 100);
    send_params();
    ui.edited = 1;
    touched();
    app_say("NEW SOUND", "");
}

static void play(uint32_t on)
{
    ui.playing = (uint8_t)on;
    play_ask(CMD_PLAY, on);
}

static void octave_step(int32_t d)
{
    static const char *const NAME[5] = {"-2", "-1", "0", "+1", "+2"};
    set.octave = (int8_t)clamp(set.octave + d, -2, 2);
    play_ask(CMD_OCTAVE, (uint32_t)(set.octave + 2));
    touched();
    app_say("OCTAVE", NAME[set.octave + 2]);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
    static const struct { uint8_t btn, page; } GO[] = {{B_ENV, 3}, {B_LFO, 4}, {B_FX, 5}};
    uint32_t keys = plat_keys(), btn = plat_buttons(), hit = keys & ~ui.keys, down = btn & ~ui.btn, i, lit = 0, on = 0;
    uint32_t now = plat_ms();
    int32_t e;
    for (i = 0; i < 16u; i++) {
        lit |= 1u << WHITE[i];
        if (hit >> WHITE[i] & 1u) {
            if (!ui.playing)
                play(1);
            play_ask(CMD_DROP, i);
        }
    }
    for (i = 0; i < 4u; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0)
            turn(i, e);
    if ((e = plat_enc(EN_ALGO)) != 0) {
        set.zoom = (uint8_t)clamp(set.zoom + e * 4, 0, 100);
        play_ask(CMD_ZOOM, set.zoom);
        touched();
        app_say("ZOOMIES", num(set.zoom));
    }
    if ((e = plat_enc(EN_PRESET)) != 0)
        change_vibe(e);
    if ((e = plat_enc(EN_SELECT)) != 0)
        go_page((ui.page + NPAGES + (e > 0 ? 1u : NPAGES - 1u)) % NPAGES);
    if (down >> B_EDIT & 1u)
        go_page(ui.page == 1u ? 2u : 1u);
    for (i = 0; i < sizeof GO / sizeof GO[0]; i++)
        if (down >> GO[i].btn & 1u)
            go_page(GO[i].page);
    if (down >> B_PLAY & 1u) {
        play(!ui.playing);
        app_say(ui.playing ? "ZOOMIES" : "NAP TIME", "");
    }
    if (down >> B_GLO & 1u) {
        set.asleep ^= 1u;
        touched();
        app_say("AT POWER-ON:", set.asleep ? "ASLEEP" : "PLAYING");
    }
    if (down >> B_OCTDN & 1u)
        octave_step(-1);
    if (down >> B_OCTUP & 1u)
        octave_step(1);
    if (down >> B_HOME & 1u) {           /* HOME: the room at once; held, undo */
        ui.home_t = now | 1u;
        go_page(0);
    }
    if (ui.home_t && !(btn >> B_HOME & 1u))
        ui.home_t = 0;
    if (ui.home_t && now - ui.home_t >= HOLD_MS && (int32_t)(now - ui.home_t) > 0) {
        ui.home_t = 0;
        undo();
    }
    if (down >> B_ARP & 1u)              /* SURPRISE: let go, new notes; held, a new sound */
        ui.arp_t = now | 1u;
    if (ui.arp_t && !(btn >> B_ARP & 1u)) {
        ui.arp_t = 0;
        surprise_notes();
    }
    if (ui.arp_t && now - ui.arp_t >= HOLD_MS && (int32_t)(now - ui.arp_t) > 0) {
        ui.arp_t = 0;
        surprise_sound();
    }
    ui.keys = keys;
    ui.btn = btn;
    for (i = 0; i < MUS_BALLS; i++)      /* a key lights as its yarn lands */
        if (seen.ball[i].live && seen.now - seen.ball[i].hit_t < 10u)
            on |= 1u << WHITE[seen.ball[i].degree & 15u];
    plat_lights(btn | (ui.playing ? LED_PLAY_GREEN : 0u), (keys & lit) | on,
                1u << B_OCTDN | 1u << B_OCTUP | 1u << B_ARP | 1u << B_HOME | 1u << B_EDIT | 1u << B_ENV | 1u << B_LFO | 1u << B_FX
                | 1u << B_GLO | 1u << B_PLAY, lit, 1);
}

void app_input_only(void) { input(); }

static void draw(uint32_t now)
{
    deck_t d;
    uint32_t i;
    memset(&d, 0, sizeof d);
    for (i = 0; i < 4u; i++) {
        d.knob[i] = PARAM[ui.page * 4u + i].name;
        d.value[i] = set.p[ui.page * 4u + i];
    }
    d.lit = 4;
    if (now < ui.turned_until) {
        d.lit = ui.turned;
        d.big = PARAM[ui.page * 4u + ui.turned].name;
        d.small = param_what(ui.page * 4u + ui.turned);
    }
    d.title = now < ui.title_until ? ui.title : !ui.playing ? "NAP TIME" : PAGE[ui.page] ? PAGE[ui.page] : VIBES[set.vibe].name;
    room_draw(&seen, &VIBES[set.vibe], &d);
}

void app_ui_init(void)
{
    play_look(&seen);
    draw(plat_ms());
}

void app_frame(void)
{
    uint32_t now;
    play_look(&seen);
    input();
    now = plat_ms();
    if (save_at && (int32_t)(now - save_at) >= 0) {
        save_at = 0;
        if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) != 0)
            app_say("SAVE", "FAILED");
    }
    if (ann_on() && ann_where())
        ann_say(VIBES[set.vibe].name, "WHITE KEYS DROP YARN", ANN_NOW);
    ann_tick(now);
    draw(now);
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    uint32_t i;
    if (!strcmp(what, "balls")) {
        for (*got = 0, i = 0; i < MUS_BALLS; i++)
            *got += mus.ball[i].live;
    } else if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "vibe"))
        *got = set.vibe;
    else if (!strcmp(what, "zoom"))
        *got = mus.zoom;
    else if (!strcmp(what, "seed"))
        *got = (int)(mus.seed & 0x7FFFFFFFu);
    else if (!strcmp(what, "page"))
        *got = ui.page;
    else if (!strcmp(what, "playing"))
        *got = mus.playing;
    else if (!strcmp(what, "bar"))
        *got = (int)(mus.now / (16u * MUS_TICKS));
    else if (what[0] == 'p' && what[1] >= '0' && what[1] <= '9')
        *got = set.p[(uint32_t)atoi(what + 1) % NPARAM];
    else
        return 0;
    return 1;
}
#endif
