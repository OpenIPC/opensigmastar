#ifndef _I2M_DRV_JPE_MODULE_H_
#define _I2M_DRV_JPE_MODULE_H_

#include "cam_os_wrapper.h"
#include "drv_jpe_st.h"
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
    JpeDev_t *mjpe_dev;
    char inst_cnt;
    int jpe_irq;
};

#endif
