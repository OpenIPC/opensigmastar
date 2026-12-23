#ifndef _INTERFACE_INCLUDE_RGN_MI_RGN_INTERNAL_H_
#define _INTERFACE_INCLUDE_RGN_MI_RGN_INTERNAL_H_

#include "../../../mhal/include/common/mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"

MI_S32 mi_rgn_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf, mi_rgn_PathContext_t *pstCtx);

MI_S32 mi_rgn_NotifyFrameDone(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_PathContext_t *pstCtx);

MI_S32 mi_rgn_Online(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf);

MI_S32 mi_rgn_Offline(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf);

MI_S32 mi_rgn_CloseGwin(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdInf);

MI_U32 mi_rgn_GetCmdqSize(mi_rgn_ProcessSourceType_e eType);

#endif
