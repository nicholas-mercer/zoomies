/* SPDX-License-Identifier: GPL-3.0-only */
#include "sound.h"
#include "plat.h"
#include "fastmath.h"

#define FS 44100.0f
#define VOICES 6u
#define ECHO_N 22050u                    /* a second a side, at half the rate */
#define SWIRL_N 1024u
#define ROOM_LINES 8u
#define FULL 8300000.0f                  /* just under 24-bit full scale */

static const uint16_t ROOM_LEN[ROOM_LINES] = {619, 751, 887, 1021, 1187, 1361, 1543, 1777};   /* half rate */
#define ROOM_TOTAL (619 + 751 + 887 + 1021 + 1187 + 1361 + 1543 + 1777)

typedef struct {
    float ph1, ph2, phm, inc1, inc2, incm;
    float fast, slow, up, amp;           /* two decays, the attack's rise, the level */
    float ic1, ic2, g, k, a1, a2, a3;    /* the filter */
    float vel, base, note, panl, panr;
} voice_t;

static voice_t vo[VOICES];
static volatile float want[NPARAM];      /* as the knobs say */
static float now_[NPARAM], eff[NPARAM];  /* gliding there; and with the macros on top */
static volatile snd_vibe_t vibe = {1200.0f, 1.0f, 0.3f};
static volatile float beat_hz = 2.0f;
static float cutoff_oct, cut_base, trim;
static float bass_ph, bass_inc, bass_want, bass_amp, bass_on, bass_lp;
static float lfo_ph, lfo_val, swirl_ph, duck, duck_now, limit, gain_now;
static uint32_t noise = 0x1234567u, half, swirl_w, echo_w;
static float dc_l, dc_r, low_l, low_r;                    /* what the low cuts take away */
static float half_l, half_r, prev_l, prev_r, wet_l, wet_r, echo_len, echo_dl, echo_dr;
static PLAT_POOL int16_t echo_l[ECHO_N], echo_r[ECHO_N];
static PLAT_POOL float swirl_l[SWIRL_N], swirl_r[SWIRL_N];
static PLAT_POOL float room[ROOM_TOTAL];
static uint32_t room_at[ROOM_LINES];
static float room_lp[ROOM_LINES];

static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float sat01(float x) { return fm_clampf(x, 0.0f, 1.0f); }

void snd_init(void)
{
    uint32_t i;
    for (i = 0; i < NPARAM; i++)
        now_[i] = want[i] = 0.5f;
    snd_silence();
    limit = 1.0f;
}

void snd_vibe(const snd_vibe_t *v)
{
    vibe.cutoff = v->cutoff;
    vibe.trim = v->trim;
    vibe.bass_saw = v->bass_saw;
}

void snd_set(uint32_t p, float v)
{
    if (p < NPARAM)
        want[p] = sat01(v);
}

void snd_tempo(uint32_t bpm10) { beat_hz = (float)bpm10 / 600.0f; }

void snd_silence(void)
{
    uint32_t i;
    for (i = 0; i < VOICES; i++) {
        vo[i].fast = vo[i].slow = vo[i].amp = vo[i].up = 0.0f;
        vo[i].ic1 = vo[i].ic2 = 0.0f;
    }
    for (i = 0; i < ECHO_N; i++)
        echo_l[i] = echo_r[i] = 0;
    for (i = 0; i < SWIRL_N; i++)
        swirl_l[i] = swirl_r[i] = 0.0f;
    for (i = 0; i < ROOM_TOTAL; i++)
        room[i] = 0.0f;
    for (i = 0; i < ROOM_LINES; i++)
        room_lp[i] = 0.0f;
    bass_on = bass_amp = 0.0f;
    dc_l = dc_r = low_l = low_r = 0.0f;
    wet_l = wet_r = prev_l = prev_r = echo_dl = echo_dr = 0.0f;
}

static float hz(float note) { return 440.0f * fm_exp2f((note - 69.0f) * (1.0f / 12.0f)); }

void snd_note(uint32_t note, float vel, float pan)
{
    uint32_t i, best = 0;
    voice_t *v;
    float low = 1e9f, p;
    for (i = 0; i < VOICES; i++) {
        float e = vo[i].amp + vo[i].fast + vo[i].slow;
        if (e < low) {
            low = e;
            best = i;
        }
    }
    v = &vo[best];
    v->note = (float)note;
    v->base = hz((float)note);
    v->vel = vel;
    v->fast = v->slow = 1.0f;
    v->up = 0.0f;                        /* the level glides from where it was: a note taken over does not click */
    p = 0.2f + 0.6f * sat01(pan);
    v->panl = fm_cosf(p * 0.5f * FM_PI);
    v->panr = fm_sinf(p * 0.5f * FM_PI);
}

void snd_bass(uint32_t note)
{
    bass_want = hz((float)note) / FS;
    if (bass_inc == 0.0f)
        bass_inc = bass_want;
    bass_on = 1.0f;
}

void snd_bass_off(void) { bass_on = 0.0f; }
void snd_beat(void) { duck = 1.0f; }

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
    cutoff_oct = b * 3.0f;
    eff[P_METAL] += 0.3f * fm_maxf(b, 0.0f);
    eff[P_GROWL] += 0.65f * f;
    eff[P_GRIT] += 0.55f * f;
    eff[P_AIR] += 0.25f * f;
    eff[P_LENGTH] -= 0.5f * o;
    eff[P_TAIL] -= 0.45f * o;
    eff[P_SNAP] += 0.5f * o;
    eff[P_SOFT] += 0.45f * fm_maxf(d, 0.0f);
    eff[P_TAIL] += 0.35f * d;
    eff[P_SWIRL] += 0.6f * d;
    eff[P_ECHO] += 0.4f * d;
    eff[P_ROOMY] += 0.6f * d;
    for (i = P_SHAPE; i < NPARAM; i++)
        eff[i] = sat01(eff[i]);
    cut_base += (vibe.cutoff - cut_base) * 0.02f;
    trim += (vibe.trim - trim) * 0.02f;
}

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
    sq = (ph < 0.5f ? 1.0f : -1.0f) + blep(ph, inc) - blep(ph2, inc);
    return lerp(saw * 0.7f, sq * 0.6f, s - 2.0f);
}

static void voices(float *l, float *r, uint32_t n)
{
    float shape = eff[P_SHAPE], metal, growl = eff[P_GROWL], air = eff[P_AIR] * eff[P_AIR] * 0.7f;
    float up, fast, slow, tail, reso, wide, lfo_cut = 0.0f, lfo_pitch = 0.0f, amt = eff[P_AMOUNT], drive, make;
    uint32_t i, j, where = (uint32_t)(eff[P_WHERE] * 3.999f);
    metal = eff[P_METAL] * eff[P_METAL] * 0.9f;
    if (where == 0u)
        lfo_cut = lfo_val * amt * 2.5f;
    else if (where == 1u)
        lfo_pitch = lfo_val * amt * amt * 1.0f;
    else if (where == 2u)
        growl = sat01(growl + lfo_val * amt * 0.6f);
    else
        shape = sat01(shape + lfo_val * amt * 0.5f);
    up = 1.0f - fm_expf(-1.0f / (FS * 0.0015f * fm_exp2f(eff[P_SOFT] * 8.5f)));      /* 1.5 ms .. 0.5 s */
    fast = fm_expf(-1.0f / (FS * 0.035f * fm_exp2f(eff[P_LENGTH] * 5.0f)));          /* 35 ms .. 1.1 s */
    slow = fm_expf(-1.0f / (FS * 0.15f * fm_exp2f(eff[P_TAIL] * 4.3f)));             /* 0.15 .. 3 s */
    tail = 0.08f + 0.5f * eff[P_TAIL];
    reso = 1.9f - 1.72f * eff[P_SQUELCH];
    wide = eff[P_WIDE] * eff[P_WIDE] * 0.35f;                                        /* semitones apart */
    drive = 1.0f + 5.0f * growl;
    make = 1.0f - 0.35f * growl;
    for (i = 0; i < VOICES; i++) {
        voice_t *v = &vo[i];
        float cut, env, pitch, level = 0.3f + 0.7f * v->vel;
        if (v->amp < 1e-5f && v->fast + v->slow < 1e-4f) {
            v->amp = v->ic1 = v->ic2 = 0.0f;
            continue;
        }
        env = v->fast * v->vel;
        cut = cut_base * fm_exp2f(cutoff_oct + lfo_cut + eff[P_SNAP] * eff[P_SNAP] * 5.0f * env + (v->note - 60.0f) * 0.04f);
        cut = fm_clampf(cut, 60.0f, 15000.0f);
        v->g = fm_tanf(FM_PI * cut / FS);
        v->k = reso;
        v->a1 = 1.0f / (1.0f + v->g * (v->g + v->k));
        v->a2 = v->g * v->a1;
        v->a3 = v->g * v->a2;
        pitch = v->base / FS;
        v->inc1 = pitch * fm_exp2f((lfo_pitch - wide) * (1.0f / 12.0f));
        v->inc2 = pitch * fm_exp2f((lfo_pitch + wide) * (1.0f / 12.0f));
        v->incm = pitch * 3.5f;                                                      /* not in tune: a bell's */
        for (j = 0; j < n; j++) {
            float x, y, v1, v2, v3, p1, bend;
            v->fast *= fast;
            v->slow *= slow;
            v->up += (1.0f - v->up) * up;
            x = (v->fast * (1.0f - tail) + v->slow * tail) * v->up;
            v->amp += (x - v->amp) * 0.02f;
            bend = metal * v->fast;
            v->phm += v->incm;
            if (v->phm >= 1.0f)
                v->phm -= fm_floorf(v->phm);
            v->ph1 += v->inc1;
            if (v->ph1 >= 1.0f)
                v->ph1 -= 1.0f;
            v->ph2 += v->inc2;
            if (v->ph2 >= 1.0f)
                v->ph2 -= 1.0f;
            p1 = v->ph1;
            if (bend > 0.001f) {
                p1 += bend * fm_sin_turns(v->phm);
                p1 -= fm_floorf(p1);
            }
            x = 0.5f * (wave(p1, v->inc1, shape) + wave(v->ph2, v->inc2, shape));
            if (growl > 0.003f) {                        /* fold it over itself, blended in so 0 is clean */
                y = fm_sin_turns(x * drive * 0.25f);
                x = lerp(x, y, fm_minf(growl * 4.0f, 1.0f)) * make;
            }
            if (air > 0.0005f) {
                noise = noise * 1664525u + 1013904223u;
                x += air * (float)(int32_t)noise * (1.0f / 2147483648.0f);
            }
            v3 = x - v->ic2;                             /* a two-pole filter that stays put when swept */
            v1 = v->a1 * v->ic1 + v->a2 * v3;
            v2 = v->ic2 + v->a2 * v->ic1 + v->a3 * v3;
            v->ic1 = 2.0f * v1 - v->ic1;
            v->ic2 = 2.0f * v2 - v->ic2;
            y = v2 * v->amp * level;
            l[j] += y * v->panl;
            r[j] += y * v->panr;
        }
        v->ic1 = fm_flush(v->ic1);
        v->ic2 = fm_flush(v->ic2);
    }
}

static void bass(float *l, float *r, uint32_t n)
{
    float under = eff[P_UNDER], saw = vibe.bass_saw, lp;
    uint32_t j;
    lp = 1.0f - fm_expf(-FM_TWO_PI * fm_clampf(180.0f * fm_exp2f(cutoff_oct * 0.7f + eff[P_GROWL] * 1.5f), 90.0f, 3000.0f) / FS);
    for (j = 0; j < n; j++) {
        float x;
        bass_inc += (bass_want - bass_inc) * 0.0006f;    /* it slides to its next note */
        bass_amp += (bass_on - bass_amp) * 0.0006f;
        bass_ph += bass_inc;
        if (bass_ph >= 1.0f)
            bass_ph -= 1.0f;
        x = lerp(fm_sin_turns(bass_ph), 2.0f * bass_ph - 1.0f - blep(bass_ph, bass_inc), saw);
        bass_lp += (x - bass_lp) * lp;
        x = bass_lp * bass_amp * under * 0.75f;
        l[j] += x;
        r[j] += x;
    }
}

/* echo and room run at half the rate: half the work, twice the time in the same memory, and softer highs */
static void wet_step(float l, float r, float fb, float to_room, float decay)
{
    float d, a, b, sum = 0.0f, out_l = 0.0f, out_r = 0.0f, x[ROOM_LINES], in;
    uint32_t i, k, at = 0;
    low_l += (l - low_l) * 0.03f;                        /* no lows below about 100 Hz in the effects: they pile up */
    low_r += (r - low_r) * 0.03f;
    l -= low_l;
    r -= low_r;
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
    echo_dl += (a - echo_dl) * 0.45f;                    /* each repeat a little darker */
    echo_dr += (b - echo_dr) * 0.45f;
    in = 0.5f * (l + r);
    echo_l[echo_w] = (int16_t)(fm_clampf(in + echo_dr * fb, -1.9f, 1.9f) * 16384.0f);     /* side to side */
    echo_r[echo_w] = (int16_t)(fm_clampf(echo_dl * fb, -1.9f, 1.9f) * 16384.0f);
    if (++echo_w >= ECHO_N)
        echo_w = 0;
    a = echo_dl;
    b = echo_dr;
    in = (in + 0.4f * (a + b)) * 0.35f;
    for (i = 0; i < ROOM_LINES; i++) {
        float y = room[at + room_at[i]];
        room_lp[i] += (y - room_lp[i]) * 0.55f;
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
    wet_l = a * eff[P_ECHO] * 0.9f + out_l * to_room;
    wet_r = b * eff[P_ECHO] * 0.9f + out_r * to_room;
}

void snd_render(int32_t *lr, uint32_t n, float gain)
{
    static const float GAPS[6] = {0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 1.5f};      /* beats */
    static float l[SND_SUB], r[SND_SUB];
    float grit, gpre, gpost, swirl, len, fb, to_room, decay, pump, fall;
    uint32_t j;
    controls();
    lfo_ph += 0.05f * fm_exp2f(eff[P_SPEED] * 7.3f) * (float)n / FS;                 /* 0.05 .. 8 Hz */
    if (lfo_ph >= 1.0f)
        lfo_ph -= 1.0f;
    lfo_val = fm_sin_turns(lfo_ph);
    for (j = 0; j < n; j++)
        l[j] = r[j] = 0.0f;
    voices(l, r, n);
    grit = eff[P_GRIT];
    gpre = 1.0f + 9.0f * grit * grit;
    gpost = 1.0f / fm_sqrtf(fm_sqrtf(gpre) * gpre);
    bass(l, r, n);
    swirl = eff[P_SWIRL];
    swirl_ph += 0.35f * (float)n / FS;
    if (swirl_ph >= 1.0f)
        swirl_ph -= 1.0f;
    len = GAPS[(uint32_t)(eff[P_GAP] * 5.999f)] / beat_hz * (FS * 0.5f);
    while (len > (float)(ECHO_N - 4u))
        len *= 0.5f;                                     /* too long for the memory at this tempo: half as long */
    fb = 0.25f + 0.45f * eff[P_ECHO];
    to_room = eff[P_ROOMY] * eff[P_ROOMY] * 0.55f;
    decay = 0.72f + 0.24f * eff[P_ROOMY];
    pump = eff[P_PUMP];
    fall = fm_expf(-beat_hz * 3.2f / FS);
    {
        float m1 = 420.0f + 260.0f * fm_sin_turns(swirl_ph), m2 = 420.0f + 260.0f * fm_sin_turns(swirl_ph + 0.27f);
        static float s1 = 420.0f, s2 = 420.0f;
        for (j = 0; j < n; j++) {
            float x = l[j], y = r[j], a, b, t, peak, w;
            uint32_t k;
            if (grit > 0.003f) {
                x = lerp(x, fm_tanhf(x * gpre) * gpost * 1.5f, fm_minf(grit * 5.0f, 1.0f));
                y = lerp(y, fm_tanhf(y * gpre) * gpost * 1.5f, fm_minf(grit * 5.0f, 1.0f));
            }
            swirl_l[swirl_w] = x;
            swirl_r[swirl_w] = y;
            s1 += (m1 - s1) * 0.002f;
            s2 += (m2 - s2) * 0.002f;
            if (swirl > 0.003f) {
                t = (float)(swirl_w + SWIRL_N) - s1;
                k = (uint32_t)t;
                t -= (float)k;
                a = lerp(swirl_l[k % SWIRL_N], swirl_l[(k + 1u) % SWIRL_N], t);
                t = (float)(swirl_w + SWIRL_N) - s2;
                k = (uint32_t)t;
                t -= (float)k;
                b = lerp(swirl_r[k % SWIRL_N], swirl_r[(k + 1u) % SWIRL_N], t);
                w = swirl * 0.6f;
                x = x * (1.0f - 0.3f * swirl) + b * w;
                y = y * (1.0f - 0.3f * swirl) + a * w;
            }
            swirl_w = (swirl_w + 1u) % SWIRL_N;
            echo_len += (len - echo_len) * 0.0002f;      /* turning GAP bends like tape */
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
            x += a;
            y += b;
            dc_l += (x - dc_l) * 0.0022f;                /* and nothing below about 15 Hz at all */
            dc_r += (y - dc_r) * 0.0022f;
            x -= dc_l;
            y -= dc_r;
            duck *= fall;
            duck_now += (duck - duck_now) * 0.008f;      /* about 3 ms down: a dip, not a click */
            t = 1.0f - pump * 0.92f * duck_now;
            t *= trim * 0.62f;
            x *= t;
            y *= t;
            peak = fm_maxf(fm_fabsf(x), fm_fabsf(y)) * limit;
            if (peak > 0.82f)
                limit *= 0.82f / peak * 0.02f + 0.98f;   /* down in about a millisecond */
            else
                limit += (1.0f - limit) * 0.00003f;      /* back in most of a second */
            gain_now += (gain - gain_now) * 0.002f;
            x = fm_tanhf(x * limit * 1.05f) * 0.97f;     /* whatever gets past the limiter is rounded off */
            y = fm_tanhf(y * limit * 1.05f) * 0.97f;
            lr[2 * j] = (int32_t)(x * gain_now * FULL);
            lr[2 * j + 1] = (int32_t)(y * gain_now * FULL);
        }
    }
    duck = fm_flush(duck);
    bass_lp = fm_flush(bass_lp);
    dc_l = fm_flush(dc_l);
    dc_r = fm_flush(dc_r);
    low_l = fm_flush(low_l);
    low_r = fm_flush(low_r);
    echo_dl = fm_flush(echo_dl);
    echo_dr = fm_flush(echo_dr);
}
