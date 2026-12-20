#ifndef _CHIP_COMMON_DIVP_DRV_INC_V02_DRV_DIVP_OS_H_
#define _CHIP_COMMON_DIVP_DRV_INC_V02_DRV_DIVP_OS_H_

#include "../../../../../include/common/mhal_common.h"

void DRV_DIVP_OS_Init(void);

void DRV_DIVP_OS_DeInit(void);

MS_BOOL DRV_DIVP_OS_ClkOn(void);

MS_BOOL DRV_DIVP_OS_ClkOff(void);

MS_BOOL DRV_DIVP_OS_GetIrqNum(MS_U32 *pu32IrqNum);

#endif
