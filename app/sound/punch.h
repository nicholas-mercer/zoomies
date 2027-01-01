/* SPDX-License-Identifier: GPL-3.0-only */
/* Two more for a hand on PAWS ON, in time (TRIAL_PUNCH, app/trial.h; in the ordinary build since 1.10.0-beta1, and at 0 not a line of it). A part of sound.c, after timed.h. What each promises, and what nobody has
 * heard yet: docs/character-and-performance/PUNCH.md. In time's other two keep their keys; these have BLOOM's and PUMP's there, and FX brings those back as it always did.
 *
 *   CHOP  for BLOOM  the tune, the sparkles and the chords are cut to pieces on the music's own grid, and the echoes and the room ring on through the gaps. G's low end is
 *                    never cut. Keys 1 to 4: eighths, not all the way; eighths; sixteenths; thirty-seconds
 *   SNAG  for PUMP   what was just played is caught and goes round while the key is down: the last beat, half, quarter or eighth of one, by the key. G plays on under it.
 *                    Let go, and the band is back within a few milliseconds
 *
 * Both leave alone what is under about 150 Hz: G's low end, and the low notes of the others (punch_pass).
 * Neither moves a setting: no knob, and nothing of controls(), is read or written here, so there is no state of the sound to go back to, only a gain to let go of.
 * SNAG has no memory of its own. It goes round in the echo's (echo_l, a second of the band above 150 Hz, one channel, half the rate, 16 bits: wet_step), which is the audio
 * interrupt's and nobody else's. While it is held nothing is written there; what is read is the stretch that ends where the key went down. Let go, the echo goes on writing from
 * that very place, so what it held comes round once more as the place's own echo, as loud as ECHO has it, and fades as an echo does. That tail is meant. */
#define P_XF 48u                         /* half-rate frames the end of the stretch is faded into what came before it: 2 ms, so going round is no click */
static struct {
    where_t last;
    int known;
    uint8_t is[2];                       /* T_*: CHOP, SNAG */
    float chop, deep;                    /* CHOP: how far it is in, 0..1, gliding; how deep the cut */
    uint32_t per;                        /* .. ticks from one piece to the next */
    float gate, gate_now;                /* .. what the band above is multiplied by: this block's, and gliding there a sample at a time */
    float lo[4];                         /* what is under about 150 Hz in the band above, and never cut: left and right, where CHOP cuts and where SNAG does */
    uint8_t held, key;                   /* SNAG: nothing is written to the echo; which of the four keys has it */
    uint32_t end, len, next, at;         /* .. where the stretch ends (echo_w then), how long it is and is to be from the next time round, and where in it we are: half-rate frames */
    float snag, snag_now;                /* .. how much of what is heard above is the stretch: asked for, and gliding there */
} punch;

static void punch_reset(void)
{
    punch.is[0] = punch.is[1] = T_DEAD;
    punch.chop = punch.snag = punch.snag_now = 0.0f;
    punch.gate = punch.gate_now = 1.0f;
    punch.held = 0;
    punch.known = 0;
    punch.lo[0] = punch.lo[1] = punch.lo[2] = punch.lo[3] = 0.0f;
}

static uint32_t punch_key(float v) { return v > 0.9f ? 3u : v > 0.72f ? 2u : v > 0.53f ? 1u : 0u; }     /* (app.c's lean(): 0.4375, 0.625, 0.8125, 1) */

static void punch_leans(void)            /* once in SND_SUB frames, after timed_leans() */
{
    static const uint8_t MINE[2] = {LEAN_BLOOM, LEAN_PUMP};
    static const uint8_t PER[4] = {T_BEAT / 2u, T_BEAT / 2u, T_BEAT / 4u, T_BEAT / 8u};
    static const float DEEP[4] = {0.65f, 1.0f, 1.0f, 1.0f};
    const where_t *w = &timed.now;
    float deep[2];
    int cut = !w->playing;
    uint32_t i;
    if (punch.known) {                   /* (as timed.h has it: stopped, started over or moved is not the beat that was meant) */
        float by = (float)(int32_t)(w->tick - punch.last.tick) + w->part - punch.last.part;
        cut |= by < -1.0f || by > 4.0f;
    }
    punch.last = *w;
    punch.known = 1;
    for (i = 0; i < 2u; i++) {
        deep[i] = timed_is(MINE[i]) ? lean_want[MINE[i]] : 0.0f;
        if (deep[i] <= 0.0f)
            punch.is[i] = T_UP;
        else if (cut)
            punch.is[i] = T_DEAD;
        else if (punch.is[i] == T_UP)
            punch.is[i] = T_ON + 2u;     /* a press: below */
    }
    /* CHOP */
    if (punch.is[0] >= T_ON + 2u)
        punch.is[0] = T_ON;
    if (punch.is[0] == T_ON) {
        uint32_t k = punch_key(deep[0]);
        punch.per = PER[k];
        punch.deep = DEEP[k];
    }
    punch.chop = timed_go(punch.chop, punch.is[0] == T_ON ? 1.0f : 0.0f, 0.3f, 0.15f);          /* all the way in within 10 ms, and out within 40 */
    punch.gate = 1.0f;
    if (punch.chop > 0.0f && !cut) {
        float ph = ((float)(w->tick % punch.per) + w->part) / (float)punch.per;
        punch.gate = 1.0f - punch.chop * punch.deep * (ph < 0.5f ? 0.0f : 1.0f);
    }
    /* SNAG */
    if (punch.is[1] >= T_ON + 2u || (punch.is[1] == T_ON && punch.held)) {
        uint32_t key = punch_key(deep[1]), len = (uint32_t)(FS * 0.5f / fm_maxf(beat_hz, 0.5f)) >> key;      /* (the tempo as it is at the press, and at another key: what goes round never bends) */
        while (len + P_XF + 2u > ECHO_N)
            len >>= 1;                   /* too long for the memory at this tempo: half as long, as the echo does it */
        len = len < 4u * P_XF ? 4u * P_XF : len;
        if (punch.is[1] != T_ON) {
            punch.is[1] = T_ON;
            punch.held = 1;
            punch.end = echo_w;
            punch.len = punch.next = len;
            punch.at = 0;
            punch.key = (uint8_t)key;
        } else if (key != punch.key) {
            punch.next = len;            /* another key of the four: from the next time round */
            punch.key = (uint8_t)key;
        }
    }
    if (punch.is[1] != T_ON)
        punch.held = 0;
    punch.snag = punch.held ? 1.0f : 0.0f;
    timed.level[LEAN_BLOOM] = punch.chop;
    timed.level[LEAN_PUMP] = punch.snag_now < 0.0005f ? 0.0f : punch.snag_now;
}

/* A sample of one side of the band above, let through by g of 0..1: all of what is under about 150 Hz, whatever g is. Pancake's and Zed's low notes are in that band too, and a
 * cut that took them would thin the whole band out. At 1 the sample is not touched: not a bit of it, which is what lets a trial be held against the ordinary build */
static inline float punch_pass(float x, float g, float *lo)
{
    *lo = fm_flush(*lo + (x - *lo) * 0.0211f);
    return g >= 1.0f ? x : *lo + (x - *lo) * g;
}
static inline float punch_gate(void)     /* CHOP's, before the echoes: 2 ms from open to shut */
{
    punch.gate_now += (punch.gate - punch.gate_now) * 0.012f;
    if (punch.gate >= 1.0f && punch.gate_now > 0.9999f)
        punch.gate_now = 1.0f;
    return punch.gate_now;
}
static inline float punch_room(void)     /* SNAG's, after them: the band above makes way for what was caught, and comes back, in 6 ms */
{
    punch.snag_now += (punch.snag - punch.snag_now) * 0.004f;
    if (punch.snag <= 0.0f && punch.snag_now < 0.0001f)
        punch.snag_now = 0.0f;
    return 1.0f - punch.snag_now;
}

static inline float punch_stretch(void)  /* a half-rate frame of what was caught */
{
    uint32_t from = punch.end + 2u * ECHO_N - punch.len, p = punch.at;
    float s = (float)echo_l[(from + p) % ECHO_N];
    if (p + P_XF >= punch.len) {
        float t = (float)(p + P_XF - punch.len) * (1.0f / (float)P_XF);
        s += ((float)echo_l[(from + p - punch.len) % ECHO_N] - s) * t;
    }
    if (++punch.at >= punch.len) {
        punch.at = 0;
        punch.len = punch.next;
    }
    return s * (1.0f / 16384.0f);
}
