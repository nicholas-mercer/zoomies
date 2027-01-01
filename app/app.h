/* SPDX-License-Identifier: GPL-3.0-only */
/* Zoomies: the app's half of the contract with fm1-base (base/include/plat.h). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "ZOOMIES"
#define APP_SPLASH_RGB RGB(255, 158, 94)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

/* what is kept in flash, and where. OBJ_PANEL is the platform's own calibration */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BOXES, OBJ_PETS, OBJ_NOBJ };         /* (numbered for good: add at the end) */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDA000u, 0xD8000u}
/* The sliced erase (FM1B_ERASE_SLICED) would keep the sound on through a save, but nobody has yet run it on an FM-1
 * (base/bsp/docs/EXPERIMENTAL.md), so saves are kept rare while it plays instead: app.c, touched() */

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt */
void app_panic(void);
void app_ui_init(void);
void app_frame(void);                    /* about 60 times a second */
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_FILES                        /* creations to and from a computer (fm1.toml companion = true) */
#ifndef APP_BUILD_TAGS
#define APP_BUILD_TAGS ""                /* a build that is not the ordinary one says which it is here (tools/measuring_build.py, tools/trial, tools/feel) */
#endif
#include "trial.h"
#if TRIAL_GROOVE == 1
#define APP_SAYS_GROOVE "groove=1;"      /* PAWS ON has its fourth face, YOUR GROOVE, and the tune answers (docs/contracts/performance.md) */
#elif TRIAL_GROOVE
#define APP_SAYS_GROOVE "groove=2;"      /* .. the audition's build: the low pattern's way as well, by controller 22 */
#else
#define APP_SAYS_GROOVE ""
#endif
/* what it says of itself when asked. sound=1: file 0 takes a sound note too (save/creation.h, docs/contracts/sound-only.md) */
#define APP_COMPANION_EXTRAS "sound=1;" APP_SAYS_GROOVE APP_BUILD_TAGS
int app_file_busy(void);
int app_file(uint32_t i, plat_file_info_t *f);
int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n);
int app_file_begin(uint32_t i, uint32_t size);
int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n);
int app_file_commit(uint32_t i, uint32_t size, uint32_t crc);
int app_file_delete(uint32_t i);

#define APP_PARAMS                       /* how hard it is working, for a computer to ask (load.h). Nothing here can be set */
int app_param(uint32_t i, plat_param_t *p);
const char *app_param_group(uint32_t g);
int32_t app_param_get(uint32_t i);
int32_t app_param_set(uint32_t i, int32_t v);

#ifdef PLAT_WEB
#define APP_WEB                          /* web.c: the website asks it what is in a file. Never in the FM-1's build */
#endif

#define APP_HOST_EXPECT                  /* the simulator's checks, listed in app_expect */
int app_expect(const char *what, int *got);
