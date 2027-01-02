#ifndef _INTERFACE_INCLUDE_IPU_SWDISP_DISPATCH_OFFLINE_H_
#define _INTERFACE_INCLUDE_IPU_SWDISP_DISPATCH_OFFLINE_H_

#include "swdisp_task_datatype.h"

void sgs_swdisp_initOfflineInfo(void *pFuncZone, SGS_U32 u32FuncEntryNum, SGS_U32 u32ParamSize);

EN_SWDISP_FUNC_STATUS sgs_swdisp_dispatchCallbackOffline(SGS_U8 u8CoreId, SGS_U32 u32TaskId);

void sgs_swdisp_deinitOfflineInfo(void);

#endif
