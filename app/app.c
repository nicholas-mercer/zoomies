/* SPDX-License-Identifier: GPL-3.0-only */
/* Zoomies: the controls, what is kept, and the screen. docs/PLAN.md has the design. Part of fm1-base's single compile,
 * after the platform: its gfx.c and announce.c are in scope. */
#include "play.h"
#include "ui/room.h"
#include "ui/help.h"

#define HOLD_MS 550u

static const struct { const char *name, *what; } PARAM[NPAGES * 4u] = {       /* plain words, and the real ones for them */
    {"BRIGHT", "dark to sparkly (filter)"}, {"FUZZY", "smooth to scratchy (fold, drive, noise)"},
    {"BOUNCY", "long to short and snappy"}, {"DREAMY", "close up to far away"},
    {"SHAPE", "round to buzzy (waveform)"}, {"WIDE", "one voice to a crowd (detune)"},
    {"METAL", "wood to bells (FM)"}, {"CHONK", "adds weight underneath (sub)"},
    {"GROWL", "purr to snarl (wavefolder)"}, {"GRIT", "clean to filthy (overdrive)"},
    {"AIR", "adds breath and hiss (noise)"}, {"SQUELCH", "dry to wet and whistly (resonance)"},
    {"SOFT", "pounces to creeps in (attack)"}, {"LENGTH", "short to long (decay)"},
    {"TAIL", "stops to lingers (release)"}, {"SNAP", "a bite at the start (filter envelope)"},
    {"SPEED", "slow sway to fast shiver (LFO rate)"}, {"AMOUNT", "still to seasick (LFO depth)"},
    {"WHERE", 0}, {"SWIRL", "steady to swimming (chorus)"},
    {"ECHO", "how much comes back (delay)"}, {"GAP", 0}, {"ROOMY", "cupboard to cathedral (reverb)"},
    {"PUMP", "breathes with the beat (ducking)"},
    {"PANCAKE", "how loud: the tune"}, {"ZED", "how loud: the sparkles"}, {"G", "how loud: the bass"}, {"PICKLES", "how loud: the warm chords"},
    {"TANGLE", "how far the tune wanders"}, {"LEAP", "jumps up and down (octaves)"}, {"TRIP", "stutters and stumbles"},
    {"LEASH", "steps before the tune starts over"},
    {"TEMPO", "beats a minute"}, {"KEY", "ask your band which one"}, {"MOOD", "happy, sad, or spooky"}, {"SWING", "marching to swaggering"},
};
static const struct { const char *name, *what; } PAGE[NPAGES + 2u] = {
    {0, 0}, {"TONE", "what the sound is made of"}, {"CLAWS", "how rough it gets"}, {"TOUCH", "how each note starts and ends"},
    {"WIGGLE", "movement"}, {"SPACE", "where they are playing"}, {"THE CREW", "who is playing, and how loud"}, {"MISCHIEF", "what kind of chaos"},
    {"THE BAND", "to fit in with yours. GLO again: help"}, {"BOXES", "if it fits, it sits"}, {"ASK A CAT", 0},
};

/* everything that is kept: where you were, whole */
#define SET_MAGIC 0x5A4D3036u            /* "ZM06": saved settings of another shape are ignored */
typedef struct {
    uint32_t magic, seed;
    uint16_t bpm10;
    uint8_t vibe, zoom, asleep;          /* asleep: waits for a key at power-on */
    uint8_t key, mood, swing, own;       /* own: these and the tempo are yours, a new vibe leaves them */
    uint8_t caught;                      /* the loop is held, and deg is how it goes */
    uint8_t song, bed;                   /* it arranges itself; who you sent to bed */
    int8_t octave, deg[MUS_STEPS];
    uint8_t rank[MUS_STEPS];
    uint8_t p[NPARAM];
    uint16_t tried;                      /* what you have used so far: no more hints about those */
} settings_t;
static settings_t set, before;           /* before: what undo goes back to */
static settings_t box[NBOXES];           /* the cardboard boxes: a magic of 0 is an empty one */
static uint8_t box_vibe[NBOXES], box_dirty;
static uint8_t can_undo;
static uint32_t save_at;                 /* when to autosave, 0 for nothing to save */

static struct {
    uint32_t keys, btn;
    uint32_t toys, was_home, home_t, arp_t, glo_t, play_t;       /* when they went down, 0 once dealt with */
    uint32_t huff_t, asked, asked_by, asked_t, zoom_until, vibe_until, slate_t, box_t, box_k, box_at, love_t, idle_t, snug_t, lap_t, page_t;
    uint32_t tap_t, taps, tap_sum;       /* tempo, tapped */
    char say[24], sub[36];               /* what just happened */
    uint32_t say_until, turned_until, warn_until;
    uint8_t page, turned, edited, playing;
} ui;
static view_t view;
static music_t seen;                     /* the music, as last looked at */
static float fade;

/* ---------------------------------------------------------------- sound --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port))    /* only a clock is listened to, from the computer or the jack */
        if ((pkt & 15u) == 15u || (pkt & 15u) == 5u)
            play_led(pkt >> 8 & 0xFFu);
    fade += (1.0f - fade) * 0.004f;      /* it comes up over a second or two, not all at once */
    play_render(lr, n, (float)master_q12 / 4096.0f * fade);
}

void app_panic(void)
{
    mus.playing = 0;
    midi_all_off(16);
    snd_silence();
}

/* ------------------------------------------------------------- settings --- */
static void touched(void) { save_at = plat_ms() + 2000u; }

static void send_params(void)
{
    uint32_t i;
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)set.p[i] / 100.0f);
    for (i = 0; i < NCHAOS; i++)
        play_ask(CMD_CHAOS, i << 8 | set.p[P_TANGLE + i]);
}

static void take_vibe(uint32_t v)        /* its sound and its feel; the hook's seed stays, and so does what is yours */
{
    const vibe_t *t = &VIBES[v];
    set.vibe = (uint8_t)v;
    set.zoom = t->zoom;
    if (!set.own) {
        set.bpm10 = t->bpm10;
        set.key = t->key;
        set.mood = t->mood;
        set.swing = t->swing;
    }
    memcpy(set.p, t->p, NPARAM);
    ui.edited = 0;
}

static void apply(int knit)              /* the music and the sound as set says; knit: the hook again too */
{
    play_ask(CMD_VIBE, set.vibe);
    play_ask(CMD_ZOOM, set.zoom);
    play_ask(CMD_OCTAVE, (uint32_t)(set.octave + 2));
    play_ask(CMD_TEMPO, set.bpm10);
    play_ask(CMD_KEY, set.key);
    play_ask(CMD_MOOD, set.mood);
    play_ask(CMD_SWING, set.swing);
    if (knit)
        play_ask(CMD_SEED, set.seed);    /* (lets go of a caught loop) */
    send_params();
}

static int settings_good(const settings_t *s)
{
    uint32_t i;
    if (s->magic != SET_MAGIC || s->vibe >= NVIBES || s->zoom > 100u || s->asleep > 1u || s->octave < -2 || s->octave > 2
        || s->bpm10 < 400u || s->bpm10 > 2200u || s->key > 11u || s->mood >= NMOODS || s->swing > 100u || s->own > 1u
        || s->caught > 1u || s->song > 1u || s->bed > 15u)
        return 0;
    for (i = 0; i < NPARAM; i++)
        if (s->p[i] > 100u)
            return 0;
    for (i = 0; i < MUS_STEPS; i++)
        if (s->deg[i] < 0 || s->deg[i] > 20)
            return 0;
    return 1;
}

void app_init(void)
{
    uint32_t i;
    memset(&ui, 0, sizeof ui);
    can_undo = box_dirty = 0;
    save_at = 0;
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || !settings_good(&set)) {
        memset(&set, 0, sizeof set);
        set.magic = SET_MAGIC;
        set.seed = 7;
        set.song = 1;
        take_vibe(0);
    }
    if (plat_store_load(OBJ_BOXES, box, sizeof box) != (int)sizeof box)
        memset(box, 0, sizeof box);
    for (i = 0; i < NBOXES; i++) {
        if (!settings_good(&box[i]))
            box[i].magic = 0;
        box_vibe[i] = box[i].magic ? box[i].vibe + 1u : 0u;
    }
    ui.box_at = NBOXES;
    ui.edited = memcmp(set.p, VIBES[set.vibe].p, NPARAM) != 0;
    ui.playing = !set.asleep;
    play_init(set.seed, set.vibe);
    mus.playing = ui.playing;
    apply(0);
    play_cmds();
    if (set.caught) {                    /* the loop you caught, as it was */
        for (i = 0; i < MUS_STEPS; i++) {
            mus.hook[i].deg = set.deg[i];
            mus.hook[i].rank = set.rank[i];
        }
        mus.caught = 1;
        music_settle(&mus);
    }
    mus.song = set.song;
    mus.bed = set.bed;
    music_top(&mus);
}

/* ------------------------------------------------------------------- UI --- */
static void put(char *to, uint32_t size, const char *s)
{
    uint32_t n = 0;
    while (s && *s && n < size - 1u)
        to[n++] = *s++;
    to[n] = 0;
}

void app_say(const char *a, const char *b)   /* a few words at the foot of the screen, and to a screen reader */
{
    put(ui.say, sizeof ui.say, a);
    put(ui.sub, sizeof ui.sub, b);
    ui.say_until = plat_ms() + 1800u;
    ui.turned_until = ui.zoom_until = 0;
    if (ann_on())
        ann_say(ui.say, ui.sub[0] ? ui.sub : 0, ANN_NOW);
}

static const char *num(uint32_t v)       /* 0..999 */
{
    static char t[4];
    uint32_t n = 0;
    if (v >= 100u)
        t[n++] = (char)('0' + v / 100u % 10u);
    if (v >= 10u)
        t[n++] = (char)('0' + v / 10u % 10u);
    t[n++] = (char)('0' + v % 10u);
    t[n] = 0;
    return t;
}

static const char *param_what(uint32_t p)
{
    static const char *const WHERE[4] = {"it moves the brightness", "it moves the pitch", "it moves the growl", "it moves the shape"};
    static const char *const GAP[6] = {"echoes: very quick", "echoes: quick, in threes", "echoes: half a beat", "echoes: off the beat", "echoes: every beat", "echoes: slow and late"};
    if (p == P_WHERE)
        return WHERE[set.p[p] * 399u / 10000u];
    if (p == P_GAP)
        return GAP[set.p[p] * 599u / 10000u];
    return PARAM[p].what;
}

static uint32_t knob_page(void) { return ui.page >= NPAGES ? PAGE_ROOM : ui.page; }  /* at the boxes, the room's four */

static void tried(uint32_t what)
{
    if (set.tried >> what & 1u)
        return;
    set.tried |= (uint16_t)(1u << what);
    touched();
}

static uint32_t knob_value(uint32_t k)   /* 0..100, where the ball sits on its thread */
{
    if (ui.page != PAGE_BAND)
        return set.p[knob_page() * 4u + k];
    switch (k) {
    case 0: return (set.bpm10 - 400u) / 18u;
    case 1: return set.key * 100u / 11u;
    case 2: return set.mood * 100u / (NMOODS - 1u);
    default: return set.swing;
    }
}

static const char *knob_says(uint32_t k)
{
    if (ui.page == PAGE_BAND && k == 0u)
        return num((set.bpm10 + 5u) / 10u);
    if (ui.page == PAGE_BAND && k == 1u)
        return KEY_NAME[set.key];
    if (ui.page == PAGE_BAND && k == 2u)
        return MOOD_NAME[set.mood];
    if (ui.page == PAGE_MISCHIEF && k == 3u) {
        static music_t m;                /* (only for the length it would give) */
        m.chaos[CH_LEASH] = set.p[P_LEASH];
        return num(music_length(&m));
    }
    return num(knob_value(k));
}

static void tempo(uint32_t bpm10)
{
    set.bpm10 = (uint16_t)clamp((int32_t)bpm10, 400, 2200);
    set.own = 1;
    play_ask(CMD_TEMPO, set.bpm10);
    touched();
}

static void turn(uint32_t k, int32_t d)
{
    uint32_t p = knob_page() * 4u + k, now = plat_ms();
    if (ui.page == PAGE_BAND) {
        set.own = 1;
        if (k == 0u) {
            tempo((uint32_t)clamp(((int32_t)set.bpm10 + 5) / 10 + d, 40, 220) * 10u);
        } else if (k == 1u) {
            set.key = (uint8_t)(((int32_t)set.key + d % 12 + 12) % 12);
            play_ask(CMD_KEY, set.key);
        } else if (k == 2u) {
            set.mood = (uint8_t)clamp(set.mood + d, 0, NMOODS - 1);
            play_ask(CMD_MOOD, set.mood);
        } else {
            set.swing = (uint8_t)clamp(set.swing + d * 2, 0, 100);
            play_ask(CMD_SWING, set.swing);
        }
    } else {
        set.p[p] = (uint8_t)clamp(set.p[p] + d * 2, 0, 100);
        snd_set(p, (float)set.p[p] / 100.0f);
        if (p >= P_TANGLE && p < NPARAM)
            play_ask(CMD_CHAOS, (p - P_TANGLE) << 8 | set.p[p]);
        ui.edited = memcmp(set.p, VIBES[set.vibe].p, NPARAM) != 0;     /* (turned back, it is not) */
    }
    ui.turned = (uint8_t)k;
    ui.turned_until = now + 1800u;
    ui.say_until = ui.zoom_until = 0;
    touched();
    if (ann_on())
        ann_say(PARAM[p].name, knob_says(k), ANN_NOW);
}

static void go_page(uint32_t p)
{
    if (p != ui.page)
        ui.page_t = plat_ms() | 1u;
    ui.page = (uint8_t)p;
    ui.turned_until = ui.say_until = ui.zoom_until = ui.vibe_until = 0;
    ui.taps = 0;
    if (ann_on())
        ann_say(PAGE[p].name ? PAGE[p].name : VIBES[set.vibe].name, 0, ANN_NOW);
}

static void play(uint32_t on)
{
    if (on && !ui.playing)
        ui.lap_t = plat_ms() | 1u;       /* you're up! you're up! */
    ui.playing = (uint8_t)on;
    play_ask(CMD_PLAY, on);
}

/* G, when nobody has touched anything for a while: how long he has been staring at you, 0 not */
static uint32_t stare(uint32_t now)
{
    uint32_t alone = now - ui.idle_t;
    if (ui.page || !ui.playing || !music_awake(&seen, WHO_G) || seen.charge != CHARGE_NO || alone < 45000u)
        return 0;
    alone = (alone - 45000u) % 90000u;
    return alone < 9000u ? alone + 1u : 0;
}

static void call(uint32_t who)
{
    static const char *const NAME[4] = {"PANCAKE", "ZED", "G", "PICKLES"};
    int up = music_awake(&seen, who);
    if (up)
        set.bed |= (uint8_t)(1u << who);
    else
        set.bed &= (uint8_t)~(1u << who);
    play_ask(CMD_CALL, who);
    if (who == WHO_PICKLES)              /* (he has to run it off before he can sleep) */
        ui.lap_t = up ? 0 : plat_ms() | 1u;
    touched();
    app_say(NAME[who], who == WHO_ZED ? (up ? "to bed. Who minds the boys now?" : "up, and keeping order")
            : who == WHO_PANCAKE ? (up ? "to bed. Belly up, of course" : "up! Did someone say treats?")
            : who == WHO_G ? (up ? "to bed. On your pillow, obviously" : "up. Not mad. That is his face")
            : who == WHO_PICKLES ? (up ? "wide awake. No chords, happy G" : "one lap, then back to sleep") : up ? "to bed" : "up and playing");
}

static void charge(void)
{
    if (!ui.playing)
        play(1);
    play_ask(CMD_CHARGE, 0);
    app_say("MR. PICKLES", "has heard something");
}

/* the black keys, left to right: call each of them, the song on and off, then five to hold down, and the dog */
static void black(uint32_t k)
{
    static const uint8_t WHO[4] = {WHO_G, WHO_PANCAKE, WHO_ZED, WHO_PICKLES};
    static const struct { const char *name, *what; } TOY[5] = {{"STUTTER", "while you hold it"}, {"BACKWARDS", "while you hold it"},
        {"ZOOMIES!", "twice as fast"}, {"UP", "an octave higher"}, {"DIVE", "under water"}};
    if (k < 4u) {
        call(WHO[k]);
    } else if (k == 4u) {
        set.song ^= 1u;
        play_ask(CMD_SONG, set.song);
        touched();
        app_say(set.song ? "SONG" : "LOOP", set.song ? "it arranges itself" : "everyone plays, all the time");
    } else if (k < 10u) {
        app_say(TOY[k - 5u].name, TOY[k - 5u].what);
    } else {
        charge();
    }
}

static void snap(settings_t *s)          /* the hook as it goes right now, whatever the cats did to it */
{
    uint32_t i;
    for (i = 0; i < MUS_STEPS; i++) {
        s->deg[i] = seen.hook[i].deg;
        s->rank[i] = seen.hook[i].rank;
    }
}

static void become(const settings_t *to)         /* all of it: from undo, or out of a box */
{
    uint32_t song = set.song, asleep = set.asleep, seen_so_far = set.tried;
    set = *to;
    set.asleep = (uint8_t)asleep;        /* (these are the player's, not the song's) */
    set.tried = (uint16_t)seen_so_far;
    apply(1);
    memcpy(hook_in.deg, set.deg, MUS_STEPS);
    memcpy(hook_in.rank, set.rank, MUS_STEPS);
    play_ask(CMD_HOOK, 0);
    play_ask(CMD_CATCH, set.caught);
    play_ask(CMD_BED, set.bed);
    if (set.song != song)
        play_ask(CMD_SONG, set.song);
    ui.edited = memcmp(set.p, VIBES[set.vibe].p, NPARAM) != 0;
    touched();
}

static void keep_for_undo(void)
{
    before = set;
    snap(&before);
    can_undo = 1;
}

static void undo(void)
{
    settings_t t = set;
    if (!can_undo) {
        app_say("NOTHING TO UNDO", "keep holding to start afresh");
        return;
    }
    snap(&t);
    become(&before);
    before = t;                          /* so undo again puts it back */
    ui.huff_t = 0;                       /* (just as it was: good) */
    app_say("UNDONE", "keep holding to start afresh");
}

/* HOME, held on: everything as the vibe has it, everyone up, from the first bar. The boxes stay, and undo undoes it */
static void clean_slate(void)
{
    if (can_undo) {                      /* HOME undid something on the way here: from where you were, not from there */
        uint32_t asleep = set.asleep, so_far = set.tried;
        set = before;
        set.asleep = (uint8_t)asleep;
        set.tried = (uint16_t)so_far;
    } else {
        keep_for_undo();
    }
    set.own = set.caught = set.bed = 0;
    set.song = 1;
    set.octave = 0;
    take_vibe(set.vibe);
    apply(1);
    play_ask(CMD_CATCH, 0);
    play_ask(CMD_BED, 0);
    play_ask(CMD_SONG, 1);
    if (!ui.playing)
        play(1);
    ui.page = PAGE_ROOM;
    ui.box_at = NBOXES;
    touched();
    app_say("CLEAN SLATE", "hold HOME if you want it back");
}

static const char *title(const settings_t *s)    /* a name from what is in it: the same song, the same name */
{
    static const char *const A[16] = {"SLEEPY", "FUZZY", "HUNGRY", "SNEAKY", "GRUMPY", "TINY", "CHONKY", "DIZZY", "COZY", "FERAL",
        "VELVET", "MOONLIT", "SPICY", "WOBBLY", "FANCY", "HAUNTED"};
    static const char *const B[16] = {"MITTENS", "BISCUIT", "WHISKERS", "SOCKS", "NOODLE", "PICKLE", "TOEBEANS", "LOAF", "GOBLIN",
        "DUMPLING", "WAFFLE", "BLANKET", "SARDINE", "MUFFIN", "THUNDER", "PUDDLE"};
    static char t[20];
    uint32_t h = s->seed ^ s->vibe * 0x9E3779B1u ^ s->bpm10 * 0x85EBCA6Bu, i;
    for (i = 0; i < NPARAM; i++)
        h = (h ^ s->p[i]) * 0x01000193u;
    h ^= h >> 15;
    put(t, sizeof t, A[h & 15u]);
    for (i = 0; t[i]; i++)
        ;
    t[i++] = ' ';
    put(t + i, sizeof t - i, B[h >> 4 & 15u]);
    return t;
}

static void pack(uint32_t k)
{
    set.magic = SET_MAGIC;
    box[k] = set;
    snap(&box[k]);
    box_vibe[k] = set.vibe + 1u;
    box_dirty = 1;
    ui.box_at = k;
    ui.love_t = plat_ms() | 1u;
    app_say(title(&box[k]), "is in the box");
}

static void unpack(uint32_t k)
{
    keep_for_undo();
    become(&box[k]);
    ui.box_at = k;
    if (!ui.playing)
        play(1);
    app_say(title(&box[k]), "is out of the box");
}

static void catch_it(void)               /* the loop as it goes right now, held; again lets it wander */
{
    set.caught ^= 1u;
    snap(&set);
    if (set.caught)
        ui.love_t = plat_ms() | 1u;
    play_ask(CMD_CATCH, set.caught);
    touched();
    ui.huff_t = 0;
    app_say(set.caught ? "CAUGHT IT" : "LET GO", set.caught ? "just so. Zed approves" : "the boys can get at it again");
}

static void tap(uint32_t now)            /* a white key at THE BAND, in time: two taps and more */
{
    uint32_t gap = now - ui.tap_t;
    ui.tap_t = now;
    if (!ui.taps || gap < 250u || gap > 1600u) {
        ui.taps = 1;
        ui.tap_sum = 0;
        return;
    }
    ui.tap_sum += gap;
    tempo((600000u * ui.taps + ui.tap_sum / 2u) / ui.tap_sum);
    ui.taps++;
    app_say(num((set.bpm10 + 5u) / 10u), "beats a minute");
}

static void change_vibe(int32_t d)
{
    uint32_t now = plat_ms();
    if (ui.edited && now >= ui.warn_until) {     /* your sound is not thrown away by a bump */
        ui.warn_until = now + 2500u;
        app_say("TURN AGAIN", "this sound is changed, and would go");
        return;
    }
    keep_for_undo();
    take_vibe((set.vibe + NVIBES + (d > 0 ? 1u : NVIBES - 1u)) % NVIBES);
    set.caught = 0;
    apply(1);
    touched();
    ui.page = PAGE_ROOM;
    ui.turned_until = ui.say_until = ui.zoom_until = 0;
    ui.vibe_until = now + 3500u;
    ui.huff_t = now | 1u;
    if (ann_on())
        ann_say(VIBES[set.vibe].name, 0, ANN_NOW);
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
    set.caught = 0;
    play_ask(CMD_SEED, set.seed);
    touched();
    ui.huff_t = plat_ms() | 1u;
    app_say("NEW YARN", "Zed liked the old one (hold HOME)");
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
        else if (i >= P_PUMP)
            set.p[i] = VIBES[set.vibe].p[i];
        else
            set.p[i] = (uint8_t)clamp(VIBES[set.vibe].p[i] + (int32_t)(chance() % 61u) - 30, 0, 100);
    send_params();
    ui.edited = 1;
    touched();
    ui.huff_t = plat_ms() | 1u;
    app_say("NEW SOUND", "Zed was not consulted (hold HOME)");
}

static void octave_step(int32_t d)
{
    static const char *const NAME[5] = {"-2", "-1", "0", "+1", "+2"};
    set.octave = (int8_t)clamp(set.octave + d, -2, 2);
    play_ask(CMD_OCTAVE, (uint32_t)(set.octave + 2));
    touched();
    app_say(NAME[set.octave + 2], "octave");
}

static int held(uint32_t now, uint32_t since, uint32_t ms) { return (int32_t)(now - since) >= (int32_t)ms; }

/* the help page: a press explains, and the same one again does it, which leaves help: so no button is a dead end. GLO is
 * always the way back, and left alone it goes back by itself. 1: dealt with; 0: this press is for the music */
static int ask(uint32_t keys, uint32_t btn, uint32_t hit, uint32_t down)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t i, all = 0, about = NASK, by = 0, now = plat_ms();
    if (ui.toys) {                       /* (nothing stays held behind it) */
        ui.toys = 0;
        play_ask(CMD_TOY, 0);
        snd_dive(0);
    }
    ui.home_t = ui.arp_t = ui.play_t = ui.slate_t = ui.box_t = 0;
    for (i = 0; i < 4u; i++)
        if (plat_enc(EN_K1 + (int)i))
            about = ASK_KNOBS;
    if (plat_enc(EN_SELECT))
        about = ASK_SELECT;
    if (plat_enc(EN_ALGO))
        about = ASK_ALGO;
    if (plat_enc(EN_PRESET))
        about = ASK_PRESETS;
    for (i = 0; i < 16u; i++) {
        all |= 1u << WHITE[i];
        if (hit >> WHITE[i] & 1u) {
            about = ASK_WHITE;
            by = 1u + WHITE[i];
        }
    }
    for (i = 0; i < 11u; i++) {
        all |= 1u << BLACK[i];
        if (hit >> BLACK[i] & 1u) {
            about = ASK_BLACK + i;
            by = 1u + BLACK[i];
        }
    }
    for (i = 0; i < NB; i++)
        if (down >> i & 1u) {
            about = ASK_BTN + i;
            by = 100u + i;
        }
    if (about < NASK)
        ui.idle_t = now;
    if (by && by == ui.asked_by && by != 100u + B_GLO) {
        if (now - ui.asked_t >= 450u) {
            go_page(PAGE_ROOM);
            if (by != 100u + B_HOME)
                return 0;
            ui.keys = keys;              /* (HOME: that is all it had to do) */
            ui.btn = btn;
            return 1;
        }
        about = NASK;                    /* a double click: still the one question */
    }
    if (about < NASK) {
        ui.asked_by = by;
        ui.asked_t = now;
        ui.asked = about;
        if (ann_on()) {
            static char t[150];
            uint32_t n = 0;
            for (i = 0; i < 5u && ASK[about].line[i]; i++) {
                put(t + n, sizeof t - n, ASK[about].line[i]);
                while (t[n])
                    n++;
                if (n < sizeof t - 1u)
                    t[n++] = ' ';
                t[n] = 0;
            }
            ann_say(ASK[about].name, t, ANN_NOW);
        }
    }
    if (((ui.btn & ~btn) >> B_GLO & 1u && ui.glo_t) || now - ui.idle_t > 40000u)
        go_page(PAGE_ROOM);
    ui.glo_t = (btn >> B_GLO & 1u) ? 1u : 0u;
    ui.keys = keys;
    ui.btn = btn;
    plat_lights(btn, keys, (1u << NB) - 1u, all, 1);
    return 1;
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    static const struct { uint8_t btn, page; } GO[] = {{B_ENV, PAGE_TOUCH}, {B_LFO, PAGE_WIGGLE}, {B_FX, PAGE_SPACE}, {B_SEL, PAGE_CREW}};
    uint32_t keys = plat_keys(), btn = plat_buttons(), hit = keys & ~ui.keys, down = btn & ~ui.btn, i, lit = 0, on = 0, toys = 0, moved = 0;
    uint32_t now = plat_ms();
    int32_t e;
    if (ui.page == PAGE_HELP && ask(keys, btn, hit, down))
        return;
    for (i = 0; i < 16u; i++) {
        lit |= 1u << WHITE[i];
        if (ui.page == PAGE_BOXES) {
            on |= box_vibe[i] ? 1u << WHITE[i] : 0u;
            if (!(hit >> WHITE[i] & 1u))
                continue;
            tried(8);
            if (box_vibe[i]) {
                ui.box_k = i;
                ui.box_t = now | 1u;
                app_say(title(&box[i]), "let go to open, hold to pack over it");
            } else {
                pack(i);
            }
        } else if (ui.page == PAGE_BAND) {
            if (hit >> WHITE[i] & 1u)
                tap(now);
        } else if (hit >> WHITE[i] & 1u) {
            tried(2);
            if (!ui.playing)
                play(1);
            play_ask(CMD_DROP, i);
        }
    }
    if (ui.box_t && held(now, ui.box_t, 1000u)) {
        ui.box_t = 0;
        pack(ui.box_k);
    } else if (ui.box_t && !(keys >> WHITE[ui.box_k] & 1u)) {
        ui.box_t = 0;
        unpack(ui.box_k);
    }
    for (i = 0; i < 11u; i++) {
        lit |= 1u << BLACK[i];
        if (hit >> BLACK[i] & 1u)
            black(i);
        if (i >= 5u && i < 10u && (keys >> BLACK[i] & 1u))
            toys |= 1u << (i - 5u);
    }
    if (toys != ui.toys) {
        tried(5);
        ui.toys = toys;
        play_ask(CMD_TOY, toys & 15u);
        snd_dive(toys >> 4 & 1u);
    }
    if (play_said) {                     /* a clock's Start or Stop */
        ui.playing = play_said == 1u;
        play_said = 0;
    }
    for (i = 0; i < 4u; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            turn(i, e);
            tried(0);
            moved = 1;
        }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        tried(1);
        moved = 1;
        set.zoom = (uint8_t)clamp(set.zoom + e * 4, 0, 100);
        play_ask(CMD_ZOOM, set.zoom);
        touched();
        ui.zoom_until = now + 1800u;
        ui.turned_until = ui.say_until = 0;
        if (ann_on())
            ann_say("ZOOMIES", num(set.zoom), ANN_NOW);
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        tried(3);
        moved = 1;
        change_vibe(e);
    }
    if ((e = plat_enc(EN_SELECT)) != 0)
        go_page((knob_page() + NPAGES + (e > 0 ? 1u : NPAGES - 1u)) % NPAGES);
    if (down >> B_EDIT & 1u)
        go_page(ui.page == PAGE_TONE ? PAGE_CLAWS : PAGE_TONE);
    for (i = 0; i < sizeof GO / sizeof GO[0]; i++)
        if (down >> GO[i].btn & 1u)
            go_page(GO[i].page);
    if (down >> B_PLAY & 1u) {
        play(!ui.playing);
        app_say(ui.playing ? "ZOOMIES!" : "NAP TIME", ui.playing ? "" : "PLAY, or any white key, wakes them");
        ui.play_t = now | 1u;
    }
    if (ui.play_t && !(btn >> B_PLAY & 1u))
        ui.play_t = 0;
    if (ui.play_t && held(now, ui.play_t, 1200u)) {      /* PLAY held: how it starts next time */
        ui.play_t = 0;
        set.asleep ^= 1u;
        touched();
        app_say(set.asleep ? "STARTS ASLEEP" : "STARTS PLAYING", "when you switch it on");
    }
    if (down >> B_SEQ & 1u)
        catch_it();
    if (down >> B_REC & 1u)
        charge();
    if (down >> B_SAVE & 1u)
        go_page(ui.page == PAGE_BOXES ? PAGE_ROOM : PAGE_BOXES);
    if (down)
        tried(down >> B_ARP & 1u ? 4u : down >> B_REC & 1u ? 6u : down >> B_SEQ & 1u ? 7u : 10u);
    if (down >> B_GLO & 1u)              /* GLO: the band, then help, then back; held, the vibe's own tempo and key again */
        ui.glo_t = now | 1u;
    if (ui.glo_t && !(btn >> B_GLO & 1u)) {
        ui.glo_t = 0;
        go_page(ui.page == PAGE_BAND ? PAGE_HELP : PAGE_BAND);
        if (ui.page == PAGE_HELP) {
            ui.asked = ASK_HELLO;
            ui.asked_by = 0;
            ui.idle_t = now;
            tried(11);
        }
    }
    if (ui.glo_t && held(now, ui.glo_t, 1200u)) {
        ui.glo_t = 0;
        set.own = 0;
        set.bpm10 = VIBES[set.vibe].bpm10;
        set.key = VIBES[set.vibe].key;
        set.mood = VIBES[set.vibe].mood;
        set.swing = VIBES[set.vibe].swing;
        apply(0);
        touched();
        app_say("AS THE VIBE HAS IT", "tempo, key, mood and swing");
    }
    if (down >> B_OCTDN & 1u)
        octave_step(-1);
    if (down >> B_OCTUP & 1u)
        octave_step(1);
    if (down >> B_HOME & 1u) {           /* HOME: the room at once, and from there the mischief; held, undo */
        ui.home_t = now | 1u;
        ui.was_home = ui.page == PAGE_ROOM;
        if (!ui.was_home)
            go_page(PAGE_ROOM);
    }
    if (ui.home_t && !(btn >> B_HOME & 1u)) {
        ui.home_t = 0;
        if (ui.was_home)
            go_page(PAGE_MISCHIEF);
    }
    if (ui.home_t && held(now, ui.home_t, HOLD_MS)) {
        ui.home_t = 0;
        tried(9);
        undo();
        ui.slate_t = now | 1u;
    }
    if (ui.slate_t && !(btn >> B_HOME & 1u))
        ui.slate_t = 0;
    if (ui.slate_t && held(now, ui.slate_t, 1400u)) {
        ui.slate_t = 0;
        clean_slate();
    }
    if (moved || keys != ui.keys || btn != ui.btn) {
        if (stare(now))
            ui.snug_t = now | 1u;        /* that is all he wanted */
        ui.idle_t = now;
    }
    if (down >> B_ARP & 1u)              /* SURPRISE: let go, new notes; held, a new sound */
        ui.arp_t = now | 1u;
    if (ui.arp_t && !(btn >> B_ARP & 1u)) {
        ui.arp_t = 0;
        surprise_notes();
    }
    if (ui.arp_t && held(now, ui.arp_t, HOLD_MS)) {
        ui.arp_t = 0;
        surprise_sound();
    }
    ui.keys = keys;
    ui.btn = btn;
    if (seen.now - seen.lit_t < 10u && seen.lit < 16u && ui.page != PAGE_BOXES)   /* a key lights as its note sounds */
        on |= 1u << WHITE[seen.lit];
    if (ui.playing) {                    /* and the black ones: who is up, the song, the dog */
        on |= (uint32_t)music_awake(&seen, WHO_G) << BLACK[0] | (uint32_t)music_awake(&seen, WHO_PANCAKE) << BLACK[1]
              | (uint32_t)music_awake(&seen, WHO_ZED) << BLACK[2] | (uint32_t)music_awake(&seen, WHO_PICKLES) << BLACK[3];
        if (seen.charge >= CHARGE_BUILD && now / 90u % 2u)
            on |= 1u << BLACK[10];
    }
    on |= (uint32_t)set.song << BLACK[4];
    plat_lights(btn | (ui.playing ? LED_PLAY_GREEN : 0u) | (set.caught ? 1u << B_SEQ : 0u), (keys & lit) | on,
                1u << B_OCTDN | 1u << B_OCTUP | 1u << B_ARP | 1u << B_HOME | 1u << B_EDIT | 1u << B_ENV | 1u << B_LFO | 1u << B_FX
                | 1u << B_GLO | 1u << B_PLAY | 1u << B_SEQ | 1u << B_SEL | 1u << B_REC | 1u << B_SAVE, lit, 1);
}

void app_input_only(void) { input(); }

/* left alone in the room, it says what you have not tried yet: one thing at a time, and never again once you have */
static const char *hint(uint32_t now)
{
    static const struct { uint8_t bit; const char *say; } HINT[11] = {{1, "turn ALGORITHM: calm to chaos"}, {11, "lost? tap GLO twice"},
        {0, "turn KNOB 1: dark to sparkly"}, {2, "white keys drop yarn"}, {3, "PRESETS: go somewhere else"}, {4, "tap ARP: a new tune"},
        {6, "REC wakes the dog"}, {5, "hold a black key on the right"}, {7, "SEQ: keep this loop"}, {8, "SAVE: put it in a box"},
        {9, "hold HOME to undo"}};
    uint32_t i, n = 0, k;
    if (ui.page || !ui.playing || now - ui.idle_t < 5000u || (now - ui.idle_t) / 4000u % 2u == 0u)
        return 0;
    for (i = 0; i < 11u; i++)
        n += !(set.tried >> HINT[i].bit & 1u);
    if (!n)
        return 0;
    k = (now - ui.idle_t) / 8000u % n;
    for (i = 0; i < 11u; i++)
        if (!(set.tried >> HINT[i].bit & 1u) && !k--)
            return HINT[i].say;
    return 0;
}

static void draw(uint32_t now)
{
    static const char *const PART_NAME[MUS_SECTIONS] = {"song: waking up", "song: finding their feet", "song: everybody", "song: a breather", "song: zoomies!",
        "song: just the cats", "song: settling down"};
    uint32_t i, first = knob_page() * 4u;
    view.m = &seen;
    view.v = &VIBES[set.vibe];
    view.page = ui.page;
    view.p = set.p;
    view.box = box_vibe;
    view.box_at = ui.box_at;
    view.love = ui.love_t ? now - ui.love_t : 0xFFFFu;
    view.huff = ui.huff_t ? now - ui.huff_t : 0xFFFFu;
    view.lap = ui.lap_t ? now - ui.lap_t : 0xFFFFu;
    view.here = ui.page_t ? now - ui.page_t : 0xFFFFu;
    view.stare = stare(now);
    view.snug = ui.snug_t ? now - ui.snug_t : 0xFFFFu;
    view.led = led;
    view.bpm = ((led ? play_bpm10 : set.bpm10) + 5u) / 10u;
    view.key = KEY_NAME[set.key];
    view.mood = MOOD_NAME[set.mood];
    view.lit = 4;
    view.right = 0;
    for (i = 0; i < 4u; i++) {
        view.knob[i] = PARAM[first + i].name;
        view.value[i] = (uint8_t)knob_value(i);
    }
    view.zooming = now < ui.zoom_until;
    view.help = &ASK[ui.asked];
    if (ui.page == PAGE_HELP) {
        view.big = ASK[ui.asked].name;
        view.small = ui.asked_by && ui.asked != ASK_BTN + B_GLO ? "press again to do it. GLO: back" : "GLO: back to the music";
    } else if (view.zooming) {
        view.big = "ZOOMIES";
        view.right = num(set.zoom);
        view.small = set.zoom < 10u ? "calm: hardly a whisker moves" : set.zoom < 40u ? "easy: a few notes, a gentle bat"
                     : set.zoom < 70u ? "busy: up and about" : "chaos: notes all over the place";
    } else if (now < ui.turned_until) {
        view.lit = ui.turned;
        view.big = PARAM[first + ui.turned].name;
        view.right = knob_says(ui.turned);
        view.small = param_what(first + ui.turned);
    } else if (seen.playing && seen.charge >= CHARGE_BUILD && (seen.charge == CHARGE_BUILD || seen.now - seen.slam_t < 192u)) {
        view.big = "MR. PICKLES";
        view.small = seen.charge == CHARGE_BUILD ? "has heard something" : "!!!";
    } else if (now < ui.say_until) {
        view.big = ui.say;
        view.small = ui.sub;
    } else if (!ui.page) {
        view.big = VIBES[set.vibe].name;
        view.small = !ui.playing ? "napping" : set.song ? PART_NAME[seen.section % MUS_SECTIONS] : set.caught ? "caught" : ui.edited ? "your sound" : MOOD_NAME[set.mood];
        if (now < ui.vibe_until)
            view.small = VIBES[set.vibe].what;
        if (hint(now))
            view.small = hint(now);
    } else {
        view.big = PAGE[ui.page].name;
        view.small = PAGE[ui.page].what;
    }
    snd_scope(view.scope);
    screen_draw(&view);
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
    if (box_dirty) {
        box_dirty = 0;
        if (plat_store_save(OBJ_BOXES, box, sizeof box) != 0)
            app_say("THE BOX", "did not close: try again");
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
    if (!strcmp(what, "yarn")) {         /* dropped, and still in the loop */
        for (*got = 0, i = 0; i < MUS_STEPS; i++)
            *got += mus.keep[i] != 0;
    } else if (!strcmp(what, "bpm"))
        *got = (set.bpm10 + 5) / 10;
    else if (!strcmp(what, "key"))
        *got = set.key;
    else if (!strcmp(what, "root"))
        *got = mus.root;
    else if (!strcmp(what, "mood"))
        *got = mus.mood;
    else if (!strcmp(what, "astray"))    /* stitches that are not where Zed wants them */
        for (*got = 0, i = 0; i < MUS_STEPS; i++)
            *got += mus.hook[i].deg != mus.home[i].deg || mus.hook[i].rank != mus.home[i].rank;
    else if (!strcmp(what, "stare"))
        *got = stare(plat_ms()) != 0;
    else if (!strcmp(what, "snug"))
        *got = ui.snug_t && plat_ms() - ui.snug_t < 3000u;
    else if (!strcmp(what, "asked"))
        *got = (int)ui.asked;
    else if (!strcmp(what, "toowide")) { /* words that do not fit */
        for (*got = 0, i = 0; i < NASK * 5u; i++)
            if (ASK[i / 5u].line[i % 5u] && text_w(&FONT_S, ASK[i / 5u].line[i % 5u]) > 212)
                printf("too wide: %s\n", ASK[i / 5u].line[i % 5u]), ++*got;
        for (i = 0; i < NASK; i++)
            *got += text_w(&FONT_B, ASK[i].name) > 224;
        for (i = 0; i < NPAGES * 4u; i++)
            if (PARAM[i].what && text_w(&FONT_XS, PARAM[i].what) > 224)
                printf("too wide: %s\n", PARAM[i].what), ++*got;
    } else if (!strcmp(what, "boxes")) {
        for (*got = 0, i = 0; i < NBOXES; i++)
            *got += box_vibe[i] != 0;
    } else if (!strcmp(what, "tried"))
        *got = set.tried;
    else if (!strcmp(what, "song"))
        *got = mus.song;
    else if (!strcmp(what, "part"))
        *got = mus.section;
    else if (!strcmp(what, "charge"))
        *got = mus.charge;
    else if (!strcmp(what, "bed"))
        *got = mus.bed;
    else if (!strcmp(what, "toy"))
        *got = mus.toy;
    else if (!strcmp(what, "led"))
        *got = led;
    else if (!strcmp(what, "playbpm"))
        *got = ((int)play_bpm10 + 5) / 10;
    else if (!strcmp(what, "caught"))
        *got = mus.caught;
    else if (!strcmp(what, "hook")) {    /* a number for how the hook goes */
        for (*got = 0, i = 0; i < MUS_STEPS; i++)
            *got = (*got * 31 + mus.hook[i].deg) & 0xFFFFFF;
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
