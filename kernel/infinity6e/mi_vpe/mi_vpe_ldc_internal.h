#ifndef _MI_VPE_LDC_INTERNAL_H_
#define _MI_VPE_LDC_INTERNAL_H_

#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_internal.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vpe_datatype.h"

struct MHAL_CMDQ_CmdqInterface_s;

mi_sys_TaskPrepareRes_e mi_ldc_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);

mi_sys_TaskStatus_e mi_ldc_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 mi_ldc_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData);

mi_sys_TaskStatus_e mi_ldc_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);

mi_sys_TaskStatus_e mi_ldc_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);

mi_sys_TaskStatus_e mi_ldc_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData);

mi_sys_TaskStatus_e mi_ldc_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 mi_ldc_CreateOneChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_VPE_LdcAttr_t *pstLdcAttr, MI_LDC_ChnParam_t *pstLdcParam);

MI_S32 mi_ldc_GetChannelParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstLdcParam);

MI_S32 mi_ldc_DestroyOneChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 mi_ldc_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 mi_ldc_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 mi_ldc_RegisterIsrCallBk(LDC_ISR_CALLBK_FUNC LdcIsrCallBk);

MI_S32 mi_ldc_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pCfgViraddr, MI_U32 u32Size);

MI_S32 mi_ldc_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_VPE_LdcAttr_t *pstLdcAttr, MI_LDC_ChnParam_t *pstLdcParam);

MI_S32 mi_ldc_SetBatchViewConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_Config_t *pCfg, MI_U32 u32CfgNum);

MI_S32 mi_ldc_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr);

MI_S32 mi_ldc_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr);

MI_S32 mi_ldc_ShowProcfs(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);

MI_S32 mi_ldc_GetInputRect(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_WindowRect_t *pstSrcRect);

MI_S32 mi_Ldc_ProcLdcBinDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_S32 mi_Ldc_ProcDumpViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

#endif
