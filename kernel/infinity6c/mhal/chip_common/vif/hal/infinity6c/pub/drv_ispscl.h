#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_DRV_ISPSCL_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_DRV_ISPSCL_H_

#include "../../../../ispscl/drv/pub/drv_ispscl.h"
#include "cam_os_wrapper.h"

int DrvIspScl_YuvPipe_Settle(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd, int nInWidth, int nInHeight, unsigned char bEn);

#endif
