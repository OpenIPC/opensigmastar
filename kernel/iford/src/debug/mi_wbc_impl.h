#ifndef _IMPL_DEBUG_MI_WBC_IMPL_H_
#define _IMPL_DEBUG_MI_WBC_IMPL_H_

#include "disp/mi_disp_impl_datatype.h"
#include "mi_common_datatype.h"
#include "../disp/mi_disp_modparam.h"
#include "mi_sys_datatype.h"

struct MI_WBC_IMPL_ModRefOps_s
{
    MI_DISP_IMPL_WbcRes_t *(*GetDevRes)(MI_DISP_DEV);
    MI_S32 (*GetOnputPortBufConfig)(MI_U32, MI_SYS_FrameBufExtraConfig_t *);
    void (*DumpFrame)(MI_SYS_BufInfo_t *, MI_S8 *);
};

typedef struct MI_WBC_IMPL_ModRefOps_s MI_WBC_IMPL_ModRefOps_t;

struct MI_WBC_IMPL_ModRefOpsParam_s
{
    MI_DISP_IMPL_ModRes_t *pstModRes;
    MI_DISP_MODPARAM_ModeInfo_t *pstModuleParam;
    MI_WBC_IMPL_ModRefOps_t stWbcProcfsOps;
};

typedef struct MI_WBC_IMPL_ModRefOpsParam_s MI_WBC_IMPL_ModRefOpsParam_t;

#endif
