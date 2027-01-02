#ifndef _IMPL_LDC_MI_LDC_DIS_H_
#define _IMPL_LDC_MI_LDC_DIS_H_

#include "mi_ldc_modparam.h"
#include "include/mi_ldc_share_datatype.h"
#include "sys/mi_sys_internal.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_impl_datatype.h"

struct MHAL_CMDQ_CmdqInterface_s;

MI_S32 MI_LDC_DIS_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, const MI_LDC_IMPL_DevInfo_t *const pstLdcDevInfo);

MI_S32 MI_LDC_DIS_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 MI_LDC_DIS_Process(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_ldc_DisEventData_t *pstDisData);

void MI_LDC_DIS_SetTSMRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_BOOL bStart);

void MI_LDC_DIS_WaitTaskDone(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_DEV ldcDevId);

MI_S32 MI_LDC_DIS_ResetHw(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes);

MI_LDC_IMPL_TaskStatus_e MI_LDC_DIS_CheckHwDone(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, MI_U16 u16CheckFence, MI_U16 u16DoneFence);

MI_LDC_IMPL_TaskStatus_e MI_LDC_DIS_CheckAlgoDone(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, MI_U16 u16CheckFence, MI_U16 u16DoneFence, MI_S8 s8CurRdSeqNum);

MI_S32 MI_LDC_DIS_GetHwExpInfo(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes);

void MI_LDC_DIS_InitDbgOps(MI_LDC_IMPL_DisDbgOps_t *pstDisDbgOps) __attribute__((weak));

static inline MI_U32 MI_LDC_DIS_NeedCmdqSize(void)
{
    return g_stModParam.au32CmdqBuffSize[0];
}

#endif
