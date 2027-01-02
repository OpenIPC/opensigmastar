#ifndef _MHAL_CHIP_COMMON_VENC_DRV_COMMON_INC_DRV_VENC_MODULE_H_
#define _MHAL_CHIP_COMMON_VENC_DRV_COMMON_INC_DRV_VENC_MODULE_H_

#include "../../../hal/i6b0/mhve_ios.h"
#include "cam_os_wrapper.h"
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/types.h>

int venc_probe(struct platform_device *pdev);

int venc_remove(struct platform_device *pdev);

struct venc_device
{
    struct device *dev;
    struct cdev char_dev;
    struct clk *clocks[16];
    signed char inst_cnt;
    int mhe_irq;
    mhve_reg reg_banks;
    int clk_idx;
    int clk_rate;
    int clk_max;
    int clk_2ndpu_idx;
    int clk_2ndpu_rate;
    int clk_2ndpu_max;
    unsigned char clk_enabled;
    unsigned char venpll_support;
    CamOsMutex_t mutex;
    CamOsTsem_t sema;
    CamOsTsem_t tGetBitsSem;
    CamOsAtomic_t tPendingFrmCnt;
};

int venc_dev_init(void *dev, int mhe);

int venc_dev_deinit(void *dev);

static bool Get_Mhe_Disable(void);

#endif
