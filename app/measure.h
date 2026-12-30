/* SPDX-License-Identifier: GPL-3.0-only */
/* Where the time goes, in a measuring build only (tools/measuring_build.py, docs/implementation/FM1-MEASURING.md). In every other build
 * all of this is nothing: not a byte and not a cycle. Written in the audio interrupt, read by the main loop. */
#pragma once
#define ZOOMIES_MEASURE 0
enum { MEAS_NEAR, MEAS_LOW, MEAS_FAR, MEAS_WET, MEAS_MUSIC, MEAS_ALL, NMEAS };   /* this core's voices; pads and bass; waiting for the
                                                                                * other core's, or doing them; the rest of the sound; music and MIDI; all */
#if ZOOMIES_MEASURE
extern uint32_t snd_ticks[NMEAS];        /* this block's so far, plat_ticks24's */
#define MEASURE_FROM(t) uint32_t t = plat_ticks24()
#define MEASURE(t, which) do { uint32_t t2_ = plat_ticks24(); snd_ticks[which] += t2_ - (t); (t) = t2_; } while (0)
#else
#define MEASURE_FROM(t) do { } while (0)
#define MEASURE(t, which) do { } while (0)
#endif
