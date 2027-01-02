#include <linux/stddef.h>
#include <linux/module.h>
#include "mi_alsa_impl.h"
#include "mi_alsa_internal.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void)
{
    CHECK_SIZE(MI_ALSA_VolumeInfo_t, 76);
    CHECK_OFF(MI_ALSA_VolumeInfo_t, name, 0);
    CHECK_OFF(MI_ALSA_VolumeInfo_t, volume, 20);
    CHECK_SIZE(struct sstar_alsa_timer, 84);
    CHECK_OFF(struct sstar_alsa_timer, timer_ops, 0);
    CHECK_OFF(struct sstar_alsa_timer, camos_lock, 4);
    CHECK_OFF(struct sstar_alsa_timer, timer, 28);
    CHECK_OFF(struct sstar_alsa_timer, base_time, 52);
    CHECK_OFF(struct sstar_alsa_timer, fractional_position, 56);
    CHECK_OFF(struct sstar_alsa_timer, fractional_period_reset, 60);
    CHECK_OFF(struct sstar_alsa_timer, fracational_buff_size, 64);
    CHECK_OFF(struct sstar_alsa_timer, fracational_peri_size, 68);
    CHECK_OFF(struct sstar_alsa_timer, rate, 72);
    CHECK_OFF(struct sstar_alsa_timer, elapsed, 76);
    CHECK_OFF(struct sstar_alsa_timer, substream, 80);
    CHECK_SIZE(struct mi_alsa_timer_ops, 24);
    CHECK_OFF(struct mi_alsa_timer_ops, free, 0);
    CHECK_OFF(struct mi_alsa_timer_ops, create, 4);
    CHECK_OFF(struct mi_alsa_timer_ops, start, 8);
    CHECK_OFF(struct mi_alsa_timer_ops, stop, 12);
    CHECK_OFF(struct mi_alsa_timer_ops, prepare, 16);
    CHECK_OFF(struct mi_alsa_timer_ops, pointer, 20);
    CHECK_SIZE(struct audioBuf, 12);
    CHECK_OFF(struct audioBuf, length, 0);
    CHECK_OFF(struct audioBuf, hw_ptr, 4);
    CHECK_OFF(struct audioBuf, appl_ptr, 8);
    CHECK_OFF(struct audioBuf, buf, 12);
    CHECK_SIZE(audioBuf_t, 12);
    CHECK_OFF(audioBuf_t, length, 0);
    CHECK_OFF(audioBuf_t, hw_ptr, 4);
    CHECK_OFF(audioBuf_t, appl_ptr, 8);
    CHECK_OFF(audioBuf_t, buf, 12);
    CHECK_SIZE(alsa_module_t, 8);
    CHECK_OFF(alsa_module_t, bCapDevInited, 0);
    CHECK_OFF(alsa_module_t, bPlayDevInited, 5);
    CHECK_OFF(alsa_module_t, bInited, 7);
}
