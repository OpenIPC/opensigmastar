#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_wrapper.h"
#include "mi_jpe_wrapper.h"
#include "venc_macros.h"

static MI_VENC_DRVCFG_HalDevCb_t g_stVencHalDevCb = {
    .CreateDevice         = MI_VENC_WRAPPER_CreateDevice,
    .DestroyDevice        = MI_VENC_WRAPPER_DestroyDevice,
    .Suspend              = MI_VENC_WRAPPER_Suspend,
    .Resume               = MI_VENC_WRAPPER_Resume,
    .CreateInstance       = MI_VENC_WRAPPER_CreateInstance,
    .DestroyInstance      = MI_VENC_WRAPPER_DestoryInstance,
    .EncodeOneFrame       = MI_VENC_WRAPPER_EncodeOneFrame,
    .EncodeDone           = MI_VENC_WRAPPER_EncodeFrameDone,
    .EncodeAddOutBuff     = MI_VENC_WRAPPER_EncodeAddOutBuff,
    .CheckInstanceStatus  = MI_VENC_WRAPPER_CheckInstanceStatus,
    .ReleaseFrame         = MI_VENC_WRAPPER_ReleaseFrame,
    .ResumeBspWritePtr    = MI_VENC_WRAPPER_ResumeBspWritePtr,
    .SetDevMmaCb          = MI_VENC_WRAPPER_SetDevMmaCb,
    .SetRgnSize           = MI_VENC_WRAPPER_SetRgnSize,
    .SetDevIsrCb          = MI_VENC_WRAPPER_SetDevIsrCb,
    .SetDevClk            = MI_VENC_WRAPPER_SetDevClk,
    .GetDevCmdqBufLen     = MI_VENC_WRAPPER_GetDevCmdqBufLen,
    .StreamOn             = MI_VENC_WRAPPER_StreamOn,
    .StreamOff            = MI_VENC_WRAPPER_StreamOff,
    .GetEncTask           = MI_VENC_WRAPPER_GetEncTask,
    .GetRgnBufAddr        = MI_VENC_WRAPPER_GetRgnBufAddr,
    .SetResolution        = MI_VENC_WRAPPER_SetResolution,
    .SetProfile           = MI_VENC_WRAPPER_SetProfile,
    .SetCrop              = MI_VENC_WRAPPER_SetCrop,
    .SetTrans             = MI_VENC_WRAPPER_SetTrans,
    .SetDblk              = MI_VENC_WRAPPER_SetDblk,
    .SetVui               = MI_VENC_WRAPPER_SetVui,
    .SetParamRef          = MI_VENC_WRAPPER_SetParamRef,
    .SetSplitCtl          = MI_VENC_WRAPPER_SetSplitCtl,
    .SetVencParamRc       = MI_VENC_WRAPPER_SetParamRc,
    .SetParamRcAdvance    = MI_VENC_WRAPPER_SetParamRcAdvance,
    .SetInputMode         = MI_VENC_WRAPPER_SetInputMode,
    .SetRealTimeFps       = MI_VENC_WRAPPER_SetRealTimeFps,
    .SetRecRefRing        = MI_VENC_WRAPPER_SetRecRefRing,
    .SetIntraRefresh      = MI_VENC_WRAPPER_SetIntraRefresh,
    .SetFrameConfig       = MI_VENC_WRAPPER_SetFrameConfig,
    .SetInputCompressMode = MI_VENC_WRAPPER_SetInputCompressMode,
    .SetUserData          = MI_VENC_WRAPPER_SetUserData,
    .SetBindNextInst      = MI_VENC_WRAPPER_SetBindNextInst,
    .SetBindNextInst2     = MI_VENC_WRAPPER_SetBindNextInst2,
    .SetParamDeflicker    = MI_VENC_WRAPPER_SetParamDeflicker,
    .GetResolution        = MI_VENC_WRAPPER_GetResolution,
    .GetNextFrameAttr     = MI_VENC_WRAPPER_GetNextFrameAttr,
    .SetDevMaxRes         = MI_VENC_WRAPPER_SetDevMaxRes,
    .DevPreReset          = MI_VENC_WRAPPER_DevPreReset,
    .DevReset             = MI_VENC_WRAPPER_DevReset,
    .SetParamDumpBuffer   = MI_VENC_WRAPPER_SetParamDumpBuffer,
    .SetParamScalinglist  = MI_VENC_WRAPPER_SetParamScalinglist,
    .SetHskMode           = MI_VENC_WRAPPER_SetHskMode,
    .SetCompRatio         = MI_VENC_WRAPPER_SetCompRatio,
    .GetHalDefaultParams  = MI_VENC_WRAPPER_GetHalDefaultParam,
};

static MI_VENC_DRVCFG_HalDevCb_t g_stJpeHalDevCb = {
    .CreateDevice         = MI_JPE_WRAPPER_CreateDevice,
    .DestroyDevice        = MI_JPE_WRAPPER_DestroyDevice,
    .Suspend              = MI_JPE_WRAPPER_Suspend,
    .Resume               = MI_JPE_WRAPPER_Resume,
    .CreateInstance       = MI_JPE_WRAPPER_CreateInstance,
    .DestroyInstance      = MI_JPE_WRAPPER_DestroyInstance,
    .EncodeOneFrame       = MI_JPE_WRAPPER_EncodeOneFrame,
    .EncodeDone           = MI_JPE_WRAPPER_EncodeFrameDone,
    .EncodeCancel         = MI_JPE_WRAPPER_EncodeCancel,
    .EncodeAddOutBuff     = MI_JPE_WRAPPER_EncodeAddOutBuff,
    .CheckInstanceStatus  = MI_JPE_WRAPPER_CheckInstanceStatus,
    .BarrierOneFrame      = MI_JPE_WRAPPER_BarrierOneFrame,
    .ReleaseFrame         = MI_JPE_WRAPPER_ReleaseFrame,
    .QueryBufSize         = MI_JPE_WRAPPER_QueryBufSize,
    .SetDevMmaCb          = MI_JPE_WRAPPER_SetDevMmaCb,
    .SetDevIsrCb          = MI_JPE_WRAPPER_SetDevIsrCb,
    .SetDevClk            = MI_JPE_WRAPPER_SetDevClk,
    .ForcePower           = MI_JPE_WRAPPER_ForcePower,
    .GetDevCmdqBufLen     = MI_JPE_WRAPPER_GetDevCmdqBufLen,
    .StreamOn             = MI_JPE_WRAPPER_StreamOn,
    .StreamOff            = MI_JPE_WRAPPER_StreamOff,
    .SetResolution        = MI_JPE_WRAPPER_SetResolution,
    .SetCrop              = MI_JPE_WRAPPER_SetCrop,
    .SetFrameConfig       = MI_JPE_WRAPPER_SetFrameConfig,
    .SetRoiCfg            = MI_JPE_WRAPPER_SetJpeRoi,
    .SetInputCompressMode = MI_JPE_WRAPPER_SetInputCompressMode,
    .SetUserData          = MI_JPE_WRAPPER_SetUserData,
    .GetResolution        = MI_JPE_WRAPPER_GetResolution,
    .DevReset             = MI_JPE_WRAPPER_DevReset,
    .SetIfbc              = MI_JPE_WRAPPER_SetJpeIfbc,
    .SetJpeParamRc        = MI_JPE_WRAPPER_SetParamRc,
    .SetRestartInterval   = MI_JPE_WRAPPER_SetRestartInterval,
};

static void _MI_VENC_DRVCFG_VCodecIsr(int s32Irq, MI_VENC_IMPL_Status_t *pstStatus);
static MS_S32 _MI_VENC_DRVCFG_MiSysAlloc(void *pMmaHandle, MI_U32 u32ChnId, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _MI_VENC_DRVCFG_MiSysFree(void *pMmaHandle, MI_U32 u32ChnId, MS_PHYADDR phyAddr);
static void *_MI_VENC_DRVCFG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static void _MI_VENC_DRVCFG_MiSysUnMap(void *pVirtAddr);
static MS_S32 _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName0(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MI_U32 u32MmaSize);
static MS_S32 _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName1(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MI_U32 u32MmaSize);
static MS_S32 _MI_VENC_DRVCFG_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable);

static MI_VENC_DRVCFG_DevConfig_t g_astMiDeviceConfig[E_MI_VENC_DEV_ID_MAX] = {
    [E_MI_VENC_DEV_ID_H26X] =
        {
            .u32MhalDevId     = 0,
            .IsrCB            = _MI_VENC_DRVCFG_VCodecIsr,
            .AllocMma         = _MI_VENC_DRVCFG_MiSysAlloc,
            .FreeMma          = _MI_VENC_DRVCFG_MiSysFree,
            .Map              = _MI_VENC_DRVCFG_MiSysMap,
            .Unmap            = _MI_VENC_DRVCFG_MiSysUnMap,
            .Flush            = MI_VENC_DRVCFG_MiSysVFlushInvCache,
            .GetMMaHeapName   = _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName0,
            .SetMiuProtectMMa = _MI_VENC_DRVCFG_MiSysSetMiuProtectMMa,
        },
    [E_MI_VENC_DEV_ID_H26X_1] =
        {
            .u32MhalDevId     = 1,
            .IsrCB            = _MI_VENC_DRVCFG_VCodecIsr,
            .AllocMma         = _MI_VENC_DRVCFG_MiSysAlloc,
            .FreeMma          = _MI_VENC_DRVCFG_MiSysFree,
            .Map              = _MI_VENC_DRVCFG_MiSysMap,
            .Unmap            = _MI_VENC_DRVCFG_MiSysUnMap,
            .Flush            = MI_VENC_DRVCFG_MiSysVFlushInvCache,
            .GetMMaHeapName   = _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName1,
            .SetMiuProtectMMa = _MI_VENC_DRVCFG_MiSysSetMiuProtectMMa,
        },
    [E_MI_VENC_DEV_ID_JPEG] =
        {
            .u32MhalDevId     = 0,
            .IsrCB            = _MI_VENC_DRVCFG_VCodecIsr,
            .AllocMma         = _MI_VENC_DRVCFG_MiSysAlloc,
            .FreeMma          = _MI_VENC_DRVCFG_MiSysFree,
            .Map              = _MI_VENC_DRVCFG_MiSysMap,
            .Unmap            = _MI_VENC_DRVCFG_MiSysUnMap,
            .Flush            = MI_VENC_DRVCFG_MiSysVFlushInvCache,
        },
};

void *MI_VENC_DRVCFG_GetMiDeviceConfigHandle(mi_venc_DevId_e eDevId)
{
    return &g_astMiDeviceConfig[eDevId];
}

void *MI_VENC_DRVCFG_GetHalDevCb(mi_venc_DevId_e eDevId)
{
    return eDevId <= E_MI_VENC_DEV_ID_H26X_MAX ? &g_stVencHalDevCb : &g_stJpeHalDevCb;
}

static MS_S32 _MI_VENC_DRVCFG_MiSysAlloc(void *pMmaHandle, MI_U32 u32ChnId, MS_U8 *pu8MMAHeapName, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    if (!pMmaHandle)
    {
        DBG_ERR(332, "Mma handle is null\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    return g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(pMmaHandle, u32ChnId, pu8MMAHeapName, pu8Name, u32Size, phyAddr, FALSE);
}

static MS_S32 _MI_VENC_DRVCFG_MiSysFree(void *pMmaHandle, MI_U32 u32ChnId, MS_PHYADDR phyAddr)
{
    if (!pMmaHandle)
    {
        DBG_ERR(344, "Mma handle is null\n");
        return MI_ERR_VENC_NULL_PTR;
    }
    return g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pMmaHandle, u32ChnId, phyAddr);
}

static void *_MI_VENC_DRVCFG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return g_miSysInternalApis.mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static MI_S32 _MI_VENC_DRVCFG_IsrHandleHWPending(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_IMPL_Status_t *pstStatus)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_AddOutBuf_t addOutBuf;
    MI_VENC_CORE_ChnRes_t *  pstChnRes;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo = pstStatus->pstTaskInfo;
    MI_U32                   u32TempBufSize;

    if (!pstTaskInfo)
    {
        DBG_ERR(367, "Task Null Irq:%d\n", pstStatus->eIrqSts);
        return -1;
    }
    u32TempBufSize = pstTaskInfo->stNextFreeSpace.u32Length;
    pstChnRes      = pstTaskInfo->pstChnRes;
    if (!pstTaskInfo->bUsed)
    {
        DBG_ERR(375, "Dev%d Chn%d Task Invalid Irq:%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstStatus->eIrqSts);
        return -1;
    }
    CamOsTimerModify(&pstChnRes->monitor_timer, 60);
    if (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN || pstStatus->eIrqSts == E_MI_VENC_IMPL_SLICE_DONE)
    {
        MI_BOOL bSliceDone = pstStatus->eIrqSts == E_MI_VENC_IMPL_SLICE_DONE;

        if (MI_VENC_DEBUG_IsDumpOut(pstDevRes->u32DevId, pstChnRes->u32ChnId) && pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE
            && !pstDevRes->bBspRingEnable)
        {
            MI_VENC_CORE_BufFullRecord_t *pstRecord = CamOsMemAllocAtomic(sizeof(MI_VENC_CORE_BufFullRecord_t));

            if (!pstRecord)
            {
                DBG_ERR(393, "dev%u chn%u alloc mem fail!\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            }
            else
            {
                pstRecord->VA_In_Kernel = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
                pstRecord->u32Length    = pstTaskInfo->stNextFreeSpace.u32Length;
                MI_VENC_DEBUG_AddBufferFullRecord(pstDevRes->u32DevId, pstChnRes->u32ChnId, &pstRecord->list_entry_record_buf_full);
            }
        }
        if (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
        {
            if (pstDevRes->bBspRingEnable)
            {
                if (!pstStatus->phyCurrOutBuf && !pstStatus->u32CurrOutBufSize)
                    MI_VENC_KMSG(412, "ms[%lld] dev%u chn%u CurrOutBufSize: 0x%x RingBaseAddr: 0x%llx PoolSize: 0x%x\n", MI_VENC_BOOT_TIME_MS(),
                             pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstStatus->u32CurrOutBufSize, pstTaskInfo->stOutputEsRringBuf.u64phyAddress,
                             pstTaskInfo->stOutputEsRringBuf.u32Size);
                if (pstStatus->phyCurrOutBuf
                    && (pstStatus->phyCurrOutBuf < pstTaskInfo->stOutputEsRringBuf.u64phyAddress
                        || pstStatus->phyCurrOutBuf >= pstTaskInfo->stOutputEsRringBuf.u64phyAddress + pstTaskInfo->stOutputEsRringBuf.u32Size))
                    DBG_WRN(422, "dev%u chn%u CurrOutBufSize: 0x%x RingBaseAddr: 0x%llx PoolSize: 0x%x\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstStatus->u32CurrOutBufSize, pstTaskInfo->stOutputEsRringBuf.u64phyAddress,
                            pstTaskInfo->stOutputEsRringBuf.u32Size);
                pstChnRes->u32BufFullIsrCnt++;
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_FULL;
                MI_VENC_INFO(429, "ms[%lld] dev%u chn%u TaskInfo 0x%px RealBufferFull %u CurrOutBuf 0x%llx CurrOutBufSize 0x%x\n", MI_VENC_BOOT_TIME_MS(),
                         pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, pstChnRes->u32BufFullIsrCnt, pstStatus->phyCurrOutBuf,
                         pstStatus->u32CurrOutBufSize);
                return s32Ret;
            }
            else
            {
                if (pstTaskInfo->stNextFreeSpace.u32Length != pstStatus->u32CurrOutBufSize)
                    DBG_ERR(441, "dev%u chn%u stNextFreeSpace.u32Length:0x%x != engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->pstDevRes->u32DevId,
                            pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length, pstStatus->u32CurrOutBufSize);
                else
                    pstChnRes->u32BufFullIsrCnt++;
            }
        }
        else
        {
            if (pstDevRes->bBspRingEnable)
            {
                CamOsMemset(&addOutBuf, 0, sizeof(addOutBuf));
                addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
                addOutBuf.phyOutBuff     = pstTaskInfo->stNextFreeSpace.PA;
                s32Ret                   = MI_VENC_DRVCFG_MhalVencEncodeAddOutBuff(pstDevRes->u32DevId, &addOutBuf);
                MI_VENC_CORE_RecordBspRingInfo(pstChnRes, pstTaskInfo, NULL, pstStatus, TRUE, bSliceDone, FALSE);
            }
            else if (pstTaskInfo->stNextFreeSpace.u32Length < pstStatus->u32CurrOutBufSize)
            {
                DBG_ERR(469, "dev%u chn%u stNextFreeSpace.u32Length:0x%x < engStatus.u32CurrOutBufSize:0x%x\n", pstChnRes->pstDevRes->u32DevId,
                        pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.u32Length, pstStatus->u32CurrOutBufSize);
            }
            pstChnRes->u32SliceDoneIsrCnt++;
            if (pstTaskInfo->u64Pts == (MI_U64)-1)
                g_miSysInternalApis.mi_sys_GetCurPts(&pstTaskInfo->u64Pts);
            if (pstStatus->u32CurrOutBufSize)
            {
                pstTaskInfo->stNextFreeSpace.u32Length = pstStatus->u32CurrOutBufSize;
                pstTaskInfo->stNextFreeSpace.u64Pts    = pstTaskInfo->u64Pts;
                pstTaskInfo->stNextFreeSpace.u64ExtFlags &= ~(MI_U64)0x81;
                pstTaskInfo->stNextFreeSpace.u64ExtFlags |= 0x80;
            }
            else
            {
                MI_VENC_KMSG(494, "ms[%lld] warning led to current encoder size is 0!!!\n", MI_VENC_BOOT_TIME_MS());
                goto APPEND_BUFFER;
            }
        }
        if (pstDevRes->bBspRingEnable)
        {
            pstTaskInfo->u32HasEncodeSize += pstStatus->u32CurrOutBufSize;
            if (pstStatus->eIrqSts == E_MI_VENC_IMPL_SLICE_DONE)
                MI_VENC_CORE_SetPollState(pstDevRes->u32DevId, pstChnRes->u32ChnId);
            return MI_SUCCESS;
        }
        pstTaskInfo->u32HasEncodeSize += pstTaskInfo->stNextFreeSpace.u32Length;
        if (pstTaskInfo->eBufState != E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
        {
            MI_U64 u64CurrentPtsUs = 0;

            pstTaskInfo->stNextFreeSpace.bEndOfStream = 0;
            if (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN)
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_FULL;
            g_miSysInternalApis.mi_sys_GetCurPts(&u64CurrentPtsUs);
            pstTaskInfo->stNextFreeSpace.u64Pts        = pstTaskInfo->stNextFreeSpace.u64Pts == (MI_U64)-1 ? u64CurrentPtsUs : pstTaskInfo->stNextFreeSpace.u64Pts;
            pstTaskInfo->stNextFreeSpace.u8PicQP       = pstStatus->u8PicQp;
            pstTaskInfo->stNextFreeSpace.eRecordStatus = E_MI_SYS_RECORDSTATUS_NORMAL;
            if (pstTaskInfo->bOutputEs)
                s32Ret = g_miSysInternalApis.mi_sys_RingPoolAppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, TRUE, FALSE, bSliceDone,
                                                                                           &pstTaskInfo->stNextFreeSpace);
            if (s32Ret != MI_SUCCESS)
                DBG_ERR(544, "dev%u chn%u AppendTailRecord err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            if (pstStatus->eIrqSts == E_MI_VENC_IMPL_SLICE_DONE)
                MI_VENC_CORE_SetPollState(pstDevRes->u32DevId, pstChnRes->u32ChnId);
            s32Ret = g_miSysInternalApis.mi_sys_RingPoolEnsureTailSpaceInIsr(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace,
                                                                                &pstTaskInfo->stNextFreeSpace, TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BUF_OVERRIDE;
                MI_VENC_INFO(564, "ms[%lld] dev%u chn%u drop frame due to output buffer full err:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                         pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            }
            MI_VENC_DEBUG_ShowOutInfo(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
        if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
            pstTaskInfo->stNextFreeSpace.u32Length = u32TempBufSize;
    APPEND_BUFFER:
        CamOsMemset(&addOutBuf, 0, sizeof(addOutBuf));
        addOutBuf.u32OutBuffSize = pstTaskInfo->stNextFreeSpace.u32Length;
        addOutBuf.phyOutBuff     = pstTaskInfo->stNextFreeSpace.PA;
        MI_VENC_INFO(586, "ms[%lld] dev%u chn%u phyOutBuff:0x%llx u32OutBuffSize:0x%x\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, addOutBuf.phyOutBuff, addOutBuf.u32OutBuffSize);
        MI_VENC_DRVCFG_MhalVencEncodeAddOutBuff(pstDevRes->u32DevId, &addOutBuf);
        return s32Ret;
    }
    DBG_ERR(592, "dev%u status[%u]!\n", pstDevRes->u32DevId, pstStatus->eIrqSts);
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
        DBG_ERR(610, "cannot find dev\n");
        return;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, 0, E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR);
    pstDevRes->u32IsrCnt++;
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && pstDevRes->bCmdqReset == TRUE)
    {
        pstDevRes->u32DuringJpeResetIsrCnt++;
        return;
    }
    pstTaskInfo = pstStatus->pstTaskInfo;
    switch (pstStatus->eIrqSts)
    {
        case E_MI_VENC_IMPL_FRM_DONE:
            pstDevRes->u32FrmDoneIsrCnt++;
            g_miSysInternalApis.mi_sys_GetCurPts(&pstDevRes->last_wakeup_event_US);
            break;
        case E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN:
            _MI_VENC_DRVCFG_IsrHandleHWPending(pstDevRes, pstStatus);
            pstDevRes->u32BufFullIsrCnt++;
            break;
        case E_MI_VENC_IMPL_SLICE_DONE:
            _MI_VENC_DRVCFG_IsrHandleHWPending(pstDevRes, pstStatus);
            pstDevRes->u32SliceDoneIsrCnt++;
            break;
        case E_MI_VENC_IMPL_BSPOBUF_OVERFLOW:
            if (!pstTaskInfo)
                return;
            if (pstDevRes->bBspRingEnable)
            {
                pstChnRes = pstTaskInfo->pstChnRes;
                pstChnRes->u32BspOverflowIsrCnt++;
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_BSP_OVERFLOW;
            }
            pstDevRes->u32BspOverflowIsrCnt++;
            break;
        case E_MI_VENC_IMPL_RING_FULL:
            pstDevRes->u32RingFullIsrCnt++;
            if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
                pstDevRes->bRingOverflowForSubStream = TRUE;
            break;
        case E_MI_VENC_IMPL_RE_ENCODE:
            if (!pstTaskInfo)
                return;
            pstChnRes = pstTaskInfo->pstChnRes;
            if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
            {
                CamOsTimerModify(&pstChnRes->monitor_timer, 60);
                if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_DROP)
                {
                    s32Ret = g_miSysInternalApis.mi_sys_RingPoolCancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, TRUE, TRUE);
                    if (s32Ret != MI_SUCCESS)
                        DBG_ERR(684, "dev%u chn%u CannelTailRecord ret=%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                }
                pstTaskInfo->eBufState        = E_MI_VENC_BUFSTATE_ENCODE;
                pstTaskInfo->u32HasEncodeSize = 0;
            }
            else
            {
                DBG_ERR(694, "reencode in jpeg mode, dev%u chn%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            }
            pstChnRes->u32ReEncIsrCnt++;
            pstDevRes->u32ReEncIsrCnt++;
            break;
        case E_MI_VENC_IMPL_HW_TIMEOUT:
            pstDevRes->u32HwTimeoutIsrCnt++;
            pstDevRes->u32SmallResetCount++;
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
            break;
        default:
            pstDevRes->u32OtherIsrCnt++;
            break;
    }
    if ((MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && pstStatus->eIrqSts == E_MI_VENC_IMPL_RING_FULL) || pstStatus->eIrqSts == E_MI_VENC_IMPL_HW_TIMEOUT
        || (pstStatus->eIrqSts == E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN && pstTaskInfo && pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL))
        g_miSysInternalApis.mi_sys_NotifyWakeupForceCheck(pstDevRes->hMiDev, 0, -1);
    else
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, -1, FALSE);
}

static void _MI_VENC_DRVCFG_MiSysUnMap(void *pVirtAddr)
{
    if (!pVirtAddr)
    {
        DBG_ERR(738, "unmap null address\n");
        CamOsCallStack();
        return;
    }
    g_miSysInternalApis.mi_sys_UnVmap(pVirtAddr);
}

static MS_S32 _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName(mi_venc_DevId_e eDevId, MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MI_U32 u32MmaSize)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(eDevId);

    if (!pstDevRes)
    {
        DBG_ERR(754, "dev%u is not created.\n", eDevId);
        return MI_ERR_VENC_UNEXIST;
    }
    return g_miSysInternalApis.mi_sys_GetModuleMMaHeapName(pstDevRes->hMiDev, pu8MmaHeapName, u32BufferSize, u32MmaSize);
}

static MS_S32 _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName0(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MI_U32 u32MmaSize)
{
    return _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName(E_MI_VENC_DEV_ID_H26X, pu8MmaHeapName, u32BufferSize, u32MmaSize);
}

static MS_S32 _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName1(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MI_U32 u32MmaSize)
{
    return _MI_VENC_DRVCFG_MiSysGetModuleMMaHeapName(E_MI_VENC_DEV_ID_H26X_1, pu8MmaHeapName, u32BufferSize, u32MmaSize);
}

MS_S32 MI_VENC_DRVCFG_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    MS_U32 u32Addr = (MS_U32)pVirtAddr & ~(CamOsGetCacheLineSize() - 1);
    MS_U32 u32Len  = ((MS_U32)pVirtAddr + u32Size + CamOsGetCacheLineSize() - 1 - u32Addr) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize();

    if (!pVirtAddr)
        MI_SYS_PROC_BugOn(777);
    return g_miSysInternalApis.mi_sys_VFlushInvCache((void *)u32Addr, u32Len);
}

void MI_VENC_DRVCFG_ModParamInit(void)
{
    MI_VENC_WRAPPER_SetModParam();
    MI_JPE_WRAPPER_SetModParam();
}

static MS_S32 _MI_VENC_DRVCFG_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable)
{
    CamOsPrintf("heap_name %s  bEnable=%d \n", pu8MmaHeapName, bEnable);
    return g_miSysInternalApis.mi_sys_SetMiuProtectMma(pu8MmaHeapName, pu32ProtectId, u32ClientIdNum, bEnable);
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
        DBG_ERR(803, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstDevRes)
    {
        DBG_ERR(804, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (pstHalDevCb->EncodeDone)
    {
        s32Ret = pstHalDevCb->EncodeDone(pstChnRes->hInst, pstEncRet);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(813, "err:0x%x\n", s32Ret);
    }
    pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
    if (pstTaskInfo->bOutputEs)
    {
        MI_VENC_UTIL_RecSw(&pstChnRes->stFps1s, 0, pstEncRet->u32OutputBufUsed);
        MI_VENC_UTIL_RecSw(&pstChnRes->stFps10s, 0, pstEncRet->u32OutputBufUsed);
        MI_VENC_UTIL_RecSw(&pstChnRes->stFpsGop, 0, pstEncRet->u32OutputBufUsed);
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
        DBG_ERR(849, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstDevRes)
    {
        DBG_ERR(850, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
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
        DBG_ERR(870, "%s null ptr\n", "pstDevRes");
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

MI_S32 MI_VENC_DRVCFG_SetRcCfgPath(MI_U8 *pu8RcCfgPath)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_VENC_WRAPPER_SetRcCfgPath(pu8RcCfgPath);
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

MS_S32 MI_VENC_DRVCFG_JpeDriverProbe(void)
{
    return MI_JPE_WRAPPER_DriverProbe();
}

MS_S32 MI_VENC_DRVCFG_JpeDriverRemove(void)
{
    return MI_JPE_WRAPPER_DriverRemove();
}
