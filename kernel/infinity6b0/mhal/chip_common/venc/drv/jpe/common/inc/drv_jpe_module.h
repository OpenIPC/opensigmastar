#ifndef _MHAL_CHIP_COMMON_VENC_DRV_JPE_COMMON_INC_DRV_JPE_MODULE_H_
#define _MHAL_CHIP_COMMON_VENC_DRV_JPE_COMMON_INC_DRV_JPE_MODULE_H_

#include "../../sstar_v2/inc/drv_jpe_dev.h"
#include "cam_os_wrapper.h"
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/platform_device.h>

int jpe_probe(struct platform_device *pdev);

int jpe_remove(struct platform_device *pdev);

struct jpe_device
{
    struct device *dev;
    struct cdev char_dev;
    CamOsTsem_t jpe_sem;
    JpeDev_t *pJpeDev;
    signed char inst_cnt;
    int jpe_irq;
};

#endif
