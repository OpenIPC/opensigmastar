#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "inc/venc_util.h"
#include "hal_common/drv/pub/mi_venc_wrapper.h"
#include "hal_common/drv/pub/mi_jpe_wrapper.h"

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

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
    .CreateDevice         = MI_VENC_Wrapper_CreateDevice,
    .DestroyDevice        = MI_VENC_Wrapper_DestroyDevice,
    .Suspend              = MI_VENC_Wrapper_Suspend,
    .Resume               = MI_VENC_Wrapper_Resume,
    .CreateInstance       = MI_VENC_Wrapper_CreateInstance,
    .DestroyInstance      = MI_VENC_Wrapper_DestoryInstance,
    .EncodeOneFrame       = MI_VENC_Wrapper_EncodeOneFrame,
    .EncodeDone           = MI_VENC_Wrapper_EncodeFrameDone,
    .EncodeAddOutBuff     = MI_VENC_Wrapper_EncodeAddOutBuff,
    .CheckInstanceStatus  = MI_VENC_Wrapper_CheckInstanceStatus,
    .SetDevMmaCb          = MI_VENC_Wrapper_SetDevMmaCb,
    .SetDevIsrCb          = MI_VENC_Wrapper_SetDevIsrCb,
    .SetDevClk            = MI_VENC_Wrapper_SetDevClk,
    .GetDevCmdqBufLen     = MI_VENC_Wrapper_GetDevCmdqBufLen,
    .StreamOn             = MI_VENC_wrapper_StreamOn,
    .StreamOff            = MI_VENC_wrapper_StreamOff,
    .SetResolution        = MI_VENC_Wrapper_SetResolution,
    .SetProfile           = MI_VENC_Wrapper_SetProfile,
    .SetCrop              = MI_VENC_Wrapper_SetCrop,
    .SetTrans             = MI_VENC_Wrapper_SetTrans,
    .SetDblk              = MI_VENC_Wrapper_SetDblk,
    .SetVui               = MI_VENC_Wrapper_SetVui,
    .SetParamRef          = MI_VENC_Wrapper_SetParamRef,
    .SetSplitCtl          = MI_VENC_Wrapper_SetSplitCtl,
    .SetVencParamRc       = MI_VENC_Wrapper_SetParamRc,
    .SetParamRcAdvance    = MI_VENC_Wrapper_SetParamRcAdvance,
    .SetInputMode         = MI_VENC_Wrapper_SetInputMode,
    .SetRealTimeFps       = MI_VENC_Wrapper_SetRealTimeFps,
    .SetRecRefRing        = MI_VENC_Wrapper_SetRecRefRing,
    .SetIntraRefresh      = MI_VENC_Wrapper_SetIntraRefresh,
    .SetFrameConfig       = MI_VENC_Wrapper_SetFrameConfig,
    .SetRoiCfg            = MI_VENC_Wrapper_SetRoiCfg,
    .SetCustomerMapBuffer = MI_VENC_Wrapper_SetCustomerMapBuffer,
    .SetInputCompressMode = MI_VENC_Wrapper_SetInputCompressMode,
    .SetUserData          = MI_VENC_Wrapper_SetUserData,
    .SetBindNextInst      = MI_VENC_Wrapper_SetBindNextInst,
    .SetParamDeflicker    = MI_VENC_Wrapper_SetParamDeflicker,
    .GetResolution        = MI_VENC_Wrapper_GetResolution,
    .GetNextFrameAttr     = MI_VENC_Wrapper_GetNextFrameAttr,
    .SetDevMaxRes         = MI_VENC_Wrapper_SetDevMaxRes,
    .DevPreReset          = MI_VENC_Wrapper_DevPreReset,
    .DevReset             = MI_VENC_Wrapper_DevReset,
    .SetParamDumpBuffer   = MI_VENC_Wrapper_SetParamDumpBuffer,
    .SetParamScalinglist  = MI_VENC_Wrapper_SetParamScalinglist,
    .SetHskMode           = MI_VENC_Wrapper_SetHskMode,
    .SetCompRatio         = MI_VENC_Wrapper_SetCompRatio,
    .GetHalDefaultParams  = MI_VENC_Wrapper_GetHalDefaultParam,
};

static MI_VENC_DRVCFG_HalDevCb_t g_stJpeHalDevCb = {
    .CreateDevice         = MI_JPE_Wrapper_CreateDevice,
    .DestroyDevice        = MI_JPE_Wrapper_DestroyDevice,
    .Suspend              = MI_JPE_Wrapper_Suspend,
    .Resume               = MI_JPE_Wrapper_Resume,
    .CreateInstance       = MI_JPE_Wrapper_CreateInstance,
    .DestroyInstance      = MI_JPE_Wrapper_DestroyInstance,
    .EncodeOneFrame       = MI_JPE_Wrapper_EncodeOneFrame,
    .EncodeDone           = MI_JPE_Wrapper_EncodeFrameDone,
    .EncodeCancel         = MI_JPE_Wrapper_EncodeCancel,
    .EncodeAddOutBuff     = MI_JPE_Wrapper_EncodeAddOutBuff,
    .CheckInstanceStatus  = MI_JPE_Wrapper_CheckInstanceStatus,
    .BarrierOneFrame      = MI_JPE_Wrapper_BarrierOneFrame,
    .ReleaseFrame         = MI_JPE_Wrapper_ReleaseFrame,
    .QueryBufSize         = MI_JPE_Wrapper_QueryBufSize,
    .SetDevMmaCb          = MI_JPE_Wrapper_SetDevMmaCb,
    .SetDevIsrCb          = MI_JPE_Wrapper_SetDevIsrCb,
    .SetDevClk            = MI_JPE_Wrapper_SetDevClk,
    .GetDevCmdqBufLen     = MI_JPE_Wrapper_GetDevCmdqBufLen,
    .StreamOn             = MI_JPE_Wrapper_StreamOn,
    .StreamOff            = MI_JPE_Wrapper_StreamOff,
    .SetResolution        = MI_JPE_Wrapper_SetResolution,
    .SetCrop              = MI_JPE_Wrapper_SetCrop,
    .SetFrameConfig       = MI_JPE_Wrapper_SetFrameConfig,
    .SetInputCompressMode = MI_JPE_Wrapper_SetInputCompressMode,
    .SetUserData          = MI_JPE_Wrapper_SetUserData,
    .GetResolution        = MI_JPE_Wrapper_GetResolution,
    .DevReset             = MI_JPE_Wrapper_DevReset,
    .SetJpeParamRc        = MI_JPE_Wrapper_SetParamRc,
    .SetRestartInterval   = MI_JPE_Wrapper_SetRestartInterval,
};

void *MI_VENC_DRVCFG_GetMiDeviceConfigHandle(mi_venc_DevId_e eDevId)
{
    return &g_astDevConfig[eDevId];
}

void *MI_VENC_DRVCFG_GetHalDevCb(mi_venc_DevId_e eDevId)
{
    return eDevId == E_MI_VENC_DEV_ID_H26X ? &g_stVencHalDevCb : &g_stJpeHalDevCb;
}

static MS_S32 _MI_VENC_DRVCFG_MiSysAlloc(void *pMmaHandle, MI_U32 u32ChnId, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    if (!pMmaHandle)
    {
        DBG_ERR(244, "Mma handle is null\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    return g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pMmaHandle, u32ChnId, pu8MMAHeapName, pu8Name, u32Size, phyAddr, FALSE);
}

static MS_S32 _MI_VENC_DRVCFG_MiSysFree(void *pMmaHandle, MI_U32 u32ChnId, MS_PHYADDR phyAddr)
{
    if (!pMmaHandle)
    {
        DBG_ERR(257, "Mma handle is null\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    return g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pMmaHandle, u32ChnId, phyAddr);
}

static void *_MI_VENC_DRVCFG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return g_mi_sys_internal_apis.mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

MI_S32 _MI_VENC_DRVCFG_VencCodecIsrHandle(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_IMPL_Status_t *pstStatus)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_AddOutBuf_t addOutBuf;
    MI_VENC_CORE_ChnRes_t *  pstChnRes;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo = pstStatus->pstTaskInfo;
    MI_U32                   u32TempBufSize;

    if (!pstTaskInfo)
    {
        DBG_ERR(280, "Task Null Irq:%d\n", pstStatus->eIrqSts);
        return -1;
    }
    u32TempBufSize = pstTaskInfo->stNextFreeSpace.u32Length;
    pstChnRes      = pstTaskInfo->pstChnRes;
    if (!pstTaskInfo->bUsed)
    {
        DBG_ERR(288, "Dev%d Chn%d Task Invalid Irq:%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstStatus->eIrqSts);
        return -1;
    }
    CamOsTimerModify(&pstChnRes->monitor_timer, 60);
    if (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN || pstStatus->eIrqSts == E_MI_VENC_IMPL_SLICE_DONE)
    {
        if (MI_VENC_DEBUG_IsDumpOut(pstDevRes->u32DevId, pstChnRes->u32ChnId) && pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE
            && !pstDevRes->bBspRingEnable)
        {
            MI_VENC_CORE_BufFullRecord_t *pstRecord = CamOsMemAllocAtomic(sizeof(MI_VENC_CORE_BufFullRecord_t));

            if (pstRecord)
            {
                pstRecord->VA_In_Kernel = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
                pstRecord->u32Length    = pstTaskInfo->stNextFreeSpace.u32Length;
                MI_VENC_DEBUG_AddBufferFullRecord(pstDevRes->u32DevId, pstChnRes->u32ChnId, &pstRecord->list_entry_record_buf_full);
            }
        }
        if (pstDevRes->bBspRingEnable)
        {
            CamOsMemset(&addOutBuf, 0, sizeof(addOutBuf));
            addOutBuf.phyOutBuff     = pstTaskInfo->stNextFreeSpace.PA;
            addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
            s32Ret                   = MI_VENC_DRVCFG_MhalVencEncodeAddOutBuff(pstDevRes->u32DevId, &addOutBuf);
        }
        if (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
        {
            if (pstDevRes->bBspRingEnable)
            {
                if (!pstStatus->phyCurrOutBuf && !pstStatus->u32CurrOutBufSize)
                    MI_VENC_KMSG(327, "ms[%lld] dev%u chn%u CurrOutBufSize: 0x%x RingBaseAddr: 0x%llx PoolSize: 0x%x\n", MI_VENC_BOOT_TIME_MS(),
                             pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstStatus->u32CurrOutBufSize, pstTaskInfo->stOutputEsRringBuf.u64phyAddress,
                             pstTaskInfo->stOutputEsRringBuf.u32Size);
                if (pstStatus->phyCurrOutBuf
                    && (pstStatus->phyCurrOutBuf < pstTaskInfo->stOutputEsRringBuf.u64phyAddress
                        || pstStatus->phyCurrOutBuf >= pstTaskInfo->stOutputEsRringBuf.u64phyAddress + pstTaskInfo->stOutputEsRringBuf.u32Size))
                    DBG_WRN(334, "dev%u chn%u CurrOutBufSize: 0x%x RingBaseAddr: 0x%llx PoolSize: 0x%x\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstStatus->u32CurrOutBufSize, pstTaskInfo->stOutputEsRringBuf.u64phyAddress,
                            pstTaskInfo->stOutputEsRringBuf.u32Size);
                if (s32Ret == MI_SUCCESS)
                {
                    pstTaskInfo->bFakeBufferFull = TRUE;
                    MI_VENC_INFO(343, "ms[%lld] dev%u chn%u TaskInfo 0x%px FakeBufferFull CurrOutBuf 0x%llx CurrOutBufSize 0x%x\n", MI_VENC_BOOT_TIME_MS(),
                             pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, pstStatus->phyCurrOutBuf, pstStatus->u32CurrOutBufSize);
                }
                else
                {
                    CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
                    if (pstTaskInfo->bFakeBufferFull && !CAM_OS_LIST_EMPTY(&pstTaskInfo->list_entry_record_of_bsp_ring))
                    {
                        struct CamOsListHead_t *       pstListTail = pstTaskInfo->list_entry_record_of_bsp_ring.pPrev;
                        MI_VENC_CORE_BspRingRecord_t *pstRecord   = CAM_OS_LIST_ENTRY(pstListTail, MI_VENC_CORE_BspRingRecord_t, record_for_bsp_ring);

                        MI_VENC_INFO(358, "ms[%lld] dev%u chn%u TaskInfo 0x%px Delete Record[0x%llx 0x%x]\n", MI_VENC_BOOT_TIME_MS(),
                                 pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, pstRecord->stFreeSpace.PA,
                                 pstRecord->stFreeSpace.u32Length);
                        _CAM_OS_LIST_DEL(pstListTail->pPrev, pstListTail->pNext);
                        CamOsMemRelease(pstRecord);
                    }
                    CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
                    pstChnRes->u32BufFullIsrCnt++;
                    pstTaskInfo->eBufState       = E_MI_VENC_BUFSTATE_BUF_FULL;
                    pstTaskInfo->bFakeBufferFull = FALSE;
                    MI_VENC_INFO(367, "ms[%lld] dev%u chn%u TaskInfo 0x%px RealBufferFull %u CurrOutBuf 0x%llx CurrOutBufSize 0x%x\n", MI_VENC_BOOT_TIME_MS(),
                             pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, pstChnRes->u32BufFullIsrCnt, pstStatus->phyCurrOutBuf,
                             pstStatus->u32CurrOutBufSize);
                    return s32Ret;
                }
            }
            else
            {
                if (pstTaskInfo->stNextFreeSpace.u32Length > pstStatus->u32CurrOutBufSize)
                {
                    if (pstStatus->u32CurrOutBufSize == 0)
                    {
                        DBG_ERR(385, "dev%u chn%u stNextFreeSpace.u32Length:0x%x > engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->pstDevRes->u32DevId,
                                pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length, pstStatus->u32CurrOutBufSize);
                        goto ACCUMULATE;
                    }
                    goto RECORD_DONE;
                }
                if (pstTaskInfo->stNextFreeSpace.u32Length < pstStatus->u32CurrOutBufSize)
                    DBG_ERR(397, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length, pstStatus->u32CurrOutBufSize);
                else
                    pstChnRes->u32BufFullIsrCnt++;
                goto ACCUMULATE;
            }
        }
        if (pstDevRes->bBspRingEnable)
        {
            if (pstStatus->eIrqSts != E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
            {
                pstChnRes->u32SliceDoneIsrCnt++;
                pstTaskInfo->bFakeBufferFull = FALSE;
            }
            MI_VENC_CORE_JpeRecordBspRingInfo(pstChnRes, pstTaskInfo, NULL, pstStatus, TRUE, FALSE);
        }
        else if (pstTaskInfo->stNextFreeSpace.u32Length < pstStatus->u32CurrOutBufSize)
        {
            DBG_ERR(427, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->pstDevRes->u32DevId,
                    pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length, pstStatus->u32CurrOutBufSize);
        }
        pstChnRes->u32SliceDoneIsrCnt++;
        if (pstStatus->u32CurrOutBufSize == 0)
        {
            MI_VENC_KMSG(444, "ms[%lld] warning hw bug led to current encoder size is 0!!!\n", MI_VENC_BOOT_TIME_MS());
            goto ADD_BUFFER;
        }
        pstTaskInfo->stNextFreeSpace.u32Length = pstStatus->u32CurrOutBufSize;
    ACCUMULATE:
        if (pstDevRes->bBspRingEnable)
        {
            pstTaskInfo->u32HasEncodeSize += pstStatus->u32CurrOutBufSize;
            return MI_SUCCESS;
        }
    RECORD_DONE:
        pstTaskInfo->u32HasEncodeSize += pstTaskInfo->stNextFreeSpace.u32Length;
        if (pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            MI_U64 u64CurrentPtsUs = 0;

            pstTaskInfo->stNextFreeSpace.bEndOfStream = 0;
            if (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_FULL;
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64CurrentPtsUs);
            pstTaskInfo->stNextFreeSpace.u64Pts = pstTaskInfo->stNextFreeSpace.u64Pts == (MI_U64)-1 ? u64CurrentPtsUs : pstTaskInfo->stNextFreeSpace.u64Pts;
            if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
            {
                pstTaskInfo->stNextFreeSpace.u8PicQP = pstStatus->u8PicQp;
                if (pstTaskInfo->bOutputEs)
                    s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_AppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, TRUE, FALSE,
                                                                                               &pstTaskInfo->stNextFreeSpace);
            }
            else
            {
                s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_AppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, TRUE, FALSE,
                                                                                           &pstTaskInfo->stNextFreeSpace);
            }
            if (s32Ret != MI_SUCCESS)
                DBG_ERR(491, "dev%u chn%u AppendTailRecord err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            if (pstStatus->eIrqSts == E_MI_VENC_IMPL_SLICE_DONE)
                MI_VENC_CORE_SetPollState(pstDevRes->u32DevId, pstChnRes->u32ChnId);
            s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_EnsureTailSpaceInISR(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace,
                                                                                &pstTaskInfo->stNextFreeSpace, TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_OVERRIDE;
                MI_VENC_INFO(511, "ms[%lld] dev%u chn%u drop frame due to output buffer full err:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                         pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            }
            MI_VENC_DEBUG_ShowOutInfo(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
        if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
            pstTaskInfo->stNextFreeSpace.u32Length = u32TempBufSize;
    ADD_BUFFER:
        CamOsMemset(&addOutBuf, 0, sizeof(addOutBuf));
        addOutBuf.phyOutBuff     = pstTaskInfo->stNextFreeSpace.PA;
        addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
        MI_VENC_INFO(533, "ms[%lld] dev%u chn%u phyOutBuff:0x%llx u32OutBuffSize:0x%x\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, addOutBuf.phyOutBuff, addOutBuf.u32OutBuffSize);
        MI_VENC_DRVCFG_MhalVencEncodeAddOutBuff(pstDevRes->u32DevId, &addOutBuf);
        return s32Ret;
    }
    DBG_ERR(539, "dev%u status[%u]!\n", pstDevRes->u32DevId, pstStatus->eIrqSts);
    return MI_SUCCESS;
}

static void _MI_VENC_DRVCFG_VCodecIsr(int s32Irq, MI_VENC_IMPL_Status_t *pstStatus)
{
    MI_S32                   s32Ret;
    MI_VENC_CORE_ChnRes_t *  pstChnRes;
    MI_VENC_CORE_DevRes_t *  pstDevRes = MI_VENC_CORE_GetDevResByHalDev(pstStatus->phDev);
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo;

    if (!pstDevRes)
    {
        DBG_ERR(557, "cannot find dev\n");
        MI_SYS_Proc_BugOn(558);
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, 0, E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR);
    pstDevRes->u32IsrCnt++;
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && pstDevRes->bWaitBigReset == TRUE)
    {
        pstDevRes->u32DuringJpeResetIsrCnt++;
        return;
    }
    pstTaskInfo = pstStatus->pstTaskInfo;
    switch (pstStatus->eIrqSts)
    {
        case E_MI_VENC_IMPL_FRM_DONE:
            pstDevRes->u32FrmDoneIsrCnt++;
            break;
        case E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN:
            _MI_VENC_DRVCFG_VencCodecIsrHandle(pstDevRes, pstStatus);
            pstDevRes->u32BufFullIsrCnt++;
            break;
        case E_MI_VENC_IMPL_SLICE_DONE:
            _MI_VENC_DRVCFG_VencCodecIsrHandle(pstDevRes, pstStatus);
            pstDevRes->u32SliceDoneIsrCnt++;
            break;
        case E_MI_VENC_IMPL_RING_FULL:
            pstDevRes->u32RingFullIsrCnt++;
            if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
                pstDevRes->bRingOverflowForSubStream = TRUE;
            break;
        case E_MI_VENC_IMPL_RE_ENCODE:
            if (!pstTaskInfo)
                MI_SYS_Proc_BugOn(600);
            pstChnRes = pstTaskInfo->pstChnRes;
            if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
            {
                CamOsTimerModify(&pstChnRes->monitor_timer, 60);
                if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_DROP)
                {
                    s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, TRUE, TRUE);
                    if (s32Ret != MI_SUCCESS)
                        DBG_ERR(612, "dev%u chn%u CannelTailRecord ret=%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                }
                pstTaskInfo->eBufState        = E_MI_VENC_BUFSTATE_ENCODE;
                pstTaskInfo->u32HasEncodeSize = 0;
            }
            else
            {
                DBG_ERR(622, "reencode in jpeg mode, dev%u chn%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            }
            pstChnRes->u32ReEncIsrCnt++;
            pstDevRes->u32ReEncIsrCnt++;
            break;
        case E_MI_VENC_IMPL_HW_TIMEOUT:
            pstDevRes->u32SmallResetCount++;
            pstDevRes->u32HwTimeoutIsrCnt++;
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
            break;
        default:
            pstDevRes->u32OtherIsrCnt++;
            break;
    }
    if ((MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && pstStatus->eIrqSts == E_MI_VENC_IMPL_RING_FULL) || pstStatus->eIrqSts == E_MI_VENC_IMPL_HW_TIMEOUT
        || (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN && pstTaskInfo && pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL))
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupForceCheck(pstDevRes->hMiDev, 0, -1);
    else
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, -1, FALSE);
    g_mi_sys_internal_apis.mi_sys_GetCurPts(&pstDevRes->last_wakeup_event_US);
}

static void _MI_VENC_DRVCFG_MiSysUnMap(void *pVirtAddr)
{
    if (pVirtAddr)
    {
        g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
    }
    else
    {
        DBG_ERR(663, "unmap null address\n");
        CamOsCallStack();
    }
}

static MS_S32 _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MI_U32 u32MmaSize)
{
    mi_venc_DevId_e        eDevId    = E_MI_VENC_DEV_ID_H26X;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(eDevId);

    if (!pstDevRes)
    {
        DBG_ERR(679, "dev%u is not created.\n", eDevId);
        return MI_ERR_VENC_UNEXIST;
    }
    return g_mi_sys_internal_apis.mi_sys_GetModuleMMaHeapName(pstDevRes->hMiDev, pu8MmaHeapName, u32BufferSize, u32MmaSize);
}

MS_S32 MI_VENC_DRVCFG_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    MS_U32 u32Addr = (MS_U32)pVirtAddr & ~(CamOsGetCacheLineSize() - 1);
    MS_U32 u32Len  = ((MS_U32)pVirtAddr + u32Size + CamOsGetCacheLineSize() - 1 - u32Addr) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize();

    if (!pVirtAddr)
        MI_SYS_Proc_BugOn(691);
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
        DBG_ERR(712, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (pstHalDevCb->EncodeDone)
    {
        s32Ret = pstHalDevCb->EncodeDone(pstChnRes->hInst, pstEncRet);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(721, "err:0x%x\n", s32Ret);
    }
    pstTaskInfo = MI_VENC_CORE_GetFirstTaskInfo(pstChnRes);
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
        DBG_ERR(754, "%s null ptr\n", "pstChnRes");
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
        DBG_ERR(779, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    hHalDev     = pstDevRes->hHalDev;
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (!hHalDev)
        hHalDev = &g_astDevConfig[VeDev];
    if (pstHalDevCb->EncodeAddOutBuff)
        s32Ret = pstHalDevCb->EncodeAddOutBuff(hHalDev, pstAddOutBuf);
    return s32Ret;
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
