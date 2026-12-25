#ifndef _MI_SYS_MODPARAM_H_
#define _MI_SYS_MODPARAM_H_

#include "mi_common_datatype.h"

struct MI_SYS_ModParam_s
{
    char config_ini_path[64];
    int cmdQBufSize;
    MI_BOOL bEnableCmdqReset;
    char default_config_path[64];
    MI_BOOL g_bEnableMiuProtect;
    MI_BOOL g_bEnableRtpm;
    char g_PowerDomainJsonPath[64];
    int g_memAllocAlignSize;
    MI_BOOL g_bEnableMiuPanic;
    MI_U32 u32CmdqTimeout;
};

typedef struct MI_SYS_ModParam_s MI_SYS_ModParam_t;

extern MI_SYS_ModParam_t gstMiSysModParam;

void MI_SYS_ModParam_Init(void);

#endif
