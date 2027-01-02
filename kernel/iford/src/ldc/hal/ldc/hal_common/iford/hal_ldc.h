#ifndef _IMPL_LDC_HAL_LDC_HAL_COMMON_IFORD_HAL_LDC_H_
#define _IMPL_LDC_HAL_LDC_HAL_COMMON_IFORD_HAL_LDC_H_

#include "mi_common_datatype.h"

MI_U32 HalLdcInitModule(MI_U32 u32DevId, MI_U32 u32WorkMode);

MI_U32 HalLdcUnInitModule(MI_U32 u32DevId);

MI_U32 HalLdcSetFrameAttr(MI_U32 u32DevId, MI_U32 u32WorkMode, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen);

MI_U32 HalLdcSetWdmaAttr(MI_U32 u32DevId, MI_U32 u32WorkMode, void *pAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen);

MI_U32 HalLdcTrigDeWrap(MI_U32 u32DevId, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen);

MI_U32 HalLdcGetCurExecInstId(MI_U32 u32DevId);

MI_U32 HalLdcIsr(MI_U32 u32DevId, MI_U32 u32WorkMode);

MI_U32 HalLdcResetModule(MI_U32 u32DevId);

MI_U32 HalLdcGetCycle(MI_U32 u32DevId);

#endif
