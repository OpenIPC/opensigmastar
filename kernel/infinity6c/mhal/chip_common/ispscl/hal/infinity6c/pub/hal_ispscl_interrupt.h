#ifndef _MHAL_CHIP_COMMON_ISPSCL_HAL_INFINITY6C_PUB_HAL_ISPSCL_INTERRUPT_H_
#define _MHAL_CHIP_COMMON_ISPSCL_HAL_INFINITY6C_PUB_HAL_ISPSCL_INTERRUPT_H_

#include "../../../common/drv_ispscl_general.h"
#include "cam_os_wrapper.h"
#include "hal_ispscl.h"

typedef struct
{
    unsigned int nIspSclIntCnt[6];
    unsigned int nIspSclInt2Cnt[6];
    unsigned int nIspSclInt6Cnt[6];
} IspSclIntStatisCnt_t;

void HalIspSclEnableInt(ISPSCL_HAL_HANDLE pIspSclHalHnd);

s32 HalIspSclIsr(u32 nDevId, ISPSCL_HAL_HANDLE pIspSclHalHnd, u32 *pu32IspSclIsrParamWQ, ISPSCL_Int_Result_t *pstIspSclIntResultWQ);

#endif
