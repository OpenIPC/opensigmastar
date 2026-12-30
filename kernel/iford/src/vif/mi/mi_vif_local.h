#ifndef _IMPL_VIF_MI_MI_VIF_LOCAL_H_
#define _IMPL_VIF_MI_MI_VIF_LOCAL_H_

#include "debug/mi_vif_debug.h"
#include "internal/kernel/mi_print.h"
#include "vif/mi_vif_internal.h"
#include "mhal_cmdq.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_workpool.h"

#undef MI_PRINT_MATCH
#define MI_PRINT_MATCH             IS_PRINT_MATCH_vif
#define MI_VIF_EXTERNAL_CONFIG_LEN 128

#define MI_VIF_DBG_MSG(fmt, args...) \
    MI_SYS_Proc_Print(4, 0, "\001" "c" "\001" "7", "\x1b[1;37m", fmt, IS_PRINT_MATCH_vif, "", "", "", ##args)

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;
extern MI_VIF_IMPL_ModDbgParams_t *gp_stVifModDbgParams;
extern MI_VIF_INTL_MetaData_t *g_pVifInternalMetaDataPtr;
extern MI_VIF_ThreadWqPool_t g_stVifWorkPool;
extern MI_VIF_ThreadWqPool_t g_stVifThreadWqPool;
extern char g_pVifExternalConfig[MI_VIF_EXTERNAL_CONFIG_LEN];

MI_S32 mi_vif_GetRealtimeWorkCh(u32 *u32VifCh, MI_BOOL bNext);

void MI_VIF_PASS_FifoFullForceDrop(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId);

MI_S32 MI_VIF_PASS_Lock(MI_VIF_IMPL_DevRes_t *pstDevInfo);

MI_S32 MI_VIF_PASS_UnLock(MI_VIF_IMPL_DevRes_t *pstDevInfo);

MI_S32 MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData);

MI_S32 MI_VIF_PASS_OnOutputPortBufReleaseDev(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstCurPort, MI_SYS_BufInfo_t *pstBufInfo);

mi_sys_TaskPrepareRes_e MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

mi_sys_TaskStatus_e MI_VIF_PASS_EnqueueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 MI_VIF_PASS_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

mi_sys_TaskStatus_e MI_VIF_PASS_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u32MillsecAfterTaskEnqueued, void *pUsrData);

mi_sys_TaskStatus_e MI_VIF_PASS_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 MI_VIF_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);

MI_S32 MI_VIF_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);

MI_S32 MI_VIF_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);

MI_S32 MI_VIF_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);

MI_S32 MI_VIF_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);

MI_U32 MI_VIF_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);

MI_S32 MI_VIF_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData);

MI_U32 MI_VIF_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);

MI_S32 MI_VIF_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData);

MI_U8 MI_VIF_DEBUG_GetDevDebugLevel(MI_VIF_DEV DevId);

void MI_VIF_DEBUG_WriteFile(char *pszName, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);

void MI_VIF_DEBUG_DumpFrame(MI_VIF_IMPL_DevRes_t *pDevCtx, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e eStatus);

void MI_VIF_DEBUG_LimitChangeRange(MI_U32 *pu32ChangeSize, MI_U32 *pu32Offset, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

void MI_VIF_DEBUG_ChangeBuf(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

void MI_VIF_DEBUG_GetBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_VIF_DEBUG_PrepareOutTaskMetaInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_TaskPrepareRes_e ePrePareTaskStatus);

MI_S32 MI_VIF_DEBUG_CheckOutputTaskStatusDev(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL bPortHaveFrameMode, mi_sys_TaskStatus_e eStatus);

MI_S32 MI_VIF_DEBUG_SetClk(MI_U32 u32ClkIdx, MI_U32 u32ClkRate);

MI_S32 MI_VIF_DEBUG_GetClk(MI_U32 u32ClkIdx, MI_U32 *pu32ClkRate);

MI_U32 MI_VIF_DEBUG_GetClkRateByIdx(MI_U32 u32Id, MI_U32 idx);

MI_U32 MI_VIF_DEBUG_GetClkDfs(MI_U32 u32Id, MI_U8 *u8ExtClkNumerator, MI_U8 *u8ExtClkDenominator);

MI_S32 MI_VIF_DEBUG_GetInts(void *m, MI_U8 u8CoreId);

MI_S32 MI_VIF_DEBUG_GetInfo(void *m, MI_U8 u8CoreId);

MI_S32 MI_VIF_DEBUG_GetWdmaInt(void *m, MI_U8 u8CoreId);

MI_S32 MI_VIF_DEBUG_API(const char *func, MI_U16 Line, ...);

MI_BOOL MI_VIF_CHECK_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL MI_VIF_CHECK_IsBayer(MI_SYS_PixelFormat_e ePixelFormat);

MI_S32 MI_VIF_CHECK_NeedCrop(MI_SYS_WindowRect_t *pstSrcRect, MI_SYS_WindowSize_t *pstDestSize);

MI_S32 MI_VIF_CHECK_DevIdVaild(MI_VIF_DEV DevId);

MI_S32 MI_VIF_CHECK_GroupCreateDevSupport(MI_VIF_DEV DevId);

MI_S32 MI_VIF_CHECK_GroupCreateDevPortSupport(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId);

MI_S32 MI_VIF_CHECK_GroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId);

MI_S32 MI_VIF_CHECK_DestroyDevGroup(MI_VIF_GROUP GroupId);

MI_S32 MI_VIF_CHECK_DevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_CHECK_EnableDev(MI_VIF_DEV DevId);

MI_S32 MI_VIF_CHECK_DisableDev(MI_VIF_DEV DevId, MI_BOOL *pbHavePortEnable);

MI_S32 MI_VIF_CHECK_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId);

MI_S32 MI_VIF_CHECK_PortAttr(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId, MI_VIF_OutputPortAttr_t *pstAttr);

MI_S32 MI_VIF_CHECK_BufferListAvailable(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId, MI_PHY *phyAddr);

MI_S32 MI_VIF_CHECK_AllPortbEn(MI_VIF_DEV DevId, MI_BOOL bEn, MI_BOOL *pbEnStatus);

MI_S32 MI_VIF_CHECK_OutputBuffInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_BOOL MI_VIF_CHECK_CanUnmask(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_BOOL MI_VIF_CHECK_ParamChange(MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_VIF_CHECK_EnqueueInfo(MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_BOOL MI_VIF_CHECK_IsFrameMode(mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_VIF_CHECK_RealtimeBindCheck(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_ModuleId_e eModId);

MI_BOOL MI_VIF_CHECK_AllDevSuspend(void);

void MI_VIF_DRVCFG_GetSensorStatus(MI_VIF_DEV devId, MI_U32 *status);

MI_S32 MI_VIF_DRVCFG_Init(void);

MI_S32 MI_VIF_DRVCFG_Deinit(void);

MI_S32 MI_VIF_DRVCFG_StreamOnOff(MI_VIF_DEV DevId, MI_BOOL bOnOff, MI_BOOL bCheckStatus);

MI_S32 MI_VIF_DRVCFG_GetStreamStatus(MI_VIF_DEV DevId, MI_BOOL *bStreamStatus);

MI_S32 MI_VIF_DRVCFG_PortEnable(MI_VIF_DEV DevId, MI_VIF_PORT PortId);

MI_S32 MI_VIF_DRVCFG_PortDisable(MI_VIF_DEV DevId, MI_VIF_PORT PortId);

MI_S32 MI_VIF_DRVCFG_PortCfg(MI_VIF_DEV DevId, MI_VIF_PORT PortId);

MI_S32 MI_VIF_DRVCFG_QueueFrameBuffer(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_BuffInfo_t *ptFbInfo);

MI_S32 MI_VIF_DRVCFG_QueryFrameInfo(MI_VIF_DEV DevId, MI_U32 u32OutputId, DRV_VIF_FrameInfo_t *pstDrvFrameInfo);

MI_S32 MI_VIF_DRVCFG_PortStatQuery(MI_U32 u32OutputId, MI_VIF_PORT u32PortId, DRV_VIF_OutputStat_t *pstStat);

MI_S32 MI_VIF_DRVCFG_GroupSetConfig(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId);

MI_S32 MI_VIF_DRVCFG_GroupEnable(MI_VIF_GROUP GroupId);

MI_S32 MI_VIF_DRVCFG_GroupDisable(MI_VIF_GROUP GroupId);

MI_S32 MI_VIF_DRVCFG_DevSetConfig(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_DRVCFG_DevEnable(MI_VIF_DEV DevId);

MI_S32 MI_VIF_DRVCFG_DevDisable(MI_VIF_DEV DevId);

MI_S32 MI_VIF_DRVCFG_PatGen(MI_U32 u32InputId);

MI_S32 MI_VIF_DRVCFG_DataGen(MI_U32 u32InputId, MI_BOOL bEnable);

MI_S32 MI_VIF_DRVCFG_PreSuspend(MI_VIF_DEV DevId);

MI_S32 MI_VIF_DRVCFG_ExitPreSuspend(MI_VIF_DEV DevId);

MI_S32 MI_VIF_DRVCFG_Suspend(MI_VIF_DEV DevId);

MI_S32 MI_VIF_DRVCFG_Resume(MI_VIF_DEV DevId);

MI_BOOL MI_VIF_PLATFORM_OutputPortSupport(MI_VIF_PORT PortId);

MI_BOOL MI_VIF_PLATFORM_DevPixelSupport(MI_SYS_PixelFormat_e ePixel);

MI_BOOL MI_VIF_PLATFORM_OutputPortPixelSupport(MI_VIF_PORT PortId, MI_SYS_PixelFormat_e ePixel);


void MI_VIF_MODPARAM_ModuleCtlAttrPrint(void);

MI_S32 MI_VIF_MODPARAM_PortCtlAttrInit(void);

MI_S32 MI_VIF_MODPARAM_DevCtlAttrInit(void);

MI_S32 MI_VIF_MODPARAM_MulSnrRtCtlAttrInit(void);

MI_S32 MI_VIF_MODPARAM_GroupCtlAttrInit(void);

MI_S32 MI_VIF_MODPARAM_ModuleCtlAttrInit(void);

MI_S32 MI_VIF_MODPARAM_ModuleCtlInit(void);

MI_S32 MI_VIF_MODPARAM_ModuleCtlDeInit(void);

MI_S32 MI_VIF_MODPARAM_InitExtraCtlParam(void);

MI_S32 MI_VIF_TRANS_PixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode);

MI_S32 MI_VIF_TRANS_PixelFormatToDataPrec(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_DataPrecision_e *peMIPre);

MI_S32 MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_VIF_TRANS_OuputEventTypeToInfo(DRV_VIF_FrameEventType_e eType, char *pszInfo, MI_U32 *pu32EventCnt, MI_VIF_DrvOutputRes_t *pstDrvOutputRes);

MI_S32 MI_VIF_TRANS_IspDevToVifRealtimeDev(MI_U8 u8IspDevId, MI_U8 *u8VifDevId);

int MI_VIF_WORK_ThreadWqAdd(MI_VIF_ThreadWqPool_t *ptWorkPool, MI_VIF_ThreadWorkCallback_fp fpCB, void *pData, int pDataSize);

int MI_VIF_WORK_ThreadWqGet(MI_VIF_ThreadWqPool_t *ptWorkPool, MI_VIF_ThreadWork_t *ptWork);

void *MI_VIF_WORK_ThreadWqProc(void *pArg);

int MI_VIF_WORK_ThreadWqClean(MI_VIF_ThreadWqPool_t *ptWorkPool);

void MI_VIF_WORK_ThreadWqInit(MI_VIF_ThreadWqPool_t *pWorkPool, u8 u8Priority, char *szName);

void MI_VIF_WORK_ThreadWqDeinit(MI_VIF_ThreadWqPool_t *pWorkPool);

void MI_VIF_WORK_ThreadWqFlush(void);

MI_S32 MI_VIF_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel);

MI_S32 MI_VIF_IMPL_HwTimerHandler(void *pData);

MI_S32 MI_VIF_IMPL_EnableHwTimer(MI_U8 u8DevId);

MI_S32 MI_VIF_IMPL_DisableHwTimer(MI_U32 u32DevId);

MI_S32 MI_VIF_IMPL_LockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo);

MI_S32 MI_VIF_IMPL_UnLockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo);

MI_S32 MI_VIF_IMPL_StreamOnOff(MI_VIF_DEV DevId, MI_BOOL bOnOff);

void MI_VIF_IMPL_BuffDoneCheck(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_U32 OutputId);

void MI_VIF_IMPL_TimerFunc(void *data);

void MI_VIF_IMPL_SleepModeParamUpdate(MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_S32 _MI_VIF_IMPL_PortCfg(MI_VIF_DEV DevId, MI_VIF_PORT PortId);

void _MI_VIF_IMPL_ChnEventCallback(u32 u32DrvChnId, DRV_VIF_EventType_e eType, void *pDevRes);

void _MI_VIF_IMPL_OutputEventCallback(u32 u32OutputId, DRV_VIF_FrameEventType_e eType, void *pDevRes);

void _MI_VIF_IMPL_SensorSuspend(void *pData, int pDataSize);

int MI_VIF_IMPL_ResumeEarly(void);

int MI_VIF_IMPL_SuspendLate(void);

#endif
