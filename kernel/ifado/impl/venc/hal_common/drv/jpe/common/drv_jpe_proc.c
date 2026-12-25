#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/ifado/jpe/inc/hal_jpe_defs.h"
#include "../../pub/mi_jpe_wrapper.h"
#include "../sstar_v3/inc/drv_jpe_ctx.h"
#include "../sstar_v3/inc/drv_jpe_dev.h"
#include "cam_os_wrapper.h"

#define JPE_MAX_CTX_NUM       64
#define JPE_PROC_LINE_LEN     256
#define JPE_BSP_RING_HW_ENTRY 0x30

static int _DrvJpeProcCoreDumpDevInfo(PROC_PRINT pFunc, void *handle, JpeDev_t *pstJpeDev)
{
    JpeIos_t *      pstJpeIos;
    JpeCtx_t *      pstJpeCtx;
    ST_JpeRcParams *stJpeRcParams;
    int             i;
    E_JPE_RCMOD     eRcMode;
    uint32          u32CropW;
    uint32          u32CropH;
    uint32          u32Fps;
    uint8           u8MaxQF;
    uint8           u8MinQF;
    uint32          u32BitRate;
    uint32          s32ChangPos;
    input_mode_e    eInputMode;
    uint16          u16StrLen = JPE_PROC_LINE_LEN;
    char *          pLineStr;

    VEN_MEM_ALLOC(pLineStr, u16StrLen, 38);
    if (pLineStr == NULL)
    {
        VenLogE("pLineStr is null\n");
        return -1;
    }

    pstJpeIos = pstJpeDev->pstJpeIos;
    pFunc(handle, "Bank 0x%04X     ClkRate %d(MHz)\n", ((u32)pstJpeIos->u64BaseAddr & 0xffffff) >> 9, pstJpeDev->u32ClockRate / 1000000);
    pFunc(handle, "Codec: Dev/Ctx   FrmCnt  InputMode    CMDQ     {W    H     RC      RC-Params}(Enc)\n");
    pFunc(handle, "-------------------------------------------------------------------------------\n");
    for (i = 0; i < JPE_MAX_CTX_NUM; i++)
    {
        char   u8InputMode[16] = {0};
        uint16 u16LenUsed;

        pstJpeCtx = pstJpeDev->pJpeCtx[i];
        if (pstJpeCtx == NULL)
        {
            continue;
        }
        eInputMode = pstJpeCtx->stJpeCtxInOutBufParams.eInputMode;
        if (eInputMode == VENC_INPUT_NORMAL)
        {
            CamOsStrncpy(u8InputMode, "Frame", CamOsStrlen("Frame") + 1);
        }
        else if (eInputMode == VENC_INPUT_RING)
        {
            CamOsStrncpy(u8InputMode, "Ring", CamOsStrlen("Ring") + 1);
        }
        else if (eInputMode == VENC_INPUT_IMI)
        {
            CamOsStrncpy(u8InputMode, "Imi", CamOsStrlen("Imi") + 1);
        }
        u16LenUsed = CamOsSnprintf(pLineStr, u16StrLen, "JPE   %3d/%-2d %10llu  %8s    %px  ", pstJpeDev->u32DevId, pstJpeDev->pJpeCtx[i]->iIndex,
                                   pstJpeCtx->u64FrameNum, u8InputMode, pstJpeCtx->stJpeCtxInOutBufParams.pCmdq);

        stJpeRcParams = &pstJpeCtx->stJpeEncParams.stJpeRcParams;
        eRcMode       = stJpeRcParams->eRCMod;
        u32CropW      = pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropW;
        u32CropH      = pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropH;
        u32Fps        = stJpeRcParams->u32FrmRateNum / stJpeRcParams->u32FrmRateDen;
        if (eRcMode == JPE_RCMOD_CQP)
        {
            CamOsSnprintf(pLineStr + u16LenUsed, u16StrLen - u16LenUsed, "{%d %4d  CQP FPS:%d QFactor:%u}", u32CropW, u32CropH, u32Fps,
                          pstJpeCtx->stRCEncParam.u8FrameQf);
        }
        else if (eRcMode == JPE_RCMOD_CBR)
        {
            u32BitRate = stJpeRcParams->u32BitRate;
            u8MaxQF    = stJpeRcParams->u8MaxQFactor;
            u8MinQF    = stJpeRcParams->u8MinQFactor;
            CamOsSnprintf(pLineStr + u16LenUsed, u16StrLen - u16LenUsed, "{%d %4d  CBR FPS:%d BitR:%3d.%03dM QF:[%d/%d]}", u32CropW, u32CropH, u32Fps,
                          u32BitRate / 1000000, u32BitRate / 1000 % 1000, u8MinQF, u8MaxQF);
        }
        else if (eRcMode == JPE_RCMOD_VBR)
        {
            u32BitRate  = stJpeRcParams->u32BitRate;
            u8MaxQF     = stJpeRcParams->u8MaxQFactor;
            u8MinQF     = stJpeRcParams->u8MinQFactor;
            s32ChangPos = stJpeRcParams->s32ChangPos;
            CamOsSnprintf(pLineStr + u16LenUsed, u16StrLen - u16LenUsed, "{%d %4d  VBR FPS:%d BitR:%3d.%03dM QF:[%d/%d] ChangePos:%d}", u32CropW,
                          u32CropH, u32Fps, u32BitRate / 1000000, u32BitRate / 1000 % 1000, u8MinQF, u8MaxQF, s32ChangPos);
        }
        else
        {
            CamOsSnprintf(pLineStr + u16LenUsed, u16StrLen - u16LenUsed, "{%d %4d  NA}", u32CropW, u32CropH);
        }
        pFunc(handle, "%s\n", pLineStr);
    }
    VEN_MEM_FREE(pLineStr, 103);
    return 0;
}

static int _DrvJpeProcCoreDumpCtxInfo(PROC_PRINT pFunc, void *handle, JpeDev_t *pstJpeDev, uint32 u32ChannelBitMask)
{
    int               s32CtxCnt;
    JpeCtx_t *        pstJpeCtx;
    ST_JpeEncParams * pstEncParams;
    ST_JpeCtxMonitor *pstMonitor;
    int               i;

    for (s32CtxCnt = 0; s32CtxCnt < JPE_MAX_CTX_NUM; s32CtxCnt++)
    {
        if (u32ChannelBitMask != 0 && !(u32ChannelBitMask & (1 << s32CtxCnt)))
        {
            continue;
        }
        pstJpeCtx = pstJpeDev->pJpeCtx[s32CtxCnt];
        if (pstJpeCtx == NULL)
        {
            continue;
        }
        pstEncParams = &pstJpeCtx->stJpeEncParams;
        pstMonitor   = &pstJpeCtx->stJpeCtxMonitor;
        pFunc(handle, "JPE Dev%d-Ctx%d Info\n", pstJpeDev->u32DevId, s32CtxCnt);
        pFunc(handle, "    Input Info  : Mode:%-8s     Cmdq:0x%px Compress:%s Ring(line:%d Height:%d Idx:%d)\n",
              pstJpeCtx->stJpeCtxInOutBufParams.eInputMode == VENC_INPUT_NORMAL
                  ? "Frame"
                  : (pstJpeCtx->stJpeCtxInOutBufParams.eInputMode == VENC_INPUT_RING ? "Ring" : "Imi"),
              pstJpeCtx->stJpeCtxInOutBufParams.pCmdq, pstEncParams->u8CompressEnable ? "on" : "off",
              pstJpeCtx->stJpeCtxInOutBufParams.u16RingStartLine, pstJpeCtx->stJpeCtxInOutBufParams.u16RingHeight,
              pstJpeCtx->stJpeCtxInOutBufParams.u16FrameIndex);
        pFunc(handle, "    Input Buf   : Pitch:%7d    YAddr:0x%llx  CAddr:0x%llx\n", pstJpeCtx->stJpeCtxInOutBufParams.u32Pitch,
              pstJpeCtx->stJpeCtxInOutBufParams.u64miuYInputAddr, pstJpeCtx->stJpeCtxInOutBufParams.u64miuCInputAddr);
        pFunc(handle, "    Output Buf  : Size:%8d  MiuAddr:0x%llx  VirtAddr:0x%px\n", pstJpeCtx->stJpeCtxInOutBufParams.stJpeOutBuffer.uBufSize,
              pstJpeCtx->stJpeCtxInOutBufParams.stJpeOutBuffer.uMiuAddr, pstJpeCtx->stJpeCtxInOutBufParams.stJpeOutBuffer.pVirAddr);
        if (pstJpeCtx->u8OneEsRingEnable)
        {
            ST_BspRingHwEntry *pstBspRingEntry = pstJpeCtx->stBspOutputRing[0].stEntryBuffer.pVirAddr + JPE_BSP_RING_HW_ENTRY;

            pFunc(handle, "    BspRing     : EndAddr:0x%x Magic:0x%x Rptr:0x%x BaseAddr:0x%x Wptr:0x%x\n", pstBspRingEntry->u32EndAddr,
                  pstBspRingEntry->u32MagicNum, pstBspRingEntry->u32ReadPtr, pstBspRingEntry->u32BaseAddr, pstBspRingEntry->u32WritePtr);
        }
        pFunc(handle, "    ENCODE      :\n");
        if (pstEncParams->stJpeResolutionParams.u32Width == pstEncParams->stJpeResolutionParams.u32CropW
            && pstEncParams->stJpeResolutionParams.u32Height == pstEncParams->stJpeResolutionParams.u32CropH)
        {
            pFunc(handle, "    Res & Crop  : %dx%d[%s] Crop off\n", pstEncParams->stJpeResolutionParams.u32Width,
                  pstEncParams->stJpeResolutionParams.u32Height,
                  (pstEncParams->stJpeResolutionParams.eRawFormat == JPE_RAW_NV12 || pstEncParams->stJpeResolutionParams.eRawFormat == JPE_RAW_NV21)
                      ? "YUV420"
                      : "YUV422");
        }
        else
        {
            pFunc(handle, "    Res & Crop  : %dx%d[%s](%d %d %d %d)\n", pstEncParams->stJpeResolutionParams.u32Width,
                  pstEncParams->stJpeResolutionParams.u32Height,
                  (pstEncParams->stJpeResolutionParams.eRawFormat == JPE_RAW_NV12 || pstEncParams->stJpeResolutionParams.eRawFormat == JPE_RAW_NV21)
                      ? "YUV420"
                      : "YUV422",
                  pstEncParams->stJpeResolutionParams.u32CropOffsetX, pstEncParams->stJpeResolutionParams.u32CropOffsetY,
                  pstEncParams->stJpeResolutionParams.u32CropW, pstEncParams->stJpeResolutionParams.u32CropH);
        }
        pFunc(handle, "    RestartMark : Interval %d~Irq %s  DRI:%s  FrmSizeThr:%d HeaderRemove:%s  UserData len:%d\n",
              pstEncParams->stJpeRstMarkerParams.u32RestartIntervalRowCount, pstEncParams->stJpeRstMarkerParams.u8RstIrqEnable ? "on" : "off",
              pstJpeCtx->stJpeHeaderMarker.bDefaultDriEnable ? "on" : "off", pstEncParams->stJpeFrameCfgParams.uFrmSizeThr,
              pstEncParams->u8HeaderRemove ? "on" : "off", pstEncParams->stUserDataParams.uUserDataSize);
        pFunc(handle, "    QFactor     : %u[%u/%u]       FPS:%2d\n", pstJpeCtx->stRCEncParam.u8FrameQf, pstEncParams->stJpeRcParams.u8MinQFactor,
              pstEncParams->stJpeRcParams.u8MaxQFactor, pstEncParams->stJpeRcParams.u32FrmRateNum / pstEncParams->stJpeRcParams.u32FrmRateDen);
        pFunc(handle, "    Frame Count : %llu  HwTime(ms):%u Size(B):%d  Dbg:(cnt:%d Byte:%d)\n", pstJpeCtx->u64FrameNum,
              pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs, pstJpeCtx->stRCEncParam.u32EncBit / 8, pstJpeCtx->stRCEncParam.stSeq.s32DebugFramCnt,
              pstJpeCtx->stRCEncParam.stSeq.s32DebugTotalBit / 8);
        pFunc(handle,
              "    EncCnt      : Fire[%d/%d] Barri[%d/%d] Done[%d/%d] Cancel[%d/%d] Isr[%d] IsrDone[%d] IsrRFull[%d] IsrBufFull[%d]\n",
              pstMonitor->u32FireIn, pstMonitor->u32FireOut, pstMonitor->u32BarrierIn, pstMonitor->u32BarrierOut, pstMonitor->u32DoneIn,
              pstMonitor->u32DoneOut, pstMonitor->u32CancelIn, pstMonitor->u32CancelOut, pstJpeDev->stJpeDevMonitor.u32IsrCnt,
              pstJpeDev->stJpeDevMonitor.u32IsrDoneCnt, pstJpeDev->stJpeDevMonitor.u32IsrRingFullCnt, pstJpeDev->stJpeDevMonitor.u32IsrBufFullCnt);
        pFunc(handle, "    Real kbps   : %6d %6d(2/6 Sec)\n", pstMonitor->stTimeRecorder[0].u32Kbps, pstMonitor->stTimeRecorder[1].u32Kbps);
        pFunc(handle, "    Real FPS    : %2d.%02d  %2d.%02d(2/6 Sec)\n", pstMonitor->stTimeRecorder[0].u32FpsX100 / 100,
              pstMonitor->stTimeRecorder[0].u32FpsX100 % 100, pstMonitor->stTimeRecorder[1].u32FpsX100 / 100,
              pstMonitor->stTimeRecorder[1].u32FpsX100 % 100);
        pFunc(handle, "    EncTime(ms) : Total   Fire    Isr   Isr->Done    Done  Done->Start\n");
        for (i = 0; i < 2; i++)
        {
            pFunc(handle, "                 %3d.%02d  %2d.%02d  %3d.%02d  %2d.%02d       %2d.%02d  %2d.%02d      (%d Sec)\n",
                  pstMonitor->stTimeRecorder[i].u32AvTimeMs / 100, pstMonitor->stTimeRecorder[i].u32AvTimeMs % 100,
                  pstMonitor->stTimeRecorder[i].u32AvFireTimeMs / 100, pstMonitor->stTimeRecorder[i].u32AvFireTimeMs % 100,
                  pstMonitor->stTimeRecorder[i].u32AvIsrTimeMs / 100, pstMonitor->stTimeRecorder[i].u32AvIsrTimeMs % 100,
                  pstMonitor->stTimeRecorder[i].u64AvIsrDoneTime / 100, pstMonitor->stTimeRecorder[i].u64AvIsrDoneTime % 100,
                  pstMonitor->stTimeRecorder[i].u32AvDoneTime / 100, pstMonitor->stTimeRecorder[i].u32AvDoneTime % 100,
                  pstMonitor->stTimeRecorder[i].u64AvDoneStartTime / 100, pstMonitor->stTimeRecorder[i].u64AvDoneStartTime % 100, i == 0 ? 2 : 6);
        }
        for (i = 0; i < 2; i++)
        {
            ST_JpeEncTask *pstTask = &pstJpeCtx->tEncTaskQueue[i];

            pFunc(handle, "    Task-%d      : Used %d  Droped %d  FrmNum %lld QFactor:%u\n", i, pstTask->u8Used, pstTask->u8Droped, pstTask->u64FrmNum,
                  pstTask->u8FrameQf);
            if (pstTask->stResParam.u32Width == pstTask->stResParam.u32CropW && pstTask->stResParam.u32Height == pstTask->stResParam.u32CropH)
            {
                pFunc(handle, "    Res & Crop  : %dx%d[%s]  Crop off\n", pstTask->stResParam.u32Width, pstTask->stResParam.u32Height,
                      (pstTask->stResParam.eRawFormat == JPE_RAW_NV12 || pstTask->stResParam.eRawFormat == JPE_RAW_NV21) ? "YUV420" : "YUV422");
            }
            else
            {
                pFunc(handle, "    Res & Crop  : %dx%d[%s](%d %d %d %d)\n", pstTask->stResParam.u32Width, pstTask->stResParam.u32Height,
                      (pstTask->stResParam.eRawFormat == JPE_RAW_NV12 || pstTask->stResParam.eRawFormat == JPE_RAW_NV21) ? "YUV420" : "YUV422",
                      pstTask->stResParam.u32CropOffsetX, pstTask->stResParam.u32CropOffsetY, pstTask->stResParam.u32CropW,
                      pstTask->stResParam.u32CropH);
            }
            pFunc(handle, "    RestartMark : Interval %d~Irq %s FrmSizeThr:%d HeaderRemove:%s UserData len:%d\n", pstTask->u32RstRowCnt,
                  pstTask->u8RstIrqEnable ? "on" : "off", pstTask->u32FrmSizeThr, pstTask->u8HeaderRemove ? "on" : "off", pstTask->u32UserDataSize);
        }
    }
    return 0;
}

int _DrvJpeProcShowDevInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData)
{
    JpeDev_t *pstJpeDev;
    uint32    u32DevId = 0;

    pFunc(pHandle, "mem_cnt:%d\n", g_s32VenMemAllcReleaseCnt);
    pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);
    if (pstJpeDev != NULL)
    {
        CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
        _DrvJpeProcCoreDumpDevInfo(pFunc, pHandle, pstJpeDev);
        CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);
    }
    return 0;
}

int _DrvJpeProcShowCtxInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData, uint32 u32ChannelBitMask)
{
    JpeDev_t *pstJpeDev;
    uint32    u32DevId = 0;

    pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);
    if (pstJpeDev != NULL)
    {
        CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
        _DrvJpeProcCoreDumpCtxInfo(pFunc, pHandle, pstJpeDev, u32ChannelBitMask);
        CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);
    }
    return 0;
}
