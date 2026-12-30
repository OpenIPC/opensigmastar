#ifndef _MI_SYS_MODPARAM_H_
#define _MI_SYS_MODPARAM_H_

#include "mi_common_datatype.h"

struct MI_SYS_ModParam_s
{
    MI_BOOL bEnableMmu;
    int entrySize;
    MI_BOOL debugMmu;
    int gMmuStartPfn;
    char config_ini_path[64];
    MI_BOOL g_bEnableMmuPool;
    int cmdQBufSize;
    MI_BOOL cmdQUsingMma;
    MI_BOOL bEnableCmdqReset;
    char mmu_vpa_length[12];
    char default_config_path[64];
    MI_BOOL g_bEnableMiuProtect;
    int g_MmuDebugPageMode;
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
