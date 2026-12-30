/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "../music/music.h"

/* What the room knows of the music: only what was played, read from the snapshot the screen was given. Ages are in ticks (96 a beat), 9999: not lately.
 * At most 32 steps are looked through, once a strip */
typedef struct { uint32_t g, g_for, zed, chord; int32_t g_semi; } lately_t;
static lately_t heard(const music_t *m)
{
    lately_t h = {9999u, 1u, 9999u, 9999u, 0};
    uint32_t step = m->now / MUS_TICKS, in = m->now % MUS_TICKS, at, back;
    if (!m->playing)
        return h;
    h.chord = m->now - m->chord_t < 9999u ? m->now - m->chord_t : 9999u;
    at = m->engine == ENGINE_BAND ? (step - m->from) % MUS_STEPS : step % MUS_STEPS;
    for (back = 0; back <= at && (h.g == 9999u || h.zed == 9999u); back++) {
        uint32_t s = at - back, late = (step - back) & 1u ? m->swing * 9u / 100u : 0u, age = back * MUS_TICKS + in - late;
        if (back == 0u && in <= late)
            continue;                    /* (swung: it hasn't come yet) */
        if (h.g == 9999u && music_awake(m, WHO_G) && m->charge != CHARGE_BUILD) {
            if (m->engine == ENGINE_BAND && m->page.bass[s].len) {
                h.g = age;
                h.g_for = m->page.bass[s].len * MUS_TICKS;
                h.g_semi = m->page.bass[s].semi;
            } else if (m->engine != ENGINE_BAND && s % 8u == 0u) {       /* (a loop's bass is not written down anywhere: near enough) */
                h.g = age;
                h.g_for = 4u * MUS_TICKS;
            }
        }
        if (h.zed == 9999u && music_awake(m, WHO_ZED) && m->spark[s].rank != 255u && music_plays(m, &m->spark[s]))
            h.zed = age;
    }
    return h;
}
