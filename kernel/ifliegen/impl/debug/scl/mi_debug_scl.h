#ifndef _MI_DEBUG_SCL_H_
#define _MI_DEBUG_SCL_H_

typedef struct MI_DEBUG_SCL_DumpTask_s MI_DEBUG_SCL_DumpTask_t;
typedef struct MI_SCL_IMPL_ModDbgParams_s MI_SCL_IMPL_ModDbgParams_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_sys_internal_rel.h"

struct MI_DEBUG_SCL_DumpTask_s
{
    struct CamOsListHead_t DumpTaskList;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
};

typedef struct MI_DEBUG_SCL_DumpTask_s MI_DEBUG_SCL_DumpTask_t;

extern MI_SCL_IMPL_ModDbgParams_t **g_pstSclModDbgParam;

extern MI_SYS_DRV_HANDLE g_miSclDeBugHandle;

extern MI_DEBUG_SCL_DumpTask_t *gp_stDbgSclDumpTask;

#endif
