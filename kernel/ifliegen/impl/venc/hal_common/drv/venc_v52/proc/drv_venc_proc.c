#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "hal_vcodec_common.h"
#include "hal_venc_ios.h"
#include "drv_venc_ctx.h"
#include "drv_venc_dev.h"
#include "drv_venc_rc.h"
#include "drv_venc_proc.h"
#include "drv_top_risc_dev.h"
#include "drv_top_risc_ctx.h"
#include "venc_macros.h"

#define VENC_FILE_NAME "drv_venc_proc.c"

#define VENC_DEV_NUM 1

#define VENC_RISC_IOS_OFFSET   0x1400
#define VENC_SCDN_STR(p)       (((p)->u8OutputYuv == 1 && (p)->u8OutputEs == 0) ? "only" : ((p)->u8OutputYuv == 1 && (p)->u8OutputEs == 1) ? "on" : "off")
#define VENC_KBPS_INT(rate)    ((rate) / 1000000)
#define VENC_KBPS_FRAC(rate)   ((int)((rate) / 1000) % 1000)

static const char *_DRV_VENC_PROC_RcModeName(uint32 u32RcMode)
{
    static const char *const pu8RcMode[] = {"-", "CBR", "VBR", "AVBR", "UBR", "CVBR", "FIXQP"};

    return u32RcMode < sizeof(pu8RcMode) / sizeof(pu8RcMode[0]) ? pu8RcMode[u32RcMode] : "-";
}

int32 DRV_VENC_PROC_ClkGet(PROC_PRINT pFunc, void *pHandle, uint32 u32ClkIdx)
{
    uint32         u32DevId      = 0;
    DRV_VENC_DEV_S_t *pstDrvVencDev = DRV_VENC_DEV_GetDev(u32DevId);
    DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv = &pstDrvVencDev->stDrvVencEnv;
    int            s32Rate, s32DevClkRate;
    uint8          u8ClkNum, u8TotalNum;
    uint8          u8DfsNum = 0, u8DfsDen = 0;
    uint32 *       pu32TotalRateList;
    void *         pstClock;

    if (pstDrvVencDev == NULL)
    {
        pFunc(pHandle, "\n Error: u32DevId=%u is invalid.\n", u32DevId);
        return 0;
    }
    pFunc(pHandle, "\n-------VENC Device [0]---------\n");
    s32DevClkRate     = pstDrvVencEnv->u32CurClockRate[u32ClkIdx];
    u8TotalNum        = pstDrvVencEnv->u8TotalClockNum[u32ClkIdx];
    pu32TotalRateList = pstDrvVencEnv->u32TotalClockRateList[u32ClkIdx];
    pstClock          = pstDrvVencEnv->pstClocksSource[u32ClkIdx];
    for (u8ClkNum = 0; u8ClkNum < u8TotalNum; u8ClkNum++)
    {
        const char *u8PllMark[2] = {"", " pll"};
        const char *u8OdMark[2]  = {"", " od"};
        const char *u8SelMark[2] = {"", " <--"};
        uint8       u8PllIdx, u8OdIdx, u8SelIdx;

        s32Rate = pu32TotalRateList[u8ClkNum];
        if (s32Rate <= 1)
        {
            continue;
        }
        u8PllIdx = DRV_VENC_DEV_ResourceClkVenPll(pstDrvVencEnv, u32ClkIdx, s32Rate) ? 1 : 0;
        if (s32Rate > pstDrvVencEnv->u32MaxNodClkRate[u32ClkIdx])
        {
            continue;
        }
        u8OdIdx  = 0;
        u8SelIdx = s32DevClkRate == s32Rate ? 1 : 0;
        pFunc(pHandle, " %d%s%s%s\n", s32Rate, u8PllMark[u8PllIdx], u8OdMark[u8OdIdx], u8SelMark[u8SelIdx]);
    }
    drv_clk_get_dfs_config(pstClock, &u8DfsNum, &u8DfsDen);
    pFunc(pHandle, "Current CLK: %d  (dfs=%u/%u, source=%d)\n", drv_clk_get_rate(pstClock) / 100000 * 100000, u8DfsNum, u8DfsDen, drv_clk_get_rate(drv_clk_get_parent(pstClock)));
    return 0;
}

int32 DRV_VENC_PROC_ClkSet(uint32 u32DevId, uint32 u32ClkRate, uint32 u32ClkIdx)
{
    DRV_VENC_DEV_S_t *pstDrvVencDev = DRV_VENC_DEV_GetDev(u32DevId);
    DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv = &pstDrvVencDev->stDrvVencEnv;

    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s:%d]u32DevId=%d is over max num(0x%x).\n", VENC_FILE_NAME, 107, u32DevId, VENC_DEV_NUM);
        return -1;
    }
    if (pstDrvVencDev->u8UserCnt)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. clock is in use!\n", VENC_FILE_NAME, 101);
        return -1;
    }
    if (u32ClkRate < 1)
    {
        u32ClkRate = 1;
    }
    if (DRV_VENC_DEV_ResourceClkSet(pstDrvVencEnv, u32ClkIdx, u32ClkRate) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 116, u32DevId);
        return -1;
    }
    return 0;
}

int DRV_VENC_PROC_ShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData)
{
    DRV_VENC_CTX_S_t *         pstCtx;
    ST_HAL_SEQ_PARAM *         pstSeqParam;
    HAL_VENC_COMMON_RcParam_t *pstRcParam;
    ST_HAL_FRAME_PARAM *       pstFrameParam;
    u16                        u16CtxCnt;
    DRV_VENC_DEV_S_t *         pstDrvVencDev;
    u16                        i;
    uint32                     u32DevId       = 0;
    uint8                      u8DevInited;
    ST_HAL_VENC_IOS *          pstVencRiscIos = NULL;

    pstDrvVencDev = DRV_VENC_DEV_GetDev(u32DevId);
    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("error devid%d \n", u32DevId);
        return 0;
    }
    if (pstDrvVencDev->stInitParam.stTopRiscWorkBuf.pVirtAddr != NULL)
    {
        pstVencRiscIos = (ST_HAL_VENC_IOS *)((char *)pstDrvVencDev->stInitParam.stTopRiscWorkBuf.pVirtAddr + VENC_RISC_IOS_OFFSET);
        VENC_MEM_FLUSH(pstDrvVencDev, pstVencRiscIos, sizeof(ST_HAL_VENC_IOS));
    }
    pFunc(handle, "\nVENC DevNum:%d mem_cnt:%d\n", pstDrvVencDev->u8DevId, g_s32VenMemAllcReleaseCnt);
    pFunc(handle, "%-8s:", "CLK(MHz)");
    for (i = 0; i < pstDrvVencDev->stDrvVencEnv.u8MaxClockNum; i++)
    {
        pFunc(handle, "%6s ", pstDrvVencDev->stDrvVencEnv.u8ClkName[i]);
    }
    pFunc(handle, "\n");
    pFunc(handle, "        ");
    for (i = 0; i < pstDrvVencDev->stDrvVencEnv.u8MaxClockNum; i++)
    {
        pFunc(handle, "%6u ", pstDrvVencDev->stDrvVencEnv.u32CurClockRate[i] / 1000000);
    }
    pFunc(handle, "\n");
    pFunc(handle, "%-6s:%8s %5s %5s %5s %5s %9s %5s %5s %8s %6s %5s %6s\n", "Codec", "Dev/Ctx", "W", "H", "MaxW", "MaxH", "Ring/Ifc", "RefR", "Scdn", "FrmCnt", "RC", "FPS", "GOP");
    pFunc(handle, "-----------------------------------------------------------------------------------------\n");
    u8DevInited = pstDrvVencDev->u8DevInited;
    if (u8DevInited)
    {
        CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    }
    for (u16CtxCnt = 0; u16CtxCnt < VENC_CTX_MAX; u16CtxCnt++)
    {
        uint8  u8ResIdx;
        uint32 u32FrmRateDen;

        pstCtx = pstDrvVencDev->pContext[u16CtxCnt];
        if (pstCtx == NULL)
        {
            continue;
        }
        pstSeqParam   = &pstCtx->stSeqParam;
        pstFrameParam = &pstCtx->stFrameParam;
        pstRcParam    = &pstSeqParam->stRcParam;
        u32FrmRateDen = pstRcParam->u32SrcFrmRateDen ? pstRcParam->u32SrcFrmRateDen : 1;
        u8ResIdx      = pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AV1 ? 1 : 0;
        pFunc(handle, "%-6s:%3d/%-4d %5d %5d %5d %5d %4s/%-4s %5s %5s %8d %6s %3d.%01d %6d\n", pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC ? "H264" : (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC ? "H265" : "AV1"), pstDrvVencDev->u8DevId, pstSeqParam->u8CtxId, pstSeqParam->stResParam.u16EncWidth, pstSeqParam->stResParam.u16EncHeight, pstDrvVencDev->u16MaxWidth[u8ResIdx], pstDrvVencDev->u16MaxHeight[u8ResIdx], pstSeqParam->stInputRing.u8InputRingEnable ? "on" : "off", pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC ? "on" : "off", pstSeqParam->u8RecRefRingEnable ? "on" : "off", VENC_SCDN_STR(pstFrameParam), pstFrameParam->u32FrameCnt, _DRV_VENC_PROC_RcModeName(pstRcParam->eRcMode), pstRcParam->u32SrcFrmRateNum / u32FrmRateDen, pstRcParam->u32SrcFrmRateNum * 100 / u32FrmRateDen % 100, pstRcParam->u32IntraPeriod);
        switch (pstRcParam->eRcMode)
        {
            case 1:
                pFunc(handle, "       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  BitRate:%d.%03dM\n", pstRcParam->u8MinIQp, pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp, pstRcParam->s8IQPDelta, VENC_KBPS_INT(pstRcParam->u32BitRate), VENC_KBPS_FRAC(pstRcParam->u32BitRate));
                break;
            case 2:
                pFunc(handle, "       IQP:%d-%d  PQP:%d-%d  DeltaQP:%d  MaxBitRate %3d.%03dM changepos=%d\n", pstRcParam->u8MinIQp, pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp, pstRcParam->s8IQPDelta, VENC_KBPS_INT(pstRcParam->u32BitRate), VENC_KBPS_FRAC(pstRcParam->u32BitRate), pstRcParam->u8ChangePos);
                break;
            case 3:
                pFunc(handle, "       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  MaxBitRate=%3d.%03dM  MinStillPercent=%d  MaxStillQP=%d  MotionSensitivity=%d\n", pstRcParam->u8MinIQp, pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp, pstRcParam->s8IQPDelta, VENC_KBPS_INT(pstRcParam->u32BitRate), VENC_KBPS_FRAC(pstRcParam->u32BitRate), pstRcParam->u8MinStillPercent, pstRcParam->u8MaxStillQp, pstRcParam->u8MotionSensitivity);
                break;
            case 5:
                pFunc(handle, "       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  MaxBitRate=%3d.%03dM  Time(ST:%d/LT:%d) LTBitrate(Min:%3d.%03dM/Max:%3d.%03dM)\n", pstRcParam->u8MinIQp, pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp, pstRcParam->s8IQPDelta, VENC_KBPS_INT(pstRcParam->u32BitRate), VENC_KBPS_FRAC(pstRcParam->u32BitRate), pstRcParam->u32ShortTermStatsTime, pstRcParam->u32LongTermStatsTime, VENC_KBPS_INT(pstRcParam->u32LongTermMinBitRate), VENC_KBPS_FRAC(pstRcParam->u32LongTermMinBitRate), VENC_KBPS_INT(pstRcParam->u32LongTermMaxBitRate), VENC_KBPS_FRAC(pstRcParam->u32LongTermMaxBitRate));
                break;
            case 4:
            case 6:
                pFunc(handle, "       IQP:%d  PQP:%d\n", pstRcParam->u8IQp, pstRcParam->u8PQp);
                break;
            default:
                break;
        }
    }
    if (u8DevInited)
    {
        CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    }
    pFunc(handle, "MulriRingFifo:\n");
    if (pstVencRiscIos != NULL)
    {
        for (i = 0; i < 64; i++)
        {
            pFunc(handle, "timer %u, block %u, sclLine %u, venBlkCnt %u/%u/%u\n", pstVencRiscIos->u32Timer[i], pstVencRiscIos->u8BlockFlg[i], pstVencRiscIos->u16SclLineCnt[i], pstVencRiscIos->u16Ven0BlkCnt[i], pstVencRiscIos->u16Ven1BlkCnt[i], pstVencRiscIos->u16Ven2BlkCnt[i]);
        }
    }
    if (pstDrvVencDev->stInitParam.stTopRiscProcTimeoutLogBuf.u32Size)
    {
        u32 *pLogAddr = pstDrvVencDev->stInitParam.stTopRiscProcTimeoutLogBuf.pVirtAddr;

        VENC_MEM_FLUSH(pstDrvVencDev, pLogAddr, pstDrvVencDev->stInitParam.stTopRiscProcTimeoutLogBuf.u32Size);
        if (*pLogAddr)
        {
            pFunc(handle, "TO RST times: %u; RestPass times: %u\n", *pLogAddr, pstDrvVencDev->u32SmallResetFromCmdqPassCnt);
            pFunc(handle, "%s\n", (char *)(pLogAddr + 1));
        }
    }
    return 0;
}

int DRV_VENC_PROC_ShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask)
{
    DRV_VENC_DEV_S_t *              pstDrvVencDev;
    DRV_VENC_CTX_S_t *              pstCtx;
    ST_DRV_TOP_RISC_CTX *           pstTopRiscCtx;
    ST_HAL_SEQ_PARAM *              pstSeqParam;
    ST_HAL_FRAME_PARAM *            pstFrameParam;
    ST_DRV_TOP_RISC_PRIV_PARAM *    pstPrivParam;
    HAL_VENC_COMMON_RcParam_t *     pstRcParam;
    u16                             u16CtxCnt;
    HAL_VENC_COMMON_IntraRefresh_t *pstIntraRefresh;
    uint32                          u32DevId = 0;
    uint8                           u8DevInited;
    uint32                          u32FrmRateDen, u32EncArea;

    pstDrvVencDev = DRV_VENC_DEV_GetDev(u32DevId);
    if (pstDrvVencDev == NULL)
    {
        return 0;
    }
    u8DevInited = pstDrvVencDev->u8DevInited;
    if (u8DevInited)
    {
        CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    }
    for (u16CtxCnt = 0; u16CtxCnt < VENC_CTX_MAX; u16CtxCnt++)
    {
        u16 i;

        if (u32ChannelBitMask != 0 && !(u32ChannelBitMask & (1 << u16CtxCnt)))
        {
            continue;
        }
        pstCtx = pstDrvVencDev->pContext[u16CtxCnt];
        if (pstCtx == NULL)
        {
            continue;
        }
        pstTopRiscCtx = pstCtx->stSeqParam.stTopRiscCtxWorkBuf.pVirtAddr;
        VENC_MEM_FLUSH(pstDrvVencDev, pstTopRiscCtx, sizeof(ST_DRV_TOP_RISC_CTX));
        pstSeqParam     = &pstTopRiscCtx->stSeqParam;
        pstFrameParam   = &pstTopRiscCtx->stFrameParam;
        pstPrivParam    = &pstTopRiscCtx->stPrivParam;
        pstRcParam      = &pstSeqParam->stRcParam;
        pstIntraRefresh = &pstSeqParam->stIntraRefresh;
        u32FrmRateDen   = pstRcParam->u32SrcFrmRateDen ? pstRcParam->u32SrcFrmRateDen : 1;
        u32EncArea      = pstSeqParam->stResParam.u16EncWidth * pstSeqParam->stResParam.u16EncHeight;
        if (u32EncArea < 2)
        {
            u32EncArea = 2;
        }
        pFunc(handle, "-------------------------------------------------------------------------------------\n");
        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s %8s %8s\n", "Base", "Dev_id", "Ctx_id", "Width", "Height", "CROP_X", "CROP_Y", "GOP", "FPS");
        pFunc(handle, "             %8u %8u %8d %8d %8d %8d %8d %6u.%01u\n", pstDrvVencDev->u8DevId, pstCtx->u8CtxId, pstSeqParam->stResParam.u16EncWidth, pstSeqParam->stResParam.u16EncHeight, pstSeqParam->stResParam.u16CropX, pstSeqParam->stResParam.u16CropY, pstRcParam->u32IntraPeriod, pstRcParam->u32SrcFrmRateNum / u32FrmRateDen, pstRcParam->u32SrcFrmRateNum * 100 / u32FrmRateDen % 100);
        if (pstCtx->pstPrevCtx != NULL)
        {
            DRV_VENC_CTX_S_t *pstPrevCtx = pstCtx->pstPrevCtx;

            pFunc(handle, "%-12s:%8s %8s %8s\n", "PreChn", "Ctxid", "Width", "Height");
            pFunc(handle, "             %8d %8d %8d\n", pstPrevCtx->u8CtxId, pstPrevCtx->stSeqParam.stResParam.u16SourceWidth, pstPrevCtx->stSeqParam.stResParam.u16SourceHeight);
        }
        if (pstCtx->pstNextCtx != NULL)
        {
            DRV_VENC_CTX_S_t *pstNextCtx = pstCtx->pstNextCtx;

            pFunc(handle, "%-12s:%8s %8s %8s\n", "NextChn", "Ctxid", "Width", "Height");
            pFunc(handle, "             %8d %8d %8d\n", pstNextCtx->u8CtxId, pstNextCtx->stSeqParam.stResParam.u16SourceWidth, pstNextCtx->stSeqParam.stResParam.u16SourceHeight);
        }
        pFunc(handle, "%-12s:%8s %8s       %17s  %16s  %19s\n", "BsInfo", "Miu", "Size(B)", "RealKbps(2/6sec)", "RealFps(2/6sec)", "SizeExceed(2/6sec)");
        pFunc(handle, "             %8u %8d       %8d/%-8d %6u.%02u/%u.%02u  %10d/%-10d\n", 0, pstCtx->stCurFrameDoneInfo.s32BitStreamSize / 8, pstCtx->stRcStat[0].u32Kbps, pstCtx->stRcStat[1].u32Kbps, pstCtx->stRcStat[0].u32FpsX100 / 100, pstCtx->stRcStat[0].u32FpsX100 % 100, pstCtx->stRcStat[1].u32FpsX100 / 100, pstCtx->stRcStat[1].u32FpsX100 % 100, pstCtx->stRcStat[0].u32FrameBitsExceedCntLastCalc, pstCtx->stRcStat[1].u32FrameBitsExceedCntLastCalc);
        pFunc(handle, "%-12s:%8s %8s %8s %8s %10s %12s %8s %8s %13s %8s %8s\n", "EncTime(ms)", "Total", "Fire", "Isr", "Done", "Isr->Done", "Done->Start", "I-frame", " P-frame", "Hw(ms)I/P", "MaxI(ms)", "MaxP(ms)");
        for (i = 0; i < 2; i++)
        {
            pFunc(handle, "             %5u.%02u %5u.%02u %5u.%02u %5u.%02u %7u.%02u %9u.%02u %5u.%02u %5u.%02u %3u.%02u/%3u.%02u %5u.%02u %5u.%02u %8s\n", pstCtx->stRcStat[i].u32AvTimeMs / 100, pstCtx->stRcStat[i].u32AvTimeMs % 100, pstCtx->stRcStat[i].u32AvFireTimeMs / 100, pstCtx->stRcStat[i].u32AvFireTimeMs % 100, pstCtx->stRcStat[i].u32AvIsrTimeMs / 100, pstCtx->stRcStat[i].u32AvIsrTimeMs % 100, pstCtx->stRcStat[i].u32AvDoneTime / 100, pstCtx->stRcStat[i].u32AvDoneTime % 100, pstCtx->stRcStat[i].u32AvIsrDoneTime / 100, pstCtx->stRcStat[i].u32AvIsrDoneTime % 100, pstCtx->stRcStat[i].u32AvDoneStartTime / 100, pstCtx->stRcStat[i].u32AvDoneStartTime % 100, pstCtx->stRcStat[i].u32AvIIsrTimeMs / 100, pstCtx->stRcStat[i].u32AvIIsrTimeMs % 100, pstCtx->stRcStat[i].u32AvPIsrTimeMs / 100, pstCtx->stRcStat[i].u32AvPIsrTimeMs % 100, pstCtx->stRcStat[i].u32IHwTimeMs / 100, pstCtx->stRcStat[i].u32IHwTimeMs % 100, pstCtx->stRcStat[i].u32PHwTimeMs / 100, pstCtx->stRcStat[i].u32PHwTimeMs % 100, pstCtx->stRcStat[i].u32MaxITimeMs / 100, pstCtx->stRcStat[i].u32MaxITimeMs % 100, pstCtx->stRcStat[i].u32MaxPTimeMs / 100, pstCtx->stRcStat[i].u32MaxPTimeMs % 100, i == 0 ? "(2 Sec)" : "(6 Sec)");
        }
        pFunc(handle, "%-12s:%8s %8s %12s %12s %12s %18s\n", "mhalDropInfo", "dropPos", "dropCnt", "ringDropCntB", "ringDropCntA", "bspDropCnt", "bspDropCntBufFull");
        pFunc(handle, "             %8u %8u %12u %12u %12u %18u\n", pstPrivParam->eMhalDropPos, pstPrivParam->u32MhalDropCnt, pstPrivParam->u32RingDropCntBeferKick, pstPrivParam->u32RingDropCntAfterKick, pstPrivParam->u32BspBufFullCnt, pstPrivParam->u32IsrBspBufFullCnt);
        pFunc(handle, "%-12s: wPtr[%u] rPtr[%u]\n", "bspRingInfo", pstPrivParam->u32WriteOffset, pstPrivParam->u32ReadOffset);
        pFunc(handle, "%-12s:%8s %8s %12s %12s %10s\n", "mulRingInfo", "status", "blockSig", "sclFrmIdx", "venFrmIdx", "sclWLine");
        pFunc(handle, "%-12s:%8u %8u %12u %12u %10u\n", "First", pstPrivParam->eFrameStatus[0], pstPrivParam->u8RegBlockingScl[0], pstPrivParam->u8SclRegFrameIdx[0], pstPrivParam->u8VencTargetFrameIdx[0], pstPrivParam->u16SclRegWrLine[0]);
        pFunc(handle, "%-12s:%8u %8u %12u %12u %10u\n", "Last", pstPrivParam->eFrameStatus[1], pstPrivParam->u8RegBlockingScl[1], pstPrivParam->u8SclRegFrameIdx[1], pstPrivParam->u8VencTargetFrameIdx[1], pstPrivParam->u16SclRegWrLine[1]);
        pFunc(handle, "%-12s:%8s %8s %8s %8s %20s\n", pstSeqParam->stDpbBufPool.u8SaveBuf ? "RduBuf-Norm" : (pstSeqParam->stDpbBufPool.u8LtrISaveBuf ? "RduBuf-LtrI" : "RduBuf-None"), "Y", "UV", "Y-Hit", "UV-Hit", "CompressRate-Y/UV");
        for (i = 0; i < 3; i++)
        {
            uint32 u32YComp  = (uint64)pstCtx->stCompInfo[i].u32MaxRecY * 10000 / u32EncArea;
            uint32 u32UvComp = (uint64)pstCtx->stCompInfo[i].u32MaxRecUv * 10000 / (u32EncArea / 2);

            if (i == 0)
            {
                pFunc(handle, "             %8u %8u %8u %8u          %2u.%02u/%2u.%02u %8s\n", pstSeqParam->stDpbBufPool.u8SaveBuf ? pstSeqParam->u8YBuffRatio : 100, pstSeqParam->stDpbBufPool.u8SaveBuf ? pstSeqParam->u8UvBuffRatio : 50, pstCtx->stCompInfo[0].u32YHitCnt, pstCtx->stCompInfo[0].u32UvHitCnt, u32YComp / 100, u32YComp % 100, u32UvComp / 100, u32UvComp % 100, "(2 Sec)");
            }
            else
            {
                pFunc(handle, "                               %8u %8u          %2u.%02u/%2u.%02u %8s\n", pstCtx->stCompInfo[i].u32YHitCnt, pstCtx->stCompInfo[i].u32UvHitCnt, u32YComp / 100, u32YComp % 100, u32UvComp / 100, u32UvComp % 100, i == 1 ? "(6 Sec)" : "(total)");
            }
        }
        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s %8s %8s %8s\n", "CntInfo", "FrmCnt", "Fire", "Done", "ISR", "DoneISR", "FireIn", "Fireout", "DoneIn", "Doneout");
        pFunc(handle, "             %8u %8u %8u %8u %8u %8u %8u %8u %8u\n", pstFrameParam->u32FrameCnt, pstCtx->u32FireCnt, pstCtx->u32DoneCnt, pstDrvVencDev->u32DevIsrCnt, pstDrvVencDev->u32DevDoneIsrCnt, pstCtx->u32FireinCnt, pstCtx->u32FireoutCnt, pstCtx->u32DoneinCnt, pstCtx->u32DoneoutCnt);
        pFunc(handle, "%-12s:%8s %8s %8s %14s %13s %13s %8s %8s %8s\n", "RC", "RcMode", "SliceQp", "AveQp", "LastGOP(Byte)", "iQp[min:max]", "pQp[min:max]", "QPdelta", "BitRate", "Fps");
        pFunc(handle, "             %8s %8d %8d %14llu     [%3d:%3d]     [%3d:%-3d] %8d  %d.%03dM %4u/%4u\n", _DRV_VENC_PROC_RcModeName(pstRcParam->eRcMode), pstCtx->stCurFrameDoneInfo.u8SliceQp, pstPrivParam->u32AvgQp, pstCtx->stVencStat.u64GopByte, pstRcParam->u8MinIQp, pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp, pstRcParam->s8IQPDelta, VENC_KBPS_INT(pstRcParam->u32BitRate), VENC_KBPS_FRAC(pstRcParam->u32BitRate), pstRcParam->u32SrcFrmRateNum, pstRcParam->u32SrcFrmRateDen);
        pFunc(handle, "%-12s:%8s:0x%llx %8s:0x%llx %9s:0x%llx %8s:0x%llx %8s:0x%llx\n", "InOutput", "BufY", pstFrameParam->stInputBuf[0].u64PhyAddr, "BufC", pstFrameParam->stInputBuf[1].u64PhyAddr, "OutPutes", pstPrivParam->stOutputBuf.u64PhyAddr, "OutPutY", pstSeqParam->stScdnInfo.u64OutputBuffBaseY, "OutPutUV", pstSeqParam->stScdnInfo.u64OutputBuffBaseC);
        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s %8s %8s\n", "Ring&Ref", "InIfc", "InRing", "RefRing", "Tmvp", "Type", "GopLay", "ltrRef", "EarlyT");
        pFunc(handle, "             %8s %6s/%1d %8s %8s %8s %8s %8s %8d\n", pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC ? "on" : "off", pstSeqParam->stInputRing.u8InputRingEnable ? (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA ? "MultiR" : "???") : "off", pstSeqParam->stInputRing.eInputRingBufMode, pstSeqParam->u8RecRefRingEnable ? "on" : "off", pstSeqParam->u8TmvpEnable ? "on" : "off", pstCtx->stCurFrameDoneInfo.u16Poc == 0 ? "I" : "P", pstSeqParam->eRefLayerMode == 0 ? "Normal" : (pstSeqParam->eRefLayerMode == 1 ? "Two" : "Three"), pstSeqParam->u8LongTermFlag ? "on" : "off", pstSeqParam->u8EarlyTerminateEnable);
        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s %8s\n", "IntraRefresh", "LineNum", "SliceNm", "FrameEn", "Mb", "YPosEnd", "Ymin", "Ymax");
        pFunc(handle, "             %8d %8d %8s %8d %8d %8d %8d\n", pstIntraRefresh->u8IntraRefreshLineNum, pstIntraRefresh->u8IntraRefreshFrameSliceNum, pstPrivParam->u8IntraRefreshFrameEn ? "on" : "off", pstIntraRefresh->u8IntraRefreshMb, pstIntraRefresh->u8IntraRefreshPictureYPosEnd, pstPrivParam->u8IntraRefreshYPosMin, pstPrivParam->u8IntraRefreshYPosMax);
        pFunc(handle, "%-12s:%8s %8s %8s %8s %9s\n", "Sad/Scdn", "SadEn", "SadW", "SadH", "Scdn", "ScdnMode");
        pFunc(handle, "             %8d %8d %8d %8s   0x%x\n", pstSeqParam->stSadInfo.u8SADEnable, pstSeqParam->stSadInfo.eVScaleDownMode, pstSeqParam->stSadInfo.eHScaleDownMode, VENC_SCDN_STR(pstFrameParam), g_u32ScdnMode);
        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s\n", "Cycle/ReEnc", "LastI", "LastP", "MaxI", "MaxP", "IThr(b)", "PThr(b)");
        pFunc(handle, "             %8u %8u %8u %8u %8u %8u\n", pstCtx->stVencStat.u32LastIFrameCycle, pstCtx->stVencStat.u32LastPFrameCycle, pstCtx->stVencStat.u32MaxIFrameCycle, pstCtx->stVencStat.u32MaxPFrameCycle, pstSeqParam->stFrmThrParam.u32IFrmSizeThr, pstSeqParam->stFrmThrParam.u32PFrmSizeThr);
        pFunc(handle, "%-12s:%8s %13s\n", "Debreath", "Enable", "Strength-0/1");
        pFunc(handle, "             %8u %6u/%-6u\n", pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable, pstSeqParam->stDeflickerSeqParam.eDeflickerHwLevel, pstSeqParam->stDeflickerSeqParam.u8RcDeflickerLevel);
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
        {
            pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %11s\n", "Misc", "Profile", "Entropy", "DbkDis", "Alpha", "Beta", "CbQpOffset");
            pFunc(handle, "             %8s %8s %8u %8u %8u %11u\n", pstSeqParam->stProfileFeature.eProfile == E_AVC_PROFILE_BP ? "Base" : (pstSeqParam->stProfileFeature.eProfile == E_AVC_PROFILE_MP ? "Main" : "High"), pstSeqParam->stProfileFeature.u8EntropyMode ? "CABAC" : "CAVLC", pstSeqParam->stDblkParam.u8DisableDblk, pstSeqParam->stDblkParam.s8AlphaOffsetDiv2, pstSeqParam->stDblkParam.s8BetaOffsetDiv2, pstSeqParam->stTransParam.s8CbQpOffset);
        }
        else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            pFunc(handle, "%-12s:%8s %8s %8s %8s %11s %11s %9s\n", "Misc", "DbkDis", "Alpha", "Beta", "Sao", "CbQpOffset", "CrQpOffset", "Transkip");
            pFunc(handle, "            %8d %8d %8d %8d %11d %11d %9d\n", pstSeqParam->stDblkParam.u8DisableDblk, pstSeqParam->stDblkParam.s8AlphaOffsetDiv2, pstSeqParam->stDblkParam.s8BetaOffsetDiv2, pstPrivParam->u8SaoEnFlag, pstSeqParam->stTransParam.s8CbQpOffset, pstSeqParam->stTransParam.s8CrQpOffset, pstPrivParam->u8TransformSkip);
        }
        DRV_VENC_RC_ShowVenParaInfo(pFunc, handle, pstDrvVencDev, pstTopRiscCtx->u8CtxId, pstTopRiscCtx->pstRcParam, pstPrivParam->pstVencHwReg);
    }
    if (u8DevInited)
    {
        CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    }
    return 0;
}
