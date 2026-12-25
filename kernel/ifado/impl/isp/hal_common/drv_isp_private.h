#ifndef _IMPL_ISP_HAL_COMMON_DRV_ISP_PRIVATE_H_
#define _IMPL_ISP_HAL_COMMON_DRV_ISP_PRIVATE_H_

#include "cam_os_wrapper.h"
#include "drv_isp.h"

typedef struct
{
    ss_miu_addr_t uIspStatsPhys;
    void *pIspStatsVirt;
} DrvIspStatsMem_t;

typedef struct
{
    DrvIspCallback fpCB;
    void *pData;
} DrvIspCbParam_t;

typedef struct
{
    void *hHalIspHnd;
    DrvIspStatsMem_t stDrvIspStatsBuf;
    DrvIspCbParam_t stDrvIspCb[E_ISP_CB_TYPE_MAX];
} DrvIspHandle_t;

extern DrvIspHandle_t g_stDrvIspHnd[1];

#endif
