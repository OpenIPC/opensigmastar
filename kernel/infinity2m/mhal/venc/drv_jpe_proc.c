#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "drv_jpe_dev.h"
#include "drv_jpe_proc.h"
#include "hal_jpe_ios.h"
#include "hal_jpe_ops.h"

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

extern JpeOutBufCfg_t tCurrentOutBufCfg;

typedef struct JpeDevList_t
{
    struct CamOsListHead_t tList;
    JpeDev_t *mdev;
} JpeDevList_t;

static CamOsMutex_t _gtJpeProcMutex;
static JpeDevList_t _gtJpeDevList;
static u32 _gJpeDevCnt;
struct proc_dir_entry *_gpRootJpeDir;
static s32 nShowCtxInfoDevId = -1;
static s32 nShowCtxInfoCtxId = -1;
static s32 nShowHisEncParamDevId = -1;
static s32 nShowHisEncParamCtxId = -1;

static int JpeProcShowDevInfo(struct seq_file *m, void *v)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpeDevList_t *ptTmp;
    JpeOps_t *pJpeOps;
    JpeHalHandle_t *pJpeHalHandle;
    JpeCfg_t *pJpeCfg;
    JpeIos_t *pIos;
    int nDevCnt = 0;
    int nCtxCnt;

    CamOsMutexLock(&_gtJpeProcMutex);

    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpeDevList.tList)
    {
        ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpeDevList_t, tList);
        if (ptTmp->mdev)
        {
            pIos = ptTmp->mdev->p_asicip;
            seq_printf(m, "JPE Dev%d (bank 0x%04X) mem_cnt:%d\n", nDevCnt, (pIos->nBaseAddr & 0xffffff) >> 9, ven_mem_allc_release_cnt);
            seq_printf(m, "  Ctx     W     H     FrmCnt   RC    FPS   RC-Params\n");
            seq_printf(m, " -------------------------------------------------------------------------------\n");
            for (nCtxCnt = 0; nCtxCnt < 16; nCtxCnt++)
            {
                if (ptTmp->mdev->user[nCtxCnt].pCtx)
                {
                    pJpeOps = ptTmp->mdev->user[nCtxCnt].pCtx->p_handle;
                    pJpeHalHandle = &pJpeOps->tJpeHalHandle;
                    pJpeCfg = &ptTmp->mdev->user[nCtxCnt].pCtx->tJpeCfg;
                    switch (pJpeCfg->tRCCfg.eRCMod)
                    {
                        case JPE_RCMOD_CQP:
                            seq_printf(m, "   %2d  %4d  %4d %10d  CQP     NULL   QP: %d\n", ptTmp->mdev->user[nCtxCnt].pCtx->i_index,
                                       pJpeCfg->nWidth, pJpeCfg->nHeight, pJpeHalHandle->nFrameNum, pJpeHalHandle->tRCCfg.nQFactor);
                            break;
                        case JPE_RCMOD_CBR:
                            seq_printf(m, "   %2d  %4d  %4d %10d  CBR     %2d   BitRate: %d\n", ptTmp->mdev->user[nCtxCnt].pCtx->i_index,
                                       pJpeCfg->nWidth, pJpeCfg->nHeight, pJpeHalHandle->nFrameNum,
                                       pJpeCfg->tRCCfg.nFrmRateNum / pJpeCfg->tRCCfg.nFrmRateDen, pJpeCfg->tRCCfg.nBitRate);
                            break;
                        default:
                            break;
                    }
                }
            }
        }
        nDevCnt++;
    }

    CamOsMutexUnlock(&_gtJpeProcMutex);

    return 0;
}

static int JpeProcOpenDevInfo(struct inode *inode, struct file *file)
{
    return single_open(file, JpeProcShowDevInfo, NULL);
}

static const struct file_operations JpeProcOpsDevInfo = {
    .open = JpeProcOpenDevInfo,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static int JpeProcShowCtxInfo(struct seq_file *m, void *v)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpeDevList_t *ptTmp;
    JpeOps_t *pJpeOps;
    JpeHalHandle_t *pJpeHalHandle;
    JpeCfg_t *pJpeCfg;
    JpeIos_t *pIos;
    int nDevCnt = 0;
    int nCtxCnt = 0;

    CamOsMutexLock(&_gtJpeProcMutex);

#define CTX(i) (ptTmp->mdev->user[nCtxCnt].pCtx->rc_stat[i])
    if (nShowCtxInfoDevId < 0 || nShowCtxInfoCtxId < 0)
    {
        seq_printf(m, "Please Specify Dev and Ctx by Following Command:\n  echo [DevId] [CtxId] > /proc/jpe/ctx_info\n");
    }
    else
    {
        CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpeDevList.tList)
        {
            ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpeDevList_t, tList);
            if (ptTmp->mdev)
            {
                for (nCtxCnt = 0; nCtxCnt < 16; nCtxCnt++)
                {
                    if (ptTmp->mdev->user[nCtxCnt].pCtx && nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt)
                    {
                        pIos = ptTmp->mdev->p_asicip;
                        pJpeOps = ptTmp->mdev->user[nCtxCnt].pCtx->p_handle;
                        pJpeHalHandle = &pJpeOps->tJpeHalHandle;
                        pJpeCfg = &ptTmp->mdev->user[nCtxCnt].pCtx->tJpeCfg;
                        seq_printf(m, "JPE Dev%d-Ctx%d Info\n", nDevCnt, nCtxCnt);
                        seq_printf(m, "    Resolution   :  %d x %d\n", pJpeCfg->nWidth, pJpeCfg->nHeight);
                        seq_printf(m, "    FPS          :  %2d.%02d\n", CTX(0).fps_x100 / 100, CTX(0).fps_x100 % 100);
                        seq_printf(m, "    Frame Count  :  %d\n", pJpeHalHandle->nFrameNum);
                        seq_printf(m, "    Dev/Ctx/Ios  :  %d ~ %d ~ %d\n", ptTmp->mdev->i_state,
                                   ptTmp->mdev->user[nCtxCnt].pCtx->i_state, pIos->eJpeDevStatus);
                        seq_printf(m, "    QFactor      :  %d\n", pJpeHalHandle->tRCCfg.nQFactor);
                        seq_printf(m, "    CurSize(Bit) :  %d ~ %d\n", pIos->nEncodeSize, pIos->nTotalEncodeSize);
                        seq_printf(m, "    OutbufSize   :  %d\n", tCurrentOutBufCfg.nOutBufSize);
                        seq_printf(m, "    LastSize(Bit):  %d\n", pJpeHalHandle->tRCEncParam.nLastEncBit);
                        seq_printf(m, "    EncCnt       :  Fire[%d]  Done[%d]  ISR[%d]  DoneISR[%d]  FireIn[%d]  DoneIn[%d]  FireOut[%d]  DoneOut[%d] Cancel[%d]\n",
                                   ptTmp->mdev->u_firecnt, ptTmp->mdev->u_donecnt, ptTmp->mdev->u_isrcnt, ptTmp->mdev->u_done_isrCnt,
                                   ptTmp->mdev->u_fireincnt, ptTmp->mdev->u_doneincnt, ptTmp->mdev->u_fireoutcnt,
                                   ptTmp->mdev->u_doneoutcnt, ptTmp->mdev->u_cancelcnt);
                        seq_printf(m, "    Real kbps   : %6d %6d %6d %6d %6d (1/3/5/10/60 Sec)\n", CTX(0).kbps, CTX(1).kbps, CTX(2).kbps,
                                   CTX(3).kbps, CTX(4).kbps);
                        seq_printf(m, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10/60 Sec)\n",
                                   CTX(0).fps_x100 / 100, CTX(0).fps_x100 % 100,
                                   CTX(1).fps_x100 / 100, CTX(1).fps_x100 % 100,
                                   CTX(2).fps_x100 / 100, CTX(2).fps_x100 % 100,
                                   CTX(3).fps_x100 / 100, CTX(3).fps_x100 % 100,
                                   CTX(4).fps_x100 / 100, CTX(4).fps_x100 % 100);
                        seq_printf(m, "    Enc Time(ms):  Total   Fire    Isr   Isr->Done    Done  Done->Start\n");
                        seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d  %2d.%02d       %2d.%02d  %2d.%02d      (1 Sec)\n",
                                   CTX(0).av_time_ms / 100, CTX(0).av_time_ms % 100,
                                   CTX(0).av_fire_time_ms / 100, CTX(0).av_fire_time_ms % 100,
                                   CTX(0).av_isr_time_ms / 100, CTX(0).av_isr_time_ms % 100,
                                   CTX(0).av_isr_done_time_ms / 100, CTX(0).av_isr_done_time_ms % 100,
                                   CTX(0).av_done_time_ms / 100, CTX(0).av_done_time_ms % 100,
                                   CTX(0).av_done_start_time_ms / 100, CTX(0).av_done_start_time_ms % 100);
                        seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d  %2d.%02d       %2d.%02d  %2d.%02d      (3 Sec)\n",
                                   CTX(1).av_time_ms / 100, CTX(1).av_time_ms % 100,
                                   CTX(1).av_fire_time_ms / 100, CTX(1).av_fire_time_ms % 100,
                                   CTX(1).av_isr_time_ms / 100, CTX(1).av_isr_time_ms % 100,
                                   CTX(1).av_isr_done_time_ms / 100, CTX(1).av_isr_done_time_ms % 100,
                                   CTX(1).av_done_time_ms / 100, CTX(1).av_done_time_ms % 100,
                                   CTX(1).av_done_start_time_ms / 100, CTX(1).av_done_start_time_ms % 100);
                        break;
                    }
                }
            }
            if (nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt)
            {
                break;
            }
            nDevCnt++;
        }

        if (nShowCtxInfoDevId != nDevCnt || nShowCtxInfoCtxId != nCtxCnt)
        {
            seq_printf(m, "JPE Dev%d-Ctx%d is Invalid Instance\n", nShowCtxInfoDevId, nShowCtxInfoCtxId);
        }
    }
#undef CTX

    CamOsMutexUnlock(&_gtJpeProcMutex);

    return 0;
}

static int JpeProcOpenCtxInfo(struct inode *inode, struct file *file)
{
    return single_open(file, JpeProcShowCtxInfo, NULL);
}

static ssize_t JpeProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val[2];

    if (CamOsCopyFromUpperLayer(buf, (void *)buffer, len))
        return count;
    buf[len] = '\0';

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
    .open = JpeProcOpenCtxInfo,
    .read = seq_read,
    .write = JpeProcWriteCtxInfo,
    .llseek = seq_lseek,
    .release = single_release,
};

static int JpeProcShowHisEncParam(struct seq_file *m, void *v)
{
    JpeOps_t *pJpeOps;
    JpeHalHandle_t *pJpeHalHandle;
    struct CamOsListHead_t *ptPos, *ptQ;
    JpeDevList_t *ptTmp;
    int nDevCnt = 0;
    int nCtxCnt = 0;
    int i, nHistIdx;

    CamOsMutexLock(&_gtJpeProcMutex);

    if (nShowHisEncParamDevId < 0 || nShowHisEncParamCtxId < 0)
    {
        seq_printf(m, "Please Specify Dev and Ctx by Following Command:\n  echo [DevId] [CtxId] > /proc/jpe/histenc_param\n");
    }
    else
    {
        CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpeDevList.tList)
        {
            ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpeDevList_t, tList);
            if (ptTmp->mdev)
            {
                for (nCtxCnt = 0; nCtxCnt < 16; nCtxCnt++)
                {
                    if (ptTmp->mdev->user[nCtxCnt].pCtx && nShowHisEncParamDevId == nDevCnt && nShowHisEncParamCtxId == nCtxCnt)
                    {
                        pJpeOps = ptTmp->mdev->user[nCtxCnt].pCtx->p_handle;
                        pJpeHalHandle = &pJpeOps->tJpeHalHandle;
                        seq_printf(m, "JPE Dev%d-Ctx%d Info\n", nDevCnt, nCtxCnt);
                        for (i = 1; i < 91; i++)
                        {
                            nHistIdx = pJpeHalHandle->tRCEncParam.tHistQBit.nHistEncBit[i - 1];
                            if (nHistIdx)
                            {
                                seq_printf(m, "  qFactor: %d; EncBit %d\n", i, nHistIdx);
                            }
                        }
                        break;
                    }
                }
            }
            if (nShowHisEncParamDevId == nDevCnt && nShowHisEncParamCtxId == nCtxCnt)
            {
                break;
            }
            nDevCnt++;
        }

        if (nShowHisEncParamDevId != nDevCnt || nShowHisEncParamCtxId != nCtxCnt)
        {
            seq_printf(m, "JPE Dev%d-Ctx%d is Invalid Instance\n", nShowHisEncParamDevId, nShowHisEncParamCtxId);
        }
    }

    CamOsMutexUnlock(&_gtJpeProcMutex);

    return 0;
}

static ssize_t JpeProcWriteHisEncParamInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val[2];

    if (CamOsCopyFromUpperLayer(buf, (void *)buffer, len))
        return count;
    buf[len] = '\0';

    if (sscanf(buf, "%li %li", &val[0], &val[1]) == 2)
    {
        CamOsMutexLock(&_gtJpeProcMutex);
        nShowHisEncParamDevId = val[0];
        nShowHisEncParamCtxId = val[1];
        CamOsMutexUnlock(&_gtJpeProcMutex);
    }

    return strnlen(buf, len);
}

static int JpeProcOpenHisEncParam(struct inode *inode, struct file *file)
{
    return single_open(file, JpeProcShowHisEncParam, NULL);
}

static const struct file_operations JpeProcOpsHisEncParam = {
    .open = JpeProcOpenHisEncParam,
    .read = seq_read,
    .write = JpeProcWriteHisEncParamInfo,
    .llseek = seq_lseek,
    .release = single_release,
};

void JpeProcInit(JpeDev_t *mdev)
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
            goto EXIT;
        }
        pde = proc_create("dev_info", 0444, _gpRootJpeDir, &JpeProcOpsDevInfo);
        pde = proc_create("ctx_info", 0444, _gpRootJpeDir, &JpeProcOpsCtxInfo);
        pde = proc_create("histenc_param", 0444, _gpRootJpeDir, &JpeProcOpsHisEncParam);
        CAM_OS_INIT_LIST_HEAD(&_gtJpeDevList.tList);
    }

    ptNewEntry = MEM_CALLC(1, sizeof(JpeDevList_t));
    ptNewEntry->mdev = mdev;
    CAM_OS_LIST_ADD_TAIL(&ptNewEntry->tList, &_gtJpeDevList.tList);

    _gJpeDevCnt++;

EXIT:
    CamOsMutexUnlock(&_gtJpeProcMutex);
}

void JpeProcDeInit(JpeDev_t *mdev)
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
            if (ptTmp->mdev == mdev)
            {
                CAM_OS_LIST_DEL(ptPos);
                MEM_FREE(ptTmp);
            }
        }

        _gJpeDevCnt--;
    }

    CamOsMutexUnlock(&_gtJpeProcMutex);
}
