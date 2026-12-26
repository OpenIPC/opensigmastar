#ifndef _MI_IPU_KERNEL_H_
#define _MI_IPU_KERNEL_H_

#include "mi_ipu_datatype_aiisp.h"

typedef struct
{
    MI_S32 (*MI_IPU_IMPL_InvokeCmdq)(MI_U32 u32ChnId, void *pTensor, MI_U32 u32PipeId, MI_S32 s32FrameType, MI_BOOL bRing, void *pRingParam, void *pCmdqInterface);
    MI_S32 (*MI_IPU_IMPL_WaitDoneCmdq)(void *pCmdqInterface);
    MI_S32 (*MI_IPU_IMPL_GetStatus)(void);
    MI_S32 (*MI_IPU_IMPL_Reset)(void);
    MI_S32 (*MI_IPU_IMPL_GetAiIspRingDesc)(MI_U32 u32ChnId, void *pDesc);
    MI_S32 (*MI_IPU_IMPL_AiIspRingRxConfig)(MI_U32 u32ChnId, MI_U32 u32PipeId, MI_U32 u32RingChn, void *pRingChnParam, void *pCmdqInterface);
    MI_S32 (*MI_IPU_IMPL_GetSkipFrameInfo)(MI_U32 u32ChnId, MI_U32 u32PipeId, void *pSkipFrameInfo);
    MI_S32 (*MI_IPU_IMPL_ClearSkipFrameInfo)(MI_U32 u32ChnId, MI_U32 u32PipeId);
    MI_S32 (*MI_IPU_IMPL_ForceFirstFrame)(MI_U32 u32ChnId, MI_U32 u32PipeId, MI_U32 u32FrameIndex);
    MI_S32 (*MI_IPU_IMPL_SetBackPressureBypass)(MI_U32 u32ChnId, MI_U32 u32PipeId, void *pCmdqInterface, MI_BOOL bBypass);
    MI_S32 (*MI_IPU_IMPL_RegisterOvHandleFunc)(void *pHandleFunc);
    MI_S32 (*MI_IPU_IMPL_GetAiispGeneralTensorInfo)(MI_U32 u32ChnId, void *pTensorInfo, MI_BOOL bOutput, MI_U32 u32TensorIdx);
} MI_IPU_InternalApis_t;

MI_IPU_InternalApis_t *MI_IPU_GetInternalApis(void);

#endif
