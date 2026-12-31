/* SPDX-License-Identifier: GPL-3.0-only */
/* How WIGGLE and TOUCH answer a hand: docs/movement-and-touch/README.md. The owner chose 2 and 2 by ear, on 31 December 2026: every ordinary build and every release has
 * them. With both at 0 not a line of this is in it, and the sound is 1.8.2-beta1's, to the last bit (tests/feel_test.py): for comparing.
 *
 *   FEEL_MOVE   1  WHERE glides from one thing to the next. A wiggle of the brightness finds room below when there is none above. The first half of AMOUNT is heard on the pitch
 *               2  that, and: each note has a place of its own in the wiggle, and the wiggle goes the way the place does
 *   FEEL_TOUCH  1  LENGTH reaches what a place holds on to. BOUNCY and DREAMY have something to do all the way round
 *               2  that, and: SOFT opens the tone as the note arrives, SNAP waits for it, and bows a string where it used to fade in what was left of a pluck
 *
 * No knob does anything it didn't say it does, nothing is saved that wasn't, and with AMOUNT at nothing nothing is moved. A build with other numbers is made by
 * tools/feel/build.py, says so when a computer asks, and is never a release. */
#pragma once
#ifndef FEEL_MOVE
#define FEEL_MOVE 2
#endif
#ifndef FEEL_TOUCH
#define FEEL_TOUCH 2
#endif

#if FEEL_MOVE || FEEL_TOUCH
#define FEEL_ANY 1
/* what a place says about it: app/vibes.h, FEEL(..). The first is FEEL_MOVE's, the next three FEEL_MOVE 2's, the others FEEL_TOUCH's */
typedef struct {
    float room;                          /* how much of the room it lacks above a wiggle finds below: 1, or 0 in the one place that is not to be touched */
    float apart;                         /* turns from one note's place in the wiggle to the next one's */
    float drift;                         /* 0 the same way each time .. 1 it wanders: a second, slower sway in it, that never meets the first */
    float lean;                          /* above 0 it opens quickly and closes slowly, up to 1; below, the other way */
    float length, soft;                  /* where the place has LENGTH and SOFT itself. There, all is as it was */
    float bloom;                         /* octaves the filter is shut at the start of a note with SOFT all the way up */
} feel_t;
#else
#define FEEL_ANY 0
#endif
