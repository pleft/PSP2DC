/*
 * dreamcast/libpsp2dc/psp2dc_stats.c on the computer against the simulator
 * (scripts/dev/companion-test.sh): a program's numbers given here, and what
 * the PSP then has in the monitor's widgets, in both layouts, with and
 * without the PowerVR and sound drivers.
 *
 *   stats-run <folder>    writes stats-full.bmp and stats-strip.bmp
 */
#include <stdio.h>
#include <malloc.h>
#include "kos_mock.h"
#include "psp2dc.h"
#include "psp2dc_stats.h"
#include "../../../psp/app/companion.h"

static const Comp *psp;
static int failed;
#define CHECK(x) do { if (!(x)) { printf("stats-run: line %d: %s\n", __LINE__, #x); failed = 1; } } while (0)

/* the program: 16 MB, its image to 0x8c400000, a heap of 6 MB with 1 MB of it free */
static int pvr_up = 1, snd_up = 1;
static uint64_t clock_us;
static size_t frames, vbls;
uint32_t _arch_mem_top = 0x8d000000;
void *sim_sbrk(long increment) { (void)increment; return (void *)(uintptr_t)0x8ca00000; }
struct mallinfo mallinfo(void) { struct mallinfo m = { 6 << 20, 5 << 20, 1 << 20 }; return m; }
int pvr_get_stats(pvr_stats_t *s)
{
    if (!pvr_up) return -1;
    s->frame_count = frames; s->vbl_count = vbls; s->vtx_buffer_used = 200 * 1024; s->vtx_buffer_used_max = 400 * 1024;
    return 0;
}
uint32_t pvr_mem_available(void) { return pvr_up ? 6u << 20 : 0; }
uint32_t snd_mem_available(void) { return snd_up ? 3u << 19 : 0; }
uint64_t timer_ms_gettime64(void) { return clock_us / 1000; }
kthread_t *thd_create(int detach, void *(*routine)(void *), void *param) { (void)detach; (void)routine; (void)param; return NULL; }
int thd_join(kthread_t *thd, void **value) { (void)thd; (void)value; return 0; }

/* seconds of the program at fps frames a second: a vblank and the library each 60th */
static void run(int seconds, int fps)
{
    int i;
    for (i = 0; i < seconds * 60; i++) {
        clock_us += 1000000 / 60;
        vbls++;
        if (i * fps / 60 != (i + 1) * fps / 60) frames++;
        vblank();
        psp2dc_update();
        psp2dc_stats_frame();
    }
}

static const CompWidget *widget(int id) { return &psp->widgets[id]; }
static int text_is(int id, const char *s) { if (strcmp(widget(id)->text, s)) { printf("widget %d: \"%s\"\n", id, widget(id)->text); return 0; } return 1; }

static void save(const char *folder, const char *name)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    if (sim_psp_screen_save(path)) { perror(path); exit(1); }
}

int main(int argc, char **argv)
{
    const int W = PSP2DC_STATS_WIDGET;
    if (argc < 2) { fprintf(stderr, "stats-run <folder>\n"); return 2; }
    psp = sim_psp_page();
    sim_psp_plug(1);
    psp2dc_init();

    /* a widget of the program's own stays as it is through all of it */
    psp2dc_widget_create(0, PSP2DC_WIDGET_LABEL, 0, 300, 2, 170, 10, "the program's own");

    psp2dc_stats_show(PSP2DC_STATS_FULL);
    run(3, 60);
    CHECK(text_is(W, "FPS 60.0  16.6 ms"));
    CHECK(widget(W + 1)->type == PSP2DC_WIDGET_BAR && widget(W + 1)->value == 5120 && widget(W + 1)->max == 12224);   /* 5 MB of 5 + 1 + 5.9375 */
    CHECK(widget(W + 2)->value == 2048 && widget(W + 2)->max == 8192);
    CHECK(widget(W + 3)->value == 512 && widget(W + 3)->max == 2048);
    CHECK(widget(W + 4)->value == 200 && widget(W + 4)->max == 400);
    CHECK(text_is(0, "the program's own"));
    save(argv[1], "stats-full.bmp");

    run(3, 30);
    CHECK(text_is(W, "FPS 30.0  33.3 ms"));

    /* without the drivers: dashes, and empty bars */
    pvr_up = snd_up = 0;
    run(2, 60);
    CHECK(text_is(W, "FPS --"));
    CHECK(text_is(W + 2, "VRAM  --") && widget(W + 2)->value == 0);
    CHECK(text_is(W + 3, "SRAM  --") && text_is(W + 4, "VTX  --"));
    CHECK(widget(W + 1)->value == 5120);

    /* the strip */
    pvr_up = snd_up = 1;
    psp2dc_stats_show(PSP2DC_STATS_STRIP);
    run(3, 60);
    CHECK(text_is(W, "FPS 60.0  16.6 ms  RAM 42%"));
    CHECK(text_is(W + 1, "VRAM 25%  SRAM 25%  VTX 200 KB"));
    CHECK(!widget(W + 2)->used && !widget(W + 4)->used);
    save(argv[1], "stats-strip.bmp");

    /* the program resets the screen: the strip is back at the next look */
    psp2dc_screen_reset();
    psp2dc_widget_create(0, PSP2DC_WIDGET_LABEL, 0, 300, 2, 170, 10, "the program's own");
    run(2, 60);
    CHECK(text_is(W, "FPS 60.0  16.6 ms  RAM 42%"));

    psp2dc_stats_hide();
    run(1, 60);
    CHECK(!widget(W)->used && !widget(W + 1)->used);
    CHECK(text_is(0, "the program's own"));

    printf(failed ? "stats-run: FAILED\n" : "stats-run: ok\n");
    return failed;
}
