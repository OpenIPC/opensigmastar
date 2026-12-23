#ifndef _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_CLK_H_
#define _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_CLK_H_

#include "mi_common_datatype.h"

struct HAL_SCL_Clk_Config_s
{
    MI_U32 au32ClkRateHz[8];
    MI_U32 u32CurClkIdx;
    MI_U32 u32MaxClkIdx;
};

typedef struct HAL_SCL_Clk_Config_s HAL_SCL_Clk_Config_t;

HAL_SCL_Clk_Config_t *HAL_SCL_CLK_GetClkCfg(void);

#endif
