#ifndef _MHAL_CHIP_COMMON_ISPSCL_HAL_INFINITY6C_PUB_HAL_ISPSCL_H_
#define _MHAL_CHIP_COMMON_ISPSCL_HAL_INFINITY6C_PUB_HAL_ISPSCL_H_

#include "cam_os_wrapper.h"

typedef void *ISPSCL_HAL_HANDLE;

int HalIspSclInit(u32 nDevId, ISPSCL_HAL_HANDLE *pIspSclHalHnd);

int HalIspSclDeinit(u32 nDevId, ISPSCL_HAL_HANDLE pIspSclHalHnd);

int HalIspSclInitReg(ISPSCL_HAL_HANDLE pIspSclHalHnd);

int HalIspSclYuvPipeInputImageResolution(ISPSCL_HAL_HANDLE pIspSclHalHnd, int nWidth, int nHeight);

int HalIspSclYuvPipeSetIspOutputLineCountInt(ISPSCL_HAL_HANDLE pIspSclHalHnd, int nLine);

int HalIspSclYuvPipeIcpAsync(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable);

int HalIspSclYuvPipeIsp2SclEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable);

int HalIspSclYuvPipeInterfaceClkEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable);

#endif
