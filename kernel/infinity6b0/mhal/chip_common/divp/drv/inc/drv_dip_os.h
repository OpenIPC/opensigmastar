#ifndef _MHAL_CHIP_COMMON_DIVP_DRV_INC_DRV_DIP_OS_H_
#define _MHAL_CHIP_COMMON_DIVP_DRV_INC_DRV_DIP_OS_H_

#include "../../../../include/common/mhal_common.h"
#include "../../hal/infinity6b0/pub/mhal_dip.h"
#include <linux/types.h>

void DrvDipOsinit(void);

void DrvDipOsDeinit(void);

MS_U16 DrvDIPOsClkOn(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);

MS_U16 DrvDIPOsClkOff(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);

MS_U16 DrvDIPGetIrqNum(MS_U32 *pu32IrqNum);

MS_U32 DrvDIPGetCurTimeUs(void);

void *DrvDipOsMemcpy(void *pstCfg, const void *pstInformCfg, size_t size);

void *DrvDipOsMemset(void *pstCfg, int val, size_t size);

#endif
