#ifndef _CHIP_COMMON_ISP_DRV_INC_DRV_ISP_PRIVATE_H_
#define _CHIP_COMMON_ISP_DRV_INC_DRV_ISP_PRIVATE_H_

#include "../../hal/infinity6e/pub/hal_isp.h"
#include "../pub/drv_isp.h"
#include "cam_os_wrapper.h"

typedef struct
{
    u32 phys;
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
    IspCbParam fpISRCB[7];
} drv_isp_handle;

#endif
