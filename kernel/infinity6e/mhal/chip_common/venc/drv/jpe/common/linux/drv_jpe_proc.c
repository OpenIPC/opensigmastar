#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/i6e/common/inc/mhve_def.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../../common/inc/drv_codec_module.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/jpe_rc_util.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "../../sstar_v2/inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_jpe_dev.h"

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
static int JpeProcShowHisEncParam(struct seq_file *m, void *v);
static ssize_t JpeProcWriteHisEncParamInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int JpeProcOpenHisEncParam(struct inode *inode, struct file *file);
void JpeProcInit(JpeDev_t *pJpeDev);
void JpeProcDeInit(JpeDev_t *pJpeDev);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

static CamOsMutex_t _gtJpeProcMutex;

static JpeDevList_t _gtJpeDevList;

static u32 _gJpeDevCnt;

struct proc_dir_entry *_gpRootJpeDir;

static s32 nShowCtxInfoDevId = -1;

static s32 nShowCtxInfoCtxId = -1;

static s32 nShowHisEncParamDevId;

static s32 nShowHisEncParamCtxId;

static int JpeProcShowDevInfo(struct seq_file *m, void *v)
{
    u32 uVar1;
    u32 uVar2;
    JpeDevList_t *pJVar5;
    int iVar6;
    JpeDevList_t *pJVar7;
    int iVar8;

    iVar8 = 0;
    CamOsMutexLock(&_gtJpeProcMutex);
    pJVar5 = (JpeDevList_t *)_gtJpeDevList.tList.pNext;
    pJVar7 = (JpeDevList_t *)(_gtJpeDevList.tList.pNext)->pNext;
    while (pJVar5 != &_gtJpeDevList)
    {
        if (pJVar5->pJpeDev != NULL)
        {
            seq_printf(m, "JPE Dev%d (bank 0x%04X) mem_cnt:%d\n", iVar8, ((u32)pJVar5->pJpeDev->pJpeIosCB[1].release & 0xffffff) >> 9, ven_mem_allc_release_cnt);
            seq_printf(m, "  Ctx     W     H     FrmCnt   RC    FPS   RC-Params\n");
            seq_printf(m, " -------------------------------------------------------------------------------\n");
            for (iVar6 = 0; iVar6 < 0x10; iVar6++)
            {
                if (pJVar5->pJpeDev->pJpeCtx[iVar6] != NULL)
                {
                    if (*(int *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x214) == 0)
                    {
                        uVar2 = *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x360);
                        uVar1 = ((*(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x328)) / ( *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x32c)));
                        seq_printf(m, "   %2d  %4d  %4d %10d  CQP     %2d   QFactor(0:User QTable): %d\n", pJVar5->pJpeDev->pJpeCtx[iVar6]->iIndex, *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x1fc), *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x200), *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x35c), uVar1, uVar2);
                    }
                    else if (*(int *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x214) == 1)
                    {
                        uVar2 = *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 800);
                        uVar1 = ((*(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x328)) / ( *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x32c)));
                        seq_printf(m, "   %2d  %4d  %4d %10d  CBR     %2d   BitRate: %d   QFactor: %d/%d\n", pJVar5->pJpeDev->pJpeCtx[iVar6]->iIndex, *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x1fc), *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x200), *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x35c), uVar1, *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x324), *(u32 *)((int)pJVar5->pJpeDev->pJpeCtx[iVar6]->pJpeOpsCB + 0x31c), uVar2);
                    }
                }
            }
        }
        iVar8 = iVar8 + 1;
        pJVar5 = pJVar7;
        pJVar7 = (JpeDevList_t *)(pJVar7->tList).pNext;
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

    CamOsMutexLock(&_gtJpeProcMutex);

    if (nShowCtxInfoDevId < 0 || nShowCtxInfoCtxId < 0)
    {
        seq_printf(m,
                   "Please Specify Dev and Ctx by Following Command:\n  echo [DevId] [CtxId] > /proc/jpe/ctx_info\n");
        CamOsMutexUnlock(&_gtJpeProcMutex);
        return 0;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpeDevList.tList)
    {
        ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpeDevList_t, tList);

        if (ptTmp->pJpeDev)
        {
            for (nCtxCnt = 0; nCtxCnt < 16; nCtxCnt++)
            {
                pJpeCtx = ptTmp->pJpeDev->pJpeCtx[nCtxCnt];
                if (pJpeCtx && nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt)
                {
                    pJpeOps = (JpeOps_t *)pJpeCtx->pJpeOpsCB;
                    pJpeIos = (JpeIos_t *)ptTmp->pJpeDev->pJpeIosCB;

                    JPE_QUEUE_LIST_FOR_EACH_ENTRY(pEncQ, &pJpeIos->tEncodingQueue, node)
                    {
                        nDevEncodingCnt++;
                        if (pEncQ->uCtxId & (1 << pJpeCtx->iIndex))
                            nCtxEncodingCnt++;
                    }

                    JPE_QUEUE_LIST_FOR_EACH_ENTRY(pEncQ, &pJpeIos->tEncDoneQueue, node)
                    {
                        nDevDoneCnt++;
                        if (pEncQ->uCtxId & (1 << pJpeCtx->iIndex))
                            nCtxDoneCnt++;
                    }

                    seq_printf(m, "JPE Dev%d-Ctx%d Info\n", nDevCnt, nCtxCnt);
                    seq_printf(m, "    InputMod     :  0x%x\n", pJpeOps->tInBufCfg.eInBufMode);
                    seq_printf(m, "    Resolution   :  %d x %d\n", pJpeOps->tRawDataCfg.uWidth, pJpeOps->tRawDataCfg.uHeight);
                    seq_printf(m, "    FPS          :  %2d\n", pJpeOps->tRCCfg.uFrmRateNum / pJpeOps->tRCCfg.uFrmRateDen);
                    seq_printf(m, "    Frame Count  :  %d\n", pJpeOps->tRCEncParam.uFrameNum);
                    seq_printf(m, "    Dev/Ctx/Ios  :  NULL ~ NULL ~ %d\n", pJpeIos->tIrqInfo.eJpeDevStatus);
                    seq_printf(m, "    Dev EncCnt/DoneCnt  :  %d ~ %d\n", nDevEncodingCnt, nDevDoneCnt);
                    seq_printf(m, "    Ctx EncCnt/DoneCnt  :  %d ~ %d\n", nCtxEncodingCnt, nCtxDoneCnt);
                    seq_printf(m, "    QFactor(0:User QTable)  :  %d    range(cbr only)[%d/%d]\n", pJpeOps->tRCEncParam.uFrameQf,
                               pJpeOps->tRCCfg.uMaxQFactor, pJpeOps->tRCCfg.uMinQFactor);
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
                    break;
                }
            }
        }

        if (nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt)
            break;

        nDevCnt++;
    }

    if (nShowCtxInfoDevId != nDevCnt || nShowCtxInfoCtxId != nCtxCnt)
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

static int JpeProcShowHisEncParam(struct seq_file *m, void *v)
{
    return 0;
}

static ssize_t JpeProcWriteHisEncParamInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    size_t __maxlen;
    unsigned long val[2];
    char buf[12];

    __maxlen = count;
    if (10 < count)
        __maxlen = 0xb;
    strncpy(buf,"0x00000000\n",0xc);
    if (CamOsCopyFromUpperLayer(buf,buffer,__maxlen) != 0)
        return count;
    buf[__maxlen] = 0;
    if (sscanf(buf,"%li %li",val,val + 1) == 2)
    {
        CamOsMutexLock(&_gtJpeProcMutex);
        CamOsMutexUnlock(&_gtJpeProcMutex);
    }
    count = strnlen(buf,__maxlen);
    return count;
}

static int JpeProcOpenHisEncParam(struct inode *inode, struct file *file)
{
    int iVar1;

    iVar1 = single_open(file,JpeProcShowHisEncParam,0);
    return iVar1;
}

static const struct file_operations JpeProcOpsCtxInfo = {
    .owner   = THIS_MODULE,
    .open    = JpeProcOpenCtxInfo,
    .read    = seq_read,
    .write   = JpeProcWriteCtxInfo,
    .llseek  = seq_lseek,
    .release = single_release,
};

static const struct file_operations JpeProcOpsHisEncParam = {
    NULL, seq_lseek, seq_read, JpeProcWriteHisEncParamInfo, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    JpeProcOpenHisEncParam, NULL, single_release,
};

void JpeProcInit(JpeDev_t *pJpeDev)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    JpeDev_t *pJVar3;
    JpeDev_t *pJVar4;

    pJVar3 = pJpeDev;
    CamOsMutexLock(&_gtJpeProcMutex);
    pJVar4 = (JpeDev_t *)_gJpeDevCnt;
    if (_gJpeDevCnt == 0)
    {
        _gpRootJpeDir = (struct proc_dir_entry *)proc_mkdir("jpe",0);
        if (_gpRootJpeDir == NULL)
        {
            if (-1 < ven_log_filters[3].log_level)
            {
                CamOsPrintf("[ven-e][%s] can not create proc\n",ven_log_filters[3].tag_str);
            }
            goto LAB_0005f912;
        }
        proc_create_data("dev_info",0x124,_gpRootJpeDir,&JpeProcOpsDevInfo,0);
        proc_create_data("ctx_info",0x124,_gpRootJpeDir,&JpeProcOpsCtxInfo,0);
        proc_create_data("histenc_param",0x124,_gpRootJpeDir,&JpeProcOpsHisEncParam,0);
        _gtJpeDevList.tList.pNext = &_gtJpeDevList.tList;
        _gtJpeDevList.tList.pPrev = &_gtJpeDevList.tList;
        pJVar3 = pJVar4;
    }
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    pCVar2 = (struct CamOsListHead_t *) CamOsMemCalloc(1,0xc);
    pCVar1 = _gtJpeDevList.tList.pPrev;
    _gtJpeDevList.tList.pPrev = pCVar2;
    pCVar2[1].pNext = (struct CamOsListHead_t *)pJpeDev;
    pCVar2->pNext = &_gtJpeDevList.tList;
    pCVar2->pPrev = pCVar1;
    pCVar1->pNext = pCVar2;
    _gJpeDevCnt = _gJpeDevCnt + 1;
LAB_0005f912:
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
