#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../../hal/common/inc/njpeg_def.h"
#include "../inc/mdrv_jpd_st.h"
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/kernel.h>

struct JpdDevList_t
{
    struct CamOsListHead_t tList;
    JPD_Dev_t *mdev;
};

typedef struct JpdDevList_t JpdDevList_t;

static int JpdProcShowDevInfo(struct seq_file *m, void *v);
static ssize_t JpdProcWriteDevInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int JpdProcOpenDevInfo(struct inode *inode, struct file *file);
static ssize_t JpdProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int JpdProcShowCtxInfo(struct seq_file *m, void *v);
static int JpdProcOpenCtxInfo(struct inode *inode, struct file *file);
static int JpdProcShowHisDecodeParam(struct seq_file *m, void *v);
static ssize_t JpdProcWriteHisDecodeParamInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int JpdProcOpenHisDecodeParam(struct inode *inode, struct file *file);
void JpdProcInit(JPD_Dev_t *mdev);
void JpdProcDeInit(JPD_Dev_t *mdev);

static CamOsMutex_t _gtJpdProcMutex;
static JpdDevList_t _gtJpdDevList;
static u32 _gJpdDevCnt;
struct proc_dir_entry *_gpRootJpdDir;

static s32 nShowCtxInfoDevId;
static s32 nShowCtxInfoCtxId;

static s32 nShowHisEncParamDevId;
static s32 nShowHisEncParamCtxId;

static int JpdProcShowDevInfo(struct seq_file *m, void *v)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpdDevList_t *ptTmp;

    CamOsMutexLock(&_gtJpdProcMutex);

    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpdDevList.tList)
    {
        ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpdDevList_t, tList);

        if (ptTmp->mdev)
        {
            seq_printf(m, "NULL\n");
        }
    }

    CamOsMutexUnlock(&_gtJpdProcMutex);

    return 0;
}

static ssize_t JpdProcWriteDevInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[12] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val[2];

    if (CamOsCopyFromUpperLayer(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li %li", &val[0], &val[1]) == 2)
    {
        CamOsMutexLock(&_gtJpdProcMutex);

        CamOsPrintf("val [%d] [%d] success\n", val[0], val[1]);
        CamOsMutexUnlock(&_gtJpdProcMutex);
    }

    return strnlen(buf, len);
}

static int JpdProcOpenDevInfo(struct inode *inode, struct file *file) { return single_open(file, JpdProcShowDevInfo, NULL); }

static const struct file_operations JpdProcOpsDevInfo = {
    .owner   = THIS_MODULE,
    .open    = JpdProcOpenDevInfo,
    .read    = seq_read,
    .write   = JpdProcWriteDevInfo,
    .llseek  = seq_lseek,
    .release = single_release,
};

static ssize_t JpdProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[12] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val[2];

    if (CamOsCopyFromUpperLayer(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li %li", &val[0], &val[1]) == 2)
    {
        CamOsMutexLock(&_gtJpdProcMutex);
        nShowCtxInfoDevId = val[0];
        nShowCtxInfoCtxId = val[1];

        CamOsPrintf("val [%d] [%d] success\n", val[0], val[1]);
        CamOsMutexUnlock(&_gtJpdProcMutex);
    }

    return strnlen(buf, len);
}

static int JpdProcShowCtxInfo(struct seq_file *m, void *v)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpdDevList_t *ptTmp;
    int nDevCnt = 0;
    int nCtxCnt = 0;

    CamOsMutexLock(&_gtJpdProcMutex);

    if (nShowCtxInfoDevId < 0 || nShowCtxInfoCtxId < 0)
    {
        seq_printf(m, "Please Specify Dev and Ctx by Following Command:\n  echo [DevId] [CtxId] > /proc/jpd/ctx_info\n");
    }
    else
    {
        CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpdDevList.tList)
        {
            ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpdDevList_t, tList);

            if (ptTmp->mdev)
            {
                for (nCtxCnt = 0; nCtxCnt < 16; nCtxCnt++)
                {
                    if (ptTmp->mdev->user[nCtxCnt].pCtx
                        && nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt)
                    {
                        seq_printf(m, "NULL\n");
                    }
                }
            }

            if (nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt)
                break;

            nDevCnt++;
        }

        if (nShowCtxInfoDevId != nDevCnt || nShowCtxInfoCtxId != nCtxCnt)
        {
            seq_printf(m, "JPD Dev%d-Ctx%d is Invalid Instance\n", nShowCtxInfoDevId, nShowCtxInfoCtxId);
        }
    }

    CamOsMutexUnlock(&_gtJpdProcMutex);

    return 0;
}

static int JpdProcOpenCtxInfo(struct inode *inode, struct file *file) { return single_open(file, JpdProcShowCtxInfo, NULL); }

static const struct file_operations JpdProcOpsCtxInfo = {
    .owner   = THIS_MODULE,
    .open    = JpdProcOpenCtxInfo,
    .read    = seq_read,
    .write   = JpdProcWriteCtxInfo,
    .llseek  = seq_lseek,
    .release = single_release,
};

static int JpdProcShowHisDecodeParam(struct seq_file *m, void *v)
{
    JPD_Ctx_t *pJPD_Ctx_t;
    struct CamOsListHead_t *ptPos, *ptQ;
    JpdDevList_t *ptTmp;
    MS_S32 nDevCnt = 0;
    MS_S32 nCtxCnt = 0;

    seq_printf(m, "seq_printf JpdProcShowHisEncParam\n");

    CamOsMutexLock(&_gtJpdProcMutex);

    if (nShowHisEncParamDevId < 0 || nShowHisEncParamCtxId < 0)
    {
        seq_printf(m, "Please Specify Dev and Ctx by Following Command:\n  echo [DevId] [CtxId] > /proc/jpd/histenc_param\n");
    }
    else
    {
        CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpdDevList.tList)
        {
            ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpdDevList_t, tList);

            if (ptTmp->mdev)
            {
                for (nCtxCnt = 0; nCtxCnt < 16; nCtxCnt++)
                {
                    if (ptTmp->mdev->user[nCtxCnt].pCtx
                        && nShowHisEncParamDevId == nDevCnt && nShowHisEncParamCtxId == nCtxCnt)
                    {
                        pJPD_Ctx_t = ptTmp->mdev->user[nCtxCnt].pCtx;

                        seq_printf(m, "JPD Dev%d-Ctx%d Info\n", nDevCnt, nCtxCnt);
                        seq_printf(m, "JPD Extel MSG :\n");
                        seq_printf(m, "     phyOutputBufAddr[0]=0x%llx\n", pJPD_Ctx_t->stOutputBuf.phyOutputBufAddr[0]);
                        seq_printf(m, "     ERROR CODE = %d.        JPD_DbgLevel = %d\n", pJPD_Ctx_t->Error_code, pJPD_Ctx_t->JPD_DbgLevel);
                        seq_printf(m, "     bIsMjpeg = %d           u8DecodeType = %d.  eOutputFmt=yuv422. eOutputMode=%d\n",
                                   pJPD_Ctx_t->bIsMjpeg, pJPD_Ctx_t->u8DecodeType, pJPD_Ctx_t->eOutputMode);

                        seq_printf(m, "JPD IMAGE MSG :\n");

                        seq_printf(m, "     Image Scan_type = %d\n", pJPD_Ctx_t->stDealInfo.u8Scan_type);

                        seq_printf(m, "     ImgWidth        = %d,        ImgHeight = %d\n", pJPD_Ctx_t->stHeadInfo.u16Image_x_size, pJPD_Ctx_t->stHeadInfo.u16Image_y_size);
                        seq_printf(m, "     OriWidth        = %d,        OriHeight = %d\n", pJPD_Ctx_t->stHeadInfo.u16OriImg_x_size, pJPD_Ctx_t->stHeadInfo.u16OriImg_y_size);
                        seq_printf(m, "     AlignedImgWidth = %d, AlignedImgHeight = %d,AlignedImgPitch = %d\n",
                                   pJPD_Ctx_t->stDealInfo.u16AlignedImgWidth, pJPD_Ctx_t->stDealInfo.u16AlignedImgHeight, pJPD_Ctx_t->stDealInfo.u16AlignedImgPitch);

                        seq_printf(m, "JPD SCALE MSG :\n");
                        seq_printf(m, "     ScaleDown = %d, DownScaleRatio = %d\n", pJPD_Ctx_t->stDealInfo.u8ScaleDownFactor, pJPD_Ctx_t->stDealInfo.u8DownScaleRatio);

                        seq_printf(m, "decode [%d] frame\n", pJPD_Ctx_t->total_frame);
                        seq_printf(m, "----------------------timr----------------------\n");
                        seq_printf(m, "    Dec Time(ms):  Total     Extra   OneFrame     trg        Isr->Done    \n");
                        seq_printf(m, "                  %3d.%02d     %2d.%02d  %3d.%02d       %2d.%02d       %2d.%02d       (1 Sec)\n",
                                   pJPD_Ctx_t->tRCStates[0].av_time_ms / 100, pJPD_Ctx_t->tRCStates[0].av_time_ms % 100,
                                   pJPD_Ctx_t->tRCStates[0].av_extra_time_ms / 100, pJPD_Ctx_t->tRCStates[0].av_extra_time_ms % 100,
                                   pJPD_Ctx_t->tRCStates[0].av_oneframe_time_ms / 100, pJPD_Ctx_t->tRCStates[0].av_oneframe_time_ms % 100,
                                   pJPD_Ctx_t->tRCStates[0].av_isr_time_ms / 100, pJPD_Ctx_t->tRCStates[0].av_isr_time_ms % 100,
                                   pJPD_Ctx_t->tRCStates[0].av_isr_done_time_ms / 100, pJPD_Ctx_t->tRCStates[0].av_isr_done_time_ms % 100);

                        seq_printf(m, "\n");
                        seq_printf(m, "----------------------fps----------------------\n");
                        seq_printf(m, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10/60 Sec)\n",
                                   pJPD_Ctx_t->tRCStates[0].fps_x100 / 100, pJPD_Ctx_t->tRCStates[0].fps_x100 % 100,
                                   pJPD_Ctx_t->tRCStates[1].fps_x100 / 100, pJPD_Ctx_t->tRCStates[1].fps_x100 % 100,
                                   pJPD_Ctx_t->tRCStates[2].fps_x100 / 100, pJPD_Ctx_t->tRCStates[2].fps_x100 % 100,
                                   pJPD_Ctx_t->tRCStates[3].fps_x100 / 100, pJPD_Ctx_t->tRCStates[3].fps_x100 % 100,
                                   pJPD_Ctx_t->tRCStates[4].fps_x100 / 100, pJPD_Ctx_t->tRCStates[4].fps_x100 % 100);
                        break;
                    }
                }
            }

            if (nShowHisEncParamDevId == nDevCnt && nShowHisEncParamCtxId == nCtxCnt)
                break;

            nDevCnt++;
        }

        if (nShowHisEncParamDevId != nDevCnt || nShowHisEncParamCtxId != nCtxCnt)
        {
            seq_printf(m, "JPD Dev%d-Ctx%d is Invalid Instance\n", nShowHisEncParamDevId, nShowHisEncParamCtxId);
        }
    }

    CamOsMutexUnlock(&_gtJpdProcMutex);

    return 0;
}

static ssize_t JpdProcWriteHisDecodeParamInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[12] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val[2];

    if (CamOsCopyFromUpperLayer(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li %li", &val[0], &val[1]) == 2)
    {
        CamOsMutexLock(&_gtJpdProcMutex);

        CamOsPrintf("val[0] = %d val[1] = %d\n", val[0], val[1]);
        nShowHisEncParamDevId = val[0];
        nShowHisEncParamCtxId = val[1];
        CamOsMutexUnlock(&_gtJpdProcMutex);
    }

    return strnlen(buf, len);
}

static int JpdProcOpenHisDecodeParam(struct inode *inode, struct file *file) { return single_open(file, JpdProcShowHisDecodeParam, NULL); }

static const struct file_operations JpdProcOpsHisDecodeParam = {
    .owner   = THIS_MODULE,
    .open    = JpdProcOpenHisDecodeParam,
    .read    = seq_read,
    .write   = JpdProcWriteHisDecodeParamInfo,
    .llseek  = seq_lseek,
    .release = single_release,
};

void JpdProcInit(JPD_Dev_t *mdev)
{
    struct proc_dir_entry *pde;
    JpdDevList_t *ptNewEntry;

    CamOsMutexLock(&_gtJpdProcMutex);

    if (_gJpdDevCnt == 0)
    {
        _gpRootJpdDir = proc_mkdir("jpd", NULL);
        if (!_gpRootJpdDir)
        {
            CamOsPrintf("can not create proc\n");
            goto RETURN;
        }

        pde = proc_create("dev_info", 0444, _gpRootJpdDir, &JpdProcOpsDevInfo);
        pde = proc_create("ctx_info", 0444, _gpRootJpdDir, &JpdProcOpsCtxInfo);
        pde = proc_create("histdec_param", 0444, _gpRootJpdDir, &JpdProcOpsHisDecodeParam);

        CAM_OS_INIT_LIST_HEAD(&_gtJpdDevList.tList);
    }

    ptNewEntry = CamOsMemCalloc(1, sizeof(JpdDevList_t));
    if (ptNewEntry)
    {
        ptNewEntry->mdev = mdev;
        CAM_OS_LIST_ADD_TAIL(&ptNewEntry->tList, &_gtJpdDevList.tList);
    }

    _gJpdDevCnt++;

RETURN:
    CamOsMutexUnlock(&_gtJpdProcMutex);
}

void JpdProcDeInit(JPD_Dev_t *mdev)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    JpdDevList_t *ptTmp;

    CamOsMutexLock(&_gtJpdProcMutex);

    if (_gJpdDevCnt)
    {
        if (_gJpdDevCnt == 1)
        {
            remove_proc_entry("dev_info", _gpRootJpdDir);
            remove_proc_entry("ctx_info", _gpRootJpdDir);
            remove_proc_entry("histdec_param", _gpRootJpdDir);

            remove_proc_entry("jpd", NULL);
            _gpRootJpdDir = NULL;
        }

        CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtJpdDevList.tList)
        {
            ptTmp = CAM_OS_LIST_ENTRY(ptPos, JpdDevList_t, tList);

            if (ptTmp->mdev == mdev)
            {
                CAM_OS_LIST_DEL(ptPos);
                CamOsMemRelease(ptTmp);
            }
        }

        _gJpdDevCnt--;
    }

    CamOsMutexUnlock(&_gtJpdProcMutex);
}
