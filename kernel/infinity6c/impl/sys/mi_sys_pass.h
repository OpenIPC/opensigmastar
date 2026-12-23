#ifndef _IMPL_SYS_MI_SYS_PASS_H_
#define _IMPL_SYS_MI_SYS_PASS_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_common_datatype.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SYS_Pass_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth);

MI_S32 MI_SYS_Pass_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject);

MI_BOOL MI_SYS_Pass_KickOffSyncInferencedDevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);

void MI_SYS_Pass_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId, MI_BOOL bForceWakeup);

void MI_SYS_Pass_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);

void MI_SYS_Pass_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);

MI_U32 MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);

MI_U32 MI_SYS_Pass_GetWorkingInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);

MI_U32 MI_SYS_Pass_GetLazzyRewindInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);

MI_U32 MI_SYS_Pass_GetWorkingOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);

MI_U32 MI_SYS_Pass_GetFinishedOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);

MI_S32 MI_SYS_Pass_DoDirectBufTask(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs);

MI_SYS_Buf_Ref_t *MI_SYS_Pass_AllocBufDefaultPolicy(struct MI_SYS_DevChn_s *pstDevChn, struct MI_SYS_BufConf_s *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, OnBufRefRelFunc onRelCB, void *pCBData, MI_U8 *buf_name);

#endif
