/* SPDX-License-Identifier: GPL-3.0-only */
/* The room and the ending (TRIAL_PERFORM, app/trial.h: an experiment, and at 0 not a line of it). A part of music.c, before its bar. What each promises, and what nobody has
 * heard yet: docs/contracts/performance.md.
 *
 *   the room    some of the band wait, and less of the rest is let through, for as long as the player says. Asked back, everybody is there again on a bar line, and the way to
 *               that bar line is the build: more is let through, step by step, as much as the place has it
 *   the ending  on a bar line the band plays home once, as the place has it, and holds it. Then it is stopped, as PLAY stops it
 *
 * Neither writes a step, a length, a head, a bed or a part of the song: the phrase goes on underneath exactly as it would have, but for one thing, that the song's own drop
 * never begins while either is on, or in the two bars after the room. So coming back is to the band as it is by then, whatever was turned, called, thrown, caught or loaded meanwhile, and there is nothing to put
 * back. All of it is whole numbers, and every loop is as long as a table. */

/* what a place does with them. These rows were set by reasoning, not by ear: they are where listening starts */
static const struct {
    uint8_t order[3];                    /* the patterns that wait, first to last. Never the tune: it is what the room is for */
    uint8_t up, land;                    /* the build: how much livelier than it was it gets on the way back; and how much livelier it lands, wearing off over a few bars */
    uint8_t hold, vel;                   /* the ending: steps the last notes are held; how hard they are played */
    uint8_t glint;                       /* .. steps after them Zed has one more. 255: she has none */
} PERF[] = {
    {{PAT_BASS, PAT_SPARK, PAT_CHORD}, 14, 20, 8, 112, 0},       /* BIG ROOM: the floor goes first, the chords stay longest; it comes back hard */
    {{PAT_SPARK, PAT_CHORD, PAT_BASS}, 0, 0, 24, 88, 255},       /* BLACK FUR: it only ever gets emptier, and comes back as it was */
    {{PAT_CHORD, PAT_SPARK, PAT_BASS}, 10, 14, 2, 118, 255},     /* RUST CLAWS: the machines keep grinding; it ends cut off */
    {{PAT_SPARK, PAT_BASS, PAT_CHORD}, 4, 6, 16, 92, 4},         /* SUNBEAM */
    {{PAT_SPARK, PAT_CHORD, PAT_BASS}, 4, 6, 16, 90, 6},         /* 3 AM */
    {{PAT_CHORD, PAT_BASS, PAT_SPARK}, 10, 12, 4, 108, 2},       /* TOY BOX */
    {{PAT_BASS, PAT_SPARK, PAT_CHORD}, 0, 0, 32, 80, 8},         /* RAINY WINDOW: the chords are the window; no build at all, and a long last chord */
    {{PAT_CHORD, PAT_SPARK, PAT_BASS}, 16, 22, 2, 120, 255},     /* LASER POINTER */
    {{PAT_SPARK, PAT_BASS, PAT_CHORD}, 6, 8, 16, 100, 2},        /* UNDER THE SOFA: the tune is G's and stays; what Pancake says back goes before the chords do */
};
_Static_assert(sizeof PERF / sizeof PERF[0] == NWORLDS, "perform.h: a row a world");
static const uint8_t ROOM_PULL[5] = {0, 4, 10, 16, 16};   /* how much less is let through, by how deep. The deepest also lets through only what holds each pattern together */
#define ROOM_BARE 10                     /* .. which is this much, at most */
#define PERF_LEAST 4u                    /* steps: a bar line nearer than a beat is not aimed at, but the one after (as SWELL has it: sound/timed.h) */

int32_t music_perform_wrong(void)
{
    uint32_t i, k;
    for (i = 0; i < NWORLDS; i++) {
        uint32_t seen = 0;
        for (k = 0; k < 3u; k++)
            seen |= BIT(PERF[i].order[k]);
        if (seen != (BIT(PAT_SPARK) | BIT(PAT_BASS) | BIT(PAT_CHORD)) || PERF[i].up > 24u || PERF[i].land > 32u || !PERF[i].hold || PERF[i].hold > 32u || PERF[i].vel < 40u || PERF[i].vel > 127u
            || (PERF[i].glint != 255u && PERF[i].glint >= PERF[i].hold))
            return (int32_t)i;
    }
    return -1;
}

static const perform_t PERFORM_NONE;
static int perform_busy(const music_t *m) { return m->perf.room != ROOM_OFF || m->perf.end != END_NO; }
/* .. and for two bars after everybody is back, the song's own drop does not begin either: the return is heard first, and is not taken for the drop's hush */
static int perform_holds(const music_t *m) { return perform_busy(m) || (m->perf.landed && m->step + 1u - m->perf.landed < 32u); }

static void perform_quiet(music_t *m)    /* nothing that was still to sound, and time is where the music is */
{
    uint32_t i;
    for (i = 0; i < MUS_WAITS; i++)
        m->wait[i].live = 0;
    m->now = m->step * MUS_TICKS;
}

static void perform_clear(music_t *m)
{
    if (m->perf.end == END_RINGS)
        perform_quiet(m);
    m->perf = PERFORM_NONE;
}

void music_halt(music_t *m)
{
    perform_clear(m);
    groove_clear(m);
}

static uint32_t perform_rest(const music_t *m)   /* who waits for the room now. Nobody, if that would leave nobody playing: an empty room is not a quiet one */
{
    uint32_t k, rest = m->perf.room != ROOM_OFF ? m->perf.rest : 0u;
    for (k = 0; k < NWHO; k++)
        if (music_awake(m, k) && !(rest >> k & 1u))
            return rest;
    return 0;
}

int music_plays(const music_t *m, uint32_t who) { return music_awake(m, who) && !(perform_rest(m) >> who & 1u); }

static uint32_t perform_line(const music_t *m)   /* the bar line to aim at */
{
    uint32_t to = (m->step / 16u + 1u) * 16u;
    return to - m->step < PERF_LEAST ? to + 16u : to;
}

void music_room(music_t *m, uint32_t depth)
{
    perform_t *p = &m->perf;
    uint32_t k, n, was = p->room != ROOM_OFF ? p->rest : 0u;
    if (!m->playing || p->end == END_RINGS)
        return;
    if (!depth) {
        if (p->room != ROOM_ON)
            return;
        p->room = ROOM_BACK;
        p->back_from = m->step;
        p->back = perform_line(m);
        return;
    }
    if (p->room == ROOM_OFF) {
        p->from = m->step;
        p->spare = 0;
    }
    p->room = ROOM_ON;
    p->depth = (uint8_t)(depth > 4u ? 4u : depth);
    p->rest = 0;
    /* that many of those who are playing now, in the place's order. Whoever is in bed or resting for the song is nobody's to send away, and doesn't count */
    for (k = 0, n = p->depth < 3u ? p->depth : 3u; k < 3u && n; k++) {
        uint32_t who = music_does(&m->ph, PERF[m->made % NWORLDS].order[k]);
        if (music_awake(m, who) && !(p->spare >> who & 1u))
            p->rest |= (uint8_t)BIT(who), n--;
    }
    n = perform_rest(m) & ~was;          /* and whoever has just been asked to wait lets go of what they hold */
    if (n >> WHO_PICKLES & 1u) {
        emit(m, EV_LIFT, 0, 0, 0, 0);
        m->pad = 0;
    }
    if ((n >> WHO_G & 1u) && !m->led)
        emit(m, EV_LOW_OFF, 0, 0, 0, 0);
}

void music_end(music_t *m, uint32_t on)
{
    perform_t *p = &m->perf;
    if (!on) {
        if (p->end == END_ARMED)
            p->end = END_NO;
        return;
    }
    if (!m->playing || p->end != END_NO)
        return;
    p->end = END_ARMED;
    p->end_step = perform_line(m);
}

static int32_t perform_stir(const music_t *m, int32_t z)         /* how much is let through: ZOOMIES, the song and the drop as they are, and the room over them */
{
    const perform_t *p = &m->perf;
    int32_t in = z - ROOM_PULL[p->depth % 5u], x;
    if (p->room == ROOM_OFF)
        return z;
    if (p->depth >= 4u && in > ROOM_BARE)
        in = ROOM_BARE;
    in = in < 0 ? 0 : in;
    if (p->room == ROOM_ON)
        return in;
    x = (int32_t)(m->step - p->back_from) * 256 / (int32_t)(p->back - p->back_from);    /* on the way back: from how it is in the room to a little more than it was */
    x = within(x, 0, 256);
    return in + (z + PERF[m->made % NWORLDS].up - in) * x / 256;
}

static void perform_through(music_t *m) /* a drop has come through: that is everybody back, whoever asked for it */
{
    m->perf.room = ROOM_OFF;
    m->perf.rest = 0;
}

static int32_t perform_home(const music_t *m)    /* home, where the tune is: the degree */
{
    uint32_t i, n = m->len[PAT_TUNE];
    int32_t v = world(m->made)->low + 2;
    for (i = 0; i < n; i++)
        if (cell_on(m->cur[i]) && cell_acc(m->cur[i]) == 3u) {
            v = (int32_t)cell_val(m->cur[i]);
            break;
        }
    return within((v + 2) / 5 * 5, 0, 15);
}

/* The last bar line. Everybody who is playing plays home, once, and holds it: what each of them would play on a one over the home chord, which is their own vocabulary and
 * nobody else's. Whoever waits for the room, rests for the song or is in bed stays out of it, so a quiet band ends quietly. What was thought of for the bar before still
 * sounds; nothing is thought of after this */
static void perform_ends(music_t *m)
{
    const world_t *w = world(m->made);
    uint32_t t = m->step * MUS_TICKS, i, hold = PERF[m->made % NWORLDS].hold * MUS_TICKS, v = PERF[m->made % NWORLDS].vel, glint = PERF[m->made % NWORLDS].glint;
    int32_t home = perform_home(m);
    if (m->charge == CHARGE_BUILD)       /* his build was on its way here: then this is where he lands, and the hush he brought is over */
        later(m, t, EV_SLAM, NWHO, 0, 0, 0, 0, 0);
    m->charge = CHARGE_NO;
    m->surge = 0;
    m->chord = 0;
    m->chord_t = t;
    for (i = 0; i < MUS_WAITS; i++)      /* (nothing from before cuts the last chord short) */
        if (m->wait[i].live && m->wait[i].kind == EV_LIFT)
            m->wait[i].live = 0;
    if (m->led) {
        if (music_plays(m, WHO_G))
            later(m, t, EV_BASS, NWHO, (int32_t)semi_of(m->mood, home), 0, v, hold / MUS_TICKS + 1u, hold);
        if (music_plays(m, WHO_PANCAKE))
            later(m, t + 2u * MUS_TICKS, EV_NOTE, NWHO, 10, 0, v * 3u / 4u, 64, MUS_TICKS * 5u / 4u);
    } else {
        if (music_plays(m, WHO_PANCAKE))
            later(m, t, EV_NOTE, NWHO, home, 0, v, 64, hold);
        if (music_plays(m, WHO_G))
            later(m, t, EV_BASS, NWHO, 0, 0, v, hold / MUS_TICKS + 1u, hold);
    }
    if (music_plays(m, WHO_ZED) && glint != 255u)
        later(m, t + glint * MUS_TICKS, EV_SPARK, NWHO, home + 10 > 15 ? 15 : home + 10, 0, v * 7u / 10u, 64, 2u * MUS_TICKS);
    if (music_plays(m, WHO_PICKLES)) {
        int32_t lo = within(w->mid - 6 + 24, 12, 36);
        for (i = 0; i < 3u; i++) {
            int32_t note = scale(m->mood, (int32_t)STANDS[m->mood][0] + 2 * (int32_t)i) + 24;
            while (note >= lo + 12)
                note -= 12;
            while (note < lo)
                note += 12;
            later(m, t, EV_CHORD, NWHO, note - 24, 0, v * 3u / 4u, i, 0);
        }
        later(m, t + hold, EV_LIFT, NWHO, 0, 0, 0, 0, 0);
    }
    m->perf.room = ROOM_OFF;
    m->perf.rest = 0;
    m->perf.end = END_RINGS;
    m->perf.until = t + hold + MUS_TICKS;        /* (a step more: every note has been let go, inside and over MIDI, before it is stopped) */
}

static void perform_over(music_t *m)     /* the last notes have been let go. Stopped, on that bar line: PLAY goes on from its one */
{
    perform_clear(m);
    groove_clear(m);
    m->playing = 0;
    m->perf.ended = 1;
}

static int perform_bar(music_t *m)       /* a bar line is being thought of. 1: it is the last one */
{
    perform_t *p = &m->perf;
    if (p->end == END_ARMED && (int32_t)(m->step - p->end_step) >= 0) {
        perform_ends(m);
        return 1;
    }
    if (p->room == ROOM_BACK && (int32_t)(m->step - p->back) >= 0) {
        uint32_t land = PERF[m->made % NWORLDS].land;
        if (m->step - p->from >= 16u && m->surge < land)      /* (a room of less than a bar was a flick of the hand, and earns no landing) */
            m->surge = (uint8_t)land;
        p->room = ROOM_OFF;
        p->landed = m->step + 1u;        /* (+ 1: 0 is never) */
        p->rest = 0;                     /* (Mr. Pickles, if he waited, strikes his chord on this one: think()) */
    }
    return 0;
}
