/* SPDX-License-Identifier: GPL-3.0-only */
/* Zoomies: the controls, what is kept, and the screen. docs/ARCHITECTURE.md has the design. Part of fm1-base's single compile,
 * after the platform: its gfx.c and announce.c are in scope. */
#include "play.h"
#include "pets/pets.h"
#include "ui/room.h"
#include "ui/help.h"

#define HOLD_MS 550u
#define TAP_MS 180u
#define TAP_HOME 250u                    /* shorter is a tap. Longer, and let go before HOLD_MS: never mind */
#define SLATE_MS 1400u                   /* HOME, held on after undo: everything afresh */
#define FOOT_MAX 40u                     /* the longest line at the foot of a card, and its end */
#define SAYS_BLACK "counted from the left. Tap GLO: back"
#define SAID_MAX 216u
#define ASK_MS 700u                      /* GLO, held on its own, asks a cat */

static const struct { const char *name, *what; } PARAM[NPAGES * 4u] = {       /* plain words, and the real ones for them */
    {"BRIGHT", "dark to sparkly (filter)"}, {"FUZZY", "smooth to scratchy (fold, drive, noise)"},
    {"BOUNCY", "long to short and snappy"}, {"DREAMY", "close up to far away"},
    {"SHAPE", "round to buzzy (waveform)"}, {"WIDE", "one voice to a crowd (detune)"},
    {"METAL", "wood to bells (FM)"}, {"CHONK", "adds weight underneath (sub)"},
    {"GROWL", "purr to snarl (wavefolder)"}, {"GRIT", "clean to filthy (overdrive)"},
    {"AIR", "adds breath and hiss (noise)"}, {"SQUELCH", "dry to wet and whistly (resonance)"},
    {"SOFT", "pounces to creeps in (attack)"}, {"LENGTH", "short to long (decay)"},
    {"TAIL", "stops to lingers (slow fade)"}, {"SNAP", "a bite at the start (filter envelope)"},
    {"SPEED", "slow sway to fast shiver (LFO rate)"}, {"AMOUNT", "still to seasick (LFO depth)"},
    {"WHERE", 0}, {"SWIRL", "steady to swimming (chorus)"},
    {"ECHO", "how much comes back (delay)"}, {"GAP", 0}, {"ROOMY", "cupboard to cathedral (reverb)"},
    {"PUMP", "breathes with the beat (ducking)"},
    {"PANCAKE", "how loud: the tune"}, {"ZED", "how loud: the sparkles"}, {"G", "how loud: the bass"}, {"PICKLES", "how loud: the warm chords"},
    {"TANGLE", "how much everyone's patterns change"}, {"LEAP", "jumps up and down (octaves)"}, {"TRIP", "stutters and stumbles"},
    {"LEASH", "steps before the tune starts over"},
    {"TEMPO", "beats a minute"}, {"KEY", "ask your band which one"}, {"MOOD", "happy, sad, or spooky"}, {"SWING", "marching to swaggering"},
};
static const struct { const char *name, *what; } PAGE[ALL_PAGES] = {
    {0, 0}, {"TONE", "what the sound is made of"}, {"CLAWS", "how rough it gets"}, {"TOUCH", "how each note starts and ends"},
    {"WIGGLE", "how the sound moves by itself"}, {"SPACE", "echoes, and the room they are in"}, {"THE CREW", "who is playing, and how loud"}, {"MISCHIEF", "hold a pet's key: just that one's"},
    {"THE BAND", "to fit in with yours. GLO: ask a cat"}, {"BOXES", "if it fits, it sits"}, {"ASK A CAT", 0},
    {"THE HOUSEHOLD", "how they feel, and how well they know you"}, {"HOUSE RULES", "turn KNOBS 1 to 3. They stay that way"},
    {"PAWS ON", "hold a white key. FX: in time"},
};
/* where the same button goes next: said beside the page's name, so that nobody has to guess that there is more */
static const char *const NEXT[ALL_PAGES] = {[PAGE_TONE] = "EDIT: CLAWS", [PAGE_CLAWS] = "EDIT: TONE", [PAGE_CREW] = "SEL: HEARTS", [PAGE_PETS] = "SEL: RULES",
    [PAGE_RULES] = "SEL: CREW", [PAGE_BAND] = "GLO: ASK", [PAGE_SPACE] = "FX: PAWS ON", [PAGE_PAWS] = "HOME: exit"};
/* HOUSE RULES: what holding a button has always changed, where it can be seen and turned */
#define PAWS_HELD "release black 11"
#if TRIAL_PERFORM                        /* (an experiment: PAWS ON has a third face, THE BAND. docs/contracts/performance.md) */
#define SAYS_IN_TIME "hold a white key. FX: the band"
#define SAYS_BAND "1-4 tap: ROOM. 13-16: FINISH"
#else
#define SAYS_IN_TIME "hold a white key. FX: not in time"
#endif
#if TRIAL_GROOVE                         /* (PAWS ON's fourth face, YOUR GROOVE: music/groove.h, docs/contracts/performance.md) */
#undef SAYS_BAND
#define SAYS_BAND "1-4: ROOM. 13-16: FINISH. FX: groove"
#define SAYS_GROOVE "tap 3 or more, then rest. HOME: exit"
#endif
enum { RULE_NOTES, RULE_MOODS, RULE_START, NRULES };
static const char *const RULE[4] = {"NOTES IN", "MOODS", "POWER ON", ""};

/* everything that is kept: where you were, whole */
static creation_t set;                   /* what is playing, as the player has it. Its phrase is only as of the last snap() */
static prefs_t pref;                     /* the player's own, whatever is playing */
static pets_t pets;
static pets_now_t pets_now;
static creation_t box[NBOXES];           /* the cardboard boxes */
static uint8_t box_full[NBOXES], box_vibe[NBOXES];       /* box_full: BOX_*. box_vibe: for the screen, 0 empty, BOX_SHUT one that can't be read */
/* how the boxes were found, for the screen and for a computer (load.h). NONE: flash has none, and it can't be told whether there ever were any. LOST: the household
 * remembers that some were packed, and none can be read. Nothing is written over LOST until a key is held for it */
enum { BOXES_NONE, BOXES_READ, BOXES_SOME, BOXES_LATER, BOXES_LOST, NBOXES_ARE };
static uint8_t boxes_found;              /* NONE, READ or LOST. The other two: boxes_are() */
enum { UNDO_NOTHING, UNDO_SONG, UNDO_BOX, UNDO_SOUND };     /* UNDO_SOUND: was.p has the sound knobs from before, was.vibe where that was, and nothing else of was counts */
static struct { uint8_t what, k, full, undone, newer; uint32_t at; const char *of; creation_t was; puts_t puts; } back;   /* what undo goes back to: a song, or what was in box k. of: what it takes
                                                                                         * away; undone: it has, at `at`, so the next one brings that back. newer: nothing was thrown since. puts: which notes of was are yours */

/* what is written to flash, and when. Each write is a moment's silence on the FM-1, so never often while it plays */
enum { KEEP_PLACE, KEEP_BOXES, KEEP_PETS, NKEEPS };
static struct { uint32_t at, last; uint8_t tries, failed, newer; } keep[NKEEPS];         /* at: when to, 0 nothing to write; newer: a later
                                                                                          * version's, not ours to write over */
static uint8_t keep_buf[BOXES_BYTES] PLAT_POOL;
#define KEEP_TRIES 4u

static struct {
    uint32_t keys, btn;
    uint32_t toys, was_home, home_t, arp_t, play_t;       /* when they went down, 0 once dealt with */
    uint32_t home_step, home_at;         /* what the screen said HOME will do: next_step() + 1, 0 not yet, and of which big change */
    uint32_t huff_t, yarn_t, sec_t, sel_t, undid, cheer, zoom_until, vibe_until, slate_t, box_t, box_k, box_at, love_t, idle_t, snug_t, lap_t, page_t;
    uint32_t tap_t, taps, tap_sum;       /* tempo, tapped */
    uint32_t seq_t, seq_back;            /* SEQ, still held since it caught; how many times round it has gone back */
    uint32_t own_t, own_k;               /* at THE BAND, the white key that is held */
    uint32_t pet_t, fx_t;                /* when that key went down; and FX */
    uint8_t pets_down, taps_due;         /* at MISCHIEF, the first four black keys: those that are held; and those that send somebody to bed, or get them up, if let go of now */
    uint8_t pet, tuned;                  /* the one TANGLE and LEASH are about, + 1. tuned: TANGLE or LEASH are not as the tune came */
    /* asking a cat: asking() */
    uint32_t learnt;                     /* the tune of yours that has been cheered already */
    uint32_t glo_t, glo_used, from;      /* GLO went down; it has been a question; the page to go back to */
    uint32_t asked, asked_t;             /* ASK_*, and when */
    uint32_t eat_keys, eat_btn;          /* pressed as a question: nothing to the music until let go */
    help_t card;
    char topic[24], note[32];
    char say[24], sub[40];               /* what just happened */
    uint32_t say_until, turned_until, warn_until, select_until;
    uint32_t guard_until;                /* a page just went by itself: the knobs wait a moment */
    uint16_t lean_keys;                  /* PAWS ON: the white keys that went down there and still are, a bit each */
    uint8_t in_time;                     /* .. PULSE and SWELL for WOBBLE and SHINE: until FX says otherwise, or it is switched off. (2, with TRIAL_PERFORM: THE BAND) */
    uint8_t paws_back;                   /* it is there for as long as black key 11 is held, and then back to this page, + 1. 0: it stays */
    uint8_t out_n;                       /* .. how many */
    uint32_t out_t;                      /* what is yours was taken out, just now: it can go back in */
    uint8_t out;                         /* .. and what that was: MINE_* */
    uint8_t page, turned, edited, playing, led;
} ui;
static view_t view;
static music_t seen;                     /* the music, as last looked at */
static float fade;
/* Writing to flash stops everything on the chip, the sound too, for up to 17 ms. Cut off in the middle of a wave that is a
 * click, so the main loop asks for quiet first (dip), waits until it can be heard, writes, and lets the sound back in */
#define DIP_FRAMES 384u                  /* the way down, and the way up: 9 ms each */
#define DIP_MS 28u                       /* asked for, to quiet at the speaker: up to a block's wait, the way down, two blocks on their way out */
#ifdef PLAT_WEB
#define WRITE_HEARD 0                    /* a browser writes without a sound: no dip, and no waiting for a good moment */
#else
#define WRITE_HEARD 1
#endif
static volatile uint8_t dip;             /* main loop: quiet, please */
static float dip_now = 1.0f;             /* audio interrupt */
static uint32_t dip_t;
static uint32_t boxes_odd(void)          /* how many can't be read */
{
    uint32_t i, n = 0;
    for (i = 0; i < NBOXES; i++)
        n += box_full[i] == BOX_ODD;
    return keep[KEEP_BOXES].newer || boxes_found == BOXES_LOST ? NBOXES : n;
}
static uint32_t boxes_are(void) { return keep[KEEP_BOXES].newer ? BOXES_LATER : boxes_found == BOXES_READ && boxes_odd() ? BOXES_SOME : boxes_found; }
/* at the boxes, when something isn't as it should be: that, and what to do */
static const char *const BOXES_SAY[NBOXES_ARE][2] = {[BOXES_SOME] = {"crossed out: can't be read", "hold one to pack over it"},
    [BOXES_LATER] = {"a later Zoomies packed these", "update, and they open"}, [BOXES_LOST] = {"these can't be read", "hold one: 16 new boxes"}};
static const char *boxes_say(uint32_t what) { return BOXES_SAY[boxes_are()][what]; }
#include "load.h"

/* PAWS ON: four white keys for each of the four, further right is further. Of two held for the same one the further counts. Worked out from the keys that are down, every time:
 * there is nothing that could be left on */
#define LEAN_KEYS 4u
static uint32_t lean_at(uint32_t what)   /* 1..4, 0: not held */
{
    uint32_t k = ui.lean_keys >> what * LEAN_KEYS & 15u, n = 0;
    for (; k; k >>= 1)
        n++;
    return n;
}
static void lean(void)
{
    uint32_t i;
    for (i = 0; i < NLEANS; i++)
        snd_lean(i, lean_at(i) ? 0.25f + 0.1875f * (float)lean_at(i) : 0.0f);
}
static void lean_drop(void)              /* let go of all of it, whatever is still held down: a key counts again once it goes down again */
{
    ui.lean_keys = 0;
    lean();
}

/* ---------------------------------------------------------------- sound --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port))    /* a clock, from the computer or the jack; and notes, which are yarn */
        if ((pkt & 15u) == 15u || (pkt & 15u) == 5u)
            play_led(pkt >> 8 & 0xFFu, port);
#if TRIAL_PERFORM
        else if (play_perform(pkt))
            ;
#endif
#if TRIAL_GROOVE
        else if (play_groove(pkt))
            ;
#endif
        else
            play_visit(pkt, port);
    fade += (1.0f - fade) * 0.004f;      /* it comes up over a second or two, not all at once */
    load_look(set.vibe);
#if ZOOMIES_MEASURE
    came();
    {
        uint32_t from = plat_ticks24();
        play_render(lr, n, (float)master_q12 / 4096.0f * fade);
        measured(set.vibe, plat_ticks24() - from);
    }
#else
    play_render(lr, n, (float)master_q12 / 4096.0f * fade);
#endif
    if (dip || dip_now < 1.0f) {
        const float by = (dip ? -1.0f : 1.0f) / (float)DIP_FRAMES;
        uint32_t i;
        for (i = 0; i < n; i++) {
            dip_now = fm_clampf(dip_now + by, 0.0f, 1.0f);
            lr[2u * i] = (int32_t)((float)lr[2u * i] * dip_now);
            lr[2u * i + 1u] = (int32_t)((float)lr[2u * i + 1u] * dip_now);
        }
    }
}

void app_panic(void)
{
    uint32_t f = plat_lock();
#if TRIAL_PERFORM
    music_halt(&mus);
#endif
    mus.playing = 0;
    midi_all_off(16);
    play_said = 2;                       /* (the screen says so too) */
    plat_unlock(f);
    lean_drop();
    snd_silence();
}

/* ------------------------------------------------------------- settings --- */
static void keep_by(uint32_t k, uint32_t wait, uint32_t apart)           /* in wait ms, and apart ms at least after the last write */
{
    uint32_t now = plat_ms(), at = now + wait;
    if (keep[k].newer)
        return;
    if (keep[k].failed && keep[k].at)
        return;                          /* it is trying again already */
    if (keep[k].failed && apart < 10000u)
        apart = 10000u;
    if (keep[k].last && (int32_t)(keep[k].last + apart - at) > 0)
        at = keep[k].last + apart;
    keep[k].at = at | 1u;
}

/* While it plays every write is heard, so your place is written once you have left things alone for ten seconds (if you never
 * do, after two minutes), and at least five minutes after the last time. Only a control arms a write, so switching off costs what has
 * happened since the last one, knobs and tune, never a box: usually under five minutes, more after a long listen with hands off.
 * Napping, it is written at once */
#define PLACE_APART 300000u
static uint32_t note_at, note_last;      /* when to look how far the tune has got (snap), 0 not to: in memory, so not heard */
static void touched(void)
{
    static uint32_t since;               /* the first change not written yet */
    uint32_t now = plat_ms();
    /* two seconds after a change, and thirty apart: a new tune counts its rounds on from here, and the website's examples
     * were made with it so. It does not wait for the write, which comes later */
    note_at = now + 2000u;
    if (note_last && (int32_t)(note_last + (ui.playing ? 30000u : 3000u) - note_at) > 0)
        note_at = note_last + (ui.playing ? 30000u : 3000u);
    note_at |= 1u;
    if (!ui.playing || !WRITE_HEARD) {
        keep_by(KEEP_PLACE, 2000u, ui.playing ? 30000u : 3000u);
        return;
    }
    if (!keep[KEEP_PLACE].at)
        since = now;
    keep_by(KEEP_PLACE, now - since < 110000u ? 10000u : 0u, keep[KEEP_PLACE].failed ? 10000u : PLACE_APART);
}

static void snap(creation_t *c);
static int keep_write(uint32_t k)        /* 0: it is in flash */
{
    static creation_t t;
    if (k == KEEP_PLACE) {
        snap(&t);                        /* as it goes right now */
        return plat_store_save(OBJ_SETTINGS, keep_buf, place_write(&t, &pref, keep_buf));
    }
    if (k == KEEP_BOXES)
        return plat_store_save(OBJ_BOXES, keep_buf, boxes_write(box, box_full, keep_buf));
    pets_write(&pets, keep_buf);
    return plat_store_save(OBJ_PETS, keep_buf, PETS_BYTES);
}

#if ZOOMIES_MEASURE
static int keep_timed(uint32_t k)        /* (a measuring build knows when it saves) */
{
    uint32_t from = save_begins();
    int r = keep_write(k);
    save_ends(from);
    return r;
}
#define keep_write keep_timed
#endif

static const profile_t *as_made(void) { return profile(set.vibe); }

static int is_edited(void)               /* the sound is not the vibe's own any more. (Turned back, it is) */
{
    const uint8_t *p = as_made()->p;     /* (a caught tune comes along to the next place, and its mischief with it) */
    return memcmp(set.p, p, P_TANGLE) != 0 || (!set.ph.caught && (ui.tuned || set.p[P_LEAP] != p[P_LEAP] || set.p[P_TRIP] != p[P_TRIP]));
}

static void take_vibe(uint32_t v)        /* its sound and its world; the tune's seed stays, and so does what is yours */
{
    const profile_t *t = profile(v);
    set.vibe = (uint8_t)v;
    if (!set.own) {
        set.bpm10 = t->bpm10;
        set.key = t->key;
        set.mood = t->mood;
        set.swing = t->swing;
    }
    if (set.ph.caught) {                 /* the tune you caught comes along: which notes play, and their mischief, too */
        memcpy(set.p, t->p, P_TANGLE);
    } else {
        memcpy(set.p, t->p, NPARAM);
        set.zoom = t->zoom;
        creation_fresh(&set, v);
        ui.tuned = 0;
    }
    ui.edited = 0;
}

static void apply(const puts_t *yours)   /* the music and the sound as set says, all at once. yours: which of its notes are, 0 not known */
{
    uint32_t i;
    ui.out_t = 0;
    lean_drop();
    play_become(&set, yours);
    for (i = 0; i < NPARAM; i++)
        snd_set(i, (float)set.p[i] / 100.0f);
    play_look(&seen);
    ui.edited = is_edited();
}

static void box_look(void)
{
    uint32_t i;
    for (i = 0; i < NBOXES; i++)
        box_vibe[i] = boxes_odd() == NBOXES ? BOX_SHUT : box_full[i] == BOX_FULL ? box[i].vibe + 1u : box_full[i] ? BOX_SHUT : 0u;
}

static int box_ours(uint32_t k)          /* may a computer write it, or empty it? Never what can't be read: that takes a key, held */
{
    return !keep[KEEP_BOXES].newer && boxes_found != BOXES_LOST && box_full[k] != BOX_ODD;
}

void app_init(void)
{
    int n, got, before;
    memset(&ui, 0, sizeof ui);
    memset(&back, 0, sizeof back);
    memset(keep, 0, sizeof keep);
#if FM1B_CPU2
    (void)plat_cpu2_set(1);              /* it can only start now. If it doesn't, one core does it all */
#endif
    n = plat_store_load(OBJ_SETTINGS, keep_buf, sizeof keep_buf);
    got = n > 0 ? place_read(keep_buf, (uint32_t)n, &set, &pref) : SAVE_FOREIGN;
    before = got == SAVE_OLDER;
    if (got != SAVE_OK) {
        memset(&set, 0, sizeof set);
        memset(&pref, 0, sizeof pref);
#ifdef PLAT_WEB
        pref.notes = NOTES_ALL;          /* (a browser has the one way in, and whoever plays through it chose it there) */
#endif
        set.ph.seed = 7;
        set.ph.song = 1;
        take_vibe(SHELF[0]);
    }
    keep[KEEP_PLACE].newer = got == SAVE_NEWER;
    memset(box_full, 0, sizeof box_full);
    n = plat_store_load(OBJ_BOXES, keep_buf, sizeof keep_buf);
    got = n > 0 ? boxes_read(keep_buf, (uint32_t)n, box, box_full) : SAVE_FOREIGN;
    before |= got == SAVE_OLDER;
    keep[KEEP_BOXES].newer = got == SAVE_NEWER;
    boxes_found = got == SAVE_OK || got == SAVE_OLDER ? BOXES_READ : got == SAVE_SHORT ? BOXES_LOST : BOXES_NONE;
    n = plat_store_load(OBJ_PETS, keep_buf, sizeof keep_buf);
    keep[KEEP_PETS].newer = pets_read(keep_buf, n > 0 ? (uint32_t)n : 0u, &pets) < 0;
    if (boxes_found == BOXES_NONE && pets.kept)          /* (flash says the same of nothing there and of nothing whole there: base/device/storage.c) */
        boxes_found = BOXES_LOST;
    box_look();
    pets_hello(&pets_now);
    ui.box_at = NBOXES;
    visit_from = pref.notes;
    ui.playing = !pref.asleep;
    play_init(set.ph.seed, set.vibe);
    mus.playing = ui.playing;
    apply(0);
    play_cmds();
    music_top(&mus);                     /* from the first bar */
    play_look(&seen);
    if (before) {                        /* once: what an older Zoomies kept can't be played by this one. Its two objects are written afresh. The pets still know you */
        app_say("A FRESH START", "older saves don't fit this one");
        ui.say_until += 4000u;
        keep_by(KEEP_PLACE, 3000u, 0);
        keep_by(KEEP_BOXES, 3500u, 0);
    }
}

/* ------------------------------------------------------------------- UI --- */
static void put(char *to, uint32_t size, const char *s)
{
    uint32_t n = 0;
    while (s && *s && n < size - 1u)
        to[n++] = *s++;
    to[n] = 0;
}

static uint32_t join(char *t, uint32_t n, uint32_t size, const char *s)
{
    put(t + n, size - n, s);
    while (t[n])
        n++;
    return n;
}

static void speak(const char *a, const char *b)          /* to a screen reader, with a breath between them */
{
    static char t[64];
    t[0] = '.', t[1] = ' ';
    put(t + 2, sizeof t - 2u, b ? b : "");
    ann_say(a, b && *b ? t : 0, ANN_NOW);
}

void app_say(const char *a, const char *b)   /* a few words at the foot of the screen, and to a screen reader */
{
    put(ui.say, sizeof ui.say, a);
    put(ui.sub, sizeof ui.sub, b);
    ui.say_until = plat_ms() + 1800u;
    ui.turned_until = ui.zoom_until = 0;
    if (ann_on())
        speak(ui.say, ui.sub);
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

static void newer(void) { app_say("A LATER ZOOMIES", "saved here. Update, and it opens"); }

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

static uint32_t knob_page(void)          /* at the boxes, the room's four; asking, those of the page you asked from */
{
    uint32_t p = ui.page == PAGE_HELP ? ui.from : ui.page;
    return p == PAGE_PETS || p == PAGE_RULES ? PAGE_CREW : p >= NPAGES ? PAGE_ROOM : p;
}

static void tried(uint32_t what)
{
    if (pref.tried >> what & 1u)
        return;
    pref.tried |= (uint16_t)(1u << what);
    touched();
}

static const char *const NOTES_SAY[NNOTES_IN] = {"notes in: the jack. Hold FX", "notes in: jack and USB. Hold FX", "notes in: none. Hold FX"};
static const char *const THEIR_NAME[4] = {"JUST G", "JUST PANCAKE", "JUST ZED", "JUST MR. PICKLES"};
static uint32_t whose_knob(void)         /* at MISCHIEF: the pattern TANGLE and LEASH are about. The tune's, or theirs whose key is held */
{
    static const uint8_t WHO[4] = {WHO_G, WHO_PANCAKE, WHO_ZED, WHO_PICKLES};
    return ui.pet ? music_does(&set.ph, WHO[(ui.pet - 1u) & 3u]) : (uint32_t)PAT_TUNE;
}

static uint32_t rule_at(uint32_t k) { return k == RULE_NOTES ? (pref.notes + 1u) % NNOTES_IN : k == RULE_MOODS ? !pref.moods_off : !pref.asleep; }     /* left to right: less, to more */
static const char *rule_is(uint32_t k)
{
    static const char *const IS[NRULES][3] = {{"NONE", "JACK", "BOTH"}, {"NO", "YES"}, {"ASLEEP", "PLAYING"}};
    return k < NRULES ? IS[k][rule_at(k)] : "";
}
static const char *rule_says(uint32_t k)
{
    static const char *const SAYS[NRULES][3] = {{"a clock may still lead", "a keyboard in the MIDI jack plays too", "USB too. Not our own notes, please!"},
        {"hearts stay out of the music", "hearts nudge the music a little"}, {"PLAY wakes them, after you switch on", "they play as soon as you switch on"}};
    return k < NRULES ? SAYS[k][rule_at(k)] : "";
}
static void rule_set(uint32_t k, uint32_t to)
{
    if (k == RULE_NOTES)
        visit_from = pref.notes = (uint8_t)((to + NNOTES_IN - 1u) % NNOTES_IN);
    else if (k == RULE_MOODS)
        pref.moods_off = !to;
    else
        pref.asleep = !to;
    touched();
}

static uint32_t knob_value(uint32_t k)   /* 0..100, where the ball sits on its thread */
{
    if (ui.page == PAGE_RULES)
        return k == RULE_NOTES ? rule_at(k) * 50u : k < NRULES ? rule_at(k) * 100u : 0u;
    if (ui.page == PAGE_MISCHIEF && (k == 0u || k == 3u)) {
        uint32_t pat = whose_knob();
        return !k ? set.ph.tan[pat] : set.ph.len[pat] * 100u / music_most(pat);
    }
    if (ui.page != PAGE_BAND)
        return set.p[knob_page() * 4u + k];
    switch (k) {
    case 0: return ((uint32_t)clamp((int32_t)(led ? play_bpm10 : set.bpm10), 400, 2200) - 400u) / 18u;
    case 1: return set.key * 100u / 11u;
    case 2: return set.mood * 100u / (NMOODS - 1u);
    default: return set.swing;
    }
}

static const char *knob_says(uint32_t k)
{
    if (ui.page == PAGE_RULES)
        return rule_is(k);
    if (ui.page == PAGE_BAND && k == 0u)
        return num((set.bpm10 + 5u) / 10u);
    if (ui.page == PAGE_BAND && k == 1u)
        return KEY_NAME[set.key];
    if (ui.page == PAGE_BAND && k == 2u)
        return MOOD_NAME[set.mood];
    if (ui.page == PAGE_MISCHIEF && k == 3u) {
        return num(set.ph.len[whose_knob()]);
    }
    return num(knob_value(k));
}

static void tempo(uint32_t bpm10)
{
    if (led) {
        app_say("FOLLOWING", "the clock that comes in sets it");
        return;
    }
    set.bpm10 = (uint16_t)clamp((int32_t)bpm10, 400, 2200);
    set.own = 1;
    play_ask(CMD_TEMPO, set.bpm10);
    touched();
}

static void turn_mischief(uint32_t k, int32_t d)         /* TANGLE: everybody's; LEASH: the tune's. With one of their keys held, only theirs */
{
    uint32_t pat = whose_knob(), i;
    if (!k) {
        uint32_t v = (uint32_t)clamp(set.ph.tan[pat] + d * 2, 0, 100);
        if (!ui.pet)
            pat = NPATS;
        for (i = 0; i < NPATS; i++)
            if (pat == i || pat == NPATS)
                set.ph.tan[i] = (uint8_t)v;
        play_ask(CMD_TANGLE, pat << 8 | v);
    } else {
        set.ph.len[pat] = (uint8_t)clamp(set.ph.len[pat] + d, 1, (int32_t)music_most(pat));
        play_ask(CMD_LEASH, pat << 8 | set.ph.len[pat]);
    }
    set.p[P_TANGLE] = set.ph.tan[PAT_TUNE];
    set.p[P_LEASH] = (uint8_t)(set.ph.len[PAT_TUNE] * 100u / music_most(PAT_TUNE));
    ui.tuned = 1;
    if (ui.pet)
        tried(13);
}

static void turn(uint32_t k, int32_t d)
{
    uint32_t p = knob_page() * 4u + k, now = plat_ms();
    if (ui.page == PAGE_RULES) {
        if (k >= NRULES)
            return;
        rule_set(k, (uint32_t)clamp((int32_t)rule_at(k) + (d > 0 ? 1 : -1), 0, k == RULE_NOTES ? 2 : 1));
    } else if (ui.page == PAGE_BAND) {
        set.own = 1;
        if (k == 0u) {
            tempo((uint32_t)clamp(((int32_t)set.bpm10 + 5) / 10 + d, 40, 220) * 10u);
            if (led)
                return;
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
        if (p == P_TANGLE || p == P_LEASH) {
            turn_mischief(k, d);
        } else {
            set.p[p] = (uint8_t)clamp(set.p[p] + d * 2, 0, 100);
            snd_set(p, (float)set.p[p] / 100.0f);
        }
        if (p == P_LEAP || p == P_TRIP)
            play_ask(CMD_CHAOS, (p - P_TANGLE) << 8 | set.p[p]);
        ui.edited = is_edited();
        pets_did(&pets, &pets_now, ui.page == PAGE_CREW || ui.page == PAGE_PETS ? PET_CREW + k : PET_TONE);
    }
    ui.turned = (uint8_t)k;
    ui.turned_until = now + 1800u;
    ui.say_until = ui.zoom_until = 0;
    touched();
    if (ann_on()) {
        char t[sizeof ui.sub];
        uint32_t n = join(t, 0, sizeof t, ui.page != PAGE_RULES && (p == P_WHERE || p == P_GAP) ? param_what(p) : knob_says(k));
        if (ui.page == PAGE_MISCHIEF && ui.pet && (k == 0u || k == 3u))
            join(t, join(t, n, sizeof t, ". "), sizeof t, THEIR_NAME[ui.pet - 1u]);
        speak(ui.page == PAGE_RULES ? RULE[k] : PARAM[p].name, t);
    }
}

/* the knobs are for this one now, or for everybody (0). What the foot said of a knob was about whoever it was before */
static void about_pet(uint32_t pet)
{
    if (pet != ui.pet)
        ui.turned_until = 0;
    ui.pet = (uint8_t)pet;
}
static int held_pet(void)                /* somebody's key is held, and is no tap: the foot says whose knobs they are */
{
    return ui.page == PAGE_MISCHIEF && ui.pet && !(ui.taps_due >> (ui.pet - 1u) & 1u);
}
static const char *pet_has(void)
{
    static char t[sizeof ui.sub];
    uint32_t pat = whose_knob(), n = join(t, 0, sizeof t, "TANGLE ");
    n = join(t, n, sizeof t, num(set.ph.tan[pat]));
    n = join(t, n, sizeof t, ", LEASH ");
    n = join(t, n, sizeof t, num(set.ph.len[pat]));
    join(t, n, sizeof t, ": just this one");
    return t;
}

static void let_go(void)                 /* of their keys, whoever's are held: nobody goes to bed for it */
{
    ui.pet = ui.pets_down = ui.taps_due = 0;
}

static void go_page(uint32_t p)
{
    if (p != ui.page) {
        ui.page_t = plat_ms() | 1u;
        let_go();
        if (ui.page != PAGE_HELP || p != PAGE_PAWS) {    /* (only asked something meanwhile: what is held is held still) */
            lean_drop();
            ui.paws_back = 0;
        }
    }
    ui.page = (uint8_t)p;
    ui.turned_until = ui.say_until = ui.zoom_until = ui.vibe_until = 0;
    ui.taps = 0;
    ui.box_t = ui.own_t = 0;             /* (a box you were pressing stays shut) */
    if (ann_on())
        ann_say(PAGE[p].name ? PAGE[p].name : VIBES[set.vibe].name, p == PAGE_BOXES ? boxes_say(0) : 0, ANN_NOW);
}

static void play(uint32_t on)
{
    if (on && !ui.playing)
        ui.lap_t = plat_ms() | 1u;       /* you're up! you're up! */
    ui.playing = (uint8_t)on;
    play_ask(CMD_PLAY, on);
    if (!on)
        lean_drop();
    if (!on) {                           /* quiet: a good moment to write things down */
        if (keep[KEEP_PLACE].at && !keep[KEEP_PLACE].failed)
            keep[KEEP_PLACE].at = note_at = (plat_ms() + 800u) | 1u;
        if (pets_now.news)
            keep_by(KEEP_PETS, 1500u, 60000u);
    }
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
        set.ph.bed |= (uint8_t)(1u << who);
    else
        set.ph.bed &= (uint8_t)~(1u << who);
    play_ask(CMD_CALL, who);
    music_call(&seen, who);
    pets_did(&pets, &pets_now, PET_CREW + who);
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
    pets_did(&pets, &pets_now, PET_DROP);
    app_say("MR. PICKLES", "has heard something");
}

/* the black keys, left to right: call each of them, the song on and off, then five to hold down. (The last one is PAWS ON: input) */
static void black(uint32_t k)
{
    static const uint8_t WHO[4] = {WHO_G, WHO_PANCAKE, WHO_ZED, WHO_PICKLES};
    static const struct { const char *name, *what; } TOY[5] = {{"STUTTER", "while you hold it"}, {"BACKWARDS", "while you hold it"},
        {"ZOOMIES!", "twice as fast"}, {"UP", "an octave higher"}, {"DIVE", "under water"}};
    if (k < 4u) {
        call(WHO[k]);
    } else if (k == 4u) {
        set.ph.song ^= 1u;
        set.ph.held = 0;
        play_ask(CMD_SONG, set.ph.song);
        music_song(&seen, set.ph.song);
        touched();
        app_say(set.ph.song ? "SONG" : "LOOP", !set.ph.song ? "everyone plays, all the time"
                : set.ph.caught ? "a whole one, out of your loop" : "it arranges itself");
    } else if (k < 10u) {
        app_say(TOY[k - 5u].name, TOY[k - 5u].what);
    }
}

static void tangle_shows(void)           /* the two knobs that are the tune's own, from the tune */
{
    set.p[P_TANGLE] = set.ph.tan[PAT_TUNE];
    set.p[P_LEASH] = (uint8_t)(set.ph.len[PAT_TUNE] * 100u / music_most(PAT_TUNE));
}

static void snap(creation_t *c)          /* everything, with the phrase as it goes right now, whatever they did to it */
{
    phrase_t h;
    music_take(&seen, &h);
    h.seed = set.ph.seed;
    h.caught = set.ph.caught;            /* (these four are what you asked for, even if it has yet to happen) */
    h.held = set.ph.held;
    h.song = set.ph.song;
    h.bed = set.ph.bed;
    if (c != &set)
        *c = set;
    c->ph = h;
    if (h.len[PAT_TUNE] != set.ph.len[PAT_TUNE] || h.tan[PAT_TUNE] != set.ph.tan[PAT_TUNE])
        c->p[P_LEASH] = (uint8_t)(h.len[PAT_TUNE] * 100u / music_most(PAT_TUNE));
}

static void become(const creation_t *to, const puts_t *yours)    /* all of it: from undo, out of a box, or from a computer */
{
    set = *to;
    apply(yours);
    touched();
}

static void undo_takes(const char *of)   /* the next undo is about this */
{
    back.what = UNDO_SONG;
    back.undone = 0;
    back.newer = 1;
    back.of = of;
}

static const char LEARNED[] = "the learned tune";        /* (told by where it is: the FM-1 has no strcmp) */
static void keep_for_undo(const char *of)
{
    undo_takes(of);
    snap(&back.was);
    back.puts = seen.puts;
}

static void box_put(uint32_t k, const creation_t *c, uint32_t full)      /* full: BOX_*, of c. What was there can be put back */
{
    back.what = UNDO_BOX;
    back.undone = 0;
    back.newer = 1;
    back.k = (uint8_t)k;
    back.full = box_full[k];
    memcpy(&back.was, &box[k], sizeof back.was);
    box_full[k] = (uint8_t)full;
    if (full)
        memcpy(&box[k], c, sizeof box[k]);
    boxes_found = BOXES_READ;
    box_look();
    keep_by(KEEP_BOXES, 0, 0);
}

/* Only the sound: the knobs before the mischief, all of them at one block of the audio or none (the interrupt is held off while its 28 targets are written:
 * a few dozen stores). From there each glides as a turned knob does. The music is asked nothing and told nothing: no play_become, nothing in the queue, and
 * a hand on PAWS ON stays on, over the new sound. docs/contracts/sound-only.md */
static void sound_put(const uint8_t *p)
{
    uint32_t i, f;
    memcpy(set.p, p, SOUND_KNOBS);
    f = plat_lock();
    for (i = 0; i < SOUND_KNOBS; i++)
        snd_set(i, (float)set.p[i] / 100.0f);
    plat_unlock(f);
    ui.edited = is_edited();
    touched();
}

static void sound_for_undo(void)         /* the next undo is about the sound as it is now, and about nothing else */
{
    undo_takes("the new sound");
    back.what = UNDO_SOUND;
    back.at = plat_ms();                 /* (so that a HOME that is being held for the one before does nothing: app_frame) */
    back.was.vibe = set.vibe;
    memcpy(back.was.p, set.p, SOUND_KNOBS);
}

static void undo_it(void)                /* and what it undid is what undo goes back to next */
{
    static creation_t t;
    static puts_t yours;
    uint32_t undone = back.undone ^ 1u;
    if (back.what == UNDO_SOUND) {       /* the tune goes on as it is: where it is, whose notes are whose, playing or not */
        memcpy(t.p, set.p, SOUND_KNOBS);
        sound_put(back.was.p);
        memcpy(back.was.p, t.p, SOUND_KNOBS);
    } else if (back.what == UNDO_SONG) {
        snap(&t);
        yours = seen.puts;
        become(&back.was, &back.puts);
        back.was = t;
        back.puts = yours;
    } else if (back.what == UNDO_BOX) {
        uint32_t full = back.full;
        memcpy(&t, &back.was, sizeof t);
        box_put(back.k, &t, full);
    }
    back.undone = (uint8_t)undone;
    back.at = plat_ms();
}

/* The last few times round, as they were heard. By the time you think "that was good" the boys have been at it again */
#define PAST 4u                          /* MUS_ROUND bars each: half a minute or so */
static struct { pass_t at[PAST]; creation_t before; puts_t puts; phrase_t caught; uint32_t done, since, w, n; uint8_t has; } past;    /* caught, has: what SEQ last held, as it was let go: the furthest back it goes */
static void remember(void)               /* once a frame. While SEQ is held it all stays as it was */
{
    if (ui.seq_t)
        return;
    if (passes.since != past.since) {    /* another tune: what came before it has nothing to do with it */
        past.since = passes.since;
        past.done = passes.done;
        past.n = 0;
    }
    if (passes.done != past.done) {
        past.done = play_last(&past.at[past.w++ % PAST]);
        past.n = past.n < PAST ? past.n + 1u : PAST;
    }
}

/* HOME, held: what it would do now (for TAP_HOME on the screen says so, and letting go from then on is changing your mind: nothing happens). The screen says it before it happens (draw), a cat says it when asked, and then it happens.
 *   the last thing you did goes first. Notes you threw, if that is what it was: out of the air, or the last handful in a caught tune, and then the one before that
 *   for ten seconds afterwards, once none are left: back in. The room's foot says so for as long as that is what it would do
 *   otherwise the last big change, there and back, for as long as you like */
enum { STEP_NONE, STEP_AIR_OUT, STEP_OUT, STEP_BACK, STEP_SONG, STEP_BOX, STEP_SOUND };
#define PUT_BACK_MS 10000u
static uint32_t next_step(void)
{
    uint32_t now = plat_ms(), air = music_aloft(&seen, 0) + music_aloft(&seen, 1), recent = ui.out_t && now - ui.out_t < PUT_BACK_MS && (ui.out == MINE_OUT ? seen.puts.out != 0u : seen.aired.any != 0u);
    uint32_t slot = back.what == UNDO_SONG ? STEP_SONG : back.what == UNDO_BOX ? STEP_BOX : back.what == UNDO_SOUND && back.was.vibe == set.vibe && memcmp(back.was.p, set.p, SOUND_KNOBS) ? STEP_SOUND : STEP_NONE;      /* (a sound that is the one playing is nothing to go back to) */
    if (slot && back.newer && !(back.undone && now - back.at >= PUT_BACK_MS && (air || seen.puts.in)))
        return slot;
    if (seen.puts.in && seen.puts.latest)     /* (some may hang in the air from before it was caught: the last thrown goes first) */
        return STEP_OUT;
    return air ? STEP_AIR_OUT : seen.puts.in ? STEP_OUT : recent ? STEP_BACK : slot;
}

static uint32_t count(char *t, uint32_t n, uint32_t size, uint32_t of)   /* "1 note", "3 notes" */
{
    n = join(t, n, size, num(of));
    return join(t, n, size, of == 1u ? " note" : " notes");
}

static const char *step_says(void)       /* in one line */
{
    static char t[sizeof ui.sub];
    uint32_t n, step = next_step(), yours = music_aloft(&seen, 0);
    switch (step) {
    case STEP_AIR_OUT:
        if (!yours)
            return "removes his answer";
        n = count(t, join(t, 0, sizeof t, "removes your "), sizeof t, yours);
        if (music_aloft(&seen, 1))
            join(t, n, sizeof t, ", and his answer");
        return t;
    case STEP_OUT:
        n = music_rings(&seen, music_handful(&seen));
        if (n == 1u)
            return "removes your last note";
        count(t, join(t, 0, sizeof t, "removes your last "), sizeof t, n);
        return t;
    case STEP_BACK: return "puts your notes back in";
    case STEP_SONG:
    case STEP_SOUND:
        n = join(t, 0, sizeof t, back.undone ? "brings back " : "back to before ");
        join(t, n, sizeof t, back.of);
        return t;
    case STEP_BOX: return back.undone ? "changes the box again" : "puts the box back as it was";
    default: return "nothing to undo";
    }
}

static const char *title(const creation_t *s);
static int undo(void)                    /* 1: there is more to come if HOME is held on. Taking out a few notes never leads to a clean slate */
{
    char t[sizeof ui.sub];
    uint32_t step = next_step(), n, left, i;
    if (step == STEP_AIR_OUT || step == STEP_OUT || step == STEP_BACK) {
        uint32_t what = step == STEP_AIR_OUT ? MINE_AIR_OUT : step == STEP_OUT ? MINE_OUT : ui.out == MINE_AIR_OUT ? MINE_AIR_BACK : MINE_BACK;
        n = step == STEP_AIR_OUT ? music_aloft(&seen, 0) : music_rings(&seen, music_handful(&seen));
        play_ask(CMD_MINE, what);
        mine(&seen, what);
        left = music_rings(&seen, seen.puts.in) + music_aloft(&seen, 0);
        ui.yarn_t = 0;
        touched();
        if (step == STEP_BACK) {
            ui.out_t = 0;
            app_say(ui.out_n ? "NOTES RESTORED" : "ANSWER RESTORED", what == MINE_BACK ? "in the tune again, and they stay" : "round again, until they fade");
            return 0;
        }
        ui.out_t = plat_ms() | 1u;
        ui.out = (uint8_t)what;
        ui.out_n = (uint8_t)n;
        i = join(t, 0, sizeof t, n ? "REMOVED: " : "ANSWER REMOVED");
        if (n)
            join(t, join(t, i, sizeof t, num(n)), sizeof t, n == 1u ? " NOTE" : " NOTES");
        if (left) {
            char more[sizeof ui.sub];
            join(more, join(more, 0, sizeof more, num(left)), sizeof more, " more of yours. Hold HOME: remove");
            app_say(t, more);
        } else {
            app_say(t, "hold HOME again: put back");
        }
        return 0;
    }
    if (step == STEP_NONE) {
        app_say("NOTHING TO UNDO", "keep holding: clean slate");
        return 1;
    }
    ui.undid = 1;
    undo_it();
    ui.huff_t = 0;                       /* (just as it was: good) */
    if (back.what == UNDO_BOX) {
        ui.box_at = back.k;
        app_say(box_full[back.k] == BOX_FULL ? title(&box[back.k]) : "UNDONE", box_full[back.k] ? "is back in its box" : "that box is empty again");
    } else {
        join(t, join(t, 0, sizeof t, back.of), sizeof t, ". Hold on: clean slate");
        app_say(back.what == UNDO_SOUND ? back.undone ? "OLD SOUND" : "NEW SOUND" : back.undone ? "UNDONE" : "BACK AGAIN", t);
    }
    return 1;
}

/* HOME, held on: everything as the vibe has it, everyone up, from the first bar. The boxes stay, and undo undoes it */
static void clean_slate(void)
{
    if (ui.undid)                        /* HOME undid something on the way here: from where you were, not from there */
        undo_it();
    ui.undid = 0;
    keep_for_undo("the clean slate");
    set.own = set.ph.caught = set.ph.held = set.ph.bed = 0;
    set.ph.song = 1;
    set.ph.cheer = 0;
    set.octave = 0;
    take_vibe(set.vibe);
    apply(0);
    play_ask(CMD_SONG, 1);
    if (!ui.playing)
        play(1);
    ui.page = PAGE_ROOM;
    ui.paws_back = 0;
    ui.box_at = NBOXES;
    touched();
    app_say("CLEAN SLATE", "hold HOME if you want it back");
}

static uint32_t title_of(const creation_t *s)
{
    uint32_t h = s->ph.seed ^ s->vibe * 0x9E3779B1u ^ s->bpm10 * 0x85EBCA6Bu, i;
    for (i = 0; i < NPARAM; i++)
        h = (h ^ s->p[i]) * 0x01000193u;
    for (i = 0; i < 32u; i++)            /* and how the tune goes at home: catching it, or a tune of yours, makes it another one. Wandering doesn't */
        h = (h ^ s->ph.home[i]) * 0x01000193u;
    return h ^ h >> 15;
}
static const char *title(const creation_t *s)    /* a name from what is in it: the same song, the same name */
{
    static const char *const A[16] = {"SLEEPY", "FUZZY", "HUNGRY", "SNEAKY", "GRUMPY", "TINY", "CHONKY", "DIZZY", "COZY", "FERAL",
        "VELVET", "MOONLIT", "SPICY", "WOBBLY", "FANCY", "HAUNTED"};
    static const char *const B[16] = {"MITTENS", "BISCUIT", "WHISKERS", "SOCKS", "NOODLE", "PICKLE", "TOEBEANS", "LOAF", "GOBLIN",
        "DUMPLING", "WAFFLE", "BLANKET", "SARDINE", "MUFFIN", "THUNDER", "PUDDLE"};
    static char t[20];
    uint32_t h = title_of(s), i;
    put(t, sizeof t, A[h & 15u]);
    for (i = 0; t[i]; i++)
        ;
    t[i++] = ' ';
    put(t + i, sizeof t - i, B[h >> 4 & 15u]);
    return t;
}

static void pack(uint32_t k)
{
    static creation_t t;
    if (keep[KEEP_BOXES].newer) {
        newer();
        return;
    }
    snap(&t);
    box_put(k, &t, BOX_FULL);
    ui.box_at = k;
    ui.love_t = plat_ms() | 1u;
    pets_did(&pets, &pets_now, PET_KEEP);
    keep_by(KEEP_PETS, 3000u, ui.playing && WRITE_HEARD ? 300000u : 60000u);
    app_say(title(&box[k]), t.ph.caught ? "is in the box, caught as it goes" : "is in the box, and will carry on");
}

static void unpack(uint32_t k)
{
    keep_for_undo("the opened box");
    become(&box[k], 0);
    ui.box_at = k;
    if (!ui.playing)
        play(1);
    app_say(title(&box[k]), box[k].ph.caught ? "is out of the box, still caught" : "is out of the box, and carries on");
}

/* Held still, the patterns go on sliding against each other if one of them doesn't go into the longest: never the same bar over and over */
static int slides(void)
{
    uint32_t n[NPATS], most = 0, i;
    for (i = 0; i < NPATS; i++) {
        n[i] = i == PAT_CHORD ? 16u * seen.pace * seen.len[i] : seen.len[i];
        most = n[i] > most ? n[i] : most;
    }
    for (i = 0; i < NPATS; i++)
        if (n[i] && most % n[i])
            return 1;
    return 0;
}
static int all_still(void)               /* TANGLE is at nothing, for everybody */
{
    return !(set.ph.tan[PAT_TUNE] | set.ph.tan[PAT_SPARK] | set.ph.tan[PAT_BASS] | set.ph.tan[PAT_CHORD]);
}

static void catch_it(void)               /* the loop as it goes right now, held; again lets it wander */
{
    uint32_t on = !set.ph.caught;
    ui.seq_t = on ? plat_ms() | 1u : 0;
    ui.seq_back = 0;
    if (on)
        snap(&past.before), past.puts = seen.puts;
    else {
        music_take(&seen, &past.caught);
        past.has = 1;
        past.n = 0;
    }
    set.ph.caught = set.ph.held = (uint8_t)on;
    play_ask(CMD_CATCH, on);
    music_catch(&seen, on);
    if (on) {
        ui.love_t = plat_ms() | 1u;
        pets_did(&pets, &pets_now, PET_CATCH);
    }
    ui.yarn_t = 0;
    ui.edited = is_edited();
    touched();
    ui.huff_t = 0;
    app_say(on ? "CAUGHT IT" : "LET GO", !on ? (all_still() ? "free, but TANGLE at 0 holds them" : "the boys can get at it again")
            : slides() ? "notes held, lengths still sliding" : "all our patterns, held still");
}

/* SEQ, held on: not this time round but the last, then the one before. As it was heard, with who was playing. The knobs stay where they
 * are, and undo goes back to before SEQ, however far this went */
static void catch_earlier(uint32_t now)
{
    static const char *const AGO[] = {"LAST TIME ROUND", "2 TIMES ROUND AGO", "3 TIMES ROUND AGO", "4 TIMES ROUND AGO", "5 TIMES ROUND AGO", "6 TIMES ROUND AGO",
        "7 TIMES ROUND AGO", "8 TIMES ROUND AGO"};
    const pass_t *p;
    uint32_t ago, last = ui.seq_back == past.n && past.has;      /* beyond them all: what was caught before */
    phrase_t h;
    ui.seq_t = now | 1u;
    if (ui.seq_back >= past.n + past.has) {
        app_say(ui.seq_back ? "THAT'S AS FAR BACK" : "CAUGHT IT", ui.seq_back ? "as Zed remembers. It's caught" : "nothing further back yet");
        ui.seq_t = ui.seq_back = 0;
        return;
    }
    if (!ui.seq_back) {
        undo_takes("going back");
        back.was = past.before;
        back.puts = past.puts;
    }
    p = &past.at[(past.w - 1u - ui.seq_back++) % PAST];
    h = last ? past.caught : p->ph;
    h.caught = h.held = 1;
    h.song = set.ph.song;
    h.bed = set.ph.bed;
    memcpy(h.home, h.cur, sizeof h.home);        /* (caught: so it is home) */
    memcpy(h.away, h.way, sizeof h.away);
    set.ph = h;
    tangle_shows();
    ui.out_t = 0;
    play_become(&set, 0);
    ago = seen.step / (16u * MUS_ROUND) - p->turn;
    play_look(&seen);
    touched();
    if (last)
        app_say("WHAT YOU CAUGHT", "before this. It's caught again");
    else
        app_say(ago - 1u < sizeof AGO / sizeof AGO[0] ? AGO[ago - 1u] : "A WHILE AGO", "caught. Hold on: further back");
}

static void drop(uint32_t k, uint32_t now)       /* a white key: yarn. In a caught loop it stays, so undo takes it out again */
{
    if (!ui.playing)
        play(1);
    if (set.ph.caught && (!ui.yarn_t || now - ui.yarn_t > 4000u))
        app_say("INTO THE TUNE", "caught, so it stays. HOME, held: remove");
    back.newer = 0;                      /* (this is the last thing you did now) */
    ui.out_t = 0;
    ui.yarn_t = now | 1u;
    play_ask(CMD_DROP, k);
    pets_did(&pets, &pets_now, PET_YARN);
    if (set.ph.caught)
        touched();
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
    if (!led)                            /* (else it has been said whose tempo it is) */
        app_say(num((set.bpm10 + 5u) / 10u), "beats a minute");
}

static void change_vibe(int32_t d)
{
    uint32_t now = plat_ms();
    if (ui.edited && now >= ui.warn_until) {     /* your sound is not thrown away by a bump */
        ui.warn_until = now + 2500u;
        app_say("TURN AGAIN", "leaving drops your sound changes");
        return;
    }
    keep_for_undo("the new place");
    if (set.ph.caught)
        snap(&set);
    take_vibe(shelf_next(set.vibe, d));
    apply(set.ph.caught ? &back.puts : 0);       /* (a caught tune comes along, and what is yours in it) */
    pets_did(&pets, &pets_now, PET_NEW);
    touched();
    let_go();
    ui.page = PAGE_ROOM;
    ui.paws_back = 0;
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
    uint8_t tan[NPATS];
    keep_for_undo("the new tune");
    memcpy(tan, set.ph.tan, sizeof tan);
    set.ph.seed = chance();
    creation_fresh(&set, set.vibe);      /* (and a tune you had caught goes) */
    memcpy(set.ph.tan, tan, sizeof tan);         /* TANGLE is how you play; the lengths are part of the idea */
    tangle_shows();
    past.has = 0;
    apply(0);
    pets_did(&pets, &pets_now, PET_NEW);
    touched();
    ui.huff_t = plat_ms() | 1u;
    app_say("NEW TUNE", "Zed liked the old one (hold HOME)");
}

static void surprise_sound(void)         /* a stretch of the vibe, not a leap out of it */
{
    uint32_t i;
    keep_for_undo("the new sound");
    for (i = 0; i < P_PANCAKE; i++)      /* (how loud each is, and the mischief, stay: those are not the sound) */
        if (i < 4u)
            set.p[i] = 50;
        else if (i == P_WHERE || i == P_GAP)
            set.p[i] = (uint8_t)(chance() % 101u);
        else if (i == P_PUMP)
            set.p[i] = as_made()->p[i];
        else
            set.p[i] = (uint8_t)clamp(as_made()->p[i] + (int32_t)(chance() % 61u) - 30, 0, 100);
    for (i = 0; i < P_PANCAKE; i++)
        snd_set(i, (float)set.p[i] / 100.0f);
    ui.edited = 1;
    pets_did(&pets, &pets_now, PET_NEW);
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

/* ------------------------------------------------------------- ask a cat --- */
/* GLO is the question. The rules, all of them:
 *   tapped                      THE BAND; from there, this page; from here, back to the page you came from
 *   held, and something touched  whatever it is, it is explained, and does nothing else. At once: GLO being down is enough
 *   held on its own, ASK_MS     this page. Let go, and it stays, for as long as you like
 *   on this page                everything is explained and nothing is done, however often it is pressed. GLO held: GLO itself
 * What was already held down when GLO went down goes on as it was: a held key's effect ends when it is let go, here too, and a hold that was still being counted (HOME, a box ..) is called off. What was pressed as a question
 * stays one until it is let go, so nothing goes off on the way out. The music, a clock and the saving never notice. */
static uint32_t whose(void)              /* whose words: everybody's, or theirs where G has the tune */
{
    return seen.led ? OF_G : OF_ALL;
}

static uint32_t note_of(uint32_t about)  /* how that is right now: NOTE_* */
{
    static const uint8_t WHO[4] = {WHO_PANCAKE, WHO_ZED, WHO_G, WHO_PICKLES}, KEY[4] = {WHO_G, WHO_PANCAKE, WHO_ZED, WHO_PICKLES};
    uint32_t p = about - ASK_KNOB, who = 4;
    if (about >= ASK_KNOB + P_PANCAKE && about <= ASK_KNOB + P_PICKLES)
        who = WHO[p - P_PANCAKE];
    if (about >= ASK_BLACK && about < ASK_BLACK + 4u)
        who = KEY[about - ASK_BLACK];
    if (who < 4u) {
        int bed = set.ph.bed >> who & 1u, key = about >= ASK_BLACK;
        return bed ? (who == WHO_PICKLES ? NOTE_DOG_UP : NOTE_IN_BED) : !music_awake(&seen, who) ? NOTE_RESTING
               : !key ? NOTE_NONE : who == WHO_PICKLES ? NOTE_DOG_ASLEEP : NOTE_AWAKE;
    }
    switch (about) {
    case ASK_KNOB + P_SPEED: return set.p[P_AMOUNT] < 3u ? NOTE_STILL : NOTE_NONE;
    case ASK_KNOB + P_WHERE: return NOTE_W0 + set.p[P_WHERE] * 399u / 10000u;
    case ASK_KNOB + P_GAP: return set.p[P_ECHO] < 3u && set.p[P_DREAMY] <= 50u ? NOTE_NO_ECHO : NOTE_G0 + set.p[P_GAP] * 599u / 10000u;
    case ASK_KNOB + P_TANGLE: return set.ph.caught ? NOTE_CAUGHT_STILL : !set.ph.tan[PAT_TUNE] ? NOTE_LOCKED : NOTE_NONE;
    case ASK_KNOB + P_LEASH: return seen.mine ? NOTE_MINE : NOTE_NONE;
    case ASK_KNOB + P_LEAP: case ASK_KNOB + P_TRIP: return seen.stir < 10u ? NOTE_TOO_CALM : whose() == OF_G ? NOTE_HIS : NOTE_NONE;
    case ASK_KNOB + NPARAM: return led ? NOTE_CLOCK : NOTE_NONE;
    case ASK_PRESETS: return set.ph.caught ? NOTE_CAUGHT_ALONG : NOTE_NONE;
    case ASK_YARN: return set.ph.caught ? NOTE_CAUGHT_STAYS : seen.mine ? NOTE_MINE : !music_awake(&seen, WHO_PANCAKE) ? NOTE_NOBODY : NOTE_NONE;
    case ASK_TAP: return led ? NOTE_CLOCK_TAP : NOTE_NONE;
    case ASK_EMPTY: case ASK_FULL: case ASK_ODD: case ASK_BTN + B_SAVE:
        return keep[KEEP_BOXES].newer ? NOTE_NEWER : keep[KEEP_BOXES].failed ? NOTE_UNSAVED : NOTE_NONE;
    case ASK_RULE + RULE_START: return pref.asleep ? NOTE_STARTS_ASLEEP : NOTE_STARTS_UP;
    case ASK_RULE + RULE_NOTES: case ASK_BTN + B_FX: return NOTE_NOTES_JACK + pref.notes;
    case ASK_RULE + RULE_MOODS: case ASK_BTN + B_SEL: return pref.moods_off ? NOTE_MOODS_OUT : NOTE_MOODS_IN;
    case ASK_BTN + B_HOME: return next_step() == STEP_NONE ? NOTE_NO_UNDO : NOTE_NONE;
    case ASK_BTN + B_ARP: return set.ph.caught ? NOTE_CAUGHT_GOES : NOTE_NONE;
    case ASK_BTN + B_SEQ: return set.ph.caught ? NOTE_CAUGHT : all_still() ? NOTE_FREE_STILL : NOTE_WANDERS;
    case ASK_BTN + B_PLAY: return !ui.playing ? NOTE_NAPPING : pref.asleep ? NOTE_STARTS_ASLEEP : NOTE_NONE;
    case ASK_BLACK + 5: case ASK_BLACK + 6: case ASK_BLACK + 7: case ASK_BLACK + 8: return whose() == OF_G ? NOTE_HIS : NOTE_NONE;
    case ASK_BLACK + 4: return set.ph.song ? NOTE_SONG : NOTE_LOOP;
    default: return NOTE_NONE;
    }
}

/* what there is to try, in the order of a first few minutes: said in the room when it is quiet, and on the help page */
#define NHINTS 14u
static const struct { uint8_t bit; const char *say, *first; } HINT[NHINTS] = {{0, "turn KNOB 1: dark to sparkly", "First, try KNOB 1."},
    {11, "hold GLO: ask a cat", 0}, {2, "white keys drop yarn", "Next, try a white key."},
    {12, "throw a few, then stop: he answers", "Throw a few keys, then stop."}, {1, "ALGORITHM: calm to chaos", "Next, try ALGORITHM."},
    {7, "SEQ: hold it still, just so", "Like the tune? Press SEQ."}, {8, "SAVE, then a white key: keep it", "Next, try SAVE."},
    {4, "tap ARP: a new tune", "Next, tap ARP."}, {9, "hold HOME to undo", "Next, hold HOME: undo."},
    {13, "HOME, then hold a pet's key and turn", "Next, tap HOME: MISCHIEF."}, {3, "PRESETS: go somewhere else", "Next, try PRESETS."},
    {6, "REC: call the big drop", "Next, REC. Brace yourself."}, {5, "hold a black key on the right", "Next, hold black key 8."},
    {14, "last black key, held: bend the sound", "Next, hold black key 11."}};

/* one card, looked up when it is asked for and left alone after that. white: which of them, for the boxes */
static void explain(uint32_t about, uint32_t white)
{
    const ask_t *a = ask_card(about, whose());
    uint32_t i, n, note = note_of(about);
    ui.asked = about;
    ui.asked_t = plat_ms();
    ui.card.a = a;
    ui.card.name = a->name;
    if (!a->name) {                      /* a knob: which one it is, and what it is now */
        n = join(ui.topic, 0, sizeof ui.topic, "KNOB 1: ");
        ui.topic[5] = (char)('1' + (about - ASK_KNOB) % 4u);
        join(ui.topic, n, sizeof ui.topic, PARAM[about - ASK_KNOB].name);
        ui.card.name = ui.topic;
    }
    ui.note[0] = 0;
    if (note) {
        put(ui.note, sizeof ui.note, NOTE[note]);
    } else if (about == ASK_BTN + B_HOME) {      /* (what a hold would do, right now) */
        put(ui.note, sizeof ui.note, step_says());
        ui.note[0] = (char)(ui.note[0] - 'a' + 'A');
    } else if (about == ASK_FULL) {
        n = join(ui.note, 0, sizeof ui.note, "In it: ");
        join(ui.note, n, sizeof ui.note, title(&box[white]));
    } else if (about == ASK_KNOB + NPARAM + 2u) {
        n = join(ui.note, 0, sizeof ui.note, "Now: ");
        join(ui.note, n, sizeof ui.note, MOOD_NAME[set.mood]);
    } else if (about == ASK_HELLO) {     /* what you have not tried yet, if there is something */
        for (i = 0; i < NHINTS; i++)
            if (!(pref.tried >> HINT[i].bit & 1u) && HINT[i].first) {
                put(ui.note, sizeof ui.note, HINT[i].first);
                break;
            }
    }
    ui.card.note = ui.note[0] ? ui.note : 0;
    if (ann_on()) {
        static char t[SAID_MAX];
        n = join(t, 0, sizeof t, ". ");
        for (i = 0; i < 4u && a->line[i]; i++) {
            n = join(t, n, sizeof t, a->line[i]);
            n = join(t, n, sizeof t, " ");
        }
        if (ui.card.note) {
            n = join(t, n, sizeof t, ui.card.note);
            n = join(t, n, sizeof t, " ");
        }
        join(t, n, sizeof t, about >= ASK_BLACK && about < ASK_RULE ? "Counted from the left. Tap GLO to go back." : "Tap GLO to go back.");
        ann_say(ui.card.name, t, ANN_NOW);
    }
}

static void open_help(void)
{
    ui.from = ui.page;
    ui.page = PAGE_HELP;
    let_go();
    ui.fx_t = ui.seq_t = ui.home_t = ui.arp_t = ui.play_t = ui.slate_t = ui.box_t = ui.sel_t = ui.own_t = 0;
    ui.turned_until = ui.say_until = ui.zoom_until = ui.vibe_until = 0;
    ui.taps = 0;
    tried(11);
}

static uint32_t least(uint32_t a, uint32_t b) { return a < b ? a : b; }
static int held(uint32_t now, uint32_t since, uint32_t ms) { return (int32_t)(now - since) >= (int32_t)ms; }

static int lean_held(uint32_t keys)      /* those that were let go of, are. 1, always */
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
    uint32_t i, was = ui.lean_keys;
    for (i = 0; i < 16u; i++)
        if (!(keys >> WHITE[i] & 1u))
            ui.lean_keys &= (uint16_t)~(1u << i);
    if (ui.lean_keys != was)
        lean();
    return 1;
}

/* 1: this pass is a question, and dealt with. 0: it is for the music */
static int asking(uint32_t keys, uint32_t btn, const int32_t *enc, uint32_t now)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t hit = keys & ~ui.keys, down = btn & ~ui.btn, glo = btn >> B_GLO & 1u, about = NASK, white = 0, i, lit = 0, toys = 0;
    int knob = 0, opened = 0;
    if (down >> B_GLO & 1u) {
        ui.glo_t = now | 1u;
        ui.glo_used = 0;
    }
    down &= ~(1u << B_GLO);
    for (i = 0; i < NE; i++)
        if (enc[i]) {
            static const uint8_t ABOUT[NE] = {[EN_SELECT] = ASK_SELECT, [EN_ALGO] = ASK_ALGO, [EN_PRESET] = ASK_PRESETS};
            about = i < EN_K1 ? ABOUT[i] : (ui.page == PAGE_HELP ? ui.from : ui.page) != PAGE_RULES ? ASK_KNOB + knob_page() * 4u + i - EN_K1
                    : i - EN_K1 < NRULES ? ASK_RULE + i - EN_K1 : ASK_HELLO;
            knob = 1;
        }
    if (ui.page != PAGE_HELP) {
        if (!ui.glo_t)
            return 0;
        if (!glo) {                      /* tapped */
            ui.glo_t = 0;
            if (ui.page != PAGE_BAND) {
                go_page(PAGE_BAND);
                return 0;
            }
            open_help();
            opened = 1;
        } else if (hit || down || about < NASK || held(now, ui.glo_t, ASK_MS)) {
            open_help();
            ui.glo_used = opened = 1;
        } else {
            return 0;
        }
    }
    for (i = 0; i < 16u; i++) {
        lit |= 1u << WHITE[i];
        if (hit >> WHITE[i] & 1u) {
            white = i;
            about = ui.from == PAGE_BOXES ? (box_vibe[i] == BOX_SHUT ? ASK_ODD : box_full[i] ? ASK_FULL : ASK_EMPTY) : ui.from == PAGE_BAND ? ASK_TAP : ui.from == PAGE_PAWS ? (TRIAL_GROOVE && ui.in_time == 3u ? ASK_GROOVE : TRIAL_PERFORM && ui.in_time == 2u ? ASK_ROOM + (i >= 12u) : (ui.in_time && i < (TRIAL_PUNCH ? 4u : 2u) * LEAN_KEYS ? ASK_TIMED : ASK_PAW) + i / LEAN_KEYS) : ASK_YARN;
            knob = 0;
        }
    }
    for (i = 0; i < 11u; i++) {
        lit |= 1u << BLACK[i];
        if (hit >> BLACK[i] & 1u) {
            about = ASK_BLACK + i;
            knob = 0;
        }
        if (i >= 5u && i < 10u && (keys >> BLACK[i] & 1u))
            toys |= 1u << (i - 5u);
    }
    for (i = 0; i < NB; i++)
        if (down >> i & 1u) {
            about = ASK_BTN + i;
            knob = 0;
        }
    if (about < NASK) {
        ui.glo_used = 1;
    } else if (glo && !ui.glo_used && held(now, ui.glo_t, ASK_MS)) {
        ui.glo_used = 1;
        about = ASK_BTN + B_GLO;
    } else if (opened) {
        about = ASK_HELLO;
    }
    if (about < NASK) {
        if (knob && about == ui.asked && !opened && !held(now, ui.asked_t, 1500u))
            ui.asked_t = now;            /* still turning it: it has been said */
        else
            explain(about, white);
    }
    if (lean_held(keys) && !(keys >> BLACK[10] & 1u) && ui.paws_back) {
        ui.from = ui.paws_back - 1u;     /* (let go of meanwhile: there is no going back to it) */
        ui.paws_back = 0;
        lean_drop();
    }
    toys &= ui.toys;                     /* one held since before: it ends when it is let go, and none begins */
    if (toys != ui.toys) {
        ui.toys = toys;
        play_ask(CMD_TOY, toys & 15u);
        snd_dive(toys >> 4 & 1u);
    }
    ui.eat_keys |= hit;
    ui.eat_btn |= down;
    ui.keys = keys & ~hit;
    ui.btn = btn & ~down;
    plat_lights(btn, keys, (1u << NB) - 1u, lit, 1);
    if (!glo && ui.glo_t) {
        ui.glo_t = 0;
        if (!ui.glo_used) {
            ui.idle_t = now;
            go_page(ui.from);
        }
    }
    return 1;
}

static void paws(uint32_t keys, uint32_t hit, uint32_t now)      /* black key 11: PAWS ON while it is held. Before the white keys are looked at, so that both at once is a bend and no note */
{
    static const uint8_t BLACK[11] = PLAT_BLACK_KEYS;
    lean_held(keys);
    if (hit >> BLACK[10] & 1u && ui.page != PAGE_PAWS) {
        uint32_t from = ui.page;
        tried(14);
        go_page(PAGE_PAWS);
        ui.paws_back = (uint8_t)(from + 1u);
    } else if (ui.paws_back && !(keys >> BLACK[10] & 1u)) {
        go_page(ui.paws_back - 1u);
        ui.guard_until = now + 250u;     /* (a knob that is still turning was BRIGHT a moment ago, and might be something else here) */
    }
}

static void in_time(uint32_t on)         /* PAWS ON: WOBBLE and SHINE by themselves, or PULSE and SWELL with the music. What is held is let go of: the next press is the new one */
{
    lean_drop();
    ui.in_time = (uint8_t)on;
    snd_timed(on == 1u ? SND_TIMED : 0u);
#if TRIAL_PERFORM
    if (on == 2u) {
        app_say("THE BAND", SAYS_BAND);
        return;
    }
#endif
#if TRIAL_GROOVE
    if (on == FACE_GROOVE) {             /* (what it says from here on is groove_says', as the music has it) */
        if (!ui.playing)
            app_say("YOUR GROOVE", "napping. A tap wakes them");
        return;
    }
#endif
    app_say(on ? "IN TIME" : "NOT IN TIME", on ? "PULSE and SWELL go with the beat" : "WOBBLE and SHINE are back");
}

#if TRIAL_PERFORM
/* The room and the ending (music/perform.h), said as they change, whoever asked: a key here, or a controller from outside. Armed, and then it happens: two lines, never one */
static void perform_says(void)
{
    static const char *const NAME[NWHO] = {[WHO_PANCAKE] = "Pancake", [WHO_ZED] = "Zed", [WHO_G] = "G", [WHO_PICKLES] = "Mr. Pickles"};
    static uint8_t was_room, was_depth, was_end;
    static char t[FOOT_MAX];
    uint32_t room = seen.perf.room, depth = seen.perf.depth, end = seen.perf.end, k, n = 0, some = 0;
    if (end != was_end) {
        if (end == END_ARMED)
            app_say("FINISH", "on the next bar line. PLAY: now");
        else if (end == END_RINGS)
            app_say("LAST NOTES", "PLAY: stop now");
        else if (was_end == END_ARMED && ui.playing && seen.playing)
            app_say("PLAYING ON", "no ending after all");
    } else if (room != was_room || (room == ROOM_ON && depth != was_depth)) {
        if (room == ROOM_ON) {
            char big[8] = "ROOM 0";
            big[5] = (char)('0' + depth);
            for (k = 0; k < NWHO; k++)
                if (music_awake(&seen, k) && !music_plays(&seen, k)) {
                    n = join(t, join(t, n, sizeof t, some ? ", " : ""), sizeof t, NAME[k]);
                    some++;
                }
            join(t, n, sizeof t, some > 1u ? " wait" : some ? " waits" : "quieter: nobody can wait");
            app_say(big, t);
        } else if (room == ROOM_BACK)
            app_say("COMING BACK", "on the next bar line");
        else if (was_room == ROOM_BACK && ui.playing && seen.playing)
            app_say("EVERYBODY", "the band is back");
    }
    was_room = (uint8_t)room, was_depth = (uint8_t)depth, was_end = (uint8_t)end;
}
#endif

#if TRIAL_GROOVE
/* Borrow my groove (music/groove.h). It is on for as long as PAWS ON's fourth face is up, and off when that face is left, by FX, HOME, any other page or black key 11
 * let go: so nobody is left with white keys that do something they can't see. Help over the face is not leaving it. Asked for from outside (controller 22) it is not
 * ours to end, unless this face was come to meanwhile */
static int groove_face(void) { return ui.in_time == FACE_GROOVE && (ui.page == PAGE_PAWS || (ui.page == PAGE_HELP && ui.from == PAGE_PAWS)); }
static void groove_keeps(void)
{
    static uint8_t was_face;
    uint32_t face = (uint32_t)groove_face();
    if (face && ui.playing && seen.playing && seen.groove.state == GRV_OFF && seen.perf.end != END_RINGS)
        play_ask(CMD_GROOVE, GRV_TUNE);  /* (and again after a stop, a Start from outside, another tune: on this face it is on) */
    else if (!face && was_face)
        play_ask(CMD_GROOVE, 0);
    was_face = (uint8_t)face;
}

static const char *groove_who(int answers)               /* whoever has the tune, which is who answers */
{
    static const char *const HAS[NWHO] = {[WHO_PANCAKE] = "PANCAKE HAS IT", [WHO_ZED] = "ZED HAS IT", [WHO_G] = "G HAS IT", [WHO_PICKLES] = "MR. PICKLES HAS IT"};
    static const char *const NAME[NWHO] = {[WHO_PANCAKE] = "Pancake", [WHO_ZED] = "Zed", [WHO_G] = "G", [WHO_PICKLES] = "Mr. Pickles"};
    uint32_t who = music_does(&seen.ph, PAT_TUNE);
    return answers ? HAS[who] : NAME[who];
}
static int groove_can(void)              /* 0: whoever has the tune is in bed, or waits for the room, and answers nothing */
{
    uint32_t who = music_does(&seen.ph, PAT_TUNE);
    return !(seen.bed >> who & 1u) && !(music_awake(&seen, who) && !music_plays(&seen, who));
}

/* .. said as it changes, whoever asked: this face, or a controller from outside */
static void groove_says(void)
{
    static uint8_t was_state;
    static uint16_t was_round, was_heard;
    uint32_t state = seen.playing ? seen.groove.state : (uint32_t)GRV_OFF;
    if (state == GRV_ANSWER && (was_state != GRV_ANSWER || seen.groove.round != was_round))
        app_say(groove_can() ? groove_who(1) : "NOBODY ANSWERS", groove_can() ? "your rhythm, 8 bars. A tap: your turn" : "whoever has the tune is not playing");
    else if (state == GRV_LISTEN && was_state == GRV_ANSWER)
        app_say(seen.groove.heard != was_heard ? "YOUR TURN" : "GIVEN BACK", seen.groove.heard != was_heard ? "tap on, then rest at the bar's end" : "the tune is its own again. Tap for more");
    else if (state == GRV_LISTEN && was_state == GRV_OFF)
        app_say("YOUR GROOVE", SAYS_GROOVE);
    else if (state == GRV_OFF && was_state != GRV_OFF && ui.playing && seen.playing)
        app_say("GROOVE OFF", "the white keys are notes again");
    was_state = (uint8_t)state, was_round = seen.groove.round, was_heard = seen.groove.heard;
}
#endif

static void as_the_vibe(void)            /* THE BAND: its own tempo, key, mood and swing again. Undo takes it back */
{
    const profile_t *t = as_made();
    keep_for_undo("the vibe's own");
    set.own = 0;
    set.bpm10 = t->bpm10;
    set.key = t->key;
    set.mood = t->mood;
    set.swing = t->swing;
    play_ask(CMD_TEMPO, set.bpm10);
    play_ask(CMD_KEY, set.key);
    play_ask(CMD_MOOD, set.mood);
    play_ask(CMD_SWING, set.swing);
    ui.taps = 0;
    touched();
    app_say("AS THE VIBE HAS IT", led ? "key, mood, swing. A clock has tempo" : "tempo, key, mood and swing");
}

static void outside(void)                /* what a clock that comes in did: on every page, help too */
{
    if (play_said) {                     /* its Start or Stop */
        uint32_t f = plat_lock(), said = play_said;
        play_said = 0;
        plat_unlock(f);
        ui.playing = said == 1u;
        if (!ui.playing)
            lean_drop();
#if TRIAL_PERFORM
        if (said == 3u)                  /* it ended by itself, on home */
            app_say("THE END", "PLAY: on from this bar line");
#endif
    }
#if TRIAL_PERFORM
    perform_says();
#endif
#if TRIAL_GROOVE
    groove_keeps();
    groove_says();
#endif
    if (ui.led && !led) {                /* it has gone: on we go, at the tempo it had, and that is now the tempo */
        set.bpm10 = (uint16_t)clamp((int32_t)play_bpm10, 400, 2200);
        play_ask(CMD_TEMPO, set.bpm10);
        touched();
        app_say("ON OUR OWN", "the clock stopped. Same tempo");
    }
    ui.led = led;
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    static const struct { uint8_t btn, page; } GO[] = {{B_ENV, PAGE_TOUCH}, {B_LFO, PAGE_WIGGLE}};
    uint32_t keys = plat_keys(), btn = plat_buttons(), hit, down, i, lit = 0, on = 0, toys = 0, moved = 0, now = plat_ms();
    int32_t e, enc[NE];
    for (i = 0; i < NE; i++)
        enc[i] = plat_enc((int)i);       /* (read whatever happens: a question's turns are never played afterwards) */
    ui.eat_keys &= keys;
    ui.eat_btn &= btn;
    keys &= ~ui.eat_keys;
    btn &= ~ui.eat_btn;
    outside();
    if (asking(keys, btn, enc, now))
        return;
    hit = keys & ~ui.keys;
    down = btn & ~ui.btn;
    paws(keys, hit, now);
    for (i = 0; i < 16u; i++) {
        lit |= 1u << WHITE[i];
        if (ui.page == PAGE_PAWS) {      /* no yarn, so nobody hears a phrase in it */
#if TRIAL_GROOVE
            if (ui.in_time == FACE_GROOVE) {             /* YOUR GROOVE: every white key is a tap, and sounds as a key does. Asked for first, if it is not on (they napped,
                                                          * or a controller left it): so a tap here is never a ball of yarn */
                if (hit >> WHITE[i] & 1u) {
                    tried(2);
                    if (!ui.playing)
                        play(1);
                    if (!seen.playing || seen.groove.state == GRV_OFF)
                        play_ask(CMD_GROOVE, GRV_TUNE);
                    drop(i, now);
                }
                continue;
            }
#endif
#if TRIAL_PERFORM
            if (ui.in_time == 2u) {      /* THE BAND: 1 to 4 tapped are the room, and it stays, on any page, until the same key is tapped again; 13 to 16 tapped the ending and tapped again never mind. The eight between do nothing */
                if (hit >> WHITE[i] & 1u && i < 4u && ui.playing)
                    play_ask(CMD_ROOM, seen.perf.room == ROOM_ON && seen.perf.depth == i + 1u ? 0u : i + 1u);
                else if (hit >> WHITE[i] & 1u && i >= 12u && ui.playing && seen.perf.end != END_RINGS)
                    play_ask(CMD_END, seen.perf.end == END_NO);
                else if (hit >> WHITE[i] & 1u && !ui.playing)
                    app_say("NAPPING", "PLAY wakes them");
                continue;
            }
#endif
            if (hit >> WHITE[i] & 1u) {
                ui.lean_keys |= (uint16_t)(1u << i);
                lean();
                ui.turned_until = ui.say_until = ui.zoom_until = 0;
                if (ann_on())
                    speak(LEAN[ui.in_time][i / LEAN_KEYS], num(i % LEAN_KEYS + 1u));
            }
        } else if (ui.page == PAGE_BOXES) {
            on |= box_vibe[i] ? 1u << WHITE[i] : 0u;
            if (!(hit >> WHITE[i] & 1u))
                continue;
            tried(8);
            if (keep[KEEP_BOXES].newer) {
                newer();
            } else if (boxes_found == BOXES_LOST || box_full[i] == BOX_ODD) {
                ui.box_k = i;
                ui.box_t = now | 1u;
                if (boxes_found == BOXES_LOST)
                    app_say("CAN'T READ THE BOXES", "some were packed. Hold: 16 new ones");
                else
                    app_say("CAN'T READ THIS BOX", "it isn't empty. Hold: pack OVER it");
            } else if (box_vibe[i]) {
                ui.box_k = i;
                ui.box_t = now | 1u;
                app_say(title(&box[i]), "let go: open. Hold: pack OVER it");
            } else {
                pack(i);
            }
        } else if (ui.page == PAGE_BAND) {
            if (hit >> WHITE[i] & 1u) {
                tap(now);
                ui.own_k = i;
                ui.own_t = now | 1u;
            }
        } else if (hit >> WHITE[i] & 1u) {
            tried(2);
            drop(i, now);
        }
    }
    if (ui.own_t && !(keys >> WHITE[ui.own_k] & 1u))
        ui.own_t = 0;
    if (ui.own_t && held(now, ui.own_t, 1200u)) {        /* held, at THE BAND */
        ui.own_t = 0;
        as_the_vibe();
    }
    if (ui.box_t && held(now, ui.box_t, 1000u)) {
        ui.box_t = 0;
        pack(ui.box_k);
    } else if (ui.box_t && !(keys >> WHITE[ui.box_k] & 1u)) {
        ui.box_t = 0;
        if (box_full[ui.box_k] == BOX_FULL)
            unpack(ui.box_k);
        else
            app_say("LEFT ALONE", "nothing was written over");
    }
    for (i = 0; i < 11u; i++) {
        lit |= 1u << BLACK[i];
        if ((hit >> BLACK[i] & 1u) && i < 4u && ui.page == PAGE_MISCHIEF) {              /* theirs, where it can mean two things: held, TANGLE and LEASH are for them alone */
            about_pet(i + 1u);
            ui.pet_t = now;
            ui.pets_down |= (uint8_t)(1u << i);
            ui.taps_due |= (uint8_t)(1u << i);
        } else if (hit >> BLACK[i] & 1u) {
            black(i);
        }
        if (i >= 5u && i < 10u && (keys >> BLACK[i] & 1u))
            toys |= 1u << (i - 5u);
    }
    if (toys != ui.toys) {
        tried(5);
        ui.toys = toys;
        play_ask(CMD_TOY, toys & 15u);
        if (toys)
            pets_did(&pets, &pets_now, PET_TOY);
        snd_dive(toys >> 4 & 1u);
    }
    if (ui.pet && (enc[EN_K1] || enc[EN_K1 + 1] || enc[EN_K1 + 2] || enc[EN_K1 + 3]))
        ui.taps_due = 0;                 /* a knob was turned meanwhile: none of these was a tap */
    if (ui.pet && ui.taps_due >> (ui.pet - 1u) & 1u && held(now, ui.pet_t, HOLD_MS)) {   /* nor is this one: it is said, so that letting go is no surprise */
        ui.taps_due &= (uint8_t)~(1u << (ui.pet - 1u));
        ui.say_until = 0;                /* (the foot says it as long as the key is held, and not a moment longer: draw) */
        if (ann_on())
            speak(THEIR_NAME[ui.pet - 1u], pet_has());
    }
    for (i = 0; i < 4u; i++)
        if ((ui.pets_down >> i & 1u) && !(keys >> BLACK[i] & 1u)) {
            uint32_t tap = ui.taps_due >> i & 1u, k;
            ui.pets_down &= (uint8_t)~(1u << i);
            ui.taps_due &= (uint8_t)~(1u << i);
            if (ui.pet == i + 1u) {      /* and the knobs are for one that is still held, if there is one */
                uint32_t next = 0;
                for (k = 0; k < 4u; k++)
                    if (ui.pets_down >> k & 1u)
                        next = k + 1u;
                about_pet(next);
            }
            if (tap)
                black(i);
        }
    for (i = 0; i < 4u; i++)
        if ((e = enc[EN_K1 + i]) != 0 && (now >= ui.guard_until || knob_page() == PAGE_ROOM)) {
            turn(i, e);
            tried(0);
            moved = 1;
        }
    if ((e = enc[EN_ALGO]) != 0) {
        tried(1);
        moved = 1;
        set.zoom = (uint8_t)clamp(set.zoom + e * 4, 0, 100);
        play_ask(CMD_ZOOM, set.zoom);
        touched();
        pets_now.idle = 0;
        ui.zoom_until = now + 1800u;
        ui.turned_until = ui.say_until = 0;
        if (ann_on())
            speak("ZOOMIES", num(set.zoom));
    }
    if ((e = enc[EN_PRESET]) != 0) {
        tried(3);
        moved = 1;
        change_vibe(e);
    }
    if ((e = enc[EN_SELECT]) != 0) {
        ui.select_until = now + 1800u;
        go_page((knob_page() + NPAGES + (e > 0 ? 1u : NPAGES - 1u)) % NPAGES);
    }
    if (down >> B_EDIT & 1u)
        go_page(ui.page == PAGE_TONE ? PAGE_CLAWS : PAGE_TONE);
    for (i = 0; i < sizeof GO / sizeof GO[0]; i++)
        if (down >> GO[i].btn & 1u)
            go_page(GO[i].page);
    if (down >> B_SEL & 1u) {            /* SEL: the crew, how they are, the house rules; held, whether their moods get into the music */
        go_page(ui.page == PAGE_CREW ? PAGE_PETS : ui.page == PAGE_PETS ? PAGE_RULES : PAGE_CREW);
        ui.sel_t = now | 1u;
    }
    if (ui.sel_t && !(btn >> B_SEL & 1u))
        ui.sel_t = 0;
    if (ui.sel_t && held(now, ui.sel_t, 1200u)) {
        ui.sel_t = 0;
        rule_set(RULE_MOODS, pref.moods_off);
        go_page(PAGE_PETS);
        app_say(pref.moods_off ? "MOODS: JUST FOR SHOW" : "MOODS: IN THE MUSIC", rule_says(RULE_MOODS));
    }
    if (down >> B_FX & 1u) {             /* FX: space, then paws on, and that stays; there, in time or not. Held anywhere else: whose notes from outside are yarn */
        if (ui.page == PAGE_PAWS) {
            in_time((ui.in_time + 1u) % LEAN_FACES);
        } else {
            go_page(ui.page == PAGE_SPACE ? PAGE_PAWS : PAGE_SPACE);
            ui.fx_t = now | 1u;
        }
    }
    if (ui.fx_t && !(btn >> B_FX & 1u))
        ui.fx_t = 0;
    if (ui.fx_t && held(now, ui.fx_t, 1200u)) {
        static const char *const SAY[NNOTES_IN] = {"NOTES IN: THE JACK", "NOTES IN: BOTH", "NOTES IN: NONE"};
        ui.fx_t = 0;
        go_page(PAGE_SPACE);             /* (it says which it is) */
        rule_set(RULE_NOTES, (rule_at(RULE_NOTES) + 1u) % NNOTES_IN);
        app_say(SAY[pref.notes], pref.notes == NOTES_JACK ? "and none from the computer" : rule_says(RULE_NOTES));
    }
    if (down >> B_PLAY & 1u) {
        play(!ui.playing);
        app_say(ui.playing ? "ZOOMIES!" : "NAP TIME", ui.playing ? "" : "PLAY, or any white key, wakes them");
        ui.play_t = now | 1u;
    }
    if (ui.play_t && !(btn >> B_PLAY & 1u))
        ui.play_t = 0;
    if (ui.play_t && held(now, ui.play_t, 1200u)) {      /* PLAY held: how it starts next time */
        ui.play_t = 0;
        rule_set(RULE_START, pref.asleep);
        app_say(pref.asleep ? "STARTS ASLEEP" : "STARTS PLAYING", "when you switch it on");
    }
    if (down >> B_SEQ & 1u)
        catch_it();
    if (ui.seq_t && !(btn >> B_SEQ & 1u))
        ui.seq_t = ui.seq_back = 0;
    if (ui.seq_t && held(now, ui.seq_t, ui.seq_back ? 900u : HOLD_MS))
        catch_earlier(now);
    if (down >> B_REC & 1u)
        charge();
    if (down >> B_SAVE & 1u)
        go_page(ui.page == PAGE_BOXES ? PAGE_ROOM : PAGE_BOXES);
    if (down)
        tried(down >> B_ARP & 1u ? 4u : down >> B_REC & 1u ? 6u : down >> B_SEQ & 1u ? 7u : 10u);
    if (down >> B_OCTDN & 1u)
        octave_step(-1);
    if (down >> B_OCTUP & 1u)
        octave_step(1);
    if (down >> B_HOME & 1u) {           /* HOME: the room at once, and from there the mischief; held, undo */
        ui.home_t = now | 1u;
        ui.home_step = 0;
        ui.was_home = ui.page == PAGE_ROOM;
        if (!ui.was_home)
            go_page(PAGE_ROOM);
    }
    if (ui.home_t && !(btn >> B_HOME & 1u)) {
        if (held(now, ui.home_t, TAP_HOME))
            app_say("CANCELLED", "nothing changed. Tap HOME: MISCHIEF");
        else if (ui.was_home)
            go_page(PAGE_MISCHIEF);
        ui.home_t = 0;
    }
    if (ui.home_t && held(now, ui.home_t, TAP_HOME)) {       /* it does what it said, or nothing: notes fade, the ten seconds run out, a computer sends a tune */
        uint32_t step = next_step() + 1u;
        if (!ui.home_step) {
            ui.home_step = step;
            ui.home_at = back.at;
        } else if (step != ui.home_step || ((step == STEP_SONG + 1u || step == STEP_BOX + 1u || step == STEP_SOUND + 1u) && back.at != ui.home_at)) {
            ui.home_t = 0;
            app_say("NOTHING DONE", "it changed meanwhile. Hold HOME again");
        }
    }
    if (ui.home_t && held(now, ui.home_t, HOLD_MS)) {
        ui.home_t = 0;
        tried(9);
        ui.undid = 0;
        ui.slate_t = undo() ? now | 1u : 0;
    }
    if (ui.slate_t && !(btn >> B_HOME & 1u))
        ui.slate_t = 0;
    if (ui.slate_t && held(now, ui.slate_t, SLATE_MS)) {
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
    if (seen.now - seen.lit_t < 10u && seen.lit < 16u && ui.page != PAGE_BOXES && ui.page != PAGE_PAWS)   /* a key lights as its note sounds */
        on |= 1u << WHITE[seen.lit];
    if (ui.playing) {                    /* and the black ones: who is up, the song, the dog */
#if TRIAL_PERFORM                        /* (who waits for the room is up, and dark) */
        on |= (uint32_t)music_plays(&seen, WHO_G) << BLACK[0] | (uint32_t)music_plays(&seen, WHO_PANCAKE) << BLACK[1]
              | (uint32_t)music_plays(&seen, WHO_ZED) << BLACK[2] | (uint32_t)music_plays(&seen, WHO_PICKLES) << BLACK[3];
#else
        on |= (uint32_t)music_awake(&seen, WHO_G) << BLACK[0] | (uint32_t)music_awake(&seen, WHO_PANCAKE) << BLACK[1]
              | (uint32_t)music_awake(&seen, WHO_ZED) << BLACK[2] | (uint32_t)music_awake(&seen, WHO_PICKLES) << BLACK[3];
#endif
    }
    if (ui.page == PAGE_PAWS)
        on |= 1u << BLACK[10];
    on |= (uint32_t)set.ph.song << BLACK[4];
    plat_lights(btn | (ui.playing ? LED_PLAY_GREEN : 0u) | (set.ph.caught ? 1u << B_SEQ : 0u), (keys & lit) | on,
                1u << B_OCTDN | 1u << B_OCTUP | 1u << B_ARP | 1u << B_HOME | 1u << B_EDIT | 1u << B_ENV | 1u << B_LFO | 1u << B_FX
                | 1u << B_GLO | 1u << B_PLAY | 1u << B_SEQ | 1u << B_SEL | 1u << B_REC | 1u << B_SAVE, lit, 1);
}

void app_input_only(void) { input(); }

/* left alone in the room, it says what you have not tried yet: one thing at a time, and never again once you have */
static const char *hint(uint32_t now)
{
    uint32_t i, n = 0, k;
    if (ui.page || !ui.playing || now - ui.idle_t < 5000u || (now - ui.idle_t) / 4000u % 2u == 0u)
        return 0;
    for (i = 0; i < NHINTS; i++)
        n += !(pref.tried >> HINT[i].bit & 1u);
    if (!n)
        return 0;
    k = (now - ui.idle_t) / 8000u % n;
    for (i = 0; i < NHINTS; i++)
        if (!(pref.tried >> HINT[i].bit & 1u) && !k--)
            return HINT[i].say;
    return 0;
}

/* under a knob that was just turned: whose it is and what it does; or why nothing is heard of it, if that is so */
static const char *turned_says(uint32_t k)
{
    static const char *const THEIRS[2][4] = {{"how much G's pattern changes", "how much Pancake's pattern changes", "how much Zed's pattern changes", "how much the chords change"},
        {"steps before G starts over", "steps before Pancake starts over", "steps before Zed starts over", "chords before they start over"}};
    uint32_t p = knob_page() * 4u + k, note;
    if (ui.page == PAGE_RULES)
        return rule_says(k);
    if (ui.page == PAGE_BAND)
        return param_what(p);
    if (p == P_TANGLE && set.ph.caught)
        return "caught: no changes until SEQ";
    if (p == P_TANGLE && !knob_value(k))
        return ui.pet ? "far left: just this one stays put" : "far left: no pattern changes";
    if (ui.pet && (p == P_TANGLE || p == P_LEASH))
        return THEIRS[p == P_LEASH][ui.pet - 1u];
    if (ui.pet && (p == P_LEAP || p == P_TRIP) && ui.pet != 2u)
        return "always Pancake's, whoever you hold";
    note = note_of(ASK_KNOB + p);
    if (note == NOTE_STILL || note == NOTE_NO_ECHO || note == NOTE_TOO_CALM || note == NOTE_IN_BED || note == NOTE_DOG_UP || note == NOTE_RESTING)
        return NOTE[note];
    if (knob_page() == PAGE_ROOM && set.p[p] == 50u)
        return "the middle: adds nothing";
    return param_what(p);
}

/* Notes of yours that go on: which kind, and how to have them out. Said for as long as it is so */
static const char *yours_says(void)
{
    static char t[sizeof ui.sub];
    uint32_t step = next_step(), air = step == STEP_OUT ? 0 : music_aloft(&seen, 0), n = air ? air : music_rings(&seen, seen.puts.in);
    if (!ui.playing)
        return 0;
    if (!n && step == STEP_AIR_OUT)
        return "his answer, fading. Hold HOME: remove";
    if (step == STEP_BACK)
        return !ui.out_n ? "answer removed. Hold HOME: put back" : ui.out_n == 1u ? "note removed. Hold HOME: put back" : "notes removed. Hold HOME: put back";
    if (!n)
        return seen.mine && step == STEP_SONG && !back.undone && back.of == LEARNED ? "your tune. Hold HOME: the old one" : 0;
    n = join(t, join(t, 0, sizeof t, "yours: "), sizeof t, num(n));
    n = join(t, n, sizeof t, air ? ", fading" : ", staying");
    if (step == STEP_AIR_OUT || step == STEP_OUT)
        join(t, n, sizeof t, ". Hold HOME: remove");
    return t;
}

/* A button is down that means something else when it stays down: 0..100, how near that is, and what it will be. Not for the first moment: a tap flashes nothing */
static uint32_t holding(uint32_t now, const char **big, const char **small)
{
    if (ui.home_t && held(now, ui.home_t, TAP_HOME)) {
        *big = "KEEP HOLDING";
        *small = step_says();
        return least((now - ui.home_t) * 100u / HOLD_MS, 100u);
    }
    if (ui.arp_t && held(now, ui.arp_t, TAP_MS)) {
        *big = "LET GO: NEW TUNE";
        *small = "keep holding: a new sound, same tune";
        return least((now - ui.arp_t) * 100u / HOLD_MS, 100u);
    }
    if (ui.slate_t)                      /* (the foot says "keep holding: afresh") */
        return least((now - ui.slate_t) * 100u / SLATE_MS, 100u);
    if (ui.box_t)                        /* ("hold: pack OVER it") */
        return least((now - ui.box_t) * 100u / 1000u, 100u);
    return 0;
}

#ifdef PLAT_HOST
static int foot_wide;                    /* times the foot was too narrow for what it was given */
#endif
static void draw(uint32_t now)
{
    static const char *const PART_NAME[MUS_SECTIONS] = {"song: waking up", "song: finding their feet", "song: everybody", "song: a breather", "song: zoomies!",
        "song: just the cats", "song: settling down"};
    static const char *const HELD_NAME[MUS_SECTIONS] = {"held at: waking up", "held at: finding their feet", "held at: everybody", "held at: a breather",
        "held at: zoomies!", "held at: just the cats", "held at: settling down"};
    uint32_t i, first = knob_page() * 4u;
    const char *says_big = 0, *says_small = 0;
    view.m = &seen;
    view.v = &VIBES[set.vibe];
    view.page = ui.page;
    view.p = set.p;
    view.box = box_vibe;
    view.box_at = ui.box_at;
    view.boxes = boxes_say(0);
    view.boxes_do = boxes_say(1);
    view.love = ui.love_t ? now - ui.love_t : 0xFFFFu;
    view.huff = ui.huff_t ? now - ui.huff_t : 0xFFFFu;
    view.lap = ui.lap_t ? now - ui.lap_t : 0xFFFFu;
    view.here = ui.page_t ? now - ui.page_t : 0xFFFFu;
    view.stare = stare(now);
    view.snug = ui.snug_t ? now - ui.snug_t : 0xFFFFu;
    view.led = led;
    view.caught = set.ph.caught;
    view.unsaved = keep[KEEP_PLACE].failed | keep[KEEP_BOXES].failed;
    view.secs = pets.secs;
    view.kept = pets.kept;
    view.moods_off = pref.moods_off;
    for (i = 0; i < NHOUSE; i++) {
        view.level[i] = (uint8_t)pets_level(&pets, i);
        view.feel[i] = (uint8_t)pets_feel(&pets_now, i);
    }
    view.bpm = ((led ? play_bpm10 : set.bpm10) + 5u) / 10u;
    view.key = KEY_NAME[set.key];
    view.mood = MOOD_NAME[set.mood];
    view.lit = 4;
    view.right = 0;
    for (i = 0; i < 4u; i++) {
        view.knob[i] = ui.page == PAGE_RULES ? RULE[i] : PARAM[first + i].name;
        view.word[i] = ui.page == PAGE_RULES ? rule_is(i) : 0;
        view.value[i] = (uint8_t)knob_value(i);
    }
#if TRIAL_GROOVE
    if (ui.page == PAGE_PAWS && ui.in_time == FACE_GROOVE)
        view.word[0] = groove_who(1);        /* (its face's own line, while one of them answers) */
#endif
    view.pat = ui.page == PAGE_MISCHIEF ? (uint8_t)whose_knob() : (uint8_t)PAT_TUNE;
    view.only = held_pet() ? 1u << 0 | 1u << 3 : 15u;
    view.notes = NOTES_SAY[pref.notes % NNOTES_IN];
    view.zooming = now < ui.zoom_until;
    view.help = &ui.card;
    view.next = now < ui.select_until ? 0 : ui.paws_back ? PAWS_HELD : NEXT[ui.page];
    view.in_time = ui.in_time;
    for (i = 0; i < NLEANS; i++) {
        view.lean[i] = (uint8_t)lean_at(i);
    }
#if TRIAL_PERFORM
    if (ui.in_time == 2u) {              /* THE BAND: how deep the room is, and whether an ending is on its way, whoever asked */
        view.lean[0] = seen.perf.room == ROOM_ON ? seen.perf.depth : 0;
        view.lean[3] = seen.perf.end != END_NO ? 4 : 0;
    }
#endif
    view.yours = (uint8_t)music_aloft(&seen, 0);
    view.woven = (uint8_t)music_rings(&seen, seen.puts.in);
    view.hold = holding(now, &says_big, &says_small);
    if (says_big) {                      /* a hold is being counted, and this is what it is going to do */
        view.big = says_big;
        view.small = says_small;
    } else if (ui.page == PAGE_HELP) {
        static char t[FOOT_MAX];
        view.big = ui.card.name;
        if (ui.glo_t && ui.glo_used)
            put(t, sizeof t, "let go of GLO: this stays here");
        else if (ui.asked >= ASK_BLACK && ui.asked < ASK_RULE)
            put(t, sizeof t, SAYS_BLACK);
        else
            join(t, join(t, 0, sizeof t, "tap GLO: back to "), sizeof t, PAGE[ui.from].name ? PAGE[ui.from].name : "the room");
        view.small = t;
    } else if (view.zooming) {
        view.big = "ZOOMIES";
        view.right = num(set.zoom);
        view.small = set.zoom < 10u ? "calm: hardly a whisker moves" : set.zoom < 40u ? "easy: a few notes, a gentle bat"
                     : set.zoom < 70u ? "busy: up and about" : "chaos: notes all over the place";
    } else if (now < ui.turned_until) {
        view.lit = ui.turned;
        view.big = view.knob[ui.turned];
        view.right = knob_says(ui.turned);
        view.small = turned_says(ui.turned);
    } else if (now < ui.say_until) {     /* (what you just did, before the dog: he takes two bars) */
        view.big = ui.say;
        view.small = ui.sub;
    } else if (ui.page == PAGE_PAWS && ui.lean_keys) {
        static char t[FOOT_MAX];         /* the name stays what the page is, and how to leave it beside that: this line is the white keys' */
        uint32_t n = 0, k = 0;
        for (i = 0; i < NLEANS; i++)
            if (lean_at(i))
                n++, k = i;
        view.big = PAGE[PAGE_PAWS].name;
        n = join(t, join(t, 0, sizeof t, n > 1u ? num(n) : LEAN[ui.in_time][k]), sizeof t, n > 1u ? " at once" : "");
        join(t, n, sizeof t, ". Release to return");
        view.small = t;
    } else if (held_pet()) {
        view.big = THEIR_NAME[ui.pet - 1u];
        view.small = pet_has();
    } else if (seen.playing && seen.charge >= CHARGE_BUILD && (seen.charge == CHARGE_BUILD || seen.now - seen.slam_t < 192u)) {
        view.big = "MR. PICKLES";
        view.small = seen.charge == CHARGE_BUILD ? "has heard something" : "!!!";
    } else if (!ui.page) {
        view.big = VIBES[set.vibe].name;
        view.small = !ui.playing ? "napping" : set.ph.held && set.ph.song ? HELD_NAME[seen.section % MUS_SECTIONS]
                     : set.ph.song ? PART_NAME[seen.section % MUS_SECTIONS] : set.ph.caught ? (slides() ? "loop: held, lengths sliding" : "loop: just so, round and round") : ui.edited ? "your sound" : MOOD_NAME[set.mood];
        if (yours_says())
            view.small = yours_says();
        if (now < ui.vibe_until)
            view.small = set.ph.caught ? "and the tune you caught came along" : VIBES[set.vibe].what;
        if (hint(now) && next_step() != STEP_BACK)       /* (that one is over in ten seconds) */
            view.small = hint(now);
    } else {
        view.big = PAGE[ui.page].name;
        view.small = ui.page == PAGE_PETS && pref.moods_off ? "hearts are just for show, not in the music" : ui.page == PAGE_PAWS && ui.in_time ? SAYS_IN_TIME : PAGE[ui.page].what;
#if TRIAL_PERFORM
        if (ui.page == PAGE_PAWS && ui.in_time == 2u)        /* what it is doing now, for as long as it does it; or what the keys are */
            view.small = seen.perf.end == END_RINGS ? "last notes. PLAY: stop now" : seen.perf.end == END_ARMED ? "FINISH at the bar line. 13-16: no"
                         : seen.perf.room == ROOM_ON ? "ROOM. Same key: back at the bar line" : seen.perf.room == ROOM_BACK ? "coming back at the bar line" : SAYS_BAND;
#endif
#if TRIAL_GROOVE
        if (ui.page == PAGE_PAWS && ui.in_time == FACE_GROOVE) {         /* whose turn it is, and what to do about it */
            static char t[FOOT_MAX];
            uint32_t n = 0, left = seen.groove.from + GRV_BARS * 16u > seen.step ? (seen.groove.from + GRV_BARS * 16u - seen.step + 15u) / 16u : 0u;
            uint32_t taps = 0, x;
            for (x = seen.groove.taps; x; x &= x - 1u)
                taps++;
            if (!ui.playing || !seen.playing || seen.groove.state == GRV_OFF) {
                view.small = ui.playing ? SAYS_GROOVE : "napping. A tap wakes them";
            } else if (!groove_can()) {
                n = join(t, join(t, 0, sizeof t, groove_who(0)), sizeof t, seen.bed >> music_does(&seen.ph, PAT_TUNE) & 1u ? " is in bed: nobody answers" : " waits: nobody answers");
                view.small = t;
            } else if (seen.groove.state == GRV_ANSWER) {
                n = join(t, join(t, join(t, 0, sizeof t, num(left)), sizeof t, left == 1u ? " bar left" : " bars left"), sizeof t, ". Tap: your turn. HOME: exit");
                view.small = t;
            } else {
                view.small = taps >= GRV_LEAST ? "now rest: the answer comes on the bar" : taps ? "3 taps or more, then rest" : SAYS_GROOVE;
            }
            (void)n;
        }
#endif
    }
    snd_scope(view.scope);
#ifdef PLAT_HOST
    if (text_w(&UI_TEXT, view.small) > 240 - 2 * INSET || text_w(&UI_TITLE, view.big) > 240 - 2 * INSET - (view.right ? 2 * NEAR + text_w(&UI_TITLE, view.right) : 0))
        printf("does not fit the foot: %s / %s\n", view.big, view.small), foot_wide++;
#endif
    screen_draw(&view);
}

void app_ui_init(void)
{
    play_look(&seen);
    draw(plat_ms());
}

/* one write at most a pass (two, when the pets' can go along). A flash that says no is asked again after 3, 10 and 30 seconds,
 * then left alone until you change something more: what is playing, and the boxes, are still whole in memory, and the screen says they are not saved */
static void keep_up(uint32_t now)
{
    static const uint16_t AGAIN[KEEP_TRIES - 1u] = {3000, 10000, 30000};
    uint32_t k;
    if (pets_now.news && !keep[KEEP_PETS].at) {
        pets_now.news = 0;
        keep_by(KEEP_PETS, WRITE_HEARD ? 1800000u : 300000u, WRITE_HEARD ? 1800000u : 300000u);     /* (half an hour: nobody
                                                          * asked for this one. Sooner with another write, or a nap) */
    }
    if (note_at && (int32_t)(now - note_at) >= 0) {
        snap(&set);
        note_at = 0;
        note_last = now | 1u;
    }
    for (k = 0; k < NKEEPS; k++) {
        if (!keep[k].at || (int32_t)(now - keep[k].at) < 0)
            continue;
        if (WRITE_HEARD && !dip) {       /* quiet first; napping too, as notes may still be ringing */
            dip = 1;
            dip_t = now;
        }
        if (dip && now - dip_t < DIP_MS)
            return;
        keep[k].at = 0;
        keep[k].last = now | 1u;
        if (keep_write(k) == 0) {
            if (keep[k].failed && k != KEEP_PETS)
                app_say("SAVED", "it worked this time");
            keep[k].tries = keep[k].failed = 0;
            if (dip && k != KEEP_PETS && keep[KEEP_PETS].at && !keep[KEEP_PETS].failed
                && (!keep[KEEP_PETS].last || now - keep[KEEP_PETS].last >= 300000u)) {
                keep[KEEP_PETS].at = (now - 1u) | 1u;    /* due: one gap for both */
                k = KEEP_PETS - 1u;
                continue;
            }
            dip = 0;
            return;
        }
        dip = 0;
        keep[k].failed = 1;
        if (++keep[k].tries < KEEP_TRIES) {
            keep[k].at = (now + AGAIN[keep[k].tries - 1u]) | 1u;
        } else {
            keep[k].tries = KEEP_TRIES - 1u;             /* (then one more go for every time you change something) */
        }
        if (k != KEEP_PETS)
            app_say(k == KEEP_BOXES ? "BOX NOT SAVED" : "NOT SAVED", keep[k].at ? "older saves are safe. Trying again"
                    : k == KEEP_BOXES ? "leave it on, and pack it again" : "leave it on, and turn a knob");
        return;
    }
    dip = 0;                             /* (what it was for has been put off, or called off: never left quiet) */
}

static void resync(void)                 /* a request found no room: all of it again, whole */
{
    static creation_t t;
    if (cmd_w != cmd_r)
        return;                          /* (once it has caught up) */
    play_missed = 0;
#if ZOOMIES_MEASURE
    meas.missed++;
#endif
    snap(&t);
    play_become(&t, &seen.puts);
    play_ask(CMD_TOY, ui.toys & 15u);
    play_ask(CMD_PLAY, ui.playing);
    ui.cheer = 0xFFFFu;
}

void app_frame(void)
{
    static phrase_t before;              /* as it went a moment ago */
    uint32_t now, cheer;
    before = seen.ph;
    play_look(&seen);
    remember();
    input();
    now = plat_ms();
    if (now - ui.sec_t >= 1000u) {
        ui.sec_t = now;
        pets_second(&pets, &pets_now, ui.playing, set.zoom);
    }
    cheer = pref.moods_off ? 0u : pets_cheer(&pets_now);
    if (cheer != ui.cheer && play_ask(CMD_CHEER, cheer))
        ui.cheer = cheer;
    if (play_missed)
        resync();
    set.ph.len[PAT_TUNE] = cmd_r == cmd_w && !coming_new ? seen.len[PAT_TUNE] : set.ph.len[PAT_TUNE];   /* (a tune of yours can be longer) */
    if (seen.now - seen.learn_t < 96u && ui.learnt != seen.learn_t) {
        ui.learnt = seen.learn_t;
        keep_for_undo(LEARNED);       /* (hold HOME, and the one before is back) */
        back.was.ph = past.n ? past.at[(past.w - 1u) % PAST].ph : before;
        tangle_shows();
        touched();
        ui.love_t = now | 1u;
        app_say(seen.led ? "G" : "PANCAKE", seen.led ? "twice? Fine. It's my tune now" : "twice! That's my tune now!");
    }
    if (seen.reply && !(pref.tried >> 12 & 1u) && seen.now / MUS_TICKS - seen.reply_step < MUS_STEPS) {
        tried(12);                       /* (said the first time only: after that you know him) */
        if (ui.page == PAGE_ROOM)
            app_say("PANCAKE", "threw it back! Again? I'll keep it");
    }
    keep_up(now);
    if (ann_on() && ann_where())
        speak(VIBES[set.vibe].name, "White keys drop yarn. Hold GLO to ask a cat");
    ann_tick(now);
    draw(now);
}

/* ------------------------------------------- creations to and from a computer --- */
/* fm1.toml companion = true: file 0 is what is playing, 1..16 the boxes (base/docs/COMPANION.md). One that comes in is checked
 * whole before anything changes, and undo takes it back */
static uint8_t file_buf[512] PLAT_POOL;  /* (room for a later version's, so that we can say that is what it is) */
static uint32_t file_n;

int app_file_busy(void) { return 0; }

int app_file(uint32_t i, plat_file_info_t *f)
{
    static char names[NBOXES + 1u][20];  /* (one each: the base keeps hold of them) */
    char *name = names[i <= NBOXES ? i : 0u];
    if (i > NBOXES)
        return -1;
    put(name, sizeof names[0], i ? "box-00.zoomies" : "now-playing.zoomies");
    if (i) {
        name[4] = (char)('0' + i / 10u);
        name[5] = (char)('0' + i % 10u);
        if (box_full[i - 1u] == BOX_ODD)
            put(name + 6, sizeof names[0] - 6u, ".unread");
    }
    f->name = name;
    f->kind = PLAT_FK_PRESET;
    f->flags = PLAT_FF_READ | PLAT_FF_PLAYING | (i && !box_ours(i - 1u) ? 0u : PLAT_FF_WRITE | (i ? PLAT_FF_DELETE : 0u));
    f->size = !i || box_full[i - 1u] == BOX_FULL ? FILE_BYTES : box_full[i - 1u] ? BOX_BYTES : 0u;
    f->room = sizeof file_buf;
    return 0;
}

int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n)
{
    static uint8_t t[FILE_BYTES];
    static creation_t c;
    uint32_t size = i && box_full[i - 1u] == BOX_ODD ? BOX_BYTES : FILE_BYTES;
    if (off > size || n > size - off || (i && !box_full[i - 1u]))
        return -1;
    if (i && box_full[i - 1u] == BOX_ODD) {
        memcpy(t, &box[i - 1u], BOX_BYTES);              /* as it was found: for somebody to look into */
    } else if (i) {
        file_write(&box[i - 1u], t);
    } else if (!off) {                   /* (the rest of a read is of the same moment as its start) */
        snap(&c);
        file_write(&c, t);
    }
    memcpy(dst, t + off, n);
    return 0;
}

int app_file_begin(uint32_t i, uint32_t size)
{
    (void)i;
    file_n = 0;
    return size > sizeof file_buf ? -1 : 0;
}

int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n)
{
    (void)i;
    if (off != file_n || n > sizeof file_buf - off)
        return -1;
    memcpy(file_buf + off, src, n);
    file_n = off + n;
    return 0;
}

static int box_now(uint32_t k, const creation_t *c)      /* a box from the computer: in flash at once, or as it was. 0: done */
{
    uint32_t was = keep[KEEP_BOXES].at;
    box_put(k, c, c ? BOX_FULL : BOX_EMPTY);
    keep[KEEP_BOXES].last = plat_ms() | 1u;
    if (keep_write(KEEP_BOXES)) {
        undo_it();
        back.what = UNDO_NOTHING;
        keep[KEEP_BOXES].at = was;       /* (what was still to be written, if anything) */
        return -1;
    }
    keep[KEEP_BOXES].at = 0;
    keep[KEEP_BOXES].tries = keep[KEEP_BOXES].failed = 0;
    return 0;
}

/* A sound note (save/creation.h, docs/contracts/sound-only.md): the sound knobs of what is playing, and nothing else of it. Checked whole, then against what is
 * playing, before one knob moves. 0: it is on, or was already; -1: refused, and nothing at all changed */
static int sound_in(const uint8_t *from, uint32_t n)
{
    static const char *const WHY[] = {"", "it is cut short", "that is not one of ours", "from a later Zoomies: update first", "it is damaged",
        "it makes no sense inside", "from an older Zoomies"};
    sound_ask_t a;
    int got = sound_read(from, n, &a);
    if (got != SAVE_OK) {
        app_say("SOUND NOT PUT ON", WHY[got]);
        return -1;
    }
    got = sound_fits(&a, &set);
    if (got != SOUND_FITS) {
        app_say("SOUND NOT PUT ON", got == SOUND_ELSEWHERE ? "it is for another place" : "the sound changed meanwhile");
        return -1;
    }
    if (!memcmp(a.p, set.p, SOUND_KNOBS))         /* as it is already: nothing is done, and nothing is said, kept or forgotten for it */
        return 0;
    if (a.flags & SOUND_KEEP)
        sound_for_undo();
    sound_put(a.p);
    app_say(a.flags & SOUND_KEEP ? "NEW SOUND" : "SOUND SWAPPED", a.flags & SOUND_KEEP ? "the tune stays. Hold HOME: old one" : "the tune stays as it is");
    return 0;
}

int app_file_commit(uint32_t i, uint32_t size, uint32_t crc)
{
    static const char *const WHY[] = {"", "it is cut short", "that is not one of ours", "from a later Zoomies: update first", "it is damaged",
        "it makes no sense inside",
        "from an older Zoomies: can't be opened"};
    static creation_t t;
    int got = size != file_n ? SAVE_SHORT : save_crc(file_buf, size) != crc ? SAVE_DAMAGED : file_read(file_buf, size, &t);
    if (!i && got == SAVE_FOREIGN && sound_is(file_buf, size))       /* what is playing, its sound only. (A box holds creations: there it is "not one of ours") */
        return sound_in(file_buf, size);
    if (got != SAVE_OK) {
        app_say("NOT OPENED", WHY[got]);
        return -1;
    }
    if (!i) {
        keep_for_undo("what came in");
        become(&t, 0);
        if (!ui.playing)
            play(1);
        app_say(title(&t), "came from a computer");
        return 0;
    }
    if (!box_ours(i - 1u) || box_now(i - 1u, &t)) {      /* (it counts for the computer only once it is in flash) */
        app_say("NOT PACKED", "could not save. Nothing changed");
        return -1;
    }
    ui.box_at = i - 1u;
    app_say(title(&t), "came in a box");
    return 0;
}

int app_file_delete(uint32_t i)
{
    if (!i || i > NBOXES || !box_ours(i - 1u))
        return -1;
    return box_now(i - 1u, 0);
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    uint32_t i;
    if (!strncmp(what, "foot:", 5)) {    /* has the foot these words in it now? "foot:JUST_G" */
        char t[96], *q = t;
        uint32_t n = join(t, 0, sizeof t, view.big);
        if (view.right)
            n = join(t, join(t, n, sizeof t, " "), sizeof t, view.right);
        join(t, join(t, n, sizeof t, " "), sizeof t, view.small);
        for (; *q; q++)
            *q = *q == ' ' ? '_' : *q;
        *got = strstr(t, what + 5) != 0;
    } else if (!strcmp(what, "footwide"))
        *got = foot_wide;
    else if (!strcmp(what, "pet"))       /* whose knobs MISCHIEF's are, + 1; 0 everybody's */
        *got = ui.pet;
    else if (!strcmp(what, "yarn")) {         /* dropped, and still in the loop */
        for (*got = 0, i = 0; i < MUS_STEPS; i++)
            *got += mus.keep[i] != 0;
    } else if (!strcmp(what, "you")) {        /* .. and with "you" beside it, as it was thrown just now */
        for (*got = 0, i = 0; i < MUS_STEPS; i++)
            *got += music_you(&mus, i);
    } else if (!strncmp(what, "lean", 4) && what[4] >= '0' && what[4] < '0' + (int)NLEANS)       /* how far it is, 0..100 */
        *got = (int)(snd_leaning((uint32_t)(what[4] - '0')) * 100.0f + 0.5f);
    else if (!strcmp(what, "intime"))
        *got = ui.in_time;
#if TRIAL_GROOVE
    else if (!strcmp(what, "groove"))    /* GRV_*: 0 off, 1 your turn, 2 answering */
        *got = mus.groove.state;
    else if (!strcmp(what, "grounds"))   /* answers begun since it was asked for */
        *got = mus.groove.round;
    else if (!strcmp(what, "gtaps"))     /* taps taken since it was asked for */
        *got = mus.groove.heard;
#endif
#if TRIAL_PERFORM
    else if (!strcmp(what, "room"))      /* how deep, 0: none, or everybody is on the way back */
        *got = mus.perf.room == ROOM_ON ? mus.perf.depth : 0;
    else if (!strcmp(what, "back"))      /* .. on the way back */
        *got = mus.perf.room == ROOM_BACK;
    else if (!strcmp(what, "waits")) {   /* who waits for it: a bit each, WHO_* */
        for (*got = 0, i = 0; i < NWHO; i++)
            *got |= (music_awake(&mus, i) && !music_plays(&mus, i)) << i;
    } else if (!strcmp(what, "ending"))  /* END_*: 1 armed, 2 the last notes */
        *got = mus.perf.end;
#endif
    else if (!strcmp(what, "hold"))    /* the hold's thread, 0..100 */
        *got = (int)view.hold;
    else if (!strcmp(what, "ago"))     /* times round SEQ, held, has gone back */
        *got = (int)ui.seq_back;
    else if (!strcmp(what, "past"))      /* times round it remembers */
        *got = (int)past.n;
    else if (!strcmp(what, "boxesare"))  /* how they were found: BOXES_* */
        *got = (int)boxes_are();
    else if (!strcmp(what, "oddboxes"))  /* .. and how many can't be read */
        *got = (int)boxes_odd();
    else if (!strcmp(what, "answer"))  /* Pancake's, still in the loop */
        *got = mus.reply != 0;
    else if (!strcmp(what, "bpm"))
        *got = (set.bpm10 + 5) / 10;
    else if (!strcmp(what, "key"))
        *got = set.key;
    else if (!strcmp(what, "root"))
        *got = mus.root;
    else if (!strcmp(what, "mood"))
        *got = mus.mood;
    else if (!strcmp(what, "astray"))    /* stitches that are not where Zed wants them */
        for (*got = 0, i = 0; i < MUS_STEPS; i++)
            *got += mus.cur[i] != mus.home[i];
    else if (!strcmp(what, "woven"))     /* notes of yours in a caught tune */
        *got = mus.puts.in;
    else if (!strcmp(what, "bars"))
        *got = (int)mus.bars;
    else if (!strcmp(what, "mine"))      /* the tune is one you threw */
        *got = mus.mine;
    else if (!strncmp(what, "len", 3) && what[3] >= '0' && what[3] < '0' + NPATS)
        *got = mus.len[what[3] - '0'];
    else if (!strncmp(what, "tan", 3) && what[3] >= '0' && what[3] < '0' + NPATS)
        *got = mus.tan[what[3] - '0'];
    else if (!strcmp(what, "notes"))     /* whose notes count: NOTES_* */
        *got = pref.notes;
    else if (!strcmp(what, "visits"))    /* notes from outside that were yarn */
        *got = (int)visit.seen;
    else if (!strcmp(what, "stare"))
        *got = stare(plat_ms()) != 0;
    else if (!strcmp(what, "snug"))
        *got = ui.snug_t && plat_ms() - ui.snug_t < 3000u;
    else if (!strcmp(what, "asked"))
        *got = (int)ui.asked;
    else if (!strcmp(what, "note"))      /* has the card a "Now:" line? */
        *got = ui.card.note != 0;
    else if (!strcmp(what, "asleep"))
        *got = pref.asleep;
    else if (!strcmp(what, "own"))
        *got = set.own;
    else if (!strcmp(what, "from"))
        *got = (int)ui.from;
    else if (!strcmp(what, "sound")) {   /* a number for every control, as the player has it */
        *got = (int)(save_crc(set.p, NPARAM) & 0xFFFFFFu);
    }
    else if (!strcmp(what, "toowide")) { /* words that do not fit where room.h puts them, or touch what is beside them */
#define FITS(F, s, most) do { if (text_w(F, s) > (int32_t)(most)) printf("too wide by %d: %s\n", (int)(text_w(F, s) - (int32_t)(most)), s), ++*got; } while (0)
        for (*got = 0, i = 0; i < NASK + NELSE; i++) {   /* a card for everything, and each fits */
            const ask_t *a = i < NASK ? &ASK[i] : &ASK_ELSE[i - NASK].card;
            uint32_t about = i < NASK ? i : ASK_ELSE[i - NASK].about;
            static char t[24];
            uint32_t k, said = 2u + sizeof ui.note + 42u;    /* (as explain() says it) */
            for (k = 0; k < 4u; k++)
                said += a->line[k] ? (uint32_t)strlen(a->line[k]) + 1u : 0u;
            *got += said >= SAID_MAX || said + sizeof ui.topic > ANN_MAX;
            for (k = 0; k < 4u; k++)
                if (a->line[k])
                    FITS(&UI_BODY, a->line[k], HELP_WIDE);
            *got += !a->line[0] || (i >= NASK && !a->name != !ASK[about].name);
            if (!a->name)
                join(t, join(t, 0, sizeof t, "KNOB 1: "), sizeof t, PARAM[(about - ASK_KNOB) % (NPAGES * 4u)].name);
            FITS(&UI_TITLE, a->name ? a->name : t, 240 - 2 * INSET);
        }
        for (i = 1; i < NNOTES; i++) {
            *got += !NOTE[i] || strlen(NOTE[i]) >= sizeof ui.note;
            if (NOTE[i])
                FITS(&UI_BODY, NOTE[i], HELP_WIDE);
        }
        FITS(&UI_BODY, "In it: HAUNTED TOEBEANS", HELP_WIDE);
        for (i = 0; i < NHINTS; i++) {
            FITS(&UI_TEXT, HINT[i].say, 240 - 2 * INSET);
            if (HINT[i].first)
                FITS(&UI_BODY, HINT[i].first, HELP_WIDE);
        }
        for (i = 0; i < NBOXES_ARE * 2u; i++)
            if (BOXES_SAY[i / 2u][i % 2u])
                FITS(&UI_TEXT, BOXES_SAY[i / 2u][i % 2u], 240 - 2 * INSET);
        FITS(&UI_TEXT, "tap GLO: back to THE HOUSEHOLD", 240 - 2 * INSET);
        FITS(&UI_TEXT, SAYS_BLACK, 240 - 2 * INSET);
        *got += sizeof SAYS_BLACK > FOOT_MAX || sizeof "tap GLO: back to THE HOUSEHOLD" > FOOT_MAX;     /* (cut short is not a fit) */
        for (i = 0; i < NVIBES; i++) {
            FITS(&UI_TITLE, VIBES[i].name, 240 - 2 * INSET);
            FITS(&UI_TEXT, VIBES[i].what, 240 - 2 * INSET);
        }
        for (i = 0; i < ALL_PAGES; i++)
            if (PAGE[i].name) {
                FITS(&UI_TITLE, PAGE[i].name, i < NPAGES ? PAGES_X - INSET - 2 * NEAR : 240 - 2 * INSET);
                if (PAGE[i].what)
                    FITS(&UI_TEXT, PAGE[i].what, 240 - 2 * INSET);
            }
        for (i = 0; i < NPAGES * 4u; i++) {
            const char *s = PARAM[i].name;
            if (!s)
                continue;
            FITS(&UI_LABEL, s, 2 * (COLUMN(0) - NEAR));  /* clear of the glass, and of the one before */
            if (i % 4u && PARAM[i - 1u].name)
                FITS(&UI_LABEL, s, 2 * (COLUMN_W - NEAR) - text_w(&UI_LABEL, PARAM[i - 1u].name));
            FITS(&UI_TITLE, s, 240 - 2 * INSET - 2 * NEAR - text_w(&UI_TITLE, "100"));
            if (PARAM[i].what)
                FITS(&UI_TEXT, PARAM[i].what, 240 - 2 * INSET);
        }
        for (i = 0; i < 20u; i++)
            FITS(&UI_TEXT, KNOWS[i / 5u][i % 5u], COLUMN_W - 2);
        FITS(&UI_TEXT, SAYS_UNSAVED, LED_X - INSET - 3 * NEAR);        /* the three states, all at once */
        FITS(&UI_TEXT, SAYS_LED, 240 - INSET - (text_w(&UI_TEXT, SAYS_CAUGHT) + 2 * NEAR + 14) - NEAR - LED_X - 2 * NEAR);
        for (i = 0; i < ALL_PAGES; i++)                  /* a name, and where its button goes next */
            if (NEXT[i])
                FITS(&UI_TEXT, NEXT[i], 240 - 2 * INSET - 2 * NEAR - text_w(&UI_TITLE, PAGE[i].name));
        FITS(&UI_TEXT, SAYS_IN_TIME, 240 - 2 * INSET);
#if TRIAL_PERFORM
        FITS(&UI_TEXT, SAYS_BAND, 240 - 2 * INSET);
        FITS(&UI_TEXT, "FINISH at the bar line. 13-16: no", 240 - 2 * INSET);
        FITS(&UI_TEXT, "ROOM. Same key: back at the bar line", 240 - 2 * INSET);
        FITS(&UI_TEXT, "on the next bar line. PLAY: now", 240 - 2 * INSET);
        FITS(&UI_TEXT, "Zed, G, Mr. Pickles wait", 240 - 2 * INSET);
        FITS(&UI_TEXT, "PLAY: on from this bar line", 240 - 2 * INSET);
#endif
#if TRIAL_GROOVE
        FITS(&UI_TEXT, SAYS_GROOVE, 240 - 2 * INSET);
        FITS(&UI_TEXT, "napping. A tap wakes them", 240 - 2 * INSET);
        FITS(&UI_TEXT, "Mr. Pickles is in bed: nobody answers", 240 - 2 * INSET);
        FITS(&UI_TEXT, "8 bars left. Tap: your turn. HOME: exit", 240 - 2 * INSET);
        FITS(&UI_TEXT, "now rest: the answer comes on the bar", 240 - 2 * INSET);
        FITS(&UI_TEXT, "your rhythm, 8 bars. A tap: your turn", 240 - 2 * INSET);
        FITS(&UI_TEXT, "whoever has the tune is not playing", 240 - 2 * INSET);
        FITS(&UI_TEXT, "the tune is its own again. Tap for more", 240 - 2 * INSET);
        FITS(&UI_TEXT, "tap on, then rest at the bar's end", 240 - 2 * INSET);
        FITS(&UI_TEXT, "the white keys are notes again", 240 - 2 * INSET);
        FITS(&UI_TEXT, "any white key. Leave the last step free", 240 - 2 * INSET);
        FITS(&UI_LABEL, "MR. PICKLES HAS IT", 240 - 2 * INSET);
#endif
        FITS(&UI_TEXT, PAGE[PAGE_PAWS].what, 240 - 2 * INSET);
        FITS(&UI_TEXT, "PULSE and SWELL go with the beat", 240 - 2 * INSET);
        FITS(&UI_TEXT, PAWS_HELD, 240 - 2 * INSET - 2 * NEAR - text_w(&UI_TITLE, "PAWS ON"));
        for (i = 0; i < 4u; i++)
            {
            FITS(&UI_LABEL, LEAN[0][i], COLUMN_W - 2 * NEAR);
            FITS(&UI_LABEL, LEAN[1][i], COLUMN_W - 2 * NEAR);
#if TRIAL_PERFORM
            FITS(&UI_LABEL, LEAN[2][i], COLUMN_W - 2 * NEAR);
#endif
            FITS(&UI_TEXT, LEAN_KEY[i], COLUMN_W - NEAR);
        }
        FITS(&UI_TEXT, "yours 24", LED_X - NEAR - INSET - 2 * NEAR - 11);
        FITS(&UI_TEXT, "yours: 24, staying. Hold HOME: remove", 240 - 2 * INSET);
        FITS(&UI_TEXT, "removes your 24 notes, and his answer", 240 - 2 * INSET);
        FITS(&UI_TEXT, "the learned tune. Hold on: clean slate", 240 - 2 * INSET);
        FITS(&UI_TEXT, "24 more of yours. Hold HOME: remove", 240 - 2 * INSET);
        FITS(&UI_BODY, "Removes your last 24 notes", HELP_WIDE);
        FITS(&UI_BODY, "Back to before the learned tune", HELP_WIDE);
        FITS(&UI_BODY, "Puts your notes back in", HELP_WIDE);
        for (i = 0; i < NRULES; i++)
            FITS(&UI_LABEL, RULE[i], i ? 2 * (COLUMN_W - NEAR) - text_w(&UI_LABEL, RULE[i - 1u]) : 2 * (COLUMN(0) - NEAR));
        *got += sizeof "the learned tune. Hold on: clean slate" > sizeof ui.sub || sizeof "yours: 24, staying. Hold HOME: remove" > sizeof ui.sub;    /* (cut short is not a fit) */
        for (i = '0'; i <= '9'; i++)                     /* and a value that counts up stands still */
            *got += UI_TITLE.adv[i - 32u] != UI_TITLE.adv['0' - 32];
#undef FITS
    } else if (!strcmp(what, "boxes")) {
        for (*got = 0, i = 0; i < NBOXES; i++)
            *got += box_full[i] == BOX_FULL;
    } else if (!strcmp(what, "tried"))
        *got = pref.tried;
    else if (!strcmp(what, "held"))
        *got = mus.held;
    else if (!strcmp(what, "cheer"))
        *got = mus.cheer;
    else if (!strcmp(what, "moodsoff"))
        *got = pref.moods_off;
    else if (!strcmp(what, "unsaved"))
        *got = keep[KEEP_PLACE].failed | keep[KEEP_BOXES].failed;
    else if (!strcmp(what, "bond"))      /* with all four */
        *got = pets.bond[0] + pets.bond[1] + pets.bond[2] + pets.bond[3];
    else if (!strcmp(what, "secs"))
        *got = (int)pets.secs;
    else if (!strcmp(what, "phrase")) {  /* a number for everything a save must bring back */
        uint8_t t[FILE_BYTES];
        creation_t c;
        snap(&c);
        file_write(&c, t);
        *got = (int)(save_crc(t, sizeof t) & 0xFFFFFFu);
    } else if (!strcmp(what, "name")) {  /* what a box would call it: sixteen first words, sixteen second ones */
        creation_t c;
        snap(&c);
        *got = (int)(title_of(&c) & 255u);
    } else if (!strcmp(what, "song"))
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
    else if (!strcmp(what, "quiet"))     /* the sound let down for a write */
        *got = dip || dip_now < 1.0f;
    else if (!strcmp(what, "caught"))
        *got = mus.caught;
    else if (!strcmp(what, "hook")) {    /* a number for how the hook goes */
        for (*got = 0, i = 0; i < MUS_STEPS; i++)
            *got = (*got * 31 + mus.cur[i]) & 0xFFFFFF;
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
