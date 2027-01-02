#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "mi_vpe_ldc_internal.h"

mi_sys_TaskPrepareRes_e mi_ldc_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

mi_sys_TaskStatus_e mi_ldc_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_RUNING;
}

MI_S32 mi_ldc_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    return MI_SUCCESS;
}

mi_sys_TaskStatus_e mi_ldc_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    return E_MI_SYS_TASK_RUNING;
}

mi_sys_TaskStatus_e mi_ldc_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_RUNING;
}

mi_sys_TaskStatus_e mi_ldc_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    return E_MI_SYS_TASK_RUNING;
}

mi_sys_TaskStatus_e mi_ldc_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_RUNING;
}

MI_S32 mi_ldc_CreateOneChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_DestroyOneChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pCfgViraddr, MI_U32 u32Size)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_RegisterIsrCallBk(LDC_ISR_CALLBK_FUNC LdcIsrCallBk)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_ShowProcfs(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 mi_ldc_GetInputRect(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_WindowRect_t *pstSrcRect)
{
    return MI_SUCCESS;
}

MI_S32 mi_Ldc_ProcDumpViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_SUCCESS;
}
