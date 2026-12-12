# libpsp2dc

A KallistiOS library for Dreamcast programs that use a PSP as a second screen through the PSP2DC adapter: text, widgets, drawing and pictures on the PSP's 480 × 272 screen, the PSP's buttons, and files on its Memory Stick. Version 1.1 (`PSP2DC_LIB_MAJOR`, `PSP2DC_LIB_MINOR` in `psp2dc.h`).

What it needs at the other end: the PSP2DC adapter on a controller port, with the PSP2DC application running on a PSP connected to it. Without them the library keeps looking, quietly, and the program runs as it would anyway. How the parts work together is in [the companion's design](../../docs/psp2dc-companion.md).

## Adding it to a program

Three files: `psp2dc.c`, `psp2dc.h` and `protocol/psp2dc_protocol.h`. In a KallistiOS Makefile:

```make
OBJS = main.o ../libpsp2dc/psp2dc.o
KOS_CFLAGS += -I../libpsp2dc -I../../protocol
```

Or as a kos-ports port, kept in this repository: copy `dreamcast/kos-ports/libpsp2dc` into your `kos-ports` folder and `make install clean` there, then `#include <psp2dc/psp2dc.h>` and link `-lpsp2dc`.

It uses KallistiOS's Maple driver with a frame of its own, and leaves the controller, the VMU and the memory card drivers alone.

## The frame loop

```c
#include "psp2dc.h"

psp2dc_init();                  /* looks for the adapter: up to half a second for each memory card unit */
for (;;) {
    vid_waitvbl();
    psp2dc_update();            /* once a frame: one command goes, its reply brings what the PSP sent */
    /* ... the game, and calls of the library: none of them waits */
}
```

`psp2dc_update()` sends at most one command a vertical blank: what was queued since the last one, or an empty poll. Everything else only queues, remembers, or reads what has come.

## Sessions: when the PSP starts over

The PSP can be unplugged, its application started again, its link reset. Each time the library sees a new session (`psp2dc_session()` changes), and the PSP has nothing of the program's.

- **Sent again for you:** widgets, regions (made again, empty), palettes, sprites, the input focus, the files' folder.
- **For the program to do again:** what it drew into regions, and rows of text. Look at `psp2dc_session()` each frame and redraw when it changes.
- **Ended:** a file operation that was going ends with `PSP2DC_FILE_GONE`; start it again.

## What the calls return

| Kind | Returns |
|---|---|
| Widgets, focus, palettes kept | 0, or -1 for a wrong id or value. They never fail for want of room: `psp2dc_update()` sends them when it can |
| Records, drawing, bitmaps | 0 (queued); -1 when the queue is full (try again next frame) or the thing does not exist; -2 without a PSP; `PSP2DC_NOT_SUPPORTED` (-3) from a PSP application too old for the call |
| File operations (starting one) | 0 started; -1 not now (another is going, or the PSP has just come); -2 cannot be (no PSP, no files on it, a name not allowed) |

## The parts

**Text rows** (`psp2dc_clear`, `psp2dc_print`): 12 rows of the PSP's companion page. The simplest output; the page shows while the program sends anything.

**The PSP's buttons** (`psp2dc_poll`): each change of the PSP's buttons comes as a `PSP2DC_REC_BUTTONS` event, `PSP2DC_PSP_*` bits. They also press the Dreamcast's controller as usual, unless the program takes them: `psp2dc_focus(PSP2DC_PSP_L | PSP2DC_PSP_R)` gives L and R to the program alone (for a list on the PSP) until it gives them back with `psp2dc_focus(0)`. SELECT, PSP2DC's menu, cannot be taken.

**Widgets** (`psp2dc_widget_create`, `_set_u32`, `_set_text`, `_set_range`, `_set_colour`, `_remove`): a label, a number, a bar, a light, a list, drawn by the PSP in its theme. Made once; then set values as often as wanted: only what changed is sent (a value is 8 bytes on the way). 64 of them, ids 0 to 63, drawn in the order of their ids.

**Regions** (`psp2dc_region_create`, `psp2dc_draw_rect`, `_draw_line`, `_draw_text`, `psp2dc_region_clip`, `psp2dc_present`): up to 4 rectangles of pixels under the widgets, drawn into and shown at `psp2dc_present`. The PSP keeps the pixels: draw only what changes.

**Pictures** (`psp2dc_region_palette`, `psp2dc_draw_bitmap`, `psp2dc_draw_bitmap_scaled`, `psp2dc_sprite_create`, `psp2dc_sprite_ready`, `psp2dc_draw_sprite`): 1, 4 or 8 bits a pixel with a palette, or RGB565. A bitmap is drawn into a region in pieces, as the queue takes them. `psp2dc_draw_bitmap_scaled` sends a small picture and the PSP draws it enlarged, each pixel 1 to 8 times as wide and high: a picture at three times its size for a ninth of the bytes. A PSP application older than level 6 answers it `PSP2DC_NOT_SUPPORTED`; send the picture at its full size with `psp2dc_draw_bitmap` then. A sprite is sent once, a little each frame, and then drawn anywhere for 12 bytes: tiles, icons, markers. `dreamcast/tools/psp2dc-image.py picture.png name > name.h` turns a PNG into pixels and a palette in the smallest format its colours fit.

**Files** (`psp2dc_files`, `psp2dc_file_write`, `_read`, `_size`, `_delete`, `_list`, `psp2dc_files_free`, `psp2dc_file_status`): the program's own files in `ms0:/PSP2DC/games/<folder>/` on the Memory Stick. One operation at a time: start it, then ask `psp2dc_file_status()` each frame. A write replaces a file only once all of it arrived, so a file is its old self or its new self whenever the PSP goes. The buffer handed over must stay where it is until the operation ends.

**What the PSP can do** (`psp2dc_get_caps`): its answer shortly after each new session: the level, the screen's size, how many widgets, regions and sprites, the files' limit.

## The frame rate and memory on the PSP

`psp2dc_stats.c` and `psp2dc_stats.h`, beside the library, show a program's numbers on the PSP, read from KallistiOS twice a second:

| Row | What it is |
|---|---|
| FPS | frames the PowerVR driver finished in a second, and a frame's time |
| RAM | the heap in use, of what the heap can grow to |
| VRAM | texture memory in use, of the 8 MB |
| SRAM | sound memory outside the largest free block, of the 2 MB |
| VTX | the vertex buffer's bytes last frame, of the most in any frame |

A program that uses nothing else of the library calls one function, once, after KallistiOS is up:

```c
#include "psp2dc_stats.h"

psp2dc_stats_auto();
```

It finds the adapter and runs the monitor from a thread of its own; the main loop needs nothing.

A program that calls `psp2dc_update()` itself must not use that: the library is not made for two threads. It calls `psp2dc_stats_show(PSP2DC_STATS_FULL)` or `psp2dc_stats_show(PSP2DC_STATS_STRIP)` once, and `psp2dc_stats_frame()` each frame beside its `psp2dc_update()`. The full layout fills the screen; the strip is two lines of text from y = 248 down, over whatever the program shows there, for a program with a PSP screen of its own. After the program's `psp2dc_screen_reset()` the monitor makes its widgets again by itself. `psp2dc_stats_hide()` takes it away.

- **Its widgets** are ids 58 to 63 (`PSP2DC_STATS_WIDGET`): the program's own stay under 58 while it shows. It makes no region.
- **Dashes** stand where there is nothing to read: FPS, VRAM and VTX without the PowerVR driver, VTX for a program that draws without the driver's vertex buffer, SRAM without the sound driver.
- **It works with every PSP application** that draws widgets (level 2).

`dreamcast/stats` is a program that does only this (`build/psp2dc_stats.cdi`); its controller takes memory and textures and draws more, so the numbers move.

### In a game with a PSP screen of its own

Three lines, behind a build option so that a release is without them:

```c
psp2dc_init();
psp2dc_stats_show(PSP2DC_STATS_STRIP);   /* once, after psp2dc_init() */

/* each frame */
psp2dc_stats_frame();                    /* beside the game's own psp2dc_update() */
psp2dc_update();
```

The strip's two lines read, for example:

```
FPS 59.9  16.6 ms  RAM 80%
VRAM 92%  SRAM 26%  VTX 200 KB
```

- **Every percentage is what is in use**, not what is free.
- **FPS** is the frames of the vertical blanks since the last look, at the blanks' own measured rate, so a steady 60 reads 59.9 or 60.0 and does not move with the moment of the look. The time beside it is one frame's.
- **VRAM** is the 8 MB less the free texture memory: the frame buffers and the driver's own buffers are in it, so it is well above nothing before a texture is loaded.
- **The strip covers** the bottom 24 pixels of the game's screen, regions too.

### Without KallistiOS

`psp2dc_stats.c` reads only these names, so a program on other libraries gives them from its own and compiles the file as it is:

| Name | What the monitor takes from it |
|---|---|
| `pvr_get_stats()` | `frame_count`, `vbl_count`, `vtx_buffer_used`, `vtx_buffer_used_max`; 0 for "there" |
| `pvr_mem_available()` | free texture memory, in bytes |
| `snd_mem_available()` | free sound memory, in bytes; 0 for "not known" |
| `mallinfo()` | `uordblks` (given out) and `fordblks` (free) |
| `sbrk(0)`, `_arch_mem_top`, `THD_KERNEL_STACK_SIZE` | what the heap can still grow by; equal values for a heap of a fixed size |
| `timer_ms_gettime64()` | milliseconds |
| `thd_create()`, `thd_join()`, `thd_sleep()` | only `psp2dc_stats_auto()` and `psp2dc_stats_hide()` use them |
| `snprintf()` | |

It divides 64-bit numbers, which takes `__udivdi3` of libgcc.

## Limits

| What | Limit |
|---|---|
| Widgets | 64; text 200 characters |
| Regions | 4; their pixels together at most 480 × 272 |
| Sprites | 64; their pixels together 512 KB (a byte a pixel, two in RGB565) |
| A record | 1000 bytes of data |
| Files | 16 MB a folder; names up to 63 of `a-z 0-9 . - _ /`, folders up to 16 of `a-z 0-9 - _` |
| To the PSP | about 59 KB a second (one command a frame, measured) |
| From the PSP | about 54 KB a second for a file read (measured) |

So a value that changes is a widget, a map is sprites placed in a region, and a whole-screen bitmap is for a still (about a second in 8 bits).

## Compatibility

The PSP says its level in CAPS; the adapter its protocol in its HELLO (`psp2dc_version()`).

| PSP level | Has |
|---|---|
| 2 | widgets and regions |
| 3 | pictures |
| 4 | files |
| 5 | input focus |
| 6 | pictures enlarged (`psp2dc_draw_bitmap_scaled`; library 1.1) |

An older PSP application ignores what it does not know: nothing shows, file operations cannot start (-2), focus does nothing, an enlarged picture is refused (-3). Adapter protocol 7 works; protocol 8 also sends again a reply that was lost on the bus, so nothing the PSP sends is lost with it.

## Learning it, and trying without the hardware

[The tutorial](../tutorial/README.md) is seven small programs, from "hello" to files, each one commented file that adds one idea: start there. `dreamcast/demo` is a small game that uses them together.

`scripts/build-dreamcast.sh` builds them all with KallistiOS in Docker, each as a disc image for GDEMU. On a computer, `scripts/dev/companion-tutorial.sh` runs the tutorial's steps against a simulated adapter and PSP, `scripts/dev/companion-test.sh` tests the library, and `scripts/dev/flycast-companion.sh` builds Flycast with the simulator behind its memory card, so a disc can be tried in the emulator.
