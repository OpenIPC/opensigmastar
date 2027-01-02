#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_INC_HAL_CLKPAD_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_INC_HAL_CLKPAD_H_


typedef enum
{
    CLKGEN_ID_ISP_IMG = 0,
    CLKGEN_ID_SR0_MCLK = 1,
    CLKGEN_ID_SR1_MCLK = 2,
} ClkgenId_e;

int HalClkgenCtrl(ClkgenId_e nId, unsigned int nFreq, unsigned char nEn);

int HalClkgenGetFreq(ClkgenId_e nId, unsigned int *pFreq, unsigned char *pEn);

int HalIspClkgenToId(unsigned int u32SetFreq);

void HalIspSetClockRate(unsigned int u32Clk);

unsigned int HalIspGetDefaultClock(unsigned int *pu32DefClkIdx);

unsigned int HalIspGetClockRateByIdx(unsigned int u32Idx);

unsigned int HalIspGetSupportClockNum(void);

#endif
