/* psp2dc_stats.h */
#include <stdio.h>
#include <stdint.h>
#include <malloc.h>
#include <unistd.h>
#include <kos.h>
#include <dc/sound/sound.h>
#include "psp2dc.h"
#include "psp2dc_stats.h"

#define W_FPS   (PSP2DC_STATS_WIDGET + 0)   /* the strip's two lines are W_FPS and W_RAM */
#define W_RAM   (PSP2DC_STATS_WIDGET + 1)
#define W_VRAM  (PSP2DC_STATS_WIDGET + 2)
#define W_SRAM  (PSP2DC_STATS_WIDGET + 3)
#define W_VTX   (PSP2DC_STATS_WIDGET + 4)
#define WIDGETS 5

#define EVERY_MS  500
#define VRAM_SIZE (8u * 1024 * 1024)
#define SRAM_SIZE (2u * 1024 * 1024)

static int shown, layout_now;
static uint64_t last_ms;
static uint32_t last_frames, last_vbl, first_vbl;
static uint64_t first_ms;      /* 0: the PowerVR driver was not there at the last look */
static kthread_t *thread;
static volatile int thread_run;

static void make(void);

/* a bar's value and range, in KB */
static void bar(int id, int have, uint32_t used, uint32_t of)
{
    psp2dc_widget_set_range(id, have ? (of + 1023) / 1024 : 1);
    psp2dc_widget_set_u32(id, have ? (used + 512) / 1024 : 0);
}

static int percent(uint32_t used, uint32_t of)
{
    return of ? (int)(((uint64_t)used * 100 + of / 2) / of) : 0;
}

/* the heap: what malloc has given out, of that and what it could still give
 * (its own free blocks, and the memory the break has yet to reach) */
static void heap(uint32_t *used, uint32_t *of)
{
    struct mallinfo m = mallinfo();
    uint32_t top = (uint32_t)_arch_mem_top - THD_KERNEL_STACK_SIZE, brk = (uint32_t)(uintptr_t)sbrk(0);
    *used = (uint32_t)m.uordblks;
    *of = (uint32_t)m.uordblks + (uint32_t)m.fordblks + (brk < top ? top - brk : 0);
}

static void sample(uint64_t now)
{
    pvr_stats_t p;
    char a[64], b[96];
    int pvr = pvr_get_stats(&p) == 0;
    uint32_t ram, ram_of, vram = 0, sram_free = snd_mem_available(), sram, vtx = 0, vtx_of = 0;
    int have_sram = sram_free > 0 && sram_free <= SRAM_SIZE, tenths = -1;

    /* the program's psp2dc_screen_reset() took the widgets with its own: made again */
    if (psp2dc_widget_set_u32(W_FPS, 0) < 0) make();
    heap(&ram, &ram_of);
    sram = have_sram ? SRAM_SIZE - sram_free : 0;
    if (pvr) {
        /* frames in a second: the frames of the vblanks since the last look, at the
         * vblanks' own rate (measured from the first look on; 60 until 2 seconds are
         * there). Counted against time instead, a look half a frame early or late
         * would move a steady 60 by 2 */
        uint32_t frames = (uint32_t)p.frame_count, vbl = (uint32_t)p.vbl_count, free = pvr_mem_available(), mhz = 60000;
        if (!first_ms || vbl < last_vbl) { first_ms = now; first_vbl = vbl; }
        else {
            if (now - first_ms >= 2000) mhz = (uint32_t)((uint64_t)(vbl - first_vbl) * 1000000 / (now - first_ms));
            if (vbl != last_vbl) tenths = (int)(((uint64_t)(frames - last_frames) * mhz / (vbl - last_vbl) + 50) / 100);
        }
        last_frames = frames;
        last_vbl = vbl;
        vram = free < VRAM_SIZE ? VRAM_SIZE - free : 0;
        vtx = (uint32_t)p.vtx_buffer_used;
        vtx_of = (uint32_t)p.vtx_buffer_used_max;
    } else first_ms = 0;
    last_ms = now;

    if (tenths > 0) snprintf(a, sizeof(a), "FPS %d.%d  %d.%d ms", tenths / 10, tenths % 10, 10000 / tenths, 100000 / tenths % 10);
    else snprintf(a, sizeof(a), "FPS --");

    if (layout_now == PSP2DC_STATS_FULL) {
        psp2dc_widget_set_text(W_FPS, a);
        bar(W_RAM, 1, ram, ram_of);
        bar(W_VRAM, pvr, vram, VRAM_SIZE);
        bar(W_SRAM, have_sram, sram, SRAM_SIZE);
        bar(W_VTX, pvr && vtx_of, vtx, vtx_of);
        psp2dc_widget_set_text(W_VRAM, pvr ? "VRAM (KB)" : "VRAM  --");
        psp2dc_widget_set_text(W_SRAM, have_sram ? "SRAM (KB)" : "SRAM  --");
        psp2dc_widget_set_text(W_VTX, pvr && vtx_of ? "VTX (KB, of the most in a frame)" : "VTX  --");
        return;
    }
    snprintf(b, sizeof(b), "%s  RAM %d%%", a, percent(ram, ram_of));
    psp2dc_widget_set_text(W_FPS, b);
    a[0] = b[0] = 0;
    if (pvr) snprintf(a, sizeof(a), "%d%%", percent(vram, VRAM_SIZE));
    if (have_sram) snprintf(b, sizeof(b), "%d%%", percent(sram, SRAM_SIZE));
    {
        char line[96];
        if (pvr && vtx_of) snprintf(line, sizeof(line), "VRAM %s  SRAM %s  VTX %u KB", a, have_sram ? b : "--", (unsigned)((vtx + 512) / 1024));
        else if (pvr) snprintf(line, sizeof(line), "VRAM %s  SRAM %s  VTX --", a, have_sram ? b : "--");
        else snprintf(line, sizeof(line), "VRAM --  SRAM %s  VTX --", have_sram ? b : "--");
        psp2dc_widget_set_text(W_RAM, line);
    }
}

static void make(void)
{
    if (layout_now == PSP2DC_STATS_FULL) {
        psp2dc_widget_create(W_FPS, PSP2DC_WIDGET_LABEL, PSP2DC_WF_BIG | PSP2DC_WF_PANEL, 12, 10, 456, 32, "FPS --");
        psp2dc_widget_create(W_RAM, PSP2DC_WIDGET_BAR, 0, 12, 58, 456, 36, "RAM (KB)");
        psp2dc_widget_create(W_VRAM, PSP2DC_WIDGET_BAR, 0, 12, 110, 456, 36, "VRAM (KB)");
        psp2dc_widget_create(W_SRAM, PSP2DC_WIDGET_BAR, 0, 12, 162, 456, 36, "SRAM (KB)");
        psp2dc_widget_create(W_VTX, PSP2DC_WIDGET_BAR, 0, 12, 214, 456, 36, "VTX (KB, of the most in a frame)");
    } else {   /* a panel behind each line: the strip may lie over what the program shows there */
        psp2dc_widget_create(W_FPS, PSP2DC_WIDGET_LABEL, PSP2DC_WF_PANEL, 0, 248, 480, 12, "FPS --");
        psp2dc_widget_create(W_RAM, PSP2DC_WIDGET_LABEL, PSP2DC_WF_PANEL, 0, 260, 480, 12, "");
    }
}

void psp2dc_stats_show(int layout)
{
    int i;
    if (shown) for (i = 0; i < WIDGETS; i++) psp2dc_widget_remove(PSP2DC_STATS_WIDGET + i);
    layout_now = layout == PSP2DC_STATS_STRIP ? PSP2DC_STATS_STRIP : PSP2DC_STATS_FULL;
    make();
    shown = 1;
    last_ms = first_ms = 0;
}

void psp2dc_stats_frame(void)
{
    uint64_t now;
    if (!shown) return;
    now = timer_ms_gettime64();
    if (last_ms && now - last_ms < EVERY_MS) return;
    sample(now);
}

static void *run(void *arg)
{
    int i;
    (void)arg;
    while (thread_run) {
        psp2dc_update();
        psp2dc_stats_frame();
        thd_sleep(16);
    }
    /* psp2dc_stats_hide(): the widgets go from here, the one thread that calls the library */
    for (i = 0; i < WIDGETS; i++) psp2dc_widget_remove(PSP2DC_STATS_WIDGET + i);
    for (i = 0; i < 30 && !psp2dc_idle(); i++) {
        psp2dc_update();
        thd_sleep(16);
    }
    return NULL;
}

int psp2dc_stats_auto(void)
{
    if (thread) return 0;
    psp2dc_init();
    psp2dc_stats_show(PSP2DC_STATS_FULL);
    thread_run = 1;
    thread = thd_create(0, run, NULL);
    if (!thread) { thread_run = 0; return -1; }
    return 0;
}

void psp2dc_stats_hide(void)
{
    int i;
    if (thread) {
        thread_run = 0;
        thd_join(thread, NULL);
        thread = NULL;
        shown = 0;
    }
    if (!shown) return;
    for (i = 0; i < WIDGETS; i++) psp2dc_widget_remove(PSP2DC_STATS_WIDGET + i);
    shown = 0;
}
