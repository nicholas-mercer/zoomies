/* SPDX-License-Identifier: GPL-3.0-only */
/* Experiments that wait for ears: docs/character-and-performance/README.md. With both numbers at 0, as here, not a line of either is in it: that is every ordinary build and
 * every release, and its sound is 1.9.0-beta1's to the last bit (tests/trial_test.py). A build with other numbers is made by tools/trial/build.py, says so when a computer
 * asks, and is never a release.
 *
 *   TRIAL_WORLDS  bits: 1 BIG ROOM, 2 3 AM, 4 UNDER THE SOFA have the candidate sound of app/trial/worlds.h in place of their own
 *   TRIAL_PUNCH   1: PAWS ON, in time (FX), has CHOP and SNAG where BLOOM and PUMP are: app/sound/punch.h */
#pragma once
#ifndef TRIAL_WORLDS
#define TRIAL_WORLDS 0
#endif
#ifndef TRIAL_PUNCH
#define TRIAL_PUNCH 0
#endif
