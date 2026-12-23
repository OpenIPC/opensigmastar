#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_MODULE_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_MODULE_H_

#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "cam_os_wrapper.h"
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/platform_device.h>

extern unsigned int g_u32MheMinqpScaling[];

extern unsigned int g_u32MfeMinqpScaling[];

int DrvVencProbe(void *pstPlatformDevice);

int DrvVencRemove(void *pstPlatformDevice);

typedef enum
{
    E_VENC_CLK_TYPE_HW = 0,
    E_VENC_CLK_TYPE_2NDPU = 1,
    E_VENC_CLK_TYPE_AXI = 2,
    E_VENC_CLK_TYPE_SCDN = 3,
    E_VENC_CLK_TYPE_MAX_NUM = 4,
} venc_clk_type_e;

struct venc_device
{
    struct clk *clocks[4];
    signed char instCnt;
    int mheIrq;
    mhve_reg regBanks;
    uint32 regOffset[13];
    void *regBase[7];
    int clkIdx[4];
    int clkRate[4];
    int clkDefault[4];
    int clkMax[4];
    uint8 bVpuInit;
    unsigned char clkEnabled;
    unsigned char venpllSupport;
    CamOsMutex_t stDeviceMutex;
    CamOsAtomic_t tPreReset;
    CamOsAtomic_t tFwReset;
    CamOsAtomic_t tIsrHandling;
    uint32 u32DevId;
    uint32 u32InternalCodec3DevId;
    uint8 u8ClkIsOd;
};

struct venc_device_node
{
    struct platform_device *pstPlatformDevice;
    struct device *dev;
    struct cdev charDev;
    struct venc_device stVcodecDev[1];
};

int DrvVencDevInit(struct venc_device *pstVencDev);

int DrvVencDevDeinit(struct venc_device *pstVencDev);

int DrvVcodec40InitMhalCodecDev(uint8 bIsVdecDev, unsigned int u32InternalCodec3DevId, struct venc_device *pstVencDev);

#endif
