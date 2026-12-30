#ifndef _MI_LDC_INTERNAL_H_
#define _MI_LDC_INTERNAL_H_

#include "mi_common_datatype.h"

struct MHAL_CMDQ_CmdqInterface_s;

typedef void (*LDC_ISR_CALLBK_FUNC)(MI_BOOL);

MI_S32 MI_LDC_Internal_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_Internal_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_RegisterLdcIsrCallBk(LDC_ISR_CALLBK_FUNC LdcIsrCallBk);

mi_sys_TaskPrepareRes_e _MI_LDC_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);

mi_sys_TaskStatus_e _MI_LDC_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 _MI_LDC_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData);

mi_sys_TaskStatus_e _MI_LDC_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);

mi_sys_TaskStatus_e _MI_LDC_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);

mi_sys_TaskStatus_e _MI_LDC_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData);

mi_sys_TaskStatus_e _MI_LDC_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 _MI_Ldc_ProcOnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);

MI_S32 _MI_Ldc_ProcOnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);

MI_S32 _MI_Ldc_ProcOnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);

MI_S32 _MI_Ldc_ProcOnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);

MI_S32 _MI_Ldc_ProcDumpViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_S32 MI_LDC_IMPL_GetInputRect(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_WindowRect_t *pstSrcRect);

MI_S32 MI_LDC_IMPL_CreateDevice(MI_LDC_DEV devId);

MI_S32 MI_LDC_IMPL_DestroyDevice(MI_LDC_DEV devId);

MI_S32 MI_LDC_IMPL_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_CreateDevice_External(MI_LDC_DEV devId);

MI_S32 MI_LDC_IMPL_DestroyDevice_External(MI_LDC_DEV devId);

MI_S32 MI_LDC_IMPL_CreateChannel_External(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr);

MI_S32 MI_LDC_IMPL_DestroyChannel_External(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_StartChannel_External(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_StopChannel_External(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_GetChnAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr);

MI_S32 MI_LDC_IMPL_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstChnParam);

MI_S32 _MI_Ldc_ProcBinDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_S32 MI_LDC_IMPL_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pCfgViraddr, MI_U32 u32ConfigSize);

MI_S32 MI_LDC_IMPL_SetBatchViewConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_Config_t *pstCfg, MI_U32 u32CfgNum);

MI_S32 MI_LDC_IMPL_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr);

MI_S32 MI_LDC_IMPL_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr);

#endif
