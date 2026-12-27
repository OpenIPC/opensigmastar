#ifndef _MI_DEBUG_VENC_H_
#define _MI_DEBUG_VENC_H_

typedef struct MI_VENC_DEBUG_ModuleParam_s MI_VENC_DEBUG_ModuleParam_t;
typedef struct MI_VENC_DEBUG_DbgFsGlobalInfo_s MI_VENC_IMPL_DbgFsGlobalInfo_t;
typedef struct mi_sys_ModuleDevProcfsOps_s mi_sys_ModuleDevProcfsOps_t;

#include "mi_venc_debug.h"

extern MI_VENC_IMPL_DbgFsGlobalInfo_t g_stDbgFsGlobal;

extern MI_VENC_DEBUG_ModuleParam_t **g_ppstVencModuleParam;

extern mi_sys_ModuleDevProcfsOps_t *gp_pstVencDevProcfsOps;

#endif
