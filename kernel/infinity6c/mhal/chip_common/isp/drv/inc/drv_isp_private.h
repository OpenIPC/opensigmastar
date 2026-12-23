#ifndef _MHAL_CHIP_COMMON_ISP_DRV_INC_DRV_ISP_PRIVATE_H_
#define _MHAL_CHIP_COMMON_ISP_DRV_INC_DRV_ISP_PRIVATE_H_

#include "../../hal/infinity6c/pub/hal_isp.h"
#include "../pub/drv_isp.h"
#include "ms_platform.h"

typedef struct
{
    ss_miu_addr_t phys;
    void *virt;
} IspHwMem_t;

typedef struct
{
    DrvIspCallback fpCB;
    void *pData;
} IspCbParam_t;

typedef struct
{
    ISP_HAL_HANDLE hal;
    IspHwMem_t ptHwStatisticsIpBuf;
    IspCbParam_t fpISRCB[11];
} DrvIspHandle_t;

#endif
