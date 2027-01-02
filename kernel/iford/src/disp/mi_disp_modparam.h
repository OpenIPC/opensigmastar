#ifndef _IMPL_DISP_MI_DISP_MODPARAM_H_
#define _IMPL_DISP_MI_DISP_MODPARAM_H_

#include "mi_common_datatype.h"

struct MI_DISP_MODPARAM_ModeInfo_s
{
    MI_S32 s32ThreadPriority;
    MI_U64 u64CpuMaskAffinity;
    MI_S32 s32InBufExtraSize;
    char szDebugFilePath[128];
    MI_U32 au32LayerTraceLevel[16];
    MI_U32 au32WbcTraceLevel[1];
};

typedef struct MI_DISP_MODPARAM_ModeInfo_s MI_DISP_MODPARAM_ModeInfo_t;

MI_S32 MI_DISP_MODPARAM_Init(void);

#endif
