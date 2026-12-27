#ifndef _HAL_MATH_H_
#define _HAL_MATH_H_


#include "mhve_def.h"

int HAL_MATH_IntMin(int s32A, int s32B);

int HAL_MATH_IntMax(int s32A, int s32B);

int HAL_MATH_IntClip3(int s32Low, int s32High, int s32Value);

uint32 HAL_MATH_UintMin(uint32 u32A, uint32 u32B);

uint32 HAL_MATH_UintMax(uint32 u32A, uint32 u32B);

uint32 HAL_MATH_UintClip3(uint32 u32Low, uint32 u32High, uint32 u32Value);

#endif
