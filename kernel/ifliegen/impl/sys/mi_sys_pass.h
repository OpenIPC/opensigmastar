#ifndef _MI_SYS_PASS_H_
#define _MI_SYS_PASS_H_

typedef struct MI_SYS_BUF_Ref_s MI_SYS_BUF_Ref_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_SYS_IMPL_ChnPass_s MI_SYS_IMPL_ChnPass_t;
typedef struct MI_SYS_IMPL_DevPassRTInfo_s MI_SYS_IMPL_DevPassRTInfo_t;
typedef struct MI_SYS_IMPL_DevPass_s MI_SYS_IMPL_DevPass_t;
typedef struct MI_SYS_IMPL_InputPort_s MI_SYS_IMPL_InputPort_t;
typedef struct MI_SYS_IMPL_InternalChnInputTaskInfo_s MI_SYS_IMPL_InternalChnInputTaskInfo_t;
typedef struct MI_SYS_IMPL_OutputPort_s MI_SYS_IMPL_OutputPort_t;

#include "mi_common_datatype.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"

MI_S32 MI_SYS_PASS_EnqueueBufToInputPort(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_BUF_Ref_t *pstBufRef, MI_SYS_IMPL_InputPort_t *pstCurInputPort, MI_SYS_IMPL_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject);

MI_BOOL MI_SYS_PASS_KickOffSyncInferencedDevPassInputBufs(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);

void MI_SYS_PASS_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId, MI_BOOL bForceWakeup);

void MI_SYS_PASS_NotifyWakeupForceCheck(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId, MI_S16 s16ChnId);

void MI_SYS_PASS_DequeueInputOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass);

void MI_SYS_PASS_FinishOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);

MI_U32 MI_SYS_PASS_GetCurWorkingFifoInputQueueCnt(MI_SYS_IMPL_InputPort_t *pstInputPort);

MI_U32 MI_SYS_PASS_GetWorkingInputTaskCnt(MI_SYS_IMPL_InputPort_t *pstInputPort);

MI_U32 MI_SYS_PASS_GetLazzyRewindInputTaskCnt(MI_SYS_IMPL_InputPort_t *pstInputPort);

MI_U32 MI_SYS_PASS_GetWorkingOutputTaskCnt(MI_SYS_IMPL_OutputPort_t *pstOutputPort);

MI_U32 MI_SYS_PASS_GetFinishedOutputTaskCnt(MI_SYS_IMPL_OutputPort_t *pstOutputPort);

MI_SYS_BUF_Ref_t *MI_SYS_PASS_AllocBufDefaultPolicy(struct MI_SYS_IMPL_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, ON_BUF_REF_REL_FUNC onRelCB, void *pCBData, MI_U8 *buf_name);

void MI_SYS_PASS_SetBufClearFlag(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_BOOL bClear);

void MI_SYS_PASS_RescursivelyResetDropInputOutputTasks(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_ChnPass_t *pstChnPass);

MI_BOOL MI_SYS_PASS_IsOutputPortEnabled(MI_SYS_IMPL_OutputPort_t *pstOutputPort);

MI_BOOL MI_SYS_PASS_IsInputPortEnabled(MI_SYS_IMPL_InputPort_t *pstInputPort);

MI_SYS_IMPL_InputPort_t *MI_SYS_PASS_GetInputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);

MI_SYS_IMPL_OutputPort_t *MI_SYS_PASS_GetOutputPortByIdInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId);

MI_S32 MI_SYS_PASS_FinishAndReleaseInputTask(MI_SYS_IMPL_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_TaskStatus_e eTaskStatus);

void MI_SYS_PASS_Init(void);

void MI_SYS_PASS_Exit(void);

#endif
