#ifndef _MI_DEBUG_DISP_H_
#define _MI_DEBUG_DISP_H_

typedef struct MI_DISP_IMPL_ModRefOpsParam_s MI_DISP_IMPL_ModRefOpsParam_t;
typedef struct MI_DISP_IMPL_PerfStatInfo_s MI_DISP_IMPL_PerfStatInfo_t;

#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"

extern MI_DISP_IMPL_ModRefOpsParam_t **g_ppstDispModRefOpsParam;

const char *MI_DISP_DEBUG_PixelName(MI_SYS_PixelFormat_e ePixel);

const char *MI_DISP_DEBUG_CompressName(MI_SYS_CompressMode_e eMode);

void MI_DISP_DEBUG_PrintPerf(mi_sys_DebugHandle_t handle, const MI_DISP_IMPL_PerfStatInfo_t *pstPerf);

#endif
