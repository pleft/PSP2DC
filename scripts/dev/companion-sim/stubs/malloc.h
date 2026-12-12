/* KallistiOS's malloc.h, as far as dreamcast/libpsp2dc/psp2dc_stats.c reads it */
#ifndef SIM_MALLOC_H
#define SIM_MALLOC_H
struct mallinfo { int arena, uordblks, fordblks; };
struct mallinfo mallinfo(void);
#endif
