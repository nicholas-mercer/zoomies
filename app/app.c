/* SPDX-License-Identifier: GPL-3.0-only */
/* Zoomies, stage M0: it runs. The white keys drop yarn and sound a note that always fits. docs/PLAN.md says what
 * comes next. Part of fm1-base's single compile, after the platform: its gfx.c and announce.c are in scope. */
#include "sound/pluck.h"
#include "ui/room.h"

#define SET_MAGIC 0x5A4D3031u            /* "ZM01": saved settings of another shape are ignored */
typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t rsv[3];
} settings_t;
static settings_t set;
static uint32_t save_at;                 /* when to autosave, 0 for nothing to save */

static struct {
    uint32_t keys, btn;
    char msg[32];
    uint32_t msg_until, step_at;
    int32_t note;                        /* the last one played */
    int notes;                           /* how many since power-on */
} ui;

/* ---------------------------------------------------------------- sound --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port))    /* not used yet, but its queue must not fill */
        ;
    pluck_render(lr, n, master_q12);
}

void app_panic(void) { pluck_silence(); }

/* MOODY: C minor pentatonic. Every white key is the next note of the mood, so none is wrong */
static uint32_t mood_note(uint32_t white)
{
    static const uint8_t STEP[5] = {0, 3, 5, 7, 10};
    return (uint32_t)(48 + 12 * (int32_t)(white / 5u) + STEP[white % 5u] + 12 * set.octave);
}

/* ------------------------------------------------------------- settings --- */
void app_init(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.octave < -2 || set.octave > 2) {
        memset(&set, 0, sizeof set);
        set.magic = SET_MAGIC;
    }
    ui.note = -1;
}

/* ------------------------------------------------------------------- UI --- */
void app_say(const char *a, const char *b)   /* a few words at the top of the room, and to a screen reader */
{
    uint32_t n = 0;
    while (*a && n < sizeof ui.msg - 2u)
        ui.msg[n++] = *a++;
    if (b && *b) {
        ui.msg[n++] = ' ';
        while (*b && n < sizeof ui.msg - 1u)
            ui.msg[n++] = *b++;
    }
    ui.msg[n] = 0;
    ui.msg_until = plat_ms() + 1200u;
    if (ann_on())
        ann_say(ui.msg, 0, ANN_NOW);
}

static void octave_step(int32_t d)
{
    static const char *const NAME[5] = {"-2", "-1", "0", "+1", "+2"};
    int32_t o = clamp(set.octave + d, -2, 2);
    if (o != set.octave) {
        set.octave = (int8_t)o;
        save_at = plat_ms() + 2000u;
    }
    app_say("OCTAVE", NAME[o + 2]);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
    uint32_t keys = plat_keys(), btn = plat_buttons(), hit = keys & ~ui.keys, down = btn & ~ui.btn, i, lit = 0;
    for (i = 0; i < 16u; i++) {
        lit |= 1u << WHITE[i];
        if (hit >> WHITE[i] & 1u) {
            ui.note = (int32_t)mood_note(i);
            ui.notes++;
            pluck_note((uint32_t)ui.note);
            ball_drop(i);
        }
    }
    if (down >> B_OCTDN & 1u)
        octave_step(-1);
    if (down >> B_OCTUP & 1u)
        octave_step(1);
    ui.keys = keys;
    ui.btn = btn;
    plat_lights(btn, keys & lit, 1u << B_OCTDN | 1u << B_OCTUP, lit, 1);   /* what does something glows */
}

void app_input_only(void) { input(); }

void app_ui_init(void)
{
    ui.step_at = plat_ms();
    room_draw(APP_NAME);
}

void app_frame(void)
{
    uint32_t now, steps = 0;
    input();
    now = plat_ms();
    while ((int32_t)(now - ui.step_at) >= 16 && steps++ < 8u) {   /* the yarn's speed doesn't depend on the screen's */
        ui.step_at += 16u;
        room_step();
    }
    if (steps >= 8u)
        ui.step_at = now;
    if (save_at && (int32_t)(now - save_at) >= 0) {
        save_at = 0;
        if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) != 0)
            app_say("SAVE", "FAILED");
    }
    if (ann_on() && ann_where())
        ann_say(APP_NAME ". WHITE KEYS DROP YARN", 0, ANN_NOW);
    ann_tick(now);
    room_draw(now < ui.msg_until ? ui.msg : APP_NAME);
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "note"))
        *got = ui.note;
    else if (!strcmp(what, "notes"))
        *got = ui.notes;
    else if (!strcmp(what, "balls"))
        *got = (int)room_balls();
    else if (!strcmp(what, "octave"))
        *got = set.octave;
    else
        return 0;
    return 1;
}
#endif
