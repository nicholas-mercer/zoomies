/* SPDX-License-Identifier: GPL-3.0-only */
#include "sound.h"
#include "params.h"
#include "plat.h"
#include "fastmath.h"
#include "../measure.h"

#define FS 44100.0f
#define VOICES SND_VOICES
#define ECHO_N 22050u                    /* a second a side, at half the rate */
#define SWIRL_N 1024u
#define ROOM_LINES 8u
#define SMEAR 4u
#define FULL 8300000.0f                  /* just under 24-bit full scale */
#define GLIDE 4u                         /* times SND_SUB frames, 3 ms: a note taken over that belongs at the other ear, or is much softer, was a click */
#define FAR_VOICES 4u                    /* the second core's share of the six: the first has everything after them to do too */
#define SILENT 4e-4f                     /* a voice this quiet (-68 dB) and only getting quieter is not worth working out */
#ifndef FM1B_CPU2
#define FM1B_CPU2 0                      /* (the build says 1: fm1.toml cpu2) */
#endif

static const uint16_t ROOM_LEN[ROOM_LINES] = {619, 751, 887, 1021, 1187, 1361, 1543, 1777};   /* half rate */
#define ROOM_TOTAL (619 + 751 + 887 + 1021 + 1187 + 1361 + 1543 + 1777)
static const uint16_t SMEAR_LEN[SMEAR] = {113, 162, 241, 399};
#define SMEAR_TOTAL (113 + 162 + 241 + 399)

typedef struct { float b1, b2, lp; } filt_t;             /* one side of a filter */
typedef struct { float a1, a2, a3, g; } coef_t;
typedef struct { float x, s, c; } fold_t;                /* the fold's last input, and the sine and cosine there */
typedef struct { float u, root; } drive_t;               /* the drive's last input, and sqrt(1 + u u) */

/* ---- a string: a line as long as one turn of the note, going round and round. What goes in once is a pluck; each time round it loses a little, the top first */
typedef struct {
    float len, lp, z[2];                 /* the line's length just now, frames; the loss's memory; the stiffness's */
    float hit, wide, turn, hard, late;   /* the blow: how far in it is, how wide, over how long, how strong. hit >= turn: over. late: what the filters hold a turn up by */
    uint32_t at;
} wire_t;
#define WIRE_N 1024u                     /* frames, a power of two: down to 43 Hz. Under that a note goes round twice as often, upside down each time: the right pitch, and hollow */

typedef struct {
    float ph[3], phm, phs;               /* the middle and the two sides; the metal; the sub */
    float fast, slow, up, amp;           /* two decays, the attack's rise, the level */
    filt_t l, r;
    coef_t c;
    fold_t fl, fr;
    float to_l, to_r, loud;              /* where the note belongs, and how loud the last block was: one taken over glides there, `glide` blocks more */
    uint32_t glide;
    float vel, base, note, panl, panr, drift, left;      /* left: frames until it is let go */
    float bite, age;                     /* the filter's own envelope, apart from the loudness; frames since it was struck */
    float round_l, round_r;              /* what GROWL folds: the note without its edges */
    float says;                          /* a throat: where its mouth is */
    wire_t wire[2];                      /* a string's two */
    made_t made;                         /* as it was when it was struck: another place doesn't change what is ringing */
    uint8_t spark, fresh, begun, due;
#if FEEL_TOUCH > 1
    float shut;                          /* octaves its filter is still shut while it arrives */
#endif
    struct { made_t made; float vel, pan, secs; uint8_t note, spark, wait; } next;          /* a note that has to wait for another kind to fade, or for a string to be still: `wait` blocks, 3 ms */
} voice_t;

typedef struct { float ph[2], inc, want; } pad_t;

static voice_t vo[VOICES];
static pad_t pad[3];
static volatile float want[NPARAM];      /* as the knobs say */
static float now_[NPARAM], eff[NPARAM];  /* gliding there; and with the macros on top */
static snd_vibe_t g_soon;                /* the voice G is on his way to */
static float g_up = 1.0f, g_to = 1.0f, g_lean;
static snd_vibe_t vibe = {1200.0f, 1.0f, 0.3f, SND_AS_BEFORE};           /* (only set and read in the audio interrupt, or before it runs) */
static volatile float beat_hz = 2.0f;
static float cutoff_oct, cut_base, trim;
static float smooth, rough;               /* FUZZY, left and right of its middle, 0 .. 1 */
static float bass_ph2, bass_mouth, bass_ph, bass_inc, bass_want, bass_env, bass_amp, bass_left, bass_vel, pad_on, pad_amp, pad_ph, pad_hit, pad_open;
static filt_t bass_f, pad_l, pad_r;
static coef_t bass_c, pad_c;
static float lfo_ph, lfo_val, swirl_ph, duck, duck_now, limit, gain_now;
static float rise_t, rise_d, hush, hush_left, boom_ph, boom_inc, boom_bend, boom_amp, crash_amp, dive;
static volatile float dive_want;
static filt_t rise_l, rise_r;
static volatile float lean_want[NLEANS], lean_[NLEANS];
static coef_t rise_c;
static int timed_is(uint32_t i);         /* timed.h */
static float timed_level(uint32_t i);
static void timed_reset(void);
#if TRIAL_PUNCH
static void punch_reset(void);
#endif
#if FEEL_ANY
static void feels_fresh(void);
#endif
static uint32_t tuning = 0x1234567u;     /* how far out each note is: its own chance, so that no drop changes how the rest are tuned */
static uint32_t noise = 0x1234567u, air_noise[2] = {0x89ABCDEu, 0x3456789u}, half, swirl_w, echo_w;
static float swirl_1 = 420.0f, swirl_2 = 420.0f;         /* how far back each side of the double is */
static float dc_l, dc_r, low_l, low_r;                   /* what the low cuts take away */
static drive_t grit_l, grit_r;
static float tone_l, tone_r;
static float half_l, half_r, prev_l, prev_r, wet_l, wet_r, echo_len, echo_dl, echo_dr;
static PLAT_POOL int16_t echo_l[ECHO_N], echo_r[ECHO_N];
static PLAT_POOL float swirl_l[SWIRL_N], swirl_r[SWIRL_N];
static PLAT_POOL float room[ROOM_TOTAL], smear[SMEAR_TOTAL];
static PLAT_POOL float lines[VOICES][2][WIRE_N], g_line[WIRE_N];          /* the strings: 52 KB */
static wire_t g_wire;
static float g_pluck;                    /* he has struck, this hard, and it isn't in the line yet */
static uint32_t room_at[ROOM_LINES], smear_at[SMEAR];
static float room_lp[ROOM_LINES];
static volatile int8_t scope[SND_SCOPE];
static volatile uint32_t scope_w;
static uint32_t nvoices = VOICES;                        /* how many may be given a note: fewer when the chip can't keep up */

static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
static float keeps(float secs, float n) { return fm_expf(-n / (FS * secs)); }    /* how much is left after n frames of something that dies away to a third in secs */
static inline float sat01(float x) { return fm_clampf(x, 0.0f, 1.0f); }
static float hz(float note) { return 440.0f * fm_exp2f((note - 69.0f) * (1.0f / 12.0f)); }

static void unwind(wire_t *s, float *line)
{
    uint32_t i;
    for (i = 0; i < WIRE_N; i++)
        line[i] = 0.0f;
    s->lp = s->z[0] = s->z[1] = s->hit = s->wide = s->turn = s->late = s->len = 0.0f;
    s->at = 0;
}

void snd_init(void)
{
    uint32_t i;
    for (i = 0; i < NPARAM; i++)
        now_[i] = want[i] = 0.5f;
    snd_silence();
}

void snd_vibe(const snd_vibe_t *v)
{
    snd_vibe_t was = vibe;
    vibe = *v;
    g_soon = *v;
    if (bass_amp < 1e-4f) {
        g_to = 1.0f;                     /* nobody hears him: at once */
        return;
    }
    vibe.voice = was.voice, vibe.bass = was.bass, vibe.bass_saw = was.bass_saw;      /* he has two voices, and going from one to the other in mid-note was a click: */
    g_to = 0.0f;                         /* he ducks for some 15 ms, and comes back as the other (g_turns) */
}

static void g_turns(void)                /* once in SND_SUB frames, before he plays */
{
    if (g_to == 0.0f && (g_up < 0.01f || bass_amp < 1e-4f)) {
        vibe.voice = g_soon.voice, vibe.bass = g_soon.bass, vibe.bass_saw = g_soon.bass_saw;
        unwind(&g_wire, g_line), g_lean = 0.0f;
        g_to = 1.0f;
    }
    if (g_to == 1.0f && g_up > 0.9999f)
        g_up = 1.0f;
}

void snd_set(uint32_t p, float v)
{
    if (p < NPARAM)
        want[p] = v >= 0.0f ? sat01(v) : 0.0f;           /* (also what is not a number) */
}

void snd_tempo(uint32_t bpm10) { beat_hz = (float)bpm10 / 600.0f; }

static void clear(filt_t *f) { f->b1 = f->b2 = f->lp = 0.0f; }

void snd_silence(void)
{
    uint32_t i;
    if (g_to == 0.0f)
        vibe.voice = g_soon.voice, vibe.bass = g_soon.bass, vibe.bass_saw = g_soon.bass_saw;
    g_up = g_to = 1.0f;
    for (i = 0; i < VOICES; i++) {
        vo[i].fast = vo[i].slow = vo[i].amp = vo[i].up = vo[i].phm = vo[i].phs = vo[i].fl.x = vo[i].fr.x = 0.0f;
        vo[i].ph[0] = vo[i].ph[1] = vo[i].ph[2] = 0.0f;
        clear(&vo[i].l);
        clear(&vo[i].r);
    }
    for (i = 0; i < ECHO_N; i++)
        echo_l[i] = echo_r[i] = 0;
    for (i = 0; i < SWIRL_N; i++)
        swirl_l[i] = swirl_r[i] = 0.0f;
    for (i = 0; i < ROOM_TOTAL; i++)
        room[i] = 0.0f;
    for (i = 0; i < SMEAR_TOTAL; i++)
        smear[i] = 0.0f;
    for (i = 0; i < ROOM_LINES; i++)
        room_lp[i] = 0.0f;
    clear(&bass_f);
    clear(&pad_l);
    clear(&pad_r);
    clear(&rise_l);
    clear(&rise_r);
    rise_d = hush = hush_left = boom_amp = crash_amp = 0.0f;
    bass_amp = bass_env = bass_left = pad_on = pad_amp = 0.0f;
    grit_l.u = grit_r.u = 0.0f;
    grit_l.root = grit_r.root = 1.0f;
    tone_l = tone_r = dc_l = dc_r = low_l = low_r = 0.0f;
    wet_l = wet_r = prev_l = prev_r = echo_dl = echo_dr = half_l = half_r = 0.0f;
    unwind(&g_wire, g_line), g_lean = 0.0f;
    g_pluck = 0.0f;
    bass_ph2 = bass_mouth = bass_ph = bass_inc = bass_vel = boom_ph = boom_bend = duck = duck_now = lfo_ph = lfo_val = swirl_ph = 0.0f;
    for (i = 0; i < 3u; i++)
        pad[i].ph[0] = pad[i].ph[1] = pad[i].inc = 0.0f;
    for (i = 0; i < NPARAM; i++) {
        now_[i] = want[i];
        eff[i] = 0.0f;                   /* (worked out before anything is rendered) */
    }
    cut_base = trim = dive = cutoff_oct = 0.0f;          /* (they glide to where they belong) */
    for (i = 0; i < NLEANS; i++)
        lean_want[i] = lean_[i] = 0.0f;
    timed_reset();
#if TRIAL_PUNCH
    punch_reset();
#endif
#if FEEL_ANY
    feels_fresh();
#endif
    bass_c.a1 = pad_c.a1 = rise_c.a1 = 0.0f;             /* (0: tuned afresh when next used) */
    echo_len = 0.25f * FS;
    limit = 1.0f;
    gain_now = 0.0f;
    /* and all that could be told apart by nobody's ear but a test's: from here the same calls always give the same sound */
    for (i = 0; i < VOICES; i++) {
        vo[i].left = vo[i].note = vo[i].vel = 0.0f;
        vo[i].spark = vo[i].fresh = vo[i].begun = vo[i].due = vo[i].next.wait = 0;
        vo[i].says = 0.0f;
        vo[i].made = (made_t){0, 0.0f, 0.0f, 0.0f, 0.0f};
        unwind(&vo[i].wire[0], lines[i][0]);
        unwind(&vo[i].wire[1], lines[i][1]);
        vo[i].panl = vo[i].panr = vo[i].loud = vo[i].bite = vo[i].age = vo[i].round_l = vo[i].round_r = 0.0f;
        vo[i].glide = 0;
#if FEEL_TOUCH > 1
        vo[i].shut = 0.0f;
#endif
    }
    for (i = 0; i < 3u; i++)
        pad[i].want = 0.0f;
    pad_hit = pad_open = pad_ph = rise_t = bass_want = boom_inc = 0.0f;
    swirl_1 = swirl_2 = 420.0f;
    noise = tuning = 0x1234567u;
    air_noise[0] = 0x89ABCDEu;
    air_noise[1] = 0x3456789u;
    half = swirl_w = echo_w = 0;
}

static inline float rnd(uint32_t *from)
{
    *from = *from * 1664525u + 1013904223u;
    return (float)(*from >> 8) * (1.0f / 16777216.0f);
}
static float rnd01(void) { return rnd(&noise); }

void snd_voices(uint32_t n) { nvoices = n < 2u ? 2u : n > VOICES ? VOICES : n; }

static void begin(voice_t *v, uint32_t note, float vel, float pan, int spark, float secs, const made_t *made)
{
    float p;
    v->next.wait = 0;
    v->fresh = v->amp < 1e-4f;
    v->made = *made;
    v->begun = 0;
    v->note = (float)note;
    v->drift = (rnd(&tuning) - 0.5f) * 0.09f;            /* no two notes tuned quite alike: up to 4.5 cents */
    v->base = hz((float)note + v->drift);
    v->vel = vel;
    v->left = (secs + 0.00375f * fm_exp2f(eff[P_SOFT] * 7.6f)) * FS;        /* (with SOFT up it takes a while to be there: let go before that, there would be nothing) */
    v->spark = (uint8_t)(spark != 0);
    v->fast = v->slow = v->bite = 1.0f;
    v->age = 0.0f;
    v->up = made->kind == MADE_STRING ? fm_maxf(0.0f, 1.0f - 6.0f * eff[P_SOFT]) : 0.0f;          /* the level glides from where it was: a note taken over does not click. (A string brings its own start) */
    p = spark ? sat01(pan) : 0.28f + 0.44f * sat01(pan);
    v->to_l = 1.4f * fm_cosf(p * 0.5f * FM_PI);
    v->to_r = 1.4f * fm_sinf(p * 0.5f * FM_PI);
    v->glide = GLIDE;
    if (v->fresh) {                      /* nobody was there: at once */
        v->panl = v->to_l;
        v->panr = v->to_r;
        v->glide = 0;
    }
}

void snd_note(uint32_t note, float vel, float pan, int spark, float secs)
{
    uint32_t i, best = 0;
    voice_t *v;
    float low = 1e9f;
    const made_t *made = spark ? &vibe.zed : &vibe.pancake;
    for (i = 0; i < nvoices; i++) {
        float e = vo[i].next.wait ? (vo[i].next.spark ? 0.6f : 2.0f) : vo[i].amp + (vo[i].fast + vo[i].slow) * (vo[i].spark ? 0.3f : 1.0f);
        if (e < low) {
            low = e;
            best = i;
        }
    }
    v = &vo[best];
    if (v->amp >= 1e-4f && (v->next.wait || made->kind != v->made.kind || made->kind == MADE_STRING)) {
        v->next.note = (uint8_t)note, v->next.vel = vel, v->next.pan = pan, v->next.secs = secs, v->next.spark = (uint8_t)(spark != 0), v->next.made = *made;
        if (!v->next.wait)
            v->next.wait = GLIDE;
        return;
    }
    begin(v, note, vel, pan, spark, secs, made);
}

void snd_bass(uint32_t note, float vel, float secs)
{
    bass_want = hz((float)note) / FS;
    if (bass_inc == 0.0f || bass_amp < 0.02f)
        bass_inc = bass_want;
    if (vibe.voice.scoop > 0.0f && bass_left <= 0.0f)                                /* from below, if he had let go: tied to the last, he slides */
        bass_inc = bass_want * fm_exp2f(vibe.voice.scoop * vel * (-1.0f / 12.0f));
    g_pluck = bass_left > 0.0f ? 0.6f * vel : vel;       /* (tied to the last: softer) */
    bass_vel = vel;
    bass_env = 1.0f;
    bass_left = secs * FS;
}

void snd_chord(uint32_t which, uint32_t note, float vel)
{
    if (which >= 3u)
        return;
    pad[which].want = hz((float)note) / FS;
    if (pad[which].inc == 0.0f || pad_amp < 0.02f)
        pad[which].inc = pad[which].want;
    pad_hit = fm_clampf(vel * 127.0f / 90.0f, 0.4f, 1.4f);
    pad_on = fm_minf(pad_hit, 1.3f);        /* (how far it opens: 0 is shut) */
}

void snd_bass_off(void) { bass_left = 0.0f; }
void snd_chord_off(void) { pad_on = 0.0f; }

void snd_rest(void)
{
    uint32_t i;
    for (i = 0; i < VOICES; i++)                         /* (a long one held on for seconds after everybody had stopped) */
        vo[i].left = vo[i].next.secs = 0.0f, vo[i].due = 0;
    bass_left = 0.0f;
    pad_on = 0.0f;
}

void snd_beat(void) { duck = 1.0f; }

void snd_rise(float secs)
{
    rise_t = 0.0f;
    rise_d = secs * FS;
}

void snd_hush(void)
{
    hush_left = FS;                      /* a second at most: it always lets go by itself */
    rise_d = 0.0f;
}

void snd_slam(uint32_t note)
{
    float f = hz((float)note);
    while (f > 62.0f)
        f *= 0.5f;
    hush_left = rise_d = 0.0f;
    boom_inc = f / FS;
    boom_bend = 1.0f;
    boom_amp = crash_amp = 1.0f;
    boom_ph = 0.0f;
}

void snd_lean(uint32_t what, float v)
{
    if (what < NLEANS)
        lean_want[what] = v >= 0.0f ? sat01(v) : 0.0f;
}
float snd_leaning(uint32_t what) { return what < NLEANS ? fm_maxf(lean_[what], timed_level(what)) : 0.0f; }

void snd_dive(int on) { dive_want = on ? 1.0f : 0.0f; }

/* A hand on the white keys (PAWS ON), on top of everything the knobs say, each time from where they are now. Each has its own things to move, so any number of them go
 * together, and each goes towards a place that is as far as a knob could have gone: never past it, and never back if the knob is further on already.
 * The filter is the one thing two of them share: it opens to LEAN_TOP at most, or stays where BRIGHT has it */
#define LEAN_TOP 3.4f                    /* octaves above the place's own */
static float further(float at, float to, float by) { return at < to ? at + (to - at) * by : at; }
static void leans(void)
{
    static const float IN[NLEANS] = {0.006f, 0.0036f, 0.005f, 0.008f}, OUT[NLEANS] = {0.003f, 0.0022f, 0.0008f, 0.004f};       /* 0.1 .. 0.2 s in; 0.2 .. 0.3 out, and BLOOM 0.9 */
    float open, any = 0.0f;
    uint32_t i;
    for (i = 0; i < NLEANS; i++) {
        float to = timed_is(i) ? 0.0f : lean_want[i], at = lean_[i];
        at += (to - at) * (to > at ? IN[i] : OUT[i]);
        lean_[i] = at = to <= 0.0f && at < 0.0005f ? 0.0f : at;
        any += at;
    }
    if (any <= 0.0f)
        return;                          /* nobody is: not a bit of the sound is touched */
    eff[P_SPEED] = further(eff[P_SPEED], 0.74f, lean_[LEAN_WOBBLE]);                 /* the LFO there is, about two a second */
    eff[P_SQUELCH] = further(eff[P_SQUELCH], 0.5f, 0.6f * lean_[LEAN_SHINE]);
    eff[P_ECHO] = further(eff[P_ECHO], 0.72f, lean_[LEAN_BLOOM]);
    eff[P_ROOMY] = further(eff[P_ROOMY], 0.8f, lean_[LEAN_BLOOM]);
    eff[P_PUMP] = further(eff[P_PUMP], 0.95f, lean_[LEAN_PUMP]);
    open = cutoff_oct + 2.0f * lean_[LEAN_SHINE] + 1.6f * lfo_val * lean_[LEAN_WOBBLE];
    cutoff_oct = fm_minf(open, fm_maxf(cutoff_oct, LEAN_TOP));
}

#include "timed.h"
#if TRIAL_PUNCH
#include "punch.h"
#endif

#if FEEL_ANY                              /* ---- feel.h's: what is looked up once a block for all of them */
static float cut_own;                    /* the filter as the knobs have it, without a hand on PAWS ON: what is moved to make room must not take back what a hand opens */
#if FEEL_MOVE
static float at_where[4];                /* how much of the wiggle each stop of WHERE has: one of them all of it, but while it goes over */
static float lfo_2;                      /* a slower turn, for a wiggle that wanders */
static feel_t feel;                      /* the place's, gliding there */
#endif
static void feels(void)
{
    cut_own = cutoff_oct;
#if FEEL_MOVE
    {
        uint32_t i, where = (uint32_t)(eff[P_WHERE] * 3.999f);
        for (i = 0; i < 4u; i++) {
            float to = i == where ? 1.0f : 0.0f;
            at_where[i] += (to - at_where[i]) * 0.02f;   /* as a knob goes: some 35 ms */
            if (fm_fabsf(to - at_where[i]) < 0.0005f)
                at_where[i] = to;
        }
        feel.apart += (vibe.feel.apart - feel.apart) * 0.004f;
        feel.drift += (vibe.feel.drift - feel.drift) * 0.004f;
        feel.lean += (vibe.feel.lean - feel.lean) * 0.004f;
    }
#endif
}
static void feels_fresh(void)            /* silence: everything is where it belongs */
{
#if FEEL_MOVE
    uint32_t i, where = (uint32_t)(want[P_WHERE] * 3.999f);
    for (i = 0; i < 4u; i++)
        at_where[i] = i == where ? 1.0f : 0.0f;
    lfo_2 = 0.0f;
    feel = vibe.feel;
#endif
}
#if FEEL_MOVE
/* The filter opens as far as a note has anything to let through, and what would open it further is heard by nobody. So a wiggle that has no room above
 * goes round a place lower down by what is missing: never by more than three times as far as it is deep, so with AMOUNT at nothing nothing is moved. from: where the filter is without them, octaves */
static float room_for(float from, float note, const made_t *m, float deep)
{
    float top = fm_minf(13.0f, 8.7814f + (note - 69.0f) * (1.0f / 12.0f) + (m->kind == MADE_WAVE ? 4.1f : m->kind == MADE_THROAT ? 3.3f : 3.5f - 1.2f * m->dull));       /* 8 kHz; its 17th multiple; a throat's 10th; a string's 5th to 11th, by how dull it is: they have less up there */
    return fm_clampf(0.85f * (from + 0.8f * deep - top), 0.0f, 3.0f * deep);
}
#endif
#endif

#if FEEL_TOUCH
static float less(float at, float by) { return at - fm_minf(by, at > 0.0f ? at : 0.0f); }        /* (what is left after a big knob has taken all it can) */
static float past(float x) { return x > 0.002f ? x - 0.002f : x < -0.002f ? x + 0.002f : 0.0f; }         /* (a knob glides to its place and never quite gets there) */
#endif

/* the macros, on top of where the detail controls were left */
static void controls(void)
{
    float b, f, o, d;
    uint32_t i;
    for (i = 0; i < NPARAM; i++) {
        now_[i] += (want[i] - now_[i]) * 0.02f;          /* about 35 ms: no steps between a knob's clicks */
        eff[i] = now_[i];
    }
    b = now_[P_BRIGHT] * 2.0f - 1.0f;
    f = now_[P_FUZZY] * 2.0f - 1.0f;
    o = now_[P_BOUNCY] * 2.0f - 1.0f;
    d = now_[P_DREAMY] * 2.0f - 1.0f;
    dive += (dive_want - dive) * (dive_want > dive ? 0.0025f : 0.012f);  /* down in about a third of a second, up quicker */
    cutoff_oct = b * 2.8f - (vibe.deep > 0.0f ? vibe.deep : 4.2f) * dive;
    rough = fm_maxf(f, 0.0f);
    smooth = fm_maxf(-f, 0.0f);          /* it used to take away what GROWL and GRIT there was, and in a place without any it did nothing: now it rounds the note itself, for the cats and never the chords */
    eff[P_SHAPE] *= 1.0f - 0.8f * smooth;
    eff[P_METAL] *= 1.0f - 0.6f * smooth;
    eff[P_SNAP] *= 1.0f - 0.5f * smooth;
    eff[P_GROWL] += 0.5f * f;
    eff[P_GRIT] += 0.65f * f;
    eff[P_AIR] += 0.2f * f;
#if FEEL_TOUCH                            /* a place that has less than they take was at nothing half way round: now it gets there at the end */
    eff[P_LENGTH] = o > 0.0f ? lerp(eff[P_LENGTH], less(eff[P_LENGTH], 0.45f), o) : eff[P_LENGTH] - 0.45f * o;
    eff[P_TAIL] = d < 0.0f ? lerp(eff[P_TAIL], less(eff[P_TAIL], 0.35f), -d) : eff[P_TAIL] + 0.35f * d;
    eff[P_TAIL] = o > 0.0f ? lerp(eff[P_TAIL], less(eff[P_TAIL], 0.45f), o) : eff[P_TAIL] - 0.45f * o;
#else
    eff[P_LENGTH] -= 0.45f * o;
    eff[P_TAIL] -= 0.45f * o;
#endif
    eff[P_SNAP] += 0.4f * o;
    eff[P_SOFT] += 0.4f * fm_maxf(d, 0.0f) - 0.3f * fm_maxf(o, 0.0f);
#if FEEL_TOUCH
    eff[P_SWIRL] = d < 0.0f ? lerp(eff[P_SWIRL], less(eff[P_SWIRL], 0.5f), -d) : eff[P_SWIRL] + 0.5f * d;
    eff[P_ECHO] = d < 0.0f ? lerp(eff[P_ECHO], less(eff[P_ECHO], 0.4f), -d) : eff[P_ECHO] + 0.4f * d;
    eff[P_ROOMY] = (d < 0.0f ? lerp(eff[P_ROOMY], less(eff[P_ROOMY], 0.55f), -d) : eff[P_ROOMY] + 0.55f * d) + 0.25f * dive;
#else
    eff[P_TAIL] += 0.35f * d;
    eff[P_SWIRL] += 0.5f * d;
    eff[P_ECHO] += 0.4f * d;
    eff[P_ROOMY] += 0.55f * d + 0.25f * dive;
#endif
    eff[P_SQUELCH] += 0.35f * dive;
    for (i = P_SHAPE; i < NPARAM; i++)
        eff[i] = sat01(eff[i]);
#if FEEL_ANY
    feels();
#endif
    leans();
    timed_leans();
#if TRIAL_PUNCH
    punch_leans();
#endif
    cut_base += (vibe.cutoff - cut_base) * 0.02f;
    trim += (vibe.trim - trim) * 0.02f;
}

/* --------------------------------------------------------------- parts --- */
static inline float blep(float t, float dt)      /* takes the edge off a jump, so high notes don't whistle */
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

/* sine, triangle, saw, square, and everything between */
static inline float wave(float ph, float inc, float shape)
{
    float s = shape * 3.0f, tri, saw, sq, ph2;
    if (s < 1.0f) {
        tri = 1.0f - 4.0f * fm_fabsf(ph - 0.5f);
        return lerp(-fm_sin_turns(ph + 0.25f), tri, s);
    }
    saw = 2.0f * ph - 1.0f - blep(ph, inc);
    if (s < 2.0f) {
        tri = 1.0f - 4.0f * fm_fabsf(ph - 0.5f);
        return lerp(tri, saw * 0.7f, s - 1.0f);
    }
    ph2 = ph + 0.5f;
    if (ph2 >= 1.0f)
        ph2 -= 1.0f;
    sq = (ph < 0.5f ? -1.0f : 1.0f) - blep(ph, inc) + blep(ph2, inc);         /* (the same way up as the saw: until 1.4.0-beta1 it wasn't, and near SHAPE 80 the two took the note itself away) */
    return lerp(saw * 0.7f, sq * 0.6f, s - 2.0f);
}

static inline float turn(float *ph, float inc)
{
    *ph += inc;
    if (*ph >= 1.0f)
        *ph -= 1.0f;
    return *ph;
}

/* Folding and driving make new overtones, and those above what the sample rate can hold come back down as notes that are
 * not in any key. So neither is applied to a sample but to the line from the last one to this: the change in the curve's
 * integral over the change in the input. Where the input hardly moves that is the curve itself. */
static inline void sin_cos(float turns, float *s, float *c)
{
#if FM_CX
    fm1_cx_t p = fm1_cx_sincos(turns + turns);                   /* the FM-1 has both from one instruction */
    *s = p.f.hi;
    *c = p.f.lo;
#else
    *s = fm_sin_turns(turns);
    *c = fm_sin_turns(turns + 0.25f);
#endif
}

static inline float fold(float x, fold_t *f, float q, float per)  /* sin(2 pi q x); per: 1 / (2 pi q) */
{
    float dx = x - f->x, s, c, y;
    sin_cos(q * x, &s, &c);
    if (dx < 0.004f && dx > -0.004f)
        y = 0.5f * (s + f->s);
    else
        y = (f->c - c) * per / dx;
    f->x = x;
    f->s = s;
    f->c = c;
    return y;
}

/* u / sqrt(1 + u u). Its integral is the root itself, and a difference of two roots over the difference of their inputs is
 * the sum of the inputs over the sum of the roots: nothing cancels, however close they are */
static inline float drive(float u, drive_t *d)
{
    float root = fm_sqrtf(1.0f + u * u), y = (u + d->u) / (root + d->root);
    d->u = u;
    d->root = root;
    return y;
}

/* GROWL. A saw's edge pushed through a fold is a new edge, and those can't be drawn at this rate: they came back down 30 to 50 dB under the note, in no key. So the edges go
 * round the fold and only what is round goes through it. (tools/lab/fold.py has it against the real thing at 16 times the rate, and against twice the rate, which costs more
 * and mends less) */
static inline float growls(float x, float *lp, float c, fold_t *f, float q, float per, float push, float mix)
{
    *lp += (x - *lp) * c;
    return lerp(x, 0.7f * fold(*lp * push, f, q, per) + 0.85f * (x - *lp), mix);
}

typedef struct {                         /* what a string is, for a block: the same for both of a note's */
    float loss, stiff, keep, spot, air, late;
    uint8_t stages, over;
} gut_t;

static float atan_(float x)              /* within 0.00001, for what a filter's delay needs */
{
    float a = fm_fabsf(x), t = a > 1.0f ? 1.0f / a : a, u = t * t, y;
    y = t * (0.9998660f + u * (-0.3302995f + u * (0.1801410f + u * (-0.0851330f + u * 0.0208351f))));
    y = a > 1.0f ? 0.5f * FM_PI - y : y;
    return x < 0.0f ? -y : y;
}

/* how long the line has to be for this note: a turn, less what the loss and the stiffness hold it up by. dull 0 .. 1, stiff 0 .. 1; ring: seconds to a thousandth */
static float gut(gut_t *g, float pitch, float dull, float stiff, float ring, float open)
{
    float turn_ = 1.0f / pitch, s, c, w = FM_TWO_PI * pitch, d, p;
    g->over = 0;
    while (turn_ > (float)(WIRE_N - 8u)) {
        turn_ *= 0.5f;
        g->over ^= 1u;                   /* (once is upside down. Twice, under 21 Hz, isn't a note any more) */
    }
    sin_cos(pitch, &s, &c);
    p = fm_expf(-FM_TWO_PI * fm_clampf(pitch * fm_exp2f(5.8f - 3.3f * dull + open), 0.02f, 0.42f));
    d = 0.5f * fm_exp2f(1.6f * dull) / (FS * pitch * (1.0f - c));                    /* and no more than takes the note itself away by 4 to 13 dB a second: high up it goes round so often that a little is a lot */
    p = fm_minf(p, 1.0f + (1.0f - fm_sqrtf(1.0f + 4.0f * d)) / (2.0f * d));
    g->loss = 1.0f - p;
    d = turn_ - atan_(p * s / (1.0f - p * c)) / w;
    g->stages = pitch < 0.095f ? 2u : 0u;
    g->stiff = 0.0f;
    if (g->stages) {
        float most = 1.0f + stiff * fm_maxf(0.21f * turn_ - 1.0f, 0.0f), a = -(most - 1.0f) / (most + 1.0f);
        g->stiff = a;
        d -= 2.0f * (1.0f - 2.0f / w * atan_(a * s / (1.0f + a * c)));
    }
    g->keep = fm_exp2f(-9.966f * turn_ / (FS * ring));
    g->late = turn_ - d;
    return fm_maxf(d, 2.0f);
}

/* the blow: a push, as wide as the note's own turn when it is soft, and then nearly a sine; a hard one is narrow and has everything in it. What it leans to one side is taken
 * back evenly over that turn, so nothing is left but the note */
static void strike(wire_t *s, float hardness, float vel)
{
    s->wide = fm_maxf(s->len * fm_exp2f(-3.6f * hardness), 5.0f);
    s->hit = 0.0f;
    s->turn = fm_maxf(fm_floorf(s->len + s->late + 0.5f), s->wide);
    s->hard = 0.8f * vel * fm_exp2f(1.8f * hardness);
}

static inline float line_at(const float *line, uint32_t at, float back)      /* a smooth curve through four points: a straight line would dull each note differently */
{
    uint32_t k = (uint32_t)back;
    float f = back - (float)k, x0 = line[(at - k + 1u) & (WIRE_N - 1u)], x1 = line[(at - k) & (WIRE_N - 1u)], x2 = line[(at - k - 1u) & (WIRE_N - 1u)], x3 = line[(at - k - 2u) & (WIRE_N - 1u)];
    return (((((x3 - x0) * (1.0f / 6.0f) + (x1 - x2) * 0.5f) * f + (x0 + x2) * 0.5f - x1) * f) + x2 - x0 * (1.0f / 3.0f) - x1 * 0.5f - x3 * (1.0f / 6.0f)) * f + x1;
}

/* and through six. A short line goes round thousands of times a second, and what four points lose between two frames, a little more or less for each note, took everything but the
 * note itself away in a tenth of a second from note 96 on. Long ones never notice (tools/lab/strings.py) */
#define SHORT_LINE 48.0f
static inline float short_at(const float *line, uint32_t at, float back)
{
    uint32_t k = (uint32_t)back;
    float f = back - (float)k, a = f + 2.0f, b = f + 1.0f, c = f - 1.0f, d = f - 2.0f, e = f - 3.0f, ab = a * b, de = d * e, fc = f * c;
#define AT(i) line[(at - k + 2u - (i)) & (WIRE_N - 1u)]
    return fc * de * (AT(1u) * a * (1.0f / 24.0f) - AT(0u) * b * (1.0f / 120.0f)) + ab * de * (AT(3u) * f * (1.0f / 12.0f) - AT(2u) * c * (1.0f / 12.0f))
           + ab * fc * (AT(5u) * d * (1.0f / 120.0f) - AT(4u) * e * (1.0f / 24.0f));
#undef AT
}

static void wire(wire_t *s, float *line, const gut_t *g, float len, float *out, uint32_t n, uint32_t *hiss)
{
    float now = s->len, by = (len - now) / (float)n, keep = g->over ? -g->keep : g->keep, lp = s->lp, z0 = s->z[0], z1 = s->z[1], loss = g->loss, stiff = g->stiff, spot = g->spot;
    float ear = 0.5f - 0.38f * spot, lean = s->hard * s->wide * 0.5f / fm_maxf(s->turn, 1.0f), per = 1.0f / fm_maxf(s->wide, 1.0f);
    uint32_t j, at = s->at;
    for (j = 0; j < n; j++) {
        float y, t;
        lp += ((now < SHORT_LINE && now > 3.0f ? short_at(line, at, now) : line_at(line, at, now)) - lp) * loss;
        now += by;
        y = lp;
        if (g->stages) {
            t = stiff * y + z0, z0 = y - stiff * t;
            y = stiff * t + z1, z1 = t - stiff * y;
        }
        y *= keep;
        if (s->hit < s->turn) {
            y -= lean;
            if (s->hit < s->wide)
                y += s->hard * (0.5f - 0.5f * fm_sin_turns(s->hit * per + 0.25f));
            s->hit += 1.0f;
        }
        if (g->air > 0.0f)
            y += g->air * (rnd(hiss) - 0.5f);
        line[at & (WIRE_N - 1u)] = y;
        /* heard from one spot along it: in the middle, half of it is missing, and by the end it is thin and has everything */
        out[j] = y - spot * line[(at - (uint32_t)(now * ear)) & (WIRE_N - 1u)];
        at++;
    }
    s->at = at;
    s->len = now;
    s->lp = fm_flush(lp);
    s->z[0] = fm_flush(z0);
    s->z[1] = fm_flush(z1);
}

static coef_t tune(float cut, float k)
{
    coef_t c;
    float g = fm_tanf(FM_PI * fm_clampf(cut, 40.0f, 14000.0f) / FS);
    c.a1 = 1.0f / (1.0f + g * (g + k));
    c.a2 = g * c.a1;
    c.a3 = g * c.a2;
    c.g = g / (1.0f + g);
    return c;
}

/* the filter goes to its new place over the block, not in a step: steps are heard as a buzz on every snap */
static inline coef_t toward(const coef_t *a, const coef_t *b, float n)
{
    coef_t d;
    d.a1 = (b->a1 - a->a1) * n;
    d.a2 = (b->a2 - a->a2) * n;
    d.a3 = (b->a3 - a->a3) * n;
    d.g = (b->g - a->g) * n;
    return d;
}

static inline void step(coef_t *c, const coef_t *d)
{
    c->a1 += d->a1;
    c->a2 += d->a2;
    c->a3 += d->a3;
    c->g += d->g;
}

/* two poles that stay put when swept, and a third for a rounder top */
static inline float filt(filt_t *f, const coef_t *c, float x)
{
    float v3 = x - f->b2, v1 = c->a1 * f->b1 + c->a2 * v3, v2 = f->b2 + c->a2 * f->b1 + c->a3 * v3, t;
    f->b1 = 2.0f * v1 - f->b1;
    f->b2 = 2.0f * v2 - f->b2;
    t = (v2 - f->lp) * c->g;
    v2 = f->lp + t;
    f->lp = v2 + t;
    return v2;
}

static void rest(filt_t *f)
{
    f->b1 = fm_flush(f->b1);
    f->b2 = fm_flush(f->b2);
    f->lp = fm_flush(f->lp);
}

/* one core's workspace for a voice: the source writes a and b, and everything after it is the same whatever the source is */
typedef struct { float a[SND_SUB], b[SND_SUB], fast[SND_SUB], amp[SND_SUB]; } bench_t;
/* what every voice reads this block: worked out once, from the knobs */
typedef struct {
    float shape, metal, growl, air, chonk, side, apart, reso, ringing, lfo_cut, vibrato, snap;
    float q, per, mix;                   /* the fold */
    float up, up_s, bite, bite_z;        /* the attacks; and how much of the bite is left after a block */
    float fast[3], slow[3], tail[2];     /* Pancake's while it lasts, and after; Zed's */
    float level[2];
    float fuzz;                          /* octaves: rough lets its top out, smooth keeps it in */
    float ring[2], damp;                 /* a string: seconds it rings, and once it is let go */
#if FEEL_ANY
    float base2;                         /* the place's own filter, octaves */
    float amt, late;                     /* AMOUNT; how much further on SOFT is than the place has it, 0 .. 1 */
#endif
} now_t;


#if FEEL_MOVE
static float moves(uint32_t i)           /* where note i is in the wiggle, -1 .. 1 */
{
#if FEEL_MOVE > 1
    if (feel.apart != 0.0f || feel.drift != 0.0f || feel.lean != 0.0f) {
        float at = lfo_ph + feel.apart * (float)i, y = fm_sin_turns(at);
        y = (y + 0.5f * feel.lean * fm_sin_turns(2.0f * at)) / (1.0f + 0.3f * fm_fabsf(feel.lean));
        return y + 0.4f * feel.drift * (fm_sin_turns(lfo_2 + 1.7f * feel.apart * (float)i) - y);
    }
#endif
    (void)i;
    return lfo_val;
}
static float sway(float at, float far, float by) { return sat01(fm_clampf(at, 0.8f * far, 1.0f - 0.8f * far) + by * far); }       /* (as below) */
static void moved(now_t *w, const now_t *all, uint32_t i)        /* what one note reads, in place of what all of them did */
{
    float by = moves(i);
    w->lfo_cut = by * w->amt * 2.2f * at_where[0];
    w->growl = sway(all->growl, w->amt * 0.5f * at_where[2], by);
    w->shape = sway(all->shape, w->amt * 0.5f * at_where[3], by);
    w->mix = 0.62f * sat01(w->growl * 3.0f);             /* (look() says what these are) */
    w->q = 0.25f + 2.1f * w->growl * w->growl;
    w->per = 1.0f / (FM_TWO_PI * w->q);
}
#else
/* round a knob's place, or as near it as there is room for: at 0 or full half of the wiggle used to be cut off, and stood still */
static float sway(float at, float far) { return sat01(fm_clampf(at, 0.8f * far, 1.0f - 0.8f * far) + lfo_val * far); }
#endif

static void look(now_t *w, float n)
{
    float amt = eff[P_AMOUNT], length, tail, q, away = 1.0f;
#if FEEL_TOUCH
    float hold = vibe.lead.hold;
#else
#define hold vibe.lead.hold
#endif
#if !FEEL_MOVE
    uint32_t where = (uint32_t)(eff[P_WHERE] * 3.999f);
#endif
    w->shape = eff[P_SHAPE], w->metal = eff[P_METAL], w->growl = eff[P_GROWL], w->air = eff[P_AIR] * eff[P_AIR] * 0.5f;
    w->lfo_cut = w->vibrato = 0.0f;
#if FEEL_MOVE                             /* (the rest of it is each note's: moved) */
    w->vibrato = (0.35f * amt + 0.65f * amt * amt) * 0.7f * at_where[1];
#else
    if (where == 0u)
        w->lfo_cut = lfo_val * amt * 2.2f;
    else if (where == 1u)
        w->vibrato = amt * amt * 0.7f;
    else if (where == 2u)
        w->growl = sway(w->growl, amt * 0.5f);
    else
        w->shape = sway(w->shape, amt * 0.5f);
#endif
#if FEEL_ANY
    w->base2 = fm_log2f(fm_maxf(cut_base, 40.0f));
    w->amt = amt;
    w->late = 0.0f;
#endif
#if FEEL_TOUCH
    {                                                    /* LENGTH was told apart from what stays only where nothing does. From where the place has it: less of it stays, down to a pluck; or more */
        float home = vibe.feel.length, x = past(eff[P_LENGTH] - home);
        hold = x < 0.0f ? hold * (1.0f + 0.9f * x / home) : fm_minf(hold * (1.0f + 0.5f * x / (1.0f - home)), 1.0f);
    }
#if FEEL_TOUCH > 1
    w->late = sat01(past(eff[P_SOFT] - vibe.feel.soft) / (1.0f - vibe.feel.soft));
#endif
#endif
    w->up = 1.0f - keeps(SND_PARAM[P_SOFT].lo * fm_exp2f(eff[P_SOFT] * SND_PARAM[P_SOFT].oct), 1.0f);      /* 2.5 ms .. 0.5 s */
    w->up_s = 1.0f - keeps(SND_PARAM[P_SOFT].lo * fm_exp2f(eff[P_SOFT] * 4.0f), 1.0f);
    length = SND_PARAM[P_LENGTH].lo * fm_exp2f(eff[P_LENGTH] * SND_PARAM[P_LENGTH].oct);                   /* 45 ms .. 1.2 s */
    tail = SND_PARAM[P_TAIL].lo * fm_exp2f(eff[P_TAIL] * SND_PARAM[P_TAIL].oct);                           /* 0.15 .. 3 s */
    w->fast[0] = w->fast[1] = keeps(length, 1.0f);
    w->slow[1] = keeps(tail, 1.0f);
    w->slow[0] = 1.0f - (1.0f - w->slow[1]) * (1.0f - 0.97f * hold);
    if (vibe.lead.cut > 0.0f) {
        q = keeps(0.02f * fm_exp2f(eff[P_TAIL] * 5.0f), 1.0f);                       /* 20 ms .. 0.6 s */
        w->slow[1] = lerp(w->slow[1], fm_minf(w->slow[1], q), vibe.lead.cut);
        w->fast[1] = lerp(w->fast[1], fm_minf(w->fast[1], q), vibe.lead.cut);
    }
    if (vibe.spark.length != 0.0f)
        away = fm_exp2f(vibe.spark.length);
    w->fast[2] = keeps(length * away, 1.0f);
    w->slow[2] = keeps(tail * away, 1.0f);
    /* the bite is over before the note is: half way, by ear's reckoning, between a pluck of 120 ms and what LENGTH says. So SNAP is a bite on a long note too, and not a slow yawn */
    w->bite = keeps(fm_sqrtf(length * 0.12f), n);
    w->bite_z = keeps(fm_sqrtf(length * away * 0.12f), n);
    w->ring[0] = 4.0f * fm_exp2f(2.5f * eff[P_LENGTH]);                              /* longer than its loudness is let: what makes a string end is LENGTH and TAIL, as with any other */
    w->ring[1] = w->ring[0] * fm_maxf(away, 0.6f);
    w->damp = 0.5f * fm_exp2f(5.0f * eff[P_TAIL]);
    w->tail[1] = 0.06f + 0.5f * eff[P_TAIL];
    w->tail[0] = fm_minf(w->tail[1] + 0.38f * hold, 0.92f);                /* what stays, has to be there to stay */
#undef hold
    w->fuzz = 1.1f * rough - 0.7f * smooth;
    w->snap = eff[P_SNAP] * eff[P_SNAP] * 4.5f;
    w->reso = 1.5f - 1.3f * eff[P_SQUELCH];
    w->ringing = 1.0f - 0.3f * eff[P_SQUELCH];
    w->apart = eff[P_WIDE] * eff[P_WIDE] * 0.3f;                                     /* semitones */
    w->side = fm_minf(eff[P_WIDE] * 2.0f, 1.0f) * 0.85f;
    w->chonk = eff[P_CHONK] * 0.8f;
    w->mix = 0.62f * sat01(w->growl * 3.0f);                                         /* some of the edge stays: all fold is a flute */
    w->q = 0.25f + 2.1f * w->growl * w->growl;                                       /* turns: at full, folded over and over */
    w->per = 1.0f / (FM_TWO_PI * w->q);
    w->level[0] = eff[P_PANCAKE] * eff[P_PANCAKE] * 1.7f;
    w->level[1] = eff[P_ZED] * eff[P_ZED] * 1.5f;
}

/* the first kind of voice: a wave from sine to square, and two more beside it */
static void of_wave(voice_t *v, const now_t *w, bench_t *o, uint32_t n, float pitch)
{
    float times = v->spark ? vibe.spark.bell : vibe.lead.bell, bell = v->spark ? fm_maxf(w->metal, vibe.spark.metal) : w->metal;
    float shape = v->spark ? sat01(w->shape + vibe.spark.shape) : w->shape, side = v->spark ? 0.0f : w->side, inc[3], incm = pitch * times, bend, norm;
    uint32_t j;
    norm = v->spark ? 0.62f : 0.62f / (1.0f + 0.55f * side) / (1.0f + 0.35f * w->chonk);
    inc[0] = pitch;
    inc[1] = pitch * fm_exp2f(-w->apart * (1.0f / 12.0f));
    inc[2] = pitch * fm_exp2f(w->apart * (0.93f / 12.0f));
    bend = 0.55f * bell * fm_clampf(0.035f * (3.0f / times) / pitch - 0.6f, 0.0f, 1.0f);             /* less, high up */
    bell = sat01(bell * 1.6f);
    for (j = 0; j < n; j++) {
        float x = wave(turn(&v->ph[0], inc[0]), inc[0], shape), y, a, b;
        if (bell > 0.002f) {                             /* its own pair of sines, faded in over the plain wave */
            y = fm_sin_turns(turn(&v->phm, incm));
            x = lerp(x, fm_sin_turns(v->ph[0] + 1.0f + y * bend * (0.15f + o->fast[j])), bell);
        }
        a = b = x;
        if (side > 0.002f) {
            a += side * wave(turn(&v->ph[1], inc[1]), inc[1], w->shape);
            b += side * wave(turn(&v->ph[2], inc[2]), inc[2], w->shape);
        }
        o->a[j] = a * norm;
        o->b[j] = b * norm;
    }
}

/* the second kind: a string, or two beside each other when WIDE is up. SHAPE is where it is struck and how hard, METAL how stiff it is, AIR blows on it, LENGTH how long it rings, and TAIL how soon a paw is on it after */
static void of_string(voice_t *v, const now_t *w, bench_t *o, uint32_t n, float pitch, uint32_t i, uint32_t *hiss)
{
    const made_t *m = &v->made;
    float shape = v->spark ? sat01(w->shape + vibe.spark.shape) : w->shape, side = v->spark ? 0.0f : w->side, apart = v->spark ? 0.0f : w->apart * (0.5f / 12.0f), stiff = fm_maxf(m->stiff, w->metal);
    float ring = w->ring[v->spark] * fm_exp2f((60.0f - v->note) * (1.0f / 60.0f)), len, norm, hard, a, b;
    gut_t g;
    uint32_t j, two = side > 0.002f;
#if FEEL_TOUCH > 1
    float breath = fm_maxf(m->breath, 0.8f * w->late);   /* a slow start is a bow's: it goes on being played, and there is still a string there when it has arrived */
    float dull = m->dull * (1.0f - 0.6f * w->late);
#else
#define breath m->breath
#define dull m->dull
#endif
    if (v->left <= 0.0f)
        ring = fm_minf(ring, w->damp);
    else
        ring *= 1.0f + 30.0f * breath;                /* breath keeps it going: what it loses hardly shows, and there is wind in it */
    len = gut(&g, pitch, dull, stiff * (2.0f - stiff), ring, 0.35f * fm_clampf(cutoff_oct, -3.0f, 3.0f));
    g.spot = 0.15f + 0.75f * shape;
    g.air = v->left > 0.0f ? (w->air + 0.06f * breath) * v->up * fm_sqrtf(1.0f - g.keep * g.keep + 0.02f) * 3.0f : 0.0f;
#undef breath
#undef dull
    hard = sat01(0.12f + 0.5f * shape + 0.4f * v->vel * v->vel + 0.2f * eff[P_SNAP]);
    if (v->begun == 0u) {
        v->begun = 1;
        unwind(&v->wire[0], lines[i][0]);
        unwind(&v->wire[1], lines[i][1]);
        v->wire[0].len = v->wire[1].len = len;
        v->wire[0].late = v->wire[1].late = g.late;
        strike(&v->wire[0], hard, 1.0f);
        strike(&v->wire[1], hard * 0.9f, two ? 1.0f : 0.0f);
    }
    wire(&v->wire[0], lines[i][0], &g, fm_minf(len * fm_exp2f(apart), (float)(WIRE_N - 4u)), o->a, n, hiss);
    norm = (v->spark ? 0.66f : 0.66f / (1.0f + 0.35f * w->chonk)) * (1.0f + 0.7f * g.spot * g.spot);
    if (!two) {
        for (j = 0; j < n; j++)
            o->a[j] = o->b[j] = o->a[j] * norm;
        return;
    }
    wire(&v->wire[1], lines[i][1], &g, fm_maxf(len * fm_exp2f(-apart), 2.0f), o->b, n, hiss);
    norm /= 1.0f + 0.4f * side;
    for (j = 0; j < n; j++) {                            /* one to each side, and some of each in the middle */
        a = o->a[j] * norm, b = o->b[j] * norm;
        o->a[j] = a + (1.0f - 0.75f * side) * b;
        o->b[j] = side * b + (1.0f - 0.75f * side) * a;
    }
}

/* the third kind: sines that bend each other, so there is nothing in it to fold back, and GROWL has something round to work on. SHAPE bends it from a sine to nearly a saw,
 * and then opens a mouth: one more sine, begun again each turn, that says the same vowel on every note. It is brighter while it is louder */
static inline float bent(float ph, float by, float mod)
{
    float t = ph + mod;
    return fm_sin_turns(t + 2.0f + by * fm_sin_turns(t + 2.0f + by * fm_sin_turns(t + 1.0f)));
}
static void of_throat(voice_t *v, const now_t *w, bench_t *o, uint32_t n, float pitch)
{
    const made_t *m = &v->made;
    float shape = v->spark ? sat01(w->shape + vibe.spark.shape) : w->shape, side = v->spark ? 0.0f : w->side, metal = v->spark ? fm_maxf(w->metal, vibe.spark.metal) : w->metal;
    float times = v->spark ? vibe.spark.bell : vibe.lead.bell, high = fm_clampf(0.06f / pitch - 0.4f, 0.0f, 1.0f), by, mouth, says, index, norm = 0.56f / (v->spark ? 1.0f : 1.0f + 0.35f * w->chonk), i1, i2, incm = pitch * times;
    uint32_t j;
    by = (0.03f + 0.2f * fm_minf(fm_maxf(m->stiff, 0.0f) + 2.0f * shape, 1.0f)) * high;                /* turns */
    mouth = sat01(2.2f * shape - 0.9f) * fm_minf(high * 1.5f, 1.0f);
    says = 380.0f * fm_exp2f(2.6f * shape + 1.1f * v->bite * v->vel - m->dull * (1.0f - v->bite) + 0.3f * fm_clampf(cutoff_oct, -2.0f, 2.0f)) / (pitch * FS);
    says = fm_clampf(says, 1.0f, 0.3f / pitch);          /* turns of the mouth in one of the note */
    if (v->begun == 0u)
        v->says = says, v->begun = 1;
    index = 0.6f * metal * fm_clampf(0.035f * (3.0f / times) / pitch - 0.6f, 0.0f, 1.0f);
    i1 = pitch * fm_exp2f(-w->apart * 0.5f * (1.0f / 12.0f));
    i2 = pitch * fm_exp2f(w->apart * 0.5f * (1.0f / 12.0f));
    if (side <= 0.002f)
        i1 = i2 = pitch;
    for (j = 0; j < n; j++) {
        float mod = 0.0f, ring = 1.0f, a, b, k = by * (0.45f + 0.55f * o->fast[j]);
        turn(&v->ph[0], i1);
        v->says += (says - v->says) * 0.004f;
        if (metal > 0.002f) {
            b = fm_sin_turns(turn(&v->phm, incm));
            mod = b * index * (0.12f + 0.88f * o->fast[j]);
            ring = 1.0f + 0.45f * metal * b;             /* (and some of it is a ring: sums and differences, not only sidebands) */
        }
        a = bent(v->ph[0], k, mod) * ring;
        if (mouth > 0.002f)
            a = lerp(a, 0.6f * a + 1.1f * fm_sin_turns(v->ph[0] * v->says) * (1.0f - v->ph[0]), mouth);
        if (side > 0.002f) {
            turn(&v->ph[1], i2);
            b = bent(v->ph[1], k, mod) * ring;
            if (mouth > 0.002f)
                b = lerp(b, 0.6f * b + 1.1f * fm_sin_turns(v->ph[1] * v->says) * (1.0f - v->ph[1]), mouth);
            ring = 1.0f - 0.75f * side;
            mod = 1.0f / (1.0f + 0.45f * side);
            o->a[j] = (a + ring * b) * norm * mod * 0.72f;
            o->b[j] = (b + ring * a) * norm * mod * 0.72f;
        } else
            o->a[j] = o->b[j] = a * norm;
    }
}

static now_t block_;                      /* looked up by the first core before the second starts, and left alone until both are done */

/* voices from .. to - 1, added to l and r. Two of these run at once, one a core: each writes only its own voices, its own l
 * and r, its own bench and its own noise, and what both read (eff, the filter's place, the LFO) stays as it is until both are done */
static void voices(float *l, float *r, uint32_t n, uint32_t from, uint32_t to_, uint32_t *hiss, bench_t *o)
{
#if FEEL_MOVE
    now_t w = block_;                     /* (its own copy: the other core is reading too; and some of it is each note's) */
#else
    const now_t w = block_;               /* (its own copy: the other core is reading too) */
#endif
    uint32_t i, j;
    for (i = from; i < to_; i++) {
        voice_t *v = &vo[i];
        coef_t to, by;
        float s, pl, pr, dl, dr, dv, pitch, level, up, fast_, slow_, tail, round;
        uint32_t k;
        float fade = 1.0f, fades = 0.0f;
        if (v->next.wait) {                              /* out of the way: straight down over the blocks that are left */
            fade = (float)v->next.wait * (1.0f / (float)GLIDE);
            fades = -1.0f / (float)(GLIDE * n);
        }
        if (v->left > 0.0f)
            v->left -= (float)n;
        k = v->spark ? 2u : v->left > 0.0f ? 0u : 1u;
        fast_ = 1.0f - w.fast[k];
        slow_ = 1.0f - w.slow[k];
        tail = w.tail[v->spark];
        up = v->spark ? w.up_s : w.up;
        if (i >= nvoices) {                              /* one too many just now: let go of, over a few milliseconds */
            v->fast *= 0.6f;
            v->slow *= 0.6f;
        }
        if (v->amp < SILENT && v->fast + v->slow < SILENT && !v->next.wait) {
            v->amp = v->fast = v->slow = 0.0f;
            clear(&v->l);
            clear(&v->r);
            continue;
        }
#if FEEL_MOVE
        moved(&w, &block_, i);
#endif
        level = (0.35f + 0.65f * v->vel) * w.level[v->spark] * w.ringing;
        level *= v->made.loud > 0.0f ? v->made.loud : 1.0f;
        pl = v->panl, pr = v->panr;
        dl = dr = dv = 0.0f;
        if (v->glide) {
            s = 1.0f / (float)(v->glide * n);
            dl = (v->to_l - pl) * s, dr = (v->to_r - pr) * s, dv = (level - v->loud) * s;
            level = v->loud;
        }
#if FEEL_ANY
        {
            float open = cutoff_oct + w.fuzz + w.lfo_cut + w.snap * v->bite * v->vel + (v->note - 60.0f) * 0.045f + (v->spark ? vibe.spark.open : 0.0f);
#if FEEL_MOVE
            open -= vibe.feel.room * room_for(w.base2 + cut_own + w.fuzz + (v->note - 60.0f) * 0.045f + (v->spark ? vibe.spark.open : 0.0f), v->note, &v->made, w.amt * 2.2f * at_where[0]);
#endif
#if FEEL_TOUCH > 1
            s = vibe.feel.bloom * w.late * (1.0f - v->up) * (1.0f - v->up);                           /* it opens as it arrives */
            v->shut = v->fresh ? s : v->shut + (s - v->shut) * 0.15f;                /* (a note taken over doesn't shut at once) */
            open -= v->shut;
#endif
            to = tune(cut_base * fm_exp2f(open), w.reso);
        }
#else
        to = tune(cut_base * fm_exp2f(cutoff_oct + w.fuzz + w.lfo_cut + w.snap * v->bite * v->vel + (v->note - 60.0f) * 0.045f + (v->spark ? vibe.spark.open : 0.0f)), w.reso);
#endif
#if FEEL_TOUCH > 1
        if (w.late > 0.0f)                               /* and the bite waits for it, as the loudness does */
            v->bite *= 1.0f - (1.0f - (v->spark ? w.bite_z : w.bite)) * lerp(1.0f, v->up, w.late);
        else
#endif
        v->bite *= v->spark ? w.bite_z : w.bite;
        if (v->fresh) {
            v->c = to;
            v->fresh = 0;
        }
        by = toward(&v->c, &to, 1.0f / (float)n);
        pitch = v->base / FS;
        if (w.vibrato > 0.0f)                            /* pitch: each note has its own place in the wiggle, and gets there in a quarter of a second, as a player's finger does */
            pitch *= fm_exp2f(w.vibrato * fm_minf(v->age * (4.0f / FS), 1.0f) * fm_sin_turns(lfo_ph + 0.17f * (float)i) * (1.0f / 12.0f));
        v->age += (float)n;
        {                                                /* (in hand, not in the voice: a store and a load each frame, six times over, were a tenth of everything) */
            float rise = v->up, quick = v->fast, quiet = v->slow, amp = v->amp, most = 1.0f - tail;
            for (j = 0; j < n; j++) {
                rise += (1.0f - rise) * up;
                quick -= quick * fast_ * rise;           /* nothing dies away before it is there: a slow start is as loud as a quick one */
                quiet -= quiet * slow_ * rise;
                amp += ((quick * most + quiet * tail) * rise - amp) * 0.02f;
                o->fast[j] = quick;
                o->amp[j] = amp;
            }
            v->up = rise, v->fast = quick, v->slow = quiet, v->amp = amp;
        }
        if (v->made.kind == MADE_STRING)
            of_string(v, &w, o, n, pitch, i, hiss);
        else if (v->made.kind == MADE_THROAT)
            of_throat(v, &w, o, n, pitch);
        else
            of_wave(v, &w, o, n, pitch);
        if (w.chonk > 0.002f && !v->spark)               /* the octave below, plain */
            for (j = 0; j < n; j++) {
                s = w.chonk * 0.62f / (1.0f + 0.55f * w.side) / (1.0f + 0.35f * w.chonk) * fm_sin_turns(turn(&v->phs, pitch * 0.5f));
                o->a[j] += s;
                o->b[j] += s;
            }
        round = 1.0f - fm_expf(-FM_TWO_PI * fm_clampf(5.0f * pitch, 0.012f, 0.15f));
        if (w.mix > 0.002f) {                            /* GROWL has moved since: the same places, on the new curve */
            sin_cos(w.q * v->fl.x, &v->fl.s, &v->fl.c);
            sin_cos(w.q * v->fr.x, &v->fr.s, &v->fr.c);
            for (j = 0; j < n; j++) {                    /* harder, and at its start, a note folds further: it calms down as it goes */
                s = (v->made.kind == MADE_STRING ? 1.8f : 0.95f) + 0.5f * o->fast[j] * v->vel;        /* (a string is thin between its blows) */
                o->a[j] = growls(o->a[j], &v->round_l, round, &v->fl, w.q, w.per, s, w.mix);
                o->b[j] = growls(o->b[j], &v->round_r, round, &v->fr, w.q, w.per, s, w.mix);
            }
        } else {
            for (j = 0; j < n; j++) {
                v->round_l += (o->a[j] - v->round_l) * round;
                v->round_r += (o->b[j] - v->round_r) * round;
            }
            v->fl.x = v->round_l;
            v->fr.x = v->round_r;
        }
        if (w.air > 0.0005f)
            for (j = 0; j < n; j++) {
                s = w.air * (rnd(hiss) - 0.5f) * 2.0f;
                o->a[j] += s;
                o->b[j] -= s;
            }
        {
            coef_t c = v->c;
            filt_t fl = v->l, fr = v->r;
            for (j = 0; j < n; j++) {
                step(&c, &by);
                s = o->amp[j] * level * fade;
                fade += fades;
                l[j] += filt(&fl, &c, o->a[j]) * s * pl;
                r[j] += filt(&fr, &c, o->b[j]) * s * pr;
                pl += dl, pr += dr, level += dv;
            }
            v->c = c, v->l = fl, v->r = fr;
        }
        if (v->glide) {
            v->glide--;
            v->panl = v->glide ? pl : v->to_l;
            v->panr = v->glide ? pr : v->to_r;
        }
        v->loud = level;
        if (v->next.wait && !--v->next.wait) {           /* now: from nothing, as if nobody had been there */
            v->amp = 0.0f;
            clear(&v->l);
            clear(&v->r);
            v->round_l = v->round_r = v->fl.x = v->fr.x = 0.0f;
            if (v->next.secs > 0.0f)
                v->due = 1;
            else
                v->fast = v->slow = v->left = 0.0f;
        }
        rest(&v->l);
        rest(&v->r);
        v->round_l = fm_flush(v->round_l);
        v->round_r = fm_flush(v->round_r);
    }
}

/* the second core's share, into its own buffers. It starts from nothing each time, so it can be done again by the first */
static float far_l[SND_SUB], far_r[SND_SUB];
static bench_t bench[2];
static void far_voices(uint32_t n)
{
    uint32_t j;
    for (j = 0; j < n; j++)
        far_l[j] = far_r[j] = 0.0f;
    voices(far_l, far_r, n, VOICES - FAR_VOICES, VOICES, &air_noise[1], &bench[1]);
}

static void pads(float *l, float *r, uint32_t n)         /* Mr. Pickles, asleep: a slow warm chord */
{
    float level = eff[P_PICKLES] * eff[P_PICKLES] * 0.5f, breath, cross = vibe.chord.cross, go = pad_on > 0.0f ? vibe.chord.in : vibe.chord.out;
    coef_t to, by;
    uint32_t i, j;
    pad_ph += 0.11f * (float)n / FS;
    if (pad_ph >= 1.0f)
        pad_ph -= 1.0f;
    if (pad_amp < 1e-4f && (pad_on == 0.0f || level < 1e-4f))
        return;
    pad_hit *= keeps(0.45f, (float)n);
    pad_open += (pad_hit * pad_hit - pad_open) * 0.12f;                              /* there in some 6 ms: a step would tick */
    breath = vibe.chord.breath * fm_sin_turns(pad_ph) + vibe.chord.touch * pad_open;
    to = tune(vibe.chord.cut * fm_exp2f(cutoff_oct * 0.6f + breath), vibe.chord.reso);
    if (pad_c.a1 == 0.0f)
        pad_c = to;
    by = toward(&pad_c, &to, 1.0f / (float)n);
    for (j = 0; j < n; j++) {
        float a = 0.0f, b = 0.0f;
        pad_amp += (pad_on * level - pad_amp) * go;
        for (i = 0; i < 3u; i++) {
            pad_t *p = &pad[i];
            float i1, i2;
            p->inc += (p->want - p->inc) * 0.0004f;      /* the chord slides into the next */
            i1 = p->inc * vibe.chord.under;
            i2 = p->inc * vibe.chord.over;
            turn(&p->ph[0], i1);
            turn(&p->ph[1], i2);
            a += 2.0f * p->ph[0] - 1.0f - blep(p->ph[0], i1);
            b += 2.0f * p->ph[1] - 1.0f - blep(p->ph[1], i2);
        }
        step(&pad_c, &by);
        l[j] += filt(&pad_l, &pad_c, a + cross * b) * pad_amp;
        r[j] += filt(&pad_r, &pad_c, b + cross * a) * pad_amp;
    }
    rest(&pad_l);
    rest(&pad_r);
}

/* G when he has a voice: see snd_vibe_t. The knobs are the lead's, and his: FUZZY pushes him, BOUNCY lets
 * him go sooner, SNAP bites, SQUELCH sings, WIDE leans the two saws
 * apart, TAIL lets go slower. l, r: what the effects hear of him */
static void bass_voice(float *out, float *l, float *r, uint32_t n)
{
    float level = eff[P_G] * eff[P_G] * 1.5f * 0.55f * (vibe.voice.loud > 0.0f ? vibe.voice.loud : 1.0f), body = vibe.voice.body, clean = 0.8f - 0.45f * body, apart = 1.0f + vibe.voice.twin * (0.4f + 1.2f * eff[P_WIDE]);
    float grit = eff[P_GRIT], push = 1.0f + vibe.voice.drive * (0.3f + 3.0f * grit), stay = vibe.bass.stay * fm_minf(0.45f + eff[P_LENGTH], 1.2f), send = vibe.voice.room, go = 0.0005f * fm_exp2f(1.6f - 3.2f * eff[P_TAIL]);
    float snap = (vibe.bass.pluck + 3.0f * eff[P_SNAP]) * bass_env * bass_vel, string = vibe.voice.string, len = 0.0f;
    static float gut_x[SND_SUB];
    gut_t g;
    coef_t to, by;
    uint32_t j;
    bass_mouth += ((bass_left > 0.0f ? 1.0f : 0.0f) - bass_mouth) * (bass_left > 0.0f ? 0.0035f : 0.02f);        /* opens in a fifth of a second */
    to = tune(150.0f * fm_exp2f(cutoff_oct * 0.6f + snap + vibe.bass.open - 0.7f * smooth + 1.6f * grit + vibe.voice.talk * bass_mouth * bass_mouth + 0.8f * (bass_vel - 0.7f)), 1.15f - 0.75f * eff[P_SQUELCH]);
    if (bass_c.a1 == 0.0f)
        bass_c = to;
    by = toward(&bass_c, &to, 1.0f / (float)n);
    if (string > 0.0f) {                                 /* plucked onto what is still ringing, as a finger does. A slide is a slide: the line gets longer or shorter under it */
        len = gut(&g, fm_maxf(bass_inc, 0.0004f), 0.75f - 0.4f * grit, 0.06f, bass_left > 0.0f ? 4.0f + 8.0f * eff[P_LENGTH] : 0.4f + 2.0f * eff[P_TAIL], 0.3f * fm_clampf(cutoff_oct, -3.0f, 3.0f));
        g.spot = 0.35f, g.air = 0.0f;
        if (g_wire.len == 0.0f)
            g_wire.len = len;
        if (g_pluck > 0.0f)
            g_wire.late = g.late, strike(&g_wire, 0.18f + 0.35f * g_pluck * g_pluck + 0.3f * eff[P_SNAP], 0.9f), g_pluck = 0.0f;
        wire(&g_wire, g_line, &g, len, gut_x, n, &noise);
    }
    for (j = 0; j < n; j++) {
        float x, e, inc2;
        bass_inc += (bass_want - bass_inc) * vibe.bass.slide;
        bass_env *= 0.99985f;
        bass_left -= 1.0f;
        e = bass_left > 0.0f ? bass_vel * (stay + vibe.bass.fall * bass_env) : 0.0f;
        bass_amp += (e - bass_amp) * (e > bass_amp ? 0.006f : go);
        turn(&bass_ph, bass_inc);
        inc2 = bass_inc * apart;
        turn(&bass_ph2, inc2);
        x = bass_ph + bass_ph2 - 1.0f - 0.5f * (blep(bass_ph, bass_inc) + blep(bass_ph2, inc2));
        if (string > 0.0f)
            x = lerp(x, 2.1f * gut_x[j], string);
        step(&bass_c, &by);
        x = filt(&bass_f, &bass_c, x) * push;
        g_up += (g_to - g_up) * 0.007f;
        x = x / fm_sqrtf(1.0f + x * x);
        if (string > 0.0f)                               /* a pluck is all on one side, and pushing it leaves some of that behind */
            g_lean += (x - g_lean) * 0.0006f, x -= g_lean;
        x *= body * bass_amp * level * g_up;
        out[j] = fm_sin_turns(bass_ph) * clean * bass_amp * level * g_up + x * (1.0f - send);
        l[j] += x * send;
        r[j] += x * send;
    }
    if (bass_left < -1e6f)
        bass_left = -1.0f;
    rest(&bass_f);
}

static void bass(float *out, uint32_t n)
{
    float level = eff[P_G] * eff[P_G] * 1.5f, saw = vibe.bass_saw;
    coef_t to, by;
    uint32_t j;
    to = tune(150.0f * fm_exp2f(cutoff_oct * 0.45f + (2.0f * saw + vibe.bass.pluck) * bass_env * bass_vel + saw + vibe.bass.open - 0.7f * smooth + 0.8f * rough), 1.1f);
    if (bass_c.a1 == 0.0f)
        bass_c = to;
    by = toward(&bass_c, &to, 1.0f / (float)n);
    for (j = 0; j < n; j++) {
        float x, e;
        bass_inc += (bass_want - bass_inc) * vibe.bass.slide;     /* a quick slide to its next note */
        bass_env *= 0.99985f;
        bass_left -= 1.0f;
        e = bass_left > 0.0f ? bass_vel * (vibe.bass.stay + vibe.bass.fall * bass_env) : 0.0f;
        bass_amp += (e - bass_amp) * (e > bass_amp ? 0.006f : 0.0012f);
        turn(&bass_ph, bass_inc);
        x = lerp(fm_sin_turns(bass_ph), 2.0f * bass_ph - 1.0f - blep(bass_ph, bass_inc), saw * 0.7f);
        step(&bass_c, &by);
        x = filt(&bass_f, &bass_c, x) * 1.8f;
        x = x / fm_sqrtf(1.0f + x * x);                  /* a little warmth, so small speakers hear it too */
        g_up += (g_to - g_up) * 0.007f;
        out[j] = x * bass_amp * level * 0.55f * g_up;
    }
    if (bass_left < -1e6f)
        bass_left = -1.0f;
    rest(&bass_f);
}

static void drop(float *l, float *r, float *low, uint32_t n)     /* what Mr. Pickles sounds like, coming and arriving */
{
    uint32_t j;
    float at, vol, f;
    coef_t to, by;
    if (rise_d > 0.0f || crash_amp > 1e-4f) {
        at = rise_d > 0.0f ? fm_minf(rise_t / rise_d, 1.0f) : 0.0f;
        f = rise_d > 0.0f ? 250.0f * fm_exp2f(at * 4.6f) : 900.0f + 6500.0f * crash_amp;
        to = tune(f, rise_d > 0.0f ? 0.5f : 1.4f);
        if (rise_c.a1 == 0.0f)
            rise_c = to;
        by = toward(&rise_c, &to, 1.0f / (float)n);
        vol = rise_d > 0.0f ? 0.2f * at * at : 0.0f;
        for (j = 0; j < n; j++) {
            float v;
            crash_amp *= 0.99994f;
            v = vol + (rise_d > 0.0f ? 0.0f : 0.22f * crash_amp * crash_amp);
            step(&rise_c, &by);
            l[j] += filt(&rise_l, &rise_c, rnd01() * 2.0f - 1.0f) * v;
            r[j] += filt(&rise_r, &rise_c, rnd01() * 2.0f - 1.0f) * v;
        }
        rise_t += (float)n;
    }
    if (boom_amp > 1e-4f)
        for (j = 0; j < n; j++) {
            boom_bend *= 0.9988f;
            boom_amp *= 0.99995f;
            turn(&boom_ph, boom_inc * (1.0f + 3.0f * boom_bend));
            low[j] += 0.75f * boom_amp * fm_sin_turns(boom_ph);
        }
    rest(&rise_l);
    rest(&rise_r);
}

/* echo and room run at half the rate: half the work, twice the time in the same memory, and softer highs */
#if TRIAL_PUNCH
static void wet_step_room(float in, float to_room, float decay, float dry_l, float dry_r);
static void wet_step(float l, float r, float fb, float to_room, float decay)
{
    float d, a, b, in, snag = 0.0f;
    uint32_t i, k;
#else
static void wet_step(float l, float r, float fb, float to_room, float decay)
{
    float d, a, b, sum = 0.0f, out_l = 0.0f, out_r = 0.0f, x[ROOM_LINES], in;
    uint32_t i, k, at = 0;
#endif
    low_l += (l - low_l) * 0.045f;                       /* no lows below about 150 Hz in the effects: they pile up */
    low_r += (r - low_r) * 0.045f;
    l -= low_l;
    r -= low_r;
#if TRIAL_PUNCH
    if (punch.held || punch.snag_now > 0.0005f) {        /* SNAG: what was caught goes round. Held, the echo's memory is only read, and what the echo itself was saying dies away under it */
        float s = punch_stretch() * punch.snag_now;
        if (punch.held) {
            echo_dl -= echo_dl * 0.08f;
            echo_dr -= echo_dr * 0.08f;
            wet_step_room(s, to_room, decay, echo_dl * eff[P_ECHO] * 0.85f + s, echo_dr * eff[P_ECHO] * 0.85f + s);
            return;
        }
        snag = s;                        /* let go: the echo is writing again, and the last of the stretch fades over it */
    }
#endif
    d = (float)echo_w - echo_len;
    if (d < 0.0f)
        d += (float)ECHO_N;
    k = (uint32_t)d;
    d -= (float)k;
    if (k >= ECHO_N)
        k -= ECHO_N;
    i = k + 1u < ECHO_N ? k + 1u : 0u;
    a = lerp((float)echo_l[k], (float)echo_l[i], d) * (1.0f / 16384.0f);
    b = lerp((float)echo_r[k], (float)echo_r[i], d) * (1.0f / 16384.0f);
    echo_dl += (a - echo_dl) * 0.42f;                    /* each repeat a little darker */
    echo_dr += (b - echo_dr) * 0.42f;
    in = 0.5f * (l + r);
    echo_l[echo_w] = (int16_t)(fm_clampf(in + echo_dr * fb, -1.9f, 1.9f) * 16384.0f);     /* side to side */
    echo_r[echo_w] = (int16_t)(fm_clampf(echo_dl * fb, -1.9f, 1.9f) * 16384.0f);
    if (++echo_w >= ECHO_N)
        echo_w = 0;
    a = echo_dl;
    b = echo_dr;
#if TRIAL_PUNCH
    wet_step_room(in + 0.4f * (a + b), to_room, decay, a * eff[P_ECHO] * 0.85f + snag, b * eff[P_ECHO] * 0.85f + snag);
}

/* the room, for a half-rate frame: what goes into it, and what is heard beside it */
static void wet_step_room(float in, float to_room, float decay, float dry_l, float dry_r)
{
    float sum = 0.0f, out_l = 0.0f, out_r = 0.0f, x[ROOM_LINES];
    uint32_t i, at = 0;
    in *= 0.35f;
#else
    in = (in + 0.4f * (a + b)) * 0.35f;
#endif
    for (i = 0; i < SMEAR; i++) {                        /* each hit smeared out first, or the room answers in clicks */
        float *p = &smear[at + smear_at[i]], y = *p - 0.62f * in;
        *p = fm_flush(in + 0.62f * y);
        in = y;
        if (++smear_at[i] >= SMEAR_LEN[i])
            smear_at[i] = 0;
        at += SMEAR_LEN[i];
    }
    at = 0;
    for (i = 0; i < ROOM_LINES; i++) {
        float y = room[at + room_at[i]];
        room_lp[i] += (y - room_lp[i]) * vibe.dark;
        x[i] = room_lp[i] * decay;
        sum += x[i];
        if (i & 1u)
            out_r += i & 2u ? -y : y;
        else
            out_l += i & 2u ? -y : y;
        at += ROOM_LEN[i];
    }
    sum *= 2.0f / (float)ROOM_LINES;
    at = 0;
    for (i = 0; i < ROOM_LINES; i++) {                   /* every line feeds every other */
        room[at + room_at[i]] = fm_flush(x[i] - sum + (i & 1u ? -in : in));
        if (++room_at[i] >= ROOM_LEN[i])
            room_at[i] = 0;
        at += ROOM_LEN[i];
    }
#if TRIAL_PUNCH
    wet_l = dry_l + out_l * to_room;
    wet_r = dry_r + out_r * to_room;
#else
    wet_l = a * eff[P_ECHO] * 0.85f + out_l * to_room;
    wet_r = b * eff[P_ECHO] * 0.85f + out_r * to_room;
#endif
}

static inline float knee(float x)        /* clean up to 0.7, then rounded off: never reaches 1 */
{
    float a = fm_fabsf(x), t;
    if (a <= 0.7f)
        return x;
    t = (a - 0.7f) / 0.3f;
    t = 0.7f + 0.29f * t / (1.0f + t);
    return x < 0.0f ? -t : t;
}

static inline int finite_(float x)       /* asked of the bits, so no compiler reasons it away */
{
    union { float f; uint32_t u; } v = {x};
    return (v.u & 0x7F800000u) != 0x7F800000u;
}

#if ZOOMIES_MEASURE
uint32_t snd_ticks[NMEAS];
#endif

#ifdef PLAT_HOST
static uint32_t rescued;
#endif

void snd_render(int32_t *lr, uint32_t n, float gain)
{
    static const float GAPS[6] = {0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 1.5f};      /* beats */
    static float l[SND_SUB], r[SND_SUB], low[SND_SUB], pad_x[SND_SUB], pad_y[SND_SUB];
    float grit, gpre, gpost, gmix, tone, swirl, len, fb, to_room, decay, pump, fall, m1, m2;
    uint32_t j;
    int shared = 0;
    MEASURE_FROM(clock);
    controls();
    lfo_ph += SND_PARAM[P_SPEED].lo * fm_exp2f(eff[P_SPEED] * SND_PARAM[P_SPEED].oct) * (float)n / FS;                 /* 0.05 .. 8 Hz */
    if (lfo_ph >= 1.0f)
        lfo_ph -= 1.0f;
    lfo_val = fm_sin_turns(lfo_ph);
#if FEEL_MOVE
    lfo_2 += SND_PARAM[P_SPEED].lo * fm_exp2f(eff[P_SPEED] * SND_PARAM[P_SPEED].oct) * 0.381966f * (float)n / FS;
    lfo_2 -= lfo_2 >= 1.0f ? 1.0f : 0.0f;
#endif
    for (j = 0; j < n; j++)
        l[j] = r[j] = pad_x[j] = pad_y[j] = 0.0f;
    for (j = 0; j < VOICES; j++)
        if (vo[j].due) {                 /* (here and not in voices(): tuning is one core's) */
            vo[j].due = 0;
            begin(&vo[j], vo[j].next.note, vo[j].next.vel, vo[j].next.pan, vo[j].next.spark, vo[j].next.secs, &vo[j].next.made);
        }
    look(&block_, (float)n);
#if FM1B_CPU2
    shared = plat_cpu2_run(far_voices, n);
#endif
    voices(l, r, n, 0, VOICES - FAR_VOICES, &air_noise[0], &bench[0]);
    MEASURE(clock, MEAS_NEAR);
    pads(pad_x, pad_y, n);
    g_turns();
    if (vibe.voice.body > 0.0f)
        bass_voice(low, pad_x, pad_y, n);
    else
        bass(low, n);
    MEASURE(clock, MEAS_LOW);
#if FM1B_CPU2
    if (shared && plat_cpu2_wait() != 0)
        shared = 0;                      /* it gave up (base/docs/SECOND-CORE.md): from now on this one does it all */
#endif
    if (!shared)
        far_voices(n);
    MEASURE(clock, MEAS_FAR);
    for (j = 0; j < n; j++) {
        l[j] += far_l[j];
        r[j] += far_r[j];
    }
    grit = eff[P_GRIT];
    gpre = 1.0f + 11.0f * grit * grit;
    gpost = 1.0f / fm_sqrtf(gpre);
    gmix = sat01(grit * 4.0f);
    tone = 1.0f - 0.55f * grit;                          /* driven harder, the top is rounded off as an amp's speaker would */
    grit_l.root = fm_sqrtf(1.0f + grit_l.u * grit_l.u);  /* (GRIT was off: only the inputs were kept) */
    grit_r.root = fm_sqrtf(1.0f + grit_r.u * grit_r.u);
    for (j = 0; j < n; j++) {
        if (gmix > 0.002f) {
            tone_l += (drive(l[j] * gpre, &grit_l) * gpost - tone_l) * tone;
            tone_r += (drive(r[j] * gpre, &grit_r) * gpost - tone_r) * tone;
            l[j] = lerp(l[j], tone_l, gmix);
            r[j] = lerp(r[j], tone_r, gmix);
        } else {
            tone_l = l[j];
            tone_r = r[j];
            grit_l.u = l[j] * gpre;
            grit_r.u = r[j] * gpre;
        }
    }
    for (j = 0; j < n; j++) {
        l[j] += pad_x[j];
        r[j] += pad_y[j];
    }
    if (hush_left > 0.0f)
        hush_left -= (float)n;
    for (j = 0; j < n; j++) {                            /* the silence: before the echoes, so those go on */
        hush += ((hush_left > 0.0f ? 1.0f : 0.0f) - hush) * 0.004f;
#if TRIAL_PUNCH
        {
            float g = punch_gate();
            l[j] = punch_pass(l[j], g, &punch.lo[0]);
            r[j] = punch_pass(r[j], g, &punch.lo[1]);
        }
#endif
        l[j] *= 1.0f - hush;
        r[j] *= 1.0f - hush;
        low[j] *= 1.0f - hush;
    }
    drop(l, r, low, n);
    swirl = eff[P_SWIRL];
    swirl_ph += 0.35f * (float)n / FS;
    if (swirl_ph >= 1.0f)
        swirl_ph -= 1.0f;
    len = GAPS[(uint32_t)(eff[P_GAP] * 5.999f)] / beat_hz * (FS * 0.5f);
    while (len > (float)(ECHO_N - 4u))
        len *= 0.5f;                                     /* too long for the memory at this tempo: half as long */
    fb = 0.2f + 0.48f * eff[P_ECHO];
    to_room = eff[P_ROOMY] * eff[P_ROOMY] * 0.6f;
    decay = 0.7f + 0.26f * eff[P_ROOMY];
    pump = eff[P_PUMP];
    fall = fm_expf(-beat_hz * 3.2f / FS);
    m1 = 420.0f + 240.0f * fm_sin_turns(swirl_ph);
    m2 = 420.0f + 240.0f * fm_sin_turns(swirl_ph + 0.27f);
    for (j = 0; j < n; j++) {
        float x = l[j], y = r[j], a, b, t, peak, w;
        uint32_t k;
        swirl_l[swirl_w] = x;
        swirl_r[swirl_w] = y;
        swirl_1 += (m1 - swirl_1) * 0.002f;
        swirl_2 += (m2 - swirl_2) * 0.002f;
        if (swirl > 0.003f) {
            t = (float)(swirl_w + SWIRL_N) - swirl_1;
            k = (uint32_t)t;
            t -= (float)k;
            a = lerp(swirl_l[k % SWIRL_N], swirl_l[(k + 1u) % SWIRL_N], t);
            t = (float)(swirl_w + SWIRL_N) - swirl_2;
            k = (uint32_t)t;
            t -= (float)k;
            b = lerp(swirl_r[k % SWIRL_N], swirl_r[(k + 1u) % SWIRL_N], t);
            w = swirl * 0.6f;
            x = x * (1.0f - 0.3f * swirl) + b * w;
            y = y * (1.0f - 0.3f * swirl) + a * w;
        }
        swirl_w = (swirl_w + 1u) % SWIRL_N;
        echo_len += (len - echo_len) * 0.0002f;          /* turning GAP bends like tape */
        if ((half ^= 1u)) {
            half_l = x;
            half_r = y;
            a = 0.5f * (prev_l + wet_l);
            b = 0.5f * (prev_r + wet_r);
        } else {
            prev_l = wet_l;
            prev_r = wet_r;
            wet_step(0.5f * (half_l + x), 0.5f * (half_r + y), fb, to_room, decay);
            a = prev_l;
            b = prev_r;
        }
#if TRIAL_PUNCH
        {
            float g = punch_room();
            x = punch_pass(x, g, &punch.lo[2]);
            y = punch_pass(y, g, &punch.lo[3]);
        }
#endif
        x += a;
        y += b;
        dc_l += (x - dc_l) * 0.0022f;                    /* and nothing below about 15 Hz at all */
        dc_r += (y - dc_r) * 0.0022f;
        duck *= fall;
        duck_now += (duck - duck_now) * 0.005f;          /* about 5 ms down: a dip, not a click */
        t = 1.0f - pump * 0.88f * duck_now;
        x = (x - dc_l) * t + low[j] * (1.0f - 0.7f * pump * duck_now);
        y = (y - dc_r) * t + low[j] * (1.0f - 0.7f * pump * duck_now);
        x *= trim * 0.7f;
        y *= trim * 0.7f;
        peak = fm_maxf(fm_fabsf(x), fm_fabsf(y)) * limit;
        if (peak > 0.72f)
            limit *= 0.72f / peak * 0.02f + 0.98f;       /* down in about a millisecond */
        else
            limit += (1.0f - limit) * 0.00003f;          /* back in most of a second */
        gain_now += (gain - gain_now) * 0.002f;
        x = knee(x * limit);
        y = knee(y * limit);
        if (half) {                                      /* what the screen draws: before MASTER, so quiet still shows */
            scope[scope_w % SND_SCOPE] = (int8_t)(fm_clampf(x + y, -1.0f, 1.0f) * 127.0f);
            scope_w++;
        }
        lr[2 * j] = (int32_t)(x * gain_now * FULL);
        lr[2 * j + 1] = (int32_t)(y * gain_now * FULL);
    }
    if (!finite_(dc_l + dc_r + limit + gain_now + room_lp[0] + echo_dl + echo_dr + bass_amp + bass_f.lp + bass_ph + duck_now + cut_base + trim)) {
#ifdef PLAT_HOST
        rescued++;
#endif
        snd_silence();                   /* it should never happen, and if it does it must not last: from silence, a moment later */
        for (j = 0; j < 2u * n; j++)
            lr[j] = 0;
    }
    duck = fm_flush(duck);
    echo_dl = fm_flush(echo_dl);
    echo_dr = fm_flush(echo_dr);
    dc_l = fm_flush(dc_l);
    dc_r = fm_flush(dc_r);
    low_l = fm_flush(low_l);
    low_r = fm_flush(low_r);
    tone_l = fm_flush(tone_l);
    tone_r = fm_flush(tone_r);
    MEASURE(clock, MEAS_WET);
}

/* ---------------------------------------------------------- for the screen --- */
float snd_wave(float turn_, float shape)
{
    float t = turn_ - fm_floorf(turn_), top = 0.5f - 0.42f * shape;
    if (vibe.pancake.kind == MADE_STRING)                /* a string, pulled up where it is about to be let go */
        return t < top ? 2.0f * t / top - 1.0f : 1.0f - 2.0f * (t - top) / (1.0f - top);
    if (vibe.pancake.kind == MADE_THROAT)
        return lerp(bent(t, 0.03f + 0.2f * fm_minf(vibe.pancake.stiff + 2.0f * shape, 1.0f), 0.0f), fm_sin_turns(t * (1.0f + 6.0f * shape)) * (1.0f - t), 0.8f * sat01(2.2f * shape - 0.9f));
    return wave(t, 0.012f, shape);
}

float snd_curl(float x, float growl, float grit)
{
    float g = 1.0f + 11.0f * grit * grit, u;
    x = lerp(x * 0.62f, 0.7f * fm_sin_turns(x * 0.62f * (0.25f + 2.1f * growl * growl)), 0.62f * sat01(growl * 3.0f));
    u = x * g;
    return lerp(x, u / fm_sqrtf(1.0f + u * u) / fm_sqrtf(g), sat01(grit * 4.0f));
}

#ifdef PLAT_HOST
float snd_limiting(void) { return limit; }
void snd_probe(snd_probe_t *to)
{
    uint32_t i;
    to->limit = limit;
    to->rescued = rescued;
    for (i = 0; i < SND_VOICES; i++)
        to->voice[i] = vo[i].next.wait || vo[i].due ? (snd_gate_t){vo[i].next.note, vo[i].amp, vo[i].next.secs, 0.0f} : (snd_gate_t){vo[i].note, vo[i].amp, vo[i].left / FS, vo[i].up};
    to->bass = (snd_gate_t){69.0f + 12.0f * fm_log2f(fm_maxf(bass_inc, 1e-6f) * FS / 440.0f), bass_amp, bass_left / FS, bass_env};
    to->chord = (snd_gate_t){0.0f, pad_amp, pad_on, 0.0f};
}
#endif

void snd_scope(int8_t *out)
{
    uint32_t i, w = scope_w;
    for (i = 0; i < SND_SCOPE; i++)
        out[i] = scope[(w + i) % SND_SCOPE];
}
