#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../../../hal/i6b0/fwVPU_if.h"
#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../../pub/mhal_venc.h"
#include "../../../hal/i6b0/mhve_ios.h"
#include "../../common/inc/drv_venc_module.h"
#include "../inc/drv_venc_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../common/inc/drv_codec_module.h"
#include "../vpuapi/vpuapifunc.h"
#include "../misc/mhal_venc_debug.h"
#include "../vpuapi/product.h"
#include "../vpuapi/wave/wave5.h"
#include "cam_fs_wrapper.h"
#include "cam_os_util_list.h"

extern EncResolution g_VencMaxSupportRes;

struct VencDevList_t
{
    struct CamOsListHead_t tList;
    struct MhalVencDev_t *mdev;
};

typedef struct VencDevList_t VencDevList_t;

#define VEN_LOG_LEVEL_ERR 0

#define VLOG_ERR(fmt, ...)                                                                             \
    do                                                                                                 \
    {                                                                                                  \
        if (ven_log_filters[ven_log_tag].log_level >= VEN_LOG_LEVEL_ERR)                              \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##__VA_ARGS__);     \
    } while (0)

#define VLOG_MSG(fmt, ...) CamOsPrintf("[ven-m][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##__VA_ARGS__)

#define VENC_MEM_CALLOC(num, size)        \
    ({                                    \
        ven_mem_allc_release_cnt++;       \
        CamOsMemCalloc(num, size);        \
    })

#define VENC_MEM_FREE(ptr)                \
    do                                    \
    {                                     \
        CamOsMemRelease(ptr);             \
        ven_mem_allc_release_cnt--;       \
    } while (0)

#define VENC_PROC_MAX_CTX 32

#define W5_VCPU_CUR_PC        0x0004
#define W5_VCPU_CUR_LR        0x0008
#define W5_VPU_PDBG_CTRL      0x0014
#define W5_VPU_PDBG_RDATA_REG 0x001C

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_MHE_DEFAULT;

static CamOsMutex_t _gtVencProcMutex;

static int VencProcShowDevInfo(struct seq_file *m, void *v);
static int VencProcOpenDevInfo(struct inode *inode, struct file *file);
static int VencProcShowCtxInfo(struct seq_file *m, void *v);
static int VencProcOpenCtxInfo(struct inode *inode, struct file *file);
static ssize_t VencProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
void VencProcInit(struct MhalVencDev_t *mdev);
void VencProcDeInit(struct MhalVencDev_t *mdev);

static VencDevList_t _gtVencDevList;
static unsigned int _gVencDevCnt;
struct proc_dir_entry *_gpRootVencDir;
static int nShowCtxInfoDevId = -1;
static int nShowCtxInfoCtxId = -1;

static int VencProcShowDevInfo(struct seq_file *m, void *v)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    u8 bVar4;
    u8 bVar5;
    u32 uVar6;
    int iVar7;
    int iVar8;
    int iVar9;
    EncWaveParam *pEVar10;
    int iVar11;
    char *pcVar12;
    int iVar13;
    int iVar14;
    int iVar15;
    int iVar16;
    uint32 a10;
    int iVar17;
    int iVar18;
    int iVar19;
    int iVar20;
    int iVar21;
    u32 a28;
    struct MhalVencDev_t *pMVar22;
    int a13;
    int iVar23;
    uint32 uVar24;
    uint32 a23;
    EncOpenInfo *pEVar25;
    MhalVencCtx *pMVar26;
    VencDevList_t *pVVar27;
    int iVar28;
    int iVar29;
    u64 uVar30;
    int local_74;
    VencDevList_t *local_70;
    int local_6c;

    CamOsMutexLock(&_gtVencProcMutex);
    local_6c = 0;
    pVVar27 = (VencDevList_t *)_gtVencDevList.tList.pNext;
    local_70 = (VencDevList_t *)(_gtVencDevList.tList.pNext)->pNext;
    while (pVVar27 != &_gtVencDevList)
    {
        pMVar22 = pVVar27->mdev;
        if (pMVar22 != NULL)
        {
            seq_printf(m,"VENC Dev%d mem_cnt:%d mi_reset:%d  fw_reset:%d\n",local_6c, ven_mem_allc_release_cnt,(pMVar22->dev_stat).u32ResetNum[0], (pMVar22->dev_stat).u32ResetNum[1]);
            seq_printf(m, "  Codec Ctx   W    H  MAX_W MAX_H RING      FrmCnt  RC   FPS   GOP  RC-Params\n");
            seq_printf(m, "  -------------------------------------------------------------------------------------\n" );
            local_74 = 0;
            do
            {
                pMVar26 = pVVar27->mdev->p_mctx[local_74];
                if (pMVar26 != NULL)
                {
                    pEVar10 = pMVar26->pWaveParam;
                    pEVar25 = pMVar26->pOpenInfo;
                    iVar17 = pEVar10->maxQpI;
                    a13 = pEVar10->intraPeriod;
                    uVar6 = (u32)pEVar25->frameRateInfoV2.frameRateInfoNum;
                    iVar18 = pEVar10->minQpI;
                    iVar19 = pEVar10->maxQpP;
                    iVar29 = pEVar25->frameRateInfoV2.frameRateInfoDen + 1;
                    iVar20 = pEVar10->minQpP;
                    iVar21 = (int)pEVar25->s8IQpDelta;
                    a28 = (u32)pEVar25->u8GradientLevel;
                    switch(pEVar25->rcMode)
                    {
                        case RC_MODE_CBR:
                        pcVar12 = "H264";
                        if (pEVar25->bitstreamFormat != STD_AVC)
                        {
                            pcVar12 = "H265";
                        }
                        iVar8 = pEVar25->bitRate;
                        iVar28 = ((int)(uVar6 * 100) / (int)(iVar29));
                        iVar9 = pEVar25->picWidth;
                        bVar1 = pMVar26->u8CtxId;
                        iVar13 = pEVar25->picHeight;
                        iVar14 = pEVar25->subFrameSyncEnable;
                        iVar15 = pEVar25->subFrameSyncMode;
                        uVar24 = pMVar26->u32EncCnt;
                        iVar29 = g_VencMaxSupportRes.Width;
                        iVar23 = g_VencMaxSupportRes.Height;
                        iVar7 = ((int)(iVar28) / (int)(100));
                        uVar30 = (((u64)(u32)((int)(iVar28) % (int)(100)) << 32) | (u32)((int)(iVar28) / (int)(100)));
                        iVar16 = (int)(uVar30 >> 0x20);
                        iVar28 = ((int)(iVar8) / (int)(1000000));
                        iVar8 = ((int)(iVar8) / (int)(1000));
                        uVar30 = (((u64)(u32)((int)(iVar8) % (int)(1000)) << 32) | (u32)((int)(iVar8) / (int)(1000)));
                        seq_printf(m, "%s   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  CBR  %2d.%02d  %4d  BitR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta:%d gradient_level:%d\n" ,pcVar12,(u32)bVar1,iVar9,iVar13,iVar29,iVar23,iVar14,iVar15,uVar24,iVar7, iVar16,a13,iVar28,(int)(uVar30 >> 0x20),iVar17,iVar18,iVar19,iVar20,iVar21, a28);
                        break;
                        case RC_MODE_VBR:
                        iVar23 = pEVar25->bitrateChangePosition;
                        pcVar12 = "H264";
                        if (pEVar25->bitstreamFormat != STD_AVC)
                        {
                            pcVar12 = "H265";
                        }
                        iVar7 = ((int)(uVar6 * 100) / (int)(iVar29));
                        iVar13 = pEVar25->picWidth;
                        bVar1 = pMVar26->u8CtxId;
                        iVar9 = pEVar25->bitRate;
                        iVar14 = pEVar25->picHeight;
                        iVar15 = pEVar25->subFrameSyncEnable;
                        iVar16 = pEVar25->subFrameSyncMode;
                        uVar24 = pMVar26->u32EncCnt;
                        iVar29 = g_VencMaxSupportRes.Width;
                        iVar28 = g_VencMaxSupportRes.Height;
                        iVar8 = ((int)(iVar7) / (int)(100));
                        uVar30 = (((u64)(u32)((int)(iVar7) % (int)(100)) << 32) | (u32)((int)(iVar7) / (int)(100)));
                        iVar11 = (int)(uVar30 >> 0x20);
                        iVar7 = ((int)(iVar9) / (int)(1000000));
                        iVar9 = ((int)(iVar9) / (int)(1000));
                        uVar30 = (((u64)(u32)((int)(iVar9) % (int)(1000)) << 32) | (u32)((int)(iVar9) / (int)(1000)));
                        seq_printf(m, "%s   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  VBR  %2d.%02d  %4d  MaxR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta:%d ChangePos: %d gradient_level:%d\n" ,pcVar12,(u32)bVar1,iVar13,iVar14,iVar29,iVar28,iVar15,iVar16,uVar24,iVar8, iVar11,a13,iVar7,(int)(uVar30 >> 0x20),iVar17,iVar18,iVar19,iVar20,iVar21, iVar23,a28);
                        break;
                        case RC_MODE_AVBR:
                        iVar23 = pEVar25->bitrateChangePosition;
                        pcVar12 = "H264";
                        uVar24 = pEVar25->u32MinStillPercent;
                        iVar28 = pEVar25->bitRate;
                        a23 = pEVar25->u32MotionSensitivity;
                        bVar1 = pEVar25->u8MotionResponseLevel;
                        bVar2 = pEVar25->u8MdDownSpeedRatio;
                        bVar3 = pEVar25->u8StillBitrateCompensate;
                        bVar4 = (pMVar26->encParam).md_percentage;
                        if (pEVar25->bitstreamFormat != STD_AVC)
                        {
                            pcVar12 = "H265";
                        }
                        iVar8 = ((int)(uVar6 * 100) / (int)(iVar29));
                        iVar13 = pEVar25->picWidth;
                        bVar5 = pMVar26->u8CtxId;
                        iVar14 = pEVar25->picHeight;
                        iVar15 = pEVar25->subFrameSyncEnable;
                        iVar16 = pEVar25->subFrameSyncMode;
                        a10 = pMVar26->u32EncCnt;
                        iVar29 = g_VencMaxSupportRes.Width;
                        iVar7 = g_VencMaxSupportRes.Height;
                        iVar9 = ((int)(iVar8) / (int)(100));
                        uVar30 = (((u64)(u32)((int)(iVar8) % (int)(100)) << 32) | (u32)((int)(iVar8) / (int)(100)));
                        iVar11 = (int)(uVar30 >> 0x20);
                        iVar8 = ((int)(iVar28) / (int)(1000000));
                        iVar28 = ((int)(iVar28) / (int)(1000));
                        uVar30 = (((u64)(u32)((int)(iVar28) % (int)(1000)) << 32) | (u32)((int)(iVar28) / (int)(1000)));
                        seq_printf(m, "%s   %2d  %4d  %4d  %6d  %6d %2d|%1d  %10d  AVBR  %2d.%02d  %4d  MaxR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta: %d ChangePos:%d MinStillPercent:%d MotionSensitivity:%d MotionResponseLevel:%d MdDownSpeedRatio:%d StillBitrateCompensate:%d md_percentage:%d  i_gradient_level:%d\n" ,pcVar12,(u32)bVar5,iVar13,iVar14,iVar29,iVar7,iVar15,iVar16,a10,iVar9, iVar11,a13,iVar8,(int)(uVar30 >> 0x20),iVar17,iVar18,iVar19,iVar20,iVar21, iVar23,uVar24,a23,(u32)bVar1,(u32)bVar2,(u32)bVar3,(u32)bVar4,a28);
                        break;
                        case RC_MODE_INVALID:
                        iVar17 = pEVar10->pframeQP;
                        iVar18 = pEVar10->intraQP;
                        pcVar12 = "H264";
                        if (pEVar25->bitstreamFormat != STD_AVC)
                        {
                            pcVar12 = "H265";
                        }
                        iVar21 = ((int)(uVar6 * 100) / (int)(iVar29));
                        iVar23 = pEVar25->picWidth;
                        bVar1 = pMVar26->u8CtxId;
                        iVar28 = pEVar25->picHeight;
                        iVar7 = pEVar25->subFrameSyncEnable;
                        iVar8 = pEVar25->subFrameSyncMode;
                        uVar24 = pMVar26->u32EncCnt;
                        iVar19 = g_VencMaxSupportRes.Width;
                        iVar20 = g_VencMaxSupportRes.Height;
                        iVar29 = ((int)(iVar21) / (int)(100));
                        uVar30 = (((u64)(u32)((int)(iVar21) % (int)(100)) << 32) | (u32)((int)(iVar21) / (int)(100)));
                        seq_printf(m, "%s   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  CQP  %2d.%02d  %4d  IQP:%d  PQP:%d\n" ,pcVar12,(u32)bVar1,iVar23,iVar28,iVar19,iVar20,iVar7,iVar8,uVar24,iVar29, (int)(uVar30 >> 0x20),a13,iVar18,iVar17);
                    }
                }
                local_74 = local_74 + 1;
            } while (local_74 != 0x10);
            seq_printf(m,"fw critical_msg:%s\n",pVVar27->mdev->pshm_dev_info->critical_msg);
            seq_printf(m,"fw info        :  (not valid, comming soon)vpu_clk [%d]\n", pVVar27->mdev->pshm_dev_info->vpu_clk);
        }
        local_6c = local_6c + 1;
        pVVar27 = local_70;
        local_70 = (VencDevList_t *)(local_70->tList).pNext;
    }
    CamOsMutexUnlock(&_gtVencProcMutex);
    return 0;
}

static int VencProcOpenDevInfo(struct inode *inode, struct file *file)
{
    int iVar1;

    iVar1 = single_open(file,VencProcShowDevInfo,0);
    return iVar1;
}

static const struct file_operations VencProcOpsDevInfo = {NULL, seq_lseek, seq_read, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, VencProcOpenDevInfo, NULL, single_release};

static int VencProcShowCtxInfo(struct seq_file *m, void *v)
{
    u16 uVar1;
    u8 bVar2;
    u16 uVar3;
    int a;
    int a2;
    int a2_00;
    int a4;
    int a3;
    int a6;
    char *a2_01;
    VencDevList_t *pVVar4;
    MhalVencCtx **ppMVar5;
    EncWaveParam *pEVar6;
    int a5;
    u32 uVar7;
    shm_inst_t *psVar8;
    MhalVencCtx *pMVar9;
    u32 uVar10;
    u32 uVar11;
    u32 uVar12;
    u32 uVar13;
    u32 uVar14;
    u32 uVar15;
    u32 uVar16;
    u64 uVar17;
    int local_4c;
    int local_48;
    VencDevList_t *local_44;

    CamOsMutexLock(&_gtVencProcMutex);
    if ((nShowCtxInfoDevId < 0) || (nShowCtxInfoCtxId < 0))
    {
        seq_printf(m, "Please Specify Dev and Ctx by Following Command:\n  echo [DevId] [CtxId] > /proc/mfe/ctx_info\n" );
    }
    else
    {
        local_4c = 0;
        local_48 = 0;
        pVVar4 = (VencDevList_t *)_gtVencDevList.tList.pNext;
        local_44 = (VencDevList_t *)(_gtVencDevList.tList.pNext)->pNext;
        while (pVVar4 != &_gtVencDevList)
        {
            if (pVVar4->mdev != NULL)
            {
                ppMVar5 = (MhalVencCtx **)&pVVar4->mdev->inst_cnt;
                local_4c = 0;
                do
                {
                    ppMVar5++;
                    pMVar9 = *ppMVar5;
                    if (((pMVar9 != NULL) && (nShowCtxInfoDevId == local_48)) && (nShowCtxInfoCtxId == local_4c))
                    {
                        pEVar6 = pMVar9->pWaveParam;
                        bVar2 = pMVar9->u8Qp;
                        a2_00 = pEVar6->intraPeriod;
                        uVar3 = pMVar9->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
                        uVar1 = pMVar9->pOpenInfo->frameRateInfoV2.frameRateInfoDen;
                        a4 = pEVar6->maxQpI;
                        a3 = pEVar6->minQpI;
                        a6 = pEVar6->maxQpP;
                        a5 = pEVar6->minQpP;
                        seq_printf(m,"Venc Dev%d-Ctx%d Info\n",local_48,local_4c);
                        seq_printf(m,"    Resolution  :  %d x %d\n",pMVar9->pOpenInfo->picWidth, pMVar9->pOpenInfo->picHeight);
                        a = ((int)((u32)uVar3 * 100) / (int)(uVar1 + 1));
                        a2 = ((int)(a) / (int)(100));
                        uVar17 = (((u64)(u32)((int)(a) % (int)(100)) << 32) | (u32)((int)(a) / (int)(100)));
                        seq_printf(m,"    FPS         :  %2d.%02d\n",a2,(int)(uVar17 >> 0x20));
                        seq_printf(m,"    GOP         :  %d\n",a2_00);
                        seq_printf(m,"    Frame Count :  %d\n",pMVar9->u32EncCnt);
                        seq_printf(m,"    Dev/CtxState:  %d ~ %d\n",pMVar9->state,pMVar9->eStatus);
                        seq_printf(m,"    QP          :  %d  i_qp[%d:%d]  p_qp[%d:%d]\n",(u32)bVar2,a3, a4,a5,a6);
                        if (pMVar9->eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
                        {
                            a2_01 = "I";
                        }
                        else
                        {
                            a2_01 = "P";
                        }
                        seq_printf(m,"    Type        :  %s\n",a2_01);
                        seq_printf(m,"    Size(Byte)  :  %d\n",pMVar9->u32EncSize);
                        seq_printf(m, "    EncCnt      :  Fire[%d]  Done[%d]  ISR[%d]  DoneISR[%d] HwErrISR[%d]  FireIn[%d]\n                   Firemid[%d] Fireout[%d] DoneIn[%d] Donemid[%d] Doneout[%d] Cancel[%d]\n" ,pMVar9->u_firecnt,pMVar9->u_donecnt,pMVar9->u_isrcnt,pMVar9->u_done_isrCnt, pMVar9->u_hwerr_isrCnt,pMVar9->u_fireincnt,pMVar9->u_firemidcnt, pMVar9->u_fireoutcnt,pMVar9->u_doneincnt,pMVar9->u_donemidcnt, pMVar9->u_doneoutcnt,pMVar9->u_cancelcnt);
                        seq_printf(m,"    Last GOP Size(byte):  %lld\n",pMVar9->rc_stat[4].gop_byte);
                        seq_printf(m,"    Real kbps   :  %d  %d  %d  %d kbps (1/3/5/10 Sec)\n", pMVar9->rc_stat[0].kbps,pMVar9->rc_stat[1].kbps,pMVar9->rc_stat[2].kbps, pMVar9->rc_stat[3].kbps);
                        uVar7 = pMVar9->rc_stat[0].fps_x100;
                        uVar13 = pMVar9->rc_stat[1].fps_x100;
                        uVar15 = pMVar9->rc_stat[2].fps_x100;
                        uVar10 = pMVar9->rc_stat[3].fps_x100;
                        seq_printf(m, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  (1/3/5/10 Sec)\n" ,uVar7 / 100,uVar7 % 100,uVar13 / 100,uVar13 % 100,uVar15 / 100,uVar15 % 100, uVar10 / 100,uVar10 % 100);
                        uVar7 = pMVar9->rc_stat[0].drop_fps;
                        uVar13 = pMVar9->rc_stat[1].drop_fps;
                        uVar15 = pMVar9->rc_stat[2].drop_fps;
                        uVar10 = pMVar9->rc_stat[3].drop_fps;
                        seq_printf(m, "    drop FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10 Sec)\n", uVar7 / 100,uVar7 % 100,uVar13 / 100,uVar13 % 100,uVar15 / 100,uVar15 % 100, uVar10 / 100,uVar10 % 100);
                        seq_printf(m, "    Enc Time(ms):  Total   Fire     Isr Isr->Done    Done  Done->Start  I-frame   P-frame\n" );
                        uVar10 = pMVar9->rc_stat[0].av_time_ms;
                        uVar14 = pMVar9->rc_stat[0].av_fire_time_ms;
                        uVar12 = pMVar9->rc_stat[0].av_done_start_time_ms;
                        uVar11 = pMVar9->rc_stat[0].av_i_isr_time_ms;
                        uVar16 = pMVar9->rc_stat[0].av_p_isr_time_ms;
                        uVar15 = pMVar9->rc_stat[0].av_isr_time_ms;
                        uVar7 = pMVar9->rc_stat[0].av_done_time_ms;
                        uVar13 = pMVar9->rc_stat[0].av_isr_done_time_ms;
                        seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(1 Sec)\n" ,uVar10 / 100,uVar10 % 100,uVar14 / 100,uVar14 % 100,uVar15 / 100, uVar15 % 100,uVar13 / 100,uVar13 % 100,uVar7 / 100,uVar7 % 100,uVar12 / 100, uVar12 % 100,uVar11 / 100,uVar11 % 100,uVar16 / 100,uVar16 % 100);
                        uVar10 = pMVar9->rc_stat[1].av_time_ms;
                        uVar14 = pMVar9->rc_stat[1].av_fire_time_ms;
                        uVar16 = pMVar9->rc_stat[1].av_p_isr_time_ms;
                        uVar12 = pMVar9->rc_stat[1].av_done_start_time_ms;
                        uVar11 = pMVar9->rc_stat[1].av_i_isr_time_ms;
                        uVar15 = pMVar9->rc_stat[1].av_isr_time_ms;
                        uVar7 = pMVar9->rc_stat[1].av_done_time_ms;
                        uVar13 = pMVar9->rc_stat[1].av_isr_done_time_ms;
                        seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(3 Sec)\n" ,uVar10 / 100,uVar10 % 100,uVar14 / 100,uVar14 % 100,uVar15 / 100, uVar15 % 100,uVar13 / 100,uVar13 % 100,uVar7 / 100,uVar7 % 100,uVar12 / 100, uVar12 % 100,uVar11 / 100,uVar11 % 100,uVar16 / 100,uVar16 % 100);
                        seq_printf(m, "    FW Enc Time(ms):    Seek    Encoding    Packaging    Total    EncStartToPackStart\n" );
                        uVar13 = pMVar9->FWPfStat[5].uSeekTime;
                        uVar11 = pMVar9->FWPfStat[5].uEncodingTime;
                        uVar15 = pMVar9->FWPfStat[5].uPackagingTime;
                        uVar7 = pMVar9->FWPfStat[5].uTotalTime;
                        uVar10 = pMVar9->FWPfStat[5].uTimeEncStartToPackStart;
                        seq_printf(m, "    LAST_1_SEC_AVG :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar13 / 1000,uVar13 % 1000,uVar11 / 1000,uVar11 % 1000,uVar15 / 1000, uVar15 % 1000,uVar7 / 1000,uVar7 % 1000,uVar10 / 1000,uVar10 % 1000);
                        uVar13 = pMVar9->FWPfStat[7].uSeekTime;
                        uVar11 = pMVar9->FWPfStat[7].uEncodingTime;
                        uVar15 = pMVar9->FWPfStat[7].uPackagingTime;
                        uVar7 = pMVar9->FWPfStat[7].uTotalTime;
                        uVar10 = pMVar9->FWPfStat[7].uTimeEncStartToPackStart;
                        seq_printf(m, "    LAST_3_SEC_AVG :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar13 / 1000,uVar13 % 1000,uVar11 / 1000,uVar11 % 1000,uVar15 / 1000, uVar15 % 1000,uVar7 / 1000,uVar7 % 1000,uVar10 / 1000,uVar10 % 1000);
                        uVar13 = pMVar9->FWPfStat[0].uSeekTime;
                        uVar11 = pMVar9->FWPfStat[0].uEncodingTime;
                        uVar15 = pMVar9->FWPfStat[0].uPackagingTime;
                        uVar7 = pMVar9->FWPfStat[0].uTotalTime;
                        uVar10 = pMVar9->FWPfStat[0].uTimeEncStartToPackStart;
                        seq_printf(m, "    LAST_I_FRAME   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar13 / 1000,uVar13 % 1000,uVar11 / 1000,uVar11 % 1000,uVar15 / 1000, uVar15 % 1000,uVar7 / 1000,uVar7 % 1000,uVar10 / 1000,uVar10 % 1000);
                        uVar13 = pMVar9->FWPfStat[1].uSeekTime;
                        uVar11 = pMVar9->FWPfStat[1].uEncodingTime;
                        uVar15 = pMVar9->FWPfStat[1].uPackagingTime;
                        uVar7 = pMVar9->FWPfStat[1].uTotalTime;
                        uVar10 = pMVar9->FWPfStat[1].uTimeEncStartToPackStart;
                        seq_printf(m, "    LAST_P_FRAME   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar13 / 1000,uVar13 % 1000,uVar11 / 1000,uVar11 % 1000,uVar15 / 1000, uVar15 % 1000,uVar7 / 1000,uVar7 % 1000,uVar10 / 1000,uVar10 % 1000);
                        uVar13 = pMVar9->FWPfStat[2].uSeekTime;
                        uVar11 = pMVar9->FWPfStat[2].uEncodingTime;
                        uVar15 = pMVar9->FWPfStat[2].uPackagingTime;
                        uVar7 = pMVar9->FWPfStat[2].uTotalTime;
                        uVar10 = pMVar9->FWPfStat[2].uTimeEncStartToPackStart;
                        seq_printf(m, "    MAX_ENCODING   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar13 / 1000,uVar13 % 1000,uVar11 / 1000,uVar11 % 1000,uVar15 / 1000, uVar15 % 1000,uVar7 / 1000,uVar7 % 1000,uVar10 / 1000,uVar10 % 1000);
                        uVar13 = pMVar9->FWPfStat[3].uSeekTime;
                        uVar11 = pMVar9->FWPfStat[3].uEncodingTime;
                        uVar15 = pMVar9->FWPfStat[3].uPackagingTime;
                        uVar7 = pMVar9->FWPfStat[3].uTotalTime;
                        uVar10 = pMVar9->FWPfStat[3].uTimeEncStartToPackStart;
                        seq_printf(m, "    MAX_PACKAGING  :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar13 / 1000,uVar13 % 1000,uVar11 / 1000,uVar11 % 1000,uVar15 / 1000, uVar15 % 1000,uVar7 / 1000,uVar7 % 1000,uVar10 / 1000,uVar10 % 1000);
                        uVar13 = pMVar9->FWPfStat[4].uSeekTime;
                        uVar11 = pMVar9->FWPfStat[4].uEncodingTime;
                        uVar15 = pMVar9->FWPfStat[4].uPackagingTime;
                        uVar7 = pMVar9->FWPfStat[4].uTotalTime;
                        uVar10 = pMVar9->FWPfStat[4].uTimeEncStartToPackStart;
                        seq_printf(m, "    MAX_TOTAL      :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar13 / 1000,uVar13 % 1000,uVar11 / 1000,uVar11 % 1000,uVar15 / 1000, uVar15 % 1000,uVar7 / 1000,uVar7 % 1000,uVar10 / 1000,uVar10 % 1000);
                        if (ENCODER_STATE_REGISTER_FB < pMVar9->state)
                        {
                            psVar8 = pMVar9->pshm_inst_info;
                            seq_printf(m, "    fw info:    :  id[%d]  num_processed_mb[%d]  runStage[%d]  doneStage[%d]  state[%d]  status[%d]  \ncmd[0x%x]  num[%d]  reason[0x%x]  num_subframe_dropped[%d]\n" ,(u32)psVar8->id,psVar8->num_processed_mb,psVar8->runStage, psVar8->doneStage,psVar8->state,psVar8->status,psVar8->cmd, psVar8->frame_num,psVar8->reason,psVar8->num_subframe_dropped);
                        }
                        break;
                    }
                    local_4c++;
                } while (local_4c != 0x10);
            }
            if ((nShowCtxInfoDevId == local_48) && (nShowCtxInfoCtxId == local_4c)) break;
            local_48++;
            pVVar4 = local_44;
            local_44 = (VencDevList_t *)(local_44->tList).pNext;
        }
        if ((nShowCtxInfoDevId != local_48) || (nShowCtxInfoCtxId != local_4c))
        {
            seq_printf(m,"Venc Dev%d-Ctx%d is Invalid Instance\n",nShowCtxInfoDevId, nShowCtxInfoCtxId);
        }
    }
    CamOsMutexUnlock(&_gtVencProcMutex);
    return 0;
}

static int VencProcOpenCtxInfo(struct inode *inode, struct file *file)
{
    int iVar1;

    iVar1 = single_open(file,VencProcShowCtxInfo,0);
    return iVar1;
}

static ssize_t VencProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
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
        CamOsMutexLock(&_gtVencProcMutex);
        nShowCtxInfoDevId = val[0];
        nShowCtxInfoCtxId = val[1];
        CamOsMutexUnlock(&_gtVencProcMutex);
    }
    count = strnlen(buf,__maxlen);
    return count;
}

static const struct file_operations VencProcOpsCtxInfo = {
    NULL, seq_lseek, seq_read, VencProcWriteCtxInfo, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    VencProcOpenCtxInfo, NULL, single_release,
};

void VencProcInit(struct MhalVencDev_t *mdev)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    MhalVencDev *pMVar3;
    MhalVencDev *pMVar4;

    pMVar3 = mdev;
    CamOsMutexLock(&_gtVencProcMutex);
    pMVar4 = (MhalVencDev *)_gVencDevCnt;
    if (_gVencDevCnt == 0)
    {
        _gpRootVencDir = (struct proc_dir_entry *)proc_mkdir("mhe",0);
        if (_gpRootVencDir == NULL)
        {
            if (-1 < ven_log_filters[0].log_level)
            {
                CamOsPrintf("[ven-e][%s] can not create proc\n",ven_log_filters[0].tag_str);
            }
            goto LAB_0006b0a8;
        }
        proc_create_data("dev_info",0x124,_gpRootVencDir,&VencProcOpsDevInfo,0);
        proc_create_data("ctx_info",0x124,_gpRootVencDir,&VencProcOpsCtxInfo,0);
        _gtVencDevList.tList.pNext = &_gtVencDevList.tList;
        _gtVencDevList.tList.pPrev = &_gtVencDevList.tList;
        pMVar3 = pMVar4;
    }
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    pCVar2 = (struct CamOsListHead_t *) CamOsMemCalloc(1,0xc);
    pCVar1 = _gtVencDevList.tList.pPrev;
    _gtVencDevList.tList.pPrev = pCVar2;
    pCVar2[1].pNext = (struct CamOsListHead_t *)mdev;
    pCVar2->pNext = &_gtVencDevList.tList;
    pCVar2->pPrev = pCVar1;
    pCVar1->pNext = pCVar2;
    _gVencDevCnt = _gVencDevCnt + 1;
LAB_0006b0a8:
    CamOsMutexUnlock(&_gtVencProcMutex);
}

void VencProcDeInit(struct MhalVencDev_t *mdev)
{
    VencDevList_t *p0;
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    VencDevList_t *pVVar3;

    CamOsMutexLock(&_gtVencProcMutex);
    if (_gVencDevCnt != 0)
    {
        if (_gVencDevCnt == 1)
        {
            remove_proc_entry("dev_info",_gpRootVencDir);
            remove_proc_entry("ctx_info",_gpRootVencDir);
            remove_proc_entry("mhe",NULL);
            _gpRootVencDir = NULL;
        }
        p0 = (VencDevList_t *)_gtVencDevList.tList.pNext;
        pVVar3 = (VencDevList_t *)(_gtVencDevList.tList.pNext)->pNext;
        while (p0 != &_gtVencDevList)
        {
            if (p0->mdev == mdev)
            {
                pCVar1 = (p0->tList).pNext;
                pCVar2 = (p0->tList).pPrev;
                pCVar1->pPrev = pCVar2;
                pCVar2->pNext = pCVar1;
                (p0->tList).pNext = (struct CamOsListHead_t *)0x100100;
                (p0->tList).pPrev = (struct CamOsListHead_t *)0x200200;
                CamOsMemRelease(p0);
                ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
            }
            p0 = pVVar3;
            pVVar3 = (VencDevList_t *)(pVVar3->tList).pNext;
        }
        _gVencDevCnt = _gVencDevCnt - 1;
    }
    CamOsMutexUnlock(&_gtVencProcMutex);
}
