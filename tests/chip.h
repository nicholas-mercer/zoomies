/* SPDX-License-Identifier: GPL-3.0-only */
/* A memory chip that takes its time, for save_test.c: the base's own driver on it (base/bsp/chip/fm1_flash_slice.h and fm1_flash_api.h, as they are), rubbing out 4 KB in one go or in
 * bites with pauses between. It follows the P25Q80H's datasheet as those files quote it. It is a model: what a real one does in a pause, only an FM-1 can say.
 * Needs nor, NEED and rnd. */
#define FL_ERASE_SLICED 1
#include "../base/bsp/chip/fm1_flash_policy.h"           /* (what may be written at all: its own) */
#undef FL_RAM_OK
#define FL_RAM_OK(p, n) ((void)(p), (void)(n), 1)

enum { WHOLE = 1, IN_BITES };            /* chip.how. 0: the plain one, without a clock */
enum { PART_GOOD, PART_DEAF, PART_MUTE, PART_FORGETS, PART_STOPS, NPARTS };      /* the last four: never pauses; doesn't show it; loses its progress; says it's done when told to go on */
static struct {
    uint32_t how, now, cut, took, held, gaps, off, longest;      /* us */
    int part;
    uint8_t busy, paused, wel, page;     /* page: it is writing one, not rubbing out */
    uint32_t at, n, done, need;
    uint8_t src[256];
    int32_t sound[8];
    jmp_buf gone;
} chip;

static void half_done(void)              /* what is in there, stopped in the middle: anything */
{
    uint32_t i;
    for (i = 0; i < chip.n; i++) {
        if (chip.page)
            nor[chip.at + i] &= (uint8_t)(chip.src[i] | (rnd(chip.need) > chip.done ? rnd(256) : 0u));
        else if (chip.done * 4u < chip.need)             /* (some set every bit to 0 first) */
            nor[chip.at + i] &= (uint8_t)rnd(256);
        else
            nor[chip.at + i] |= (uint8_t)(rnd(chip.need) < chip.done ? 0xFFu : rnd(256));
    }
}
static void pass(uint32_t us)
{
    uint32_t i;
    if (chip.cut && chip.now + us >= chip.cut) {
        if (chip.busy) {
            chip.done += chip.paused ? 0u : chip.cut - chip.now;
            half_done();
        }
        chip.now = chip.cut;
        longjmp(chip.gone, 1);
    }
    chip.now += us;
    if (!chip.busy || chip.paused)
        return;
    chip.done += us;
    if (chip.done < chip.need)
        return;
    for (i = 0; i < chip.n; i++)
        nor[chip.at + i] = chip.page ? nor[chip.at + i] & chip.src[i] : 0xFFu;
    chip.busy = 0;
}
static uint32_t chip_status(uint32_t which)
{
    pass(4);
    return which == 0x35u ? (chip.paused && chip.part != PART_MUTE ? 4u : 0u) : (uint32_t)(chip.busy && !chip.paused) | (uint32_t)chip.wel << 1;
}
static void chip_begin(uint32_t off, const uint8_t *src, uint32_t n)     /* a page of src, or a rub-out */
{
    pass(2);
    if (!chip.wel || chip.busy)          /* (paused is busy: it doesn't hear this) */
        return;
    chip.wel = 0, chip.busy = 1, chip.done = 0;
    chip.at = off, chip.n = n, chip.page = src != 0;
    chip.need = src ? 700u + rnd(1300) : 17000u;
    if (src)
        memcpy(chip.src, src, n);
}
static void chip_told(uint32_t c)
{
    pass(2);
    if (c == 0x06u) {
        chip.wel = !chip.busy || chip.paused;
    } else if (c == 0x75u && chip.busy && !chip.paused && chip.part != PART_DEAF) {
        pass(20);
        if (chip.busy) {
            chip.paused = 1;             /* (what it holds now is worked out when somebody could see it) */
            if (chip.part == PART_FORGETS)
                chip.done = 0;
        }
    } else if (c == 0x7Au && chip.paused) {
        chip.paused = 0;
        if (chip.part == PART_STOPS) {
            chip.busy = 0;
            half_done();
        }
    }
}
static int chip_answers(void) { return !chip.busy || chip.paused; }
static uint32_t irq_save(void) { chip.off = chip.now; return 0; }
static void irq_restore(uint32_t f)      /* the program itself is read from this chip again */
{
    (void)f;
    NEED(chip_answers(), "back to the program with the chip at work");
    if (chip.now - chip.off > chip.longest)
        chip.longest = chip.now - chip.off;
}
static void chip_gap(void)               /* a block of sound is worked out, now and then */
{
    chip.gaps++;
    pass(20u + (chip.gaps % 5u ? 0u : 3000u));
}
static void chip_ready(void) { while (chip.busy && !chip.paused) pass(100); }
static uint32_t chip_plain(void) { __asm__ volatile("" ::: "memory"); return 2u; }

#define FLS_NOW() (chip.now * 24u)
#define FLS_SR1() chip_status(0x05u)
#define FLS_SR2() chip_status(0x35u)
#define FLS_ERASE(off) chip_begin(off, 0, 4096u)
#define FLS_PROG(off, src, n) chip_begin(off, src, n)
#define FLS_CMD(c) chip_told(c)
#define FLS_INVAL(off) ((void)(off))
#define FLS_GAP() chip_gap()
#define FLS_SLICES_MAX 1000u             /* (as base/device/unity.c) */
#define FLS_WINDOW_FN fl_erase_window
#define FL_ERASE_HELD() (chip.held++)
#define T4_CNT FLS_NOW()
#define SFCENC_CON chip_plain()
#define FL_XIP(off) ((uintptr_t)(nor + (off)))
#define FL_FAR(fn) (fn)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include "../base/bsp/chip/fm1_flash_slice.h"

/* what fm1_flash.h has in RAM, on this chip */
static uint32_t fl_jedec_ram(void) { return 0x856014u; }
static uint32_t fl_status_ram(void) { return chip_status(0x05u) | chip_status(0x35u) << 8; }
static int chip_does(uint32_t off, const uint8_t *src, uint32_t n)
{
    chip_told(0x06u);
    if (!(chip_status(0x05u) & 2u))
        return -3;
    chip_begin(off, src, n);
    while (chip_status(0x05u) & 1u)
        ;
    return 0;
}
static int fl_erase4k_ram(uint32_t off, uint32_t *took) { *took = 0; return chip_does(off, 0, 4096u); }
static int fl_prog_ram(uint32_t off, const uint8_t *src, uint32_t n, uint32_t *took) { *took = 0; return chip_does(off, src, n); }
static int fl_read_ram(uint32_t off, uint8_t *dst, uint32_t n)
{
    NEED(chip_answers(), "read with the chip at work");
    memcpy(dst, nor + off, n);
    return 0;
}
static int fl_erase_window_ram(uint32_t off, uint32_t op, fls_job_t *j) { return fls_window(off, op, j); }
#include "../base/bsp/chip/fm1_flash_api.h"
#pragma GCC diagnostic pop

static void chip_on(uint32_t how, int part)      /* new, and switched on */
{
    memset(&chip, 0, sizeof chip);
    chip.how = how;
    chip.part = part;
}
