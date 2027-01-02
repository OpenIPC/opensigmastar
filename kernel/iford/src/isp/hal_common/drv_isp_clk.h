#ifndef _IMPL_ISP_HAL_COMMON_DRV_ISP_CLK_H_
#define _IMPL_ISP_HAL_COMMON_DRV_ISP_CLK_H_

#include "cam_os_wrapper.h"

u8 DRV_ISP_CLK_ClkOnOff(u32 u32ClkNode, u8 u8En);

u8 DRV_ISP_CLK_SetRate(u32 u32ClkNode, u32 u32Rate);

u32 DRV_ISP_CLK_GetPreClkRate(void);
u32 DRV_ISP_CLK_GetClkDfs(u32 nDevId, u32 u32ClkNode, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator);
u32 DRV_ISP_CLK_GetClkRate(u32 nDevId);
u32 DRV_ISP_CLK_GetRateByIdx(u32 nDevId, u32 u32ClkNode, u32 idx);
void DRV_ISP_CLK_SetClkRate(u32 nDevId, u32 clock);
void DRV_ISP_CLK_PreSetClkRate(u32 u32ClockRate);

#endif
