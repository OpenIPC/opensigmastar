#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_ipu_datatype.h"
#include "ipu_datatype_internal.h"
#include "mi_ipu_datatype_aiisp.h"
#include "mi_ipu_internal_datatype.h"
#include "mi_ipu_impl.h"

MI_S32 MI_IPU_IMPL_InvokeCmdq(MI_U32 u32ChnId, MI_IPU_TensorAddr_t *pstTensor, MI_U32 u32PipeId, MI_IPU_FRAME_TYPE_e eFrameType,
                              MI_BOOL bRingMode, MI_IPU_AiIspRingParam_t *pstRingParam, void *pCmdqInterface);
MI_S32 MI_IPU_IMPL_WaitDoneCmdq(void *pCmdqInterface);
MI_S32 MI_IPU_IMPL_GetStatus(void);
MI_S32 MI_IPU_IMPL_Reset(void);
MI_S32 MI_IPU_IMPL_GetAiIspRingDesc(MI_U32 u32ChnId, MI_IPU_AiIspRingDesc_t *pstDesc);
MI_S32 MI_IPU_IMPL_AiIspRingRxConfig(MI_U32 u32ChnId, MI_U32 u32PipeId, MI_IPU_RXCHN_e eRxChnId, MI_IPU_AiIspRingChnParam_t *pstRxParam,
                                     void *pCmdqInterface);
MI_S32 MI_IPU_IMPL_GetSkipFrameInfo(MI_U32 u32ChnId, MI_U32 u32PipeId, MI_IPU_AiIspRingSkipFrameInfo_t *pstSkipFrameInfo);
MI_S32 MI_IPU_IMPL_ClearSkipFrameInfo(MI_U32 u32ChnId, MI_U32 u32PipeId);
MI_S32 MI_IPU_IMPL_ForceFirstFrame(MI_U32 u32ChnId, MI_U32 u32PipeId, MI_U32 u32FrameIndex);
MI_S32 MI_IPU_IMPL_SetBackPressureBypass(MI_IPU_RINGCHN_e eRingChnId, MI_BOOL bEnableBypass, void *pCmdqInterface, MI_BOOL bUseCmdq);
MI_S32 MI_IPU_IMPL_RegisterOvHandleFunc(IpuOverFlowHandleFunc pOverFlowFunc);
MI_S32 MI_IPU_IMPL_GetAiispGeneralTensorInfo(MI_U32 u32ChnId, MI_IPU_AiIspGeneralTensorInfo_t *pstTensorInfo, MI_BOOL bOutTensor,
                                             MI_U32 u32TensorIdx);

static MI_IPU_Aiisp_Callback_t g_stAiispCallBackFn = {
    MI_IPU_IMPL_InvokeCmdq,
    MI_IPU_IMPL_WaitDoneCmdq,
    MI_IPU_IMPL_GetStatus,
    MI_IPU_IMPL_Reset,
    MI_IPU_IMPL_GetAiIspRingDesc,
    MI_IPU_IMPL_AiIspRingRxConfig,
    MI_IPU_IMPL_GetSkipFrameInfo,
    MI_IPU_IMPL_ClearSkipFrameInfo,
    MI_IPU_IMPL_ForceFirstFrame,
    MI_IPU_IMPL_SetBackPressureBypass,
    MI_IPU_IMPL_RegisterOvHandleFunc,
    MI_IPU_IMPL_GetAiispGeneralTensorInfo,
};

void *MI_IPU_GetInternalApis(void)
{
    return &g_stAiispCallBackFn;
}
