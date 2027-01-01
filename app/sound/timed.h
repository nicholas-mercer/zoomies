/* SPDX-License-Identifier: GPL-3.0-only */
/* PAWS ON in time with the music: FX on its page. A part of sound.c, after leans(). What it promises, and what it can't do: docs/contracts/performance.md
 *
 * Two gestures, each in the place of one of the four, on the same keys:
 *   PULSE  for WOBBLE   the filter opens on the beat and closes between beats. Not the place's own LFO, which goes on as it was
 *   SWELL  for SHINE    the filter opens a little at once, and further until a bar line, under a growing wash of echo and room. On the bar line the wash is gone and it stays open
 *
 * All of it is worked out once in SND_SUB frames, in the audio interrupt, from where the music is (snd_where: ticks, not a clock on the wall). The main loop only says how far a hand
 * is down (snd_lean), as it always did. No memory but the few numbers below, no new effect: it moves the same settings as leans(), and never past where those four could put them. */
#define T_BEAT (4u * 24u)                /* ticks: music.h, MUS_TICKS and a bar of 16 steps. play.h checks that */
#define T_BAR (4u * T_BEAT)
#define T_LEAST T_BEAT                   /* a bar line nearer than a beat is not aimed at, but the one after: so a swell lasts one beat to five */
enum { T_UP, T_ON, T_DEAD };             /* the key is up; it is held; it is held and counts for nothing until it has been let go of */

typedef struct { uint32_t tick; float part; int playing; } where_t;
static struct {
    volatile uint32_t mask;              /* the main loop's: which are in time, bits of LEAN_*. 0: none, and nothing here touches the sound */
    where_t now, last;
    int known;                           /* last is one */
    uint8_t is[NLEANS];
    float level[NLEANS];                 /* how far each is by now, 0..1 */
    float wash;                          /* SWELL's echo and room */
    uint32_t to; float len;              /* SWELL: the tick it arrives on; how many ticks it takes, from the press */
    uint32_t per; float sway;            /* PULSE: ticks from one opening to the next; where it is between them, -1..1 */
    int there;                           /* SWELL has arrived */
    int adrift;                          /* the beat it was in time with is gone: PULSE goes home from where it was, and follows no other */
} timed;

void snd_timed(uint32_t mask) { timed.mask = mask & SND_TIMED; }
void snd_where(uint32_t tick, float part, int playing) { timed.now = (where_t){tick, part, playing}; }
static int timed_is(uint32_t i) { return timed.mask >> i & 1u; }
static float timed_level(uint32_t i) { return timed.level[i]; }
static void timed_reset(void)            /* silence: whatever is held then has to go down again */
{
    uint32_t i;
    for (i = 0; i < NLEANS; i++)
        timed.is[i] = T_DEAD, timed.level[i] = 0.0f;
    timed.wash = timed.sway = 0.0f;
    timed.known = timed.there = timed.adrift = 0;
}

static float timed_go(float at, float to, float in, float out)
{
    at += (to - at) * (to > at ? in : out);
    return to <= 0.0f && at < 0.0005f ? 0.0f : at;
}

static void timed_leans(void)            /* after leans(), which leaves these alone */
{
    static const uint8_t MINE[2] = {LEAN_WOBBLE, LEAN_SHINE};
    const where_t *w = &timed.now;
    float was = cutoff_oct, to[2] = {0.0f, 0.0f}, wash = 0.0f, open;
    int cut;
    uint32_t i;
    if (!timed.mask && timed.level[LEAN_WOBBLE] <= 0.0f && timed.level[LEAN_SHINE] <= 0.0f && timed.wash <= 0.0f) {       /* (switched off with some of it still there: it goes home first) */
        timed.is[LEAN_WOBBLE] = timed.is[LEAN_SHINE] = T_UP;
        timed.known = 0;
        return;
    }
    /* where the music is has to go on from where it was. Stopped, started over from the top, or moved: that beat isn't the one that was meant, so it is let go of */
    cut = !w->playing;
    if (timed.known) {
        float by = (float)(int32_t)(w->tick - timed.last.tick) + w->part - timed.last.part;
        cut |= by < -1.0f || by > 4.0f;  /* (Continue may take back a part of a tick; the fastest there is, 220 catching up fourfold, is one) */
    }
    timed.adrift |= cut;
    timed.last = *w;
    timed.known = 1;
    for (i = 0; i < 2u; i++) {
        uint32_t k = MINE[i];
        float deep = timed_is(k) ? lean_want[k] : 0.0f;
        if (deep <= 0.0f) {
            timed.is[k] = T_UP;
        } else if (cut) {
            timed.is[k] = T_DEAD;
        } else if (timed.is[k] == T_UP) {                /* a press: it begins now, from wherever the last one had got to */
            timed.is[k] = T_ON;
            if (k == LEAN_SHINE) {
                uint32_t left = T_BAR - w->tick % T_BAR;
                left += left < T_LEAST ? T_BAR : 0u;
                timed.to = w->tick + left;
                timed.len = (float)left - w->part;
                timed.there = 0;
            } else {
                timed.adrift = 0;
                timed.per = beat_hz < 1.49f ? T_BEAT / 2u : T_BEAT;              /* whichever is nearer to WOBBLE's two a second. As it is at the press: it doesn't change its mind */
            }
        }
        to[i] = timed.is[k] == T_ON ? deep : 0.0f;
    }
    if (to[1] > 0.0f) {
        float left = (float)(int32_t)(timed.to - w->tick) - w->part, x = 1.0f - left / timed.len;
        timed.there |= left <= 0.0f;
        x = timed.there ? 1.0f : sat01(x);
        wash = timed.there ? 0.0f : to[1] * x;
        to[1] *= 0.2f + 0.4f * x * (1.0f + x);
    }
    timed.level[LEAN_WOBBLE] = timed_go(timed.level[LEAN_WOBBLE], to[0], 0.006f, 0.003f);        /* (in and out as WOBBLE and SHINE have it) */
    timed.level[LEAN_SHINE] = timed_go(timed.level[LEAN_SHINE], to[1], 0.0072f, 0.0022f);
    timed.wash = timed_go(timed.wash, wash, 0.0072f, timed.there && to[1] > 0.0f ? 0.012f : 0.0022f);       /* the bar line: gone in 60 ms. Let go of: as slowly as the rest */
    if (timed.level[LEAN_WOBBLE] <= 0.0f && timed.level[LEAN_SHINE] <= 0.0f && timed.wash <= 0.0f)
        return;
    eff[P_SQUELCH] = further(eff[P_SQUELCH], 0.5f, 0.6f * timed.level[LEAN_SHINE]);
    eff[P_ECHO] = further(eff[P_ECHO], 0.72f, 0.8f * timed.wash);
    eff[P_ROOMY] = further(eff[P_ROOMY], 0.8f, 0.8f * timed.wash);
    open = was + 2.0f * timed.level[LEAN_SHINE];
    if (timed.level[LEAN_WOBBLE] > 0.0f) {               /* (7 ms behind, so that a beat that moves while it is still on its way back is no click) */
        if (!timed.adrift)
            timed.sway += (fm_cosf(2.0f * FM_PI * ((float)(w->tick % timed.per) + w->part) / (float)timed.per) - timed.sway) * 0.1f;
        open += 1.6f * timed.level[LEAN_WOBBLE] * timed.sway;
    }
    cutoff_oct = fm_minf(open, fm_maxf(was, LEAN_TOP));
}
