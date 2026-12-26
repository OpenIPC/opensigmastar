#ifndef _MI_SCL_PASS_H_
#define _MI_SCL_PASS_H_


#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "mhal_cmdq.h"
#include "mi_scl_datatype.h"
#include "mi_scl_impl_datatype.h"

MI_SCL_IMPL_DebugfsOps_t *MI_SCL_PASS_GetDebugProcfsOps(void);

MI_U32 MI_SCL_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData);

MI_U32 MI_SCL_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);

MI_U32 MI_SCL_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);

MI_S32 MI_SCL_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData);

MI_S32 MI_SCL_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData);

void MI_SCL_PASS_SetEnqueueMsg(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId, MI_BOOL bEnqueue);

MI_S32 MI_SCL_PASS_GetDropFifoEmptyNode(MI_SCL_IMPL_DropFenceInfo_t *pstSclDropFifo, MI_U8 *pu8NodeId);

void MI_SCL_PASS_PushDropFifo(MI_SCL_IMPL_DropFenceInfo_t *pstSclDropFifo, MI_U8 u8NodeId, MI_U16 u16DropFence);

void MI_SCL_PASS_PopDropFifo(MI_SCL_IMPL_DropFenceInfo_t *pstSclDropFifo, MI_U8 u8NodeId);

MI_S32 MI_SCL_PASS_DvFifoInjecDropFifo(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_U16 u16TaskFence);

MI_S32 MI_SCL_PASS_Lock(MI_U32 devId, MI_U32 chnId);

MI_S32 MI_SCL_PASS_UnLock(MI_U32 devId, MI_U32 chnId);

mi_sys_TaskPrepareRes_e MI_SCL_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);

mi_sys_TaskPrepareRes_e MI_SCL_PASS_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

mi_sys_TaskStatus_e MI_SCL_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 MI_SCL_PASS_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

mi_sys_TaskStatus_e MI_SCL_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData);

mi_sys_TaskStatus_e MI_SCL_PASS_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);

mi_sys_TaskStatus_e MI_SCL_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData);

mi_sys_TaskStatus_e MI_SCL_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 MI_SCL_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);

MI_S32 MI_SCL_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);

MI_S32 MI_SCL_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);

MI_S32 MI_SCL_PASS_OnUnBindOutputPortEarly(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);

MI_S32 MI_SCL_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);

#endif
