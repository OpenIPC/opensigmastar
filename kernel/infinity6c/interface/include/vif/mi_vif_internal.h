#ifndef _INTERFACE_INCLUDE_VIF_MI_VIF_INTERNAL_H_
#define _INTERFACE_INCLUDE_VIF_MI_VIF_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"

MI_BOOL mi_vif_InputMask(MI_U32 u32VifDevId, MI_BOOL bMask);

MI_S32 mi_vif_SwitchSnr(MI_VIF_SNRPad_e ePadId, MI_U32 u32BindDevId, MI_SYS_PixelFormat_e eSensorPixFormat, MI_SYS_WindowSize_t stSensorRes);

MI_S32 mi_vif_GetSwitchSnrId(MI_U32 u32BindDevId, MI_VIF_SNRPad_e *pePadId);

#endif
