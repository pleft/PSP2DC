/*
 * psp2dc_stats: the program's frame rate and memory on the PSP, read from
 * KallistiOS. Beside libpsp2dc: build psp2dc_stats.c with psp2dc.c.
 *
 * A program that uses nothing else of libpsp2dc:
 *
 *     psp2dc_stats_auto();              once, after KallistiOS is up
 *
 * A program that calls psp2dc_update() itself:
 *
 *     psp2dc_stats_show(PSP2DC_STATS_STRIP);     once
 *     psp2dc_stats_frame();                      each frame, with psp2dc_update()
 *
 * What it shows, twice a second:
 *   FPS    frames the PowerVR driver finished in a second, and a frame's time
 *   RAM    the heap in use, of what the heap can grow to
 *   VRAM   texture memory in use, of the 8 MB
 *   SRAM   sound memory outside the largest free block, of the 2 MB
 *   VTX    the vertex buffer's bytes last frame, of the most in any frame
 * A program without the PowerVR driver has dashes for FPS, VRAM and VTX;
 * one that draws without the driver's vertex buffer (pvr_prim straight to
 * the tile accelerator) has them for VTX; one without the sound driver has
 * them for SRAM.
 *
 * Its widgets are ids PSP2DC_STATS_WIDGET to 63: the program's own stay
 * under PSP2DC_STATS_WIDGET while it shows. It makes no region. After the
 * program's psp2dc_screen_reset() it makes its widgets again by itself.
 */
#ifndef PSP2DC_STATS_H
#define PSP2DC_STATS_H

#define PSP2DC_STATS_FULL   0    /* the whole screen: FPS in large, a bar for each memory */
#define PSP2DC_STATS_STRIP  1    /* two lines of text along the bottom, from y = 248, over what is there */

#define PSP2DC_STATS_WIDGET 58   /* its first widget */

/* psp2dc_init(), the full layout, and a thread that calls psp2dc_update()
 * and psp2dc_stats_frame() 60 times a second: for a program that calls
 * nothing else of libpsp2dc, which is not made for two threads. 0, or -1
 * when the thread could not be made. */
int  psp2dc_stats_auto(void);

/* The monitor's widgets, in a layout. Again with the other layout changes it. */
void psp2dc_stats_show(int layout);
/* Once a frame while it shows: reads the numbers when half a second has gone. */
void psp2dc_stats_frame(void);
/* Its widgets gone, and psp2dc_stats_auto()'s thread ended. */
void psp2dc_stats_hide(void);

#endif
