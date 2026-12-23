#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_HAL_ISPSCL_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_HAL_ISPSCL_VIF_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_VIF_ISPSCL_REALTIMEMODE = 0,
    E_VIF_ISPSCL_FRAMEMODE = 1,
} VifIspsclRuningMode_e;

int HalVifIspsclYuv2BSetRunningMode(u32 u32Pipe, VifIspsclRuningMode_e mode);

int HalVifIspsclYuvRealTimePipeSettle(u32 u32Pipe, u32 nInWidth, u32 nInHeight, u8 bEn);

#endif
