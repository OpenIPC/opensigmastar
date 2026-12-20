#ifndef _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_SYS_H_
#define _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_SYS_H_

#include <linux/kobject.h>

struct _venc_attribute
{
    void *dev;
    struct kobj_attribute attr;
};

typedef struct _venc_attribute venc_attribute;

extern unsigned int g_venc_clock;

extern unsigned int clk_gating;

extern unsigned int g_venc_clock_2ndpu;

extern unsigned int g_venc_clock_axi;

extern unsigned int g_hw_uart_enable;

extern unsigned int g_mheMinqpScaling;

extern unsigned int g_mfeMinqpScaling;

void jpe_sys_init(void *dev, const char *type);

void jpe_sys_deinit(void *dev, const char *type);

void venc_sys_init(void *dev, const char *type);

void venc_sys_deinit(void *dev, const char *type);

#endif
