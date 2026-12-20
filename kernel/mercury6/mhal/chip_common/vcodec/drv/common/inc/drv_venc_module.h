#ifndef _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_MODULE_H_
#define _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_MODULE_H_

#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/mhve_ios.h"
#include "cam_os_wrapper.h"
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/platform_device.h>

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
    uint8 b_vpuinit;
    int clk_axi_idx;
    int clk_axi_rate;
    int clk_axi_max;
    unsigned char clk_enabled;
    unsigned char venpll_support;
    CamOsMutex_t mutex;
    CamOsTsem_t sema;
    CamOsTsem_t tGetBitsSem;
    CamOsAtomic_t tPendingFrmCnt;
    CamOsAtomic_t tPreReset;
    CamOsAtomic_t tFwReset;
    CamOsAtomic_t tIsrHandling;
    int openTimes;
};

int venc_dev_init(void *dev, int mhe);

int venc_dev_deinit(void *dev);

int32 drv_codec_init(void);

int32 drv_codec_deinit(void);

static inline uint8 _DrvVencCheckSpecDisable(void)
{
    uint8 ret = 0;

    uint16 u16OtpRegVal2e = *(volatile uint16 *)(0xFD203E00 + (0x2E << 2));
    uint16 u16OtpRegVal2f = *(volatile uint16 *)(0xFD203E00 + (0x2F << 2));
    uint16 u16OtpRegVal2c = *(volatile uint16 *)(0xFD203E00 + (0x2C << 2));
    uint16 u16OtpRegVal26 = *(volatile uint16 *)(0xFD203E00 + (0x26 << 2));

    if ((u16OtpRegVal2e & 0x3) == 0x3)
    {
        if ((u16OtpRegVal2f & 0x3) != 0x3 && (u16OtpRegVal2f & 0x3) != 0x0)
            ret = (u16OtpRegVal2c & 0x4) >> 2;
    }
    else if ((u16OtpRegVal2e & 0x3) != 0x0)
    {
        ret = (u16OtpRegVal26 & 0x4) >> 2;
    }

    return ret;
}

static inline uint8 Get_Mhe_Disable(void)
{
    return 0;
}

static inline uint8 Get_Mfe_Disable(void)
{
    return 0;
}

#endif
