#ifndef _IMPL_ISP_HAL_COMMON_DRV_ISP_CLK_H_
#define _IMPL_ISP_HAL_COMMON_DRV_ISP_CLK_H_

#include "cam_os_wrapper.h"

u8 DRV_ISP_CLK_ClkOnOff(u32 u32ClkNode, u8 u8En);

u8 DRV_ISP_CLK_SetRate(u32 u32ClkNode, u32 u32Rate);

u32 DRV_ISP_CLK_GetPreClkRate(void);

s32 DRV_ISP_CLK_GetNodeIdx(u32 nDevId, u32 u32ClkNode);
u8 _DRV_IS_CLK_SetDefaultSource(void);
u8 DRV_ISP_CLK_Unregister(void);
void DRV_ISP_CLK_Init(u32 nDevId);
u8 DRV_ISP_CLK_EnableAll(void);
u8 DRV_ISP_CLK_DisableAll(void);
void DRV_ISP_CLK_DeInit(void);
void DRV_ISP_CLK_PreSetClkIdx(s32 s32ClockIdx);
s32 DRV_ISP_CLK_GetPreClkIdx(void);
u32 DRV_ISP_CLK_GetClkRate(u32 nDevId);
void DRV_ISP_CLK_SetClkRate(u32 nDevId, u32 clock);

#endif
