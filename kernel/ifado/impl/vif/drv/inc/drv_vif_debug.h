#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_DEBUG_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_DEBUG_H_

#include "cam_os_wrapper.h"

u64 DRV_VIF_GetUsTimeStamp(void);

s32 DRV_VIF_ShowInfo(u32 ch, void *m);

void DRV_VIF_DebugInterface(const char *pCmdStr);

s32 DRV_VIF_DebugHWReset(u32 ch);

#endif
