#include <linux/seq_file.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../sstar_v3/inc/drv_jpe_dev.h"
#include "../sstar_v3/inc/drv_jpe_ctx.h"

#define VEN_MEM_CALLOC(ptr, size)      \
    do                                 \
    {                                  \
        g_s32VenMemAllcReleaseCnt++;   \
        ptr = CamOsMemCalloc(1, size); \
        if (ptr)                       \
            memset(ptr, 0, size);      \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define JPE_MAX_CTX_NUM 64

extern int g_s32VenMemAllcReleaseCnt;

int  DrvJpeProcCoreShowDevInfo(void *pstSeqFile, void *pVoid);
int  DrvJpeProcCoreShowCtxInfo(void *pstSeqFile, void *pVoid);
void DrvJpeProcCoreWriteCtxInfo(u32 s32DevId, u32 s32CtxId);
int  DrvJpeProcCoreProcRegister(JpeDev_t *pstJpeDev);
int  DrvJpeProcCoreProcUnRegister(JpeDev_t *pstJpeDev);

typedef struct
{
    struct CamOsListHead_t stList;
    JpeDev_t *             pstJpeDev;
} ST_JpeDevList;

static ST_JpeDevList g_stJpeDevList;
CamOsMutex_t         g_stJpeProcMutex;
static u32           g_u32JpeDevCnt        = 0;
static s32           g_s32ShowCtxInfoDevId = -1;
static s32           g_s32ShowCtxInfoCtxId = -1;

static inline void _DrvJpeProcCoreDumpDevInfo(JpeDev_t *pstJpeDev, struct seq_file *pstSeqFile)
{
    JpeIos_t *pstJpeIos;
    JpeCtx_t *pstJpeCtx;
    int       i;

    if (!pstJpeDev || !pstSeqFile)
        return;

    pstJpeIos = pstJpeDev->pstJpeIos;
    seq_printf(pstSeqFile, "Bank 0x%04X     ClkRate %d(Hz)\n", ((u32)pstJpeIos->u64BaseAddr & 0xffffff) >> 9,
               pstJpeDev->u32ClockRate);
    seq_printf(pstSeqFile, "DevId  CtxId     W     H     FrmCnt   RC    InputMode  QFactor  CMDQ \n");
    seq_printf(pstSeqFile,
               " ---------------------------------------------------------------------------------\n");

    for (i = 0; i < JPE_MAX_CTX_NUM; i++)
    {
        pstJpeCtx = pstJpeDev->pJpeCtx[i];
        if (!pstJpeCtx)
            continue;

        seq_printf(pstSeqFile, " %4d  %4d  %4d  %4d %10llu   %s     %s    %u  %p\n", pstJpeDev->u32DevId,
                   pstJpeCtx->iIndex, pstJpeCtx->stJpeEncParams[1].stJpeResolutionParams.u32CropW,
                   pstJpeCtx->stJpeEncParams[1].stJpeResolutionParams.u32CropH, pstJpeCtx->u64FrameNum,
                   pstJpeCtx->stJpeEncParams[1].stJpeRcParams.eRCMod == JPE_RCMOD_CQP
                       ? "CQP"
                       : (pstJpeCtx->stJpeEncParams[1].stJpeRcParams.eRCMod == JPE_RCMOD_CBR ? "CBR" : "VBR"),
                   pstJpeCtx->stJpeCtxInOutBufParams.eInputMode == VENC_INPUT_NORMAL
                       ? "FrameMode"
                       : (pstJpeCtx->stJpeCtxInOutBufParams.eInputMode == VENC_INPUT_RING
                              ? "RingMode"
                              : (pstJpeCtx->stJpeCtxInOutBufParams.eInputMode == VENC_INPUT_IMI ? "ImiMode"
                                                                                                : "Unknown")),
                   pstJpeCtx->stRCEncParam.u8FrameQf, pstJpeCtx->stJpeCtxInOutBufParams.pCmdq);
    }
}

static inline void _DrvJpeProcCoreDumpCtxInfo(JpeDev_t *pstJpeDev, struct seq_file *pstSeqFile, s32 s32DevId,
                                              s32 s32CtxId)
{
    int               s32CtxCnt;
    u8                u8ShowAll = 0;
    JpeCtx_t *        pstJpeCtx;
    ST_JpeEncParams * pstEncParams;
    ST_JpeCtxMonitor *pstMonitor;
    int               i;

    if (s32DevId < 0 || s32CtxId < 0)
        u8ShowAll = 1;

    for (s32CtxCnt = 0; s32CtxCnt < JPE_MAX_CTX_NUM; s32CtxCnt++)
    {
        pstJpeCtx = pstJpeDev->pJpeCtx[s32CtxCnt];
        if (!pstJpeCtx)
            continue;
        if (!u8ShowAll && !(s32DevId == pstJpeDev->u32DevId && s32CtxId == pstJpeCtx->iIndex))
            continue;

        pstEncParams = &pstJpeCtx->stJpeEncParams[1];
        pstMonitor   = &pstJpeCtx->stJpeCtxMonitor;

        seq_printf(pstSeqFile, "JPE Dev%d-Ctx%d Info\n", pstJpeDev->u32DevId, s32CtxCnt);
        seq_printf(pstSeqFile,
                   "    InputMod        : %s         Input Cmdq      : %16px          Input Decompress: %s\n",
                   pstJpeCtx->stJpeCtxInOutBufParams.eInputMode == VENC_INPUT_NORMAL
                       ? "FrameMode"
                       : (pstJpeCtx->stJpeCtxInOutBufParams.eInputMode == VENC_INPUT_RING ? "RingMode" : "ImiMode"),
                   pstJpeCtx->stJpeCtxInOutBufParams.pCmdq, pstEncParams->u8CompressEnable ? "on" : "off");
        seq_printf(
            pstSeqFile,
            "    Input Pitch     : %8d        Input YAddr     : 0x%016llx      Input CAddr     : 0x%016llx\n",
            pstJpeCtx->stJpeCtxInOutBufParams.u32Pitch, pstJpeCtx->stJpeCtxInOutBufParams.u64miuYInputAddr,
            pstJpeCtx->stJpeCtxInOutBufParams.u64miuCInputAddr);
        seq_printf(pstSeqFile,
                   "    Input RingLine  : %8d        Input RingHeight: %16d           Input FrmIdx    : %16d\n",
                   pstJpeCtx->stJpeCtxInOutBufParams.u16RingStartLine, pstJpeCtx->stJpeCtxInOutBufParams.u16RingHeight,
                   pstJpeCtx->stJpeCtxInOutBufParams.u16FrameIndex);
        seq_printf(pstSeqFile,
                   "    Output BufSize  : %8d        Output MiuAddr  : 0x%016llx      Output VirtAddr : %16px\n",
                   pstJpeCtx->stJpeCtxInOutBufParams.stJpeOutBuffer.uBufSize,
                   pstJpeCtx->stJpeCtxInOutBufParams.stJpeOutBuffer.uMiuAddr,
                   pstJpeCtx->stJpeCtxInOutBufParams.stJpeOutBuffer.pVirAddr);
        seq_printf(pstSeqFile, "    Resolution      : %d x %d [%s]\n", pstEncParams->stJpeResolutionParams.u32Width,
                   pstEncParams->stJpeResolutionParams.u32Height,
                   (pstEncParams->stJpeResolutionParams.eRawFormat == JPE_RAW_NV12
                    || pstEncParams->stJpeResolutionParams.eRawFormat == JPE_RAW_NV21)
                       ? "YUV420"
                       : "YUV422");

        if (pstJpeCtx->u8OneEsRingEnable)
        {
            ST_BspRingHwEntry *pstBspRingEntry =
                (ST_BspRingHwEntry *)pstJpeCtx->stBspOutputRing.stEntryBuffer.pVirAddr;

            seq_printf(pstSeqFile,
                       "    BspRing info : EndAddr 0x%x  Magic 0x%x  Rptr 0x%x  BaseAddr 0x%x  Wptr 0x%x\n",
                       pstBspRingEntry->u32EndAddr, pstBspRingEntry->u32MagicNum, pstBspRingEntry->u32ReadPtr,
                       pstBspRingEntry->u32BaseAddr, pstBspRingEntry->u32WritePtr);
        }

        if (pstEncParams->stJpeResolutionParams.u32Width == pstEncParams->stJpeResolutionParams.u32CropW
            && pstEncParams->stJpeResolutionParams.u32Height == pstEncParams->stJpeResolutionParams.u32CropH)
            seq_printf(pstSeqFile, "    SrcCrop      :  off\n");
        else
            seq_printf(pstSeqFile, "    SrcCrop      :  x_%d y_%d w_%d h_%d\n",
                       pstEncParams->stJpeResolutionParams.u32CropOffsetX,
                       pstEncParams->stJpeResolutionParams.u32CropOffsetY, pstEncParams->stJpeResolutionParams.u32CropW,
                       pstEncParams->stJpeResolutionParams.u32CropH);

        seq_printf(pstSeqFile, "    RestartMarker:  Interval %d ~ Irq %s ~ Default_DRI %s\n",
                   pstEncParams->u32RestartIntervalRowCount, pstEncParams->u8RstIrqEnable ? "on" : "off",
                   pstJpeCtx->stJpeHeaderMarker.bDefaultDriEnable ? "on" : "off");
        seq_printf(pstSeqFile, "    FrmSizeThr   :  %d     HeaderRemove :  %s    UserData :  len %d\n",
                   pstEncParams->stJpeFrameCfgParams.uFrmSizeThr, pstEncParams->u8HeaderRemove ? "on" : "off",
                   pstEncParams->stUserDataParams.uUserDataSize);
        seq_printf(pstSeqFile, "    FPS             : %2d\n",
                   pstEncParams->stJpeRcParams.u32FrmRateNum / pstEncParams->stJpeRcParams.u32FrmRateDen);
        seq_printf(pstSeqFile, "    Frame Count     : %llu\n", pstJpeCtx->u64FrameNum);
        seq_printf(pstSeqFile, "    Frame HwTime(ms): %u\n", pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs);
        seq_printf(pstSeqFile, "    QFactor         : %u[%u/%u]\n", pstJpeCtx->stRCEncParam.u8FrameQf,
                   pstEncParams->stJpeRcParams.u8MinQFactor, pstEncParams->stJpeRcParams.u8MaxQFactor);
        seq_printf(pstSeqFile, "    OutbufSize(Bit) : %d     EncBit(%d fram) : total %d\n",
                   pstJpeCtx->stRCEncParam.u32EncBit, pstJpeCtx->stRCEncParam.stSeq.s32DebugFramCnt,
                   pstJpeCtx->stRCEncParam.stSeq.s32DebugTotalBit);
        seq_printf(pstSeqFile,
                   "    EncCnt          : Fire[%d/%d] Barrier[%d/%d] Done[%d/%d]  Cancel[%d/%d]  Isr[%d]  IsrDone[%d]  "
                   "IsrRingFull[%d]  IsrBufFull[%d]\n",
                   pstMonitor->u32FireIn, pstMonitor->u32FireOut, pstMonitor->u32BarrierIn, pstMonitor->u32BarrierOut,
                   pstMonitor->u32DoneIn, pstMonitor->u32DoneOut, pstMonitor->u32CancelIn, pstMonitor->u32CancelOut,
                   pstJpeDev->stJpeDevMonitor.u32IsrCnt, pstJpeDev->stJpeDevMonitor.u32IsrDoneCnt,
                   pstJpeDev->stJpeDevMonitor.u32IsrRingFullCnt, pstJpeDev->stJpeDevMonitor.u32IsrBufFullCnt);
        seq_printf(pstSeqFile, "    Real kbps       : %6d %6d %6d %6d %6d (1/3/5/10/60 Sec)\n",
                   pstMonitor->stTimeRecorder[0].u32Kbps, pstMonitor->stTimeRecorder[1].u32Kbps,
                   pstMonitor->stTimeRecorder[2].u32Kbps, pstMonitor->stTimeRecorder[3].u32Kbps,
                   pstMonitor->stTimeRecorder[4].u32Kbps);
        seq_printf(
            pstSeqFile,
            "    Real FPS        : %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10/60 Sec)\n",
            pstMonitor->stTimeRecorder[0].u32FpsX100 / 100, pstMonitor->stTimeRecorder[0].u32FpsX100 % 100,
            pstMonitor->stTimeRecorder[1].u32FpsX100 / 100, pstMonitor->stTimeRecorder[1].u32FpsX100 % 100,
            pstMonitor->stTimeRecorder[2].u32FpsX100 / 100, pstMonitor->stTimeRecorder[2].u32FpsX100 % 100,
            pstMonitor->stTimeRecorder[3].u32FpsX100 / 100, pstMonitor->stTimeRecorder[3].u32FpsX100 % 100,
            pstMonitor->stTimeRecorder[4].u32FpsX100 / 100, pstMonitor->stTimeRecorder[4].u32FpsX100 % 100);
        seq_printf(pstSeqFile, "    Enc Time(ms)    : Total   Fire    Isr   Isr->Done    Done  Done->Start\n");
        for (i = 0; i < 2; i++)
        {
            seq_printf(pstSeqFile,
                       "                     %3d.%02d  %2d.%02d  %3d.%02d  %2d.%02d       %2d.%02d  %2d.%02d      (%d "
                       "Sec)\n",
                       pstMonitor->stTimeRecorder[i].u32AvTimeMs / 100, pstMonitor->stTimeRecorder[i].u32AvTimeMs % 100,
                       pstMonitor->stTimeRecorder[i].u32AvFireTimeMs / 100,
                       pstMonitor->stTimeRecorder[i].u32AvFireTimeMs % 100,
                       pstMonitor->stTimeRecorder[i].u32AvIsrTimeMs / 100,
                       pstMonitor->stTimeRecorder[i].u32AvIsrTimeMs % 100,
                       pstMonitor->stTimeRecorder[i].u64AvIsrDoneTime / 100,
                       pstMonitor->stTimeRecorder[i].u64AvIsrDoneTime % 100,
                       pstMonitor->stTimeRecorder[i].u32AvDoneTime / 100,
                       pstMonitor->stTimeRecorder[i].u32AvDoneTime % 100,
                       pstMonitor->stTimeRecorder[i].u64AvDoneStartTime / 100,
                       pstMonitor->stTimeRecorder[i].u64AvDoneStartTime % 100, i == 0 ? 1 : 3);
        }
        for (i = 0; i < 2; i++)
        {
            seq_printf(pstSeqFile, "    Task-%d       : Used %d  Droped %d  FrmNum %lld\n", i,
                       pstJpeCtx->tEncTaskQueue[i].u8Used, pstJpeCtx->tEncTaskQueue[i].u8Droped,
                       pstJpeCtx->tEncTaskQueue[i].u64FrmNum);
        }

        if (!u8ShowAll)
            break;
    }
}

int DrvJpeProcCoreShowDevInfo(void *pstSeqFile, void *pVoid)
{
    struct CamOsListHead_t *pstPos, *pstQ;
    ST_JpeDevList *         pstTemp;
    int                     s32DevCnt = 0;

    CamOsMutexLock(&g_stJpeProcMutex);
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstQ, &g_stJpeDevList.stList)
    {
        pstTemp = CAM_OS_LIST_ENTRY(pstPos, ST_JpeDevList, stList);
        s32DevCnt++;
        seq_printf(pstSeqFile, "JPE DevNum:%d mem_cnt:%d\n", s32DevCnt, g_s32VenMemAllcReleaseCnt);
        _DrvJpeProcCoreDumpDevInfo(pstTemp->pstJpeDev, pstSeqFile);
    }
    CamOsMutexUnlock(&g_stJpeProcMutex);

    return 0;
}

int DrvJpeProcCoreShowCtxInfo(void *pstSeqFile, void *pVoid)
{
    struct CamOsListHead_t *pstPos, *pstQ;
    ST_JpeDevList *         pstTemp;
    int                     s32DevCnt = 0;
    unsigned char           u8ShowAll = 0;

    CamOsMutexLock(&g_stJpeProcMutex);
    if (g_s32ShowCtxInfoDevId < 0 || g_s32ShowCtxInfoCtxId < 0)
        u8ShowAll = 1;
    if (u8ShowAll)
    {
        seq_printf(pstSeqFile, "Please Specify DevId and CtxId by Following Command:\n  echo [DevId] [CtxId] > "
                               "/proc/jpe/ctx_info  DevId and CtxId Pls cat /proc/jpe/dev_info\n");
        seq_printf(pstSeqFile, "Show All Ctx Info\n");
    }
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstQ, &g_stJpeDevList.stList)
    {
        pstTemp = CAM_OS_LIST_ENTRY(pstPos, ST_JpeDevList, stList);
        if (pstTemp && pstTemp->pstJpeDev)
            _DrvJpeProcCoreDumpCtxInfo(pstTemp->pstJpeDev, pstSeqFile, g_s32ShowCtxInfoDevId, g_s32ShowCtxInfoCtxId);
        s32DevCnt++;
        if (g_s32ShowCtxInfoDevId == s32DevCnt)
            break;
    }
    CamOsMutexUnlock(&g_stJpeProcMutex);

    return 0;
}

void DrvJpeProcCoreWriteCtxInfo(u32 s32DevId, u32 s32CtxId)
{
    CamOsMutexLock(&g_stJpeProcMutex);
    g_s32ShowCtxInfoDevId = s32DevId;
    g_s32ShowCtxInfoCtxId = s32CtxId;
    CamOsMutexUnlock(&g_stJpeProcMutex);
}

int DrvJpeProcCoreProcRegister(JpeDev_t *pstJpeDev)
{
    ST_JpeDevList *pstJpeDevList;

    CamOsMutexLock(&g_stJpeProcMutex);
    if (g_u32JpeDevCnt == 0)
        CAM_OS_INIT_LIST_HEAD(&g_stJpeDevList.stList);

    VEN_MEM_CALLOC(pstJpeDevList, sizeof(ST_JpeDevList));
    pstJpeDevList->pstJpeDev = pstJpeDev;
    CAM_OS_LIST_ADD_TAIL(&pstJpeDevList->stList, &g_stJpeDevList.stList);
    g_u32JpeDevCnt++;
    CamOsMutexUnlock(&g_stJpeProcMutex);

    return g_u32JpeDevCnt;
}

int DrvJpeProcCoreProcUnRegister(JpeDev_t *pstJpeDev)
{
    struct CamOsListHead_t *pstPos, *pstQ;
    ST_JpeDevList *         pstTemp;

    CamOsMutexLock(&g_stJpeProcMutex);
    if (g_u32JpeDevCnt > 0)
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstQ, &g_stJpeDevList.stList)
        {
            pstTemp = CAM_OS_LIST_ENTRY(pstPos, ST_JpeDevList, stList);
            if (pstTemp->pstJpeDev == pstJpeDev)
            {
                CAM_OS_LIST_DEL(pstPos);
                VEN_MEM_FREE(pstTemp);
            }
        }
        g_u32JpeDevCnt--;
    }
    CamOsMutexUnlock(&g_stJpeProcMutex);

    return g_u32JpeDevCnt;
}
