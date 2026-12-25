#ifndef _IMPL_RGN_MI_RGN_MFF_H_
#define _IMPL_RGN_MI_RGN_MFF_H_

#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_pass.h"

struct MI_RGN_MFF_Ops_s
{
    MI_S32 (*fpWindowUpdate)(MI_RGN_COMMON_ChnPortHeadData_t *, MI_RGN_PASS_BufToRefCntListData_t *, mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpWindowDone)(MI_RGN_COMMON_ChnPortHeadData_t *, MI_RGN_PASS_BufToRefCntListData_t *, mi_rgn_ProcessCmdInfo_t *);
    MI_S32 (*fpWindowCreate)(MI_RGN_COMMON_ChnPortHeadData_t *, MI_RGN_COMBINE_ChnPortListData_t *, MI_RGN_ChnPortParam_t *);
    void (*fpDisableHalAll)(MI_RGN_COMMON_MffInfo_t *, MHAL_RGN_TargetType_e, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpBufDeinit)(MI_RGN_COMMON_MffInfo_t *);
    MI_S32 (*fpPassDeinit)(MI_RGN_COMMON_MffInfo_t *, mi_rgn_ProcessCmdInfo_t *);
};

typedef struct MI_RGN_MFF_Ops_s MI_RGN_MFF_Ops_t;

void MI_RGN_MFF_SetEnv(MI_RGN_MFF_Ops_t *pstOps);

#endif
