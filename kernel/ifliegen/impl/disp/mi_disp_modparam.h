#ifndef _MI_DISP_MODPARAM_H_
#define _MI_DISP_MODPARAM_H_

typedef struct MI_DISP_MODPARAM_ModeInfo_s MI_DISP_MODPARAM_ModeInfo_t;

#include "mi_common_datatype.h"

struct MI_DISP_MODPARAM_ModeInfo_s
{
    MI_S32 s32ThreadPriority;
    MI_U64 u64CpuMaskAffinity;
    MI_S32 s32InBufExtraSize;
    char szDebugFilePath[128];
    MI_U32 au32LayerTraceLevel[16];
    MI_U32 au32WbcTraceLevel[1];
    MI_S32 s32WbcThreadPriority;
};

typedef struct MI_DISP_MODPARAM_ModeInfo_s MI_DISP_MODPARAM_ModeInfo_t;

MI_S32 MI_DISP_MODPARAM_Init(void);

MI_S32 MI_DISP_MODPARAM_DeInit(void);

#endif
