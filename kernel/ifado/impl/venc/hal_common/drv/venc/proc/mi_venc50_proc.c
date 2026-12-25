#include "../../pub/mi_venc_wrapper.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/ifado/venc/inc/hal_venc_rc.h"
#include "../inc/drv_venc_ctx.h"
#include "../inc/drv_venc_dev.h"
#include "../inc/drv_venc_ramlog.h"
#include "cam_os_wrapper.h"

#define VENC_CTX_NUM 64

extern uint32 g_u32MultiEntryLogEnable;
extern uint32 g_u32VenLogLevel;
extern uint32 g_u32RcLogLevel;
extern uint32 g_u32RcLogCtx;

static ST_DrvVencCtx *_DrvVencProcGetCtx(uint32 u32DevId, uint32 u32CtxId)
{
    ST_DrvVencDev *pstDrvVencDev = DrvVenc50GetDev(u32DevId);

    if (!pstDrvVencDev || !pstDrvVencDev->u8DevInited || u32CtxId >= VENC_CTX_NUM)
    {
        return NULL;
    }
    return pstDrvVencDev->pContext[u32CtxId];
}

static const char *_DrvVencProcRcModeName(E_HAL_RC_MODE eRcMode)
{
    static const char *const apszRcMode[] = {"CBR", "VBR", "AVBR", "UBR", "CVBR", "FIXQP"};

    if (eRcMode < 1 || eRcMode > sizeof(apszRcMode) / sizeof(apszRcMode[0]))
    {
        return "none";
    }
    return apszRcMode[eRcMode - 1];
}

static void _DrvVencProcLock(ST_DrvVencDev *pstDrvVencDev, uint8 *pu8Locked)
{
    *pu8Locked = pstDrvVencDev->u8DevInited;
    if (*pu8Locked)
    {
        CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    }
}

static void _DrvVencProcUnlock(ST_DrvVencDev *pstDrvVencDev, uint8 u8Locked)
{
    if (u8Locked)
    {
        CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    }
}

int _DrvVencProcShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData)
{
    ST_DrvVencCtx *   pstCtx;
    ST_HalSeqParam *  pstSeqParam;
    ST_HalRcParam *   pstRcParam;
    ST_HalFrameParam *pstFrameParam;
    u16               u16CtxCnt;
    ST_DrvVencDev *   pstDrvVencDev;
    u16               i;
    uint32            u32DevId       = 0;
    uint32 u32FrmRateDen;
    uint8 u8Locked;

    pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    if (!pstDrvVencDev)
    {
        VenLogE("error devid%d \n", u32DevId);
        return 0;
    }

    pFunc(handle, "VENC DevNum:%d mem_cnt:%d\n", pstDrvVencDev->u32DevId, g_s32VenMemAllcReleaseCnt);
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

    pFunc(handle, "%-6s:%8s %5s %5s %5s %5s %9s %5s %5s %8s %6s %5s %6s\n", "Codec", "Dev/Ctx", "W", "H", "MaxW", "MaxH",
          "Ring/Ifc", "RefR", "Scdn", "FrmCnt", "RC", "FPS", "GOP");
    pFunc(handle, "-----------------------------------------------------------------------------------------\n");
    _DrvVencProcLock(pstDrvVencDev, &u8Locked);
    for (u16CtxCnt = 0; u16CtxCnt < VENC_CTX_NUM; u16CtxCnt++)
    {
        uint8 u8ResIdx;

        pstCtx = pstDrvVencDev->pContext[u16CtxCnt];
        if (!pstCtx)
        {
            continue;
        }
        pstSeqParam   = &pstCtx->stSeqParam;
        pstFrameParam = &pstCtx->stFrameParam;
        pstRcParam    = &pstSeqParam->stRcParam;
        u32FrmRateDen = pstRcParam->u32SrcFrmRateDen ? pstRcParam->u32SrcFrmRateDen : 1;
        u8ResIdx      = pstCtx->eVencEngType == 4 ? 1 : 0;
        pFunc(handle, "%-6s:%3d/%-4d %5d %5d %5d %5d %4s/%-4s %5s %5s %8d %6s %3d.%01d %6d\n",
              pstCtx->eVencEngType == 1 ? "H264" : (pstCtx->eVencEngType == 2 ? "H265" : "AV1"), pstDrvVencDev->u32DevId,
              pstSeqParam->u8CtxId, pstSeqParam->stResParam.u16EncWidth, pstSeqParam->stResParam.u16EncHeight,
              pstDrvVencDev->u16MaxWidth[u8ResIdx], pstDrvVencDev->u16MaxHeight[u8ResIdx],
              pstSeqParam->stInputRing.u8InputRingEnable ? "on" : "off",
              pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC ? "on" : "off",
              pstSeqParam->u8RecRefRingEnable ? "on" : "off",
              pstFrameParam->u8OutputYuv == 1 && pstFrameParam->u8OutputEs == 0
                  ? "only"
                  : (pstFrameParam->u8OutputYuv == 1 && pstFrameParam->u8OutputEs == 1 ? "on" : "off"),
              pstFrameParam->u32FrameCnt, _DrvVencProcRcModeName(pstRcParam->eRcMode),
              pstRcParam->u32SrcFrmRateNum / u32FrmRateDen,
              pstRcParam->u32SrcFrmRateNum * 100 / u32FrmRateDen % 100, pstRcParam->u32IntraPeriod);
        switch (pstRcParam->eRcMode)
        {
            case E_HAL_RC_MODE_CBR:
                pFunc(handle, "       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  BitRate:%d.%03dM\n", pstRcParam->u8MinIQp,
                      pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp, pstRcParam->s8IQPDelta,
                      pstRcParam->u32BitRate / 1000000, pstRcParam->u32BitRate / 1000 % 1000);
                break;
            case E_HAL_RC_MODE_VBR:
                pFunc(handle, "       IQP:%d-%d  PQP:%d-%d  DeltaQP:%d  MaxBitRate %3d.%03dM changepos=%d\n",
                      pstRcParam->u8MinIQp, pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp,
                      pstRcParam->s8IQPDelta, pstRcParam->u32BitRate / 1000000, pstRcParam->u32BitRate / 1000 % 1000,
                      pstRcParam->u8ChangePos);
                break;
            case E_HAL_RC_MODE_AVBR:
                pFunc(handle,
                      "       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  MaxBitRate=%3d.%03dM  MinStillPercent=%d  MaxStillQP=%d  "
                      "MotionSensitivity=%d\n",
                      pstRcParam->u8MinIQp, pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp,
                      pstRcParam->s8IQPDelta, pstRcParam->u32BitRate / 1000000, pstRcParam->u32BitRate / 1000 % 1000,
                      pstRcParam->u8MinStillPercent, pstRcParam->u8MaxStillQp, pstRcParam->u8MotionSensitivity);
                break;
            case E_HAL_RC_MODE_CVBR:
                pFunc(handle,
                      "       IQP:%d-%d  PQP:%d-%d  QPdelta:%d  MaxBitRate=%3d.%03dM  Time(ST:%d/LT:%d) "
                      "LTBitrate(Min:%3d.%03dM/Max:%3d.%03dM)\n",
                      pstRcParam->u8MinIQp, pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp,
                      pstRcParam->s8IQPDelta, pstRcParam->u32BitRate / 1000000, pstRcParam->u32BitRate / 1000 % 1000,
                      pstRcParam->u32ShortTermStatsTime, pstRcParam->u32LongTermStatsTime,
                      pstRcParam->u32LongTermMinBitRate / 1000000, pstRcParam->u32LongTermMinBitRate / 1000 % 1000,
                      pstRcParam->u32LongTermMaxBitRate / 1000000, pstRcParam->u32LongTermMaxBitRate / 1000 % 1000);
                break;
            case E_HAL_RC_MODE_UBR:
            case E_HAL_RC_MODE_FIXQP:
                pFunc(handle, "       IQP:%d  PQP:%d\n", pstRcParam->u8IQp, pstRcParam->u8PQp);
                break;
            default:
                break;
        }
    }
    _DrvVencProcUnlock(pstDrvVencDev, u8Locked);
    return 0;
}

int _DrvVencProcShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask)
{
    ST_DrvVencDev *     pstDrvVencDev;
    ST_DrvVencCtx *     pstCtx;
    ST_HalSeqParam *    pstSeqParam;
    ST_HalFrameParam *  pstFrameParam;
    ST_HalRcParam *     pstRcParam;
    u16                 u16CtxCnt;
    ST_HalIntraRefresh *pstIntraRefresh;
    uint32              u32DevId       = 0;
    uint32 u32FrmRateDen;
    uint8 u8Locked;

    pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    if (!pstDrvVencDev)
    {
        VenLogE("error devid%d \n", u32DevId);
        return 0;
    }
    _DrvVencProcLock(pstDrvVencDev, &u8Locked);
    for (u16CtxCnt = 0; u16CtxCnt < VENC_CTX_NUM; u16CtxCnt++)
    {
        u16 i;

        if (u32ChannelBitMask && (u16CtxCnt >= 32 || !(u32ChannelBitMask & (1U << u16CtxCnt))))
        {
            continue;
        }
        pstCtx = pstDrvVencDev->pContext[u16CtxCnt];
        if (!pstCtx)
        {
            continue;
        }
        pstSeqParam   = &pstCtx->stSeqParam;
        pstFrameParam = &pstCtx->stFrameParam;
        pstRcParam    = &pstSeqParam->stRcParam;
        u32FrmRateDen = pstRcParam->u32SrcFrmRateDen ? pstRcParam->u32SrcFrmRateDen : 1;
        pFunc(handle, "-------------------------------------------------------------------------------------\n");
        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s %8s %8s\n", "Base", "Dev_id", "Ctx_id", "Width", "Height", "CROP_X",
              "CROP_Y", "GOP", "FPS");
        pFunc(handle, "             %8u %8u %8d %8d %8d %8d %8d %6u.%01u\n", pstDrvVencDev->u32DevId, pstSeqParam->u8CtxId,
              pstSeqParam->stResParam.u16EncWidth, pstSeqParam->stResParam.u16EncHeight, pstSeqParam->stResParam.u16CropX,
              pstSeqParam->stResParam.u16CropY, pstRcParam->u32IntraPeriod,
              pstRcParam->u32SrcFrmRateNum / u32FrmRateDen,
              pstRcParam->u32SrcFrmRateNum * 100 / u32FrmRateDen % 100);
        if (pstCtx->pstPrevCtx)
        {
            ST_DrvVencCtx *pstPrevCtx = pstCtx->pstPrevCtx;

            pFunc(handle, "%-12s:%8s %8s %8s\n", "PreChn", "Ctxid", "Width", "Height");
            pFunc(handle, "             %8d %8d %8d\n", pstPrevCtx->u8CtxId, pstPrevCtx->stSeqParam.stResParam.u16SourceWidth,
                  pstPrevCtx->stSeqParam.stResParam.u16SourceHeight);
        }
        if (pstCtx->pstNextCtx)
        {
            ST_DrvVencCtx *pstNextCtx = pstCtx->pstNextCtx;

            pFunc(handle, "%-12s:%8s %8s %8s\n", "NextChn", "Ctxid", "Width", "Height");
            pFunc(handle, "             %8d %8d %8d\n", pstNextCtx->u8CtxId, pstNextCtx->stSeqParam.stResParam.u16SourceWidth,
                  pstNextCtx->stSeqParam.stResParam.u16SourceHeight);
        }

        pFunc(handle, "%-12s:%8s %8s         %17s  %16s\n", "BsInfo", "Miu", "Size(B)", "RealKbps(2/6sec)",
              "RealFps(2/6sec)");
        pFunc(handle, "             %8u %8d         %8d/%-8d %6u.%02u/%u.%02u\n", 0,
              pstFrameParam->stCurFrameDoneInfo.s32BitStreamSize / 8, pstCtx->stRcStat[0].u32Kbps, pstCtx->stRcStat[1].u32Kbps,
              pstCtx->stRcStat[0].u32FpsX100 / 100, pstCtx->stRcStat[0].u32FpsX100 % 100,
              pstCtx->stRcStat[1].u32FpsX100 / 100, pstCtx->stRcStat[1].u32FpsX100 % 100);

        pFunc(handle, "%-12s:%8s %8s %8s %8s %10s %12s %8s %8s %13s %8s %8s\n", "EncTime(ms)", "Total", "Fire", "Isr", "Done",
              "Isr->Done", "Done->Start", "I-frame", " P-frame", "Hw(ms)I/P", "MaxI(ms)", "MaxP(ms)");
        for (i = 0; i < 2; i++)
        {
            pFunc(handle,
                  "             %5u.%02u %5u.%02u %5u.%02u %5u.%02u %7u.%02u %9u.%02u %5u.%02u %5u.%02u %3u.%02u/%3u.%02u "
                  "%5u.%02u %5u.%02u %8s\n",
                  pstCtx->stRcStat[i].u32AvTimeMs / 100, pstCtx->stRcStat[i].u32AvTimeMs % 100,
                  pstCtx->stRcStat[i].u32AvFireTimeMs / 100, pstCtx->stRcStat[i].u32AvFireTimeMs % 100,
                  pstCtx->stRcStat[i].u32AvIsrTimeMs / 100, pstCtx->stRcStat[i].u32AvIsrTimeMs % 100,
                  pstCtx->stRcStat[i].u32AvDoneTime / 100, pstCtx->stRcStat[i].u32AvDoneTime % 100,
                  pstCtx->stRcStat[i].u32AvIsrDoneTime / 100, pstCtx->stRcStat[i].u32AvIsrDoneTime % 100,
                  pstCtx->stRcStat[i].u32AvDoneStartTime / 100, pstCtx->stRcStat[i].u32AvDoneStartTime % 100,
                  pstCtx->stRcStat[i].u32AvIIsrTimeMs / 100, pstCtx->stRcStat[i].u32AvIIsrTimeMs % 100,
                  pstCtx->stRcStat[i].u32AvPIsrTimeMs / 100, pstCtx->stRcStat[i].u32AvPIsrTimeMs % 100,
                  pstCtx->stRcStat[i].u32IHwTimeMs / 100, pstCtx->stRcStat[i].u32IHwTimeMs % 100,
                  pstCtx->stRcStat[i].u32PHwTimeMs / 100, pstCtx->stRcStat[i].u32PHwTimeMs % 100,
                  pstCtx->stRcStat[i].u32MaxITimeMs / 100, pstCtx->stRcStat[i].u32MaxITimeMs % 100,
                  pstCtx->stRcStat[i].u32MaxPTimeMs / 100, pstCtx->stRcStat[i].u32MaxPTimeMs % 100,
                  i == 0 ? "(2 Sec)" : "(6 Sec)");
        }

        pFunc(handle, "%-12s:%8s %8s %8s %8s %20s\n",
              pstSeqParam->stDpbBufPool.u8SaveBuf ? "RduBuf-Norm"
                                                  : (pstSeqParam->stDpbBufPool.u8LtrISaveBuf ? "RduBuf-LtrI" : "RduBuf-None"),
              "Y", "UV", "Y-Hit", "UV-Hit", "CompressRate-Y/UV");
        for (i = 0; i < 3; i++)
        {
            int    s32PicSize = pstSeqParam->stResParam.u16EncWidth * pstSeqParam->stResParam.u16EncHeight;
            uint32 u32RatioY  = s32PicSize ? (uint64)pstCtx->stRecStat[i].u32MaxRecYSize * 10000 / s32PicSize : 0;
            uint32 u32RatioUv = s32PicSize ? (uint64)pstCtx->stRecStat[i].u32MaxRecUvSize * 10000 / (s32PicSize / 2) : 0;

            if (i == 0)
            {
                pFunc(handle, "             %8u %8u %8u %8u          %2u.%02u/%2u.%02u %8s\n",
                      pstSeqParam->stDpbBufPool.u8SaveBuf ? pstSeqParam->u8RecYRatio : 100,
                      pstSeqParam->stDpbBufPool.u8SaveBuf ? pstSeqParam->u8RecUvRatio : 68,
                      pstCtx->stRecStat[0].u32RecYOverflowCnt, pstCtx->stRecStat[0].u32RecUvOverflowCnt, u32RatioY / 100,
                      u32RatioY % 100, u32RatioUv / 100, u32RatioUv % 100, "(2 Sec)");
            }
            else
            {
                pFunc(handle, "                               %8u %8u          %2u.%02u/%2u.%02u %8s\n",
                      pstCtx->stRecStat[i].u32RecYOverflowCnt, pstCtx->stRecStat[i].u32RecUvOverflowCnt, u32RatioY / 100,
                      u32RatioY % 100, u32RatioUv / 100, u32RatioUv % 100, i == 1 ? "(6 Sec)" : "(total)");
            }
        }

        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s %8s %8s %8s\n", "CntInfo", "FrmCnt", "Fire", "Done", "ISR", "DoneISR",
              "FireIn", "Fireout", "DoneIn", "Doneout");
        pFunc(handle, "             %8u %8u %8u %8u %8u %8u %8u %8u %8u\n", pstFrameParam->u32FrameCnt, pstCtx->u32FireCnt,
              pstCtx->u32DoneCnt, pstDrvVencDev->u32DevIsrCnt, pstDrvVencDev->u32DevDoneIsrCnt, pstCtx->u32FireinCnt,
              pstCtx->u32FireoutCnt, pstCtx->u32DoneinCnt, pstCtx->u32DoneoutCnt);

        pFunc(handle, "%-12s:%8s %8s %8s %14s %13s %13s %8s %8s\n", "RC", "RcMode", "SliceQp", "AveQp", "LastGOP(Byte)",
              "iQp[min:max]", "pQp[min:max]", "QPdelta", "BitRate");
        pFunc(handle, "             %8s %8d %8d %14llu     [%3d:%3d]     [%3d:%-3d] %8d  %d.%03dM\n",
              _DrvVencProcRcModeName(pstRcParam->eRcMode), pstFrameParam->stCurFrameRcInfo.u8SliceQp,
              pstFrameParam->stCurFrameDoneInfo.u32AvgQp, pstCtx->stVencStat.u64GopByte, pstRcParam->u8MinIQp,
              pstRcParam->u8MaxIQp, pstRcParam->u8MinPQp, pstRcParam->u8MaxPQp, pstRcParam->s8IQPDelta,
              pstRcParam->u32BitRate / 1000000, pstRcParam->u32BitRate / 1000 % 1000);

        pFunc(handle, "%-12s:%8s %9s %9s %9s %9s %9s %9s\n", "Roi/Map", "QPmap", "AbsQpmap", "ForcMode", "LamdKeep",
              "CusKeep", "BGFpsSrc", "BGFpsDst");
        pFunc(handle, "             %8s %9d %9d %9d %9d %9d %9d\n",
              pstFrameParam->stCurFrameMapInfo.u8QpMapEnable ? "on" : "off", pstSeqParam->stCustomMapCfg.u8AbsQpmap,
              pstSeqParam->stCustomMapCfg.u8ForceModeEnable, pstFrameParam->stCurFrameMapInfo.u32LambdaMapAddrStayeFraNum,
              pstFrameParam->stCurFrameMapInfo.u32CusMapAddrStayeFraNum, pstSeqParam->stCustomMapCfg.stBgFps.s32SrcFrameRate,
              pstSeqParam->stCustomMapCfg.stBgFps.s32DstFrameRate);
        if (pstSeqParam->stCustomMapCfg.u32RoiEnable)
        {
            int           s32RoiIdx;
            ST_HalRoiIdx *pstRoiIdx;

            pFunc(handle, "             %8s:%4s %4s %4s %4s %4s\n", "ROI", "x", "y", "w", "h", "qp");
            for (s32RoiIdx = 0; s32RoiIdx < 16; s32RoiIdx++)
            {
                if (pstSeqParam->stCustomMapCfg.u32RoiEnable & (1 << s32RoiIdx))
                {
                    pstRoiIdx = &pstSeqParam->stCustomMapCfg.stRoiIndex[s32RoiIdx];
                    pFunc(handle, "             %8d:%4d %4d %4d %4d %4d\n", s32RoiIdx, pstRoiIdx->u16PosX, pstRoiIdx->u16PosY,
                          pstRoiIdx->u16RecW, pstRoiIdx->u16RecH, pstRoiIdx->u16RoiQp - (pstSeqParam->stCustomMapCfg.u8AbsRoi ? 0 : 32));
                }
            }
        }

        pFunc(handle, "%-12s:%8s:0x%llx %8s:0x%llx %9s:0x%llx %8s:0x%llx %8s:0x%llx\n", "InOutput", "BufY",
              pstFrameParam->stInputBuf[0].u64PhyAddr, "BufC", pstFrameParam->stInputBuf[1].u64PhyAddr, "OutPutes",
              pstFrameParam->stOutputBuf.u64PhyAddr, "OutPutY", pstSeqParam->stScdnInfo.u64OutputBuffBaseY, "OutPutUV",
              pstSeqParam->stScdnInfo.u64OutputBuffBaseC);
        pFunc(handle, "%-12s:%8s:0x%x %8s:0x%x %8s:0x%x\n", "CMDQ", "bank", pstDrvVencDev->u32CmdqRegBase, "start",
              pstFrameParam->u32MemCmdqStartAddr, "end", pstFrameParam->u32MemCmdqEndAddr);

        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s %8s %8s\n", "Ring&Ref", "InIfc", "InRing", "RefRing", "Tmvp", "Type",
              "GopLay", "ltrRef", "EarlyT");
        pFunc(handle, "             %8s %6s/%1d %8s %8s %8s %8s %8s %8d\n",
              pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC ? "on" : "off",
              pstSeqParam->stInputRing.u8InputRingEnable
                  ? (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA ? "MultiR" : "???")
                  : "off",
              pstSeqParam->stInputRing.eInputRingBufMode, pstSeqParam->u8RecRefRingEnable ? "on" : "off",
              pstSeqParam->u8TmvpEnable ? "on" : "off", pstFrameParam->u16Poc ? "P" : "I",
              pstSeqParam->eRefLayerMode == E_HAL_GOP_LAYER_NORMAL
                  ? "Normal"
                  : (pstSeqParam->eRefLayerMode == E_HAL_GOP_LAYER_TWO ? "Two" : "Three"),
              pstSeqParam->u8LongTermFlag ? "on" : "off", pstSeqParam->u8EarlyTerminateEnable);

        pstIntraRefresh = &pstSeqParam->stIntraRefresh;
        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s %8s\n", "IntraRefresh", "LineNum", "SliceNm", "FrameEn", "Mb", "YPosEnd",
              "Ymin", "Ymax");
        pFunc(handle, "             %8d %8d %8s %8d %8d %8d %8d\n", pstIntraRefresh->u8IntraRefreshLineNum,
              pstIntraRefresh->u8IntraRefreshFrameSliceNum, pstIntraRefresh->u8IntraRefreshFrameEn ? "on" : "off",
              pstIntraRefresh->u8IntraRefreshMb, pstIntraRefresh->u8IntraRefreshPictureYPosEnd,
              pstIntraRefresh->u8IntraRefreshYPosMin, pstIntraRefresh->u8IntraRefreshYPosMax);

        pFunc(handle, "%-12s:%8s %8s %8s %8s %9s\n", "Sad/Scdn", "SadEn", "SadW", "SadH", "Scdn", "ScdnMode");
        pFunc(handle, "             %8d %8d %8d %8s   0x%x\n", pstSeqParam->stSadInfo.u8SADEnable,
              pstSeqParam->stSadInfo.eHScaleDownMode, pstSeqParam->stSadInfo.eVScaleDownMode,
              pstFrameParam->u8OutputYuv == 1 && pstFrameParam->u8OutputEs == 0
                  ? "only"
                  : (pstFrameParam->u8OutputYuv == 1 && pstFrameParam->u8OutputEs == 1 ? "on" : "off"),
              g_u32ScdnMode);

        pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %8s\n", "Cycle/ReEnc", "LastI", "LastP", "MaxI", "MaxP", "IThr(b)",
              "PThr(b)");
        pFunc(handle, "             %8u %8u %8u %8u %8u %8u\n", pstCtx->stVencStat.u32LastIFrameCycle,
              pstCtx->stVencStat.u32LastPFrameCycle, pstCtx->stVencStat.u32MaxIFrameCycle,
              pstCtx->stVencStat.u32MaxPFrameCycle, pstSeqParam->stFrmThrParam.u32IFrmSizeThr,
              pstSeqParam->stFrmThrParam.u32PFrmSizeThr);

        pFunc(handle, "%-12s:%8s %13s\n", "Debreath", "Enable", "Strength-0/1");
        pFunc(handle, "             %8u %6u/%-6u\n", pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable,
              pstSeqParam->stDeflickerSeqParam.eDeflickerHwLevel, pstSeqParam->stDeflickerSeqParam.u8RcDeflickerLevel);

        if (pstCtx->eVencEngType == 1)
        {
            pFunc(handle, "%-12s:%8s %8s %8s %8s %8s %11s\n", "Misc", "Profile", "Entropy", "DbkDis", "Alpha", "Beta",
                  "CbQpOffset");
            pFunc(handle, "             %8s %8s %8u %8u %8u %11u\n",
                  pstSeqParam->stProfileFeature.eProfile == 66
                      ? "Base"
                      : (pstSeqParam->stProfileFeature.eProfile == 77 ? "Main" : "High"),
                  pstSeqParam->stProfileFeature.u8EntropyMode ? "CABAC" : "CAVLC", pstSeqParam->stDblkParam.u8DisableDblk,
                  pstSeqParam->stDblkParam.s8AlphaOffsetDiv2, pstSeqParam->stDblkParam.s8BetaOffsetDiv2,
                  pstSeqParam->stTransParam.s8CbQpOffset);
        }
        else if (pstCtx->eVencEngType == 2)
        {
            pFunc(handle, "%-12s:%8s %8s %8s %8s %11s %11s %9s\n", "Misc", "DbkDis", "Alpha", "Beta", "Sao", "CbQpOffset",
                  "CrQpOffset", "Transkip");
            pFunc(handle, "            %8d %8d %8d %8d %11d %11d %9d\n", pstSeqParam->stDblkParam.u8DisableDblk,
                  pstSeqParam->stDblkParam.s8AlphaOffsetDiv2, pstSeqParam->stDblkParam.s8BetaOffsetDiv2,
                  pstSeqParam->u8SaoEnFlag, pstSeqParam->stTransParam.s8CbQpOffset, pstSeqParam->stTransParam.s8CrQpOffset,
                  pstSeqParam->u8TransformSkip);
        }
        HalVencRcShowVenParaInfo(pFunc, handle, pstSeqParam, pstCtx->pstRcSeqParam);
    }
    _DrvVencProcUnlock(pstDrvVencDev, u8Locked);
    return 0;
}

void MI_VENC_Wrapper_Venc50ProcShowExlog(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    pFunc(pHandle, "mhal vcodec  dump ramlog usage\n");
    pFunc(pHandle, "echo ramlog [0 or 1] > /proc/mi_modules/mi_venc/debug_hal/ex_log 1:dump ramlog on  0: dump ramlog off\n");
    pFunc(pHandle, "echo ramlog 1 path > /proc/mi_modules/mi_venc/debug_hal/ex_log dump ramlog to specified path\n");
    pFunc(pHandle, "echo rclog [level] [ctxId] > /proc/mi_modules/mi_venc/debug_hal/ex_log enable rc log\n\
                     level bits:\
                    0xff: open all level\
                    ");
}

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteRamlog(uint8 *u8TempTag, uint32 u328DumpRamCtrl, uint8 *u8Path)
{
    if (DrvVenc50GetDev(0) == NULL)
    {
        return E_CODEC_RET_FAIL;
    }
    if (u328DumpRamCtrl == 1)
    {
        DrvVencStarRamlogthread(u8Path);
    }
    else if (u328DumpRamCtrl == 0)
    {
        DrvVencStopRamlogthread();
    }
    return 0;
}

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteRclog(uint8 *u8TempTag, uint32 u32Enable, uint32 u32RcLogCtxNum)
{
    g_u32RcLogCtx   = u32RcLogCtxNum;
    g_u32RcLogLevel = u32Enable;
    return 0;
}

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteMultiRingEntryLog(uint8 *u8TempTag, uint32 u32Enable)
{
    g_u32MultiEntryLogEnable = u32Enable;
    return 0;
}

void MI_VENC_Wrapper_Venc50ProcShowLogCtl(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    pFunc(pHandle, "VenLogLv: %u\n", g_u32VenLogLevel);
}

void MI_VENC_Wrapper_Venc50ProcWriteLogCtl(uint32 u32LogLevel)
{
    g_u32VenLogLevel = u32LogLevel;
}

void MI_VENC_Wrapper_Venc50ProcShowVenParaCfgPath(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    pFunc(pHandle, "proc set ven_para_cfg usage:\n");
    pFunc(pHandle, "echo default_path path > /proc/mi_modules/mi_venc/debug_hal/ven_para_cfg # set rc cfg file path\n");
    pFunc(pHandle, "echo update_path path dev_id chn_id > /proc/mi_modules/mi_venc/debug_hal/ven_para_cfg # set rand cfg from "
                   "file path in chn_id\n");
    pFunc(pHandle, "echo output_path path dev_id chn_id > /proc/mi_modules/mi_venc/debug_hal/ven_para_cfg # set output cfg "
                   "file path for save params\n");
    pFunc(pHandle, "\nven_para_cfg_path info:\n");
    pFunc(pHandle, "ven_para_cfg path  %s\n", g_u8VenParaCfgPath);
}

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteVenParaCfgUpdatePath(uint32 u32DevId, uint32 u32CtxId, uint8 *u8TempTag, uint8 *u8Path)
{
    ST_DrvVencDev *pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    ST_DrvVencCtx *pstCtx;
    MI_S32         s32Ret = -1;
    uint8          u8Locked;

    if (!pstDrvVencDev)
    {
        return -1;
    }
    _DrvVencProcLock(pstDrvVencDev, &u8Locked);
    pstCtx = _DrvVencProcGetCtx(u32DevId, u32CtxId);
    if (pstCtx)
    {
        s32Ret = DrvVencCtxSetVenParaCfgUpdatePath(pstCtx, u8Path);
    }
    _DrvVencProcUnlock(pstDrvVencDev, u8Locked);
    return s32Ret;
}

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteVenParaCfgOutputPath(uint32 u32DevId, uint32 u32CtxId, uint8 *u8TempTag, uint8 *u8Path)
{
    ST_DrvVencDev *pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    ST_DrvVencCtx *pstCtx;
    MI_S32         s32Ret = -1;
    uint8          u8Locked;

    if (!pstDrvVencDev)
    {
        return -1;
    }
    _DrvVencProcLock(pstDrvVencDev, &u8Locked);
    pstCtx = _DrvVencProcGetCtx(u32DevId, u32CtxId);
    if (pstCtx)
    {
        s32Ret = DrvVencCtxOutputVenParaCfg(pstCtx, u8Path);
    }
    _DrvVencProcUnlock(pstDrvVencDev, u8Locked);
    return s32Ret;
}
