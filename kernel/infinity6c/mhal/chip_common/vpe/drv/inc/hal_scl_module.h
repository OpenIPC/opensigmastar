#ifndef _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_MODULE_H_
#define _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_MODULE_H_

#include "mi_common_datatype.h"

void HAL_SCL_MODULE_SetClk(MI_U32 u32ClkId);

void HAL_SCL_MODULE_ClkInit(void);

void HAL_SCL_MODULE_ClkDeinit(void);

#endif
