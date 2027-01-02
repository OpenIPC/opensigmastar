#ifndef _CHIP_COMMON_ISP_HAL_INFINITY6E_INC_HAL_CLKPAD_H_
#define _CHIP_COMMON_ISP_HAL_INFINITY6E_INC_HAL_CLKPAD_H_

#include "cam_os_wrapper.h"

typedef enum
{
    CLKGEN_ID_ISP_IMG = 0,
    CLKGEN_ID_SR0_MCLK = 1,
    CLKGEN_ID_SR1_MCLK = 2,
} ClkgenId_e;

int HalClkgenGetFreq(ClkgenId_e nId, u32 *pFreq, u8 *pEn);

int HalIspClkgenToId(u32 u32SetFreq);

void HalIspSetClockRate(u32 u32Clk);

u32 HalIspGetDefaultClock(u32 *pu32DefClkIdx);

u32 HalIspGetClockRateByIdx(u32 u32Idx);

u32 HalIspGetSupportClockNum(void);

#endif
