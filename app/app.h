/* SPDX-License-Identifier: GPL-3.0-only */
/* Zoomies: the app's half of the contract with fm1-base (base/include/plat.h). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "ZOOMIES"
#define APP_SPLASH_RGB RGB(255, 158, 94)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

/* what is kept in flash, and where. OBJ_PANEL is the platform's own calibration */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BOXES, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDA000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt */
void app_panic(void);
void app_ui_init(void);
void app_frame(void);                    /* about 60 times a second */
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT                  /* the simulator's checks, listed in app_expect */
int app_expect(const char *what, int *got);
