#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_INC_HAL_CLKPAD_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_INC_HAL_CLKPAD_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_CLKGEN_ID_ISP_IMG = 0,
    E_CLKGEN_ID_SR0_MCLK = 1,
    E_CLKGEN_ID_SR1_MCLK = 2,
} ClkgenId_e;

int HalClkgenGetFreq(u32 nDevId, ClkgenId_e nId, u32 *pFreq, u8 *pEn);

int HalIspClkgenToId(u32 nDevId, u32 u32SetFreq);

void HalIspSetClockRate(u32 nDevId, u32 u32Clk);

u32 HalIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx);

u32 HalIspGetClockRateByIdx(u32 nDevId, u32 u32Idx);

u32 HalIspGetSupportClockNum(u32 nDevId);

#endif
