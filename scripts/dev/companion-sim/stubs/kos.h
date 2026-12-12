/* For building dreamcast/libpsp2dc on the computer (../test.c): the few
 * things of KallistiOS it uses, with KallistiOS's own checks. */
#ifndef SIM_KOS_H
#define SIM_KOS_H
#include <stdint.h>
#include <dc/maple.h>
void thd_sleep(int ms);
/* and what dreamcast/demo uses of the television and the controller */
#define KOS_INIT_FLAGS(flags)
extern uint16_t *vram_s;
void vid_waitvbl(void);
void bfont_draw_str(void *buffer, int width, int opaque, const char *str);
/* ... and of leaving: the buttons that go back to the Dreamcast's menu (never pressed here) */
typedef void (*cont_btn_callback_t)(uint8_t addr, uint32_t btns);
static inline int cont_btn_callback(uint8_t addr, uint32_t btns, cont_btn_callback_t cb) { (void)addr; (void)btns; (void)cb; return 0; }
void arch_menu(void);
/* ... and what dreamcast/libpsp2dc/psp2dc_stats.c reads (stats-run.c gives the numbers) */
#include <stddef.h>
typedef struct {
    size_t frame_count, vbl_count, vtx_buffer_used, vtx_buffer_used_max;
} pvr_stats_t;
int pvr_get_stats(pvr_stats_t *stat);
uint32_t pvr_mem_available(void);
uint32_t snd_mem_available(void);
uint64_t timer_ms_gettime64(void);
extern uint32_t _arch_mem_top;
#define THD_KERNEL_STACK_SIZE (64 * 1024)
#include <unistd.h>
void *sim_sbrk(long increment);   /* (the computer has an sbrk of its own) */
#define sbrk sim_sbrk
typedef struct kthread kthread_t;
kthread_t *thd_create(int detach, void *(*routine)(void *), void *param);
int thd_join(kthread_t *thd, void **value);
#endif
