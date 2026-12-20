#ifndef _CHIP_COMMON_VCODEC_HAL_COMMON_INC_HAL_MATH_H_
#define _CHIP_COMMON_VCODEC_HAL_COMMON_INC_HAL_MATH_H_

#include "../../m6/common/inc/mhve_def.h"

int iAbs(int a);

int iClip3(int low, int high, int x);

uint32 uClip3(uint32 low, uint32 high, uint32 x);

#endif
