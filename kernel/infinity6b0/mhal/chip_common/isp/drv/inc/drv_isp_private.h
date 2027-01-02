#ifndef _MHAL_CHIP_COMMON_ISP_DRV_INC_DRV_ISP_PRIVATE_H_
#define _MHAL_CHIP_COMMON_ISP_DRV_INC_DRV_ISP_PRIVATE_H_

#include "../../hal/infinity6b0/pub/hal_isp.h"
#include "../pub/drv_isp.h"

typedef struct
{
    unsigned int phys;
    void *virt;
} IspHwMem_t;

typedef struct
{
    DrvIspCallback fpCB;
    void *pData;
} IspCbParam;

typedef struct
{
    ISP_HAL_HANDLE hal;
    IspHwMem_t ptHwStatisticsIpBuf;
    IspCbParam fpISRCB[8];
} drv_isp_handle;

#endif
