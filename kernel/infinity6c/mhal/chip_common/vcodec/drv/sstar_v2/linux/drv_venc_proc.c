#include <linux/fs.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/fwVPU_if.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../vpuapi/vpuapifunc.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../inc/drv_venc_proc.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_MEM_CALLOC(num, size)    \
    ({                               \
        g_s32VenMemAllcReleaseCnt++; \
        CamOsMemCalloc(num, size);   \
    })

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define VENC_PROC_MAX_CTX 64

extern int g_s32VenMemAllcReleaseCnt;

struct VencDevList_t
{
    struct CamOsListHead_t stList;
    MhalCodecDev *         pstMhalCodecDev;
};

typedef struct VencDevList_t VencDevList_t;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_MHE_DEFAULT;

CamOsMutex_t           g_stVencProcMutex;
static VencDevList_t   g_stVencDevList;
static u32             g_u32VencDevCnt       = 0;
struct proc_dir_entry *g_pstRootVencDir      = NULL;
static s32             g_s32ShowCtxInfoDevId = -1;
static s32             g_s32ShowCtxInfoCtxId = -1;
static s32             g_s32ShowDevInfoDevId = -1;

static ssize_t _DrvVencProcWriteDevInfo(struct file *pstFile, const char *pu8Buffer, size_t count, loff_t *pstPos)
{
    char     u8Buf[12] = "0x00000000\n";
    size_t   len       = min(count, sizeof(u8Buf) - 1);
    long int s32Value  = 0;

    if (CamOsCopyFromUpperLayer(u8Buf, (void *)pu8Buffer, len))
        return count;

    u8Buf[len] = '\0';
    if (sscanf(u8Buf, "%li", &s32Value) == 1)
    {
        CamOsMutexLock(&g_stVencProcMutex);
        g_s32ShowDevInfoDevId = s32Value;
        CamOsMutexUnlock(&g_stVencProcMutex);
    }

    return strnlen(u8Buf, len);
}

static int _DrvVencProcShowDevInfo(struct seq_file *pstFile, void *pPriv)
{
    int                     s32FpsNum;
    int                     s32FpsDen;
    int                     s32Fps;
    RcMode                  eRcMode;
    int                     s32IntraPeriod;
    int                     s32IntraQp;
    int                     s32PQp;
    int                     s32BitRate;
    int                     s32IMaxQp;
    int                     s32IMinQp;
    int                     s32PMaxQp;
    int                     s32PMinQp;
    int                     s32IQpDelta;
    int                     s32ChangePos;
    int                     s32MinSillPercent;
    int                     s32MotionSensitivity;
    int                     s32MotionResponseLevel;
    int                     s32MdDownSpeedRatio;
    int                     s32StillBitrateCompensate;
    int                     s32MdPercentage;
    int                     s32GradientLevel;
    EncResolution *         pstVencMaxSupportRes;
    codec3_info_t *         pstCodec3Device;
    struct CamOsListHead_t *pstPosition, *pstQ;
    VencDevList_t *         pstTmp;
    uint32                  u32InternalDevId;
    int                     s32CtxCnt;
    MhalVencCtx *           pstCtx;
    unsigned char           u8ShowAllDev  = 0;
    unsigned char           u8DevIdValid  = 0;
    MhalCodecDev *          pstMhalCodecDev;

    CamOsMutexLock(&g_stVencProcMutex);

    if (g_s32ShowDevInfoDevId == -1)
    {
        seq_printf(pstFile,
                   "Please Specify DevId by Following Command:\n echo [DevId] > /proc/mhe/dev_info\n");
        seq_printf(pstFile, "\nShow All Dev Info\n");
        u8ShowAllDev = 1;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(pstPosition, pstQ, &g_stVencDevList.stList)
    {
        pstTmp = CAM_OS_LIST_ENTRY(pstPosition, VencDevList_t, stList);
        if (!pstTmp || !pstTmp->pstMhalCodecDev)
            continue;

        pstMhalCodecDev  = pstTmp->pstMhalCodecDev;
        u32InternalDevId = pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId;
        if (!u8ShowAllDev && g_s32ShowDevInfoDevId != u32InternalDevId)
            continue;

        if (u32InternalDevId == 0)
        {
            pstCodec3Device      = DrvVcodecVdiGetDeviceInfo(u32InternalDevId);
            pstVencMaxSupportRes = &pstCodec3Device->stVencMaxSupportRes;

            seq_printf(
                pstFile,
                "VENC DevNum:%d  fw_ver:%llx  mem_mnt:%d  reset:%d  fw_reset:%d  base_addr:0x%llx  clk(vce_vpu_axi):%d(Hz)_%d(Hz)_%d(Hz)  cmdq_bank:0x%x\n",
                pstMhalCodecDev->pstVencDev->u32DevId, pstCodec3Device->u64FwVer, g_s32VenMemAllcReleaseCnt,
                pstMhalCodecDev->u32ResetNum[0], pstMhalCodecDev->u32ResetNum[1], pstCodec3Device->u64RegAddrBase,
                pstMhalCodecDev->pstVencDev->clkRate[0], pstMhalCodecDev->pstVencDev->clkRate[1],
                pstMhalCodecDev->pstVencDev->clkRate[2], pstCodec3Device->u32CmdqBank);
            seq_printf(pstFile, "pstCmdq=%px, CmdqId=%d, CmdqBank=0x%x\n", pstCodec3Device->pstCmdq,
                       pstCodec3Device->s32CmdqId, pstCodec3Device->u32CmdqBank);
            seq_printf(pstFile, "  clk(scdn):%d(Hz)\n", pstMhalCodecDev->pstVencDev->clkRate[3]);
            seq_printf(pstFile,
                       "  Codec DevId CtxId   W    H  MAX_W MAX_H RING      FrmCnt  RC   FPS   GOP  RC-Params\n");
            seq_printf(
                pstFile,
                "  -----------------------------------------------------------------------------------------\n");

            for (s32CtxCnt = 0; s32CtxCnt < VENC_PROC_MAX_CTX; s32CtxCnt++)
            {
                pstCtx = pstMhalCodecDev->pCtx[s32CtxCnt];
                if (!pstCtx)
                    continue;

                s32IntraPeriod   = pstCtx->pWaveParam->intraPeriod;
                s32FpsNum        = pstCtx->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
                s32FpsDen        = pstCtx->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1;
                eRcMode          = pstCtx->pOpenInfo->rcMode;
                s32IMaxQp        = pstCtx->pWaveParam->maxQpI;
                s32IMinQp        = pstCtx->pWaveParam->minQpI;
                s32PMaxQp        = pstCtx->pWaveParam->maxQpP;
                s32PMinQp        = pstCtx->pWaveParam->minQpP;
                s32IQpDelta      = pstCtx->pOpenInfo->s8IQpDelta;
                s32GradientLevel = pstCtx->pOpenInfo->u8GradientLevel;

                switch (eRcMode)
                {
                    case RC_MODE_INVALID:
                        s32IntraQp = pstCtx->pWaveParam->intraQP;
                        s32PQp     = pstCtx->pWaveParam->pframeQP;
                        s32Fps     = s32FpsNum * 100 / s32FpsDen;
                        seq_printf(
                            pstFile,
                            "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  CQP  %2d.%02d  %4d  IQP:%d  PQP:%d\n",
                            pstCtx->pOpenInfo->bitstreamFormat == STD_AVC ? "H264" : "H265", u32InternalDevId,
                            pstCtx->u8CtxId, pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight,
                            pstVencMaxSupportRes->s32Width, pstVencMaxSupportRes->s32Height,
                            pstCtx->pOpenInfo->subFrameSyncEnable, pstCtx->pOpenInfo->subFrameSyncMode,
                            pstCtx->u32EncCnt, s32Fps / 100, s32Fps % 100, s32IntraPeriod, s32IntraQp, s32PQp);
                        break;
                    case RC_MODE_CBR:
                        s32BitRate = pstCtx->pOpenInfo->bitRate;
                        s32Fps     = s32FpsNum * 100 / s32FpsDen;
                        seq_printf(
                            pstFile,
                            "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  CBR  %2d.%02d  %4d  BitR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta:%d gradient_level:%d\n",
                            pstCtx->pOpenInfo->bitstreamFormat == STD_AVC ? "H264" : "H265", u32InternalDevId,
                            pstCtx->u8CtxId, pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight,
                            pstVencMaxSupportRes->s32Width, pstVencMaxSupportRes->s32Height,
                            pstCtx->pOpenInfo->subFrameSyncEnable, pstCtx->pOpenInfo->subFrameSyncMode,
                            pstCtx->u32EncCnt, s32Fps / 100, s32Fps % 100, s32IntraPeriod, s32BitRate / 1000000,
                            (s32BitRate / 1000) % 1000, s32IMaxQp, s32IMinQp, s32PMaxQp, s32PMinQp, s32IQpDelta,
                            s32GradientLevel);
                        break;
                    case RC_MODE_VBR:
                        s32BitRate   = pstCtx->pOpenInfo->bitRate;
                        s32ChangePos = pstCtx->pOpenInfo->bitrateChangePosition;
                        s32Fps       = s32FpsNum * 100 / s32FpsDen;
                        seq_printf(
                            pstFile,
                            "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  VBR  %2d.%02d  %4d  MaxR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta:%d ChangePos: %d gradient_level:%d\n",
                            pstCtx->pOpenInfo->bitstreamFormat == STD_AVC ? "H264" : "H265", u32InternalDevId,
                            pstCtx->u8CtxId, pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight,
                            pstVencMaxSupportRes->s32Width, pstVencMaxSupportRes->s32Height,
                            pstCtx->pOpenInfo->subFrameSyncEnable, pstCtx->pOpenInfo->subFrameSyncMode,
                            pstCtx->u32EncCnt, s32Fps / 100, s32Fps % 100, s32IntraPeriod, s32BitRate / 1000000,
                            (s32BitRate / 1000) % 1000, s32IMaxQp, s32IMinQp, s32PMaxQp, s32PMinQp, s32IQpDelta,
                            s32ChangePos, s32GradientLevel);
                        break;
                    case RC_MODE_AVBR:
                        s32BitRate                = pstCtx->pOpenInfo->bitRate;
                        s32ChangePos              = pstCtx->pOpenInfo->bitrateChangePosition;
                        s32MinSillPercent         = pstCtx->pOpenInfo->u32MinStillPercent;
                        s32MotionSensitivity      = pstCtx->pOpenInfo->u32MotionSensitivity;
                        s32MotionResponseLevel    = pstCtx->pOpenInfo->u8MotionResponseLevel;
                        s32MdDownSpeedRatio       = pstCtx->pOpenInfo->u8MdDownSpeedRatio;
                        s32StillBitrateCompensate = pstCtx->pOpenInfo->u8StillBitrateCompensate;
                        s32MdPercentage           = pstCtx->encParam.u8MdPercentage;
                        s32Fps                    = s32FpsNum * 100 / s32FpsDen;
                        seq_printf(
                            pstFile,
                            "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d  %10d AVBR  %2d.%02d  %4d  MaxR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta: %d ChangePos:%d MinStillPercent:%d MotionSensitivity:%d MotionResponseLevel:%d MdDownSpeedRatio:%d StillBitrateCompensate:%d u8MdPercentage:%d  s32GradientLevel:%d\n",
                            pstCtx->pOpenInfo->bitstreamFormat == STD_AVC ? "H264" : "H265", u32InternalDevId,
                            pstCtx->u8CtxId, pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight,
                            pstVencMaxSupportRes->s32Width, pstVencMaxSupportRes->s32Height,
                            pstCtx->pOpenInfo->subFrameSyncEnable, pstCtx->pOpenInfo->subFrameSyncMode,
                            pstCtx->u32EncCnt, s32Fps / 100, s32Fps % 100, s32IntraPeriod, s32BitRate / 1000000,
                            (s32BitRate / 1000) % 1000, s32IMaxQp, s32IMinQp, s32PMaxQp, s32PMinQp, s32IQpDelta,
                            s32ChangePos, s32MinSillPercent, s32MotionSensitivity, s32MotionResponseLevel,
                            s32MdDownSpeedRatio, s32StillBitrateCompensate, s32MdPercentage, s32GradientLevel);
                        break;
                    case RC_MODE_UBR:
                        s32BitRate = pstCtx->pOpenInfo->bitRate;
                        s32Fps     = s32FpsNum * 100 / s32FpsDen;
                        seq_printf(
                            pstFile,
                            "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  UBR  %2d.%02d  %4d  BitR:%3d.%03dM\n",
                            pstCtx->pOpenInfo->bitstreamFormat == STD_AVC ? "H264" : "H265", u32InternalDevId,
                            pstCtx->u8CtxId, pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight,
                            pstVencMaxSupportRes->s32Width, pstVencMaxSupportRes->s32Height,
                            pstCtx->pOpenInfo->subFrameSyncEnable, pstCtx->pOpenInfo->subFrameSyncMode,
                            pstCtx->u32EncCnt, s32Fps / 100, s32Fps % 100, s32IntraPeriod, s32BitRate / 1000000,
                            (s32BitRate / 1000) % 1000);
                        break;
                    default:
                        break;
                }
            }
            u8DevIdValid = 1;
        }

        seq_printf(pstFile, "  DevId[%d] fw criticalMsg:%s\n", pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId,
                   pstMhalCodecDev->pShmDevInfo->criticalMsg);
        seq_printf(
            pstFile,
            "  DevId[%d] fw info        :  u32VpuClk [%u]   dump_log_cnt [%u]   buffer_align_err [%u]   H265VuiDataError [0x%x] H264VuiDataError [0x%x]\n",
            pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId, pstMhalCodecDev->pShmDevInfo->u32VpuClk,
            pstMhalCodecDev->pShmDevInfo->u32DumpLogCnt, pstMhalCodecDev->pShmDevInfo->u32BufferAlignErr,
            pstMhalCodecDev->pShmDevInfo->u32VuiDataError[0], pstMhalCodecDev->pShmDevInfo->u32VuiDataError[1]);
    }

    if (g_s32ShowDevInfoDevId != -1 && !u8DevIdValid && g_u32VencDevCnt)
        seq_printf(pstFile, "Dev%d is Invalid \n", g_s32ShowDevInfoDevId);

    CamOsMutexUnlock(&g_stVencProcMutex);

    return 0;
}

static int _DrvVencProcOpenDevInfo(struct inode *pstInode, struct file *pstFile)
{
    return single_open(pstFile, _DrvVencProcShowDevInfo, NULL);
}

static const struct proc_ops g_stVencProcOpsDevInfo = {
    .proc_open    = _DrvVencProcOpenDevInfo,
    .proc_read    = seq_read,
    .proc_write   = _DrvVencProcWriteDevInfo,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static void _DrvVencProcShowFwFramePerformance(struct seq_file *pstFile, VcodecFWPerformance_t *pstFwPerformance,
                                               char *pName)
{
    seq_printf(pstFile, "    %s :%4u.%03u %3u.%03u|%u.%03u %3u.%03u|%u.%03u %4u.%03u|%u.%03u %18u.%03u\n", pName,
               pstFwPerformance->uSeekTime / 1000, pstFwPerformance->uSeekTime % 1000,
               pstFwPerformance->uEncodingHwTime / 1000, pstFwPerformance->uEncodingHwTime % 1000,
               pstFwPerformance->uEncodingTime / 1000, pstFwPerformance->uEncodingTime % 1000,
               pstFwPerformance->uPackagingHwTime / 1000, pstFwPerformance->uPackagingHwTime % 1000,
               pstFwPerformance->uPackagingTime / 1000, pstFwPerformance->uPackagingTime % 1000,
               pstFwPerformance->uEncPacketTotalTime / 1000, pstFwPerformance->uEncPacketTotalTime % 1000,
               pstFwPerformance->uTotalTime / 1000, pstFwPerformance->uTotalTime % 1000,
               pstFwPerformance->uTimeEncStartToPackStart / 1000, pstFwPerformance->uTimeEncStartToPackStart % 1000);
}

static void _DrvVencProcShowFwStagePerformance(struct seq_file *pstFile, VcodecFWPerformance_t *pstFwPerformance,
                                               char *pName)
{
    seq_printf(pstFile, "    %s   :%4u.%03u  %8u.%03u  %8u.%03u  %8u.%03u %18u.%03u\n", pName,
               pstFwPerformance->uSeekTime / 1000, pstFwPerformance->uSeekTime % 1000,
               pstFwPerformance->uEncodingTime / 1000, pstFwPerformance->uEncodingTime % 1000,
               pstFwPerformance->uPackagingTime / 1000, pstFwPerformance->uPackagingTime % 1000,
               pstFwPerformance->uTotalTime / 1000, pstFwPerformance->uTotalTime % 1000,
               pstFwPerformance->uTimeEncStartToPackStart / 1000, pstFwPerformance->uTimeEncStartToPackStart % 1000);
}

static int _DrvVencProcShowCtxInfo(struct seq_file *pstFile, void *pPriv)
{
    struct CamOsListHead_t *pstPosition, *pstQ;
    VencDevList_t *         pstTmp;
    int                     s32CtxCnt        = 0;
    uint32                  u32InternalDevId = 0;
    unsigned char           u8ShowAllDev     = 0;
    unsigned char           u8ShowAllCtx     = 0;
    unsigned char           u8CtxIdValid     = 0;
    MhalVencCtx *           pstCtx;

    CamOsMutexLock(&g_stVencProcMutex);

    if (g_s32ShowCtxInfoDevId < 0)
        u8ShowAllDev = 1;
    if (g_s32ShowCtxInfoCtxId < 0)
        u8ShowAllCtx = 1;
    if (u8ShowAllDev && u8ShowAllCtx)
    {
        seq_printf(
            pstFile,
            "Please Specify DevId and CtxId by Command:echo [DevId] [CtxId] > /proc/mhe/ctx_info\nDevId and CtxId Pls cat /proc/mhe/dev_info -1 means show all\n");
        seq_printf(pstFile, "\nShow All Dev && Ctx Info\n");
    }

    CAM_OS_LIST_FOR_EACH_SAFE(pstPosition, pstQ, &g_stVencDevList.stList)
    {
        pstTmp = CAM_OS_LIST_ENTRY(pstPosition, VencDevList_t, stList);
        if (pstTmp && pstTmp->pstMhalCodecDev
            && (u8ShowAllDev || g_s32ShowCtxInfoDevId == pstTmp->pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId))
        {
            u32InternalDevId = pstTmp->pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId;
            if (u32InternalDevId == 0)
            {
                for (s32CtxCnt = 0; s32CtxCnt < VENC_PROC_MAX_CTX; s32CtxCnt++)
                {
                    pstCtx = pstTmp->pstMhalCodecDev->pCtx[s32CtxCnt];
                    if (pstCtx && (u8ShowAllCtx || g_s32ShowCtxInfoCtxId == s32CtxCnt))
                    {
                        int            s32FpsNum, s32FpsDen, s32Fps, s32IntraPeriod;
                        int            s32EncQp, s32IMinQp, s32IMaxQp, s32PMinQp, s32PMaxQp;
                        codec3_info_t *pstCodec3Device;
                        EncScdnInfo *  pstScdnInfo;
                        uint32         u32Size;
                        int            i;

                        s32IntraPeriod  = pstCtx->pWaveParam->intraPeriod;
                        s32EncQp        = pstCtx->u8Qp;
                        s32FpsNum       = pstCtx->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
                        s32FpsDen       = pstCtx->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1;
                        s32IMaxQp       = pstCtx->pWaveParam->maxQpI;
                        s32IMinQp       = pstCtx->pWaveParam->minQpI;
                        s32PMaxQp       = pstCtx->pWaveParam->maxQpP;
                        s32PMinQp       = pstCtx->pWaveParam->minQpP;
                        pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalDevId);
                        u32Size         = pstCtx->pOpenInfo->picWidth * pstCtx->pOpenInfo->picHeight;
                        pstScdnInfo     = &pstCtx->stEncOpsPara.stScdnInfo;

                        seq_printf(pstFile, "Venc Dev%d-Ctx%d-%s Info\n", u32InternalDevId, s32CtxCnt,
                                   pstCtx->pOpenInfo->bitstreamFormat == STD_AVC ? "H264" : "H265");
                        seq_printf(
                            pstFile,
                            "    Resolution   FPS    Gop Type State:Dev/Ctx Miu(W/T)    Size(Byte)   Cnt  Last_GOP_Size(byte)\n");
                        s32Fps = s32FpsNum * 100 / s32FpsDen;
                        seq_printf(
                            pstFile,
                            " Inf:%4dx%4d  %2d.%02d %5d    %s       %2d/%2d      %2d/%2d      %d        %d   %lld\n",
                            pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight, s32Fps / 100, s32Fps % 100,
                            s32IntraPeriod, pstCtx->eRefType == 0 ? "I" : "P", pstCtx->state, pstCtx->eStatus,
                            pstCtx->bMiuProtectBufFlag, pstCtx->bMiuProtectTaskBufFlag, pstCtx->u32EncSize,
                            pstCtx->u32EncCnt, pstCtx->stRcStat[4].u64GoByte);
                        seq_printf(
                            pstFile,
                            "    Input Param :  %s  Decompress_%s(%d)  Pitch_%d  RingHeight_%d SmartVC_%d(%u,%u)\n",
                            pstCtx->pOpenInfo->subFrameSyncEnable == 0
                                ? "FrameMode"
                                : (pstCtx->pOpenInfo->subFrameSyncMode == 4 ? "Udma" : "RingMode"),
                            pstCtx->eInputCompressMode == E_INPUT_COMPRESS_MODE_VFC
                                ? "VFC"
                                : (pstCtx->eInputCompressMode == E_INPUT_COMPRESS_MODE_IFC ? "IFC" : "OFF"),
                            pstCtx->encParam.sourceFrame->u32DeCompressStride, pstCtx->encParam.sourceFrame->stride,
                            pstCtx->encParam.u16RingBufHeight, pstCtx->hostEncConfig.bSmartVideoCoding,
                            pstCtx->hostEncConfig.u8StrengthI, pstCtx->hostEncConfig.u8StrengthP);
                        seq_printf(pstFile,
                                   "    InOut Buf   :  Cmdq 0x%p  BufY 0x%llx  BufC 0x%llx  Output 0x%llx\n",
                                   pstCodec3Device->pstCmdq, pstCtx->encParam.sourceFrame->bufY,
                                   pstCtx->encParam.sourceFrame->bufCb, pstCtx->encParam.picStreamBufferAddr);
                        if (pstCtx->eInputCompressMode == E_INPUT_COMPRESS_MODE_IFC)
                            seq_printf(pstFile, "    IFC Header :  BufY 0x%llx  BufC 0x%llx\n",
                                       pstCtx->encParam.stInputCompressHeaderBuf[0].u64phyAddress,
                                       pstCtx->encParam.stInputCompressHeaderBuf[1].u64phyAddress);
                        if (pstCtx->pstPrevCtx)
                            seq_printf(pstFile, "    Bind Prev   :  Ctx %d  Res %4dx%4d\n",
                                       ((MhalVencCtx *)pstCtx->pstPrevCtx)->u8CtxId,
                                       ((MhalVencCtx *)pstCtx->pstPrevCtx)->pOpenInfo->picWidth,
                                       ((MhalVencCtx *)pstCtx->pstPrevCtx)->pOpenInfo->picHeight);
                        if (pstCtx->pstNextCtx)
                            seq_printf(pstFile, "    Bind Next   :  Ctx %d  Res %4dx%4d\n",
                                       ((MhalVencCtx *)pstCtx->pstNextCtx)->u8CtxId,
                                       ((MhalVencCtx *)pstCtx->pstNextCtx)->pOpenInfo->picWidth,
                                       ((MhalVencCtx *)pstCtx->pstNextCtx)->pOpenInfo->picHeight);
                        if (pstScdnInfo->u8ScdnEnable)
                        {
                            EncHvsdSubInfo *pstSubInfo;

                            seq_printf(pstFile, "    Scale Down  :  ByPass_%s  Mode_%s OutRes_%dx%d\n",
                                       pstScdnInfo->u8ByPassMode ? "on" : "off",
                                       pstScdnInfo->eScdnMode == E_VENC_SCDN_FORCE_DDA
                                           ? "DDA"
                                           : (pstScdnInfo->eScdnMode == E_VENC_SCDN_FORCE_HVSD
                                                  ? "HVSD"
                                                  : (pstScdnInfo->eScdnMode == E_VENC_SCDN_SYNC_SCL ? "SCL" : "AUTO")),
                                       pstScdnInfo->u16OutputWidth, pstScdnInfo->u16OutputHeight);
                            if (pstScdnInfo->stHvsdInfo.stHsdInfo.u32Ratio)
                            {
                                pstSubInfo = &pstScdnInfo->stHvsdInfo.stHsdInfo;
                                seq_printf(
                                    pstFile,
                                    "    Horizontal  :  Source_%s  Table_%d (val:%d,%d,%d, ... ,%d)\n",
                                    pstSubInfo->eFilterSource == E_VENC_HVSD_FILTER_FROM_FIXED_LUT ? "FIXLUT" : "SRAM",
                                    pstSubInfo->eFilterSource == E_VENC_HVSD_FILTER_FROM_SRAM ? pstSubInfo->u8TableId
                                                                                              : -1,
                                    pstSubInfo->pu8Table ? pstSubInfo->pu8Table[0] : 0,
                                    pstSubInfo->pu8Table ? pstSubInfo->pu8Table[1] : 0,
                                    pstSubInfo->pu8Table ? pstSubInfo->pu8Table[2] : 0,
                                    pstSubInfo->pu8Table ? pstSubInfo->pu8Table[319] : 0);
                            }
                            if (pstScdnInfo->stHvsdInfo.stVsdInfo.u32Ratio)
                            {
                                pstSubInfo = &pstScdnInfo->stHvsdInfo.stVsdInfo;
                                seq_printf(
                                    pstFile,
                                    "    Vertical    :  Source_%s  Table_%d (val:%d,%d,%d, ... ,%d)\n",
                                    pstSubInfo->eFilterSource == E_VENC_HVSD_FILTER_FROM_FIXED_LUT ? "FIXLUT" : "SRAM",
                                    pstSubInfo->eFilterSource == E_VENC_HVSD_FILTER_FROM_SRAM ? pstSubInfo->u8TableId
                                                                                              : -1,
                                    pstSubInfo->pu8Table ? pstSubInfo->pu8Table[0] : 0,
                                    pstSubInfo->pu8Table ? pstSubInfo->pu8Table[1] : 0,
                                    pstSubInfo->pu8Table ? pstSubInfo->pu8Table[2] : 0,
                                    pstSubInfo->pu8Table ? pstSubInfo->pu8Table[319] : 0);
                            }
                            seq_printf(
                                pstFile,
                                "    Output Yuv  :  Y:Addr 0x%llx Stride %u   C:Addr 0x%llx Stride %u\n",
                                pstCtx->encParam.stOutputYuvBuf[0].u64phyAddress,
                                pstCtx->encParam.stOutputYuvBuf[0].u32Stride,
                                pstCtx->encParam.stOutputYuvBuf[1].u64phyAddress,
                                pstCtx->encParam.stOutputYuvBuf[1].u32Stride);
                        }
                        if (pstCtx->pOpenInfo->subFrameSyncMode == 4)
                        {
                            seq_printf(pstFile, "    Ring Payload Size :  y 0x%x  c 0x%x\n",
                                       pstCtx->stEncOpsPara.stFbcdInfo.stPayloadBuf[0].u32Size,
                                       pstCtx->stEncOpsPara.stFbcdInfo.stPayloadBuf[1].u32Size);
                            if (pstCtx->eInputCompressMode == E_INPUT_COMPRESS_MODE_IFC)
                                seq_printf(pstFile, "    UDMA Header Size  :  y 0x%x  c 0x%x\n",
                                           pstCtx->stEncOpsPara.stFbcdInfo.stHeaderBuf[0].u32Size,
                                           pstCtx->stEncOpsPara.stFbcdInfo.stHeaderBuf[1].u32Size);
                        }
                        if (pstCtx->eInputCompressMode == E_INPUT_COMPRESS_MODE_IFC)
                        {
                            seq_printf(
                                pstFile,
                                "    IFC Payload size:      SIZE_AVG  \t\t  COMP_RATE  \t\t  SIZE_MAX     \t    COMP_RATE_MAX   \t   STREAM_SIZE_MAX\n");
                            seq_printf(
                                pstFile,
                                "                      Y: %u  C: %u      Y: %u  C: %u      Y: %u  C: %u      Y: %u  C: %u      Y: %u  C: %u\n",
                                pstCtx->u32IfcSize[1][0], pstCtx->u32IfcSize[1][1],
                                (uint32)((uint64)pstCtx->u32IfcSize[1][0] * 100 / u32Size),
                                (uint32)((uint64)pstCtx->u32IfcSize[1][1] * 100 / u32Size / 2),
                                pstCtx->u32IfcSize[3][0], pstCtx->u32IfcSize[3][1],
                                (uint32)((uint64)pstCtx->u32IfcSize[3][0] * 100 / u32Size),
                                (uint32)((uint64)pstCtx->u32IfcSize[3][1] * 100 / u32Size / 2),
                                pstCtx->u32IfcSize[0][0], pstCtx->u32IfcSize[0][1]);
                        }
                        seq_printf(
                            pstFile,
                            "    Cmdq        :  Bank 0x%x  BufUsed %d Addr=0x%x,0x%x bank=0x%x inf=%px\n",
                            pstCtx->u32CmdqBank, pstCtx->s32CmdqBuffUsed, pstCtx->encParam.u32CmdqBuffMiuAddrStart,
                            pstCtx->encParam.u32CmdqBuffMiuAddrEnd, pstCtx->encParam.u32CmdqRegBank,
                            pstCtx->pstMemCmdq);
                        seq_printf(
                            pstFile,
                            "    Sad         :  %s  DownRatio_H_%d_V_%d Pic(0x%llx) Result(0x%llx)\n",
                            pstCtx->stEncOpsPara.stSadInfo.u8SADEnable ? "on" : "off",
                            pstCtx->stEncOpsPara.stSadInfo.eHScaleDownRatio,
                            pstCtx->stEncOpsPara.stSadInfo.eVScaleDownRatio,
                            pstCtx->stEncOpsPara.stSadInfo.stSadPicBaseBuf.u64phyAddress,
                            pstCtx->stEncOpsPara.stSadInfo.stSadResultBuf.u64phyAddress);
                        seq_printf(pstFile, "    SrcCrop     :  %dx%d -> %dx%d  (x_%d_y%d)\n",
                                   pstCtx->hostEncConfig.resolutionW, pstCtx->hostEncConfig.resolutionH,
                                   pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight,
                                   pstCtx->hostEncConfig.cropX, pstCtx->hostEncConfig.cropY);
                        seq_printf(pstFile, "    RefMode     :  %s  Longterm_%s(%s_%d) \n",
                                   pstCtx->eRefLayerMode == GOP_NORMAL_LAYER
                                       ? "Normal"
                                       : (pstCtx->eRefLayerMode == GOP_TWO_LAYER ? "Tsvc2" : "Tsvc3"),
                                   pstCtx->pWaveParam->useLongTerm ? "on" : "off",
                                   pstCtx->hostEncConfig.s32LongtermPredEnable ? "ltrP" : "ltrI",
                                   pstCtx->hostEncConfig.refLongtermPeriod);
                        seq_printf(
                            pstFile,
                            "    UserData    :  %s(0x%llx)       Sei  : %s(0x%llx)      Vui  :%s(0x%llx)\n",
                            pstCtx->hostEncConfig.iUsrSize ? "on" : "off", pstCtx->encParam.prefix_sei_in.u64SeiDataAddr,
                            pstCtx->u8SeiEnable ? "on" : "off", pstCtx->encParam.prefix_sei_message.u64SeiDataAddr,
                            pstCtx->pOpenInfo->encodeVuiRbsp ? "on" : "off", pstCtx->pOpenInfo->vuiRbspDataAddr);
                        seq_printf(
                            pstFile,
                            "    FramSizeThr :  I-0x%x P-0x%x    RefRing  : %s      IntraRefresh  : %s_%d\n",
                            pstCtx->pOpenInfo->u32IFrmSizeThr, pstCtx->pOpenInfo->u32PFrmSizeThr,
                            pstCtx->pOpenInfo->inPlaceBufferMode == INPLACE_MODE_OFF
                                ? "OFF"
                                : (pstCtx->pOpenInfo->inPlaceBufferMode == INPLACE_MODE_SHORTTERM ? "SHORTTERM"
                                                                                                  : "LONGTERM"),
                            pstCtx->pWaveParam->intraMbRefreshMode ? "on" : "off",
                            pstCtx->pWaveParam->intraMbRefreshArg);
                        seq_printf(
                            pstFile,
                            "    Deblock     :  %s_%d_%d      ChromaQp  : Cb_%d Cr_%d      MultiSlice  : %s\n",
                            pstCtx->pWaveParam->disableDeblk ? "off" : "on", pstCtx->pWaveParam->betaOffsetDiv2,
                            pstCtx->pWaveParam->tcOffsetDiv2, pstCtx->pWaveParam->chromaCbQpOffset,
                            pstCtx->pWaveParam->chromaCrQpOffset,
                            (pstCtx->pWaveParam->avcSliceMode || pstCtx->pWaveParam->independSliceMode) ? "on" : "off");
                        if (pstCtx->pOpenInfo->bitstreamFormat == STD_AVC)
                            seq_printf(pstFile, "    Profile     :  %s      Entropy  : %s\n",
                                       pstCtx->pWaveParam->profile == 0
                                           ? "Base"
                                           : (pstCtx->pWaveParam->profile == 1 ? "MAIN" : "HIGH"),
                                       pstCtx->pWaveParam->entropyCodingMode ? "CABAC" : "CAVLC");
                        seq_printf(pstFile, "    QP          :  %d  iQp[%d:%d]  pQp[%d:%d]\n", s32EncQp, s32IMinQp,
                                   s32IMaxQp, s32PMinQp, s32PMaxQp);
                        seq_printf(
                            pstFile,
                            "    EncCnt      :  Fire[%d]  Done[%d]  ISR[%d]  DoneISR[%d] HwErrISR[%d]  FireIn[%d]\n                   Firemid[%d] Fireout[%d] DoneIn[%d] Donemid[%d] Doneout[%d] Cancel[%d]\n",
                            pstCtx->u32FireCnt, pstCtx->u32DoneCnt, pstCtx->u32IsrCnt, pstCtx->u32DoneIsrCnt,
                            pstCtx->u32HwErrIsrCnt, pstCtx->u32FireinCnt, pstCtx->u32FiremidCnt, pstCtx->u32FireoutCnt,
                            pstCtx->u32DoneinCnt, pstCtx->u32DonemidCnt, pstCtx->u32DoneoutCnt, pstCtx->u32CancelCnt);
                        seq_printf(pstFile, "    Real u32Kbps   :  %d  %d  %d  %d u32Kbps (1/3/5/10 Sec)\n",
                                   pstCtx->stRcStat[0].u32Kbps, pstCtx->stRcStat[1].u32Kbps,
                                   pstCtx->stRcStat[2].u32Kbps, pstCtx->stRcStat[3].u32Kbps);
                        seq_printf(
                            pstFile, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  (1/3/5/10 Sec)\n",
                            pstCtx->stRcStat[0].u32FpsX100 / 100, pstCtx->stRcStat[0].u32FpsX100 % 100,
                            pstCtx->stRcStat[1].u32FpsX100 / 100, pstCtx->stRcStat[1].u32FpsX100 % 100,
                            pstCtx->stRcStat[2].u32FpsX100 / 100, pstCtx->stRcStat[2].u32FpsX100 % 100,
                            pstCtx->stRcStat[3].u32FpsX100 / 100, pstCtx->stRcStat[3].u32FpsX100 % 100);
                        seq_printf(
                            pstFile, "    drop FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10 Sec)\n",
                            pstCtx->stRcStat[0].u32DropFps / 100, pstCtx->stRcStat[0].u32DropFps % 100,
                            pstCtx->stRcStat[1].u32DropFps / 100, pstCtx->stRcStat[1].u32DropFps % 100,
                            pstCtx->stRcStat[2].u32DropFps / 100, pstCtx->stRcStat[2].u32DropFps % 100,
                            pstCtx->stRcStat[3].u32DropFps / 100, pstCtx->stRcStat[3].u32DropFps % 100);
                        seq_printf(
                            pstFile,
                            "    Enc Time(ms):  Total   Fire     Isr Isr->Done    Done  Done->Start  I-frame   P-frame\n");
                        for (i = 0; i < 2; i++)
                        {
                            seq_printf(
                                pstFile,
                                "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(%d Sec)\n",
                                pstCtx->stRcStat[i].u32AvTimeMs / 100, pstCtx->stRcStat[i].u32AvTimeMs % 100,
                                pstCtx->stRcStat[i].u32AvFireTimeMs / 100, pstCtx->stRcStat[i].u32AvFireTimeMs % 100,
                                pstCtx->stRcStat[i].u32AvIsrTimeMs / 100, pstCtx->stRcStat[i].u32AvIsrTimeMs % 100,
                                pstCtx->stRcStat[i].u64AvIsrDoneTime / 100, pstCtx->stRcStat[i].u64AvIsrDoneTime % 100,
                                pstCtx->stRcStat[i].u32AvDoneTime / 100, pstCtx->stRcStat[i].u32AvDoneTime % 100,
                                pstCtx->stRcStat[i].u64AvDoneStartTime / 100,
                                pstCtx->stRcStat[i].u64AvDoneStartTime % 100, pstCtx->stRcStat[i].u32AvIIsrTimeMs / 100,
                                pstCtx->stRcStat[i].u32AvIIsrTimeMs % 100, pstCtx->stRcStat[i].u32AvPIsrTimeMs / 100,
                                pstCtx->stRcStat[i].u32AvPIsrTimeMs % 100, i == 0 ? 1 : 3);
                        }
                        seq_printf(
                            pstFile,
                            "    FW Enc Time(ms):    Seek      Encoding      Packaging       Total      EncStartToPackStart\n");
                        _DrvVencProcShowFwFramePerformance(pstFile, &pstCtx->stFwPfStat[5], "LAST_1_SEC_AVG");
                        _DrvVencProcShowFwFramePerformance(pstFile, &pstCtx->stFwPfStat[7], "LAST_3_SEC_AVG");
                        _DrvVencProcShowFwFramePerformance(pstFile, &pstCtx->stFwPfStat[0], "LAST_I_FRAME");
                        _DrvVencProcShowFwFramePerformance(pstFile, &pstCtx->stFwPfStat[1], "LAST_P_FRAME");
                        _DrvVencProcShowFwStagePerformance(pstFile, &pstCtx->stFwPfStat[2], "MAX_ENCODING");
                        _DrvVencProcShowFwStagePerformance(pstFile, &pstCtx->stFwPfStat[3], "MAX_PACKAGING");
                        _DrvVencProcShowFwStagePerformance(pstFile, &pstCtx->stFwPfStat[4], "MAX_TOTAL");
                        seq_printf(
                            pstFile,
                            "    customermap    :  roi 0x%x, bgFps %d/%d, qpMap %d, modeMap %d, preSumQp %d, mapAddr used frames %d\n",
                            pstCtx->hostEncConfig.roiEnable, pstCtx->hostEncConfig.bgFps.s32SrcFrameRate,
                            pstCtx->hostEncConfig.bgFps.s32DstFrameRate, pstCtx->hostEncConfig.qpmapEnable,
                            pstCtx->hostEncConfig.u8ForceModeEnable, pstCtx->hostEncConfig.preCusQpmapSumQp,
                            pstCtx->hostEncConfig.cusMapAddrStayeFraNum);
                        if (pstCtx->hostEncConfig.roiEnable)
                        {
                            int     s32RoiIdx;
                            RoiIdx *pstRoiIdx;

                            for (s32RoiIdx = 0; s32RoiIdx < 16; s32RoiIdx++)
                            {
                                pstRoiIdx = &pstCtx->hostEncConfig.roiIndex[s32RoiIdx];
                                if ((pstCtx->hostEncConfig.roiEnable >> s32RoiIdx) & 0x1)
                                    seq_printf(pstFile, "    roi%2d          :  x %d, y %d, w %d, h %d, qp %d\n",
                                               s32RoiIdx, pstRoiIdx->u16PosX, pstRoiIdx->u16PosY, pstRoiIdx->u16RecW,
                                               pstRoiIdx->u16RecH, pstRoiIdx->u16RoiQp - 32);
                            }
                        }
                        if (pstCtx->state > ENCODER_STATE_REGISTER_FB)
                        {
                            seq_printf(
                                pstFile,
                                "    fw info:    :  id[%d]  s32NumProcessedMb[%d]  runStage[%d]  doneStage[%d]  state[%d]  status[%d]  \ncmd[0x%x]  num[%d]  reason[0x%x] sfs(drop:%d off:%d)  StageFix[%d] Timeout[%d,%d] EnqueueCnt[%d]\nu32IfcErrCnt[%d] u32IfcLastErrValue[0x%x]\n",
                                pstCtx->pShmInstInfo->id, pstCtx->pShmInstInfo->s32NumProcessedMb,
                                pstCtx->pShmInstInfo->runStage, pstCtx->pShmInstInfo->doneStage,
                                pstCtx->pShmInstInfo->state, pstCtx->pShmInstInfo->status, pstCtx->pShmInstInfo->cmd,
                                pstCtx->pShmInstInfo->s32FrameNum, pstCtx->pShmInstInfo->reason,
                                pstCtx->pShmInstInfo->s32NumSubframeDropped,
                                pstCtx->pShmInstInfo->s32NumSubframeForceOff,
                                pstCtx->pShmInstInfo->u16CmdNextStageFixCnt, pstCtx->pShmInstInfo->u16CmdTimeoutCnt,
                                pstCtx->pShmInstInfo->u16WaitCmdqFailedCnt, pstCtx->pShmInstInfo->u32DramEnqueueCnt,
                                pstCtx->pShmInstInfo->u32IfcErrCnt, pstCtx->pShmInstInfo->u32IfcLastErrValue);
                        }

                        u8CtxIdValid = 1;
                        if (!u8ShowAllCtx)
                            break;
                    }
                }
            }
        }

        if (g_s32ShowCtxInfoDevId == u32InternalDevId && g_s32ShowCtxInfoCtxId == s32CtxCnt)
            break;
    }

    if (!u8CtxIdValid && g_u32VencDevCnt)
        seq_printf(pstFile, "Dev%d-Ctx%d is Invalid Instance\n", g_s32ShowCtxInfoDevId, g_s32ShowCtxInfoCtxId);

    CamOsMutexUnlock(&g_stVencProcMutex);

    return 0;
}

static int _DrvVencProcOpenCtxInfo(struct inode *pstInode, struct file *pstFile)
{
    return single_open(pstFile, _DrvVencProcShowCtxInfo, NULL);
}

static ssize_t _DrvVencProcWriteCtxInfo(struct file *pstFile, const char *pu8Buffer, size_t count, loff_t *pstPos)
{
    char   u8Buf[12] = "0x00000000\n";
    size_t len       = min(count, sizeof(u8Buf) - 1);
    s32    s32Val[2];

    if (CamOsCopyFromUpperLayer(u8Buf, (void *)pu8Buffer, len))
        return count;

    u8Buf[len] = '\0';
    if (sscanf(u8Buf, "%i %i", &s32Val[0], &s32Val[1]) == 2)
    {
        CamOsMutexLock(&g_stVencProcMutex);
        g_s32ShowCtxInfoDevId = s32Val[0];
        g_s32ShowCtxInfoCtxId = s32Val[1];
        CamOsMutexUnlock(&g_stVencProcMutex);
    }

    return strnlen(u8Buf, len);
}

static const struct proc_ops g_stVencProcOpsCtxInfo = {
    .proc_open    = _DrvVencProcOpenCtxInfo,
    .proc_read    = seq_read,
    .proc_write   = _DrvVencProcWriteCtxInfo,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

void DrvVcodecProcInit(MhalCodecDev *pstMhalCodecDev)
{
    struct proc_dir_entry *pstDir;
    VencDevList_t *        pstNewEntry;

    CamOsMutexLock(&g_stVencProcMutex);

    if (g_u32VencDevCnt == 0)
    {
        pstDir           = proc_mkdir("mhe", NULL);
        g_pstRootVencDir = pstDir;
        if (!pstDir)
        {
            VEN_ERR("can not create proc\n");
            goto _exit;
        }
        proc_create("dev_info", 0444, g_pstRootVencDir, &g_stVencProcOpsDevInfo);
        proc_create("ctx_info", 0444, g_pstRootVencDir, &g_stVencProcOpsCtxInfo);
        CAM_OS_INIT_LIST_HEAD(&g_stVencDevList.stList);
        g_s32ShowCtxInfoDevId = -1;
        g_s32ShowCtxInfoCtxId = -1;
        g_s32ShowDevInfoDevId = -1;
    }

    pstNewEntry                  = VEN_MEM_CALLOC(1, sizeof(VencDevList_t));
    pstNewEntry->pstMhalCodecDev = pstMhalCodecDev;
    CAM_OS_LIST_ADD_TAIL(&pstNewEntry->stList, &g_stVencDevList.stList);
    g_u32VencDevCnt++;

_exit:
    CamOsMutexUnlock(&g_stVencProcMutex);
}

void DrvVcodecProcDeInit(MhalCodecDev *pstMhalCodecDev)
{
    struct CamOsListHead_t *pstPosition, *pstQ;
    VencDevList_t *         pstTmp;

    CamOsMutexLock(&g_stVencProcMutex);

    if (g_u32VencDevCnt)
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pstPosition, pstQ, &g_stVencDevList.stList)
        {
            pstTmp = CAM_OS_LIST_ENTRY(pstPosition, VencDevList_t, stList);
            if (pstTmp && pstTmp->pstMhalCodecDev == pstMhalCodecDev)
            {
                CAM_OS_LIST_DEL(pstPosition);
                VEN_MEM_FREE(pstTmp);
                g_u32VencDevCnt--;
            }
        }
        if (g_u32VencDevCnt == 0)
        {
            remove_proc_entry("dev_info", g_pstRootVencDir);
            remove_proc_entry("ctx_info", g_pstRootVencDir);
            remove_proc_entry("mhe", NULL);
            g_pstRootVencDir = NULL;
        }
    }

    CamOsMutexUnlock(&g_stVencProcMutex);
}
