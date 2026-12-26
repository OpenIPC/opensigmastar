#ifndef _MI_DEBUG_SYS_H_
#define _MI_DEBUG_SYS_H_

typedef struct MI_SYS_COMMON_ModRefDbgParam_s MI_SYS_COMMON_ModRefDbgParam_t;
typedef struct MI_SYS_FRC_Debug_s MI_SYS_FRC_Debug_t;

#include "mi_sys_frc.h"

void MI_SYS_ShowAllTask(void);

extern MI_SYS_COMMON_ModRefDbgParam_t *g_pstSysModRefDbgParam;

extern MI_SYS_FRC_Debug_t g_stDebugFrc;

#endif
