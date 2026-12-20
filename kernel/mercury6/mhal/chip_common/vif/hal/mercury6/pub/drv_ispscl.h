#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_DRV_ISPSCL_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_DRV_ISPSCL_H_

#include "../../../../ispscl/common/drv_ispscl_general.h"
#include "../../../../ispscl/drv/pub/drv_ispscl.h"

int DrvIspScl_Yuv2B_Config(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, ISPSCL_CONFIG_t *ptIspSclCfg);

int DrvIspScl_Yuv2B_Enable(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn);

int DrvIspScl_Yuv2B_H_DN(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn, unsigned char bSwap);

int DrvIspScl_Yuv2B_H_DN_Status(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId);

int DrvIspScl_Yuv2B_SetRunningMode(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, IspSclRuningMode_e eRunningMode);

int DrvIspScl_YuvPipe_Settle(ISPSCL_DRV_HANDLE pIspSclDrvHnd, int nInWidth, int nInHeight, unsigned char bEn);

#endif
