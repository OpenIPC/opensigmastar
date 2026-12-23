#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_COMMON_INC_HAL_MATH_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_COMMON_INC_HAL_MATH_H_

#include "mhve_def.h"

int HalVcodecMathIntMin(int s32A, int s32B);

int HalVcodecMathIntMax(int s32A, int s32B);

int HalVcodecMathIntClip3(int s32Low, int s32High, int s32Value);

uint32 HalVcodecMathUintClip3(uint32 u32Low, uint32 u32High, uint32 u32Value);

#endif
