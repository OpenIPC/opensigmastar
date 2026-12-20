#include "cam_os_wrapper.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/m6/common/inc/mhve_def.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../../sstar_v2/inc/drv_codec40_common.h"
#include "../../../common/inc/drv_vcodec_common.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/jpe_rc_util.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "../../sstar_v2/inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_jpe_dev.h"
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/kernel.h>

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define MEM_CALLOC(n, s)              \
    ({                                \
        ven_mem_allc_release_cnt++;   \
        CamOsMemCalloc(n, s);         \
    })

#define MEM_FREE(p)                   \
    do                                \
    {                                 \
        CamOsMemRelease(p);           \
        ven_mem_allc_release_cnt--;   \
    } while (0)

#define JPE_QUEUE_LIST_ENTRY(ptr, type, member) container_of(ptr, type, member)

#define JPE_QUEUE_LIST_FOR_EACH_ENTRY(pos, head, member)                       \
    for (pos = JPE_QUEUE_LIST_ENTRY((head)->pNext, typeof(*pos), member);      \
         &pos->member != (head);                                               \
         pos = JPE_QUEUE_LIST_ENTRY(pos->member.pNext, typeof(*pos), member))

struct JpeDevList_t
{
    struct CamOsListHead_t tList;
    JpeDev_t *pJpeDev;
};

typedef struct JpeDevList_t JpeDevList_t;

static int JpeProcShowDevInfo(struct seq_file *m, void *v);
static int JpeProcOpenDevInfo(struct inode *inode, struct file *file);
static int JpeProcShowCtxInfo(struct seq_file *m, void *v);
static int JpeProcOpenCtxInfo(struct inode *inode, struct file *file);
static ssize_t JpeProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
void JpeProcInit(JpeDev_t *pJpeDev);
void JpeProcDeInit(JpeDev_t *pJpeDev);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

static CamOsMutex_t _gtJpeProcMutex;

static JpeDevList_t _gtJpeDevList;

static u32 _gJpeDevCnt;

struct proc_dir_entry *_gpRootJpeDir;

static s32 nShowCtxInfoDevId = -1;

static s32 nShowCtxInfoCtxId = -1;

static int JpeProcShowDevInfo(struct seq_file *m, void *v)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpeDevList_t *ptTmp;
    JpeOps_t *pJpeOps;
    JpeIos_t *pJpeIos;
    int nDevCnt = 0;
    int nCtxCnt;
    int nDevId = 0;

    CamOsMutexLock(&_gtJpeProcMutex);

    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpeDevList.tList)
    {
        ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpeDevList_t, tList);
        nDevCnt++;

        if (ptTmp->pJpeDev)
        {
            pJpeIos = (JpeIos_t *)ptTmp->pJpeDev->pJpeIosCB;
            seq_printf(m, "JPE DevNum:%d (bank 0x%04X) mem_cnt:%d\n", nDevCnt, (pJpeIos->uBaseAddr & 0xFFFFFF) >> 9, ven_mem_allc_release_cnt);
            seq_printf(m, "DevId  CtxId     W     H     FrmCnt   RC    FPS   RC-Params\n");
            seq_printf(m, " ---------------------------------------------------------------------------------\n");
            for (nCtxCnt = 0; nCtxCnt < 16; nCtxCnt++)
            {
                if (ptTmp->pJpeDev->pJpeCtx[nCtxCnt])
                {
                    pJpeOps = (JpeOps_t *)ptTmp->pJpeDev->pJpeCtx[nCtxCnt]->pJpeOpsCB;

                    if (pJpeOps->tRCCfg.eRCMod == JPE_RCMOD_CQP)
                    {
                        seq_printf(m, "  %4d  %4d  %4d  %4d %10d  CQP     %2d   QFactor(0:User QTable): %u CmdQ: %p\n", nDevId,
                                   ptTmp->pJpeDev->pJpeCtx[nCtxCnt]->iIndex, pJpeOps->tRawDataCfg.uWidth, pJpeOps->tRawDataCfg.uHeight,
                                   pJpeOps->tRCEncParam.uFrameNum, pJpeOps->tRCCfg.uFrmRateNum / pJpeOps->tRCCfg.uFrmRateDen,
                                   pJpeOps->tRCEncParam.uFrameQf, pJpeOps->tCmdqCfg.pCmdqHandle);
                    }
                    else if (pJpeOps->tRCCfg.eRCMod == JPE_RCMOD_CBR)
                    {
                        seq_printf(m, "  %4d  %4d  %4d  %4d %10d  CBR     %2d   BitRate: %d   QFactor: %u/%u CmdQ: %p\n", nDevId,
                                   ptTmp->pJpeDev->pJpeCtx[nCtxCnt]->iIndex, pJpeOps->tRawDataCfg.uWidth, pJpeOps->tRawDataCfg.uHeight,
                                   pJpeOps->tRCEncParam.uFrameNum, pJpeOps->tRCCfg.uFrmRateNum / pJpeOps->tRCCfg.uFrmRateDen,
                                   pJpeOps->tRCCfg.uBitRate, pJpeOps->tRCCfg.uMaxQFactor, pJpeOps->tRCCfg.uMinQFactor,
                                   pJpeOps->tCmdqCfg.pCmdqHandle);
                    }
                }
            }
            nDevId++;
        }
    }

    CamOsMutexUnlock(&_gtJpeProcMutex);

    return 0;
}

static int JpeProcOpenDevInfo(struct inode *inode, struct file *file) { return single_open(file, JpeProcShowDevInfo, NULL); }

static const struct file_operations JpeProcOpsDevInfo = {
    .owner   = THIS_MODULE,
    .open    = JpeProcOpenDevInfo,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};

static int JpeProcShowCtxInfo(struct seq_file *m, void *v)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpeDevList_t *ptTmp;
    JpeOps_t *pJpeOps;
    JpeIos_t *pJpeIos;
    JpeCtx_t *pJpeCtx;
    int nDevCnt = 0, nDevEncodingCnt = 0, nDevDoneCnt = 0;
    int nCtxCnt = 0, nCtxEncodingCnt = 0, nCtxDoneCnt = 0;
    JpeEncQ_t *pEncQ;
    unsigned char bShowAll;

    CamOsMutexLock(&_gtJpeProcMutex);

    if (nShowCtxInfoDevId < 0 || nShowCtxInfoCtxId < 0)
    {
        seq_printf(m,
                   "Please Specify DevId and CtxId by Following Command:\n  echo [DevId] [CtxId] > /proc/jpe/ctx_info  DevId and "
                   "CtxId Pls cat /proc/jpe/dev_info\n");
        seq_printf(m, "Show All Ctx Info\n");
        bShowAll = 1;
    }
    else
    {
        bShowAll = 0;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpeDevList.tList)
    {
        ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpeDevList_t, tList);

        if (ptTmp && ptTmp->pJpeDev)
        {
            for (nCtxCnt = 0; nCtxCnt < 16; nCtxCnt++)
            {
                pJpeCtx = ptTmp->pJpeDev->pJpeCtx[nCtxCnt];
                if (pJpeCtx && (bShowAll || (nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt)))
                {
                    pJpeOps = (JpeOps_t *)pJpeCtx->pJpeOpsCB;
                    pJpeIos = (JpeIos_t *)ptTmp->pJpeDev->pJpeIosCB;

                    JPE_QUEUE_LIST_FOR_EACH_ENTRY(pEncQ, &pJpeIos->tEncodingQueue, node)
                    {
                        nDevEncodingCnt++;
                        if (pEncQ->uCtxId == pJpeCtx->iIndex)
                            nCtxEncodingCnt++;
                    }

                    JPE_QUEUE_LIST_FOR_EACH_ENTRY(pEncQ, &pJpeIos->tEncDoneQueue, node)
                    {
                        nDevDoneCnt++;
                        if (pEncQ->uCtxId == pJpeCtx->iIndex)
                            nCtxDoneCnt++;
                    }

                    seq_printf(m, "JPE Dev%d-Ctx%d Info\n", nDevCnt, nCtxCnt);
                    seq_printf(m, "    InputMod     :  0x%x\n", pJpeOps->tInBufCfg.eInBufMode);
                    seq_printf(m, "    Resolution   :  %d x %d [%s]\n", pJpeOps->tRawDataCfg.uWidth, pJpeOps->tRawDataCfg.uHeight,
                               (pJpeOps->tRawDataCfg.eRawFormat == JPE_RAW_NV12 || pJpeOps->tRawDataCfg.eRawFormat == JPE_RAW_NV21) ? "YUV420"
                                                                                                                                 : "YUV422");
                    seq_printf(m, "    FPS          :  %2d\n", pJpeOps->tRCCfg.uFrmRateNum / pJpeOps->tRCCfg.uFrmRateDen);
                    seq_printf(m, "    Frame Count  :  %d\n", pJpeOps->tRCEncParam.uFrameNum);
                    seq_printf(m, "    Dev/Ctx/Ios  :  NULL ~ NULL ~ %d\n", pJpeIos->tIrqInfo.eJpeDevStatus);
                    seq_printf(m, "    Dev EncCnt/DoneCnt  :  %d ~ %d\n", nDevEncodingCnt, nDevDoneCnt);
                    seq_printf(m, "    Ctx EncCnt/DoneCnt  :  %d ~ %d\n", nCtxEncodingCnt, nCtxDoneCnt);
                    seq_printf(m, "    QFactor(0:User QTable)  :  %u    range(cbr only)[%u/%u]\n", pJpeOps->tRCEncParam.uFrameQf,
                               pJpeOps->tRCCfg.uMinQFactor, pJpeOps->tRCCfg.uMaxQFactor);
                    seq_printf(m, "    OutbufSize(Bit)   :  %d\n", pJpeOps->tRCEncParam.uEncBit);
                    seq_printf(m,
                               "    EncCnt       :  Fire[%d/%d]  Done[%d/%d]  Cancel[%d/%d]  Isr[%d]  IsrDone[%d]  IsrRingFull[%d]  "
                               "IsrBufFull[%d]\n",
                               pJpeCtx->tInfoCnt.uFireIn, pJpeCtx->tInfoCnt.uFireOut, pJpeCtx->tInfoCnt.uDoneIn, pJpeCtx->tInfoCnt.uDoneOut,
                               pJpeCtx->tInfoCnt.uCancelIn, pJpeCtx->tInfoCnt.uCancelOut, ptTmp->pJpeDev->tIsrCnt.uIsrCnt,
                               ptTmp->pJpeDev->tIsrCnt.uIsrDoneCnt, ptTmp->pJpeDev->tIsrCnt.uIsrRingFullCnt,
                               ptTmp->pJpeDev->tIsrCnt.uIsrBufFullCnt);
                    seq_printf(m, "    Real kbps   : %6d %6d %6d %6d %6d (1/3/5/10/60 Sec)\n", pJpeCtx->tRCStates[0].kbps,
                               pJpeCtx->tRCStates[1].kbps, pJpeCtx->tRCStates[2].kbps, pJpeCtx->tRCStates[3].kbps,
                               pJpeCtx->tRCStates[4].kbps);
                    seq_printf(m, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10/60 Sec)\n",
                               ptTmp->pJpeDev->pJpeCtx[nCtxCnt]->tRCStates[0].fps_x100 / 100, pJpeCtx->tRCStates[0].fps_x100 % 100,
                               pJpeCtx->tRCStates[1].fps_x100 / 100, pJpeCtx->tRCStates[1].fps_x100 % 100,
                               pJpeCtx->tRCStates[2].fps_x100 / 100, pJpeCtx->tRCStates[2].fps_x100 % 100,
                               pJpeCtx->tRCStates[3].fps_x100 / 100, pJpeCtx->tRCStates[3].fps_x100 % 100,
                               pJpeCtx->tRCStates[4].fps_x100 / 100, pJpeCtx->tRCStates[4].fps_x100 % 100);
                    seq_printf(m, "    Enc Time(ms):  Total   Fire    Isr   Isr->Done    Done  Done->Start\n");
                    seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d  %2d.%02d       %2d.%02d  %2d.%02d      (1 Sec)\n",
                               pJpeCtx->tRCStates[0].av_time_ms / 100, pJpeCtx->tRCStates[0].av_time_ms % 100,
                               pJpeCtx->tRCStates[0].av_fire_time_ms / 100, pJpeCtx->tRCStates[0].av_fire_time_ms % 100,
                               pJpeCtx->tRCStates[0].av_isr_time_ms / 100, pJpeCtx->tRCStates[0].av_isr_time_ms % 100,
                               pJpeCtx->tRCStates[0].av_isr_done_time_ms / 100, pJpeCtx->tRCStates[0].av_isr_done_time_ms % 100,
                               pJpeCtx->tRCStates[0].av_done_time_ms / 100, pJpeCtx->tRCStates[0].av_done_time_ms % 100,
                               pJpeCtx->tRCStates[0].av_done_start_time_ms / 100, pJpeCtx->tRCStates[0].av_done_start_time_ms % 100);
                    seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d  %2d.%02d       %2d.%02d  %2d.%02d      (3 Sec)\n",
                               pJpeCtx->tRCStates[1].av_time_ms / 100, pJpeCtx->tRCStates[1].av_time_ms % 100,
                               pJpeCtx->tRCStates[1].av_fire_time_ms / 100, pJpeCtx->tRCStates[1].av_fire_time_ms % 100,
                               pJpeCtx->tRCStates[1].av_isr_time_ms / 100, pJpeCtx->tRCStates[1].av_isr_time_ms % 100,
                               pJpeCtx->tRCStates[1].av_isr_done_time_ms / 100, pJpeCtx->tRCStates[1].av_isr_done_time_ms % 100,
                               pJpeCtx->tRCStates[1].av_done_time_ms / 100, pJpeCtx->tRCStates[1].av_done_time_ms % 100,
                               pJpeCtx->tRCStates[1].av_done_start_time_ms / 100, pJpeCtx->tRCStates[1].av_done_start_time_ms % 100);
                    if (!bShowAll)
                        break;
                }
            }
        }

        if (nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt && !bShowAll)
            break;

        nDevCnt++;
    }

    if ((nShowCtxInfoDevId != nDevCnt || nShowCtxInfoCtxId != nCtxCnt) && !bShowAll)
    {
        seq_printf(m, "JPE Dev%d-Ctx%d is Invalid Instance\n", nShowCtxInfoDevId, nShowCtxInfoCtxId);
    }

    CamOsMutexUnlock(&_gtJpeProcMutex);

    return 0;
}

static int JpeProcOpenCtxInfo(struct inode *inode, struct file *file) { return single_open(file, JpeProcShowCtxInfo, NULL); }

static ssize_t JpeProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[12] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val[2];

    if (CamOsCopyFromUpperLayer(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li %li", &val[0], &val[1]) == 2)
    {
        CamOsMutexLock(&_gtJpeProcMutex);
        nShowCtxInfoDevId = val[0];
        nShowCtxInfoCtxId = val[1];
        CamOsMutexUnlock(&_gtJpeProcMutex);
    }

    return strnlen(buf, len);
}

static const struct file_operations JpeProcOpsCtxInfo = {
    .owner   = THIS_MODULE,
    .open    = JpeProcOpenCtxInfo,
    .read    = seq_read,
    .write   = JpeProcWriteCtxInfo,
    .llseek  = seq_lseek,
    .release = single_release,
};

void JpeProcInit(JpeDev_t *pJpeDev)
{
    struct proc_dir_entry *pde;
    JpeDevList_t *ptNewEntry;

    CamOsMutexLock(&_gtJpeProcMutex);

    if (_gJpeDevCnt == 0)
    {
        _gpRootJpeDir = proc_mkdir("jpe", NULL);
        if (!_gpRootJpeDir)
        {
            VEN_ERR("can not create proc\n");
            goto RETURN;
        }

        pde = proc_create("dev_info", 0444, _gpRootJpeDir, &JpeProcOpsDevInfo);
        pde = proc_create("ctx_info", 0444, _gpRootJpeDir, &JpeProcOpsCtxInfo);

        CAM_OS_INIT_LIST_HEAD(&_gtJpeDevList.tList);
    }

    ptNewEntry = MEM_CALLOC(1, sizeof(JpeDevList_t));
    if (ptNewEntry) memset(ptNewEntry, 0, sizeof(JpeDevList_t));
    ptNewEntry->pJpeDev = pJpeDev;
    CAM_OS_LIST_ADD_TAIL(&ptNewEntry->tList, &_gtJpeDevList.tList);

    _gJpeDevCnt++;

RETURN:
    CamOsMutexUnlock(&_gtJpeProcMutex);
}

void JpeProcDeInit(JpeDev_t *pJpeDev)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpeDevList_t *ptTmp;

    CamOsMutexLock(&_gtJpeProcMutex);

    if (_gJpeDevCnt)
    {
        if (_gJpeDevCnt == 1)
        {
            remove_proc_entry("dev_info", _gpRootJpeDir);
            remove_proc_entry("ctx_info", _gpRootJpeDir);
            remove_proc_entry("histenc_param", _gpRootJpeDir);
            remove_proc_entry("jpe", NULL);
            _gpRootJpeDir = NULL;
        }

        CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpeDevList.tList)
        {
            ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpeDevList_t, tList);
            if (ptTmp->pJpeDev == pJpeDev)
            {
                CAM_OS_LIST_DEL(ptPos);
                MEM_FREE(ptTmp);
            }
        }

        _gJpeDevCnt--;
    }

    CamOsMutexUnlock(&_gtJpeProcMutex);
}
