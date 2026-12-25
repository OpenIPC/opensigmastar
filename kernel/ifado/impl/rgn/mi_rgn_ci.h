#ifndef _IMPL_RGN_MI_RGN_CI_H_
#define _IMPL_RGN_MI_RGN_CI_H_

#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_rgn_common.h"
#include "mi_rgn_pass.h"

struct MI_RGN_CI_Ops_s
{
    MI_S32 (*fpWindowUpdate)(MI_RGN_COMMON_ChnPortHeadData_t *, MI_RGN_PASS_BufToRefCntListData_t *, mi_rgn_ProcessCmdInfo_t *, MHAL_CMDQ_CmdqInterface_t *, MI_BOOL);
    MI_S32 (*fpWindowDone)(MI_RGN_COMMON_ChnPortHeadData_t *, MI_RGN_PASS_BufToRefCntListData_t *, mi_rgn_ProcessCmdInfo_t *);
    void (*fpDisableHalAll)(MI_RGN_COMMON_CiInfo_t *, MHAL_CMDQ_CmdqInterface_t *);
    MI_S32 (*fpBufDeinit)(MI_RGN_COMMON_CiInfo_t *);
    MI_S32 (*fpPassDeinit)(MI_RGN_COMMON_CiInfo_t *, mi_rgn_ProcessCmdInfo_t *);
    void (*fpGetInstance)(mi_rgn_WindowManger_t *);
};

typedef struct MI_RGN_CI_Ops_s MI_RGN_CI_Ops_t;

#endif
