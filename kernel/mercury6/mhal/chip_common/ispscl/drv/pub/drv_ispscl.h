#ifndef _CHIP_COMMON_ISPSCL_DRV_PUB_DRV_ISPSCL_H_
#define _CHIP_COMMON_ISPSCL_DRV_PUB_DRV_ISPSCL_H_

#include "../../common/drv_ispscl_general.h"

typedef void *ISPSCL_DRV_HANDLE;

ISPSCL_DRV_HANDLE DrvIspScl_Open(void);

void DrvIspScl_Close(ISPSCL_DRV_HANDLE pIspSclDrvHnd);

int DrvIspScl_Init(void);

int DrvIspScl_Yuv2B_Settle(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, ISPSCL_CONFIG_t *ptIspSclCfg, unsigned char bEn);

int DrvIspScl_Yuv2B_H_DN(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn, unsigned char bSwap);

int DrvIspScl_YuvPipe_Settle(ISPSCL_DRV_HANDLE pIspSclDrvHnd, int nInWidth, int nInHeight, unsigned char bEn);

int DrvIspScl_Isr_Entry(void);

#endif
