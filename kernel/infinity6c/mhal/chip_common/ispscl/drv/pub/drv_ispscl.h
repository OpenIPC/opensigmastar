#ifndef _MHAL_CHIP_COMMON_ISPSCL_DRV_PUB_DRV_ISPSCL_H_
#define _MHAL_CHIP_COMMON_ISPSCL_DRV_PUB_DRV_ISPSCL_H_

#include "cam_os_wrapper.h"

typedef void *ISPSCL_DRV_HANDLE;

ISPSCL_DRV_HANDLE DrvIspScl_Open(u32 nDevId);

void DrvIspScl_Close(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd);

int DrvIspScl_Init(u32 nDevId);

int DrvIspScl_Isr_Entry(u32 nDevId);

#endif
