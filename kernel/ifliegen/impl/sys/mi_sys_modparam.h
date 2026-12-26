#ifndef _MI_SYS_MODPARAM_H_
#define _MI_SYS_MODPARAM_H_

typedef struct MI_SYS_MODPARAM_Attr_s MI_SYS_MODPARAM_Attr_t;

#include "mi_common_datatype.h"

struct MI_SYS_MODPARAM_Attr_s
{
    MI_S32 s32CmdQBufSize;
    MI_U8 au8DefaultConfigPath[64];
    MI_BOOL bEnableMiuProtect;
    MI_BOOL bEnableRtpm;
    MI_U8 au8PowerDomainJsonPath[64];
    MI_U32 u32MemAllocAlignSize;
    MI_U32 u32CmdqTimeout;
};

typedef struct MI_SYS_MODPARAM_Attr_s MI_SYS_MODPARAM_Attr_t;

extern MI_SYS_MODPARAM_Attr_t g_stMiSysModParam;

void MI_SYS_MODPARAM_Init(void);

#endif
