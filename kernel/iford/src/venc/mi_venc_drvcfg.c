#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "venc/mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "inc/venc_util.h"
#include "hal_common/drv/pub/mi_venc_wrapper.h"
#include "hal_common/drv/pub/mi_jpe_wrapper.h"
#include "mi_venc_log.h"

static void _MI_VENC_DRVCFG_ResetCb(int s32Irq, MI_VENC_IMPL_Reset_Status_t *pstStatus);

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)

static void _MI_VENC_DRVCFG_VCodecIsr(int s32Irq, MI_VENC_IMPL_Status_t *pstStatus);
static MS_S32 _MI_VENC_DRVCFG_MiSysAlloc(void *pMmaHandle, MI_U32 u32ChnId, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _MI_VENC_DRVCFG_MiSysFree(void *pMmaHandle, MI_U32 u32ChnId, MS_PHYADDR phyAddr);
static void *_MI_VENC_DRVCFG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static void _MI_VENC_DRVCFG_MiSysUnMap(void *pVirtAddr);
static MS_S32 _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MI_U32 u32MmaSize);
static MS_S32 _MI_VENC_DRVCFG_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable);

static MI_VENC_DRVCFG_DevConfig_t g_astDevConfig[E_MI_VENC_DEV_ID_MAX] = {
    [E_MI_VENC_DEV_ID_H26X] =
        {
            .IsrCB            = _MI_VENC_DRVCFG_VCodecIsr,
            .AllocMma         = _MI_VENC_DRVCFG_MiSysAlloc,
            .FreeMma          = _MI_VENC_DRVCFG_MiSysFree,
            .Map              = _MI_VENC_DRVCFG_MiSysMap,
            .Unmap            = _MI_VENC_DRVCFG_MiSysUnMap,
            .Flush            = MI_VENC_DRVCFG_MiSysVFlushInvCache,
            .GetMMaHeapName   = _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName,
            .SetMiuProtectMMa = _MI_VENC_DRVCFG_MiSysSetMiuProtectMMa,
        },
    [E_MI_VENC_DEV_ID_JPEG] =
        {
            .IsrCB    = _MI_VENC_DRVCFG_VCodecIsr,
            .AllocMma = _MI_VENC_DRVCFG_MiSysAlloc,
            .FreeMma  = _MI_VENC_DRVCFG_MiSysFree,
            .Map      = _MI_VENC_DRVCFG_MiSysMap,
            .Unmap    = _MI_VENC_DRVCFG_MiSysUnMap,
            .Flush    = MI_VENC_DRVCFG_MiSysVFlushInvCache,
        },
};

static MI_VENC_DRVCFG_HalDevCb_t g_stVencHalDevCb = {
    .CreateDevice = MI_VENC_Wrapper_CreateDevice,
    .DestroyDevice = MI_VENC_Wrapper_DestroyDevice,
    .Suspend = MI_VENC_Wrapper_Suspend,
    .Resume = MI_VENC_Wrapper_Resume,
    .CreateInstance = MI_VENC_Wrapper_CreateInstance,
    .DestroyInstance = MI_VENC_Wrapper_DestoryInstance,
    .EncodeOneFrame = MI_VENC_Wrapper_EncodeOneFrame,
    .EncodeDone = MI_VENC_Wrapper_EncodeFrameDone,
    .EncodeAddOutBuff = MI_VENC_Wrapper_EncodeAddOutBuff,
    .CheckInstanceStatus = MI_VENC_Wrapper_CheckInstanceStatus,
    .SetDevMmaCb = MI_VENC_Wrapper_SetDevMmaCb,
    .SetDevIsrCb = MI_VENC_Wrapper_SetDevIsrCb,
    .SetDevClk = MI_VENC_Wrapper_SetDevClk,
    .GetDevCmdqBufLen = MI_VENC_Wrapper_GetDevCmdqBufLen,
    .StreamOn = MI_VENC_wrapper_StreamOn,
    .StreamOff = MI_VENC_wrapper_StreamOff,
    .SetResolution = MI_VENC_Wrapper_SetResolution,
    .SetProfile = MI_VENC_Wrapper_SetProfile,
    .SetCrop = MI_VENC_Wrapper_SetCrop,
    .SetTrans = MI_VENC_Wrapper_SetTrans,
    .SetDblk = MI_VENC_Wrapper_SetDblk,
    .SetVui = MI_VENC_Wrapper_SetVui,
    .SetParamRef = MI_VENC_Wrapper_SetParamRef,
    .SetSplitCtl = MI_VENC_Wrapper_SetSplitCtl,
    .SetVencParamRc = MI_VENC_Wrapper_SetParamRc,
    .SetParamRcAdvance = MI_VENC_Wrapper_SetParamRcAdvance,
    .SetInputMode = MI_VENC_Wrapper_SetInputMode,
    .SetRealTimeFps = MI_VENC_Wrapper_SetRealTimeFps,
    .SetRecRefRing = MI_VENC_Wrapper_SetRecRefRing,
    .SetIntraRefresh = MI_VENC_Wrapper_SetIntraRefresh,
    .SetFrameConfig = MI_VENC_Wrapper_SetFrameConfig,
    .SetRoiCfg = MI_VENC_Wrapper_SetRoiCfg,
    .SetCustomerMapBuffer = MI_VENC_Wrapper_SetCustomerMapBuffer,
    .SetInputCompressMode = MI_VENC_Wrapper_SetInputCompressMode,
    .SetUserData = MI_VENC_Wrapper_SetUserData,
    .SetBindNextInst = MI_VENC_Wrapper_SetBindNextInst,
    .SetParamDeflicker = MI_VENC_Wrapper_SetParamDeflicker,
    .SetParamDefloat = MI_VENC_Wrapper_SetParamDefloat,
    .GetResolution = MI_VENC_Wrapper_GetResolution,
    .GetNextFrameAttr = MI_VENC_Wrapper_GetNextFrameAttr,
    .SetDevResetCb = MI_VENC_Wrapper_SetDevResetCb,
    .SetDevMaxRes = MI_VENC_Wrapper_SetDevMaxRes,
    .DevPreReset = MI_VENC_Wrapper_DevPreReset,
    .DevReset = MI_VENC_Wrapper_DevReset,
    .SetParamDumpBuffer = MI_VENC_Wrapper_SetParamDumpBuffer,
    .SetParamPenalty = MI_VENC_WrapperSetParamPenalty,
    .SetParamScalinglist = MI_VENC_Wrapper_SetParamScalinglist,
    .SetHskMode = MI_VENC_Wrapper_SetHskMode,
    .SetProcRcParams = MI_VENC_Wrapper_DebugSetProcRcParams,
    .GetHalDefaultParams = MI_VENC_Wrapper_GetHalDefaultParam,
};

static MI_VENC_DRVCFG_HalDevCb_t g_stJpeHalDevCb = {
    .CreateDevice = MI_JPE_Wrapper_CreateDevice,
    .DestroyDevice = MI_JPE_Wrapper_DestroyDevice,
    .Suspend = MI_JPE_Wrapper_Suspend,
    .Resume = MI_JPE_Wrapper_Resume,
    .CreateInstance = MI_JPE_Wrapper_CreateInstance,
    .DestroyInstance = MI_JPE_Wrapper_DestroyInstance,
    .EncodeOneFrame = MI_JPE_Wrapper_EncodeOneFrame,
    .EncodeDone = MI_JPE_Wrapper_EncodeFrameDone,
    .EncodeCancel = MI_JPE_Wrapper_EncodeCancel,
    .EncodeAddOutBuff = MI_JPE_Wrapper_EncodeAddOutBuff,
    .CheckInstanceStatus = MI_JPE_Wrapper_CheckInstanceStatus,
    .BarrierOneFrame = MI_JPE_Wrapper_BarrierOneFrame,
    .ReleaseFrame = MI_JPE_Wrapper_ReleaseFrame,
    .QueryBufSize = MI_JPE_Wrapper_QueryBufSize,
    .SetDevMmaCb = MI_JPE_Wrapper_SetDevMmaCb,
    .SetDevIsrCb = MI_JPE_Wrapper_SetDevIsrCb,
    .SetDevClk = MI_JPE_Wrapper_SetDevClk,
    .ForcePower = MI_JPE_Wrapper_ForcePower,
    .GetDevCmdqBufLen = MI_JPE_Wrapper_GetDevCmdqBufLen,
    .StreamOn = MI_JPE_Wrapper_StreamOn,
    .StreamOff = MI_JPE_Wrapper_StreamOff,
    .SetResolution = MI_JPE_Wrapper_SetResolution,
    .SetCrop = MI_JPE_Wrapper_SetCrop,
    .SetFrameConfig = MI_JPE_Wrapper_SetFrameConfig,
    .SetInputCompressMode = MI_JPE_Wrapper_SetInputCompressMode,
    .SetUserData = MI_JPE_Wrapper_SetUserData,
    .GetResolution = MI_JPE_Wrapper_GetResolution,
    .DevReset = MI_JPE_Wrapper_DevReset,
    .SetJpeParamRc = MI_JPE_Wrapper_SetParamRc,
    .SetRestartInterval = MI_JPE_Wrapper_SetRestartInterval,
};

static MI_VENC_DRVCFG_DevConfig_t g_astMiDeviceConfig[10] = {
    [0] = {
        .IsrCB = _MI_VENC_DRVCFG_VCodecIsr,
        .ResetCB = _MI_VENC_DRVCFG_ResetCb,
        .AllocMma = _MI_VENC_DRVCFG_MiSysAlloc,
        .FreeMma = _MI_VENC_DRVCFG_MiSysFree,
        .Map = _MI_VENC_DRVCFG_MiSysMap,
        .Unmap = _MI_VENC_DRVCFG_MiSysUnMap,
        .Flush = MI_VENC_DRVCFG_MiSysVFlushInvCache,
        .GetMMaHeapName = _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName,
        .SetMiuProtectMMa = _MI_VENC_DRVCFG_MiSysSetMiuProtectMMa,
    },
    [8] = {
        .IsrCB = _MI_VENC_DRVCFG_VCodecIsr,
        .AllocMma = _MI_VENC_DRVCFG_MiSysAlloc,
        .FreeMma = _MI_VENC_DRVCFG_MiSysFree,
        .Map = _MI_VENC_DRVCFG_MiSysMap,
        .Unmap = _MI_VENC_DRVCFG_MiSysUnMap,
        .Flush = MI_VENC_DRVCFG_MiSysVFlushInvCache,
    },
};

void *MI_VENC_DRVCFG_GetMiDeviceConfigHandle(mi_venc_DevId_e eDevId)
{
    return g_astMiDeviceConfig + eDevId;
}

void *MI_VENC_DRVCFG_GetHalDevCb(mi_venc_DevId_e eDevId)
{
    return eDevId == E_MI_VENC_DEV_ID_H26X ? &g_stVencHalDevCb : &g_stJpeHalDevCb;
}

static MS_S32 _MI_VENC_DRVCFG_MiSysAlloc(void *pMmaHandle, MI_U32 u32ChnId, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    if (!pMmaHandle)
    {
        DBG_ERR(0xfd, "Mma handle is null\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    return g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pMmaHandle, u32ChnId, pu8MMAHeapName, pu8Name, u32Size, phyAddr, FALSE);
}

static MS_S32 _MI_VENC_DRVCFG_MiSysFree(void *pMmaHandle, MI_U32 u32ChnId, MS_PHYADDR phyAddr)
{
    if (!pMmaHandle)
    {
        DBG_ERR(0x10a, "Mma handle is null\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    return g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pMmaHandle, u32ChnId, phyAddr);
}

static void *_MI_VENC_DRVCFG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return g_mi_sys_internal_apis.mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static void _MI_VENC_DRVCFG_ResetCb(int s32Irq, MI_VENC_IMPL_Reset_Status_t *pstStatus)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    u32 v3;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    int iVar5;

    pMVar1 = MI_VENC_CORE_GetDevResByHalDev(pstStatus->phDev);
    if (pMVar1 == NULL)
    {
        DBG_ERR(288, "cannot find dev\n");
        MI_SYS_Proc_BugOn(0x121);
    }
    DBG_WRN(292, "eResetSts:%u\n", pstStatus->eResetSts);
    switch (pstStatus->eResetSts)
    {
        case E_MI_VENC_IMPL_TASK_NORMAL:
            pMVar1->bWaitSmallReset = 0;
            iVar5 = 2;
            DBG_WRN(297, "dev%u reset done\n", pMVar1->u32DevId);
            goto LAB_p1;
        case E_MI_VENC_IMPL_TASK_TIMEOUT:
            pMVar1->bWaitSmallReset = 1;
            pMVar1->u32SmallResetCount = pMVar1->u32SmallResetCount + 1;
            CamOsGetMonotonicTime(&pMVar1->stResetTimeStart);
            iVar5 = 2;
            DBG_WRN(305, "dev%u need wait reset\n", pMVar1->u32DevId);
        LAB_p1:
            goto LAB_600135e2;
        case E_MI_VENC_IMPL_TASK_RESET:
            v3 = MI_VENC_CORE_FindChnByInstHandle(pMVar1->u32DevId,pstStatus->phInst);
            if ((int)v3 < 0)
            {
                DBG_ERR(313, "dev%u found chn id(%d) error by hInst:0x%px\n", pMVar1->u32DevId, v3, pstStatus->phInst);
                MI_SYS_Proc_BugOn(0x13b);
            }
            pMVar3 = MI_VENC_CORE_GetChnResHandle(pMVar1->u32DevId,v3);
            if ((pMVar3 == NULL) || (pMVar3->bCreate == 0))
            {
                DBG_ERR(321, "dev%u chn%u is not created.\n", pMVar1->u32DevId, v3);
                return;
            }
            pMVar3->bTaskTimeout = 1;
            pMVar1->bWaitSmallReset = 1;
            pMVar1->u32SmallResetCount = pMVar1->u32SmallResetCount + 1;
            CamOsGetMonotonicTime(&pMVar1->stResetTimeStart);
            pMVar1->bSmallResetForSubStream = 1;
            DBG_WRN(329, "dev%u chn%u need to reset\n", pMVar1->u32DevId, v3);
            goto LAB_600135e2;
        case E_MI_VENC_IMPL_DEV_HANG:
            if (pMVar1 != NULL)
                CamOsTsemDown(&pMVar1->semLock);
            iVar5 = CamOsAtomicRead(&pMVar1->stAtomTaskCnt);
            if (iVar5 == 0)
            {
                pstStatus->eResetSts = E_MI_VENC_IMPL_DEV_PRE_RESET_SUCCEED;
                pMVar1->bDevHangNoHandshakeWithVdec = 1;
                DBG_WRN(339, "dev%u don\'t need do handshake for reset\n", pMVar1->u32DevId);
            }
            else
            {
                pMVar1->bDevHangHandshakeWithVdec = 1;
                pMVar1->bWaitBigReset = 1;
                pMVar1->u32BigResetCount = pMVar1->u32BigResetCount + 1;
                CamOsGetMonotonicTime(&pMVar1->stResetTimeStart);
                DBG_WRN(348, "dev%u need enter reset flow\n", pMVar1->u32DevId);
            }
        LAB_p2:
            break;
        case E_MI_VENC_IMPL_DEV_PRE_RESET_SUCCEED:
            if (pMVar1 != NULL)
                CamOsTsemDown(&pMVar1->semLock);
            pMVar1->bWaitVCodecPreReset = 0;
            if (pMVar1->bDevHangNoHandshakeWithVdec != 0)
            {
                MI_VENC_CORE_StreamOffAllChannel(pMVar1->u32DevId);
                DBG_WRN(364, "dev%u stream off channel done\n", pMVar1->u32DevId);
                goto LAB_p2;
            }
            break;
        case E_MI_VENC_IMPL_DEV_RESET_SUCCEED:
            if (pMVar1 != NULL)
                CamOsTsemDown(&pMVar1->semLock);
            MI_VENC_CORE_StreamOnAllChannel(pMVar1->u32DevId);
            DBG_WRN(376, "dev%u stream on channel done\n", pMVar1->u32DevId);
            if (pMVar1->bDevHangNoHandshakeWithVdec == 0)
            {
                pMVar1->bWaitBigReset = 0;
            }
            else
                pMVar1->bDevHangNoHandshakeWithVdec = 0;
            break;
        default:
            iVar5 = 1;
            DBG_ERR(388, "error reset status:%d\n", pstStatus->eResetSts);
            goto LAB_p1;
    }
    if (pMVar1 != NULL)
        CamOsTsemUp(&pMVar1->semLock);
LAB_600135e2:
    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pMVar1->hMiDev,0,-1,0);
}

MI_S32 _MI_VENC_DRVCFG_VencCodecIsrHandle(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_IMPL_Status_t *pstStatus)
{
    MI_S16 MVar1;
    MI_BOOL MVar2;
    u32 v4;
    u32 uVar5;
    MI_VENC_IMPL_IrqStatus_e MVar6;
    u32 uVar7;
    struct CamOsListHead_t *pCVar8;
    int iVar9;
    MI_U32 MVar10;
    u32 uVar11;
    u32 uVar12;
    u32 uVar14;
    int iVar18;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    struct CamOsListHead_t *p0;
    MI_SYS_RingPool_Record_t *pMVar19;
    MI_BOOL bVar20;
    MI_U64 u64CurrentPtsUs;
    MI_VENC_IMPL_AddOutBuf_t addOutBuf;

    pstTaskInfo = pstStatus->pstTaskInfo;
    if (pstTaskInfo == NULL)
    {
        DBG_ERR(407, "Task Null Irq:%d\n", pstStatus->eIrqSts);
        return -1;
    }
    MVar10 = pstTaskInfo->stNextFreeSpace.u32Length;
    pstChnRes = pstTaskInfo->pstChnRes;
    if (pstTaskInfo->bUsed == 0)
    {
        DBG_ERR(415, "Dev%d Chn%d Task Invalid Irq:%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstStatus->eIrqSts);
        return -1;
    }
    CamOsTimerModify(&pstChnRes->monitor_timer,0x3c);
    if ((pstStatus->eIrqSts & ~E_MI_VENC_IMPL_BUF_RDY) != E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
    {
        DBG_ERR(661, "dev%u status[%u]!\n", pstDevRes->u32DevId, pstStatus->eIrqSts);
        return 0;
    }
    MVar2 = MI_VENC_DEBUG_IsDumpOut(pstDevRes->u32DevId,pstChnRes->u32ChnId);
    if ((MVar2 == 0) || (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE))
    {
    LAB_60013bca:
        v4 = 0;
        if (pstDevRes->bBspRingEnable != 0)
            goto LAB_60013a74;
    }
    else
    {
        if (pstDevRes->bBspRingEnable == 0)
        {
            pCVar8 = CamOsMemAllocAtomic(0x10);
            pCVar8[1].pNext = (struct CamOsListHead_t *)pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
            pCVar8[1].pPrev = (struct CamOsListHead_t *)pstTaskInfo->stNextFreeSpace.u32Length;
            MI_VENC_DEBUG_AddBufferFullRecord(pstDevRes->u32DevId,pstChnRes->u32ChnId,pCVar8);
            goto LAB_60013bca;
        }
    LAB_60013a74:
        CamOsMemset(&addOutBuf,0,0x10);
        addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
        addOutBuf.phyOutBuff = pstTaskInfo->stNextFreeSpace.PA;
        v4 = MI_VENC_DRVCFG_MhalVencEncodeAddOutBuff(pstDevRes->u32DevId,&addOutBuf);
    }
    if (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
    {
        uVar11 = pstStatus->u32CurrOutBufSize;
        if (pstDevRes->bBspRingEnable != 0)
        {
            if (uVar11 == 0)
            {
            LAB_60013ad0:
                DBG_ERR(454, "dev%u chn%u CurrOutBufSize: 0x%x RingBaseAddr: 0x%llx PoolSize: 0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstStatus->u32CurrOutBufSize, pstTaskInfo->stOutputEsRringBuf.u64phyAddress, pstTaskInfo->stOutputEsRringBuf.u32Size);
                MI_SYS_Proc_BugOn(0x1ca);
            }
            else
            {
                uVar11 = pstTaskInfo->stOutputEsRringBuf.u32Size;
                uVar7 = (u32)pstTaskInfo->stOutputEsRringBuf.u64phyAddress;
                uVar5 = *(u32 *)((int)&pstStatus->phyCurrOutBuf + 4);
                uVar12 = *(int *)((int)&pstTaskInfo->stOutputEsRringBuf.u64phyAddress + 4) + (u32)((u32)(uVar7) + (u32)(uVar11) < (u32)(uVar7));
                bVar20 = uVar12 <= uVar5;
                if (uVar5 == uVar12)
                    bVar20 = uVar7 + uVar11 <= (u32)pstStatus->phyCurrOutBuf;
                if (bVar20)
                    goto LAB_60013ad0;
            }
            if (v4 != 0)
            {
                if (pstTaskInfo->bFakeBufferFull != 0)
                {
                    p0 = pstTaskInfo->list_entry_record_of_bsp_ring.pPrev;
                    pCVar8 = p0[5].pNext;
                    MVar10 = pstChnRes->u32ChnId;
                    MI_VENC_INFO(480, "ms[%lld] dev%u chn%u TaskInfo 0x%px Delete Record[0x%llx 0x%x]\n", mi_sys_get_boot_time_in_ns() / 1000000, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, (((u64)(u32)(pstTaskInfo->list_entry_record_of_bsp_ring.pPrev[5].pPrev) << 32) | (u32)(pstTaskInfo->list_entry_record_of_bsp_ring.pPrev[5].pNext)), (u32)pstTaskInfo->list_entry_record_of_bsp_ring.pPrev[6].pPrev);
                    _CAM_OS_LIST_DEL(p0->pPrev,p0->pNext);
                    CamOsMemRelease(p0);
                }
                pstChnRes->u32BufFullIsrCnt = pstChnRes->u32BufFullIsrCnt + 1;
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_FULL;
                pstTaskInfo->bFakeBufferFull = 0;
                MVar10 = pstStatus->u32CurrOutBufSize;
                uVar14 = *(u32 *)((int)&pstStatus->phyCurrOutBuf + 4);
                MI_VENC_INFO(489, "ms[%lld] dev%u chn%u TaskInfo 0x%px RealBufferFull %u CurrOutBuf 0x%llx CurrOutBufSize 0x%x\n", mi_sys_get_boot_time_in_ns() / 1000000, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, pstChnRes->u32BufFullIsrCnt, (((u64)(u32)(uVar14) << 32) | (u32)((u32)pstStatus->phyCurrOutBuf)), pstStatus->u32CurrOutBufSize);
                return v4;
            }
            pstTaskInfo->bFakeBufferFull = 1;
            uVar14 = *(u32 *)((int)&pstStatus->phyCurrOutBuf + 4);
            MI_VENC_INFO(465, "ms[%lld] dev%u chn%u TaskInfo 0x%px FakeBufferFull CurrOutBuf 0x%llx CurrOutBufSize 0x%x\n", mi_sys_get_boot_time_in_ns() / 1000000, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, (((u64)(u32)(uVar14) << 32) | (u32)((u32)pstStatus->phyCurrOutBuf)), pstStatus->u32CurrOutBufSize);
            goto LAB_60013b68;
        }
        uVar5 = pstTaskInfo->stNextFreeSpace.u32Length;
        if (uVar5 <= uVar11)
        {
            if (uVar5 < uVar11)
            {
                DBG_ERR(519, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length, pstStatus->u32CurrOutBufSize);
                goto LAB_60013d28;
            }
            pstChnRes->u32BufFullIsrCnt = pstChnRes->u32BufFullIsrCnt + 1;
            goto LAB_60013d28;
        }
        if (uVar11 == 0)
        {
            DBG_ERR(507, "dev%u chn%u stNextFreeSpace.u32Length:0x%x > engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length, pstStatus->u32CurrOutBufSize);
            goto LAB_60013d28;
        }
    }
    else
    {
    LAB_60013b68:
        if (pstDevRes->bBspRingEnable == 0)
        {
            if (pstTaskInfo->stNextFreeSpace.u32Length < pstStatus->u32CurrOutBufSize)
            {
                DBG_ERR(549, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length, pstStatus->u32CurrOutBufSize);
            }
        }
        else
        {
            if (pstStatus->eIrqSts != E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
            {
                pstChnRes->u32SliceDoneIsrCnt = pstChnRes->u32SliceDoneIsrCnt + 1;
                pstTaskInfo->bFakeBufferFull = 0;
            }
            MI_VENC_CORE_JpeRecordBspRingInfo(pstChnRes,pstTaskInfo,NULL,pstStatus,1,0);
        }
        pstChnRes->u32SliceDoneIsrCnt = pstChnRes->u32SliceDoneIsrCnt + 1;
        if (pstStatus->u32CurrOutBufSize == 0)
        {
            MI_VENC_KMSG(566, "ms[%lld] warning hw bug led to current encoder size is 0!!!\n", mi_sys_get_boot_time_in_ns() / 1000000);
            goto LAB_60013df0;
        }
        pstTaskInfo->stNextFreeSpace.u32Length = pstStatus->u32CurrOutBufSize;
    LAB_60013d28:
        if (pstDevRes->bBspRingEnable != 0)
        {
            pstTaskInfo->u32HasEncodeSize = pstTaskInfo->u32HasEncodeSize + pstStatus->u32CurrOutBufSize;
            return 0;
        }
    }
    pstTaskInfo->u32HasEncodeSize = pstTaskInfo->u32HasEncodeSize + pstTaskInfo->stNextFreeSpace.u32Length;
    if (pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
    {
        MVar6 = pstStatus->eIrqSts;
        pstTaskInfo->stNextFreeSpace.bEndOfStream = 0;
        u64CurrentPtsUs = 0;
        if (MVar6 == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
            pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_FULL;
        g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64CurrentPtsUs);
        iVar9 = (int)pstTaskInfo->stNextFreeSpace.u64Pts;
        iVar18 = *(int *)((int)&pstTaskInfo->stNextFreeSpace.u64Pts + 4);
        if (iVar18 == -1 && iVar9 == -1)
        {
            iVar9 = (int)u64CurrentPtsUs;
            iVar18 = *(u32 *)((char *)&u64CurrentPtsUs + 4);
        }
        *(int *)&pstTaskInfo->stNextFreeSpace.u64Pts = iVar9;
        *(int *)((int)&pstTaskInfo->stNextFreeSpace.u64Pts + 4) = iVar18;
        pMVar19 = &pstTaskInfo->stNextFreeSpace;
        MVar2 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
        if (MVar2 == 0)
        {
            MVar1 = (MI_S16)pstChnRes->u32ChnId;
        LAB_60013ef4:
            v4 = g_mi_sys_internal_apis.mi_sys_RingPool_AppendTailContentTailRecord (pstTaskInfo->handle,MVar1,1,0,pMVar19);
        }
        else
        {
            pstTaskInfo->stNextFreeSpace.u8PicQP = pstStatus->u8PicQp;
            if (pstTaskInfo->bOutputEs != 0)
            {
                MVar1 = (MI_S16)pstChnRes->u32ChnId;
                goto LAB_60013ef4;
            }
        }
        if (v4 != 0)
        {
            DBG_ERR(613, "dev%u chn%u AppendTailRecord err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, v4);
        }
        if (pstStatus->eIrqSts == E_MI_VENC_IMPL_SLICE_DONE)
            MI_VENC_CORE_SetPollState(pstDevRes->u32DevId,pstChnRes->u32ChnId);
        v4 = g_mi_sys_internal_apis.mi_sys_RingPool_EnsureTailSpaceInISR (pstTaskInfo->handle,pMVar19,pMVar19,1);
        if (v4 != 0)
        {
            pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_OVERRIDE;
            MI_VENC_INFO(633, "ms[%lld] dev%u chn%u drop frame due to output buffer full err:0x%x\n", mi_sys_get_boot_time_in_ns() / 1000000, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, v4);
        }
        MI_VENC_DEBUG_ShowOutInfo(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId);
        if (pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
            goto LAB_60013df0;
    }
    pstTaskInfo->stNextFreeSpace.u32Length = MVar10;
LAB_60013df0:
    CamOsMemset(&addOutBuf,0,0x10);
    addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
    addOutBuf.phyOutBuff = pstTaskInfo->stNextFreeSpace.PA;
    uVar14 = *(u32 *)((char *)&addOutBuf.phyOutBuff + 4);
    MVar10 = addOutBuf.u32OutBuffSize;
    MI_VENC_INFO(655, "ms[%lld] dev%u chn%u phyOutBuff:0x%llx u32OutBuffSize:0x%x\n", mi_sys_get_boot_time_in_ns() / 1000000, pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, (((u64)(u32)(uVar14) << 32) | (u32)((u32)addOutBuf.phyOutBuff)), addOutBuf.u32OutBuffSize);
    MI_VENC_DRVCFG_MhalVencEncodeAddOutBuff(pstDevRes->u32DevId,&addOutBuf);
    return v4;
}

static void _MI_VENC_DRVCFG_VCodecIsr(int s32Irq, MI_VENC_IMPL_Status_t *pstStatus)
{
    MI_BOOL MVar1;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_S32 v4;
    mi_venc_DevId_e eDevId;
    int iVar3;
    void *pvVar4;

    pstDevRes = MI_VENC_CORE_GetDevResByHalDev(pstStatus->phDev);
    if (pstDevRes == NULL)
    {
        DBG_ERR(678, "cannot find dev\n");
        MI_SYS_Proc_BugOn(0x2a7);
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,0,E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR);
    pstDevRes->u32IsrCnt = pstDevRes->u32IsrCnt + 1;
    eDevId = pstDevRes->u32DevId;
    MVar1 = MI_VENC_CORE_IsJpegDevice(eDevId);
    if ((MVar1 != 0) && (MVar1 = MI_VENC_CORE_IsJpegTimeout(eDevId), MVar1 != 0))
    {
        pstDevRes->u32DuringJpeResetIsrCnt = pstDevRes->u32DuringJpeResetIsrCnt + 1;
        return;
    }
    switch (pstStatus->eIrqSts)
    {
        case E_MI_VENC_IMPL_FRM_DONE:
            pstDevRes->u32FrmDoneIsrCnt = pstDevRes->u32FrmDoneIsrCnt + 1;
            break;
        case E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN:
            _MI_VENC_DRVCFG_VencCodecIsrHandle(pstDevRes,pstStatus);
            pstDevRes->u32BufFullIsrCnt = pstDevRes->u32BufFullIsrCnt + 1;
            break;
        default:
            pstDevRes->u32OtherIsrCnt = pstDevRes->u32OtherIsrCnt + 1;
            break;
        case E_MI_VENC_IMPL_SLICE_DONE:
            _MI_VENC_DRVCFG_VencCodecIsrHandle(pstDevRes,pstStatus);
            pstDevRes->u32SliceDoneIsrCnt = pstDevRes->u32SliceDoneIsrCnt + 1;
            break;
        case E_MI_VENC_IMPL_RING_FULL:
            pstDevRes->u32RingFullIsrCnt = pstDevRes->u32RingFullIsrCnt + 1;
            MVar1 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
            if (MVar1 != 0)
                pstDevRes->bRingOverflowForSubStream = 1;
            break;
        case E_MI_VENC_IMPL_RE_ENCODE:
            pvVar4 = pstStatus->pstTaskInfo;
            if (pvVar4 == NULL)
                MI_SYS_Proc_BugOn(0x2d0);
            iVar3 = *(int *)((int)pvVar4 + 0x94);
            MVar1 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
            if (MVar1 == 0)
            {
                DBG_ERR(742, "reencode in jpeg mode, dev%u chn%u", *(u32 *)(*(int *)(iVar3 + 0x1c) + 4), *(u32 *)(iVar3 + 0x10)) ;
            }
            else
            {
                CamOsTimerModify((void *)(iVar3 + 0xc44),0x3c);
                if (((*(int *)((int)pvVar4 + 0x14) == 6) || (*(int *)((int)pvVar4 + 0x14) == 3)) && (v4 = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord (*(MI_SYS_RINGPOOL_HANDLE *)((int)pvVar4 + 0x70), (MI_SYS_RingPool_Record_t *)((int)pvVar4 + 0x18),1,1), v4 != 0))
                    DBG_ERR(732, "dev%u chn%u CannelTailRecord ret=%d\n", *(u32 *)(*(int *)(iVar3 + 0x1c) + 4), *(u32 *)(iVar3 + 0x10), v4);
                *(u32 *)((int)pvVar4 + 0x14) = 1;
                *(u32 *)((int)pvVar4 + 0x90) = 0;
            }
            *(int *)(iVar3 + 0x7c4) = *(int *)(iVar3 + 0x7c4) + 1;
            pstDevRes->u32ReEncIsrCnt = pstDevRes->u32ReEncIsrCnt + 1;
            break;
        case E_MI_VENC_IMPL_HW_TIMEOUT:
            pstDevRes->bProcessTimeout = 1;
            pstDevRes->u32HwTimeoutIsrCnt = pstDevRes->u32HwTimeoutIsrCnt + 1;
            pstDevRes->u32SmallResetCount = pstDevRes->u32SmallResetCount + 1;
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
    }
    MVar1 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
    if ((MVar1 == 0) || (pstStatus->eIrqSts != E_MI_VENC_IMPL_HW_TIMEOUT))
    {
        MVar1 = 0;
    }
    else
        MVar1 = 1;
    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev,0,-1,MVar1);
    g_mi_sys_internal_apis.mi_sys_GetCurPts(&pstDevRes->last_wakeup_event_US);
}

static void _MI_VENC_DRVCFG_MiSysUnMap(void *pVirtAddr)
{
    if (pVirtAddr == NULL)
    {
        DBG_ERR(782, "unmap null address\n");
        CamOsCallStack();
        return;
    }
    g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
}

static MS_S32 _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MI_U32 u32MmaSize)
{
    mi_venc_DevId_e        eDevId    = E_MI_VENC_DEV_ID_H26X;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(eDevId);

    if (!pstDevRes)
    {
        DBG_ERR(0x31e, "dev%u is not created.\n", eDevId);
        return MI_ERR_VENC_UNEXIST;
    }
    return g_mi_sys_internal_apis.mi_sys_GetModuleMMaHeapName(pstDevRes->hMiDev, pu8MmaHeapName, u32BufferSize, u32MmaSize);
}

MS_S32 MI_VENC_DRVCFG_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    MS_U32 u32Addr = (MS_U32)pVirtAddr & ~(CamOsGetCacheLineSize() - 1);

    MS_U32 u32Len  = ((MS_U32)pVirtAddr + u32Size + CamOsGetCacheLineSize() - 1 - u32Addr) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize();
    if (!pVirtAddr)
        MI_SYS_Proc_BugOn(810);
    return g_mi_sys_internal_apis.mi_sys_VFlushInvCache((void *)u32Addr, u32Len);
}

static MS_S32 _MI_VENC_DRVCFG_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable)
{
    CamOsPrintf("heap_name %s  bEnable=%d \n", pu8MmaHeapName, bEnable);
    return g_mi_sys_internal_apis.mi_sys_setMiuProtectMMa(pu8MmaHeapName, pu32ProtectId, u32ClientIdNum, bEnable);
}

MI_S32 MI_VENC_DRVCFG_MhalVencEncDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncRet)
{
    MI_S32                    s32Ret = MI_SUCCESS;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_VENC_CORE_TaskInfo_t *  pstTaskInfo;
    MI_VENC_CORE_ChnRes_t *    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DevRes_t *    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstChnRes)
    {
        DBG_ERR(0x33f, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (pstHalDevCb->EncodeDone)
    {
        s32Ret = pstHalDevCb->EncodeDone(pstChnRes->hInst, pstEncRet);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(0x348, "err:0x%x\n", s32Ret);
    }
    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
    if (pstTaskInfo->bOutputEs)
    {
        mi_venc_RecSw(&pstChnRes->stFps1s, 0, pstEncRet->u32OutputBufUsed);
        mi_venc_RecSw(&pstChnRes->stFps10s, 0, pstEncRet->u32OutputBufUsed);
        mi_venc_RecSw(&pstChnRes->stFpsGop, 0, pstEncRet->u32OutputBufUsed);
    }
    return s32Ret;
}

MI_S32 MI_VENC_DRVCFG_MhalVencEncodeCancel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_VENC_CORE_ChnRes_t *    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DevRes_t *    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstChnRes)
    {
        DBG_ERR(0x368, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (pstDevRes->stExtraCaps.bGopSupport)
        pstChnRes->bRgnNeedReset = TRUE;
    if (pstHalDevCb->EncodeCancel)
        s32Ret = pstHalDevCb->EncodeCancel(pstChnRes->hInst);
    return s32Ret;
}

MI_S32 MI_VENC_DRVCFG_MhalVencEncodeAddOutBuff(MI_VENC_DEV VeDev, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MHAL_VENC_DEV_HANDLE       hHalDev;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_VENC_CORE_DevRes_t *    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes)
    {
        DBG_ERR(897, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    hHalDev     = pstDevRes->hHalDev;
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (!hHalDev)
        hHalDev = &g_astMiDeviceConfig[VeDev];
    if (pstHalDevCb->EncodeAddOutBuff)
        s32Ret = pstHalDevCb->EncodeAddOutBuff(hHalDev, pstAddOutBuf);
    return s32Ret;
}

MI_S32 MI_VENC_DRVCFG_MhalHwTimeout(MHAL_VENC_DEV_HANDLE hHalDev, MHAL_VENC_INST_HANDLE phInst)
{
    MI_VENC_IMPL_Reset_Status_t stResetStatus;

    stResetStatus.eResetSts = E_MI_VENC_IMPL_TASK_RESET;
    stResetStatus.phInst = phInst;
    stResetStatus.phDev = hHalDev;
    _MI_VENC_DRVCFG_ResetCb(0,&stResetStatus);
    return 0;
}

MS_S32 MI_VENC_DRVCFG_DriverProbe(void)
{
    return MI_VENC_WRAPPER_DriverProbe();
}

MS_S32 MI_VENC_DRVCFG_DriverRemove(void)
{
    return MI_VENC_WRAPPER_DriverRemove();
}

MS_S32 MI_VENC_DRVCFG_JPE_DriverProbe(void)
{
    return MI_JPE_WRAPPER_DriverProbe();
}

MS_S32 MI_VENC_DRVCFG_JPE_DriverRemove(void)
{
    return MI_JPE_WRAPPER_DriverRemove();
}
