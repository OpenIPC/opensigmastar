#ifndef _IMPL_ISP_HAL_COMMON_IFORD_HAL_CLKPAD_H_
#define _IMPL_ISP_HAL_COMMON_IFORD_HAL_CLKPAD_H_

#include "ms_platform.h"

typedef enum
{
    E_CLKGEN_ID_ISP_IMG = 0,
    E_CLKGEN_ID_SR0_MCLK = 1,
    E_CLKGEN_ID_SR1_MCLK = 2,
} ClkgenId_e;

int HalClkgenGetFreq(u32 nDevId, ClkgenId_e nId, u32 *pFreq, u8 *pEn);

u32 HalIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx);

#endif
