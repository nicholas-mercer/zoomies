/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "../music/music.h"

/* What the room knows of the music: only what was played, read from the snapshot the screen was given. Ages are in ticks (96 a beat), 9999: not lately */
typedef struct { uint32_t g, g_for, zed, chord; int32_t g_semi; } lately_t;
static uint32_t ago(uint32_t now, uint32_t then) { return now - then < 9999u ? now - then : 9999u; }
static lately_t heard(const music_t *m)
{
    lately_t h = {9999u, 1u, 9999u, 9999u, 0};
    if (!m->playing)
        return h;
    h.chord = ago(m->now, m->chord_t);
    h.zed = music_awake(m, WHO_ZED) ? ago(m->now, m->zed_t) : 9999u;
    h.g = music_awake(m, WHO_G) ? ago(m->now, m->g_t) : 9999u;
    h.g_for = m->g_for ? m->g_for : 1u;
    h.g_semi = m->g_semi;
    return h;
}
