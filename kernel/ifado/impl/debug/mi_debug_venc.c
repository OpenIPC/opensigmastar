#include "../venc/mi_venc_debug.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"

#define VENC_CHN_NUM 8

static MI_VENC_DEBUG_ModuleParam_t **g_pstVencModDbgParam;

static const char *const g_apszCodec[] = {
    [E_MI_VENC_MODTYPE_H264E] = "H264",
    [E_MI_VENC_MODTYPE_H265E] = "H265",
    [E_MI_VENC_MODTYPE_JPEGE] = "JPEG",
};

static const char *const g_apszRcMode[] = {
    [E_MI_VENC_RC_MODE_H264CBR] = "CBR",      [E_MI_VENC_RC_MODE_H264VBR] = "VBR",
    [E_MI_VENC_RC_MODE_H264FIXQP] = "FixQP",  [E_MI_VENC_RC_MODE_H264AVBR] = "AVBR",
    [E_MI_VENC_RC_MODE_H264UBR] = "UBR",      [E_MI_VENC_RC_MODE_MJPEGCBR] = "CBR",
    [E_MI_VENC_RC_MODE_MJPEGVBR] = "VBR",     [E_MI_VENC_RC_MODE_MJPEGFIXQP] = "FixQP",
    [E_MI_VENC_RC_MODE_H265CBR] = "CBR",      [E_MI_VENC_RC_MODE_H265VBR] = "VBR",
    [E_MI_VENC_RC_MODE_H265FIXQP] = "FixQP",  [E_MI_VENC_RC_MODE_H265AVBR] = "AVBR",
    [E_MI_VENC_RC_MODE_H265UBR] = "UBR",      [E_MI_VENC_RC_MODE_CBR] = "CBR",
    [E_MI_VENC_RC_MODE_VBR] = "VBR",          [E_MI_VENC_RC_MODE_AVBR] = "AVBR",
    [E_MI_VENC_RC_MODE_UBR] = "UBR",          [E_MI_VENC_RC_MODE_CVBR] = "CVBR",
    [E_MI_VENC_RC_MODE_FIXQP] = "FixQP",
};

static MI_VENC_CORE_DevRes_t *MI_VENC_DEBUG_GetDev(MI_U32 u32Dev)
{
    if (u32Dev >= MI_VENC_DEBUG_DEV_NUM)
    {
        return NULL;
    }
    return (*g_pstVencModDbgParam)->pstVencModuleRes->pastDevRes[u32Dev];
}

static MI_VENC_CORE_ChnRes_t *MI_VENC_DEBUG_LockChn(MI_U32 u32Dev, MI_U32 u32Chn)
{
    MI_VENC_CORE_DevRes_t *pstDev = MI_VENC_DEBUG_GetDev(u32Dev);
    MI_VENC_CORE_ChnRes_t *pstChn;

    if (pstDev == NULL)
    {
        return NULL;
    }
    pstChn = pstDev->pastChnRes[u32Chn];
    if (pstChn == NULL || !pstChn->bCreate || pstChn->pstDevRes != pstDev)
    {
        return NULL;
    }
    CamOsMutexLock(&pstChn->semLock);
    return pstChn;
}

static void MI_VENC_DEBUG_UnlockChn(MI_VENC_CORE_ChnRes_t *pstChn)
{
    CamOsMutexUnlock(&pstChn->semLock);
}

static MI_S32 MI_VENC_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDev;
    MI_U32                 i;

    DBG_OUT("\n------------------------------ All VENC Dev info ------------------------------\n");
    DBG_OUT("%7s%12s%15s%15s%16s%15s%12s%15s%21s%12s\n", "DevId", "IsrTotalCnt", "IsrFrmDoneCnt", "IsrBufFullCnt",
            "IsrSliceDoneCnt", "IsrRingFullCnt", "IsrReEncCnt", "IsrTimeoutCnt", "IsrDuringJpeResetCnt", "IsrOtherCnt");
    for (i = 0; i < MI_VENC_DEBUG_DEV_NUM; i++)
    {
        pstDev = MI_VENC_DEBUG_GetDev(i);
        if (pstDev != NULL)
        {
            DBG_OUT("%7d%12d%15d%15d%16d%15d%12d%15d%21d%12d\n", pstDev->u32DevId, pstDev->u32IsrCnt,
                    pstDev->u32FrmDoneIsrCnt, pstDev->u32BufFullIsrCnt, pstDev->u32SliceDoneIsrCnt,
                    pstDev->u32RingFullIsrCnt, pstDev->u32ReEncIsrCnt, pstDev->u32HwTimeoutIsrCnt,
                    pstDev->u32DuringJpeResetIsrCnt, pstDev->u32OtherIsrCnt);
        }
    }

    DBG_OUT("%7s%12s%18s%13s%18s%14s%11s%14s%13s\n", "DevId", "MaxTaskCnt", "WorkingTaskCnt", "MaxChnNum",
            "NonParallelEnqCnt", "CmdqBufSize", "ResetTime", "ResetCnt", "StopEnqueue");
    for (i = 0; i < MI_VENC_DEBUG_DEV_NUM; i++)
    {
        pstDev = MI_VENC_DEBUG_GetDev(i);
        if (pstDev != NULL)
        {
            DBG_OUT("%7d%12d%18d%13u%18d%14u%11u%6u/%3u/%3u%13d\n", pstDev->u32DevId, pstDev->u8MaxTaskCnt,
                    CamOsAtomicRead(&pstDev->stAtomTaskCnt), pstDev->u32MaxChnNum, pstDev->u32ContinuousEnqCnt,
                    pstDev->u32CmdqBufSize, pstDev->u32LastResetTime, pstDev->u32PreResetCount,
                    pstDev->u32SmallResetCount, pstDev->u32BigResetCount, pstDev->bStopEnqueue);
        }
    }
    return MI_SUCCESS;
}

static void MI_VENC_DEBUG_DumpAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Chn, MI_VENC_CORE_ChnRes_t *pstChn)
{
    MI_VENC_RcAttr_t *pstRc     = &pstChn->stChnAttr.stRcAttr;
    MI_BOOL           bJpeg     = pstChn->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE;
    MI_BOOL           bFixQp    = FALSE;
    MI_U32            u32Width  = pstChn->stUserDynamicParam.u32SourceW;
    MI_U32            u32Height = pstChn->stUserDynamicParam.u32SourceH;

    if (pstChn->stUserDynamicParam.stUserCrop.bEnable)
    {
        u32Width  = pstChn->stUserDynamicParam.stUserCrop.stRect.u32Width;
        u32Height = pstChn->stUserDynamicParam.stUserCrop.stRect.u32Height;
    }
    DBG_OUT("%5d%7s%9d%7d%7d%7d/%-3d%7d%7d", u32Chn, DBG_NAME(g_apszCodec, pstChn->stChnAttr.stVeAttr.eType),
            bJpeg ? 0 : pstChn->stChnAttr.stVeAttr.stAttrH264e.u32Profile, u32Width, u32Height,
            bJpeg ? pstChn->stJpeUserParams.stJpeRcParams.u32FrmRateNum : pstChn->stVencRcParam.u32SrcFrmRateNum,
            bJpeg ? pstChn->stJpeUserParams.stJpeRcParams.u32FrmRateDen : pstChn->stVencRcParam.u32SrcFrmRateDen,
            *pstChn->stCtx.pu32MaxW, *pstChn->stCtx.pu32MaxH);
    switch (pstRc->eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            bFixQp = TRUE;
            break;
        default:
            break;
    }
    DBG_OUT("%8s%5d%10dK", DBG_NAME(g_apszRcMode, pstRc->eRcMode), bJpeg ? 0 : pstRc->stAttrH264Cbr.u32Gop,
            bFixQp ? 0
                   : (bJpeg ? pstChn->stJpeUserParams.stJpeRcParams.u32BitRate : pstRc->stAttrH264Cbr.u32BitRate)
                         / 1000);
    DBG_OUT("%7d%7d%9d%5d/%1d/%-2d\n", pstChn->stAdvCustRcAttr.bEnableQPMap, pstChn->stAdvCustRcAttr.bAbsQP,
            pstChn->stAdvCustRcAttr.bEnableModeMap, pstChn->stVencDeflicker.bEnable,
            pstChn->stVencDeflicker.u8Strength0, pstChn->stVencDeflicker.u8Strength1);
}

static MI_S32 MI_VENC_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChn;
    MI_VENC_RoiCfg_t *     pstRoi;
    MI_U32                 i;
    MI_U32                 j;

    DBG_OUT("\n------------------------------- VENC%2d CHN info -------------------------------\n", u8DevId);
    DBG_OUT("%5s%7s%7s%15s%16s%13s%15s%17s\n", "ChnId", "DevId", "Start", "IsrBufFullCnt", "IsrSliceDoneCnt",
            "IsrReEncCnt", "UseReceiveCnt", "ReceiveFrameCnt");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn != NULL)
        {
            DBG_OUT("%5d%7d%7d%15d%16d%13d%15d%17d\n", i, u8DevId, pstChn->bStart, pstChn->u32BufFullIsrCnt,
                    pstChn->u32SliceDoneIsrCnt, pstChn->u32ReEncIsrCnt, pstChn->bUseReceiveFrameCnt,
                    pstChn->u32ReceiveFrameCnt);
            MI_VENC_DEBUG_UnlockChn(pstChn);
        }
    }

    DBG_OUT("%5s%8s%6s%9s%13s%8s%9s%9s%9s%9s%8s%8s\n", "ChnId", "EnPred", "Base", "Enhance", "MaxStreamCnt", "Fps1s",
            "Fps10s", "Kbps1s", "Kbps10s", "KbpsGop", "lastQp", "Except");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn != NULL)
        {
            DBG_OUT("%5d%8d%6d%9d%13d%5d.%02d%6d.%02d%9d%9d%9d%8u%8x\n", i, pstChn->stRefParam.bEnablePred,
                    pstChn->stRefParam.u32Base, pstChn->stRefParam.u32Enhance, pstChn->u32MaxStrmCnt,
                    pstChn->stStat1s.u16Fps, pstChn->stStat1s.u16FpsFrac, pstChn->stStat10s.u16Fps,
                    pstChn->stStat10s.u16FpsFrac, pstChn->stStat1s.u32Kbps, pstChn->stStat10s.u32Kbps,
                    pstChn->stStatGop.u32Kbps, pstChn->u8LastQp, pstChn->u32ExceptionFlag);
            MI_VENC_DEBUG_UnlockChn(pstChn);
        }
    }

    DBG_OUT("%5s%7s%9s%7s%7s%11s%7s%7s%8s%5s%11s%7s%7s%9s%10s\n", "ChnId", "CODEC", "Profile", "Width", "Height",
            "SrcFrmRate", "MaxW", "MaxH", "RateCtl", "GOP", "Bitrate", "QpMap", "AbsQp", "ModeMap", "DeBreath");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn != NULL)
        {
            MI_VENC_DEBUG_DumpAttr(handle, i, pstChn);
            MI_VENC_DEBUG_UnlockChn(pstChn);
        }
    }

    DBG_OUT("%5s%14s%15s%15s\n", "ChnId", "SuperFrmMode", "SuperIBitsThr", "SuperPBitsThr");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn != NULL)
        {
            DBG_OUT("%5d%14d%15d%15d\n", i, pstChn->stSuperFrame.eSuperFrmMode,
                    pstChn->stSuperFrame.u32SuperIFrmBitsThr, pstChn->stSuperFrame.u32SuperPFrmBitsThr);
            MI_VENC_DEBUG_UnlockChn(pstChn);
        }
    }

    DBG_OUT("%5s%10s%10s%10s%10s%10s\n", "ChnId", "RoiIdx", "RoiX", "RoiY", "RoiW", "RoiH");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn == NULL)
        {
            continue;
        }
        for (j = 0; j < sizeof(pstChn->stUserDynamicParam.stUserRoi.astRoiCfg) / sizeof(MI_VENC_RoiCfg_t); j++)
        {
            pstRoi = &pstChn->stUserDynamicParam.stUserRoi.astRoiCfg[j];
            if (pstRoi->bEnable == TRUE && pstRoi->stRect.u32Width != 0)
            {
                DBG_OUT("%5d%10d%10d%10d%10d%10d\n", i, j, pstRoi->stRect.u32Left, pstRoi->stRect.u32Top,
                        pstRoi->stRect.u32Width, pstRoi->stRect.u32Height);
            }
        }
        MI_VENC_DEBUG_UnlockChn(pstChn);
    }
    return MI_SUCCESS;
}

static MI_S32 MI_VENC_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChn;
    char                   szPixel[24];
    MI_U32                 i;

    DBG_OUT("\n----------------------------- InputPort of dev:%2d -----------------------------\n", u8DevId);
    DBG_OUT("%5s%7s%7s%8s%7s%7s%7s%10s%10s%11s%12s%10s%10s%10s\n", "ChnId", "FrmIdx", "Width", "Height", "BufW", "BufH",
            "Stride", "ContentW", "ContentH", "RingHeight", "Format", "YBufSize", "BufSize", "Gradient");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn != NULL)
        {
            DBG_OUT("%5d%7d%7d%8d%7d%7d%7d%10d%10d%11d%12s%10d%10d%10d\n", i, pstChn->stInputBufInfo.u16FrameIdx,
                    pstChn->stCtx.u32YuvContentW, pstChn->stCtx.u32YuvContentH, pstChn->stInputBufInfo.u16Width,
                    pstChn->stInputBufInfo.u16Height, pstChn->stInputBufInfo.u32Stride[0],
                    pstChn->stInputBufInfo.stContentCropWindow.u16Width,
                    pstChn->stInputBufInfo.stContentCropWindow.u16Height,
                    pstChn->stInputBufInfo.u16RingBufRealTotalHeight,
                    MI_SYS_Proc_PixelName(pstChn->eInputFormat, szPixel, sizeof(szPixel)),
                    pstChn->stInputBufInfo.u32YBufSize, pstChn->stInputBufInfo.u32BufSize,
                    pstChn->stInputBufInfo.stFrameIspInfo.uIspInfo.u32GlobalGradient);
            MI_VENC_DEBUG_UnlockChn(pstChn);
        }
    }

    DBG_OUT("%5s%9s%7s%9s%8s%9s%8s%9s%10s%8s%8s%12s%13s%10s%9s%12s\n", "ChnId", "FrameCnt", "YuvCnt", "TotalCnt",
            "DropCnt", "UserDrop", "DrvDrop", "TaskDrop", "OflowDrop", "BufDrop", "FrcDrop", "FrcDropNoEs",
            "FrcDropNoYuv", "DebugDrop", "BlockCnt", "Drop/BlkPos");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn != NULL)
        {
            DBG_OUT("%5d%9d%7d%9d%8u%9u%8u%9u%10u%8u%8u%12u%13u%10u%9u%5u/%3u\n", i, pstChn->u32InFrameCnt,
                    pstChn->u32InYuvCnt, pstChn->u32InTotalCnt, pstChn->u32InDropCnt, pstChn->u32DropForUserFlow,
                    pstChn->u32DropForDrvFlow, pstChn->u32DropForTaskInfo, pstChn->u32DropForOflow,
                    pstChn->u32DropForBufFull, pstChn->u32DropForFrc, pstChn->u32DropForNoEs, pstChn->u32DropForNoYuv,
                    pstChn->u32DropForDebug, pstChn->u32InBlockCnt, pstChn->u8ProcDropOutputPos,
                    pstChn->u8ProcBlockPos);
            MI_VENC_DEBUG_UnlockChn(pstChn);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 MI_VENC_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChn;
    MI_U32                 i;

    DBG_OUT("\n---------------------------- OutputPort of dev:%2d -----------------------------\n", u8DevId);
    DBG_OUT("%5s%8s%7s%7s%9s%15s%15s%15s%15s%19s\n", "ChnId", "Port0En", "YuvW", "YuvH", "QueryCnt", "GetStreamCnt",
            "RlsStreamCnt", "PollReadyCnt", "PollFailCnt", "InternalRlsCnt");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn != NULL)
        {
            DBG_OUT("%5d%8d%7d%7d%9d%15d%15d%15d%15d%19d\n", i, pstChn->bOutPortEn, pstChn->stOutPortParam.u32Width,
                    pstChn->stOutPortParam.u32Height, pstChn->u32QueryCnt, pstChn->u32GetStreamCnt,
                    pstChn->u32RlsStreamCnt, pstChn->u32PollReadyCnt, pstChn->u32PollFailCnt,
                    pstChn->u32InternalRlsCnt);
            MI_VENC_DEBUG_UnlockChn(pstChn);
        }
    }

    DBG_OUT("%5s%13s%10s%10s%8s%10s%9s%10s%10s%11s%10s%15s\n", "ChnId", "MinAllocSize", "bByFrame", "FrameCnt",
            "YuvCnt", "TotalCnt", "DropCnt", "RewindPos", "ReEncCnt", "UnreadCnt", "RecordCnt", "UsrLockedCnt");
    for (i = 0; i < VENC_CHN_NUM; i++)
    {
        pstChn = MI_VENC_DEBUG_LockChn(u8DevId, i);
        if (pstChn != NULL)
        {
            DBG_OUT("%5d%13d%10d%10d%8d%10d%9d%10d%10d%11d%10d%15d\n", i, pstChn->u32MinAllocSize,
                    pstChn->stCtx.bByFrame, pstChn->u32OutFrameCnt, pstChn->u32OutYuvCnt, pstChn->u32OutTotalCnt,
                    pstChn->u32OutDropCnt, pstChn->u8ProcRewindPos, pstChn->u32ReEncCnt, pstChn->u32RingBufUnreadCount,
                    pstChn->u32RingBufTotalCount, CamOsAtomicRead(&pstChn->StreamRefCnt));
            MI_VENC_DEBUG_UnlockChn(pstChn);
        }
    }
    return MI_SUCCESS;
}

static mi_sys_ModuleDevProcfsOps_t g_stVencDbgOps = {
    .OnDumpDevAttr       = MI_VENC_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr   = MI_VENC_DEBUG_OnDumpChannelAttr,
    .OnDumpInputPortAttr = MI_VENC_DEBUG_OnDumpInputPortAttr,
    .OnDumpOutPortAttr   = MI_VENC_DEBUG_OnDumpOutPortAttr,
};

void MI_DEBUG_Venc_Init(void)
{
    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_VENC, &g_stVencDbgOps, (void ***)&g_pstVencModDbgParam);
}

void MI_DEBUG_Venc_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VENC);
}
