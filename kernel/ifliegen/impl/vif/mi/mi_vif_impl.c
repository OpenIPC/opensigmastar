#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sensor_internal.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_vif_internal.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "drv_sensor_if.h"
#include "drv_vif_event.h"
#include "drv_vif_utils.h"
#include "drv_vif_virt.h"
#include "drv_vif_api.h"
#include "drv_vif_datatype.h"
#include "drv_vif_internal.h"
#include "mi_vif_check.h"
#include "mi_vif_cjsonparser.h"
#include "mi_vif_debug.h"
#include "mi_vif_drvcfg.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_modparam.h"
#include "mi_vif_trans.h"
#include "mi_vif_workpool.h"
#include "vif_macros.h"

#define MI_VIF_REALTIME_CHN_INVALID 0xff
#define MI_VIF_OUTPUT_ID_INVALID    0xff
#define MI_VIF_DEV_PER_CORE         12
#define MI_VIF_IR_INFO_MASK         0xf
#define MI_VIF_IR_INFO_BITS         4
#define MI_VIF_IR_INFO_MIXED        3
#define MI_VIF_MUL_SNR_RT_MIN       3
#define MI_VIF_VIRT_OUTPUT_ID_START 6
#define MI_VIF_DISABLE_TIMEOUT_MS   1000
#define MI_VIF_FRAME_DONE_POLL_US   500
#define MI_VIF_WORKPOOL_PRIORITY    95
#define MI_VIF_HWTIMER_PRIORITY     5
#define MI_VIF_ERR_MODRES_ALLOC     0x86

extern CamProcEntry_t *MI_DEVICE_GetSelfDir_vif(void);

MI_S32 MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                     MI_U32 u32TimeoutMs, void *pUsrData);
MI_S32 MI_VIF_PASS_OnOutputPortBufReleaseDev(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurryPort, MI_SYS_BufInfo_t *pstBufInfo);
mi_sys_TaskPrepareRes_e MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                                     void *pUsrData);
mi_sys_TaskStatus_e MI_VIF_PASS_EnqueueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
MI_S32 MI_VIF_PASS_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
mi_sys_TaskStatus_e MI_VIF_PASS_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                         MI_U64 u32MillsecAfterTaskEnqueued, void *pUsrData);
mi_sys_TaskStatus_e MI_VIF_PASS_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
MI_S32 MI_VIF_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                 mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 MI_VIF_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                   mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VIF_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                     void *pUsrData);
MI_S32 MI_VIF_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                    mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VIF_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                      void *pUsrData);
MI_U32 MI_VIF_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);
MI_S32 MI_VIF_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                             void *pUsrData);
MI_U32 MI_VIF_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);
MI_S32 MI_VIF_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                            void *pUsrData);

static MI_S32 _MI_VIF_IMPL_SkipFrame(MI_U32 u32GroupId, MI_U32 u32SkipCnt);
static MI_S32 _MI_VIF_IMPL_DisableAllOutputPort(MI_VIF_DEV devId);
static void   _MI_VIF_IMPL_SensorPwmFSCallback(u32 u32SensorPadId, void *pPrivateData);

vif_to_sensorif_callback_t g_vifToSnrCb = {
    .skip_frame    = _MI_VIF_IMPL_SkipFrame,
    .get_frame_cnt = DRV_VIF_GetFrameCnt,
};

MI_VIF_IMPL_ModRes_t          *gp_stVifModRes = NULL;
MI_VIF_IMPL_CallBackList_t     g_stCallBackList[MI_VIF_DEV_NUM_MAX][E_MI_VIF_IRQ_MAX];
static MI_BOOL                 g_bDeInitPending;
char                           g_pVifExternalConfig[MI_VIF_EXTERNAL_CONFIG_LEN];
MI_VIF_IMPL_ModDbgParams_t    *gp_stVifModDbgParams = NULL;
extern MI_VIF_WORKPOOL_ThreadWqPool_t g_stVifWorkPool;

MI_S32 MI_VIF_IMPL_DisableHwTimer(MI_U32 u32DevId)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(u32DevId);

    if (pstDevRes->hMiDev && pstDevRes->pstHwTimer)
    {
        s32Ret = g_miSysInternalApis.mi_sys_DisableTimer(pstDevRes->hMiDev, pstDevRes->pstHwTimer);
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_HwTimerHandler(void *pData)
{
    MI_U8                  u8DevId   = *(MI_U8 *)pData;
    MI_VIF_IMPL_DevRes_t  *pstDevRes = MI_VIF_DEV_RES(u8DevId);
    MI_VIF_IMPL_ChnNode_t *pos       = NULL;
    MI_VIF_IMPL_ChnNode_t *n         = NULL;

    if (pstDevRes->hMiDev)
    {
        MI_U64 u64VifStartTime = 0;

        if (!CAM_OS_LIST_EMPTY(&pstDevRes->stDrvChnListHead))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, n, &pstDevRes->stDrvChnListHead, stChnListNode)
            {
                pos->stDrvChnRes->u32NeedNewTaskNum++;
                pos->stDrvChnRes->u32NeedDeqTaskNum++;
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 105, "devId %d, Ch %d Fs num %d \n", pstDevRes->u8DevId, pos->stDrvChnRes->u32ChnId,
                               pos->stDrvChnRes->u32NeedNewTaskNum);
            }
        }

        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, 0, FALSE);
        MI_VIF_NOW_US(u64VifStartTime);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 113, "vif dev%d, Trigger HWtimer time %llu\n", pstDevRes->u8DevId, u64VifStartTime);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableHwTimer(MI_U8 u8DevId)
{
    MI_S32                       s32Ret            = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t        *pstDevRes         = MI_VIF_DEV_RES(u8DevId);
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr  = gp_stVifModRes->pstModuleCtlAttr;
    MI_U8                        u8GroupId         = MI_VIF_GROUP_OF(u8DevId);
    MI_U32                       u32FrameInterVal  = 0;
    MI_U32                       u32fps            = 0;
    MI_U32                       u32TimeoutMs      = 0;
    MI_U64                       u64EnableTime     = 0;
    MI_U8                        u8SnrPadId;
    MI_U8                        u8PlanneId;

    s32Ret = g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(u8GroupId, u8DevId, &u8SnrPadId, &u8PlanneId);
    if (s32Ret)
    {
        DBG_ERR(135, "Dev:%d get pad id err\n", u8DevId);
        return E_MI_ERR_FAILED;
    }

    s32Ret = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetFPS(u8SnrPadId, &u32fps);
    if (s32Ret)
    {
        DBG_ERR(142, "Dev:%d PAD %d get fps err \n", u8DevId, u8SnrPadId);
        return E_MI_ERR_FAILED;
    }

    if (!u32fps)
    {
        DBG_ERR(148, "sensor fps=0 not valid \n");
        return E_MI_ERR_FAILED;
    }

    u32fps                         = u32fps >= 1000 ? u32fps / 1000 : u32fps;
    u32FrameInterVal               = 1000 / u32fps;
    u32TimeoutMs                   = u32FrameInterVal > 100 ? u32FrameInterVal * 80 / 100 : u32FrameInterVal * 50 / 100;
    pstModuleCtlAttr->u32TimeoutMs = u32TimeoutMs;

    if (pstDevRes->pstHwTimer)
    {
        s32Ret = g_miSysInternalApis.mi_sys_ModTimer(pstDevRes->hMiDev, pstDevRes->pstHwTimer, u32TimeoutMs, 1);
        s32Ret |= g_miSysInternalApis.mi_sys_EnableTimer(pstDevRes->hMiDev, pstDevRes->pstHwTimer);
        if (s32Ret)
        {
            DBG_ERR(164, "Dev:%d enable timer err\n", pstDevRes->u8DevId);
            return E_MI_ERR_FAILED;
        }
    }

    MI_VIF_NOW_US(u64EnableTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 170, "dev:%d, fps:%d, interval:%d, timeoutMs:%d ms enabletimer %llu\n", pstDevRes->u8DevId, u32fps,
                   u32FrameInterVal, u32TimeoutMs, u64EnableTime);

    return s32Ret;
}

static void _MI_VIF_IMPL_SensorResume(void *pData, int pDataSize)
{
    DRV_VIF_SensorResumeParm_t *pstResumeParam = (DRV_VIF_SensorResumeParm_t *)pData;
    MI_VIF_IMPL_ModRes_t       *pstModRes      = gp_stVifModRes;

    if (CamOsAtomicRead(&pstModRes->u32RealtimeBindCnt) == 2)
    {
        MI_VIF_DRVCFG_DualSensorSTR(E_MI_SNR_PM_RESUME, pstResumeParam->u32DevId);
    }
    else
    {
        g_mi_sensor_internal_apis.mi_sensor_ExitPreSuspend(pstResumeParam->u8SnrPad);
    }
}

static void _MI_VIF_IMPL_IspCbProc(void *pData, int pDataSize)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;
    VIF_ISP_ISRCB_FP      fp        = NULL;
    MI_U32                vifChnId  = 0;

    if (!pstModRes || !pData)
    {
        return;
    }

    vifChnId = *(MI_U32 *)pData;
    if (pstModRes->stIspCallBack.pIspCbfp)
    {
        CamOsMutexLock(&pstModRes->stIspCallBack.stIspCbMutex);
        fp = pstModRes->stIspCallBack.pIspCbfp;
        if (fp)
        {
            fp(&vifChnId, NULL);
        }
        CamOsMutexUnlock(&pstModRes->stIspCallBack.stIspCbMutex);
    }
}

void MI_VIF_IMPL_BuffDoneCheck(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_U32 OutputId)
{
    MI_VIF_IMPL_DevRes_t     *pstDevRes                  = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t    *pstPortRes                 = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo           = NULL;
    MI_U32                    frameIndex                 = 0;
    VifFramesInfo_t           stDrvFramesInfo;
    MI_VIF_IMPL_BufferInfo_t *pstVifFirstDoneBufferInfo  = NULL;
    u8                        prelistPos                 = 0;

    CamOsMemset(&stDrvFramesInfo, 0, sizeof(VifFramesInfo_t));
    if (DRV_VIF_VirtQueryStsInfo(OutputId, &stDrvFramesInfo) || !stDrvFramesInfo.buff_cnt)
    {
        return;
    }

    for (frameIndex = 0; frameIndex < stDrvFramesInfo.buff_cnt; frameIndex++)
    {
        u8             listPos    = 0;
        VifFrameInfo_t tFrameInfo = stDrvFramesInfo.info[frameIndex];

        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 243, "Addr:0x%llx fid:%d done:%d dv:%d os:%d pts:%llu\n", tFrameInfo.buff_addr,
                       tFrameInfo.customer, tFrameInfo.is_done, tFrameInfo.is_dv, tFrameInfo.is_os, tFrameInfo.pts);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstVifBufferInfo, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if ((u8)pstVifBufferInfo->u32TaskId == tFrameInfo.customer && pstVifBufferInfo->phyAddr == tFrameInfo.buff_addr)
            {
                if (tFrameInfo.is_done)
                {
                    pstVifBufferInfo->bFramedone = TRUE;
                    pstVifBufferInfo->u64Pts     = tFrameInfo.pts;
                }
                if (tFrameInfo.is_dv || tFrameInfo.is_os)
                {
                    pstVifBufferInfo->bFramedone = TRUE;
                    pstVifBufferInfo->bNeedDrop  = TRUE;
                }
                if (!pstVifFirstDoneBufferInfo || listPos < prelistPos)
                {
                    pstVifFirstDoneBufferInfo = pstVifBufferInfo;
                    prelistPos                = listPos;
                }
            }
            listPos++;
        }
    }

    if (pstVifFirstDoneBufferInfo)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstVifBufferInfo, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstVifBufferInfo->u32TaskId == pstVifFirstDoneBufferInfo->u32TaskId)
            {
                break;
            }
            pstVifBufferInfo->bFramedone = TRUE;
            pstVifBufferInfo->bNeedDrop  = TRUE;
            DBG_WRN(282, "dev:%d drop prev fid:%d Addr:0x:%llx firstDone:%d", pstDevRes->u8DevId, (u8)pstVifBufferInfo->u32TaskId, pstVifBufferInfo->phyAddr,
                    (u8)pstVifFirstDoneBufferInfo->u32TaskId);
        }
    }
}

static MI_S32 _MI_VIF_IMPL_PerformCallBackList(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_CallBackList_t *pstCallBackList)
{
    if (!pstCallBackList->stCBListHead.pNext || !pstCallBackList->stCBListHead.pPrev)
    {
        return MI_SUCCESS;
    }

    CamOsSpinLockIrqSave(&pstCallBackList->stCBSpinLock);
    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        struct CamOsListHead_t *pos = NULL;
        struct CamOsListHead_t *n   = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
        {
            MI_VIF_IMPL_InternalCallBackParam_t *pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InternalCallBackParam_t, stCallBackList);

            if (pstCallBackParam)
            {
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 315, "pfnCallBackFunc %px, data %llu \n",
                               pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);
                pstCallBackParam->stCallBackParam.pfnCallBackFunc(pstCallBackParam->stCallBackParam.u64Data);
            }
        }
    }
    CamOsSpinUnlockIrqRestore(&pstCallBackList->stCBSpinLock);

    return MI_SUCCESS;
}

static void _MI_VIF_IMPL_FrameEndCallback(u32 u32DrvChnId, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t        *pstDevRes        = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    MI_U64                       u64Time          = 0;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[u32DrvChnId];

        if (pstDevRes->stSleepModeParams.bSleepEnable == TRUE)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 344, "[DBG]FD FC_BeforeSleep:%d\n", pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep);
            if (!pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep)
            {
                g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, 0, FALSE);
            }
        }

        MI_VIF_NOW_US(u64Time);
        pstDrvChnRes->u32FrameActive = u64Time - pstDrvChnRes->u64FSTimestamp;
        pstDrvChnRes->u32FramedoneNum++;
        if (pstModuleCtlAttr->u32MulSnrRtValidCnt < MI_VIF_MUL_SNR_RT_MIN && !pstModuleCtlAttr->bUseHWTimer)
        {
            pstDrvChnRes->u32NeedDeqTaskNum++;
        }

        MI_VIF_DRVCFG_BufferFmtCorrect(pstDevRes, FALSE);
        if (pstDevRes->u8IrInfo & MI_VIF_IR_INFO_MASK)
        {
            CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
            pstDevRes->u8IrInfo = pstDevRes->u8IrInfo << MI_VIF_IR_INFO_BITS;
            CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
        }

        g_mi_sensor_internal_apis.DRV_SENSOR_IF_FrameEndNotify(u32DrvChnId);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR | MI_VIF_DBG_AOV, 372, "Dev %d Chn %d, Fd num %d NewTask %d\n", pstDevRes->u8DevId, u32DrvChnId,
                       pstDrvChnRes->u32FramedoneNum, pstDrvChnRes->u32NeedNewTaskNum);
        _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &g_stCallBackList[pstDevRes->u8DevId][E_MI_VIF_IRQ_FRAMEEND]);
    }
}

static void _MI_VIF_IMPL_FrameStartCallback(u32 u32DrvChnId, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t        *pstDevRes        = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    DrvSnrVifVsInfo_t            stVsInfo;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_U64                   u64VifStartTime = 0;
        MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes    = &gp_stVifModRes->stDrvRes.stDrvChnRes[u32DrvChnId];
        MI_VIF_IMPL_ModRes_t    *pstModuleRes    = gp_stVifModRes;
        MI_U64                   u64Time         = 0;

        MI_VIF_NOW_US(u64Time);
        g_miSysInternalApis.mi_sys_GetCurPts(&u64VifStartTime);
        pstDevRes->stFrameInfo.u64FrameStartPts = u64VifStartTime;
        pstDrvChnRes->u32FSInterval             = u64Time - pstDrvChnRes->u64FSTimestamp;
        pstDrvChnRes->u64FSTimestamp            = u64Time;
        pstDrvChnRes->u32FramestartNum++;

        MI_VIF_WORKPOOL_ThreadWqAdd(&g_stVifWorkPool, _MI_VIF_IMPL_IspCbProc, &u32DrvChnId, sizeof(u32DrvChnId));
        CamOsMemset(&stVsInfo, 0, sizeof(stVsInfo));
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_FrameStartNotify(u32DrvChnId, &stVsInfo);
        if (stVsInfo.enType != CUS_SNR_IR_NONUSE)
        {
            CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
            if (pstDevRes->u8IrInfo & MI_VIF_IR_INFO_MASK)
            {
                pstDevRes->u8IrInfo = (pstDevRes->u8IrInfo << MI_VIF_IR_INFO_BITS) | MI_VIF_IR_INFO_MIXED;
            }
            else
            {
                pstDevRes->u8IrInfo = (pstDevRes->u8IrInfo & ~MI_VIF_IR_INFO_MASK) | (stVsInfo.enType & MI_VIF_IR_INFO_MASK);
            }
            CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
        }

        if (pstDevRes->u32SkipCnt)
        {
            pstDevRes->u32SkipCnt--;
            if (!pstDevRes->u32SkipCnt)
            {
                DBG_KMSG(422, "[vif]Vif Dev %d skip frame done\n", pstDevRes->u8DevId);
                MI_VIF_DRVCFG_StreamOnOff(pstDevRes->u8DevId, TRUE, FALSE);
            }
            return;
        }

        if (pstDevRes->stSleepModeParams.bSleepEnable == TRUE)
        {
            MI_BOOL bStreamStatus = TRUE;

            MI_VIF_DRVCFG_GetStreamStatus(pstDevRes->u8DevId, &bStreamStatus);
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 435, "[DBG]FS FC_BeforeSleep:%d bStreamStatus:%d\n",
                           pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep, bStreamStatus);
        }

        if (pstModuleRes->pstModuleCtlAttr->u32MulSnrRtValidCnt < MI_VIF_MUL_SNR_RT_MIN)
        {
            if (pstModuleCtlAttr->bUseHWTimer)
            {
                MI_VIF_IMPL_EnableHwTimer(pstDevRes->u8DevId);
            }
            else
            {
                pstDrvChnRes->u32NeedNewTaskNum++;
            }

            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR | MI_VIF_DBG_AOV, 453, "Dev %d, Chn %d, Fs num %d newtask %d, deqtask %d\n", pstDevRes->u8DevId,
                           u32DrvChnId, pstDrvChnRes->u32FramestartNum, pstDrvChnRes->u32NeedNewTaskNum, pstDrvChnRes->u32NeedDeqTaskNum);

            if (pstDevRes->stPortRes[0].bEnable && pstDevRes->stPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                if (CamOsAtomicRead(&pstModuleRes->u32RealtimeBindCnt) > 1)
                {
                    MI_U32 nextChId = 0;

                    if (DRV_VIF_VirtGetNextRealtimeChn(u32DrvChnId, &nextChId) || nextChId == MI_VIF_REALTIME_CHN_INVALID)
                    {
                        DBG_WRN(473, "Wait for ISP enqueue!");
                    }
                    else
                    {
                        MI_VIF_IMPL_DevRes_t    *pstNextDevRes    = MI_VIF_DEV_RES(nextChId);
                        MI_VIF_IMPL_DrvChnRes_t *pstNextDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[nextChId];

                        if (!pstNextDrvChnRes || !pstNextDevRes)
                        {
                            return;
                        }
                        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 485, "CurChId %d nextChId %d\n", u32DrvChnId, nextChId);
                        pstDrvChnRes->u32NeedNewTaskNum--;
                        pstNextDrvChnRes->u32NeedNewTaskNum++;
                        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstNextDevRes->hMiDev, 0, 0, FALSE);
                    }
                }
                else
                {
                    g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, 0, FALSE);
                }
            }
        }

        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 497, "Dev%d, Chn %d, fs time %llu\n", pstDevRes->u8DevId, pstDevRes->u32MainChnId, u64VifStartTime);
        _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &g_stCallBackList[pstDevRes->u8DevId][E_MI_VIF_IRQ_FRAMESTART]);
    }
}

static void _MI_VIF_IMPL_FrameLineCountCallback(u32 u32DrvChnId, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_U64 time = 0;

        MI_VIF_NOW_US(time);
        DBG_INFO(512, "callback ts %llu\n", time);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 514, "Dev %d, Chn %d\n", pstDevRes->u8DevId, u32DrvChnId);
        _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &g_stCallBackList[pstDevRes->u8DevId][E_MI_VIF_IRQ_LINEHIT]);
    }
}

static void _MI_VIF_IMPL_FifoFullCallback(u32 u32DrvChnId, void *pPrivateData)
{
    u32                       u32PortIndex     = 0;
    MI_VIF_IMPL_DevRes_t     *pstDevRes        = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    MI_VIF_IMPL_PortRes_t    *pstDevPortRes    = NULL;
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = NULL;

    if (pstDevRes && pstDevRes->bEnable)
    {
        pstDevRes->bDrvException = TRUE;
        for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
        {
            pstDevPortRes = &pstDevRes->stPortRes[u32PortIndex];
            CamOsSpinLock(&pstDevPortRes->stBufferSpinlock);
            if (!CAM_OS_LIST_EMPTY(&pstDevPortRes->stBufferListHead))
            {
                CAM_OS_LIST_FOR_EACH_ENTRY(pstVifBufferInfo, &pstDevPortRes->stBufferListHead, stBufferListNode)
                {
                    pstVifBufferInfo->bFramedone = TRUE;
                    pstVifBufferInfo->bNeedDrop  = TRUE;
                }
            }
            CamOsSpinUnlock(&pstDevPortRes->stBufferSpinlock);
        }
    }
}

void MI_VIF_IMPL_ChnEventCallback(u32 u32DrvChnId, VifEventType_e eType, void *pPrivateData)
{
    switch (eType)
    {
        case E_VIF_EVENT_FRAME_START:
            _MI_VIF_IMPL_FrameStartCallback(u32DrvChnId, pPrivateData);
            break;
        case E_VIF_EVENT_LINE_COUNT_HIT0:
            _MI_VIF_IMPL_FrameLineCountCallback(u32DrvChnId, pPrivateData);
            break;
        case E_VIF_EVENT_FRAME_END:
            _MI_VIF_IMPL_FrameEndCallback(u32DrvChnId, pPrivateData);
            break;
        case E_VIF_EVENT_FIFO_FULL:
            _MI_VIF_IMPL_FifoFullCallback(u32DrvChnId, pPrivateData);
            break;
        default:
            break;
    }
}

void MI_VIF_IMPL_OutputEventCallback(u32 u32OutputId, VifFrameEventType_e eType, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_U64                      u64VifStartTime = 0;
        MI_VIF_IMPL_DevRes_t       *pstMainDevRes   = MI_VIF_DEV_RES(pstDevRes->u8DevId);
        MI_VIF_IMPL_PortRes_t      *pstPortRes      = &pstDevRes->stPortRes[0];
        MI_VIF_IMPL_DrvOutputRes_t *pstOuputRes     = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32OutputId];
        MI_U32                      u32IrqCount     = 0;
        MI_S8                       s8Event[128];

        CamOsMemset(s8Event, 0, sizeof(s8Event));
        MI_VIF_TRANS_OutputEventTypeToInfo(eType, s8Event, &u32IrqCount, pstOuputRes);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 588, "devId %d port %d, output %d %s num %d\n", pstDevRes->u8DevId, pstPortRes->u8PortId,
                       u32OutputId, s8Event, u32IrqCount);
        if (eType == E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE || eType == E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC)
        {
            DBG_WRN(593, "DevId %d port %d, output %d %s wdma exception\n", pstDevRes->u8DevId, pstPortRes->u8PortId, u32OutputId, s8Event);
        }
        if (eType == E_VIF_FRAME_EVENT_WDMA_FRAME_START)
        {
            g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstMainDevRes->hMiDev, 0, 0, FALSE);
        }
        if (eType == E_VIF_FRAME_EVENT_WDMA_DONE)
        {
            MI_VIF_DRVCFG_BufferFmtCorrect(pstDevRes, TRUE);
            if (pstDevRes->u8IrInfo & MI_VIF_IR_INFO_MASK)
            {
                CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
                pstDevRes->u8IrInfo = pstDevRes->u8IrInfo << MI_VIF_IR_INFO_BITS;
                CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
            }
            g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstMainDevRes->hMiDev, 0, 0, FALSE);
        }
        if (eType == E_VIF_FRAME_EVENT_WDMA_LINE_CNT)
        {
            MI_VIF_NOW_US(u64VifStartTime);
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 615, "vif dev%d, ouput %d  %s time %llu\n", pstDevRes->u8DevId, u32OutputId, s8Event,
                           u64VifStartTime);
            _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &g_stCallBackList[pstDevRes->u8DevId][E_MI_VIF_IRQ_FRAMESTART]);
        }
    }
}

static void _MI_VIF_IMPL_WakeUpSys(MI_VIF_DEV u32VifDev, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    if (pstDevRes && pstDevRes->bEnable)
    {
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, 0, FALSE);
    }
}

void MI_VIF_IMPL_TimerFunc(void *data)
{
}

static void _MI_VIF_IMPL_DrvResDeInit(void)
{
    MI_U32 u32ChnId = 0;

    for (u32ChnId = 0; u32ChnId < MI_VIF_DEV_NUM_MAX; u32ChnId++)
    {
        CamOsMutexDestroy(&gp_stVifModRes->stDrvRes.stDrvChnRes[u32ChnId].stMetaData.stMutex);
    }
}

static MI_S32 _MI_VIF_IMPL_DrvResInit(void)
{
    MI_S32                         s32Ret          = MI_SUCCESS;
    MI_VIF_IMPL_ModRes_t          *pstModRes       = gp_stVifModRes;
    MI_VIF_IMPL_DrvRes_t          *pstDrvRes       = &pstModRes->stDrvRes;
    MI_VIF_IMPL_DrvInputRes_t     *pstDrvInputRes  = NULL;
    MI_VIF_IMPL_DrvChnRes_t       *pstDrvChnRes    = NULL;
    MI_VIF_IMPL_DrvOutputRes_t    *pstDrvOutputRes = NULL;
    MI_U32                         drvResIndex     = 0;

    CamOsMemset(pstDrvRes, 0, sizeof(MI_VIF_IMPL_DrvRes_t));
    for (drvResIndex = 0; drvResIndex < MI_VIF_DEV_NUM_MAX; drvResIndex++)
    {
        CamOsMutexInit(&pstDrvRes->stDrvChnRes[drvResIndex].stMetaData.stMutex);
    }

    for (drvResIndex = 0; drvResIndex < MI_VIF_GROUP_NUM_MAX; drvResIndex++)
    {
        pstDrvInputRes = &pstDrvRes->stDrvInputRes[drvResIndex];
        s32Ret         = DRV_VIF_VirtGetDrvCap(E_DRV_VIF_RES_INPUT, drvResIndex, &pstDrvInputRes->stDrvInputCap);
        if (s32Ret)
        {
            DBG_ERR(681, "VIF Input resouce init fail \n");
            return E_MI_ERR_FAILED;
        }
        pstDrvInputRes->u32InputId = drvResIndex;
        pstDrvInputRes->eStatus    = E_VIF_INPUT_STATUS_READY;
    }

    for (drvResIndex = 0; drvResIndex < MI_VIF_DEV_NUM_MAX; drvResIndex++)
    {
        MI_VIF_IMPL_DrvChnCtlAttr_t *pstChnCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stDrvChnCtlAttr[drvResIndex];

        pstDrvChnRes = &pstDrvRes->stDrvChnRes[drvResIndex];
        s32Ret       = DRV_VIF_VirtGetDrvCap(E_DRV_VIF_RES_CHN, drvResIndex, &pstDrvChnRes->stDrvChnCap);
        if (s32Ret)
        {
            DBG_ERR(695, "VIF Chn resouce init fail \n");
            return E_MI_ERR_FAILED;
        }
        if (pstChnCtlAttr->u32ChnNeedUseOutputId < MI_VIF_DRV_OUTPUT_NUM)
        {
            pstDrvChnRes->u32ChnNeedUseOutputId = pstChnCtlAttr->u32ChnNeedUseOutputId;
        }
        else
        {
            pstDrvChnRes->u32ChnNeedUseOutputId = MI_VIF_OUTPUT_ID_INVALID;
        }
        pstDrvChnRes->u32ChnId = drvResIndex;
        pstDrvChnRes->eStatus  = E_VIF_OUTPUT_STATUS_READY;
    }

    for (drvResIndex = 0; drvResIndex < MI_VIF_DRV_OUTPUT_NUM; drvResIndex++)
    {
        pstDrvOutputRes = &pstDrvRes->stDrvOutputRes[drvResIndex];
        s32Ret          = DRV_VIF_VirtGetDrvCap(E_DRV_VIF_RES_OUTPUT, drvResIndex, &pstDrvOutputRes->stDrvOutputCap);
        if (s32Ret)
        {
            DBG_ERR(716, "VIF Output resouce init fail \n");
            return E_MI_ERR_FAILED;
        }
        pstDrvOutputRes->u32OutputId = drvResIndex;
        pstDrvOutputRes->eStatus     = E_VIF_OUTPUT_STATUS_READY;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_GroupParamInit(MI_VIF_GROUP groupId)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];

    CAM_OS_INIT_LIST_HEAD(&pstGroupRes->stDrvInputListHead);

    return MI_SUCCESS;
}

static char *_mi_sys_GetPlatformName(void)
{
    return "IFLIEGEN";
}

static mi_sys_ChipIdx_e _mi_sys_GetPlatFormIdx(void)
{
    mi_sys_ChipInfo_t astChipInfo[E_MI_SYS_CHIP_IDX_MAX] = {
        {E_MI_SYS_CHIP_IDX_PRETZEL, "PRETZEL"},
        {E_MI_SYS_CHIP_IDX_MACARON, "MACARON"},
        {E_MI_SYS_CHIP_IDX_TAIYAKI, "TAIYAKI"},
        {E_MI_SYS_CHIP_IDX_PUDDING, "PUDDING"},
        {E_MI_SYS_CHIP_IDX_ISPAHAN, "ISPAHAN"},
        {E_MI_SYS_CHIP_IDX_TIRAMISU, "TIRAMISU"},
        {E_MI_SYS_CHIP_IDX_IKAYAKI, "IKAYAKI"},
        {E_MI_SYS_CHIP_IDX_MUFFIN, "MUFFIN"},
        {E_MI_SYS_CHIP_IDX_MOCHI, "MOCHI"},
        {E_MI_SYS_CHIP_IDX_MARUKO, "MARUKO"},
        {E_MI_SYS_CHIP_IDX_OPERA, "OPERA"},
        {E_MI_SYS_CHIP_IDX_SOUFFLE, "SOUFFLE"},
        {E_MI_SYS_CHIP_IDX_IFORD, "IFORD"},
        {E_MI_SYS_CHIP_IDX_IFADO, "IFADO"},
        {E_MI_SYS_CHIP_IDX_PCUPID, "PCUPID"},
        {E_MI_SYS_CHIP_IDX_IFACKEL, "IFACKEL"},
        {E_MI_SYS_CHIP_IDX_IBOPPER, "IBOPPER"},
        {E_MI_SYS_CHIP_IDX_JAGUAR1, "JAGUAR1"},
        {E_MI_SYS_CHIP_IDX_IFLIEGEN, "IFLIEGEN"},
    };
    char *szChipName = _mi_sys_GetPlatformName();
    MI_S32 u32Max;
    mi_sys_ChipIdx_e eIdx;

    for (eIdx = 0; eIdx < E_MI_SYS_CHIP_IDX_MAX; eIdx++)
    {
        u32Max = CamOsStrlen(CamOsStrlen(astChipInfo[eIdx].szChipName) > CamOsStrlen(szChipName) ? astChipInfo[eIdx].szChipName : szChipName);
        if (!CamOsStrncasecmp(astChipInfo[eIdx].szChipName, szChipName, u32Max))
        {
            return eIdx;
        }
    }
    DBG_ERR(779, "can't find valid platform id\n");

    return E_MI_SYS_CHIP_IDX_MAX;
}

static MI_S32 _MI_VIF_IMPL_DevParamInit(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP groupId)
{
    MI_U32                  u32DevId    = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];

    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_PER_GROUP; u32DevId++)
    {
        MI_U32                u32VifDevId = groupId * MI_VIF_DEV_NUM_PER_GROUP + u32DevId;
        MI_VIF_IMPL_DevRes_t *pstDevRes   = &pstGroupRes->stDevRes[u32DevId];

        CamOsMemset(pstDevRes, 0, sizeof(MI_VIF_IMPL_DevRes_t));
        pstDevRes->u8DevId               = u32VifDevId;
        pstDevRes->bIspExpectFormatDrity = FALSE;
        pstDevRes->eIspExpectFormat      = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        if (u32VifDevId < MI_VIF_DEV_PER_CORE)
        {
            pstDevRes->u8CoreId = 0;
        }
        else
        {
            pstDevRes->u8CoreId = 1;
        }
        CAM_OS_INIT_LIST_HEAD(&pstDevRes->stDrvChnListHead);
        CamOsRwsemInit(&pstDevRes->stDevMutex);
        CamOsSpinInit(&pstDevRes->stSpinlock);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_PortParamInit(MI_VIF_GROUP groupId)
{
    MI_U32                  u32DevId    = 0;
    MI_U32                  u32VifPort  = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];

    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_PER_GROUP; u32DevId++)
    {
        MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[u32DevId];

        for (u32VifPort = 0; u32VifPort < MI_VIF_PORT_NUM_MAX; u32VifPort++)
        {
            MI_VIF_IMPL_PortRes_t *pstDevPortRes = &pstDevRes->stPortRes[u32VifPort];

            pstDevPortRes->u16InitAtom               = 1;
            pstDevPortRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            pstDevPortRes->stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
            pstDevPortRes->u8LastPhylayoutType       = 0xff;
            pstDevPortRes->u32OutputNum              = 0;
            CAM_OS_INIT_LIST_HEAD(&pstDevPortRes->stDrvOutputListHead);
            CAM_OS_INIT_LIST_HEAD(&pstDevPortRes->stBufferListHead);
            CamOsSpinInit(&pstDevPortRes->stBufferSpinlock);
        }
    }

    return MI_SUCCESS;
}

static void _MI_VIF_IMPL_InputNodeFree(MI_VIF_IMPL_GroupRes_t *pstGroupRes)
{
    MI_VIF_IMPL_InputNode_t *pos = NULL;
    MI_VIF_IMPL_InputNode_t *n   = NULL;

    if (!CAM_OS_LIST_EMPTY_CAREFUL(&pstGroupRes->stDrvInputListHead))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, n, &pstGroupRes->stDrvInputListHead, stInputListNode)
        {
            CAM_OS_LIST_DEL(&pos->stInputListNode);
            CamOsMemRelease(pos);
        }
    }
    pstGroupRes->u32InputNum = 0;
}

static MI_S32 _MI_VIF_IMPL_GroupStitchCfg(MI_VIF_GROUP groupId, MI_U32 StitchMask)
{
    MI_S32                   s32Ret          = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t  *pstGroupRes     = &gp_stVifModRes->stGroupRes[groupId];
    MI_U32                   u32InputId      = 0;
    MI_VIF_IMPL_InputNode_t *pstDrvInputNode = NULL;

    if (!StitchMask)
    {
        StitchMask = 1 << groupId;
    }

    while (StitchMask)
    {
        if (StitchMask & 1)
        {
            pstDrvInputNode = CamOsMemAlloc(sizeof(MI_VIF_IMPL_InputNode_t));
            if (!pstDrvInputNode)
            {
                DBG_ERR(834, "group %d, input %d, mem alloc failed !!!\n", groupId, u32InputId);
                return MI_ERR_VIF_NOMEM;
            }
            CamOsMemset(pstDrvInputNode, 0, sizeof(MI_VIF_IMPL_InputNode_t));
            DBG_KMSG(839, "Group %d add input %d \n", groupId, u32InputId);
            pstDrvInputNode->stDrvInputRes = &gp_stVifModRes->stDrvRes.stDrvInputRes[u32InputId];
            CAM_OS_LIST_ADD_TAIL(&pstDrvInputNode->stInputListNode, &pstGroupRes->stDrvInputListHead);
            pstGroupRes->u32InputNum++;
        }
        u32InputId++;
        StitchMask = StitchMask >> 1;
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GroupCfg(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32                  s32Ret      = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];

    _MI_VIF_IMPL_InputNodeFree(pstGroupRes);
    s32Ret = _MI_VIF_IMPL_GroupStitchCfg(groupId, pstGroupAttr->u32GroupStitchMask);
    if (s32Ret)
    {
        return s32Ret;
    }

    s32Ret = MI_VIF_DRVCFG_GroupSetConfig(pstGroupAttr, groupId);

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_SingleChnDevCfg(MI_VIF_DEV devId, MI_VIF_DevAttr_t *stDevAttr)
{
    MI_S32                   s32Ret         = MI_SUCCESS;
    MI_U32                   u32ChnId       = devId;
    MI_VIF_IMPL_GroupRes_t  *pstGroupRes    = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(devId)];
    MI_VIF_IMPL_DevRes_t    *pstDevRes      = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];
    MI_VIF_IMPL_ChnNode_t   *pstDrvChnNode  = NULL;
    MI_VIF_IMPL_InputNode_t *pos            = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstGroupRes->stDrvInputListHead, stInputListNode)
    {
        if (pstGroupRes->u32GroupMapCnt > 1)
        {
            u32ChnId = pos->stDrvInputRes->u32InputId * MI_VIF_DEV_NUM_PER_GROUP;
        }
        pstDrvChnNode = CamOsMemAlloc(sizeof(MI_VIF_IMPL_ChnNode_t));
        if (!pstDrvChnNode)
        {
            DBG_ERR(895, "devId %d, u32ChnId %d, mem alloc failed !!!\n", devId, u32ChnId);
            return MI_ERR_VIF_NOMEM;
        }
        DBG_KMSG(899, "Dev %u add channel %u \n", devId, u32ChnId);
        pstDrvChnNode->stDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[u32ChnId];
        CAM_OS_LIST_ADD_TAIL(&pstDrvChnNode->stChnListNode, &pstDevRes->stDrvChnListHead);
        pstDevRes->u32ChnNum++;
    }
    pstDevRes->u32MainChnId = devId;

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_MultiChnDevCfg(MI_VIF_DEV devId, MI_VIF_DevAttr_t *stDevAttr)
{
    MI_S32                   s32Ret         = MI_SUCCESS;
    MI_U32                   groupId        = MI_VIF_GROUP_OF(devId);
    MI_U32                   u32ChnId       = 0;
    MI_VIF_IMPL_GroupRes_t  *pstGroupRes    = &gp_stVifModRes->stGroupRes[groupId];
    MI_U32                   u32ChnPerInput = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_VIF_IMPL_DevRes_t    *pstDevRes      = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];
    MI_VIF_IMPL_ChnNode_t   *pstDrvChnNode  = NULL;
    MI_VIF_IMPL_InputNode_t *pos            = NULL;

    if (u32ChnPerInput > MI_VIF_DEV_NUM_PER_GROUP)
    {
        return MI_ERR_VIF_INVALID_PARA;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstGroupRes->stDrvInputListHead, stInputListNode)
    {
        u32 u32TempChnId = 0;

        for (u32TempChnId = 0; u32TempChnId < u32ChnPerInput; u32TempChnId++)
        {
            u32ChnId      = pos->stDrvInputRes->u32InputId * MI_VIF_DEV_NUM_PER_GROUP + u32TempChnId;
            pstDrvChnNode = CamOsMemAlloc(sizeof(MI_VIF_IMPL_ChnNode_t));
            if (!pstDrvChnNode)
            {
                DBG_ERR(957, "devId %d, u32ChnId %d, mem alloc failed !!!\n", devId, u32ChnId);
                return MI_ERR_VIF_NOMEM;
            }
            MI_VIF_DEBUG_API(__FUNCTION__, 961, "Dev %u add channel %u \n", devId, u32ChnId);
            CamOsMemset(pstDrvChnNode, 0, sizeof(MI_VIF_IMPL_ChnNode_t));
            pstDrvChnNode->stDrvChnRes          = &gp_stVifModRes->stDrvRes.stDrvChnRes[u32ChnId];
            pstDrvChnNode->stDrvChnRes->eStatus = E_VIF_OUTPUT_STATUS_WORKING;
            CAM_OS_LIST_ADD(&pstDrvChnNode->stChnListNode, &pstDevRes->stDrvChnListHead);
            pstDevRes->u32ChnNum++;
        }
    }
    pstDevRes->u32MainChnId = devId;

    return s32Ret;
}

static void _MI_VIF_IMPL_OutputNodeFree(MI_VIF_IMPL_PortRes_t *pstDevPortRes)
{
    MI_VIF_IMPL_OutputNode_t *pos = NULL;
    MI_VIF_IMPL_OutputNode_t *n   = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, n, &pstDevPortRes->stDrvOutputListHead, stOutputListNode)
    {
        MI_VIF_DEBUG_API(__FUNCTION__, 982, "Port %u Del output %u \n", pstDevPortRes->u8PortId, pos->stDrvOutputRes->u32OutputId);
        pos->stDrvOutputRes->eStatus      = E_VIF_OUTPUT_STATUS_READY;
        pos->stDrvOutputRes->u32BindChnId = 0xff;
        MI_VIF_DRVCFG_FreePipe(pos->stDrvOutputRes->u32OutputId);
        CAM_OS_LIST_DEL(&pos->stOutputListNode);
        CamOsMemRelease(pos);
    }
    pstDevPortRes->u32OutputNum = 0;
}

static void _MI_VIF_IMPL_ChnNodeFree(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_VIF_IMPL_ChnNode_t *pos = NULL;
    MI_VIF_IMPL_ChnNode_t *n   = NULL;

    if (!CAM_OS_LIST_EMPTY(&pstDevRes->stDrvChnListHead))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, n, &pstDevRes->stDrvChnListHead, stChnListNode)
        {
            MI_VIF_DEBUG_API(__FUNCTION__, 1000, "Dev %u Del channel %u \n", pstDevRes->u8DevId, pos->stDrvChnRes->u32ChnId);
            CAM_OS_LIST_DEL(&pos->stChnListNode);
            CamOsMemRelease(pos);
        }
    }
    pstDevRes->u32ChnNum = 0;
}

MI_S32 MI_VIF_IMPL_DevCfg(MI_VIF_DEV devId, MI_VIF_DevAttr_t *stDevAttr)
{
    MI_S32                  s32Ret      = MI_SUCCESS;
    MI_U32                  groupId     = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes   = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];

    _MI_VIF_IMPL_ChnNodeFree(pstDevRes);
    switch (pstGroupRes->stGroupAttr.eIntfMode)
    {
        case E_MI_VIF_MODE_DIGITAL_CAMERA:
        case E_MI_VIF_MODE_MIPI:
        case E_MI_VIF_MODE_LVDS:
            if (MI_VIF_CHECK_IsBayer(stDevAttr->eInputPixel)
                && (pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_VC || pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_COMPVS))
            {
                s32Ret = _MI_VIF_IMPL_MultiChnDevCfg(devId, stDevAttr);
            }
            else
            {
                s32Ret = _MI_VIF_IMPL_SingleChnDevCfg(devId, stDevAttr);
            }
            break;
        case E_MI_VIF_MODE_BT656:
        case E_MI_VIF_MODE_BT1120_STANDARD:
        case E_MI_VIF_MODE_BT1120_INTERLEAVED:
            s32Ret = _MI_VIF_IMPL_SingleChnDevCfg(devId, stDevAttr);
            break;
        default:
            DBG_WRN(1038, "Dev %d intf mode %d error\n", devId, pstGroupRes->stGroupAttr.eIntfMode);
            return MI_VIF_FAIL;
    }

    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VIF_DRVCFG_DevSetConfig(devId, stDevAttr);
    }
    if (s32Ret)
    {
        _MI_VIF_IMPL_ChnNodeFree(pstDevRes);
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_FixedOutputCfg(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes, VifOutputType_e eOutputType)
{
    MI_S32                      s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_ChnNode_t      *pos              = NULL;
    MI_VIF_IMPL_OutputNode_t   *pstDrvOutputNode = NULL;
    MI_VIF_IMPL_DrvOutputRes_t *pstDrvOutputRes  = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstDevRes->stDrvChnListHead, stChnListNode)
    {
        MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = pos->stDrvChnRes;
        MI_U32                   chnId        = pstDrvChnRes->u32ChnId;
        MI_U32                   u32OutputId  = pstDrvChnRes->u32ChnNeedUseOutputId;

        if (u32OutputId >= MI_VIF_DRV_OUTPUT_NUM)
        {
            s32Ret = MI_VIF_FAIL;
            goto ERR;
        }

        pstDrvOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32OutputId];
        if (pstDrvOutputRes->stDrvOutputCap.output_type != eOutputType)
        {
            s32Ret = MI_VIF_FAIL;
            goto ERR;
        }

        pstDrvOutputNode = CamOsMemAlloc(sizeof(MI_VIF_IMPL_OutputNode_t));
        if (!pstDrvOutputNode)
        {
            DBG_ERR(1081, "Chn %d, Output %d, mem alloc failed !!!\n", chnId, u32OutputId);
            s32Ret = MI_ERR_VIF_NOMEM;
            goto ERR;
        }

        pstDrvOutputNode->stDrvOutputRes = pstDrvOutputRes;
        pstDrvOutputRes->u32BindChnId    = chnId;
        CAM_OS_LIST_ADD_TAIL(&pstDrvOutputNode->stOutputListNode, &pstPortRes->stDrvOutputListHead);
        pstPortRes->u32OutputNum++;
        DBG_KMSG(1091, "Chn %u add output %u \n", chnId, u32OutputId);
    }

    return s32Ret;

ERR:
    _MI_VIF_IMPL_OutputNodeFree(pstPortRes);
    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_AutoOutputCfg(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes, VifOutputType_e eOutputType)
{
    MI_S32                      s32Ret           = MI_SUCCESS;
    MI_U32                      u32TempId        = 0;
    MI_U32                      u32Pipe          = 0;
    MI_VIF_IMPL_ChnNode_t      *pos              = NULL;
    MI_VIF_IMPL_OutputNode_t   *pstDrvOutputNode = NULL;
    MI_VIF_IMPL_DrvOutputRes_t *pstDrvOutputRes  = NULL;
    MI_VIF_IMPL_ModRes_t       *pstModuleRes     = gp_stVifModRes;
    MI_U32                      u32GroupId       = MI_VIF_GROUP_OF(pstDevRes->u8DevId);
    MI_VIF_IMPL_GroupRes_t     *pstGroupRes      = &gp_stVifModRes->stGroupRes[u32GroupId];
    MI_U16                      u16SclEn         = 0;
    DRV_VIF_AiPipeMsg_t         stPipeMsg;
    DRV_VIF_AiPipeParam_t       stPipeParam = {0};

    CamOsMutexLock(&pstModuleRes->stMutex);
    CamOsMemset(&stPipeMsg, 0, sizeof(DRV_VIF_AiPipeMsg_t));
    u16SclEn = eOutputType == E_DRV_VIF_OUTPUT_TYPE_REAL_SCL ? 1 : 0;
    DBG_KMSG(1122, "vif_group %u bindmode %u sclen %u hdr %u aibnrtype %u aihdrtype %u metamask %u\n", u32GroupId, pstPortRes->stBindSetting.u16BindMode,
             u16SclEn, pstGroupRes->stGroupAttr.eHDRType, pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiBnrAttr.eAiSourceType,
             pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiHdrAttr.bAiHdrEn, pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask);

    stPipeParam.grp_id    = u32GroupId;
    stPipeParam.bind_mode = pstPortRes->stBindSetting.u16BindMode;
    stPipeParam.scl_en    = u16SclEn;
    stPipeParam.hdr_type  = pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_VC || pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_COMPVS;
    stPipeParam.ai_bnr_type = pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiBnrAttr.eAiSourceType;
    stPipeParam.ai_hdr_en   = pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiHdrAttr.bAiHdrEn;
    stPipeParam.sta_mask    = pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask;
    if (CamOsAtomicRead(&pstModuleRes->u32RealtimeBindCnt) > 1)
    {
        stPipeParam.enable_virt = TRUE;
    }

    s32Ret = MI_VIF_DRVCFG_GetAiPipeId(stPipeParam, &stPipeMsg);
    if (s32Ret)
    {
        goto ERR;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstDevRes->stDrvChnListHead, stChnListNode)
    {
        MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = pos->stDrvChnRes;
        MI_U32                   chnId        = pstDrvChnRes->u32ChnId;
        MI_U32                   u32OutputId  = MI_VIF_DRV_OUTPUT_NUM;

        if (pstGroupRes->u32GroupMapCnt > 1 && pstPortRes->u32OutputNum)
        {
            stPipeParam.grp_id = MI_VIF_GROUP_OF(chnId);
            s32Ret             = MI_VIF_DRVCFG_GetAiPipeId(stPipeParam, &stPipeMsg);
            if (s32Ret)
            {
                goto ERR;
            }
            u32TempId = stPipeMsg.pipe_tab[0][1];
        }
        else
        {
            if (!pstPortRes->u32OutputNum)
            {
                u32TempId = stPipeMsg.pipe_tab[0][1];
                CamOsPrintf("u32TempId:%d\n", u32TempId);
            }
            else if (pstPortRes->u32OutputNum == 1)
            {
                u32TempId = stPipeMsg.pipe_tab[1][1];
            }
        }

        pstDrvOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32TempId];
        if (pstDrvOutputRes->eStatus == E_VIF_OUTPUT_STATUS_READY && pstDrvOutputRes->stDrvOutputCap.output_type == eOutputType)
        {
            pstDrvOutputRes->eStatus = E_VIF_OUTPUT_STATUS_WORKING;
            u32OutputId              = u32TempId;
        }
        else if (CamOsAtomicRead(&pstModuleRes->u32RealtimeBindCnt) > 1)
        {
            u32 u32VirtOutputId = 0;

            for (u32VirtOutputId = MI_VIF_VIRT_OUTPUT_ID_START; u32VirtOutputId < MI_VIF_DRV_OUTPUT_NUM; u32VirtOutputId++)
            {
                pstDrvOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32VirtOutputId];
                if (pstDrvOutputRes->eStatus == E_VIF_OUTPUT_STATUS_READY && pstDrvOutputRes->stDrvOutputCap.output_type == eOutputType)
                {
                    pstDrvOutputRes->eStatus = E_VIF_OUTPUT_STATUS_WORKING;
                    u32OutputId              = u32VirtOutputId;
                    break;
                }
            }
        }
        else
        {
            DBG_ERR(1207, "Chn %u pipe_id %u alloc failed, status %u type %u\n", chnId, u32TempId, pstDrvOutputRes->eStatus,
                    pstDrvOutputRes->stDrvOutputCap.output_type);
            s32Ret = MI_VIF_FAIL;
            goto ERR;
        }

        if (u32OutputId >= MI_VIF_DRV_OUTPUT_NUM)
        {
            DBG_ERR(1216, "Outputid:%d over range:%d", u32OutputId, MI_VIF_DRV_OUTPUT_NUM);
            s32Ret = MI_VIF_FAIL;
            goto ERR;
        }

        pstDrvOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32OutputId];
        CamOsMemcpy(&pstDrvOutputRes->stPipeMsg, &stPipeMsg, sizeof(DRV_VIF_AiPipeMsg_t));
        pstDrvOutputNode = CamOsMemAlloc(sizeof(MI_VIF_IMPL_OutputNode_t));
        if (!pstDrvOutputNode)
        {
            DBG_ERR(1227, "Chn %d, Output %d, mem alloc failed !!!\n", chnId, u32OutputId);
            pstDrvOutputRes->eStatus = E_VIF_OUTPUT_STATUS_READY;
            s32Ret                   = MI_ERR_VIF_NOMEM;
            goto ERR;
        }

        pstDrvOutputNode->stDrvOutputRes = pstDrvOutputRes;
        pstDrvOutputRes->u32BindChnId    = chnId;
        pstDrvChnRes->u32OutputId        = pstDrvOutputNode->stDrvOutputRes->u32OutputId;
        CAM_OS_LIST_ADD_TAIL(&pstDrvOutputNode->stOutputListNode, &pstPortRes->stDrvOutputListHead);
        pstPortRes->u32OutputNum++;
        DBG_KMSG(1237, "Chn %u add output %u \n", chnId, u32OutputId);
    }

    goto EXIT;

ERR:
    _MI_VIF_IMPL_OutputNodeFree(pstPortRes);
    for (u32Pipe = 0; u32Pipe < stPipeMsg.pipe_cnt && u32Pipe < 2; u32Pipe++)
    {
        u32TempId = stPipeMsg.pipe_tab[u32Pipe][1];
        if (u32TempId < MI_VIF_DRV_OUTPUT_NUM && gp_stVifModRes->stDrvRes.stDrvOutputRes[u32TempId].eStatus == E_VIF_OUTPUT_STATUS_READY)
        {
            MI_VIF_DRVCFG_FreePipe(u32TempId);
        }
    }
EXIT:
    CamOsMutexUnlock(&pstModuleRes->stMutex);
    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_FramePortCfg(MI_VIF_DEV devId, MI_VIF_PORT portId)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t        *pstDevRes        = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t       *pstPortRes       = &pstDevRes->stPortRes[portId];
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    VifOutputType_e              eNeedOutputType  = E_DRV_VIF_OUTPUT_TYPE_FRAME_BASE;

    if (pstPortRes->stBindModeInfo.eModId > E_MI_MODULE_ID_MAX)
    {
        return MI_VIF_FAIL;
    }

    if (pstPortRes->stBindSetting.u16BindMode & E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (pstPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_ISP)
        {
            eNeedOutputType = E_DRV_VIF_OUTPUT_TYPE_REAL_ISP;
        }
        else
        {
            eNeedOutputType = E_DRV_VIF_OUTPUT_TYPE_REAL_SCL;
        }
    }

    DBG_KMSG(1322, "PortConfig bind_mode %u bind_mod %u eNeedOutputType %u\n", pstPortRes->stBindSetting.u16BindMode, pstPortRes->stBindModeInfo.eModId,
             eNeedOutputType);
    if (pstModuleCtlAttr->bUseFixedOutput)
    {
        s32Ret = _MI_VIF_IMPL_FixedOutputCfg(pstDevRes, pstPortRes, eNeedOutputType);
    }
    else
    {
        s32Ret = _MI_VIF_IMPL_AutoOutputCfg(pstDevRes, pstPortRes, eNeedOutputType);
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_PortCfg(MI_VIF_DEV devId, MI_VIF_PORT portId)
{
    MI_S32                 s32Ret     = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t  *pstDevRes  = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[portId];

    if (pstPortRes->u8RefCnt)
    {
        return MI_SUCCESS;
    }

    if (CAM_OS_LIST_EMPTY(&pstDevRes->stDrvChnListHead))
    {
        DBG_KMSG(1349, "Dev%u input list is empty!", devId);
        return MI_VIF_FAIL;
    }

    if (CAM_OS_LIST_EMPTY(&pstPortRes->stDrvOutputListHead))
    {
        _MI_VIF_IMPL_OutputNodeFree(pstPortRes);
        s32Ret = _MI_VIF_IMPL_FramePortCfg(devId, portId);
        if (s32Ret)
        {
            return MI_VIF_FAIL;
        }
    }

    s32Ret = MI_VIF_DRVCFG_PortCfg(devId, portId);

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_WaitPortAllFrameDone(MI_VIF_DEV devId, MI_VIF_PORT portId)
{
    MI_VIF_GROUP              groupId        = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_DevRes_t     *pstDevRes      = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t    *pstPortRes     = &pstDevRes->stPortRes[portId];
    MI_VIF_IMPL_PortDbgInfo_t *pstPortDbgInfo = &pstPortRes->stPortDbgInfo;
    MI_U64                    u64Start       = 0;
    MI_U64                    u64Now         = 0;

    MI_VIF_NOW_US(u64Start);
    while (CamOsAtomicRead(&pstPortRes->stAtomTask))
    {
        MI_VIF_NOW_US(u64Now);
        if (u64Now - u64Start > MI_VIF_DISABLE_TIMEOUT_MS * 1000ULL)
        {
            DBG_ERR(1405, "group%d Dev %d port %d, %d tasks not done in %d ms\n", groupId, devId, portId, CamOsAtomicRead(&pstPortRes->stAtomTask),
                    MI_VIF_DISABLE_TIMEOUT_MS);
            return MI_ERR_VIF_BUSY;
        }
        _MI_VIF_IMPL_WakeUpSys(devId, pstDevRes);
        CamOsUsSleep(MI_VIF_FRAME_DONE_POLL_US);
    }

    pstPortDbgInfo->u16PortFps  = 0;
    pstPortDbgInfo->u16FloatFps = 0;
    pstPortRes->bFrc            = FALSE;
    CamOsMemset(pstPortRes->stDropFrameInfo, 0, sizeof(pstPortRes->stDropFrameInfo));

    if (!CAM_OS_LIST_EMPTY(&pstPortRes->stBufferListHead))
    {
        struct CamOsListHead_t *pos = NULL;
        struct CamOsListHead_t *n   = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstPortRes->stBufferListHead)
        {
            MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);

            if (pstVifBufferInfo)
            {
                if (pstVifBufferInfo->bSkipFrame != TRUE)
                {
                    DBG_WRN(1418, "group%d Dev %d port %d disable, still have buffer:0x%x\n", groupId, devId, portId, pstVifBufferInfo->phyAddr);
                }
                CAM_OS_LIST_DEL(pos);
                CamOsMemCacheFree(&pstDevRes->stDevCachePool, pstVifBufferInfo);
            }
        }
    }

    return MI_SUCCESS;
}

static void _MI_VIF_IMPL_ModDbgSetModRes(MI_VIF_IMPL_ModRes_t *pstModRest)
{
    if (gp_stVifModDbgParams)
    {
        gp_stVifModDbgParams->pstVifModRes = pstModRest;
    }
}

static MI_S32 _MI_VIF_IMPL_ModDbgParamsInit(MI_VIF_IMPL_ModRes_t *pstModRest)
{
    if (gp_stVifModDbgParams)
    {
        DBG_WRN(1442, "MI_VIF already Inited, return ok !\n");
        return MI_SUCCESS;
    }

    gp_stVifModDbgParams = CamOsMemAlloc(sizeof(MI_VIF_IMPL_ModDbgParams_t));
    if (!gp_stVifModDbgParams)
    {
        DBG_ERR(1447, "debug params alloc fail \n");
        return MI_ERR_VIF_NOMEM;
    }
    CamOsMemset(gp_stVifModDbgParams, 0, sizeof(MI_VIF_IMPL_ModDbgParams_t));
    gp_stVifModDbgParams->pstVifProcfsOps = CamOsMemAlloc(sizeof(MI_VIF_IMPL_ProcfsOps_t));
    if (!gp_stVifModDbgParams->pstVifProcfsOps)
    {
        DBG_ERR(1452, "debug functions alloc fail \n");
        CamOsMemRelease(gp_stVifModDbgParams);
        gp_stVifModDbgParams = NULL;
        return MI_ERR_VIF_NOMEM;
    }
    CamOsMutexInit(&gp_stVifModDbgParams->tLock);
    gp_stVifModDbgParams->pstVifModRes = pstModRest;
    CamOsMemset(gp_stVifModDbgParams->pstVifProcfsOps, 0, sizeof(MI_VIF_IMPL_ProcfsOps_t));
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_InputStream     = MI_VIF_DRVCFG_StreamOnOff;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_Datagen         = MI_VIF_DRVCFG_DataGen;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_PatGen          = MI_VIF_DRVCFG_PatGen;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_PortStatQuery   = MI_VIF_DRVCFG_PortStatQuery;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_QueryFrameInfo  = MI_VIF_DRVCFG_QueryFrameInfo;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_TRANS_PixelToString    = MI_VIF_TRANS_PixelToString;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_DisableOutputPort = MI_VIF_IMPL_DisableOutputPort;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_EnableOutputPort  = MI_VIF_IMPL_EnableOutputPort;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_LockDev           = MI_VIF_IMPL_LockDev;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_UnLockDev         = MI_VIF_IMPL_UnLockDev;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_SetOutputPortAttr = MI_VIF_IMPL_SetOutputPortAttr;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_SetClk           = MI_VIF_DEBUG_SetClk;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetClk           = MI_VIF_DEBUG_GetClk;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetClkRateByIdx  = MI_VIF_DEBUG_GetClkRateByIdx;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetClkDfs        = MI_VIF_DEBUG_GetClkDfs;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetInts          = MI_VIF_DEBUG_GetInts;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetInfo          = MI_VIF_DEBUG_GetInfo;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetWdmaInt       = MI_VIF_DEBUG_GetWdmaInt;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_HWReset          = MI_VIF_DEBUG_HWReset;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetHwTimer       = MI_VIF_DEBUG_GetHwTimer;
    g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_VIF, gp_stVifModDbgParams);

    return MI_SUCCESS;
}

static void _MI_VIF_IMPL_ModDbgParamsDeinit(void)
{
    if (gp_stVifModDbgParams)
    {
        CamOsMutexDestroy(&gp_stVifModDbgParams->tLock);
        CamOsMemRelease(gp_stVifModDbgParams->pstVifProcfsOps);
        CamOsMemRelease(gp_stVifModDbgParams);
        gp_stVifModDbgParams = NULL;
    }
}

static MI_S32 _MI_VIF_IMPL_SkipFrame(MI_U32 u32GroupId, MI_U32 u32SkipCnt)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes   = NULL;
    MI_U8                   u8DevId     = 0;

    if (u32GroupId >= MI_VIF_GROUP_NUM_MAX)
    {
        return MI_VIF_FAIL;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[u32GroupId];
    for (u8DevId = 0; u8DevId < MI_VIF_DEV_NUM_PER_GROUP; u8DevId++)
    {
        pstDevRes = &pstGroupRes->stDevRes[u8DevId];
        if (pstDevRes->bEnable && u32SkipCnt && pstDevRes->u32EnqueCnt)
        {
            CamOsPrintf("[VIF] Group %d Dev %d skip %u frame", u32GroupId, u8DevId, u32SkipCnt);
            MI_VIF_DRVCFG_StreamOnOff(pstDevRes->u8DevId, FALSE, TRUE);
            pstDevRes->u32SkipCnt = u32SkipCnt * pstDevRes->u32ChnNum;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_StreamOnOff(MI_VIF_DEV devId, MI_BOOL bOnOff)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_U32                u32SnrStu  = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes  = MI_VIF_DEV_RES(devId);
    MI_BOOL               bFrameSync = TRUE;

    if (!bOnOff)
    {
        s32Ret = MI_VIF_DRVCFG_StreamOnOff(devId, bOnOff, TRUE);
    }
    else if (pstDevRes->bNeedVifUnmask)
    {
        MI_VIF_DRVCFG_GetSensorStatus(devId, &u32SnrStu);
        bFrameSync = u32SnrStu == E_MI_SNR_PM_SUSPEND ? FALSE : TRUE;
        s32Ret     = MI_VIF_DRVCFG_StreamOnOff(devId, bOnOff, bFrameSync);
        DBG_KMSG(1533, "snrPmSts:%d, frameSync:%d\n", u32SnrStu, bFrameSync);
        pstDevRes->bNeedVifUnmask = FALSE;
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_DeInitAllGroupDevPort(void)
{
    MI_VIF_PORT  u32VifPort = 0;
    MI_VIF_DEV   u32VifDev  = 0;
    MI_VIF_GROUP groupId    = 0;
    MI_S32       s32Ret     = MI_SUCCESS;

    for (groupId = 0; groupId < MI_VIF_GROUP_NUM_MAX; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];

        if (!pstGroupRes->bCreate)
        {
            continue;
        }

        for (u32VifDev = MI_VIF_DEV_NUM_PER_GROUP; u32VifDev > 0; u32VifDev--)
        {
            MI_VIF_IMPL_DevRes_t *pstDevRes         = &pstGroupRes->stDevRes[u32VifDev - 1];
            MI_U32                u32VifModuleDevId = groupId * MI_VIF_DEV_NUM_PER_GROUP + u32VifDev - 1;

            if (!pstDevRes->bEnable)
            {
                continue;
            }

            for (u32VifPort = 0; u32VifPort < MI_VIF_PORT_NUM_MAX; u32VifPort++)
            {
                MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32VifPort];
                MI_SYS_ChnPort_t       stSrcChnPort;

                if (!pstPortRes->bEnable)
                {
                    continue;
                }

                stSrcChnPort.eModId    = E_MI_MODULE_ID_VIF;
                stSrcChnPort.u32DevId  = u32VifModuleDevId;
                stSrcChnPort.u32ChnId  = 0;
                stSrcChnPort.u32PortId = u32VifPort;
                g_miSysInternalApis.mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                MI_VIF_IMPL_DisableOutputPort(u32VifModuleDevId, u32VifPort);
            }
            MI_VIF_IMPL_DisableDev(u32VifModuleDevId);
        }
        if (MI_VIF_IMPL_DestroyDevGroup(groupId, FALSE))
        {
            s32Ret = MI_ERR_VIF_BUSY;
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_Insmod(void)
{
    MI_U32 u32DevId   = 0;
    MI_U32 u32IrqType = 0;

    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_MAX; u32DevId++)
    {
        for (u32IrqType = 0; u32IrqType < E_MI_VIF_IRQ_MAX; u32IrqType++)
        {
            CAM_OS_INIT_LIST_HEAD(&g_stCallBackList[u32DevId][u32IrqType].stCBListHead);
            CamOsSpinInit(&g_stCallBackList[u32DevId][u32IrqType].stCBSpinLock);
        }
    }
    MI_VIF_MODPARAM_InitExtraCtlParam();
    MI_VIF_CJSONPARSER_LoadExternalConfig(g_pVifExternalConfig);
    _MI_VIF_IMPL_ModDbgParamsInit(NULL);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_Rmmod(void)
{
    if (g_bDeInitPending)
    {
        MI_VIF_IMPL_DeInit();
    }
    _MI_VIF_IMPL_ModDbgParamsDeinit();

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_Init(void)
{
    MI_S32                s32Ret          = MI_SUCCESS;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = NULL;

    MI_VIF_DEBUG_API(__FUNCTION__, 1616, ">>");
    if (!gp_stVifModDbgParams)
    {
        s32Ret = _MI_VIF_IMPL_ModDbgParamsInit(NULL);
        if (s32Ret)
        {
            return s32Ret;
        }
    }
    if (!gp_stVifModRes)
    {
        gp_stVifModRes = CamOsMemAlloc(sizeof(MI_VIF_IMPL_ModRes_t));
        if (!gp_stVifModRes)
        {
            DBG_ERR(1623, "gp_stVifModRes alloc fail \n");
            return MI_VIF_ERR_MODRES_ALLOC;
        }
    }

    pstVifModuleRes = gp_stVifModRes;
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(1629, (char *)__FUNCTION__);
    if (g_bDeInitPending)
    {
        g_bDeInitPending = FALSE;
        return MI_SUCCESS;
    }

    if (pstVifModuleRes->u8InitCnt++)
    {
        DBG_WRN(1632, "MI_VIF already Inited, return ok !\n");
        return MI_SUCCESS;
    }

    CamOsMutexLock(&gp_stVifModDbgParams->tLock);
    _MI_VIF_IMPL_ModDbgSetModRes(gp_stVifModRes);
    DBG_KMSG(1639, "DRV_VIF_Init\n");
    s32Ret = MI_VIF_DRVCFG_Init(E_DRV_VIF_STATUS_ON);
    if (s32Ret)
    {
        DBG_ERR(1642, "DRV_VIF_Init failed!\n");
        goto DRV_INIT_FAIL;
    }

    CamOsMutexInit(&pstVifModuleRes->stMutex);
    CamOsMutexInit(&pstVifModuleRes->stIspCallBack.stIspCbMutex);
    pstVifModuleRes->stIspCallBack.pIspCbfp = NULL;
    pstVifModuleRes->eCurrChipIdx           = _mi_sys_GetPlatFormIdx();
    pstVifModuleRes->u32ChipRevision        = CamOsChipRevision();
    pstVifModuleRes->u32DevMultiMask        = 0;
    pstVifModuleRes->s32NewRealtimeCh       = -1;
    CamOsMemset(&pstVifModuleRes->stMonitorHandle, 0, sizeof(MI_VIF_IMPL_SensorMonitorInfo_t));
    CamOsAtomicSet(&pstVifModuleRes->u32RealtimeBindCnt, 0);
    CamOsAtomicSet(&pstVifModuleRes->u32RealtimeTaskCnt, 0);
    DBG_KMSG(1659, "vif chipidx %d, version %d \n", pstVifModuleRes->eCurrChipIdx, pstVifModuleRes->u32ChipRevision);

    s32Ret = MI_VIF_MODPARAM_ModuleCtlInit();
    if (s32Ret)
    {
        DBG_ERR(1663, "VIF Module Control Attr init fail \n");
        goto MODCTL_INIT_FAIL;
    }

    if (pstVifModuleRes->pstModuleCtlAttr->u32VifClkRate)
    {
        u32 u32Rate = 0;

        DRV_VIF_ClkGetPreRate(0, E_VIF_CLK_TYPE_ISP, &u32Rate);
        if (!u32Rate)
        {
            DRV_VIF_ClkSetPreRate(0, E_VIF_CLK_TYPE_ISP, pstVifModuleRes->pstModuleCtlAttr->u32VifClkRate);
            DRV_VIF_ClkSetRate(0, E_VIF_CLK_TYPE_ISP, pstVifModuleRes->pstModuleCtlAttr->u32VifClkRate);
        }
    }

    s32Ret = _MI_VIF_IMPL_DrvResInit();
    if (s32Ret)
    {
        goto DRVRES_INIT_FAIL;
    }

    MI_VIF_WORKPOOL_ThreadWqInit(&g_stVifWorkPool, MI_VIF_WORKPOOL_PRIORITY, "MiVifThreadWq");
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SkipFrameCbRegister(g_vifToSnrCb);
    if (pstVifModuleRes->pstModuleCtlAttr->u32MulSnrRtValidCnt >= MI_VIF_MUL_SNR_RT_MIN)
    {
        g_mi_sensor_internal_apis.mi_sensor_RegisterSensorFSCb(_MI_VIF_IMPL_SensorPwmFSCallback, gp_stVifModRes);
    }
    CamOsMutexUnlock(&gp_stVifModDbgParams->tLock);
    MI_VIF_DEBUG_API(__FUNCTION__, 1696, "<<");

    return MI_SUCCESS;

DRVRES_INIT_FAIL:
    _MI_VIF_IMPL_DrvResDeInit();
MODCTL_INIT_FAIL:
    MI_VIF_MODPARAM_ModuleCtlDeInit();
    CamOsMutexDestroy(&pstVifModuleRes->stIspCallBack.stIspCbMutex);
    CamOsMutexDestroy(&pstVifModuleRes->stMutex);
    MI_VIF_DRVCFG_Deinit(E_DRV_VIF_STATUS_OFF);
DRV_INIT_FAIL:
    _MI_VIF_IMPL_ModDbgSetModRes(NULL);
    CamOsMemRelease(gp_stVifModRes);
    gp_stVifModRes = NULL;
    CamOsMutexUnlock(&gp_stVifModDbgParams->tLock);

    return E_MI_ERR_FAILED;
}

MI_S32 MI_VIF_IMPL_DeInit(void)
{
    MI_S32                s32Ret       = MI_SUCCESS;
    MI_VIF_IMPL_ModRes_t *pstModuleRes = gp_stVifModRes;

    MI_VIF_DEBUG_API(__FUNCTION__, 1705, ">>");
    if (!pstModuleRes || !pstModuleRes->u8InitCnt)
    {
        DBG_WRN(1711, "already DeInit\n");
        return MI_SUCCESS;
    }

    if (pstModuleRes->u8InitCnt > 1)
    {
        pstModuleRes->u8InitCnt--;
        DBG_WRN(1717, "have another bin connect MI_VIF not Deinit\n");
        return MI_SUCCESS;
    }

    DBG_INFO(1728, "MI_VIF_IMPL_DeInit !\n");
    s32Ret = _MI_VIF_IMPL_DeInitAllGroupDevPort();
    if (s32Ret)
    {
        DBG_ERR(1731, "a group is still busy, keep MI_VIF until the next exit\n");
        g_bDeInitPending = TRUE;
        return s32Ret;
    }

    g_bDeInitPending = FALSE;
    pstModuleRes->u8InitCnt = 0;
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SkipFrameCbUnRegister();
    if (pstModuleRes->pstModuleCtlAttr->u32MulSnrRtValidCnt >= MI_VIF_MUL_SNR_RT_MIN)
    {
        g_mi_sensor_internal_apis.mi_sensor_UnRegisterSensorFSCb();
    }

    DBG_KMSG(1731, "DRV_VIF_Deinit");
    CamOsMutexLock(&gp_stVifModDbgParams->tLock);
    s32Ret = MI_VIF_DRVCFG_Deinit(E_DRV_VIF_STATUS_OFF);
    if (s32Ret)
    {
        DBG_ERR(1735, "DRV_VIF_Deinit failed!\n");
        MI_SYS_PROC_BugOn(1736);
        CamOsMutexUnlock(&gp_stVifModDbgParams->tLock);
        return E_MI_ERR_FAILED;
    }

    MI_VIF_WORKPOOL_ThreadWqDeinit(&g_stVifWorkPool);
    _MI_VIF_IMPL_DrvResDeInit();
    CamOsMutexDestroy(&pstModuleRes->stMutex);
    CamOsMutexDestroy(&pstModuleRes->stIspCallBack.stIspCbMutex);
    pstModuleRes->stIspCallBack.pIspCbfp = NULL;
    MI_VIF_MODPARAM_ModuleCtlDeInit();
    _MI_VIF_IMPL_ModDbgSetModRes(NULL);
    CamOsMemRelease(gp_stVifModRes);
    gp_stVifModRes = NULL;
    MI_VIF_DEBUG_API(__FUNCTION__, 1754, "<<");
    CamOsMutexUnlock(&gp_stVifModDbgParams->tLock);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_LockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    CamOsRwsemDownWrite(&pstDevInfo->stDevMutex);
    pstDevInfo->stDevMutexInfo[0].s8DownFunction = pstDevInfo->stDevMutexInfo[1].s8DownFunction;
    pstDevInfo->stDevMutexInfo[0].u32DownLine    = pstDevInfo->stDevMutexInfo[1].u32DownLine;
    pstDevInfo->stDevMutexInfo[0].u64DownTime    = pstDevInfo->stDevMutexInfo[1].u64DownTime;
    pstDevInfo->stDevMutexInfo[1].s8DownFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32DownLine    = 1766;
    MI_VIF_NOW_US(pstDevInfo->stDevMutexInfo[1].u64DownTime);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_UnLockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    pstDevInfo->stDevMutexInfo[0].s8UpFunction = pstDevInfo->stDevMutexInfo[1].s8UpFunction;
    pstDevInfo->stDevMutexInfo[0].u32UpLine    = pstDevInfo->stDevMutexInfo[1].u32UpLine;
    pstDevInfo->stDevMutexInfo[0].u64UpTime    = pstDevInfo->stDevMutexInfo[1].u64UpTime;
    pstDevInfo->stDevMutexInfo[1].s8UpFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32UpLine    = 1779;
    MI_VIF_NOW_US(pstDevInfo->stDevMutexInfo[1].u64UpTime);
    CamOsRwsemUpWrite(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

static void _MI_VIF_IMPL_GroupDevFree(MI_VIF_IMPL_GroupRes_t *pstGroupRes)
{
    MI_U32                u32DevId  = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32                s32Ret    = MI_SUCCESS;

    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_PER_GROUP; u32DevId++)
    {
        pstDevRes = &pstGroupRes->stDevRes[u32DevId];
        if (pstDevRes->hMiDev)
        {
            s32Ret = g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
            if (s32Ret)
            {
                DBG_ERR(2076, "mi_sys_UnRegisterDev dev%d ret%X\n", u32DevId, s32Ret);
            }
        }
        CamOsRwsemDeinit(&pstDevRes->stDevMutex);
        CamOsMemset(pstDevRes, 0, sizeof(MI_VIF_IMPL_DevRes_t));
    }
}

static void _MI_VIF_IMPL_GroupAttrSave(MI_VIF_IMPL_GroupRes_t *pstGroupRes, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    CamOsMemcpy(&pstGroupRes->stGroupAttr, pstGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    if (pstGroupAttr->eHDRType != E_MI_VIF_HDR_TYPE_VC && pstGroupAttr->eHDRType != E_MI_VIF_HDR_TYPE_COMPVS)
    {
        pstGroupRes->stGroupAttr.eHDRFusionTpye = E_MI_VIF_HDR_FUSION_TYPE_NONE;
    }
}

MI_S32 MI_VIF_IMPL_CreateDevGroup(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_IMPL_GroupRes_t      *pstGroupRes      = NULL;
    MI_VIF_IMPL_DevRes_t        *pstDevRes        = NULL;
    MI_VIF_DEV                   u32DevId         = 0;
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    MI_VIF_CHECK_POINTER(1794, pstGroupAttr);
    MI_VIF_DEBUG_API(__FUNCTION__, 1796, "groupid %d, intfmode %d workmode %d, hdrtype %d, FusionTpye %d clkedge %d, Mclk %d groupmask %d ", groupId,
                     pstGroupAttr->eIntfMode, pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eHDRFusionTpye, pstGroupAttr->eClkEdge,
                     pstGroupAttr->eMclk, pstGroupAttr->u32GroupStitchMask);

    s32Ret = MI_VIF_CHECK_GroupAttr(pstGroupAttr, groupId);
    if (s32Ret)
    {
        DBG_ERR(1805, "groupid %d, check groupattr fail", groupId);
        goto EXIT;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    if (pstGroupRes->bCreate == TRUE)
    {
        DBG_WRN(1814, "group %d, have create \n", groupId);
        goto EXIT;
    }

    pstGroupRes->stGroupAttr.u32GroupStitchMask = pstGroupAttr->u32GroupStitchMask;
    _MI_VIF_IMPL_GroupParamInit(groupId);
    _MI_VIF_IMPL_DevParamInit(pstGroupAttr, groupId);
    _MI_VIF_IMPL_PortParamInit(groupId);

    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_PER_GROUP; u32DevId++)
    {
        mi_sys_ModuleDevInfo_t *pstModInfo     = NULL;
        MI_U32                  u32ModuleDevId = groupId * MI_VIF_DEV_NUM_PER_GROUP + u32DevId;

        pstDevRes  = &pstGroupRes->stDevRes[u32DevId];
        pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
        if (!pstModInfo)
        {
            DBG_ERR(1832, "Group %d, dev %d alloc sys moduleinfo fail \n", groupId, u32DevId);
            s32Ret = MI_ERR_VIF_NOMEM;
            goto FAIL;
        }
        CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
        pstModInfo->eModuleId                                         = E_MI_MODULE_ID_VIF;
        pstModInfo->u8DevId                                           = u32ModuleDevId;
        pstModInfo->u8DevInputPortNum                                 = 0;
        pstModInfo->u8DevOutputPortNum                                = MI_VIF_PORT_NUM_MAX;
        pstModInfo->u16DevChnNum                                      = 1;
        pstModInfo->u8DevPassNum                                      = 1;
        pstModInfo->astDevPassOps[0].OnPrepareAsyncOutputTaskMetaInfo = MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo;
        pstModInfo->astDevPassOps[0].EnqueueAsyncOutputTask           = MI_VIF_PASS_EnqueueOutputTaskDev;
        pstModInfo->astDevPassOps[0].BarrierAsyncOutputTask           = MI_VIF_PASS_BarrierOutputTaskDev;
        pstModInfo->astDevPassOps[0].CheckOutputTaskStatus            = MI_VIF_PASS_CheckOutputTaskStatusDev;
        pstModInfo->astDevPassOps[0].DequeueOutputTask                = MI_VIF_PASS_DequeueOutputTaskDev;
        pstModInfo->astDevPassOps[0].OnPollingAsyncOutputTaskConfig   = MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev;
        pstModInfo->astDevPassOps[0].OnOutputPortBufRelease           = MI_VIF_PASS_OnOutputPortBufReleaseDev;
        pstModInfo->astDevPassOps[0].OnGetInputPortBindCapability     = NULL;
        pstModInfo->astDevPassOps[0].OnGetOutputPortBindCapability    = MI_VIF_PASS_OnGetOutputPortBindCapability;
        pstModInfo->astDevPassOps[0].OnBindInputPort                  = MI_VIF_PASS_OnBindInputPort;
        pstModInfo->astDevPassOps[0].OnUnBindInputPortPost            = MI_VIF_PASS_OnUnBindInputPort;
        pstModInfo->astDevPassOps[0].OnBindOutputPort                 = MI_VIF_PASS_OnBindOutputPort;
        pstModInfo->astDevPassOps[0].OnUnBindOutputPortPost           = MI_VIF_PASS_OnUnBindOutputPort;
        pstModInfo->astDevPassOps[0].OnPmSuspendNotify                = MI_VIF_PASS_OnPmSuspendNotify;
        pstModInfo->astDevPassOps[0].OnSuspend                        = MI_VIF_PASS_OnSuspend;
        pstModInfo->astDevPassOps[0].OnPmResumeNotify                 = MI_VIF_PASS_OnPmResumeNotify;
        pstModInfo->astDevPassOps[0].OnResume                         = MI_VIF_PASS_OnResume;
        pstModInfo->u8ThreadPriority                                  = pstModuleCtlAttr->u32threadPriority;
        pstModInfo->u16CpuMaskAffinity                                = pstModuleCtlAttr->u32CpuMaskAffinity;
        DBG_KMSG(1864, "dev:%u, res:%d, ThreadPriority:%u, CpuMaskAffinity:%u\n", pstModInfo->u8DevId, pstDevRes->u8DevId, pstModInfo->u8ThreadPriority,
                 pstModInfo->u16CpuMaskAffinity);

        pstDevRes->hMiDev = g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, pstDevRes, gp_stVifModDbgParams, MI_DEVICE_GetSelfDir_vif());
        CamOsMemRelease(pstModInfo);
        if (!pstDevRes->hMiDev)
        {
            DBG_ERR(1872, "register dev%d Fail\n", u32DevId);
            s32Ret = E_MI_ERR_FAILED;
            goto FAIL;
        }
        if (!pstModuleCtlAttr->bSupportIrq)
        {
            pstDevRes->bUseTimer = TRUE;
        }
    }

    s32Ret = MI_VIF_IMPL_GroupCfg(groupId, pstGroupAttr);
    if (s32Ret)
    {
        goto FAIL;
    }

    s32Ret = MI_VIF_DRVCFG_GroupEnable(groupId);
    if (s32Ret)
    {
        goto FAIL;
    }

    pstGroupRes->u32GroupMapCnt = pstGroupRes->u32InputNum;
    pstGroupRes->bCreate        = TRUE;
    pstGroupRes->bEnable        = TRUE;
    pstGroupRes->u8GroupId      = groupId;
    _MI_VIF_IMPL_GroupAttrSave(pstGroupRes, pstGroupAttr);
    goto EXIT;

FAIL:
    _MI_VIF_IMPL_InputNodeFree(pstGroupRes);
    _MI_VIF_IMPL_GroupDevFree(pstGroupRes);
    CamOsMemset(&pstGroupRes->stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
EXIT:
    MI_VIF_DEBUG_API(__FUNCTION__, 1909, "<<");
    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_GroupRestart(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_VIF_IMPL_GroupCfg(groupId, pstGroupAttr);
    if (s32Ret)
    {
        return s32Ret;
    }

    return MI_VIF_DRVCFG_GroupEnable(groupId);
}

MI_S32 MI_VIF_IMPL_SetDevGroupAttr(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_S32                  s32Ret      = MI_SUCCESS;

    MI_VIF_CHECK_POINTER(1918, pstGroupAttr);
    MI_VIF_DEBUG_API(__FUNCTION__, 1920,
                     "groupid %d, intfmode %d workmode %d, hdrtype %d, clkedge %d, Mclk %d, groupmask %d, aibnrtype %u aihdren %u", groupId,
                     pstGroupAttr->eIntfMode, pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eClkEdge, pstGroupAttr->eMclk,
                     pstGroupAttr->u32GroupStitchMask, pstGroupAttr->stAiIspAttr.stVifAiBnrAttr.eAiSourceType,
                     pstGroupAttr->stAiIspAttr.stVifAiHdrAttr.bAiHdrEn);

    s32Ret = MI_VIF_CHECK_GroupAttr(pstGroupAttr, groupId);
    if (s32Ret)
    {
        DBG_ERR(1930, "groupid %d, check groupattr fail", groupId);
        goto EXIT;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    if (pstGroupAttr->eClkEdge != pstGroupRes->stGroupAttr.eClkEdge || pstGroupAttr->eHDRType != pstGroupRes->stGroupAttr.eHDRType
        || pstGroupAttr->eMclk != pstGroupRes->stGroupAttr.eMclk || pstGroupAttr->eScanMode != pstGroupRes->stGroupAttr.eScanMode
        || pstGroupAttr->eWorkMode != pstGroupRes->stGroupAttr.eWorkMode
        || pstGroupAttr->stAiIspAttr.stVifAiBnrAttr.eAiSourceType != pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiBnrAttr.eAiSourceType
        || pstGroupAttr->stAiIspAttr.stVifAiHdrAttr.bAiHdrEn != pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiHdrAttr.bAiHdrEn)
    {
        if (pstGroupRes->bEnable == TRUE && pstGroupRes->bCreate == TRUE)
        {
            s32Ret = MI_VIF_DRVCFG_GroupDisable(groupId);
            if (!s32Ret)
            {
                s32Ret = _MI_VIF_IMPL_GroupRestart(groupId, pstGroupAttr);
            }

            if (s32Ret)
            {
                DBG_ERR(1955, "groupid %d, new attr fail 0x%x, go back to the old one\n", groupId, s32Ret);
                MI_VIF_DRVCFG_GroupDisable(groupId);
                if (_MI_VIF_IMPL_GroupRestart(groupId, &pstGroupRes->stGroupAttr))
                {
                    DBG_ERR(1958, "groupid %d, old attr fail too\n", groupId);
                }
                goto EXIT;
            }
            _MI_VIF_IMPL_GroupAttrSave(pstGroupRes, pstGroupAttr);
        }
    }

EXIT:
    MI_VIF_DEBUG_API(__FUNCTION__, 1971, "<<");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DestroyDevGroup(MI_VIF_GROUP groupId, MI_BOOL bForce)
{
    MI_S32                  s32Ret            = MI_SUCCESS;
    MI_VIF_DEV              u32DevId          = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes       = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes         = NULL;
    MI_U32                  u32VifModuleDevId = 0;
    MI_VIF_PORT             u32VifPort        = 0;

    MI_VIF_DEBUG_API(__FUNCTION__, 1985, "group id %d \n", groupId);
    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    if (bForce == TRUE && groupId < MI_VIF_GROUP_NUM_MAX)
    {
        for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_PER_GROUP; u32DevId++)
        {
            pstDevRes         = &pstGroupRes->stDevRes[u32DevId];
            u32VifModuleDevId = groupId * MI_VIF_DEV_NUM_PER_GROUP + u32DevId;
            if (pstDevRes->bEnable == TRUE)
            {
                for (u32VifPort = 0; u32VifPort < MI_VIF_PORT_NUM_MAX; u32VifPort++)
                {
                    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32VifPort];
                    MI_SYS_ChnPort_t       stSrcChnPort;

                    if (!pstPortRes->bEnable)
                    {
                        continue;
                    }

                    stSrcChnPort.eModId    = E_MI_MODULE_ID_VIF;
                    stSrcChnPort.u32DevId  = u32VifModuleDevId;
                    stSrcChnPort.u32ChnId  = 0;
                    stSrcChnPort.u32PortId = u32VifPort;
                    g_miSysInternalApis.mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                    MI_VIF_IMPL_DisableOutputPort(u32VifModuleDevId, u32VifPort);
                }
                MI_VIF_IMPL_DisableDev(u32VifModuleDevId);
            }
        }
    }

    s32Ret = MI_VIF_CHECK_DestroyDevGroup(groupId);
    if (s32Ret)
    {
        DBG_ERR(2024, "groupid %d, check DestroyDevGroup fail", groupId);
        goto EXIT;
    }

    if (!pstGroupRes->bCreate)
    {
        DBG_WRN(2030, "group %d, NOT create \n", groupId);
        return MI_SUCCESS;
    }

    s32Ret = MI_VIF_DRVCFG_GroupDisable(groupId);
    if (s32Ret)
    {
        goto EXIT;
    }

    if (pstGroupRes->bEnable == TRUE)
    {
        for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_PER_GROUP; u32DevId++)
        {
            MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstGroupRes->stDevRes[u32DevId];
            MI_U32                u32VifPort   = 0;

            for (u32VifPort = 0; u32VifPort < MI_VIF_PORT_NUM_MAX; u32VifPort++)
            {
                MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32VifPort];

                _MI_VIF_IMPL_OutputNodeFree(pstSubDevPortRes);
                CamOsSpinDeinit(&pstSubDevPortRes->stBufferSpinlock);
            }
            CamOsSpinDeinit(&pstSubDevRes->stSpinlock);
            _MI_VIF_IMPL_ChnNodeFree(pstSubDevRes);
        }
        _MI_VIF_IMPL_InputNodeFree(pstGroupRes);
    }

    _MI_VIF_IMPL_GroupDevFree(pstGroupRes);
    pstGroupRes->u8GroupId     = 0xff;
    pstGroupRes->bCreate       = FALSE;
    pstGroupRes->bEnable       = FALSE;
    pstGroupRes->eBindSnrPadId = E_MI_VIF_SNRPAD_ID_NA;
    CamOsMemset(&pstGroupRes->stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    pstGroupRes->u32GroupMapCnt = 0;

EXIT:
    MI_VIF_DEBUG_API(__FUNCTION__, 2095, "<<");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevGroupAttr(MI_VIF_GROUP groupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_S32                  s32Ret      = MI_SUCCESS;

    MI_VIF_DEBUG_API(__FUNCTION__, 2105, "groupId %d \n", groupId);
    MI_VIF_CHECK_POINTER(2107, pstGroupAttr);
    if (groupId < MI_VIF_GROUP_NUM_MAX && gp_stVifModRes->stGroupRes[groupId].bCreate == TRUE)
    {
        pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    }
    else
    {
        DBG_ERR(2110, "group %d, no support \n", groupId);
        return MI_ERR_VIF_INVALID_PARA;
    }

    CamOsMemcpy(pstGroupAttr, &pstGroupRes->stGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    MI_VIF_DEBUG_API(__FUNCTION__, 2119, "groupid %d, intfmode %d workmode %d, hdrtype %d, clkedge %d, Mclk %d ", groupId, pstGroupAttr->eIntfMode,
                     pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eClkEdge, pstGroupAttr->eMclk);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV devId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_DevRes_t       *pstDevRes = NULL;
    MI_S32                      s32Ret    = MI_SUCCESS;
    MI_VIF_DevAttr_t            stDevAttr;
    MI_U32                      u32GroupId      = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupCtlAttr_t *pstGroupCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId];

    CamOsMemset(&stDevAttr, 0, sizeof(MI_VIF_DevAttr_t));
    MI_VIF_CHECK_POINTER(2136, pstDevAttr);
    MI_VIF_DEBUG_API(__FUNCTION__, 2137, "dev %d, inputpixel %d, inputrect(%d,%d,%d,%d), H2T1P %d, eField %d\n", devId, pstDevAttr->eInputPixel,
                     pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y, pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height,
                     pstDevAttr->bEnH2T1PMode, pstDevAttr->eField);
    CamOsMemcpy(&stDevAttr, pstDevAttr, sizeof(MI_VIF_DevAttr_t));
    stDevAttr.stInputRect.u16Height = pstDevAttr->stInputRect.u16Height;

    s32Ret = MI_VIF_CHECK_DevAttr(devId, &stDevAttr);
    if (s32Ret)
    {
        DBG_ERR(2148, "dev %d check devattr fail\n", devId);
        return s32Ret;
    }

    pstDevRes = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstDevRes->bEnable == TRUE)
    {
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTDISABLE;
        DBG_ERR(2158, "Device is enable status, cannot change DevAttr, need MI_VIF_DisableDevfirst \n");
        goto EXIT;
    }

    s32Ret = MI_VIF_IMPL_DevCfg(devId, &stDevAttr);
    if (s32Ret)
    {
        goto EXIT;
    }

    CamOsMemcpy(&pstDevRes->stDevAttr, &stDevAttr, sizeof(MI_VIF_DevAttr_t));
    if (pstGroupCtlAttr->stVifPatGen.nEnable == TRUE)
    {
        if (MI_VIF_DRVCFG_PatGen(u32GroupId))
        {
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
    }

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API(__FUNCTION__, 2186, "<<");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV devId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32                s32Ret    = MI_SUCCESS;

    MI_VIF_DEBUG_API(__FUNCTION__, 2194, "dev %d\n", devId);
    MI_VIF_CHECK_POINTER(2196, pstDevAttr);
    s32Ret = MI_VIF_CHECK_GroupCreateDevSupport(devId);
    if (s32Ret)
    {
        DBG_ERR(2200, "dev %d check groupcreate devsupport fail\n", devId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_LockDev(pstDevRes);
    CamOsMemcpy(pstDevAttr, &pstDevRes->stDevAttr, sizeof(MI_VIF_DevAttr_t));
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API(__FUNCTION__, 2209, "dev %d, inputpixel %d, inputrect(%d,%d,%d,%d), fieldtype %d, H2T1Pmode %d\n", devId, pstDevAttr->eInputPixel,
                     pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y, pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height,
                     pstDevAttr->eField, pstDevAttr->bEnH2T1PMode);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV devId)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t        *pstDevRes        = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    MI_VIF_DEBUG_API(__FUNCTION__, 2227, "dev %d\n", devId);
    s32Ret = MI_VIF_CHECK_EnableDev(devId);
    if (s32Ret)
    {
        DBG_ERR(2232, "devId %d, check EnableDev fail \n", devId);
        return s32Ret;
    }

    MI_VIF_CHECK_POINTER(2263, pstDevRes->hMiDev);
    MI_VIF_IMPL_LockDev(pstDevRes);
    s32Ret = MI_VIF_DRVCFG_DevEnable(devId);
    if (s32Ret)
    {
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    if (!pstDevRes->bEnable)
    {
        CamOsMemCacheCreate(&pstDevRes->stDevCachePool, "mi_vif_internal_cachep", sizeof(MI_VIF_IMPL_BufferInfo_t), TRUE);
        pstDevRes->u8DevId = devId;
        pstDevRes->bEnable = TRUE;
    }

    if (pstModuleCtlAttr->bUseHWTimer && !pstDevRes->pstHwTimer)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RegisterHwTimer(pstDevRes->hMiDev, MI_VIF_IMPL_HwTimerHandler, pstDevRes, MI_VIF_HWTIMER_PRIORITY,
                                                            &pstDevRes->pstHwTimer);
        if (s32Ret)
        {
            DBG_ERR(2257, "register dev%d hwtimer Fail\n", pstDevRes->u8DevId);
            s32Ret = E_MI_ERR_FAILED;
            pstDevRes->pstHwTimer = NULL;
            MI_VIF_DRVCFG_DevDisable(devId);
            CamOsMemCacheDestroy(&pstDevRes->stDevCachePool);
            pstDevRes->bEnable = FALSE;
            goto EXIT;
        }
    }

    MI_BUG_ON(2264, g_miSysInternalApis.mi_sys_EnableChannel(pstDevRes->hMiDev, 0));

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API(__FUNCTION__, 2269, "<<");
    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_DisableSysPort(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_DEV devId, MI_VIF_PORT portId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstDevRes->hMiDev)
    {
        return MI_SUCCESS;
    }

    s32Ret = g_miSysInternalApis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, 0, 0, portId, MI_VIF_DISABLE_TIMEOUT_MS);
    if (s32Ret)
    {
        DBG_ERR(2653, "Dev%d port%d disable fail, ret 0x%x\n", devId, portId, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV devId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes       = NULL;
    MI_S32                s32Ret          = MI_SUCCESS;
    MI_BOOL               bHavePortEnable = FALSE;

    MI_VIF_DEBUG_API(__FUNCTION__, 2280, "dev %d\n", devId);
    s32Ret = MI_VIF_CHECK_DisableDev(devId, &bHavePortEnable);
    if (s32Ret)
    {
        if (s32Ret == E_MI_ERR_EXIST)
        {
            return MI_SUCCESS;
        }
        DBG_ERR(2291, "devId %d check DisableDev fail", devId);
        return s32Ret;
    }

    pstDevRes = MI_VIF_DEV_RES(devId);
    if (bHavePortEnable == TRUE)
    {
        pstDevRes->u32SkipCnt = 0;
        _MI_VIF_IMPL_DisableAllOutputPort(devId);
    }
    else if (!_MI_VIF_IMPL_WaitPortAllFrameDone(devId, 0))
    {
        _MI_VIF_IMPL_DisableSysPort(pstDevRes, devId, 0);
    }

    if (CamOsAtomicRead(&pstDevRes->stPortRes[0].stAtomTask))
    {
        DBG_ERR(2309, "Dev %d still has tasks, not disabled\n", devId);
        return MI_ERR_VIF_BUSY;
    }

    MI_VIF_CHECK_POINTER(2318, pstDevRes->hMiDev);
    MI_VIF_IMPL_LockDev(pstDevRes);
    s32Ret = MI_VIF_DRVCFG_DevDisable(devId);
    if (s32Ret)
    {
        s32Ret = MI_ERR_VIF_BUSY;
        goto EXIT;
    }

    if (pstDevRes->bEnable == TRUE)
    {
        CamOsMemCacheDestroy(&pstDevRes->stDevCachePool);
        pstDevRes->bEnable = FALSE;
    }

    MI_BUG_ON(2319, g_miSysInternalApis.mi_sys_DisableChannel(pstDevRes->hMiDev, 0));
    if (pstDevRes->pstHwTimer)
    {
        s32Ret = g_miSysInternalApis.mi_sys_UnRegisterHwTimer(pstDevRes->hMiDev, pstDevRes->pstHwTimer);
        if (s32Ret)
        {
            DBG_ERR(2326, "Dev:%d unRegister timer err\n", devId);
        }
        pstDevRes->pstHwTimer = NULL;
    }

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API(__FUNCTION__, 2334, "devId: %d isEnable: %d\n", devId, pstDevRes->bEnable);
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetOutputPortAttr(MI_VIF_DEV devId, MI_VIF_PORT portId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_VIF_IMPL_DevRes_t   *pstDevRes  = NULL;
    MI_VIF_IMPL_PortRes_t  *pstPortRes = NULL;
    MI_SYS_DataPrecision_e  eMIDataPrec = E_MI_SYS_DATA_PRECISION_MAX;
    MI_S32                  s32Ret      = MI_SUCCESS;
    MI_SYS_BayerId_e        eMIBayerId  = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_VIF_OutputPortAttr_t stOutPutPortAttr;

    CamOsMemset(&stOutPutPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
    MI_VIF_CHECK_POINTER(2349, pstAttr);
    MI_VIF_DEBUG_API(__FUNCTION__, 2351, "Dev:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),pixel %d,framerate %d, compress:%d\n", devId, portId,
                     pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width, pstAttr->stCapRect.u16Height,
                     pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height, pstAttr->ePixFormat, pstAttr->eFrameRate, pstAttr->eCompressMode);
    CamOsMemcpy(&stOutPutPortAttr, pstAttr, sizeof(MI_VIF_OutputPortAttr_t));
    stOutPutPortAttr.stCapRect.u16Height  = pstAttr->stCapRect.u16Height;
    stOutPutPortAttr.stDestSize.u16Height = pstAttr->stDestSize.u16Height;

    s32Ret = MI_VIF_CHECK_PortAttr(devId, portId, &stOutPutPortAttr);
    if (s32Ret)
    {
        DBG_ERR(2365, "devid %d port %d check portattr fail", devId, portId);
        return s32Ret;
    }

    stOutPutPortAttr.stDestSize.u16Width = stOutPutPortAttr.stCapRect.u16Width;
    pstDevRes                            = MI_VIF_DEV_RES(devId);
    pstPortRes                           = &pstDevRes->stPortRes[portId];
    pstPortRes->eUserPixel               = pstAttr->ePixFormat;
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (!pstDevRes->bEnable)
    {
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
        DBG_ERR(2379, "dev %d not enabled!\n", devId);
        goto EXIT;
    }

    if (pstPortRes->bEnable == TRUE)
    {
        s32Ret = MI_ERR_VIF_FAILED_PORTNOTDISABLE;
        DBG_ERR(2386, "Port is enable status, cannot change PortAttr, need MI_VIF_DisableOutputPort first \n");
        goto EXIT;
    }

    s32Ret = MI_VIF_TRANS_PixelFormatToDataPrec(stOutPutPortAttr.ePixFormat, &eMIBayerId, &eMIDataPrec);
    if (s32Ret)
    {
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        DBG_ERR(2395, "output pixel %d convert to mhal pixel failed!!\n", stOutPutPortAttr.ePixFormat);
        goto EXIT;
    }

    CamOsMemcpy(&pstPortRes->stOrgOutputPortAttr, &stOutPutPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
    pstPortRes->u8PortId     = portId;
    pstPortRes->eMIPixFormat = stOutPutPortAttr.ePixFormat;
    pstPortRes->eMIDataPrec  = eMIDataPrec;
    pstPortRes->eBayerId     = eMIBayerId;

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API(__FUNCTION__, 2409, "<<");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetOutputPortAttr(MI_VIF_DEV devId, MI_VIF_PORT portId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_VIF_IMPL_DevRes_t  *pstDevRes  = NULL;
    MI_VIF_IMPL_PortRes_t *pstPortRes = NULL;
    MI_S32                 s32Ret     = MI_SUCCESS;

    MI_VIF_DEBUG_API(__FUNCTION__, 2420, "Dev:%d,Port:%d\n", devId, portId);
    MI_VIF_CHECK_POINTER(2422, pstAttr);
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(devId, portId))
    {
        DBG_ERR(2425, "devId %d, portId %d no support \n", devId, portId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes  = MI_VIF_DEV_RES(devId);
    pstPortRes = &pstDevRes->stPortRes[portId];
    MI_VIF_IMPL_LockDev(pstDevRes);
    CamOsMemcpy(pstAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
    pstAttr->ePixFormat = pstPortRes->eUserPixel;
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API(__FUNCTION__, 2437, "Dev:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),pixel %d,framerate %d, compress %d\n", devId, portId,
                     pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width, pstAttr->stCapRect.u16Height,
                     pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height, pstAttr->ePixFormat, pstAttr->eFrameRate, pstAttr->eCompressMode);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_EnableOutputPort(MI_VIF_DEV devId, MI_VIF_PORT portId)
{
    MI_VIF_IMPL_DevRes_t        *pstDevRes  = NULL;
    MI_VIF_IMPL_PortRes_t       *pstPortRes = NULL;
    MI_S32                       s32Ret     = MI_SUCCESS;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;
    MI_VIF_IMPL_DrvChnRes_t     *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[devId];

    CamOsMemset(&stPortExtAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    MI_VIF_DEBUG_API(__FUNCTION__, 2456, "Dev:%d,Port:%d\n", devId, portId);
    s32Ret = MI_VIF_CHECK_EnableOutputPort(devId, portId);
    if (s32Ret)
    {
        DBG_ERR(2461, "devId %d, portId %d check EnableOutputPort fail \n", devId, portId);
        return s32Ret;
    }

    pstDevRes  = MI_VIF_DEV_RES(devId);
    pstPortRes = &pstDevRes->stPortRes[portId];
    MI_VIF_CHECK_POINTER(2477, pstDevRes->hMiDev);
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstPortRes->bEnable == TRUE)
    {
        DBG_WRN(2472, "Dev %d, port %d have enable \n", devId, portId);
        goto EXIT;
    }

    if (CamOsAtomicRead(&pstPortRes->stAtomTask))
    {
        DBG_ERR(2476, "Dev %d, port %d still has tasks of the last run\n", devId, portId);
        s32Ret = MI_ERR_VIF_BUSY;
        goto EXIT;
    }

    MI_BUG_ON(2478, g_miSysInternalApis.mi_sys_EnableOutputPort(pstDevRes->hMiDev, 0, 0, portId));
    stPortExtAlignCfg.u16BufHAlignment     = 16;
    stPortExtAlignCfg.u16BufVAlignment     = 2;
    stPortExtAlignCfg.u16BufChromaAlignment = 1;
    stPortExtAlignCfg.bClearPadding        = FALSE;
    g_miSysInternalApis.mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, 0, 0, portId, &stPortExtAlignCfg);
    CAM_OS_INIT_LIST_HEAD(&pstPortRes->stBufferListHead);
    CamOsAtomicSet(&pstPortRes->stAtomTask, 0);
    pstPortRes->bEnable      = TRUE;
    pstPortRes->bFristEnable = TRUE;
    pstDrvChnRes->u32NeedNewTaskNum++;
    _MI_VIF_IMPL_WakeUpSys(devId, pstDevRes);

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API(__FUNCTION__, 2495, "<<");
    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_DisableAllOutputPort(MI_VIF_DEV devId)
{
    MI_VIF_GROUP            groupId         = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes     = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes       = NULL;
    MI_S32                  s32Ret          = MI_SUCCESS;
    MI_VIF_PORT             portId          = 0;
    MI_BOOL                 bAllPortDisable = TRUE;

    MI_VIF_DEBUG_API(__FUNCTION__, 2509, "Dev%d, disable all port \n", devId);
    if (MI_VIF_CHECK_GroupCreateDevSupport(devId))
    {
        DBG_ERR(2513, "dev %d check groupcreate devsupport fail\n", devId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];
    MI_VIF_CHECK_AllPortbEn(devId, FALSE, &bAllPortDisable);
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable || bAllPortDisable == TRUE)
    {
        DBG_WRN(2524, "Group %d isEnable %d ,devIdPerGroup %d isEnable %d, isAllPortDisable %d\n", groupId, pstGroupRes->bEnable, devId, pstDevRes->bEnable,
                bAllPortDisable);
        return MI_SUCCESS;
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    s32Ret = MI_VIF_IMPL_StreamOnOff(pstDevRes->u8DevId, FALSE);
    if (s32Ret)
    {
        DBG_WRN(2535, "VIF Dev %d, mask fail \n", pstDevRes->u8DevId);
    }

    for (portId = 0; portId < MI_VIF_PORT_NUM_MAX; portId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[portId];

        if (pstPortRes->bEnable)
        {
            pstPortRes->bEnable = FALSE;
            s32Ret              = MI_VIF_DRVCFG_PortDisable(devId, portId);
            if (s32Ret)
            {
                DBG_ERR(2551, "portId%u DRV_VIF_PortSetConfig failed!\n", portId);
                s32Ret = E_MI_ERR_FAILED;
            }
        }
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    for (portId = 0; portId < MI_VIF_PORT_NUM_MAX; portId++)
    {
        if (_MI_VIF_IMPL_WaitPortAllFrameDone(devId, portId) || _MI_VIF_IMPL_DisableSysPort(pstDevRes, devId, portId))
        {
            s32Ret = MI_ERR_VIF_BUSY;
        }
    }
    MI_VIF_DEBUG_API(__FUNCTION__, 2569, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableOutputPort(MI_VIF_DEV devId, MI_VIF_PORT portId)
{
    MI_VIF_GROUP             groupId         = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupRes_t  *pstGroupRes     = NULL;
    MI_VIF_IMPL_DevRes_t    *pstDevRes       = NULL;
    MI_VIF_IMPL_PortRes_t   *pstPortRes      = NULL;
    MI_S32                   s32Ret          = MI_SUCCESS;
    MI_BOOL                  bAllPortDisable = FALSE;
    MI_U64                   u64Time[3]      = {0};
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes    = &gp_stVifModRes->stDrvRes.stDrvChnRes[devId];
    MI_VIF_IMPL_ModRes_t    *pstVifModuleRes = gp_stVifModRes;

    MI_VIF_DEBUG_API(__FUNCTION__, 2584, "Dev%d, port %d \n", devId, portId);
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(devId, portId))
    {
        DBG_ERR(2588, "devId %d, portId %d no support \n", devId, portId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];
    pstPortRes  = &pstDevRes->stPortRes[portId];
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable || !pstPortRes->bEnable)
    {
        DBG_WRN(2598, "Group %d isEnable %d ,devIdPerGroup %d isEnable %d,portId %d isEnable=%d\n", groupId, pstGroupRes->bEnable, devId, pstDevRes->bEnable,
                portId, pstPortRes->bEnable);
        s32Ret = _MI_VIF_IMPL_WaitPortAllFrameDone(devId, portId);
        if (s32Ret)
        {
            return s32Ret;
        }
        return _MI_VIF_IMPL_DisableSysPort(pstDevRes, devId, portId);
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    MI_VIF_NOW_US(u64Time[0]);
    pstDevRes->u32SkipCnt = 0;
    MI_VIF_DRVCFG_StreamOnOff(devId, FALSE, TRUE);
    s32Ret = MI_VIF_DRVCFG_PortDisable(devId, portId);
    if (!s32Ret)
    {
        MI_VIF_NOW_US(u64Time[1]);
        pstPortRes->bEnable = FALSE;
        MI_VIF_CHECK_AllPortbEn(pstDevRes->u8DevId, FALSE, &bAllPortDisable);
        if (bAllPortDisable == TRUE)
        {
            DBG_KMSG(2623, "MI_VIF_IMPL_DisableOutputPort Chn%d bNeedVifUnmask 0!\n", pstDevRes->u32MainChnId);
            pstDevRes->bNeedVifUnmask = FALSE;
        }
        else
        {
            DBG_KMSG(2628, "MI_VIF_IMPL_DisableOutputPort Chn%d bNeedVifUnmask 1!\n", pstDevRes->u32MainChnId);
            pstDevRes->bNeedVifUnmask = TRUE;
        }
        pstPortRes->u8LastPhylayoutType = 0xff;
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    s32Ret                          = _MI_VIF_IMPL_WaitPortAllFrameDone(devId, portId);
    pstDrvChnRes->u32NeedNewTaskNum = pstDrvChnRes->u32FramestartNum;
    pstDrvChnRes->u32NeedDeqTaskNum = pstDrvChnRes->u32FramestartNum;
    pstDevRes->u32AsyncLastIsrNum   = pstDrvChnRes->u32FramestartNum;
    if (pstDevRes->stPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstVifModuleRes->s32NewRealtimeCh = -1;
        CamOsAtomicSet(&pstVifModuleRes->u32RealtimeTaskCnt, 0);
    }
    MI_VIF_NOW_US(u64Time[2]);
    if (!s32Ret)
    {
        s32Ret = _MI_VIF_IMPL_DisableSysPort(pstDevRes, devId, portId);
    }
    MI_VIF_DEBUG_API(__FUNCTION__, 2655, "maskvif time %llu, waitdone %llu \n", u64Time[1] - u64Time[0], u64Time[2] - u64Time[1]);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_Query(MI_VIF_DEV devId, MI_VIF_PORT portId, MI_VIF_DevPortStat_t *pstStat)
{
    MI_VIF_IMPL_DevRes_t     *pstDevRes     = NULL;
    MI_VIF_IMPL_PortRes_t    *pstPortRes    = NULL;
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_VIF_IMPL_DrvChnRes_t  *pstDrvChnRes  = NULL;
    MI_VIF_IMPL_OutputNode_t *pstOutputNode = NULL;
    VifOutputStat_t           stPortStat;

    CamOsMemset(&stPortStat, 0, sizeof(VifOutputStat_t));
    MI_VIF_CHECK_POINTER(2670, pstStat);
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(devId, portId))
    {
        DBG_ERR(2673, "devId %d, portId %d no support \n", devId, portId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes  = MI_VIF_DEV_RES(devId);
    pstPortRes = &pstDevRes->stPortRes[portId];
    if (!pstDevRes->bEnable || !pstPortRes->bEnable)
    {
        CamOsMemset(pstStat, 0, sizeof(MI_VIF_DevPortStat_t));
        DBG_ERR(2683, "Dev %d, port %d not enable \n", devId, portId);
        return MI_SUCCESS;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_VIF_IMPL_LockDev(pstDevRes);
    pstStat->bEnable      = pstPortRes->bEnable;
    pstStat->u32FrameRate = pstPortRes->stPortDbgInfo.u16PortFps;
    pstStat->u32IntCnt    = pstDrvChnRes->u32FramestartNum;
    pstStat->u32VbFail    = 0;
    pstStat->u32LostInt   = 0;
    pstStat->u32PicHeight = 0;
    pstStat->u32PicWidth  = 0;
    if (!CAM_OS_LIST_EMPTY(&pstPortRes->stDrvOutputListHead))
    {
        pstOutputNode = CAM_OS_LIST_FIRST_ENTRY(&pstPortRes->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
    }
    if (pstOutputNode && pstOutputNode->stDrvOutputRes->u32OutputId < MI_VIF_DRV_OUTPUT_NUM)
    {
        s32Ret = MI_VIF_DRVCFG_PortStatQuery(pstOutputNode->stDrvOutputRes->u32OutputId, portId, &stPortStat);
        if (!s32Ret)
        {
            pstStat->u32VbFail    = stPortStat.u32VbFail;
            pstStat->u32LostInt   = stPortStat.nDropFrameCnt;
            pstStat->u32PicHeight = stPortStat.nReceiveHeight;
            pstStat->u32PicWidth  = stPortStat.nReceiveWidth;
        }
        else
        {
            DBG_ERR(2716, " Port %d Output%d get vbfail lostin cnt err \n", portId, pstOutputNode->stDrvOutputRes->u32OutputId);
        }
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevStatus(MI_VIF_DEV devId, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_VIF_GROUP            groupId     = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes   = NULL;
    MI_S32                  s32Ret      = MI_SUCCESS;

    MI_VIF_DEBUG_API(__FUNCTION__, 2736, "Devid %d\n", devId);
    MI_VIF_CHECK_POINTER(2738, pstVifDevStatus);
    s32Ret = MI_VIF_CHECK_DevIdVaild(devId);
    if (s32Ret)
    {
        DBG_ERR(2742, "dev %d check devId valid fail\n", devId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    CamOsMemset(pstVifDevStatus, 0, sizeof(MI_VIF_DevStatus_t));
    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(groupId, devId, (u8 *)&pstVifDevStatus->eSensorPadID, (u8 *)&pstVifDevStatus->u32PlaneID);
    pstVifDevStatus->GroupId       = groupId;
    pstVifDevStatus->bGroupCreated = pstGroupRes->bCreate;
    if (pstDevRes->bEnable)
    {
        pstVifDevStatus->bDevEn = TRUE;
    }
    MI_VIF_DEBUG_API(__FUNCTION__, 2760, "Devid %d, sensorPadId %d, planeid %d\n", devId, pstVifDevStatus->eSensorPadID, pstVifDevStatus->u32PlaneID);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_CallBackTaskRegister(MI_VIF_DEV devId, MI_VIF_IMPL_InternalCallBackParam_t *pstCallBackParam)
{
    MI_S32                               s32Ret            = MI_SUCCESS;
    struct CamOsListHead_t              *pstCBListHead     = NULL;
    CamOsSpinlock_t                     *pstCBSpinLock     = NULL;
    MI_VIF_IMPL_InternalCallBackParam_t *pCallBackListNode = NULL;

    MI_VIF_CHECK_POINTER(2771, pstCallBackParam);
    if (MI_VIF_CHECK_DevIdVaild(devId))
    {
        DBG_ERR(2774, "dev %d invalid\n", devId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    MI_VIF_DEBUG_API(__FUNCTION__, 2778, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n", pstCallBackParam->stCallBackParam.eCallBackMode,
                     pstCallBackParam->stCallBackParam.eIrqType, pstCallBackParam->stCallBackParam.pfnCallBackFunc,
                     pstCallBackParam->stCallBackParam.u64Data);

    pCallBackListNode = CamOsMemAlloc(sizeof(MI_VIF_IMPL_InternalCallBackParam_t));
    if (!pCallBackListNode)
    {
        DBG_ERR(2787, "Dev %d pCallBackListNode malloc fail ", devId);
        s32Ret = MI_ERR_VIF_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pCallBackListNode, 0, sizeof(MI_VIF_IMPL_InternalCallBackParam_t));
    CamOsMemcpy(pCallBackListNode, pstCallBackParam, sizeof(MI_VIF_IMPL_InternalCallBackParam_t));

    if (pCallBackListNode->stCallBackParam.eCallBackMode == E_MI_VIF_CALLBACK_ISR)
    {
        if (pCallBackListNode->stCallBackParam.eIrqType == E_MI_VIF_IRQ_FRAMESTART)
        {
            pstCBListHead = &g_stCallBackList[devId][E_MI_VIF_IRQ_FRAMESTART].stCBListHead;
            pstCBSpinLock = &g_stCallBackList[devId][E_MI_VIF_IRQ_FRAMESTART].stCBSpinLock;
        }
        else if (pCallBackListNode->stCallBackParam.eIrqType == E_MI_VIF_IRQ_FRAMEEND)
        {
            pstCBListHead = &g_stCallBackList[devId][E_MI_VIF_IRQ_FRAMEEND].stCBListHead;
            pstCBSpinLock = &g_stCallBackList[devId][E_MI_VIF_IRQ_FRAMEEND].stCBSpinLock;
        }
        else if (pCallBackListNode->stCallBackParam.eIrqType == E_MI_VIF_IRQ_LINEHIT)
        {
            pstCBListHead = &g_stCallBackList[devId][E_MI_VIF_IRQ_LINEHIT].stCBListHead;
            pstCBSpinLock = &g_stCallBackList[devId][E_MI_VIF_IRQ_LINEHIT].stCBSpinLock;
        }
        else
        {
            DBG_ERR(2814, "isrtype %d no support \n", pCallBackListNode->stCallBackParam.eIrqType);
            CamOsMemRelease(pCallBackListNode);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
            goto EXIT;
        }

        CamOsSpinLockIrqSave(pstCBSpinLock);
        CAM_OS_LIST_ADD_TAIL(&pCallBackListNode->stCallBackList, pstCBListHead);
        CamOsSpinUnlockIrqRestore(pstCBSpinLock);
    }
    else
    {
        DBG_ERR(2835, "CallBackmode %d no support \n", pCallBackListNode->stCallBackParam.eCallBackMode);
        CamOsMemRelease(pCallBackListNode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        goto EXIT;
    }

EXIT:
    MI_VIF_DEBUG_API(__FUNCTION__, 2842, "<<");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_CallBackTaskUnRegister(MI_VIF_DEV devId, MI_VIF_IMPL_InternalCallBackParam_t *pCallBackParam)
{
    MI_S32                  s32Ret              = MI_SUCCESS;
    struct CamOsListHead_t *pos                 = NULL;
    struct CamOsListHead_t *n                   = NULL;
    struct CamOsListHead_t *pListHead           = NULL;
    CamOsSpinlock_t        *pstCallBackSpinLock = NULL;

    MI_VIF_CHECK_POINTER(2854, pCallBackParam);
    if (MI_VIF_CHECK_DevIdVaild(devId))
    {
        DBG_ERR(2857, "dev %d invalid\n", devId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    MI_VIF_DEBUG_API(__FUNCTION__, 2861, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode,
                     pCallBackParam->stCallBackParam.eIrqType, pCallBackParam->stCallBackParam.pfnCallBackFunc, pCallBackParam->stCallBackParam.u64Data);

    if (pCallBackParam->stCallBackParam.eCallBackMode == E_MI_VIF_CALLBACK_ISR)
    {
        if (pCallBackParam->stCallBackParam.eIrqType == E_MI_VIF_IRQ_FRAMESTART)
        {
            pListHead           = &g_stCallBackList[devId][E_MI_VIF_IRQ_FRAMESTART].stCBListHead;
            pstCallBackSpinLock = &g_stCallBackList[devId][E_MI_VIF_IRQ_FRAMESTART].stCBSpinLock;
        }
        else if (pCallBackParam->stCallBackParam.eIrqType == E_MI_VIF_IRQ_FRAMEEND)
        {
            pListHead           = &g_stCallBackList[devId][E_MI_VIF_IRQ_FRAMEEND].stCBListHead;
            pstCallBackSpinLock = &g_stCallBackList[devId][E_MI_VIF_IRQ_FRAMEEND].stCBSpinLock;
        }
        else if (pCallBackParam->stCallBackParam.eIrqType == E_MI_VIF_IRQ_LINEHIT)
        {
            pListHead           = &g_stCallBackList[devId][E_MI_VIF_IRQ_LINEHIT].stCBListHead;
            pstCallBackSpinLock = &g_stCallBackList[devId][E_MI_VIF_IRQ_LINEHIT].stCBSpinLock;
        }
        else
        {
            DBG_ERR(2884, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
            goto EXIT;
        }
    }
    else
    {
        DBG_ERR(2891, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        goto EXIT;
    }

    if (!pListHead->pNext || !pListHead->pPrev)
    {
        DBG_ERR(2898, "dev %d, not register isr cannot unregister \n", devId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        goto EXIT;
    }

    CamOsSpinLockIrqSave(pstCallBackSpinLock);
    if (!CAM_OS_LIST_EMPTY(pListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, pListHead)
        {
            MI_VIF_IMPL_InternalCallBackParam_t *pstCallBackParam = NULL;

            pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InternalCallBackParam_t, stCallBackList);
            if (pstCallBackParam)
            {
                DBG_ENTER(2912, "List CallBack func %px, Set func %px \n", pstCallBackParam->stCallBackParam.pfnCallBackFunc,
                          pCallBackParam->stCallBackParam.pfnCallBackFunc);
                if (pstCallBackParam->stCallBackParam.pfnCallBackFunc == pCallBackParam->stCallBackParam.pfnCallBackFunc)
                {
                    CAM_OS_LIST_DEL(pos);
                    CamOsMemRelease(pstCallBackParam);
                }
            }
        }
    }

    CamOsSpinUnlockIrqRestore(pstCallBackSpinLock);

EXIT:
    MI_VIF_DEBUG_API(__FUNCTION__, 2933, "<<");
    return s32Ret;
}

static void _MI_VIF_IMPL_UserSetSensorResume(MI_VIF_DEV DevId)
{
    MI_VIF_IMPL_DevRes_t      *pstDevRes    = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_DrvChnRes_t   *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[DevId];
    MI_VIF_GROUP               groupId      = MI_VIF_GROUP_OF(DevId);
    MI_U8                      u8SnrPad = 0, u8Plane = 0;
    DRV_VIF_SensorResumeParm_t stResumeParam;

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(groupId, DevId, &u8SnrPad, &u8Plane);
    stResumeParam.u8SnrPad = u8SnrPad;
    stResumeParam.u32DevId = DevId;
    MI_VIF_WORKPOOL_ThreadWqAdd(&g_stVifWorkPool, _MI_VIF_IMPL_SensorResume, &stResumeParam, sizeof(DRV_VIF_SensorResumeParm_t));
    pstDrvChnRes->u32NeedNewTaskNum++;
    g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, 0, FALSE);
    CamOsPrintf(KERN_INFO "[%s]add sensor%d resume WQ.\n", __FUNCTION__, u8SnrPad);
    MI_VIF_DRVCFG_StreamOnOff(pstDevRes->u8DevId, TRUE, FALSE);
}

static MI_U32 _MI_VIF_IMPL_SetIrStatus(MI_VIF_DEV DevId, MI_U32 u32DataSize, void *pCustData)
{
    MI_U8                   u8GroupId     = MI_VIF_GROUP_OF(DevId);
    MI_U8                   u8IrFlag      = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &gp_stVifModRes->stGroupRes[u8GroupId];
    MI_U64                  frameStartCnt = 0;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(2966, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (u32DataSize < sizeof(MI_U8))
    {
        DBG_ERR(2966, "Dev:%d, Datasize:%u error, should be at least %u bytes\n", DevId, u32DataSize, sizeof(MI_U8));
        return MI_ERR_VIF_INVALID_PARA;
    }

    MI_VIF_DRVCFG_GetFrameCnt(u8GroupId, &frameStartCnt);
    u8IrFlag                                      = *(MI_U8 *)pCustData & 1;
    pstGroupRes->stIRStatusInfo.u64FrameCnt       = frameStartCnt;
    pstGroupRes->stIRStatusInfo.u8LastIRStatus    = pstGroupRes->stIRStatusInfo.u8CurrentIRStatus;
    pstGroupRes->stIRStatusInfo.u8CurrentIRStatus = u8IrFlag;
    MI_VIF_PRINT_DEBUG("[%s] Dev:%d, FrameCnt:%llu, CurIr:%u, LastIr:%u\n", __FUNCTION__, DevId, pstGroupRes->stIRStatusInfo.u64FrameCnt,
            pstGroupRes->stIRStatusInfo.u8CurrentIRStatus, pstGroupRes->stIRStatusInfo.u8LastIRStatus);

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_SetSleepMode(MI_VIF_DEV DevId, MI_U32 u32DataSize, void *pCustData)
{
    MI_VIF_IMPL_DevRes_t     *pstDevRes = NULL;
    MI_VIF_SleepModeParams_t *pstParams = (MI_VIF_SleepModeParams_t *)pCustData;
    MI_S32                    s32Ret    = MI_SUCCESS;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(2990, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (u32DataSize < sizeof(MI_VIF_SleepModeParams_t))
    {
        DBG_ERR(2996, "cust input data size is small than sleepmode prams\n");
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstParams->bSleepEnable == TRUE && !pstParams->u32FrameCntBeforeSleep)
    {
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
        DBG_ERR(3006, "Devid[%d] invalid param en==1 then cnt==0.\n", DevId);
        goto EXIT;
    }

    if (pstDevRes->stSleepModeParamsBackup.bSleepEnable == pstParams->bSleepEnable
        && pstDevRes->stSleepModeParamsBackup.u32FrameCntBeforeSleep == pstParams->u32FrameCntBeforeSleep)
    {
        CamOsPrintf(KERN_INFO "[%s]Dev%d is same as last one(enable:%d, cnt:%d) no need to update\n", __FUNCTION__, DevId, pstParams->bSleepEnable,
                    pstParams->u32FrameCntBeforeSleep);
        goto EXIT;
    }

    CamOsMemcpy(&pstDevRes->stSleepModeParamsBackup, pstParams, sizeof(MI_VIF_SleepModeParams_t));
    pstDevRes->bSleepModeParamUpdate = TRUE;
    if (!pstParams->bSleepEnable && !pstDevRes->bStrSuspend && pstDevRes->bEnable == TRUE)
    {
        _MI_VIF_IMPL_UserSetSensorResume(DevId);
    }
    CamOsPrintf(KERN_INFO "[%s]Dev%d, Sleep Mode Param Set, enable=%d, frameCntBeforeSleep=%d\n", __FUNCTION__, DevId, pstParams->bSleepEnable,
                pstParams->u32FrameCntBeforeSleep);

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_SetForceFrameCntParam(MI_VIF_DEV DevId, MI_U32 u32DataSize, void *pCustData)
{
    MI_VIF_IMPL_DevRes_t      *pstDevRes = NULL;
    MI_VIF_ForceFrameParams_t *pstParams = (MI_VIF_ForceFrameParams_t *)pCustData;
    MI_S32                     s32Ret    = MI_SUCCESS;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(3053, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (u32DataSize < sizeof(MI_VIF_ForceFrameParams_t))
    {
        DBG_ERR(3059, "cust input data size is small than sleepmode prams\n");
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstDevRes->bStrSuspend == TRUE)
    {
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
        DBG_ERR(3069, "Devid[%d] must set ForceFrameCntParam after vif resumenotify(ready).\n", DevId);
        goto EXIT;
    }

    if (!pstDevRes->stSleepModeParams.bSleepEnable)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        DBG_ERR(3076, "dev %d, sensor currently sleep disable, not support\n", DevId);
        goto EXIT;
    }

    if (pstDevRes->stForceFrameParam.u32ForceFrameCnt)
    {
        DBG_WRN(3082, "ForceFrameParam cannot be set repeatedly\n");
        goto EXIT;
    }

    CamOsMemcpy(&pstDevRes->stForceFrameParam, pstParams, sizeof(MI_VIF_ForceFrameParams_t));
    pstDevRes->stSleepModeParams.bSleepEnable           = TRUE;
    pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep = pstParams->u32ForceFrameCnt;
    _MI_VIF_IMPL_UserSetSensorResume(DevId);
    CamOsPrintf(KERN_INFO "[%s]ForceFrameParam Dev%d set ForceFrameCnt=%d, DropCnt=%d\n", __FUNCTION__, DevId, pstParams->u32ForceFrameCnt,
                pstParams->u32DropCnt);

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    return s32Ret;
}

void MI_VIF_IMPL_SleepModeParamUpdate(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    CamOsMemcpy(&pstDevRes->stSleepModeParams, &pstDevRes->stSleepModeParamsBackup, sizeof(MI_VIF_SleepModeParams_t));
    CamOsMemset(&pstDevRes->stFrameEndInfo, 0, sizeof(pstDevRes->stFrameEndInfo));
    pstDevRes->stForceFrameParam.u32ForceFrameCnt = 0;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 3110, "enable:%d, frameCntBeforeSleep:%d\n", pstDevRes->stSleepModeParams.bSleepEnable,
                   pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep);
}

static MI_S32 _MI_VIF_IMPL_SetAeShutterGain(MI_VIF_DEV devId, MI_U32 u32DataSize, void *pCustData)
{
    MI_VIF_ShutterGainParams_t *pstParams = (MI_VIF_ShutterGainParams_t *)pCustData;

    if (MI_VIF_CHECK_GroupCreateDevSupport(devId))
    {
        DBG_ERR(3120, "dev %d check groupcreate devsupport fail\n", devId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (u32DataSize < sizeof(MI_VIF_ShutterGainParams_t))
    {
        DBG_ERR(3126, "cust input data size is small than shutter-gain prams\n");
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetUs(devId, pstParams->u32ShutterTimeUs);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetGain(devId, pstParams->u32AeGain);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify(devId, 1);
    g_miVifInternalApis.mi_vif_KeepUserSensorShutterGain(devId, pstParams);

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_SetFastAeStatus(MI_VIF_DEV DevId, MI_U32 u32DataSize, void *pCustData)
{
    MI_VIF_FastAEStatus_t *pstParams = (MI_VIF_FastAEStatus_t *)pCustData;
    MI_VIF_IMPL_DevRes_t  *pstDevRes = NULL;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(3145, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (u32DataSize < sizeof(MI_VIF_FastAEStatus_t))
    {
        DBG_ERR(3151, "cust input data size is small than shutter-gain prams\n");
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes             = MI_VIF_DEV_RES(DevId);
    pstDevRes->bFastAERun = pstParams->bFastAERunning;

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_SelectCustFunc(MI_VIF_DEV devId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (u32CmdId)
    {
        case E_MI_VIF_CUSTCMD_SETIRSTATUS:
            s32Ret = _MI_VIF_IMPL_SetIrStatus(devId, u32DataSize, pCustData);
            break;
        case E_MI_VIF_CUSTCMD_FRAMEEND_NOTIFY:
            if (u32DataSize == sizeof(void *))
            {
                CamOsPrintf("[%s] callback addr:0x%lx\n", __FUNCTION__, *(unsigned long *)pCustData);
                g_miVifInternalApis.mi_vif_FrameEndNotify = *(void **)pCustData;
            }
            else
            {
                DBG_ERR(3183, "[%s] bad size:%d\n", __FUNCTION__, u32DataSize);
                s32Ret = MI_ERR_VIF_INVALID_PARA;
            }
            break;
        case E_MI_VIF_CUSTCMD_SLEEPPARAM_SET:
            s32Ret = _MI_VIF_IMPL_SetSleepMode(devId, u32DataSize, pCustData);
            break;
        case E_MI_VIF_CUSTCMD_SHUTTER_GAIN_SET:
            s32Ret = _MI_VIF_IMPL_SetAeShutterGain(devId, u32DataSize, pCustData);
            break;
        case E_MI_VIF_CUSTCMD_FORCEFRAMEPARAM_SET:
            s32Ret = _MI_VIF_IMPL_SetForceFrameCntParam(devId, u32DataSize, pCustData);
            break;
        case E_MI_VIF_CUSTCMD_FASTAE_STATUS:
            s32Ret = _MI_VIF_IMPL_SetFastAeStatus(devId, u32DataSize, pCustData);
            break;
        default:
            DBG_ERR(3199, "Dev%u eCmdId:%u not support\n", devId, u32CmdId);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_CustFunction(MI_VIF_DEV devId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_DEBUG_API(__FUNCTION__, 3211, "devId %u, eCmdId %u, paramsize %u\n", devId, u32CmdId, u32DataSize);
    MI_VIF_CHECK_POINTER(3213, pCustData);
    s32Ret = MI_VIF_CHECK_DevIdVaild(devId);
    if (s32Ret)
    {
        DBG_ERR(3217, "dev %u check devId valid fail\n", devId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    s32Ret = _MI_VIF_IMPL_SelectCustFunc(devId, u32CmdId, u32DataSize, pCustData);

    return s32Ret;
}

void MI_VIF_IMPL_MonitorPorc(void *data, int pDataSize)
{
    MI_VIF_IMPL_SensorMonitorParm_t *tMonitorParams = (MI_VIF_IMPL_SensorMonitorParm_t *)data;
    MI_U32                           u32Status      = E_MI_SNR_PM_SUSPEND;

    if (g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(tMonitorParams->u8SnrPad, &u32Status) || u32Status == E_MI_SNR_PM_SUSPEND)
    {
        return;
    }
    DBG_WRN(3238, KERN_INFO "Sensor is abnormal @sensor pad %d, \n", tMonitorParams->u8SnrPad);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_DeInit(tMonitorParams->u8SnrPad);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Init(tMonitorParams->u8SnrPad);
}

static void _MI_VIF_IMPL_WorkerThreadTimeoutMonitor(void *data)
{
    MI_VIF_IMPL_SensorMonitorInfo_t *monitorHandle = (MI_VIF_IMPL_SensorMonitorInfo_t *)data;
    MI_VIF_IMPL_SensorMonitorParm_t  stMonitorParam;
    MI_U32                           nSNRPadID        = 0;
    MI_U32                           nLineCnt         = 0;
    MI_U32                           nPixCnt          = 0;
    MI_VIF_IMPL_ModuleCtlAttr_t     *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    for (nSNRPadID = 0; nSNRPadID < 3; nSNRPadID++)
    {
        if (monitorHandle->nSensorMap & (1 << nSNRPadID))
        {
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetCsiRecvSize(nSNRPadID, &nPixCnt, &nLineCnt, TRUE);
            if (!monitorHandle->bFirstFlag[nSNRPadID])
            {
                monitorHandle->nPrePixCnt[nSNRPadID]  = nPixCnt;
                monitorHandle->nPreLineCnt[nSNRPadID] = nLineCnt;
                monitorHandle->bFirstFlag[nSNRPadID]  = TRUE;
                DBG_INFO(3263, "[%s] Set Sensor Monitor First Flag\n", __FUNCTION__);
            }

            if (monitorHandle->nPrePixCnt[nSNRPadID] != nPixCnt || monitorHandle->nPreLineCnt[nSNRPadID] != nLineCnt)
            {
                monitorHandle->bErrflag[nSNRPadID] = TRUE;
            }
            monitorHandle->nPrePixCnt[nSNRPadID]  = nPixCnt;
            monitorHandle->nPreLineCnt[nSNRPadID] = nLineCnt;

            if (!nPixCnt || !nLineCnt || monitorHandle->bErrflag[nSNRPadID] == TRUE)
            {
                DBG_WRN(3276, "[%s]add sensor%d MonitorPorc WQ\n", __FUNCTION__, nSNRPadID);
                monitorHandle->bErrflag[nSNRPadID]   = FALSE;
                monitorHandle->bFirstFlag[nSNRPadID] = FALSE;
                stMonitorParam.u8SnrPad              = nSNRPadID;
                MI_VIF_WORKPOOL_ThreadWqAdd(&g_stVifWorkPool, MI_VIF_IMPL_MonitorPorc, &stMonitorParam, sizeof(MI_VIF_IMPL_SensorMonitorParm_t));
            }
        }
    }
    CamOsTimerModify(&monitorHandle->tMonitorTimer, pstModuleCtlAttr->u32SensorMonitorTimer);
}

MI_S32 MI_VIF_IMPL_MonitorSensor(MI_VIF_DEV DevId, MI_BOOL bENABLE)
{
    MI_VIF_GROUP                 groupId    = MI_VIF_GROUP_OF(DevId);
    static MI_U32                s_bTimerOn = FALSE;
    MI_U8                        u8SnrPad, u8Plane;
    MI_VIF_IMPL_ModRes_t        *pstModRes        = gp_stVifModRes;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    DBG_INFO(3300, "[%s] DevId%d monitor %s\n", __func__, DevId, bENABLE ? "on" : "off");
    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(3303, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(groupId, DevId, &u8SnrPad, &u8Plane) == -2)
    {
        DBG_ERR(3309, "Dev:%d get pad id err\n", DevId);
        return E_MI_ERR_FAILED;
    }

    CamOsMutexLock(&pstModRes->stMutex);
    if (bENABLE)
    {
        if (!(pstModRes->stMonitorHandle.nSensorMap & (1 << u8SnrPad)))
        {
            pstModRes->stMonitorHandle.nPrePixCnt[u8SnrPad]  = 0;
            pstModRes->stMonitorHandle.nPreLineCnt[u8SnrPad] = 0;
            pstModRes->stMonitorHandle.bFirstFlag[u8SnrPad]  = FALSE;
            pstModRes->stMonitorHandle.bErrflag[u8SnrPad]    = FALSE;
        }
        pstModRes->stMonitorHandle.nSensorMap |= 1 << u8SnrPad;
    }
    else
    {
        pstModRes->stMonitorHandle.nSensorMap &= ~(1 << u8SnrPad);
    }

    if (pstModRes->stMonitorHandle.nSensorMap)
    {
        if (!s_bTimerOn)
        {
            CamOsTimerInit(&pstModRes->stMonitorHandle.tMonitorTimer);
            CamOsTimerAdd(&pstModRes->stMonitorHandle.tMonitorTimer, pstModuleCtlAttr->u32SensorMonitorTimer, &pstModRes->stMonitorHandle,
                          _MI_VIF_IMPL_WorkerThreadTimeoutMonitor);
            DBG_INFO(3335, "[%s] Snr%d Monitor timer\n", __FUNCTION__, pstModRes->stMonitorHandle.nSensorMap);
            s_bTimerOn = TRUE;
        }
    }
    else
    {
        if (s_bTimerOn == TRUE)
        {
            DBG_INFO(3344, "[%s] Monitor timer delete\n", __FUNCTION__);
            CamOsTimerDeleteSync(&pstModRes->stMonitorHandle.tMonitorTimer);
            CamOsTimerDeinit(&pstModRes->stMonitorHandle.tMonitorTimer);
            s_bTimerOn = FALSE;
        }
    }
    CamOsMutexUnlock(&pstModRes->stMutex);

    return MI_SUCCESS;
}

static void _MI_VIF_IMPL_SensorPwmFSCallback(u32 u32SensorPadId, void *pPrivateData)
{
    MI_U8                 u8VifGroupId;
    MI_U32                u32DevId     = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes    = NULL;
    MI_VIF_IMPL_ModRes_t *pstModuleRes = gp_stVifModRes;

    if (pstModuleRes->pstModuleCtlAttr->u32MulSnrRtValidCnt <= 1)
    {
        return;
    }

    if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_SnrPad2GroupId(u32SensorPadId, &u8VifGroupId, NULL) || u8VifGroupId >= MI_VIF_GROUP_NUM_MAX)
    {
        return;
    }
    u32DevId  = u8VifGroupId * MI_VIF_DEV_NUM_PER_GROUP;
    pstDevRes = MI_VIF_DEV_RES(u32DevId);
    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_U32                   nextChId = MI_VIF_REALTIME_CHN_INVALID, prevChId = MI_VIF_REALTIME_CHN_INVALID;
        MI_VIF_IMPL_DevRes_t    *pstNextDevRes    = NULL;
        MI_VIF_IMPL_DevRes_t    *pstPrevDevRes    = NULL;
        MI_VIF_IMPL_DrvChnRes_t *pstNextDrvChnRes = NULL;
        MI_VIF_IMPL_DrvChnRes_t *pstPrevDrvChnRes = NULL;

        if (DRV_VIF_VirtGetNextRealtimeChn(pstDevRes->u32MainChnId, &nextChId) || nextChId == MI_VIF_REALTIME_CHN_INVALID)
        {
            DBG_WRN(3384, "DRV_VIF_VirtGetNextRealtimeChn fail");
        }

        if (DRV_VIF_VirtGetPrevRealtimeChn(pstDevRes->u32MainChnId, &prevChId) || prevChId == MI_VIF_REALTIME_CHN_INVALID)
        {
            DBG_WRN(3389, "DRV_VIF_VirtGetPrevRealtimeChn fail");
        }

        if (nextChId != MI_VIF_REALTIME_CHN_INVALID)
        {
            pstNextDevRes    = MI_VIF_DEV_RES(nextChId);
            pstNextDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[nextChId];
            if (pstNextDevRes && pstNextDevRes->hMiDev && pstNextDrvChnRes)
            {
                pstNextDrvChnRes->u32NeedNewTaskNum++;
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 3400, "CurChId %d  NextChId %d  u32NeedNewTaskNum %d\n", pstDevRes->u32MainChnId,
                               nextChId, pstNextDrvChnRes->u32NeedNewTaskNum);
                g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstNextDevRes->hMiDev, 0, 0, FALSE);
            }
        }

        if (prevChId != MI_VIF_REALTIME_CHN_INVALID)
        {
            pstPrevDevRes    = MI_VIF_DEV_RES(prevChId);
            pstPrevDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[prevChId];
            if (pstPrevDevRes && pstPrevDevRes->hMiDev && pstPrevDrvChnRes)
            {
                pstPrevDrvChnRes->u32NeedDeqTaskNum++;
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 3412, "CurChId %d  prevChId %d  u32NeedDeqTaskNum %d\n", pstDevRes->u32MainChnId,
                               prevChId, pstPrevDrvChnRes->u32NeedDeqTaskNum);
            }
        }
    }
}

int MI_VIF_IMPL_ResumeEarly(void)
{
    if (MI_VIF_CHECK_AllDevSuspend())
    {
        if (MI_VIF_DRVCFG_Init(E_DRV_VIF_STATUS_RESUME) || MI_VIF_MODPARAM_MulSnrRtCtlAttrInit())
        {
            DBG_ERR(3192, "vif resume fail\n");
            return -1;
        }
    }

    return 0;
}

int MI_VIF_IMPL_SuspendLate(void)
{
    if (MI_VIF_CHECK_AllDevSuspend())
    {
        MI_VIF_DRVCFG_Deinit(E_DRV_VIF_STATUS_SUSPEND);
    }

    return 0;
}
