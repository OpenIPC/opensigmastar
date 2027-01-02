#ifndef _IMPL_VENC_HAL_COMMON_HAL_COMMON_INC_HAL_MATH_H_
#define _IMPL_VENC_HAL_COMMON_HAL_COMMON_INC_HAL_MATH_H_

#include "mhve_def.h"

int HalVcodecMathIntMin(int s32A, int s32B);

int HalVcodecMathIntMax(int s32A, int s32B);

int HalVcodecMathIntAbs(int s32A);

int HalVcodecMathIntClip3(int s32Low, int s32High, int s32Value);

uint32 HalVcodecMathUintMin(uint32 u32A, uint32 u32B);

uint32 HalVcodecMathUintMax(uint32 u32A, uint32 u32B);

uint32 HalVcodecMathUintClip3(uint32 u32Low, uint32 u32High, uint32 u32Value);

int32 HalVcodecMathCeilLog2(uint32 x);
int HalVcodecMathIntClip3(int s32Low, int s32High, int s32Value);
uint32 HalVcodecMathUintMin(uint32 u32A, uint32 u32B);

#endif
