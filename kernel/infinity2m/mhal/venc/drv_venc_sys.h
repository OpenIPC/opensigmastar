#ifndef _I2M_DRV_VENC_SYS_H_
#define _I2M_DRV_VENC_SYS_H_

#include <linux/kobject.h>

struct _venc_attribute
{
    void *dev;
    struct kobj_attribute attr;
};

typedef struct _venc_attribute venc_attribute;

extern unsigned int g_venc_clock;

extern unsigned int clk_gating;

extern unsigned int mfe_pmbr_level;

extern unsigned int mhe_pmbr_level;

void jpe_sys_init(void *dev, const char *type);

void jpe_sys_deinit(void *dev, const char *type);

#endif
