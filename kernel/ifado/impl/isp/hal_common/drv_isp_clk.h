#ifndef _IMPL_ISP_HAL_COMMON_DRV_ISP_CLK_H_
#define _IMPL_ISP_HAL_COMMON_DRV_ISP_CLK_H_

#include "cam_os_wrapper.h"

u8 DRV_ISP_CLK_ClkOnOff(u32 u32ClkNode, u8 u8En);

u8 DRV_ISP_CLK_SetRate(u32 u32ClkNode, u32 u32Rate);

u32 DRV_ISP_CLK_GetPreClkRate(void);

#endif
