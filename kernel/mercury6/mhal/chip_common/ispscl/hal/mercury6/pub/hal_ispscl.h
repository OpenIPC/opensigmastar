#ifndef _CHIP_COMMON_ISPSCL_HAL_MERCURY6_PUB_HAL_ISPSCL_H_
#define _CHIP_COMMON_ISPSCL_HAL_MERCURY6_PUB_HAL_ISPSCL_H_

#include "../../../common/drv_ispscl_general.h"

typedef void *ISPSCL_HAL_HANDLE;

int HalIspScl_Init(ISPSCL_HAL_HANDLE *pIspSclHalHnd);

int HalIspScl_Deinit(ISPSCL_HAL_HANDLE pIspSclHalHnd);

int HalIspScl_InitReg(ISPSCL_HAL_HANDLE pIspSclHalHnd);

int HalIspScl_Yuv2Bayer_DownSampleSwapYC(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn);

int HalIspScl_Yuv2BayerDownSampleEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn);

int HalIspScl_Yuv2BayerDownSampleStatus(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId);

int HalIspScl_Yuv2BayerEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn);

int HalIspScl_Yuv2BayerSetYuvSwap(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bYcSwap, unsigned char bUvSwap);

int HalIspScl_Yuv2BayerSetBayerFmt(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, ISPSCL_BAYER_ID_e eBayer);

int HalIspScl_Yuv2BayerSetWidth(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, int nWidth);

int HalIspScl_Yuv2BayerSetPipeGuardCycle(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, int nWidth, IspSclRuningMode_e eRunningMode);

int HalIspScl_IspSclEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn);

int HalIspScl_IspSclSetYuvSwap(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bYcSwap, unsigned char bUvSwap);

int HalIspScl_IspSclSetBayerFmt(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, ISPSCL_BAYER_ID_e eBayer);

int HalIspScl_IspSclSetInOutSize(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, int nInWidth, int nInHeight, ISPSCL_CROP_WIN_t tInCropWin, int nOutWidth, int nOutHeight);

int HalIspScl_YuvPipe_InputImageResolution(ISPSCL_HAL_HANDLE pIspSclHalHnd, int nWidth, int nHeight);

int HalIspScl_YuvPipe_SetIspOutputLineCountInt(ISPSCL_HAL_HANDLE pIspSclHalHnd, int nLine);

int HalIspScl_YuvPipe_ICPASync(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable);

int HalIspScl_YuvPipe_Isp2SclEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable);

int HalIspScl_YuvPipe_InterfaceClkEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable);

#endif
