#ifndef _CHIP_COMMON_LDC_HAL_MERCURY6_PUB_HAL_LDC_H_
#define _CHIP_COMMON_LDC_HAL_MERCURY6_PUB_HAL_LDC_H_

#include "../../common/pub/hal_ldc_def_all.h"

uint32 HAL_LDC_SetBank(uint32 u32LdcBankAddr);

uint32 HAL_LDC_InitModule(void);

uint32 HAL_LDC_UnInitModule(void);

uint32 HAL_LDC_SetFrameAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 HAL_LDC_SetBlockAttrEx(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 HAL_LDC_SetWdmaMiuPriorityAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 HAL_LDC_SetWdmaCscAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 HAL_LDC_SetWdmaAttr(void *pAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 HAL_LDC_TrigDeWrap(void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 HAL_LDC_ReTrigDeWrap(void);

uint32 HAL_LDC_GetFrameFence(uint16 *pu16TrigFence);

uint32 HAL_LDC_GetBlockFence(uint16 *pu16TrigFence, uint16 *pu16DoneFence);

uint32 HAL_LDC_GetCurExecInstId(void);

uint32 HAL_LDC_DumpSram(uint32 u32SramSel, uint32 u32SramIdx, uint32 u32SramBits, uint16 *pu16Data0, uint16 *pu16Data1);

uint32 HAL_LDC_ProbeDebugBus(uint16 *pu16Data0, uint16 *pu16Data1, uint16 *pu16Data2, uint16 *pu16Data3);

uint32 HAL_LDC_ISR(void);

void HAL_LDC_SetClockRate(uint32 u32ClkRate);

void HAL_LDC_SetClockOnOff(uint32 u32ClkOnOff);

void HAL_LDC_SetWorkingClockDiv(uint32 u32ClkDivIdx);

void HAL_LDC_SetIdleClockDiv(uint32 u32ClkDivIdx);

uint32 HAL_LDC_GetDefaultClockRateHz(uint32 u32IsOD, uint32 *pu32DefClkIdx);

uint32 HAL_LDC_GetClockRateByIdx(uint32 u32Idx);

uint32 HAL_LDC_GetSupportClockNum(void);

void HAL_LDC_ShowAllClock(void);

void HAL_LDC_ShowAllClockDiv(void);

#endif
