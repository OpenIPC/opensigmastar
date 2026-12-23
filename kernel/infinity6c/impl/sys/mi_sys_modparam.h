#ifndef _IMPL_SYS_MI_SYS_MODPARAM_H_
#define _IMPL_SYS_MI_SYS_MODPARAM_H_

#include <linux/types.h>

struct MI_SYS_ModParam_s
{
    bool bEnableMmu;
    int entrySize;
    bool debugMmu;
    int gMmuStartPfn;
    char config_ini_path[64];
    int cmdQBufSize;
    bool bEnableCmdqReset;
    char mmu_vpa_length[12];
    char default_config_path[64];
    bool g_bEnableMiuProtect;
    int g_memAllocAlignSize;
};

typedef struct MI_SYS_ModParam_s MI_SYS_ModParam_t;

extern MI_SYS_ModParam_t gstMiSysModParam;

#endif
