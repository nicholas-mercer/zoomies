/* SPDX-License-Identifier: GPL-3.0-only */
/* Borrow my groove (TRIAL_GROOVE, app/trial.h: an experiment, 0 in the ordinary build, and at 0 not a line of it). A part of music.c, after the room and the ending. What it
 * promises, and what nobody has heard yet: docs/borrow-my-groove/CONTRACT.md.
 *
 *   asked for    with a way: 1, whoever has the low pattern takes your rhythm (G; under the sofa, what Pancake says back); 2, whoever has the tune does
 *   listening    a white key sounds, once, and is written down as a step of the last two bars. Which key it was is not: a rhythm needs no notes. It does not bounce, hang,
 *                go into a caught tune, or reach what Pancake answers and learns: while this listens, those have nothing to go by
 *   your turn    is over on a bar line, if your last tap was GRV_REST steps or more before it (the last sixteenth is left free) and there are GRV_LEAST taps or more in the two bars before it. Nothing is timed:
 *                thinking before the first tap, or between two, costs nothing but the taps that are by then more than two bars old
 *   the answer   begins on that bar line. That one pet plays its own notes, over the chord as it is, on the steps you tapped, for GRV_BARS bars; then it has its own
 *                pattern back. A tap meanwhile and it stops there: it is your turn again, and what you tapped before is still yours to add to for two bars
 *
 * Like the room, it is over the music and never in it: it writes no step, length, head or bed, so leaving it, a stop, another tune or a Start from outside leaves nothing
 * behind, and there is nothing to undo. All of it is whole numbers, and every loop is as long as a pattern. */

#if !TRIAL_PERFORM
#error "TRIAL_GROOVE goes over the room and the ending: TRIAL_PERFORM 1"
#endif

static const groove_t GROOVE_NONE;
static void groove_clear(music_t *m) { m->groove = GROOVE_NONE; }

void music_groove(music_t *m, uint32_t way)
{
    if (!way || way > GRV_TUNE || !m->playing || m->perf.end == END_RINGS) {     /* leave; or asked of a band that naps, or is on its last notes: no bar line is coming */
        groove_clear(m);
        return;
    }
    if (m->groove.state == GRV_OFF)
        m->groove.state = GRV_LISTEN;
#if TRIAL_GROOVE < 2
    way = GRV_TUNE;                      /* (the one way there is) */
#endif
    m->groove.way = (uint8_t)way;        /* (the other way while it answers: the same rhythm, from the next step, by the other one) */
}

static int groove_tap(music_t *m, uint32_t step)         /* 1: it was the rhythm's, and is nobody else's */
{
    groove_t *g = &m->groove;
    if (g->state == GRV_OFF)
        return 0;
    g->taps |= BIT(step % 32u);          /* (two keys on one step, or a handful at once, are one tap) */
    g->last = step;
    g->heard++;
    g->state = GRV_LISTEN;               /* (over the answer: it stops, now) */
    return 1;
}

static uint32_t groove_count(uint32_t x)
{
    uint32_t n = 0;
    for (; x; x &= x - 1u)
        n++;
    return n;
}

static void groove_take(music_t *m, uint32_t before, uint32_t bar, uint32_t at)  /* the two bars that have just ended, as 16 bits each, become what is answered */
{
    groove_t *g = &m->groove;
    uint32_t on, len, i, k, strong = 0, first = 1;
    if (!bar)
        on = before, len = 16;
    else if (!(before & 0x3FFFu) && groove_count(bar | (before & 0xC000u)) >= GRV_LEAST)     /* (only the last two steps of the bar before: those lead in, and are where
                                          * they would be next time round. Unless folding them in leaves too few: then it is two bars, as it was tapped) */
        on = bar | (before & 0xC000u), len = 16;
    else
        on = before | bar << 16, len = 32;
    if (groove_count(on) < GRV_LEAST)
        return;
    for (i = 0; i < len; i++)            /* what is leaned on: where it begins, and what is on a beat. A key's loudness is not asked: most keys have none */
        if (on >> i & 1u) {
            strong |= first || i % 4u == 0u ? BIT(i) : 0u;
            first = 0;
        }
    for (k = 0; k < len; k += 16u)       /* a wall of taps: every other step of a run, and what is leaned on */
        if (groove_count(on >> k & 0xFFFFu) > GRV_MOST)
            for (i = k + 1u; i < k + 16u; i++)
                if ((on >> i & 1u) && (on >> (i - 1u) & 1u) && !(strong >> i & 1u))
                    on &= ~BIT(i);
    g->on = on;
    g->strong = strong;
    g->len = (uint8_t)len;
    g->from = at;
    g->n = (uint8_t)groove_count(on);
    g->round++;
    g->state = GRV_ANSWER;
}

static void groove_bar(music_t *m)       /* a bar line is being thought of */
{
    groove_t *g = &m->groove;
    uint32_t at = m->step, half = at / 16u % 2u, before, bar;
    if (g->state == GRV_OFF)
        return;
    if (g->state == GRV_ANSWER && at - g->from >= GRV_BARS * 16u)
        g->state = GRV_LISTEN;           /* given back */
    before = g->taps >> (16u * half) & 0xFFFFu;          /* the bar that ended a bar ago; and the one that ends here */
    bar = g->taps >> (16u * (half ^ 1u)) & 0xFFFFu;
    if (g->state == GRV_LISTEN && g->last != at && at - g->last >= GRV_REST && at - g->last <= 32u)
        groove_take(m, before, bar, at);
    g->taps &= ~(0xFFFFu << (16u * half)) | (g->last == at ? BIT(at % 32u) : 0u);        /* and the older of the two is forgotten: its steps are the coming bar's */
}

static int groove_has(const music_t *m, uint32_t pat)    /* that pattern is answering now. Whoever you sent to bed, or the room has waiting, answers nothing */
{
    const groove_t *g = &m->groove;
    uint32_t who = music_does(&m->ph, pat);
    return g->state == GRV_ANSWER && pat == (g->way == GRV_TUNE ? (uint32_t)PAT_TUNE : (uint32_t)PAT_BASS) && !(m->bed >> who & 1u) && !(perform_rest(m) >> who & 1u);
}

static uint32_t groove_at(const music_t *m, uint32_t *strong, uint32_t *gap)     /* is this step one of yours? And how long until the next */
{
    const groove_t *g = &m->groove;
    uint32_t i = (m->step - g->from) % g->len, k;
    if (!(g->on >> i & 1u))
        return 0;
    for (k = 1; k < g->len && k < 16u && !(g->on >> (i + k) % g->len & 1u); k++)
        ;
    *strong = g->strong >> i & 1u;
    *gap = k;
    return 1;
}

static void groove_played(music_t *m)    /* a note of the answer has sounded: this time round is not one that can be caught as it was heard, whatever comes of the answer */
{
    if (m->log)
        m->log->pass[m->log->at].whole = 0;
}

static uint32_t groove_len(uint32_t ticks) { return ticks == YARN_LEN ? ticks + 1u : ticks; }    /* (a ball's length is how a ball is told from a note) */

#if TRIAL_GROOVE > 1
/* Way 1, in the audition only. The low pattern's own notes on your steps: the root where you lean, what it has on that step of its own pattern elsewhere. The notes are played as the pet's,
 * on its channel, but nobody is asked whether it is resting for the song: it has come in to answer */
static void groove_low(music_t *m)
{
    const world_t *w = world(m->made);
    cell_t c = m->cur[FIRST[PAT_BASS] + m->at[PAT_BASS]];
    uint32_t strong, gap, acc, len;
    if (!groove_at(m, &strong, &gap))
        return;
    groove_played(m);
    acc = strong ? 3u : 2u;
    if (m->led) {
        later(m, when(m, PAT_BASS), EV_NOTE, NWHO, fit(m->mood, m->chord, (int32_t)cell_val(c), acc), 0, loud(m, acc), pan_of(m->at[PAT_BASS] + 8u), YARN_LEN - 2u);
        return;
    }
    len = (uint32_t)within((int32_t)(gap * MUS_TICKS * w->hold[PAT_BASS] / 100u), 10, 16 * (int32_t)MUS_TICKS);
    later(m, when(m, PAT_BASS), EV_BASS, NWHO,
          scale(m->mood, (STANDS[m->mood][m->chord] > 3u ? (int32_t)STANDS[m->mood][m->chord] - 7 : (int32_t)STANDS[m->mood][m->chord]) + LOW[strong ? LOW_ROOT : cell_val(c) % 7u]),
          0, loud(m, acc) + (m->flat ? 0u : 4u), len / MUS_TICKS + 1u, len);
}

#else
static void groove_low(music_t *m) { (void)m; }
#endif

/* The tune on your steps (the audition's way 2): the note it is on by now, or the last one it had, over the chord as it is. So the notes still go where the tune goes, and only when is yours */
static void groove_tune(music_t *m, uint32_t *used)
{
    const world_t *w = world(m->made);
    uint32_t s = m->at[PAT_TUNE], n = m->len[PAT_TUNE], k, strong, gap, acc, len, t = when(m, PAT_TUNE);
    cell_t c = m->cur[s];
    int32_t deg;
    if (!groove_at(m, &strong, &gap))
        return;
    groove_played(m);
    for (k = 0; k < n && !cell_on(c); k++)
        c = m->cur[(s + n - 1u - k) % n];
    acc = strong ? 3u : 2u;
    deg = fit(m->mood, m->chord, (int32_t)cell_val(c), acc);
    len = (uint32_t)within((int32_t)(gap * MUS_TICKS * w->hold[PAT_TUNE] / 100u), 10, 16 * (int32_t)MUS_TICKS);
    if (m->led)
        later(m, t, EV_BASS, NWHO, (int32_t)semi_of(m->mood, deg), 0, loud(m, acc), len / MUS_TICKS + 1u, len);
    else
        later(m, t, EV_NOTE, NWHO, deg, 0, loud(m, acc), pan_of(s), groove_len(len));
    m->hit_t[s] = t;
    *used |= m->led ? 0u : BIT(deg);
}
