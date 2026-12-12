/*
 * psp2dc_stats' example: a program that draws with the PowerVR driver and
 * calls one function of the library, psp2dc_stats_auto(). The PSP shows its
 * frame rate and memory.
 *
 * The controller makes the numbers move:
 *   A      256 KB more of main memory        B   all of it given back
 *   X      a 256 x 256 texture more          Y   all of them given back
 *   up     more squares each frame           down   fewer
 *   START  back to the Dreamcast's menu
 */
#include <stdlib.h>
#include <kos.h>
#include <dc/sound/sound.h>
#include "psp2dc_stats.h"

#define MOST 64
static void *blocks[MOST];
static pvr_ptr_t textures[MOST];
static int n_blocks, n_textures, squares = 16;

static void square(float x, float y, float side, uint32_t argb)
{
    pvr_vertex_t v;
    int i;
    v.flags = PVR_CMD_VERTEX;
    v.z = 1.0f;
    v.u = v.v = 0.0f;
    v.argb = argb;
    v.oargb = 0;
    for (i = 0; i < 4; i++) {
        v.x = x + (i & 2 ? side : 0.0f);
        v.y = y + (i & 1 ? 0.0f : side);
        if (i == 3) v.flags = PVR_CMD_VERTEX_EOL;
        pvr_prim(&v, sizeof(v));
    }
}

int main(int argc, char **argv)
{
    pvr_poly_cxt_t cxt;
    pvr_poly_hdr_t hdr;
    uint32_t held = 0;
    unsigned frame = 0;
    (void)argc; (void)argv;

    pvr_init_defaults();
    snd_init();                 /* (nothing is played: the monitor then has the sound memory to show) */
    pvr_poly_cxt_col(&cxt, PVR_LIST_OP_POLY);
    pvr_poly_compile(&hdr, &cxt);

    psp2dc_stats_auto();

    for (;;) {
        maple_device_t *pad = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
        cont_state_t *st = pad ? (cont_state_t *)maple_dev_status(pad) : NULL;
        uint32_t now = st ? st->buttons : 0, pressed = now & ~held;
        int i;
        held = now;
        if (pressed & CONT_START) break;
        if ((pressed & CONT_A) && n_blocks < MOST && (blocks[n_blocks] = malloc(256 * 1024))) n_blocks++;
        if (pressed & CONT_B) while (n_blocks) free(blocks[--n_blocks]);
        if ((pressed & CONT_X) && n_textures < MOST && (textures[n_textures] = pvr_mem_malloc(256 * 256 * 2))) n_textures++;
        if (pressed & CONT_Y) while (n_textures) pvr_mem_free(textures[--n_textures]);
        if ((now & CONT_DPAD_UP) && squares < 4096) squares += 8;
        if ((now & CONT_DPAD_DOWN) && squares > 8) squares -= 8;

        pvr_wait_ready();
        pvr_scene_begin();
        pvr_list_begin(PVR_LIST_OP_POLY);
        pvr_prim(&hdr, sizeof(hdr));
        for (i = 0; i < squares; i++)
            square((float)((i * 37 + frame) % 620), (float)((i * 53 + frame / 2) % 460), 20.0f,
                   0xff000000 | ((i * 40) & 255) << 16 | ((i * 90) & 255) << 8 | 0x80);
        pvr_list_finish();
        pvr_scene_finish();
        frame++;
    }
    psp2dc_stats_hide();
    return 0;
}
