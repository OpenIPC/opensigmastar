#ifndef _IMPL_SENSOR_MI_INC_MI_SENSOR_DEBUG_H_
#define _IMPL_SENSOR_MI_INC_MI_SENSOR_DEBUG_H_

#include "mi_common_datatype.h"

MI_S32 MI_SENSOR_DEBUG_SetCsiClk(MI_U32 u32Id, MI_U32 u32ClkRate);

MI_S32 MI_SENSOR_DEBUG_GetCsiClk(MI_U32 u32Id, MI_U32 *pu32ClkRate, void *m);

MI_U32 MI_SENSOR_DEBUG_GetCsiClkRateByIdx(MI_U32 u32Id, MI_U32 idx);

MI_U32 MI_SENSOR_DEBUG_GetCsiClkDfs(MI_U32 u32Id, MI_U8 *u8ExtClkNumerator, MI_U8 *u8ExtClkDenominator);

MI_S32 MI_SENSOR_DEBUG_SetCsiDbgMask(MI_U32 u32SnrPad, MI_U32 u32Mask);

MI_S32 MI_SENSOR_DEBUG_GetCsiDbgMask(void *m);

MI_S32 MI_SENSOR_DEBUG_SetCsiRptMask(MI_U32 u32SnrPad, MI_U32 u32Mask);

MI_S32 MI_SENSOR_DEBUG_GetCsiRptMask(void *m);

MI_S32 MI_SENSOR_DEBUG_SetCsiInts(MI_U32 u32CsiIntEn);

MI_S32 MI_SENSOR_DEBUG_GetCsiInts(void *m);

MI_S32 MI_SENSOR_DEBUG_SetCsiInfo(MI_U32 u32CsiInfoEn);

MI_S32 MI_SENSOR_DEBUG_GetCsiInfo(void *m);

MI_S32 MI_SENSOR_DEBUG_GetSensorInfo(void *m);

MI_S32 MI_SENSOR_DEBUG_IrControl(MI_U32 u32SnrPad, void *m);

#endif
