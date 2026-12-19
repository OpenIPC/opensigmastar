#ifndef _CHIP_COMMON_ISPSCL_HAL_MERCURY6_PUB_HAL_ISPSCL_INTERRUPT_H_
#define _CHIP_COMMON_ISPSCL_HAL_MERCURY6_PUB_HAL_ISPSCL_INTERRUPT_H_

#include "cam_os_wrapper.h"
#include "hal_ispscl.h"

typedef enum
{
    ISPSCL_INT_WDMA0_DONE = 0,
    ISPSCL_INT_WDMA1_DONE = 1,
    ISPSCL_INT_WDMA2_DONE = 2,
    ISPSCL_INT_WDMA3_DONE = 3,
    ISPSCL_INT_WDMA4_DONE = 4,
    ISPSCL_INT_WDMA5_DONE = 5,
    ISPSCL_INT_WDMA6_DONE = 6,
    ISPSCL_INT_WDMA7_DONE = 7,
    ISPSCL_INT_WDMA8_DONE = 8,
    ISPSCL_INT_WDMA9_DONE = 9,
    ISPSCL_INT_WDMA10_DONE = 10,
    ISPSCL_INT_WDMA11_DONE = 11,
    ISPSCL_INT_WDMA12_DONE = 12,
    ISPSCL_INT_WDMA13_DONE = 13,
    ISPSCL_INT_WDMA14_DONE = 14,
    ISPSCL_INT_WDMA15_DONE = 15,
    ISPSCL_INT_MAX = 16,
} ISPSCL_INT_STATUS;

typedef struct
{
    unsigned int nIspSclIntCnt[16];
    unsigned int nIspSclInt2Cnt[16];
    unsigned int nIspSclInt3Cnt[16];
    unsigned int nIspSclInt4Cnt[16];
    unsigned int nIspSclInt5Cnt[16];
    unsigned int nIspSclInt6Cnt[16];
} IspSclIntStatisCnt_t;

void HalIspScl_EnableInt(ISPSCL_HAL_HANDLE pIspSclHalHnd);

u32 HalIspScl_Isr(ISPSCL_HAL_HANDLE pIspSclHalHnd, u32 *pu32IspSclIsrParamWQ);

#endif
