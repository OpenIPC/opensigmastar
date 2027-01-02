#define MI_PRINT_MATCH IS_PRINT_MATCH_vif

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "sensor/mi_sensor_internal.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "vif/mi_vif_internal.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../drv/inc/drv_vif_event.h"
#include "../drv/inc/drv_vif_utils.h"
#include "../drv/pub/drv_vif_api.h"
#include "../drv/pub/drv_vif_datatype.h"
#include "../drv/pub/drv_vif_internal.h"
#include "../hal/pub/hal_vif_datatype_pub.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"
#include "mi_vif_workpool.h"

extern CamProcEntry_t *MI_DEVICE_GetSelfDir_vif(void);

MI_S32 _MI_VIF_IMPL_SkipFrame(MI_U32 u32GroupId, MI_U32 u32SkipCnt);
static MI_S32 _MI_VIF_IMPL_DisableAllOutputPort(MI_VIF_DEV DevId);

vif_to_sensorif_callback_t VifToSnrCb = {
    .skip_frame = _MI_VIF_IMPL_SkipFrame,
};

MI_VIF_IMPL_ModRes_t *gp_stVifModRes;
MI_VIF_IMPL_ModDbgParams_t *gp_stVifModDbgParams;
MI_VIF_ThreadWqPool_t g_stVifWorkPool;
MI_VIF_IMPL_CallBackList_t g_stCallBackList[MI_VIF_DEV_NUM_MAX][E_MI_VIF_IRQ_MAX];

#define MI_VIF_GROUP_OF(dev) ((dev) / MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_OF(dev)   ((dev) % MI_VIF_DEV_NUM_PER_GROUP)

#define MI_VIF_FENCE_HALF 0x7fffffffffffffffULL
#define MI_VIF_FENCE_WRAP 0x800

#define MI_VIF_DEV_RES(dev) (&gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(dev)].stDevRes[MI_VIF_DEV_OF(dev)])

void _MI_VIF_IMPL_SensorSuspend(void *pData, int pDataSize)
{
    MI_U8 u8SnrPad = *(MI_U8 *)pData;

    g_mi_sensor_internal_apis.mi_sensor_PreSuspend(u8SnrPad);
}

void _MI_VIF_IMPL_SensorResume(void *pData, int pDataSize)
{
    DRV_VIF_SensorResumeParm_t *pstParam = (DRV_VIF_SensorResumeParm_t *)pData;

    g_mi_sensor_internal_apis.mi_sensor_ExitPreSuspend(pstParam->u8SnrPad, pstParam->bReOpen);
}

MI_S32 MI_VIF_IMPL_HwTimerHandler(void *pData)
{
    MI_U8 u8DevId = *(MI_U8 *)pData;
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(u8DevId);
    MI_VIF_IMPL_ChnNode_t *pstNode;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;
    CamOsTimespec_t stTs;

    if (pstDevRes->hMiDev)
    {
        if (!CAM_OS_LIST_EMPTY(&pstDevRes->stDrvChnListHead))
        {
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstDevRes->stDrvChnListHead)
            {
                pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode);
                pstNode->stDrvChnRes->u32NeedNewTaskNum++;
                pstNode->stDrvChnRes->u32NeedDeqTaskNum++;
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 112, "DevId %d, Ch %d Fs num %d \n", pstDevRes->u8DevId,
                               pstNode->stDrvChnRes->u32ChnId, pstNode->stDrvChnRes->u32NeedNewTaskNum);
            }
        }
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, 0, 0);
        CamOsGetMonotonicTime(&stTs);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 120, "vif dev%d, Trigger HWtimer time %llu\n", pstDevRes->u8DevId,
                       MI_VIF_TIME_US(stTs));
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableHwTimer(MI_U8 u8DevId)
{
    MI_U8 u8GroupId = MI_VIF_GROUP_OF(u8DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(u8DevId);
    CamOsTimespec_t stTs;
    MI_U32 u32FrameInterval;
    MI_U32 u32TimeoutMs;
    MI_U32 u32Fps = 0;
    MI_U8 u8SnrPadId;
    MI_U8 u8PlaneId;
    MI_S32 s32Ret;

    s32Ret = g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(u8GroupId, u8DevId, &u8SnrPadId, &u8PlaneId);
    if (s32Ret)
    {
        DBG_ERR(141, "Dev:%d get pad id err\n", u8DevId);
        return E_MI_ERR_FAILED;
    }
    s32Ret = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetFPS(u8SnrPadId, &u32Fps);
    if (s32Ret)
    {
        DBG_ERR(148, "Dev:%d PAD %d get fps err \n", u8DevId, u8SnrPadId);
        return E_MI_ERR_FAILED;
    }
    if (!u32Fps)
    {
        DBG_ERR(154, "sensor fps=0 not valid \n");
        return E_MI_ERR_FAILED;
    }

    if (u32Fps >= 1000)
    {
        u32Fps = u32Fps / 1000;
    }
    u32FrameInterval = 1000 / u32Fps;
    u32TimeoutMs = u32FrameInterval > 100 ? u32FrameInterval * 80 / 100 : u32FrameInterval * 50 / 100;
    if (pstDevRes->pstHwTimer)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_ModTimer(pstDevRes->hMiDev, pstDevRes->pstHwTimer, u32TimeoutMs, 1);
        s32Ret |= g_mi_sys_internal_apis.mi_sys_EnableTimer(pstDevRes->hMiDev, pstDevRes->pstHwTimer);
        if (s32Ret)
        {
            DBG_ERR(170, "Dev:%d enable timer err\n", pstDevRes->u8DevId);
            return E_MI_ERR_FAILED;
        }
    }
    CamOsGetMonotonicTime(&stTs);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 176, "dev:%d, fps:%d, interval:%d, timeoutMs:%d ms enabletimer %llu\n",
                   pstDevRes->u8DevId, u32Fps, u32FrameInterval, u32TimeoutMs, MI_VIF_TIME_US(stTs));

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableHwTimer(MI_U32 u32DevId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(u32DevId);
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstDevRes->hMiDev && pstDevRes->pstHwTimer)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_DisableTimer(pstDevRes->hMiDev, pstDevRes->pstHwTimer);
    }

    return s32Ret;
}

static void _MI_VIF_IMPL_WdmaExpectionHandle(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_U32 u32OutputId, DRV_VIF_FrameEventType_e eType)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(DevId)->stPortRes[PortId];
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32OutputId];
    DRV_VIF_FrameInfo_t *pstFrameInfo = &pstDrvOutputRes->stDrvFrameInfoSave;
    MI_VIF_IMPL_BufferInfo_t *pstBufferInfo;
    struct CamOsListHead_t *pos;
    MI_U64 u64Addr;

    CamOsMemset(pstFrameInfo, 0, sizeof(*pstFrameInfo));
    if (MI_VIF_DRVCFG_QueryFrameInfo(DevId, u32OutputId, pstFrameInfo))
    {
        return;
    }

    switch (eType)
    {
        case E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE:
            u64Addr = pstFrameInfo->u64DoneBase;
            break;
        case E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC:
            u64Addr = pstFrameInfo->u64DVAddr;
            pstDrvOutputRes->u64DoneFence++;
            break;
        default:
            return;
    }

    CAM_OS_LIST_FOR_EACH(pos, &pstPortRes->stBufferListHead)
    {
        pstBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
        if (pstBufferInfo->phyAddr == u64Addr)
        {
            pstBufferInfo->bFramedone = TRUE;
            pstBufferInfo->bNeedDrop = TRUE;
            pstBufferInfo->u64MetaData = pstFrameInfo->u64MetaData;
            MI_VIF_DEV_DBG(DevId, MI_VIF_DBG_BUFFER, 231, "[%s] Find ExpectionBuff DevId%d, Output:%d, Addr:0x%llx\n", __FUNCTION__, DevId,
                           u32OutputId, u64Addr);
            return;
        }
    }
    DBG_WRN(238, "[%s] DevId%d, Output:%d, ExpectionAddr:0x%llx\nLostFrame!!!\n", __FUNCTION__, DevId, u32OutputId, u64Addr);
}

void MI_VIF_IMPL_BuffDoneCheck(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_U32 OutputId)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(DevId)->stPortRes[PortId];
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[OutputId];
    DRV_VIF_FrameInfo_t *pstFrameInfo = &pstDrvOutputRes->stDrvFrameInfoSave;
    MI_VIF_IMPL_BufferInfo_t *pstBufferInfo;
    MI_VIF_IMPL_BufferInfo_t *pstPrevInfo;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *prev;
    MI_BOOL bNeedOffset;
    MI_U64 u64CurPts = 0;
    MI_U32 u32Cnt = 0;

    bNeedOffset = !pstFrameInfo->u64Pts || !pstPortRes->u64SysPtsOffset;
    CamOsMemset(pstFrameInfo, 0, sizeof(*pstFrameInfo));
    if (pstDrvOutputRes->u64DoneFence > pstDrvOutputRes->u64LastTimeFence
        || (pstDrvOutputRes->u64DoneFence < pstDrvOutputRes->u64LastTimeFence && pstDrvOutputRes->u64LastTimeFence > MI_VIF_FENCE_HALF
            && pstDrvOutputRes->u64DoneFence < MI_VIF_FENCE_WRAP))
    {
        pstDrvOutputRes->u64LastTimeFence = pstDrvOutputRes->u64DoneFence;
        if (MI_VIF_DRVCFG_QueryFrameInfo(DevId, OutputId, pstFrameInfo))
        {
            return;
        }
        if (bNeedOffset)
        {
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64CurPts);
            pstPortRes->u64SysPtsOffset = u64CurPts - pstFrameInfo->u64Pts / 1000;
        }

        CAM_OS_LIST_FOR_EACH(pos, &pstPortRes->stBufferListHead)
        {
            pstBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
            if (pstBufferInfo->phyAddr == pstFrameInfo->u64DoneBase)
            {
                pstBufferInfo->bFramedone = TRUE;
                pstBufferInfo->u64MetaData = pstFrameInfo->u64MetaData;
                pstDrvOutputRes->u64MataInfo = pstFrameInfo->u64MetaData;
                MI_VIF_DEV_DBG(DevId, MI_VIF_DBG_BUFFER, 284, "Find Done Addr DevId%d, Output:%d, DoneAddr:0x%llx\n", DevId, OutputId,
                               pstBufferInfo->phyAddr);
                if (!u32Cnt)
                {
                    return;
                }
                break;
            }
            u32Cnt++;
        }

        pstBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
        for (prev = pos->pPrev; !CAM_OS_LIST_IS_LAST(prev, &pstPortRes->stBufferListHead); prev = prev->pPrev)
        {
            pstPrevInfo = CAM_OS_LIST_ENTRY(prev, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
            if (pstPrevInfo->u32OutputId == pstBufferInfo->u32OutputId)
            {
                pstPrevInfo->bFramedone = TRUE;
                pstPrevInfo->bNeedDrop = TRUE;
                MI_VIF_DEV_DBG(DevId, MI_VIF_DBG_BUFFER, 305, "LostFrameDone force drop!!! DevId%d, Output:%d, BuffAddr:0x%llx\n", DevId,
                               OutputId, pstPrevInfo->phyAddr);
            }
        }
    }
}

static MI_S32 _MI_VIF_IMPL_PerformCallBackList(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_CallBackList_t *pstCallBackList)
{
    MI_VIF_IMPL_InternalCallBackParam_t *pstParam;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;

    if (!pstCallBackList->stCBListHead.pNext || !pstCallBackList->stCBListHead.pPrev
        || CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        return MI_SUCCESS;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
    {
        pstParam = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InternalCallBackParam_t, stCallBackList);
        if (pstParam)
        {
            CamOsSpinLockIrqSave(&pstCallBackList->stCBSpinLock);
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 334, "pfnCallBackFunc %px, data %llu \n",
                           pstParam->stCallBackParam.pfnCallBackFunc, pstParam->stCallBackParam.u64Data);
            pstParam->stCallBackParam.pfnCallBackFunc(pstParam->stCallBackParam.u64Data);
            CamOsSpinUnlockIrqRestore(&pstCallBackList->stCBSpinLock);
        }
    }

    return MI_SUCCESS;
}

void _MI_VIF_IMPL_CheckSetSensorSuspend(MI_VIF_DEV DevId)
{
    MI_U32 GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_U32 u32Status = 2;
    MI_U8 u8SnrPad = 0;
    MI_U8 u8PlaneId = 0;

    if (!pstDevRes->stSleepModeParams.bSleepEnable)
    {
        return;
    }

    if (!pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep || !--pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep)
    {
        if (pstDevRes->bAovLastFrame == TRUE || pstDevRes->stPortRes[0].stBindSetting.u16BindMode != E_MI_SYS_BIND_TYPE_REALTIME)
        {
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(GroupId, DevId, &u8SnrPad, &u8PlaneId);
            g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPad, &u32Status);
            if (u32Status == E_MI_SNR_PM_RESUME)
            {
                MI_VIF_WORK_ThreadWqAdd(&g_stVifWorkPool, _MI_VIF_IMPL_SensorSuspend, &u8SnrPad, sizeof(u8SnrPad));
                CamOsPrintf("\001" "6" "[%s]add sensor suspend WQ.\n", __FUNCTION__);
            }
            pstDevRes->bAovLastFrame = FALSE;
        }
    }

    if (g_mi_vif_internal_apis.mi_vif_FrameEndNotify)
    {
        pstDevRes->stFrameEndInfo.vifDevId = DevId;
        pstDevRes->stFrameEndInfo.u32FrameCnt++;
        pstDevRes->stFrameEndInfo.bDoneFlag = !pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep;
        g_mi_vif_internal_apis.mi_vif_FrameEndNotify(&pstDevRes->stFrameEndInfo);
    }
}

void _MI_VIF_IMPL_FrameEndCallback(u32 u32DrvChnId, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    MI_VIF_DrvChnRes_t *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[u32DrvChnId];
    CUS_UserDefSnrInfo_t stSnrInfo;
    CamOsTimespec_t stTs;

    if (!pstDevRes || !pstDevRes->bEnable)
    {
        return;
    }

    CamOsMemset(&stSnrInfo, 0, sizeof(stSnrInfo));
    _MI_VIF_IMPL_CheckSetSensorSuspend(pstDevRes->u8DevId);
    CamOsGetMonotonicTime(&stTs);
    pstDrvChnRes->u32FrameActive = MI_VIF_TIME_US(stTs) - pstDrvChnRes->u64FSTimestamp;
    pstDrvChnRes->u32FramedoneNum++;
    if (pstDevRes->u8IrInfo & 0xf)
    {
        CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
        pstDevRes->u8IrInfo = pstDevRes->u8IrInfo << 4;
        CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
    }
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_FrameEndNotify(u32DrvChnId);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 423, "Dev %d Chn %d, Fd num %d NewTask %d, deqtask %d\n", pstDevRes->u8DevId, u32DrvChnId,
                   pstDrvChnRes->u32FramedoneNum, pstDrvChnRes->u32NeedNewTaskNum, pstDrvChnRes->u32NeedDeqTaskNum);
    _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &g_stCallBackList[pstDevRes->u8DevId][E_MI_VIF_IRQ_FRAMEEND]);
}

static MI_U32 _MI_VIF_IMPL_GetNextModelBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    mi_sys_BindChnPort_t *pstInputPort = &pstDevRes->stChnInputPort;
    mi_sys_ChnBufInfo_t stBufInfo = {0};

    g_mi_sys_internal_apis.mi_sys_GetChnBufInfo2(pstInputPort->eModId, pstInputPort->u8DevId, pstInputPort->u16ChnId, pstInputPort->u8PassId,
                                                 &stBufInfo);
    CamOsPrintf("isp cnt: %u\n", stBufInfo.au16InputPortBufPendingCnt[pstInputPort->u8PortId]);

    return stBufInfo.au16InputPortBufPendingCnt[pstInputPort->u8PortId];
}

void _MI_VIF_IMPL_FrameStartCallback(u32 u32DrvChnId, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    MI_VIF_DrvChnRes_t *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[u32DrvChnId];
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstCtlAttr = pstModRes->pstModuleCtlAttr;
    DrvSnrVifVsInfo_t stVsInfo;
    CamOsTimespec_t stTs;
    MI_U64 u64Time;

    if (!pstDevRes || !pstDevRes->bEnable)
    {
        return;
    }

    CamOsGetMonotonicTime(&stTs);
    u64Time = MI_VIF_TIME_US(stTs);
    pstDrvChnRes->u32FSInterval = u64Time - pstDrvChnRes->u64FSTimestamp;
    pstDrvChnRes->u64FSTimestamp = u64Time;
    if (pstCtlAttr->bUseHWTimer)
    {
        MI_VIF_IMPL_EnableHwTimer(pstDevRes->u8DevId);
    }
    else
    {
        pstDrvChnRes->u32FramestartNum++;
    }

    g_mi_sensor_internal_apis.DRV_SENSOR_IF_FrameStartNotify(u32DrvChnId, &stVsInfo);
    if (stVsInfo.enType)
    {
        CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
        if (pstDevRes->u8IrInfo & 0xf)
        {
            pstDevRes->u8IrInfo = (pstDevRes->u8IrInfo << 4) | 3;
        }
        else
        {
            pstDevRes->u8IrInfo = (pstDevRes->u8IrInfo & 0xf0) | (stVsInfo.enType & 0xf);
        }
        CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
    }

    if (pstDevRes->u32SkipCnt)
    {
        if (!--pstDevRes->u32SkipCnt)
        {
            DBG_KMSG(478, "[vif]Vif Dev %d skip frame done\n", pstDevRes->u8DevId);
            MI_VIF_DRVCFG_StreamOnOff(pstDevRes->u8DevId, TRUE, FALSE);
        }
        return;
    }

    if (pstDevRes->stSleepModeParams.bSleepEnable == TRUE && pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep <= 1)
    {
        pstDrvChnRes->u32NeedDeqTaskNum++;
        if (pstDevRes->stPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && _MI_VIF_IMPL_GetNextModelBufCnt(pstDevRes) <= 1)
        {
            MI_BOOL bStreamStatus = TRUE;

            MI_VIF_DRVCFG_GetStreamStatus(pstDevRes->u8DevId, &bStreamStatus);
            MI_VIF_DRVCFG_StreamOnOff(pstDevRes->u8DevId, FALSE, FALSE);
            pstDevRes->bAovLastFrame = TRUE;
            CamOsPrintf("[DBG]FS mask status %d, set stream off\n", bStreamStatus);
        }
    }
    else
    {
        pstDrvChnRes->u32NeedNewTaskNum++;
        pstDrvChnRes->u32NeedDeqTaskNum++;
    }
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 504, "Dev %d, Chn %d, Fs num %d newtask %d, deqtask %d\n", pstDevRes->u8DevId, u32DrvChnId,
                   pstDrvChnRes->u32FramestartNum, pstDrvChnRes->u32NeedNewTaskNum, pstDrvChnRes->u32NeedDeqTaskNum);

    if (pstDevRes->stPortRes[0].bEnable || pstDevRes->stPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        CamOsGetMonotonicTime(&stTs);
        if (!pstCtlAttr->bUseHWTimer)
        {
            if (CamOsAtomicRead(&pstModRes->u32RealtimeBindCnt) > 1)
            {
                MI_VIF_IMPL_DevRes_t *pstNextDevRes;
                MI_U32 u32NextChnId;

                mi_vif_GetRealtimeWorkCh(&u32NextChnId, TRUE);
                pstNextDevRes = MI_VIF_DEV_RES(u32NextChnId);
                pstDrvChnRes->u32FramestartNum--;
                gp_stVifModRes->stDrvRes.stDrvChnRes[u32NextChnId].u32FramestartNum++;
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 528, "CurDevid %d nextDevId %d", pstDevRes->u8DevId, u32NextChnId);
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstNextDevRes->hMiDev, 0, 0, 0);
            }
            else
            {
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, 0, 0);
            }
        }
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 537, "Dev%d, Chn %d, fs time %llu\n", pstDevRes->u8DevId, pstDevRes->u32MainChnId,
                       MI_VIF_TIME_US(stTs));
        _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &g_stCallBackList[pstDevRes->u8DevId][E_MI_VIF_IRQ_FRAMESTART]);
    }
}

void _MI_VIF_IMPL_FrameLineCountCallback(u32 u32DrvChnId, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    CamOsTimespec_t stTs;
    MI_U64 u64Time;

    if (!pstDevRes || !pstDevRes->bEnable)
    {
        return;
    }

    CamOsGetMonotonicTime(&stTs);
    u64Time = MI_VIF_TIME_US(stTs);
    DBG_INFO(552, "callback ts %llu\n", u64Time);
    _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &g_stCallBackList[pstDevRes->u8DevId][E_MI_VIF_IRQ_LINEHIT]);
}

void _MI_VIF_IMPL_FifoFullCallback(u32 u32DrvChnId, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    MI_VIF_IMPL_BufferInfo_t *pstBufferInfo;
    struct CamOsListHead_t *pos;

    if (!pstDevRes || !pstDevRes->bEnable)
    {
        return;
    }

    pstDevRes->bDrvException = TRUE;
    if (CAM_OS_LIST_EMPTY(&pstDevRes->stPortRes[0].stBufferListHead))
    {
        return;
    }
    CAM_OS_LIST_FOR_EACH(pos, &pstDevRes->stPortRes[0].stBufferListHead)
    {
        pstBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
        pstBufferInfo->bFramedone = TRUE;
        pstBufferInfo->bNeedDrop = TRUE;
    }
}

void _MI_VIF_IMPL_ChnEventCallback(u32 u32DrvChnId, DRV_VIF_EventType_e eType, void *pPrivateData)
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

void _MI_VIF_IMPL_UpdatePortEvent(MI_VIF_IMPL_PortRes_t *pstPortRes, DRV_VIF_FrameEventType_e eType)
{
    MI_VIF_IMPL_OutputNode_t *pstNode;
    struct CamOsListHead_t *pos;
    MI_U32 u32MinCnt;

    pstNode = CAM_OS_LIST_FIRST_ENTRY(&pstPortRes->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
    u32MinCnt = pstNode->stDrvOutputRes->u32EventCnt[eType];
    CAM_OS_LIST_FOR_EACH(pos, &pstPortRes->stDrvOutputListHead)
    {
        pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
        if (u32MinCnt >= pstNode->stDrvOutputRes->u32EventCnt[eType])
        {
            u32MinCnt = pstNode->stDrvOutputRes->u32EventCnt[eType];
        }
    }
    pstPortRes->u32EventCnt[eType] = u32MinCnt;
}

void _MI_VIF_IMPL_OutputEventCallback(u32 u32OutputId, DRV_VIF_FrameEventType_e eType, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_VIF_PORT PortId = 0;
    MI_VIF_DEV DevId;
    MI_U32 u32EventCnt = 0;
    CamOsTimespec_t stTs;
    char szInfo[128];

    if (!pstDevRes || !pstDevRes->bEnable)
    {
        return;
    }

    DevId = pstDevRes->u8DevId;
    pstPortRes = &pstDevRes->stPortRes[PortId];
    pstDrvOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32OutputId];
    CamOsMemset(szInfo, 0, sizeof(szInfo));
    MI_VIF_TRANS_OuputEventTypeToInfo(eType, szInfo, &u32EventCnt, pstDrvOutputRes);
    _MI_VIF_IMPL_UpdatePortEvent(pstPortRes, eType);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 644, "DevId %d port %d, output %d %s num %d\n",
                   pstDevRes->u8DevId, PortId, u32OutputId, szInfo, u32EventCnt);

    if (eType == E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE || eType == E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC)
    {
        _MI_VIF_IMPL_WdmaExpectionHandle(pstDevRes->u8DevId, PortId, u32OutputId, eType);
        return;
    }

    switch (eType)
    {
        case E_VIF_FRAME_EVENT_WDMA_FRAME_START:
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(MI_VIF_DEV_RES(DevId)->hMiDev, 0, 0, 0);
            break;
        case E_VIF_FRAME_EVENT_WDMA_DONE:
            pstDrvOutputRes->u64DoneFence++;
            if (pstDevRes->u8IrInfo & 0xf)
            {
                CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
                pstDevRes->u8IrInfo = pstDevRes->u8IrInfo << 4;
                CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
            }
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(MI_VIF_DEV_RES(DevId)->hMiDev, 0, 0, 0);
            break;
        case E_VIF_FRAME_EVENT_WDMA_LINE_CNT:
            CamOsGetMonotonicTime(&stTs);
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 673, "vif dev%d, ouput %d  %s time %llu\n",
                           pstDevRes->u8DevId, u32OutputId, szInfo, MI_VIF_TIME_US(stTs));
            _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &g_stCallBackList[pstDevRes->u8DevId][E_MI_VIF_IRQ_FRAMESTART]);
            break;
        default:
            break;
    }
}

static void _MI_VIF_IMPL_WakeUpSys(MI_VIF_DEV u32VifDev, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    if (pstDevRes && pstDevRes->bEnable)
    {
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, 0, 0);
    }
}

void MI_VIF_IMPL_TimerFunc(void *data)
{
}

static MI_S32 _MI_VIF_IMPL_DrvResInit(void)
{
    MI_VIF_IMPL_DrvRes_t *pstDrvRes = &gp_stVifModRes->stDrvRes;
    MI_U32 i;

    CamOsMemset(pstDrvRes, 0, sizeof(*pstDrvRes));

    for (i = 0; i < MI_VIF_GROUP_NUM_MAX; i++)
    {
        if (DRV_VIF_VirtualGetDrvCap(E_DRV_VIF_RES_INPUT, i, &pstDrvRes->stDrvInputRes[i].stDrvInputCap))
        {
            DBG_ERR(741, "VIF Input resouce init fail \n");
            return E_MI_ERR_FAILED;
        }
        pstDrvRes->stDrvInputRes[i].u32InputId = i;
        pstDrvRes->stDrvInputRes[i].eStatus = E_VIF_INPUT_STATUS_READY;
    }

    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        MI_VIF_IMPL_ModuleCtlAttr_t *pstCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

        if (DRV_VIF_VirtualGetDrvCap(E_DRV_VIF_RES_CHN, i, &pstDrvRes->stDrvChnRes[i].stDrvChnCap))
        {
            DBG_ERR(755, "VIF Chn resouce init fail \n");
            return E_MI_ERR_FAILED;
        }
        pstDrvRes->stDrvChnRes[i].u32ChnId = i;
        if (pstCtlAttr->stDrvChnCtlAttr[i].u32ChnNeedUseOutputId < MI_VIF_OUTPUT_NUM_MAX)
        {
            pstDrvRes->stDrvChnRes[i].u32ChnNeedUseOutputId = pstCtlAttr->stDrvChnCtlAttr[i].u32ChnNeedUseOutputId;
        }
        else
        {
            pstDrvRes->stDrvChnRes[i].u32ChnNeedUseOutputId = 0xff;
        }
    }

    for (i = 0; i < MI_VIF_OUTPUT_NUM_MAX; i++)
    {
        if (DRV_VIF_VirtualGetDrvCap(E_DRV_VIF_RES_OUTPUT, i, &pstDrvRes->stDrvOutputRes[i].stDrvOutputCap))
        {
            DBG_ERR(775, "VIF Output resouce init fail \n");
            return E_MI_ERR_FAILED;
        }
        pstDrvRes->stDrvOutputRes[i].u32OutputId = i;
        pstDrvRes->stDrvOutputRes[i].eStatus = E_VIF_OUTPUT_STATUS_READY;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_GroupParamInit(MI_VIF_GROUP GroupId)
{
    CAM_OS_INIT_LIST_HEAD(&gp_stVifModRes->stGroupRes[GroupId].stDrvInputListHead);

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_DevParamInit(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_DEV DevId;

    pstDevRes = &gp_stVifModRes->stGroupRes[GroupId].stDevRes[0];
    for (DevId = GroupId * MI_VIF_DEV_NUM_PER_GROUP; DevId < (GroupId + 1) * MI_VIF_DEV_NUM_PER_GROUP; DevId++, pstDevRes++)
    {
        CamOsMemset(pstDevRes, 0, sizeof(*pstDevRes));
        pstDevRes->u8DevId = DevId;
        pstDevRes->u8CoreId = DevId < MI_VIF_DEV_NUM_MAX ? 0 : 1;
        CAM_OS_INIT_LIST_HEAD(&pstDevRes->stDrvChnListHead);
        CamOsRwsemInit(&pstDevRes->stDevMutex);
        CamOsSpinInit(&pstDevRes->stSpinlock);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_PortParamInit(MI_VIF_GROUP GroupId)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_U32 i;

    for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
    {
        pstPortRes = &gp_stVifModRes->stGroupRes[GroupId].stDevRes[i].stPortRes[0];
        pstPortRes->u16InitAtom = 1;
        pstPortRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstPortRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
        pstPortRes->u8LastPhylayoutType = 0xff;
        pstPortRes->u32OutputNum = 0;
        CAM_OS_INIT_LIST_HEAD(&pstPortRes->stDrvOutputListHead);
        CamOsSpinInit(&pstPortRes->stBufferSpinlock);
    }

    return MI_SUCCESS;
}

static void _MI_VIF_IMPL_InputNodeFree(MI_VIF_IMPL_GroupRes_t *pstGroupRes)
{
    MI_VIF_IMPL_InputNode_t *pstNode;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;

    if (!CAM_OS_LIST_EMPTY_CAREFUL(&pstGroupRes->stDrvInputListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstGroupRes->stDrvInputListHead)
        {
            pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InputNode_t, stInputListNode);
            CAM_OS_LIST_DEL(pos);
            CamOsMemRelease(pstNode);
        }
    }
    pstGroupRes->u32InputNum = 0;
}

static MI_S32 _MI_VIF_IMPL_GroupStitchCfg(MI_VIF_GROUP GroupId, MI_U32 StitchMask)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    MI_VIF_IMPL_InputNode_t *pstNode;
    MI_U32 i = 0;

    if (!StitchMask)
    {
        StitchMask = 1 << GroupId;
    }

    while (StitchMask)
    {
        if (StitchMask & 1)
        {
            pstNode = CamOsMemAlloc(sizeof(*pstNode));
            if (!pstNode)
            {
                DBG_ERR(891, "group %d, input %d, mem alloc failed !!!\n", GroupId, i);
                return MI_ERR_VIF_NOMEM;
            }
            CamOsMemset(pstNode, 0, sizeof(*pstNode));
            DBG_KMSG(896, "Group %d add input %d \n", GroupId, i);
            pstNode->stDrvInputRes = &gp_stVifModRes->stDrvRes.stDrvInputRes[i];
            CAM_OS_LIST_ADD_TAIL(&pstNode->stInputListNode, &pstGroupRes->stDrvInputListHead);
            pstGroupRes->u32InputNum++;
        }
        i++;
        StitchMask >>= 1;
    }

    return MI_SUCCESS;
}

MI_S32 _MI_VIF_IMPL_GroupCfg(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32 s32Ret;

    _MI_VIF_IMPL_InputNodeFree(&gp_stVifModRes->stGroupRes[GroupId]);
    s32Ret = _MI_VIF_IMPL_GroupStitchCfg(GroupId, pstGroupAttr->u32GroupStitchMask);
    if (s32Ret)
    {
        return s32Ret;
    }

    return MI_VIF_DRVCFG_GroupSetConfig(pstGroupAttr, GroupId);
}

static MI_S32 _MI_VIF_IMPL_SingleChnDevCfg(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *stDevAttr)
{
    MI_U32 GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_IMPL_InputNode_t *pstInputNode;
    MI_VIF_IMPL_ChnNode_t *pstNode;
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId;

    CAM_OS_LIST_FOR_EACH(pos, &pstGroupRes->stDrvInputListHead)
    {
        pstInputNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InputNode_t, stInputListNode);
        u32ChnId = pstInputNode->stDrvInputRes->u32InputId * MI_VIF_DEV_NUM_PER_GROUP;
        pstNode = CamOsMemAlloc(sizeof(*pstNode));
        if (!pstNode)
        {
            DBG_ERR(948, "DevId %d, u32ChnId %d, mem alloc failed !!!\n", DevId, u32ChnId);
            return MI_ERR_VIF_NOMEM;
        }
        DBG_KMSG(952, "Dev %u add channel %u \n", DevId, u32ChnId);
        pstNode->stDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[u32ChnId];
        CAM_OS_LIST_ADD_TAIL(&pstNode->stChnListNode, &pstDevRes->stDrvChnListHead);
        pstDevRes->u32ChnNum++;
    }
    pstDevRes->u32MainChnId = DevId;

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_MultiChnDevCfg(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *stDevAttr)
{
    MI_U32 GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_U32 u32HdrNum = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_VIF_IMPL_InputNode_t *pstInputNode;
    MI_VIF_IMPL_ChnNode_t *pstNode;
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId;
    MI_U32 i;

    CAM_OS_LIST_FOR_EACH(pos, &pstGroupRes->stDrvInputListHead)
    {
        pstInputNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InputNode_t, stInputListNode);
        for (i = 0; i < u32HdrNum; i++)
        {
            u32ChnId = pstInputNode->stDrvInputRes->u32InputId * MI_VIF_DEV_NUM_PER_GROUP + i;
            pstNode = CamOsMemAlloc(sizeof(*pstNode));
            if (!pstNode)
            {
                DBG_ERR(1008, "DevId %d, u32ChnId %d, mem alloc failed !!!\n", DevId, u32ChnId);
                return MI_ERR_VIF_NOMEM;
            }
            MI_VIF_DEBUG_API((char *)__FUNCTION__, 1012, "Dev %u add channel %u \n", DevId, u32ChnId);
            CamOsMemset(pstNode, 0, sizeof(*pstNode));
            pstNode->stDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[u32ChnId];
            pstNode->stDrvChnRes->eStatus = E_VIF_OUTPUT_STATUS_WORKING;
            CAM_OS_LIST_ADD(&pstNode->stChnListNode, &pstDevRes->stDrvChnListHead);
            pstDevRes->u32ChnNum++;
        }
    }
    pstDevRes->u32MainChnId = DevId;

    return 1;
}

static void _MI_VIF_IMPL_OutputNodeFree(MI_VIF_IMPL_PortRes_t *pstDevPortRes)
{
    MI_VIF_IMPL_OutputNode_t *pstNode;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;

    CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstDevPortRes->stDrvOutputListHead)
    {
        pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
        MI_VIF_DEBUG_API((char *)__FUNCTION__, 1033, "Port %u Del output %u \n", pstDevPortRes->u8PortId,
                         pstNode->stDrvOutputRes->u32OutputId);
        pstNode->stDrvOutputRes->eStatus = E_VIF_OUTPUT_STATUS_READY;
        pstNode->stDrvOutputRes->u32BindChnId = 0xff;
        CAM_OS_LIST_DEL(pos);
        CamOsMemRelease(pstNode);
    }
    pstDevPortRes->u32OutputNum = 0;
}

static void _MI_VIF_IMPL_ChnNodeFree(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_VIF_IMPL_ChnNode_t *pstNode;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;

    if (!CAM_OS_LIST_EMPTY(&pstDevRes->stDrvChnListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstDevRes->stDrvChnListHead)
        {
            pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode);
            MI_VIF_DEBUG_API((char *)__FUNCTION__, 1050, "Dev %u Del channel %u \n", pstDevRes->u8DevId,
                             pstNode->stDrvChnRes->u32ChnId);
            CAM_OS_LIST_DEL(pos);
            CamOsMemRelease(pstNode);
        }
    }
    pstDevRes->u32ChnNum = 0;
}

MI_S32 _MI_VIF_IMPL_DevCfg(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *stDevAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];

    _MI_VIF_IMPL_ChnNodeFree(pstDevRes);

    switch (pstGroupRes->stGroupAttr.eIntfMode)
    {
        case E_MI_VIF_MODE_BT656:
        case E_MI_VIF_MODE_DIGITAL_CAMERA:
        case E_MI_VIF_MODE_BT1120_STANDARD:
        case E_MI_VIF_MODE_BT1120_INTERLEAVED:
            _MI_VIF_IMPL_SingleChnDevCfg(DevId, stDevAttr);
            break;
        case E_MI_VIF_MODE_MIPI:
        case E_MI_VIF_MODE_LVDS:
            if (MI_VIF_CHECK_IsBayer(stDevAttr->eInputPixel)
                && (pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_VC
                    || pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_DOL
                    || pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_LI
                    || pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_COMPVS))
            {
                _MI_VIF_IMPL_MultiChnDevCfg(DevId, stDevAttr);
            }
            else
            {
                _MI_VIF_IMPL_SingleChnDevCfg(DevId, stDevAttr);
            }
            break;
        default:
            DBG_WRN(1088, "Dev %d intf mode %d error\n", DevId, pstGroupRes->stGroupAttr.eIntfMode);
            return 1;
    }

    return MI_VIF_DRVCFG_DevSetConfig(DevId, stDevAttr);
}

static MI_S32 _MI_VIF_IMPL_FixedOutputCfg(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes,
                                          DRV_VIF_OutputType_e eOutputType)
{
    MI_VIF_IMPL_OutputNode_t *pstNode;
    MI_VIF_IMPL_ChnNode_t *pstChnNode;
    MI_VIF_DrvOutputRes_t *pstOutputRes;
    struct CamOsListHead_t *pos;
    MI_U32 u32OutputId;
    MI_U32 u32ChnId;
    MI_S32 s32Ret = MI_SUCCESS;

    CAM_OS_LIST_FOR_EACH(pos, &pstDevRes->stDrvChnListHead)
    {
        pstChnNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode);
        u32ChnId = pstChnNode->stDrvChnRes->u32ChnId;
        u32OutputId = pstChnNode->stDrvChnRes->u32ChnNeedUseOutputId;
        if (u32OutputId >= MI_VIF_OUTPUT_NUM_MAX)
        {
            s32Ret = 1;
            goto fail;
        }
        pstOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[u32OutputId];
        if (pstOutputRes->stDrvOutputCap.output_type != eOutputType)
        {
            s32Ret = 1;
            goto fail;
        }
        pstNode = CamOsMemAlloc(sizeof(*pstNode));
        if (!pstNode)
        {
            DBG_ERR(1131, "Chn %d, Output %d, mem alloc failed !!!\n", u32ChnId, u32OutputId);
            s32Ret = MI_ERR_VIF_NOMEM;
            goto fail;
        }
        pstNode->stDrvOutputRes = pstOutputRes;
        pstOutputRes->u32BindChnId = u32ChnId;
        CAM_OS_LIST_ADD_TAIL(&pstNode->stOutputListNode, &pstPortRes->stDrvOutputListHead);
        pstPortRes->u32OutputNum++;
        DBG_KMSG(1141, "Chn %u add output %u \n", u32ChnId, u32OutputId);
    }

    return MI_SUCCESS;

fail:
    _MI_VIF_IMPL_OutputNodeFree(pstPortRes);

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_AutoOutputCfg(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes,
                                         DRV_VIF_OutputType_e eOutputType)
{
    MI_VIF_DrvOutputRes_t *pstOutputRes;
    MI_VIF_IMPL_OutputNode_t *pstNode;
    MI_VIF_IMPL_ChnNode_t *pstChnNode;
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId;
    MI_S32 s32Ret;
    MI_U32 i;

    CAM_OS_LIST_FOR_EACH(pos, &pstDevRes->stDrvChnListHead)
    {
        pstChnNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_ChnNode_t, stChnListNode);
        u32ChnId = pstChnNode->stDrvChnRes->u32ChnId;
        pstNode = CamOsMemAlloc(sizeof(*pstNode));
        if (!pstNode)
        {
            DBG_ERR(1169, "Chn %d, Output %d, mem alloc failed !!!\n", u32ChnId, MI_VIF_OUTPUT_NUM_MAX);
            s32Ret = MI_ERR_VIF_NOMEM;
            goto fail;
        }
        if (CamOsAtomicRead(&gp_stVifModRes->u32RealtimeBindCnt) <= 1)
        {
            for (i = 0; i < MI_VIF_OUTPUT_NUM_MAX; i++)
            {
                if (gp_stVifModRes->stDrvRes.stDrvOutputRes[i].eStatus == E_VIF_OUTPUT_STATUS_READY
                    && gp_stVifModRes->stDrvRes.stDrvOutputRes[i].stDrvOutputCap.output_type == eOutputType)
                {
                    gp_stVifModRes->stDrvRes.stDrvOutputRes[i].eStatus = E_VIF_OUTPUT_STATUS_WORKING;
                    break;
                }
            }
            if (i == MI_VIF_OUTPUT_NUM_MAX)
            {
                CamOsMemRelease(pstNode);
                s32Ret = 1;
                goto fail;
            }
        }
        else
        {
            i = MI_VIF_OUTPUT_NUM_MAX - 1;
        }
        pstOutputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[i];
        pstNode->stDrvOutputRes = pstOutputRes;
        pstOutputRes->u32BindChnId = u32ChnId;
        CAM_OS_LIST_ADD_TAIL(&pstNode->stOutputListNode, &pstPortRes->stDrvOutputListHead);
        pstPortRes->u32OutputNum++;
        DBG_KMSG(1205, "Chn %u add output %u \n", u32ChnId, i);
    }

    return MI_SUCCESS;

fail:
    _MI_VIF_IMPL_OutputNodeFree(pstPortRes);

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_FramePortCfg(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_ModuleCtlAttr_t *pstCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    DRV_VIF_OutputType_e eOutputType = E_DRV_VIF_OUTPUT_TYPE_FRAME_BASE;

    if (pstPortRes->stBindModeInfo.eModId > E_MI_MODULE_ID_MAX)
    {
        return 1;
    }

    if (pstPortRes->stBindSetting.u16BindMode & E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (pstPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_ISP)
        {
            eOutputType = E_DRV_VIF_OUTPUT_TYPE_REAL_ISP;
        }
        else
        {
            eOutputType = E_DRV_VIF_OUTPUT_TYPE_REAL_SCL;
        }
    }
    DBG_KMSG(1236, "PortConfig bind_mode %u bind_mod %u eNeedOutputType %u\n", pstPortRes->stBindSetting.u16BindMode,
             pstPortRes->stBindModeInfo.eModId, eOutputType);

    if (pstCtlAttr->bUseFixedOutput)
    {
        return _MI_VIF_IMPL_FixedOutputCfg(pstDevRes, pstPortRes, eOutputType);
    }

    return _MI_VIF_IMPL_AutoOutputCfg(pstDevRes, pstPortRes, eOutputType);
}

MI_S32 _MI_VIF_IMPL_PortCfg(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];

    if (pstPortRes->u8RefCnt)
    {
        return MI_SUCCESS;
    }

    if (CAM_OS_LIST_EMPTY(&pstDevRes->stDrvChnListHead))
    {
        DBG_KMSG(1261, "Dev%u input list is empty!", DevId);
        return 1;
    }

    if (CAM_OS_LIST_EMPTY(&pstPortRes->stDrvOutputListHead))
    {
        _MI_VIF_IMPL_OutputNodeFree(pstPortRes);
        if (_MI_VIF_IMPL_FramePortCfg(DevId, PortId))
        {
            return 1;
        }
    }

    return MI_VIF_DRVCFG_PortCfg(DevId, PortId);
}

static MI_S32 _MI_VIF_IMPL_WaitPortAllFrameDone(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_BufferInfo_t *pstBufferInfo;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;
    MI_U8 u8TryCnt = 0;

    while (CamOsAtomicRead(&pstPortRes->stAtomTask))
    {
        gp_stVifModRes->stDrvRes.stDrvChnRes[DevId].u32NeedDeqTaskNum++;
        _MI_VIF_IMPL_WakeUpSys(DevId, pstDevRes);
        if (u8TryCnt < 50)
        {
            u8TryCnt++;
            CamOsMsSleep(20);
        }
        else
        {
            DBG_WRN(1304, "group%d Dev %d port %d try 50 not return %d buffer\n", MI_VIF_GROUP_OF(DevId), DevId, PortId,
                    CamOsAtomicRead(&pstPortRes->stAtomTask));
            u8TryCnt = 0;
        }
    }

    pstPortRes->stPortDbgInfo.u16PortFps = 0;
    pstPortRes->stPortDbgInfo.u16FloatFps = 0;
    pstPortRes->bFrc = FALSE;
    CamOsMemset(pstPortRes->stDropFrameInfo, 0, sizeof(pstPortRes->stDropFrameInfo));

    if (!CAM_OS_LIST_EMPTY(&pstPortRes->stBufferListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstPortRes->stBufferListHead)
        {
            pstBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
            if (pstBufferInfo)
            {
                if (pstBufferInfo->bSkipFrame != TRUE)
                {
                    DBG_WRN(1333, "group%d Dev %d port %d disable, still have buffer:0x%x\n", MI_VIF_GROUP_OF(DevId), DevId,
                            PortId, pstBufferInfo->phyAddr);
                }
                CAM_OS_LIST_DEL(pos);
                CamOsMemCacheFree(&pstDevRes->stDevCachePool, pstBufferInfo);
            }
        }
    }

    return MI_SUCCESS;
}

static void _MI_VIF_IMPL_ModDbgParams_Init(MI_VIF_IMPL_ModRes_t *pstModRest)
{
    if (gp_stVifModDbgParams)
    {
        DBG_WRN(1349, "MI_VIF already Inited, return ok !\n");
        gp_stVifModDbgParams->pstVifModRes = pstModRest;
        return;
    }

    gp_stVifModDbgParams = CamOsMemAlloc(sizeof(*gp_stVifModDbgParams));
    MI_BUG_ON(1355, !gp_stVifModDbgParams);
    CamOsMemset(gp_stVifModDbgParams, 0, sizeof(*gp_stVifModDbgParams));
    gp_stVifModDbgParams->pstVifModRes = pstModRest;
    gp_stVifModDbgParams->pstVifProcfsOps = CamOsMemAlloc(sizeof(*gp_stVifModDbgParams->pstVifProcfsOps));
    MI_BUG_ON(1359, !gp_stVifModDbgParams->pstVifProcfsOps);
    CamOsMemset(gp_stVifModDbgParams->pstVifProcfsOps, 0, sizeof(*gp_stVifModDbgParams->pstVifProcfsOps));
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_Datagen = MI_VIF_DRVCFG_DataGen;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_PatGen = MI_VIF_DRVCFG_PatGen;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_PortStatQuery = MI_VIF_DRVCFG_PortStatQuery;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DRVCFG_QueryFrameInfo = MI_VIF_DRVCFG_QueryFrameInfo;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_TRANS_PixelToString = MI_VIF_TRANS_PixelToString;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_DisableOutputPort = MI_VIF_IMPL_DisableOutputPort;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_EnableOutputPort = MI_VIF_IMPL_EnableOutputPort;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_LockDev = MI_VIF_IMPL_LockDev;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_UnLockDev = MI_VIF_IMPL_UnLockDev;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_IMPL_SetOutputPortAttr = MI_VIF_IMPL_SetOutputPortAttr;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_SetClk = MI_VIF_DEBUG_SetClk;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetClk = MI_VIF_DEBUG_GetClk;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetClkRateByIdx = MI_VIF_DEBUG_GetClkRateByIdx;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetClkDfs = MI_VIF_DEBUG_GetClkDfs;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetInts = MI_VIF_DEBUG_GetInts;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetInfo = MI_VIF_DEBUG_GetInfo;
    gp_stVifModDbgParams->pstVifProcfsOps->OnVIF_DEBUG_GetWdmaInt = MI_VIF_DEBUG_GetWdmaInt;
    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_VIF, gp_stVifModDbgParams);
}

MI_S32 _MI_VIF_IMPL_SkipFrame(MI_U32 u32GroupId, MI_U32 u32SkipCnt)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_U32 i;

    if (u32GroupId >= MI_VIF_GROUP_NUM_MAX)
    {
        return 1;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[u32GroupId];
    for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
    {
        pstDevRes = &pstGroupRes->stDevRes[i];
        if (pstDevRes->bEnable && u32SkipCnt && pstDevRes->u32EnqueCnt)
        {
            CamOsPrintf("[VIF] Group %d Dev %d skip %u frame", u32GroupId, i, u32SkipCnt);
            MI_VIF_DRVCFG_StreamOnOff(pstDevRes->u8DevId, FALSE, FALSE);
            pstDevRes->u32SkipCnt = pstDevRes->u32ChnNum * u32SkipCnt;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_StreamOnOff(MI_VIF_DEV DevId, MI_BOOL bOnOff)
{
    MI_U32 GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_U32 u32Status = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!bOnOff)
    {
        return MI_VIF_DRVCFG_StreamOnOff(DevId, bOnOff, TRUE);
    }

    if (pstDevRes->bNeedVifUnmask)
    {
        if (!pstDevRes->u32DequeCnt)
        {
            MI_U8 u8SnrPadId = 0;
            MI_U8 u8PlaneId = 0;

            g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(GroupId, DevId, &u8SnrPadId, &u8PlaneId);
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_EarlyInitStreamOn(u8SnrPadId);
            g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(1430, "Vif_FirstUnmask");
        }
        MI_VIF_DRVCFG_GetSensorStatus(DevId, &u32Status);
        s32Ret = MI_VIF_DRVCFG_StreamOnOff(DevId, bOnOff, u32Status != E_MI_SNR_PM_SUSPEND);
        DBG_KMSG(1436, "MI_VIF_DRVCFG_InputMask Chn%d bNeedVifUnmask 0!\n", pstDevRes->u32MainChnId);
        pstDevRes->bNeedVifUnmask = FALSE;
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_DeInitAllGroupDevPort(void)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_SYS_ChnPort_t stChnPort;
    MI_VIF_DEV DevId;
    MI_U32 i;
    MI_S32 j;

    for (i = 0; i < MI_VIF_GROUP_NUM_MAX; i++)
    {
        pstGroupRes = &gp_stVifModRes->stGroupRes[i];
        if (!pstGroupRes->bCreate)
        {
            continue;
        }
        for (j = MI_VIF_DEV_NUM_PER_GROUP - 1; j >= 0; j--)
        {
            DevId = i * MI_VIF_DEV_NUM_PER_GROUP + j;
            if (pstGroupRes->stDevRes[j].bEnable)
            {
                if (pstGroupRes->stDevRes[j].stPortRes[0].bEnable)
                {
                    stChnPort.eModId = E_MI_MODULE_ID_VIF;
                    stChnPort.u32DevId = DevId;
                    stChnPort.u32ChnId = 0;
                    stChnPort.u32PortId = 0;
                    g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stChnPort, NULL);
                    MI_VIF_IMPL_DisableOutputPort(DevId, 0);
                }
                MI_VIF_IMPL_DisableDev(DevId);
            }
        }
        MI_VIF_IMPL_DestroyDevGroup(i, FALSE);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_Insmod(void)
{
    MI_VIF_MODPARAM_InitExtraCtlParam();
    _MI_VIF_IMPL_ModDbgParams_Init(NULL);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_Init(void)
{
    MI_VIF_IMPL_ModRes_t *pstModRes;
    MI_S32 s32Ret = MI_SUCCESS;
    u32 u32ClkRate;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1516, ">>");
    if (!gp_stVifModRes)
    {
        gp_stVifModRes = CamOsMemAlloc(sizeof(*gp_stVifModRes));
        if (!gp_stVifModRes)
        {
            DBG_ERR(1523, "gp_stVifModRes alloc fail \n");
            return 0x86;
        }
    }
    pstModRes = gp_stVifModRes;
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(1530, "MI_VIF_IMPL_Init");
    if (pstModRes->u8InitCnt++)
    {
        DBG_WRN(1533, "MI_VIF already Inited, return ok !\n");
        return MI_SUCCESS;
    }
    _MI_VIF_IMPL_ModDbgParams_Init(gp_stVifModRes);
    CamOsMutexInit(&pstModRes->stMutex);
    pstModRes->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    pstModRes->u32ChipRevision = CamOsChipRevision();
    pstModRes->u32DevMultiMask = 0;
    CamOsAtomicSet(&pstModRes->u32RealtimeBindCnt, 0);
    CamOsPrintf("vif chipidx %d, version %d \n", pstModRes->eCurrChipIdx, pstModRes->u32ChipRevision);

    if (MI_VIF_MODPARAM_ModuleCtlInit())
    {
        DBG_ERR(1549, "VIF Module Control Attr init fail \n");
    }
    if (pstModRes->pstModuleCtlAttr->u32VifClkRate)
    {
        DRV_VIF_ClkGetPreRate(0, E_VIF_CLK_TYPE_ISP, &u32ClkRate);
        if (!u32ClkRate)
        {
            DRV_VIF_ClkSetPreRate(0, E_VIF_CLK_TYPE_ISP, pstModRes->pstModuleCtlAttr->u32VifClkRate);
            DRV_VIF_ClkSetRate(0, E_VIF_CLK_TYPE_ISP, pstModRes->pstModuleCtlAttr->u32VifClkRate);
        }
    }

    DBG_KMSG(1564, "DRV_VIF_Init\n");
    if (MI_VIF_DRVCFG_Init())
    {
        DBG_ERR(1567, "DRV_VIF_Init failed!\n");
        MI_SYS_Proc_BugOn(1568);
        s32Ret = E_MI_ERR_FAILED;
        goto exit;
    }
    if (_MI_VIF_IMPL_DrvResInit())
    {
        s32Ret = E_MI_ERR_FAILED;
        goto exit;
    }
    MI_VIF_WORK_ThreadWqInit(&g_stVifWorkPool, 95, "MiVifThreadWq");
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SkipFrameCbRegister(VifToSnrCb);
    g_pVifInternalMetaDataPtr = CamOsMemAlloc(sizeof(*g_pVifInternalMetaDataPtr));
    if (!g_pVifInternalMetaDataPtr)
    {
        DBG_WRN(1591, "alloc mem for inner meta data fail\n");
    }
    else
    {
        CamOsMutexInit(&g_pVifInternalMetaDataPtr->stMutex);
    }

exit:
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1595, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DeInit(void)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1604, ">>");
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SkipFrameCbUnRegister();
    if (!pstModRes->u8InitCnt)
    {
        DBG_WRN(1610, "already DeInit\n");
        return MI_SUCCESS;
    }
    pstModRes->u8InitCnt--;
    if (pstModRes->u8InitCnt)
    {
        DBG_WRN(1616, "have another bin connect MI_VIF not Deinit\n");
        return MI_SUCCESS;
    }
    DBG_INFO(1619, "MI_VIF_IMPL_DeInit !\n");
    _MI_VIF_IMPL_DeInitAllGroupDevPort();
    DBG_KMSG(1622, "DRV_VIF_Deinit");
    if (MI_VIF_DRVCFG_Deinit())
    {
        DBG_ERR(1625, "DRV_VIF_Deinit failed!\n");
        MI_SYS_Proc_BugOn(1626);
        return E_MI_ERR_FAILED;
    }
    CamOsMutexDestroy(&pstModRes->stMutex);
    MI_VIF_WORK_ThreadWqDeinit(&g_stVifWorkPool);
    MI_VIF_MODPARAM_ModuleCtlDeInit();
    CamOsMemRelease(gp_stVifModDbgParams->pstVifProcfsOps);
    CamOsMemRelease(gp_stVifModDbgParams);
    gp_stVifModDbgParams = NULL;
    CamOsMemRelease(gp_stVifModRes);
    gp_stVifModRes = NULL;
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1643, "<<");
    if (g_pVifInternalMetaDataPtr)
    {
        CamOsMutexDestroy(&g_pVifInternalMetaDataPtr->stMutex);
        CamOsMemRelease(g_pVifInternalMetaDataPtr);
        g_pVifInternalMetaDataPtr = NULL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_LockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    CamOsTimespec_t stTs;

    pstDevInfo->stDevMutexInfo[0].s8DownFunction = pstDevInfo->stDevMutexInfo[1].s8DownFunction;
    pstDevInfo->stDevMutexInfo[0].u32DownLine = pstDevInfo->stDevMutexInfo[1].u32DownLine;
    pstDevInfo->stDevMutexInfo[0].u64DownTime = pstDevInfo->stDevMutexInfo[1].u64DownTime;
    pstDevInfo->stDevMutexInfo[1].s8DownFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32DownLine = 1661;
    CamOsGetMonotonicTime(&stTs);
    pstDevInfo->stDevMutexInfo[1].u64DownTime = MI_VIF_TIME_US(stTs);
    CamOsRwsemDownWrite(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_UnLockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    CamOsTimespec_t stTs;

    pstDevInfo->stDevMutexInfo[0].s8UpFunction = pstDevInfo->stDevMutexInfo[1].s8UpFunction;
    pstDevInfo->stDevMutexInfo[0].u32UpLine = pstDevInfo->stDevMutexInfo[1].u32UpLine;
    pstDevInfo->stDevMutexInfo[0].u64UpTime = pstDevInfo->stDevMutexInfo[1].u64UpTime;
    pstDevInfo->stDevMutexInfo[1].s8UpFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32UpLine = 1674;
    CamOsGetMonotonicTime(&stTs);
    pstDevInfo->stDevMutexInfo[1].u64UpTime = MI_VIF_TIME_US(stTs);
    CamOsRwsemUpWrite(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_IMPL_ModuleCtlAttr_t *pstCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    mi_sys_ModuleDevInfo_t *pstModuleDevInfo;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_S32 s32Ret;
    MI_U32 i;

    if (!pstGroupAttr)
    {
        DBG_ERR(1689, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1691,
                     "groupid %d, intfmode %d workmode %d, hdrtype %d, FusionTpye %d clkedge %d, Mclk %d groupmask %d ", GroupId,
                     pstGroupAttr->eIntfMode, pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eHDRFusionTpye,
                     pstGroupAttr->eClkEdge, pstGroupAttr->eMclk, pstGroupAttr->u32GroupStitchMask);

    s32Ret = MI_VIF_CHECK_GroupAttr(pstGroupAttr, GroupId);
    if (s32Ret)
    {
        DBG_ERR(1700, "groupid %d, check groupattr fail", GroupId);
        goto exit;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    pstGroupRes->stGroupAttr.u32GroupStitchMask = pstGroupAttr->u32GroupStitchMask;
    if (GroupId < MI_VIF_GROUP_NUM_MAX && pstGroupRes->bCreate == TRUE)
    {
        DBG_WRN(1709, "group %d, have create \n", GroupId);
        goto exit;
    }

    _MI_VIF_IMPL_GroupParamInit(GroupId);
    _MI_VIF_IMPL_DevParamInit(pstGroupAttr, GroupId);
    _MI_VIF_IMPL_PortParamInit(GroupId);
    for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
    {
        pstDevRes = &pstGroupRes->stDevRes[i];
        pstModuleDevInfo = CamOsMemAlloc(sizeof(*pstModuleDevInfo));
        if (!pstModuleDevInfo)
        {
            DBG_ERR(1727, "Group %d, dev %d alloc sys moduleinfo fail \n", GroupId, i);
            continue;
        }
        CamOsMemset(pstModuleDevInfo, 0, sizeof(*pstModuleDevInfo));
        pstModuleDevInfo->eModuleId = E_MI_MODULE_ID_VIF;
        pstModuleDevInfo->u8DevId = GroupId * MI_VIF_DEV_NUM_PER_GROUP + i;
        pstModuleDevInfo->u8DevInputPortNum = 0;
        pstModuleDevInfo->u8DevOutputPortNum = 1;
        pstModuleDevInfo->u16DevChnNum = 1;
        pstModuleDevInfo->u8DevPassNum = 1;
        pstModuleDevInfo->astDevPassOps[0].OnGetInputPortBindCapability = NULL;
        pstModuleDevInfo->astDevPassOps[0].OnGetOutputPortBindCapability = MI_VIF_PASS_OnGetOutputPortBindCapability;
        pstModuleDevInfo->astDevPassOps[0].OnBindInputPort = MI_VIF_PASS_OnBindInputPort;
        pstModuleDevInfo->astDevPassOps[0].OnUnBindInputPortPost = MI_VIF_PASS_OnUnBindInputPort;
        pstModuleDevInfo->astDevPassOps[0].OnBindOutputPort = MI_VIF_PASS_OnBindOutputPort;
        pstModuleDevInfo->astDevPassOps[0].OnUnBindOutputPortPost = MI_VIF_PASS_OnUnBindOutputPort;
        pstModuleDevInfo->astDevPassOps[0].OnPollingAsyncOutputTaskConfig = MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev;
        pstModuleDevInfo->astDevPassOps[0].OnPrepareAsyncOutputTaskMetaInfo = MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo;
        pstModuleDevInfo->astDevPassOps[0].EnqueueAsyncOutputTask = MI_VIF_PASS_EnqueueOutputTaskDev;
        pstModuleDevInfo->astDevPassOps[0].BarrierAsyncOutputTask = MI_VIF_PASS_BarrierOutputTaskDev;
        pstModuleDevInfo->astDevPassOps[0].CheckOutputTaskStatus = MI_VIF_PASS_CheckOutputTaskStatusDev;
        pstModuleDevInfo->astDevPassOps[0].DequeueOutputTask = MI_VIF_PASS_DequeueOutputTaskDev;
        pstModuleDevInfo->astDevPassOps[0].OnPmSuspendNotify = MI_VIF_PASS_OnPmSuspendNotify;
        pstModuleDevInfo->astDevPassOps[0].OnSuspend = MI_VIF_PASS_OnSuspend;
        pstModuleDevInfo->astDevPassOps[0].OnPmResumeNotify = MI_VIF_PASS_OnPmResumeNotify;
        pstModuleDevInfo->astDevPassOps[0].OnResume = MI_VIF_PASS_OnResume;
        pstModuleDevInfo->u8ThreadPriority = pstCtlAttr->u32threadPriority;
        pstModuleDevInfo->u16CpuMaskAffinity = pstCtlAttr->u32CpuMaskAffinity;
        DBG_KMSG(1758, "dev:%u, res:%d, ThreadPriority:%u, CpuMaskAffinity:%u\n", pstModuleDevInfo->u8DevId,
                 pstDevRes->u8DevId, pstModuleDevInfo->u8ThreadPriority, pstModuleDevInfo->u16CpuMaskAffinity);

        pstDevRes->hMiDev = g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModuleDevInfo, pstDevRes, gp_stVifModDbgParams,
                                                                      MI_DEVICE_GetSelfDir_vif());
        if (!pstDevRes->hMiDev)
        {
            DBG_ERR(1766, "register dev%d Fail\n", i);
        }
        else if (!pstCtlAttr->bSupportIrq)
        {
            pstDevRes->bUseTimer = TRUE;
        }
        CamOsMemRelease(pstModuleDevInfo);
    }

    s32Ret = _MI_VIF_IMPL_GroupCfg(GroupId, pstGroupAttr);
    if (s32Ret)
    {
        goto exit;
    }
    s32Ret = MI_VIF_DRVCFG_GroupEnable(GroupId);
    if (s32Ret)
    {
        goto exit;
    }
    pstGroupRes->u32GroupMapCnt = pstGroupRes->u32InputNum;
    pstGroupRes->bCreate = TRUE;
    pstGroupRes->bEnable = TRUE;
    pstGroupRes->u8GroupId = GroupId;
    CamOsMemcpy(&pstGroupRes->stGroupAttr, pstGroupAttr, sizeof(pstGroupRes->stGroupAttr));

exit:
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1803, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_S32 s32Ret;

    if (!pstGroupAttr)
    {
        DBG_ERR(1812, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1814,
                     "groupid %d, intfmode %d workmode %d, hdrtype %d, clkedge %d, Mclk %d groupmask %d ", GroupId,
                     pstGroupAttr->eIntfMode, pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eClkEdge,
                     pstGroupAttr->eMclk, pstGroupAttr->u32GroupStitchMask);

    s32Ret = MI_VIF_CHECK_GroupAttr(pstGroupAttr, GroupId);
    if (s32Ret)
    {
        DBG_ERR(1823, "groupid %d, check groupattr fail", GroupId);
        goto exit;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    if (pstGroupAttr->eClkEdge != pstGroupRes->stGroupAttr.eClkEdge
        || pstGroupAttr->eHDRType != pstGroupRes->stGroupAttr.eHDRType
        || pstGroupAttr->eMclk != pstGroupRes->stGroupAttr.eMclk
        || pstGroupAttr->eScanMode != pstGroupRes->stGroupAttr.eScanMode
        || pstGroupAttr->eWorkMode != pstGroupRes->stGroupAttr.eWorkMode)
    {
        if (pstGroupRes->bEnable == TRUE && pstGroupRes->bCreate == TRUE)
        {
            s32Ret = MI_VIF_DRVCFG_GroupDisable(GroupId);
            if (s32Ret)
            {
                goto exit;
            }
            s32Ret = _MI_VIF_IMPL_GroupCfg(GroupId, pstGroupAttr);
            if (s32Ret)
            {
                goto exit;
            }
            s32Ret = MI_VIF_DRVCFG_GroupEnable(GroupId);
            if (s32Ret)
            {
                goto exit;
            }
            CamOsMemcpy(&pstGroupRes->stGroupAttr, pstGroupAttr, sizeof(pstGroupRes->stGroupAttr));
        }
    }

exit:
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1860, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DestroyDevGroup(MI_VIF_GROUP GroupId, MI_BOOL bForce)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_SYS_ChnPort_t stChnPort;
    MI_VIF_DEV DevId;
    MI_S32 s32Ret;
    MI_U32 i;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1874, "group id %d \n", GroupId);
    pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    if (bForce == TRUE)
    {
        for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
        {
            DevId = GroupId * MI_VIF_DEV_NUM_PER_GROUP + i;
            if (pstGroupRes->stDevRes[i].bEnable == TRUE)
            {
                if (pstGroupRes->stDevRes[i].stPortRes[0].bEnable)
                {
                    stChnPort.eModId = E_MI_MODULE_ID_VIF;
                    stChnPort.u32DevId = DevId;
                    stChnPort.u32ChnId = 0;
                    stChnPort.u32PortId = 0;
                    g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stChnPort, NULL);
                    MI_VIF_IMPL_DisableOutputPort(DevId, 0);
                }
                MI_VIF_IMPL_DisableDev(DevId);
            }
        }
    }

    s32Ret = MI_VIF_CHECK_DestroyDevGroup(GroupId);
    if (s32Ret)
    {
        DBG_ERR(1913, "groupid %d, check DestroyDevGroup fail", GroupId);
        goto exit;
    }
    if (!pstGroupRes->bCreate)
    {
        DBG_WRN(1919, "group %d, NOT create \n", GroupId);
        return MI_SUCCESS;
    }

    s32Ret = MI_VIF_DRVCFG_GroupDisable(GroupId);
    if (s32Ret)
    {
        goto exit;
    }

    if (pstGroupRes->bEnable == TRUE)
    {
        for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
        {
            pstDevRes = &pstGroupRes->stDevRes[i];
            _MI_VIF_IMPL_OutputNodeFree(&pstDevRes->stPortRes[0]);
            CamOsSpinDeinit(&pstDevRes->stPortRes[0].stBufferSpinlock);
            CamOsSpinDeinit(&pstDevRes->stSpinlock);
            _MI_VIF_IMPL_ChnNodeFree(pstDevRes);
        }
        _MI_VIF_IMPL_InputNodeFree(pstGroupRes);
    }

    for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
    {
        pstDevRes = &pstGroupRes->stDevRes[i];
        if (!pstDevRes->hMiDev)
        {
            DBG_ERR(1960, "NULL pointer!!!\n");
            return MI_ERR_VIF_INVALID_NULL_PTR;
        }
        s32Ret = g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
        if (s32Ret)
        {
            DBG_ERR(1965, "mi_sys_UnRegisterDev dev%d ret%X\n", i, s32Ret);
        }
        CamOsRwsemDeinit(&pstDevRes->stDevMutex);
        CamOsMemset(pstDevRes, 0, sizeof(*pstDevRes));
        pstDevRes->hMiDev = NULL;
    }

    pstGroupRes->u8GroupId = 0xff;
    pstGroupRes->bCreate = FALSE;
    pstGroupRes->bEnable = FALSE;
    pstGroupRes->eBindSnrPadId = E_MI_VIF_SNRPAD_ID_NA;
    CamOsMemset(&pstGroupRes->stGroupAttr, 0, sizeof(pstGroupRes->stGroupAttr));
    pstGroupRes->u32GroupMapCnt = 0;

exit:
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1984, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 1994, "groupId %d \n", GroupId);
    if (!pstGroupAttr)
    {
        DBG_ERR(1996, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (GroupId >= MI_VIF_GROUP_NUM_MAX || gp_stVifModRes->stGroupRes[GroupId].bCreate != TRUE)
    {
        DBG_ERR(1999, "group %d, no support \n", GroupId);
        return MI_ERR_VIF_INVALID_PARA;
    }
    CamOsMemcpy(pstGroupAttr, &gp_stVifModRes->stGroupRes[GroupId].stGroupAttr, sizeof(*pstGroupAttr));
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2008, "groupid %d, intfmode %d workmode %d, hdrtype %d, clkedge %d, Mclk %d ",
                     GroupId, pstGroupAttr->eIntfMode, pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType,
                     pstGroupAttr->eClkEdge, pstGroupAttr->eMclk);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_DevAttr_t stDevAttr;
    MI_S32 s32Ret;

    CamOsMemset(&stDevAttr, 0, sizeof(stDevAttr));
    if (!pstDevAttr)
    {
        DBG_ERR(2023, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2024, "dev %d, inputpixel %d, inputrect(%d,%d,%d,%d), H2T1P %d, eField %d\n", DevId,
                     pstDevAttr->eInputPixel, pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y,
                     pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height, pstDevAttr->bEnH2T1PMode,
                     pstDevAttr->eField);
    CamOsMemcpy(&stDevAttr, pstDevAttr, sizeof(stDevAttr));
    stDevAttr.stInputRect.u16Height = pstDevAttr->stInputRect.u16Height;
    s32Ret = MI_VIF_CHECK_DevAttr(DevId, &stDevAttr);
    if (s32Ret)
    {
        DBG_ERR(2035, "dev %d check devattr fail\n", DevId);
        return s32Ret;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstDevRes->bEnable == TRUE)
    {
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTDISABLE;
        DBG_ERR(2045, "Device is enable status, cannot change DevAttr, need MI_VIF_DisableDevfirst \n");
        goto exit;
    }
    if (_MI_VIF_IMPL_DevCfg(DevId, &stDevAttr))
    {
        s32Ret = E_MI_ERR_FAILED;
        goto exit;
    }
    CamOsMemcpy(&pstDevRes->stDevAttr, &stDevAttr, sizeof(stDevAttr));

exit:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2070, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2078, "dev %d\n", DevId);
    if (!pstDevAttr)
    {
        DBG_ERR(2080, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(2084, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_LockDev(pstDevRes);
    CamOsMemcpy(pstDevAttr, &pstDevRes->stDevAttr, sizeof(*pstDevAttr));
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2093,
                     "dev %d, inputpixel %d, inputrect(%d,%d,%d,%d), fieldtype %d, H2T1Pmode %d\n", DevId,
                     pstDevAttr->eInputPixel, pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y,
                     pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height, pstDevAttr->eField,
                     pstDevAttr->bEnH2T1PMode);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV DevId)
{
    MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstCtlAttr = pstModRes->pstModuleCtlAttr;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_S32 s32Ret;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2111, "dev %d\n", DevId);
    s32Ret = MI_VIF_CHECK_EnableDev(DevId);
    if (s32Ret)
    {
        DBG_ERR(2116, "DevId %d, check EnableDev fail \n", DevId);
        return s32Ret;
    }

    pstDevRes = &pstModRes->stGroupRes[MI_VIF_GROUP_OF(DevId)].stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (MI_VIF_DRVCFG_DevEnable(DevId))
    {
        s32Ret = E_MI_ERR_FAILED;
        goto exit;
    }
    if (!pstDevRes->bEnable)
    {
        CamOsMemCacheCreate(&pstDevRes->stDevCachePool, "mi_vif_internal_cachep", sizeof(MI_VIF_IMPL_BufferInfo_t), TRUE);
        pstDevRes->u8DevId = DevId;
        pstDevRes->bEnable = TRUE;
    }
    if (pstCtlAttr->bUseHWTimer
        && g_mi_sys_internal_apis.mi_sys_RegisterHwTimer(pstDevRes->hMiDev, MI_VIF_IMPL_HwTimerHandler, pstDevRes, 5, &pstDevRes->pstHwTimer))
    {
        DBG_ERR(2141, "register dev%d hwtimer Fail\n", pstDevRes->u8DevId);
        s32Ret = E_MI_ERR_FAILED;
        goto exit;
    }
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(2147, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_BUG_ON(2148, g_mi_sys_internal_apis.mi_sys_EnableChannel(pstDevRes->hMiDev, 0));

exit:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2153, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV DevId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_BOOL bHavePortEnable = FALSE;
    MI_S32 s32Ret;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2164, "dev %d\n", DevId);
    s32Ret = MI_VIF_CHECK_DisableDev(DevId, &bHavePortEnable);
    if (s32Ret)
    {
        if (s32Ret == 4)
        {
            return MI_SUCCESS;
        }
        DBG_ERR(2175, "DevId %d check DisableDev fail", DevId);
        return s32Ret;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    if (bHavePortEnable == TRUE)
    {
        pstDevRes->u32SkipCnt = 0;
        _MI_VIF_IMPL_DisableAllOutputPort(DevId);
    }
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (MI_VIF_DRVCFG_DevDisable(DevId))
    {
        s32Ret = MI_ERR_VIF_BUSY;
        goto exit;
    }
    if (pstDevRes->bEnable == TRUE)
    {
        CamOsMemCacheDestroy(&pstDevRes->stDevCachePool);
        pstDevRes->bEnable = FALSE;
    }
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(2202, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_BUG_ON(2203, g_mi_sys_internal_apis.mi_sys_DisableChannel(pstDevRes->hMiDev, 0));
    if (pstDevRes->pstHwTimer)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_UnRegisterHwTimer(pstDevRes->hMiDev, pstDevRes->pstHwTimer);
        if (s32Ret)
        {
            DBG_ERR(2210, "Dev:%d unRegister timer err\n", DevId);
        }
        pstDevRes->pstHwTimer = NULL;
    }

exit:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2218, "DevId: %d isEnable: %d\n", DevId, pstDevRes->bEnable);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_SYS_DataPrecision_e eDataPrec = E_MI_SYS_DATA_PRECISION_MAX;
    MI_VIF_OutputPortAttr_t stPortAttr;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_S32 s32Ret;

    CamOsMemset(&stPortAttr, 0, sizeof(stPortAttr));
    if (!pstAttr)
    {
        DBG_ERR(2233, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2235,
                     "Dev:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),pixel %d,framerate %d, compress:%d\n", DevId, PortId,
                     pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width,
                     pstAttr->stCapRect.u16Height, pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height,
                     pstAttr->ePixFormat, pstAttr->eFrameRate, pstAttr->eCompressMode);
    CamOsMemcpy(&stPortAttr, pstAttr, sizeof(stPortAttr));
    stPortAttr.stCapRect.u16Height = pstAttr->stCapRect.u16Height;
    stPortAttr.stDestSize.u16Height = pstAttr->stDestSize.u16Height;
    s32Ret = MI_VIF_CHECK_PortAttr(DevId, PortId, &stPortAttr);
    if (s32Ret)
    {
        DBG_ERR(2249, "devid %d port %d check portattr fail", DevId, PortId);
        return s32Ret;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    pstPortRes = &pstDevRes->stPortRes[PortId];
    pstPortRes->eUserPixel = pstAttr->ePixFormat;
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (!pstDevRes->bEnable)
    {
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
        DBG_ERR(2262, "dev %d not enabled!\n", DevId);
        goto exit;
    }
    if (pstPortRes->bEnable == TRUE)
    {
        s32Ret = MI_ERR_VIF_FAILED_PORTNOTDISABLE;
        DBG_ERR(2269, "Port is enable status, cannot change PortAttr, need MI_VIF_DisableOutputPort first \n");
        goto exit;
    }
    if (MI_VIF_TRANS_PixelFormatToDataPrec(stPortAttr.ePixFormat, &eDataPrec))
    {
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        DBG_ERR(2278, "output pixel %d convert to mhal pixel failed!!\n", stPortAttr.ePixFormat);
        goto exit;
    }
    CamOsMemcpy(&pstPortRes->stOrgOutputPortAttr, &stPortAttr, sizeof(stPortAttr));
    pstPortRes->u8PortId = PortId;
    pstPortRes->eMIPixFormat = stPortAttr.ePixFormat;
    pstPortRes->eMIDataPrec = eDataPrec;

exit:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2291, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2302, "Dev:%d,Port:%d\n", DevId, PortId);
    if (!pstAttr)
    {
        DBG_ERR(2304, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, PortId))
    {
        DBG_ERR(2307, "DevId %d, PortId %d no support \n", DevId, PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_LockDev(pstDevRes);
    CamOsMemcpy(pstAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(*pstAttr));
    pstAttr->ePixFormat = pstPortRes->eUserPixel;
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2319,
                     "Dev:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),pixel %d,framerate %d, compress %d\n", DevId, PortId,
                     pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width,
                     pstAttr->stCapRect.u16Height, pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height,
                     pstAttr->ePixFormat, pstAttr->eFrameRate, pstAttr->eCompressMode);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_DrvChnRes_t *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[DevId];
    MI_VIF_IMPL_ModuleCtlAttr_t *pstCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConfig;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_S32 s32Ret;

    CamOsMemset(&stBufExtraConfig, 0, sizeof(stBufExtraConfig));
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2339, "Dev:%d,Port:%d\n", DevId, PortId);
    s32Ret = MI_VIF_CHECK_EnableOutputPort(DevId, PortId);
    if (s32Ret)
    {
        DBG_ERR(2344, "DevId %d, PortId %d check EnableOutputPort fail \n", DevId, PortId);
        return s32Ret;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstPortRes->bEnable == TRUE)
    {
        DBG_WRN(2355, "Dev %d, port %d have enable \n", DevId, PortId);
        goto exit;
    }
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(2360, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_BUG_ON(2361, g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstDevRes->hMiDev, 0, 0, PortId));
    stBufExtraConfig.u16BufHAlignment = 16;
    stBufExtraConfig.u16BufVAlignment = 2;
    stBufExtraConfig.u16BufChromaAlignment = 1;
    stBufExtraConfig.bClearPadding = FALSE;
    g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, 0, 0, PortId, &stBufExtraConfig);
    CAM_OS_INIT_LIST_HEAD(&pstPortRes->stBufferListHead);
    CamOsAtomicSet(&pstPortRes->stAtomTask, 0);
    pstPortRes->bEnable = TRUE;
    if (pstCtlAttr->bUseHWTimer == TRUE || pstCtlAttr->bAllocBufferReferIsr)
    {
        pstPortRes->bAllocBufferReferIsr = TRUE;
    }
    pstDrvChnRes->u32NeedNewTaskNum++;
    _MI_VIF_IMPL_WakeUpSys(DevId, pstDevRes);

exit:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2383, "<<");

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_DisableAllOutputPort(MI_VIF_DEV DevId)
{
    MI_U32 GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_BOOL bAllPortDisable = TRUE;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2397, "Dev%d, disable all port \n", DevId);
    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(2401, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];
    MI_VIF_CHECK_AllPortbEn(DevId, FALSE, &bAllPortDisable);
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable || bAllPortDisable == TRUE)
    {
        DBG_WRN(2412, "Group %d isEnable %d ,devIdPerGroup %d isEnable %d, isAllPortDisable %d\n", GroupId,
                pstGroupRes->bEnable, DevId, pstDevRes->bEnable, bAllPortDisable);
        return MI_SUCCESS;
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (MI_VIF_IMPL_StreamOnOff(pstDevRes->u8DevId, FALSE))
    {
        DBG_WRN(2423, "VIF Dev %d, mask fail \n", pstDevRes->u8DevId);
    }
    if (pstDevRes->stPortRes[0].bEnable)
    {
        pstDevRes->stPortRes[0].bEnable = FALSE;
        if (MI_VIF_DRVCFG_PortDisable(DevId, 0))
        {
            DBG_ERR(2439, "portId%u DRV_VIF_PortSetConfig failed!\n", 0);
            MI_SYS_Proc_BugOn(2440);
            s32Ret = E_MI_ERR_FAILED;
        }
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    _MI_VIF_IMPL_WaitPortAllFrameDone(DevId, 0);
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(2453, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_BUG_ON(2454, g_mi_sys_internal_apis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, 0, 0, 0, 1000));
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2457, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_DrvChnRes_t *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[DevId];
    MI_U32 GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_BOOL bAllPortDisable = FALSE;
    CamOsTimespec_t stTs;
    MI_U64 u64Start;
    MI_U64 u64Mask = 0;
    MI_U64 u64Done;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2472, "Dev%d, port %d \n", DevId, PortId);
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, PortId))
    {
        DBG_ERR(2476, "DevId %d, PortId %d no support \n", DevId, PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];
    pstPortRes = &pstDevRes->stPortRes[PortId];
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable || !pstPortRes->bEnable)
    {
        DBG_WRN(2486, "Group %d isEnable %d ,devIdPerGroup %d isEnable %d,PortId %d isEnable=%d\n", GroupId,
                pstGroupRes->bEnable, DevId, pstDevRes->bEnable, PortId, pstPortRes->bEnable);
        return MI_SUCCESS;
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    CamOsGetMonotonicTime(&stTs);
    u64Start = MI_VIF_TIME_US(stTs);
    pstDevRes->u32SkipCnt = 0;
    if (!MI_VIF_DRVCFG_PortDisable(DevId, PortId))
    {
        pstDrvChnRes->u32NeedDeqTaskNum = pstDrvChnRes->u32FramestartNum;
        pstDrvChnRes->u32NeedNewTaskNum = pstDrvChnRes->u32FramestartNum;
        CamOsGetMonotonicTime(&stTs);
        u64Mask = MI_VIF_TIME_US(stTs);
        pstPortRes->bEnable = FALSE;
        MI_VIF_CHECK_AllPortbEn(pstDevRes->u8DevId, FALSE, &bAllPortDisable);
        if (bAllPortDisable == TRUE)
        {
            DBG_KMSG(2513, "MI_VIF_IMPL_DisableOutputPort Chn%d bNeedVifUnmask 0!\n", pstDevRes->u32MainChnId);
            pstDevRes->bNeedVifUnmask = FALSE;
        }
        else
        {
            DBG_KMSG(2518, "MI_VIF_IMPL_DisableOutputPort Chn%d bNeedVifUnmask 1!\n", pstDevRes->u32MainChnId);
            pstDevRes->bNeedVifUnmask = TRUE;
        }
        pstPortRes->u8LastPhylayoutType = 0xff;
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    _MI_VIF_IMPL_WaitPortAllFrameDone(DevId, PortId);
    CamOsGetMonotonicTime(&stTs);
    u64Done = MI_VIF_TIME_US(stTs);
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(2529, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    MI_BUG_ON(2530, g_mi_sys_internal_apis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, 0, 0, PortId, 1000));
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2532, "maskvif time %llu, waitdone %llu \n", u64Mask - u64Start, u64Done - u64Mask);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_Query(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_DevPortStat_t *pstStat)
{
    MI_VIF_IMPL_OutputNode_t *pstNode;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    DRV_VIF_OutputStat_t stOutputStat;
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsMemset(&stOutputStat, 0, sizeof(stOutputStat));
    if (!pstStat)
    {
        DBG_ERR(2547, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, PortId))
    {
        DBG_ERR(2550, "DevId %d, PortId %d no support \n", DevId, PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    pstDevRes = MI_VIF_DEV_RES(DevId);
    pstPortRes = &pstDevRes->stPortRes[PortId];
    if (!pstDevRes->bEnable || !pstPortRes->bEnable)
    {
        DBG_ERR(2560, "Dev %d, port %d not enable \n", DevId, PortId);
        return MI_SUCCESS;
    }
    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];

    MI_VIF_IMPL_LockDev(pstDevRes);
    pstStat->bEnable = pstPortRes->bEnable;
    pstStat->u32FrameRate = pstPortRes->stPortDbgInfo.u16PortFps;
    pstStat->u32IntCnt = pstDrvChnRes->u32FramestartNum;
    pstNode = CAM_OS_LIST_FIRST_ENTRY(&pstPortRes->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
    if (pstNode->stDrvOutputRes->u32OutputId < MI_VIF_OUTPUT_NUM_MAX)
    {
        s32Ret = MI_VIF_DRVCFG_PortStatQuery(pstNode->stDrvOutputRes->u32OutputId, PortId, &stOutputStat);
        if (s32Ret)
        {
            pstStat->u32LostInt = 0;
            pstStat->u32VbFail = 0;
            pstStat->u32PicWidth = 0;
            pstStat->u32PicHeight = 0;
            DBG_ERR(2593, " Port %d Output%d get vbfail lostin cnt err \n", pstNode->stDrvOutputRes->u32OutputId, PortId);
        }
        else
        {
            pstStat->u32VbFail = stOutputStat.u32VbFail;
            pstStat->u32LostInt = stOutputStat.nDropFrameCnt;
            pstStat->u32PicHeight = stOutputStat.nReceiveHeight;
            pstStat->u32PicWidth = stOutputStat.nReceiveWidth;
        }
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevStatus(MI_VIF_DEV DevId, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_U32 GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;

    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2613, "Devid %d\n", DevId);
    if (!pstVifDevStatus)
    {
        DBG_ERR(2615, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (MI_VIF_CHECK_DevIdVaild(DevId))
    {
        DBG_ERR(2619, "dev %d check DevId valid fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    CamOsMemset(pstVifDevStatus, 0, sizeof(*pstVifDevStatus));
    pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(GroupId, DevId, (u8 *)&pstVifDevStatus->eSensorPadID,
                                                         (u8 *)&pstVifDevStatus->u32PlaneID);
    pstVifDevStatus->GroupId = GroupId;
    pstVifDevStatus->bGroupCreated = pstGroupRes->bCreate;
    if (pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)].bEnable)
    {
        pstVifDevStatus->bDevEn = TRUE;
    }
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2637, "Devid %d, sensorPadId %d, planeid %d\n", DevId,
                     pstVifDevStatus->eSensorPadID, pstVifDevStatus->u32PlaneID);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CallBackTaskRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_InternalCallBackParam_t *pstCallBackParam)
{
    MI_VIF_IMPL_InternalCallBackParam_t *pstNode;
    struct CamOsListHead_t *pstListHead = NULL;
    CamOsSpinlock_t *pstSpinLock = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstCallBackParam)
    {
        DBG_ERR(2648, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (MI_VIF_CHECK_DevIdVaild(DevId))
    {
        DBG_ERR(2651, "dev %d invalid\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2655, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n",
                     pstCallBackParam->stCallBackParam.eCallBackMode, pstCallBackParam->stCallBackParam.eIrqType,
                     pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);

    pstNode = CamOsMemAlloc(sizeof(*pstNode));
    if (!pstNode)
    {
        DBG_ERR(2664, "Dev %d pCallBackListNode malloc fail ", DevId);
        s32Ret = MI_ERR_VIF_NOMEM;
        goto exit;
    }
    CamOsMemset(pstNode, 0, sizeof(*pstNode));
    CamOsMemcpy(pstNode, pstCallBackParam, sizeof(*pstNode));

    switch (pstNode->stCallBackParam.eCallBackMode)
    {
        case E_MI_VIF_CALLBACK_ISR:
            switch (pstNode->stCallBackParam.eIrqType)
            {
                case E_MI_VIF_IRQ_FRAMESTART:
                    pstListHead = &g_stCallBackList[DevId][E_MI_VIF_IRQ_FRAMESTART].stCBListHead;
                    pstSpinLock = &g_stCallBackList[DevId][E_MI_VIF_IRQ_FRAMESTART].stCBSpinLock;
                    break;
                case E_MI_VIF_IRQ_FRAMEEND:
                    pstListHead = &g_stCallBackList[DevId][E_MI_VIF_IRQ_FRAMEEND].stCBListHead;
                    pstSpinLock = &g_stCallBackList[DevId][E_MI_VIF_IRQ_FRAMEEND].stCBSpinLock;
                    break;
                case E_MI_VIF_IRQ_LINEHIT:
                    pstListHead = &g_stCallBackList[DevId][E_MI_VIF_IRQ_LINEHIT].stCBListHead;
                    pstSpinLock = &g_stCallBackList[DevId][E_MI_VIF_IRQ_LINEHIT].stCBSpinLock;
                    break;
                default:
                    DBG_ERR(2691, "isrtype %d no support \n", pstNode->stCallBackParam.eIrqType);
                    CamOsMemRelease(pstNode);
                    s32Ret = MI_ERR_VIF_INVALID_PARA;
                    goto exit;
            }
            if (!pstListHead->pNext || !pstListHead->pPrev)
            {
                CAM_OS_INIT_LIST_HEAD(pstListHead);
            }
            if (CAM_OS_LIST_EMPTY(pstListHead))
            {
                CamOsSpinInit(pstSpinLock);
            }
            CamOsSpinLockIrqSave(pstSpinLock);
            CAM_OS_LIST_ADD_TAIL(&pstNode->stCallBackList, pstListHead);
            CamOsSpinUnlockIrqRestore(pstSpinLock);
            break;
        default:
            DBG_ERR(2712, "CallBackmode %d no support \n", pstNode->stCallBackParam.eCallBackMode);
            CamOsMemRelease(pstNode);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
            goto exit;
    }

exit:
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2719, "<<");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_CallBackTaskUnRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_InternalCallBackParam_t *pCallBackParam)
{
    MI_VIF_IMPL_InternalCallBackParam_t *pstNode;
    struct CamOsListHead_t *pstListHead = NULL;
    CamOsSpinlock_t *pstSpinLock = NULL;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pCallBackParam)
    {
        DBG_ERR(2731, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (MI_VIF_CHECK_DevIdVaild(DevId))
    {
        DBG_ERR(2734, "dev %d invalid\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2738, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n",
                     pCallBackParam->stCallBackParam.eCallBackMode, pCallBackParam->stCallBackParam.eIrqType,
                     pCallBackParam->stCallBackParam.pfnCallBackFunc, pCallBackParam->stCallBackParam.u64Data);

    switch (pCallBackParam->stCallBackParam.eCallBackMode)
    {
        case E_MI_VIF_CALLBACK_ISR:
            switch (pCallBackParam->stCallBackParam.eIrqType)
            {
                case E_MI_VIF_IRQ_FRAMESTART:
                    pstListHead = &g_stCallBackList[DevId][E_MI_VIF_IRQ_FRAMESTART].stCBListHead;
                    pstSpinLock = &g_stCallBackList[DevId][E_MI_VIF_IRQ_FRAMESTART].stCBSpinLock;
                    break;
                case E_MI_VIF_IRQ_FRAMEEND:
                    pstListHead = &g_stCallBackList[DevId][E_MI_VIF_IRQ_FRAMEEND].stCBListHead;
                    pstSpinLock = &g_stCallBackList[DevId][E_MI_VIF_IRQ_FRAMEEND].stCBSpinLock;
                    break;
                case E_MI_VIF_IRQ_LINEHIT:
                    pstListHead = &g_stCallBackList[DevId][E_MI_VIF_IRQ_LINEHIT].stCBListHead;
                    pstSpinLock = &g_stCallBackList[DevId][E_MI_VIF_IRQ_LINEHIT].stCBSpinLock;
                    break;
                default:
                    DBG_ERR(2761, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
                    s32Ret = MI_ERR_VIF_INVALID_PARA;
                    goto exit;
            }
            break;
        default:
            DBG_ERR(2768, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
            goto exit;
    }

    if (!pstListHead->pNext || !pstListHead->pPrev)
    {
        DBG_ERR(2775, "dev %d, not register isr cannot unregister \n", DevId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        goto exit;
    }
    if (!CAM_OS_LIST_EMPTY(pstListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, pstListHead)
        {
            pstNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_InternalCallBackParam_t, stCallBackList);
            if (pstNode)
            {
                DBG_ENTER(2789, "List CallBack func %px, Set func %px \n", pstNode->stCallBackParam.pfnCallBackFunc,
                          pstNode->stCallBackParam.pfnCallBackFunc);
                if (pstNode->stCallBackParam.pfnCallBackFunc == pCallBackParam->stCallBackParam.pfnCallBackFunc)
                {
                    CamOsSpinLockIrqSave(pstSpinLock);
                    CAM_OS_LIST_DEL(pos);
                    CamOsSpinUnlockIrqRestore(pstSpinLock);
                    CamOsMemRelease(pstNode);
                }
            }
        }
    }
    if (CAM_OS_LIST_EMPTY(pstListHead))
    {
        CamOsSpinDeinit(pstSpinLock);
    }

exit:
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2810, "<<");

    return s32Ret;
}

MI_S32 _MI_VIF_IMPL_SetSleepMode(MI_VIF_DEV DevId, MI_U32 u32DataSize, void *pCustData)
{
    MI_VIF_SleepModeParams_t *pstParams = (MI_VIF_SleepModeParams_t *)pCustData;
    MI_VIF_DrvChnRes_t *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[DevId];
    MI_U32 GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    DRV_VIF_SensorResumeParm_t stParam;
    MI_U32 u32Status = 2;
    MI_U8 u8SnrPad = 0;
    MI_U8 u8PlaneId = 0;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(2827, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    if (u32DataSize < sizeof(MI_VIF_SleepModeParams_t))
    {
        DBG_ERR(2833, "cust input data size is small than sleepmode prams\n");
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_LockDev(pstDevRes);
    CamOsMemcpy(&pstDevRes->stSleepModeParamsBackup, pstParams, sizeof(MI_VIF_SleepModeParams_t));
    if (pstDevRes->stSleepModeParams.bSleepEnable != pstParams->bSleepEnable)
    {
        CamOsMemcpy(&pstDevRes->stSleepModeParams, pstParams, sizeof(MI_VIF_SleepModeParams_t));
        CamOsMemset(&pstDevRes->stFrameEndInfo, 0, sizeof(pstDevRes->stFrameEndInfo));
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    if (!pstParams->bSleepEnable)
    {
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(GroupId, DevId, &u8SnrPad, &u8PlaneId);
        g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPad, &u32Status);
        if (u32Status == E_MI_SNR_PM_SUSPEND)
        {
            stParam.u8SnrPad = u8SnrPad;
            stParam.bReOpen = TRUE;
            MI_VIF_WORK_ThreadWqAdd(&g_stVifWorkPool, _MI_VIF_IMPL_SensorResume, &stParam, sizeof(stParam));
            pstDrvChnRes->u32NeedNewTaskNum++;
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, 0, 0);
            CamOsPrintf("[DBG][%s]add sensor resume WQ.\n", __FUNCTION__);
        }
        MI_VIF_DRVCFG_StreamOnOff(pstDevRes->u8DevId, TRUE, FALSE);
        pstDevRes->bAovLastFrame = FALSE;
    }
    CamOsPrintf("\001" "6" "[%s]Sleep Mode Param Set, enable=%d, frameCntBeforeSleep=%d", __FUNCTION__, pstParams->bSleepEnable,
                pstParams->u32FrameCntBeforeSleep);

    return MI_SUCCESS;
}

void MI_VIF_IMPL_SleepModeParamUpdate(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    CamOsMemcpy(&pstDevRes->stSleepModeParams, &pstDevRes->stSleepModeParamsBackup, sizeof(pstDevRes->stSleepModeParams));
    CamOsMemset(&pstDevRes->stFrameEndInfo, 0, sizeof(pstDevRes->stFrameEndInfo));
}

MI_S32 _MI_VIF_IMPL_SetAeShutterGain(MI_VIF_DEV DevId, MI_U32 u32DataSize, void *pCustData)
{
    MI_VIF_ShutterGainParams_t *pstParams = (MI_VIF_ShutterGainParams_t *)pCustData;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(2884, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    if (u32DataSize < sizeof(MI_VIF_ShutterGainParams_t))
    {
        DBG_ERR(2890, "cust input data size is small than shutter-gain prams\n");
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetUs(DevId, pstParams->u32ShutterTimeUs);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetGain(DevId, pstParams->u32AeGain);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify(DevId, 1);
    g_mi_vif_internal_apis.mi_vif_KeepUserSensorShutterGain(DevId, pstParams);

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_SelectCustFunc(MI_VIF_DEV DevId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData)
{
    switch (u32CmdId)
    {
        case 2:
            if (u32DataSize == sizeof(void *))
            {
                CamOsPrintf("[%s] callback addr:0x%lx\n", __FUNCTION__, *(unsigned long *)pCustData);
                g_mi_vif_internal_apis.mi_vif_FrameEndNotify = *(void **)pCustData;
            }
            else
            {
                DBG_ERR(2916, "[%s] bad size:%d\n", __FUNCTION__, u32DataSize);
            }
            break;
        case 3:
            _MI_VIF_IMPL_SetSleepMode(DevId, u32DataSize, pCustData);
            break;
        case 4:
            _MI_VIF_IMPL_SetAeShutterGain(DevId, u32DataSize, pCustData);
            break;
        default:
            DBG_ERR(2926, "Dev%u eCmdId:%u not support\n", DevId, u32CmdId);
            return MI_ERR_VIF_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CustFunction(MI_VIF_DEV DevId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData)
{
    MI_VIF_DEBUG_API((char *)__FUNCTION__, 2938, "DevId %u, eCmdId %u, paramsize %u\n", DevId, u32CmdId, u32DataSize);
    if (!pCustData)
    {
        DBG_ERR(2940, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (MI_VIF_CHECK_DevIdVaild(DevId))
    {
        DBG_ERR(2944, "dev %u check DevId valid fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    return _MI_VIF_IMPL_SelectCustFunc(DevId, u32CmdId, u32DataSize, pCustData);
}

int MI_VIF_IMPL_ResumeEarly(void)
{
    if (MI_VIF_CHECK_AllDevSuspend())
    {
        MI_VIF_DRVCFG_Init();
    }

    return 0;
}

int MI_VIF_IMPL_SuspendLate(void)
{
    if (MI_VIF_CHECK_AllDevSuspend())
    {
        MI_VIF_DRVCFG_Deinit();
    }

    return 0;
}
