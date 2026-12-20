#ifndef _CHIP_COMMON_VCODEC_DRV_JPE_COMMON_INC_DRV_JPE_MODULE_H_
#define _CHIP_COMMON_VCODEC_DRV_JPE_COMMON_INC_DRV_JPE_MODULE_H_

#include "../../../../hal/m6/common/inc/mhve_def.h"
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

static inline uint8 _DrvJpeCheckSpecDisable(void)
{
    uint8 ret = 0;
    uint16 u16OtpRegVal2e = *(volatile uint16 *)(0xFD203EB8);
    uint16 u16OtpRegVal2f = *(volatile uint16 *)(0xFD203EBC);
    uint16 u16OtpRegVal2c = *(volatile uint16 *)(0xFD203EB0);
    uint16 u16OtpRegVal26 = *(volatile uint16 *)(0xFD203E98);

    if ((u16OtpRegVal2e & 0x3) == 0x3)
    {
        if ((u16OtpRegVal2f & 0x3) == 0x3)
            ret = 0;
        else if ((u16OtpRegVal2f & 0x3) != 0)
            ret = (u16OtpRegVal2c & 0x4) >> 2;
    }
    else if ((u16OtpRegVal2e & 0x3) != 0)
    {
        ret = (u16OtpRegVal26 & 0x4) >> 2;
    }

    return ret;
}

#endif
