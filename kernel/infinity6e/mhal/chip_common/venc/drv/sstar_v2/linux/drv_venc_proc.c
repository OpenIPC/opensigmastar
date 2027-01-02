#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6e/fwVPU_if.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../../pub/mhal_venc.h"
#include "../../../hal/i6e/mhve_ios.h"
#include "../../common/inc/drv_codec_module.h"
#include "../../common/inc/drv_venc_module.h"
#include "../inc/drv_venc_wrapper.h"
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
    MhalVencDev *mdev;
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
void VencProcInit(MhalVencDev *mdev);
void VencProcDeInit(MhalVencDev *mdev);

static VencDevList_t _gtVencDevList;
static u32 _gVencDevCnt;
struct proc_dir_entry *_gpRootVencDir;
static s32 nShowCtxInfoDevId = -1;
static s32 nShowCtxInfoCtxId = -1;

static int VencProcShowDevInfo(struct seq_file *m, void *v)
{
    u8 uVar1;
    u32 uVar2;
    int iVar3;
    char *pcVar4;
    uint32 uVar5;
    u8 *puVar7;
    uint32 uVar9;
    int iVar10;
    int iVar11;
    int iVar12;
    int iVar13;
    int iVar14;
    int iVar15;
    int iVar16;
    u32 uVar19;
    u32 uVar20;
    u32 uVar21;
    int iVar22;
    u32 uVar25;
    u32 uVar26;
    u32 uVar27;
    u64 uVar28;
    VencDevList_t *local_74;
    int local_6c;
    VencDevList_t *local_68;
    int local_64;

    CamOsMutexLock(&_gtVencProcMutex);
    local_74 = (VencDevList_t *)_gtVencDevList.tList.pNext;
    local_64 = 0;
    local_68 = (VencDevList_t *)(_gtVencDevList.tList.pNext)->pNext;
    while (local_74 != &_gtVencDevList)
    {
        if (local_74->mdev != NULL)
        {
            uVar5 = (local_74->mdev->dev_stat).u32ResetNum[1];
            uVar9 = (local_74->mdev->dev_stat).u32ResetNum[0];
            seq_printf(m, "VENC Dev%d mem_cnt:%d mi_reset:%d  fw_reset:%d\n", local_64, ven_mem_allc_release_cnt, uVar9, uVar5);
            seq_printf(m, "  Codec Ctx   W    H  MAX_W MAX_H RING      FrmCnt  RC   FPS   GOP  RC-Params\n");
            seq_printf(m, "  -------------------------------------------------------------------------------------\n");
            for (local_6c = 0; local_6c < 0x10; local_6c++)
            {
                if (local_74->mdev->p_mctx[local_6c] != NULL)
                {
                    iVar10 = local_74->mdev->p_mctx[local_6c]->pWaveParam->intraPeriod;
                    uVar21 = (u32)local_74->mdev->p_mctx[local_6c]->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
                    iVar11 = local_74->mdev->p_mctx[local_6c]->pWaveParam->maxQpI;
                    iVar22 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1;
                    iVar12 = local_74->mdev->p_mctx[local_6c]->pWaveParam->minQpI;
                    iVar13 = local_74->mdev->p_mctx[local_6c]->pWaveParam->maxQpP;
                    iVar14 = local_74->mdev->p_mctx[local_6c]->pWaveParam->minQpP;
                    iVar15 = (int)local_74->mdev->p_mctx[local_6c]->pOpenInfo->s8IQpDelta;
                    uVar2 = (u32)local_74->mdev->p_mctx[local_6c]->pOpenInfo->u8GradientLevel;
                    switch (local_74->mdev->p_mctx[local_6c]->pOpenInfo->rcMode)
                    {
                        case RC_MODE_CBR:
                            uVar19 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitRate;
                            puVar7 = (local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitstreamFormat == STD_AVC) ? "H264" : "H265";
                            uVar21 = ((int)(uVar21 * 100) / (int)(iVar22));
                            uVar1 = local_74->mdev->p_mctx[local_6c]->u8CtxId;
                            iVar16 = ((int)uVar19 / 1000) % 1000;
                            iVar22 = (int)uVar19 / 1000000;
                            uVar28 = (((u64)(u32)((int)(uVar21) % (int)(100)) << 32) | (u32)((int)(uVar21) / (int)(100)));
                            uVar5 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->picHeight;
                            uVar9 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->picWidth;
                            seq_printf(m, "%s   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  CBR  %2d.%02d  %4d  BitR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta:%d gradient_level:%d\n", puVar7, uVar1, uVar9, uVar5, g_VencMaxSupportRes.Width, g_VencMaxSupportRes.Height, local_74->mdev->p_mctx[local_6c]->pOpenInfo->subFrameSyncEnable, local_74->mdev->p_mctx[local_6c]->pOpenInfo->subFrameSyncMode, local_74->mdev->p_mctx[local_6c]->u32EncCnt, uVar21 / 100, (int)(uVar28 >> 0x20), iVar10, iVar22, iVar16, iVar11, iVar12, iVar13, iVar14, iVar15, uVar2);
                            break;
                        case RC_MODE_VBR:
                            iVar16 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitrateChangePosition;
                            uVar19 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitRate;
                            puVar7 = (local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitstreamFormat == STD_AVC) ? "H264" : "H265";
                            uVar21 = ((int)(uVar21 * 100) / (int)(iVar22));
                            uVar1 = local_74->mdev->p_mctx[local_6c]->u8CtxId;
                            iVar3 = ((int)uVar19 / 1000) % 1000;
                            iVar22 = (int)uVar19 / 1000000;
                            uVar28 = (((u64)(u32)((int)(uVar21) % (int)(100)) << 32) | (u32)((int)(uVar21) / (int)(100)));
                            uVar5 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->picHeight;
                            uVar9 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->picWidth;
                            seq_printf(m, "%s   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  VBR  %2d.%02d  %4d  MaxR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta:%d ChangePos: %d gradient_level:%d\n", puVar7, uVar1, uVar9, uVar5, g_VencMaxSupportRes.Width, g_VencMaxSupportRes.Height, local_74->mdev->p_mctx[local_6c]->pOpenInfo->subFrameSyncEnable, local_74->mdev->p_mctx[local_6c]->pOpenInfo->subFrameSyncMode, local_74->mdev->p_mctx[local_6c]->u32EncCnt, uVar21 / 100, (int)(uVar28 >> 0x20), iVar10, iVar22, iVar3, iVar11, iVar12, iVar13, iVar14, iVar15, iVar16, uVar2);
                            break;
                        case RC_MODE_AVBR:
                            iVar16 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitrateChangePosition;
                            puVar7 = "H264";
                            uVar25 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitRate;
                            uVar26 = (u32)local_74->mdev->p_mctx[local_6c]->pOpenInfo->u8MotionResponseLevel;
                            uVar27 = (u32)local_74->mdev->p_mctx[local_6c]->pOpenInfo->u8MdDownSpeedRatio;
                            uVar19 = (u32)local_74->mdev->p_mctx[local_6c]->pOpenInfo->u8StillBitrateCompensate;
                            uVar20 = (u32)(local_74->mdev->p_mctx[local_6c]->encParam).md_percentage;
                            if (local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitstreamFormat != STD_AVC)
                                puVar7 = "H265";
                            uVar21 = ((int)(uVar21 * 100) / (int)(iVar22));
                            uVar1 = local_74->mdev->p_mctx[local_6c]->u8CtxId;
                            iVar3 = ((int)uVar25 / 1000) % 1000;
                            iVar22 = (int)uVar25 / 1000000;
                            uVar28 = (((u64)(u32)((int)(uVar21) % (int)(100)) << 32) | (u32)((int)(uVar21) / (int)(100)));
                            uVar5 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->picHeight;
                            uVar9 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->picWidth;
                            seq_printf(m, "%s   %2d  %4d  %4d  %6d  %6d %2d|%1d  %10d  AVBR  %2d.%02d  %4d  MaxR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta: %d ChangePos:%d MinStillPercent:%d MotionSensitivity:%d MotionResponseLevel:%d MdDownSpeedRatio:%d StillBitrateCompensate:%d md_percentage:%d  i_gradient_level:%d\n", puVar7, uVar1, uVar9, uVar5, g_VencMaxSupportRes.Width, g_VencMaxSupportRes.Height, local_74->mdev->p_mctx[local_6c]->pOpenInfo->subFrameSyncEnable, local_74->mdev->p_mctx[local_6c]->pOpenInfo->subFrameSyncMode, local_74->mdev->p_mctx[local_6c]->u32EncCnt, uVar21 / 100, (int)(uVar28 >> 0x20), iVar10, iVar22, iVar3, iVar11, iVar12, iVar13, iVar14, iVar15, iVar16, local_74->mdev->p_mctx[local_6c]->pOpenInfo->u32MinStillPercent, local_74->mdev->p_mctx[local_6c]->pOpenInfo->u32MotionSensitivity, uVar26, uVar27, uVar19, uVar20, uVar2);
                            break;
                        case RC_MODE_INVALID:
                            iVar11 = local_74->mdev->p_mctx[local_6c]->pWaveParam->intraQP;
                            iVar12 = local_74->mdev->p_mctx[local_6c]->pWaveParam->pframeQP;
                            puVar7 = "H264";
                            if (local_74->mdev->p_mctx[local_6c]->pOpenInfo->bitstreamFormat != STD_AVC)
                                puVar7 = "H265";
                            uVar21 = ((int)(uVar21 * 100) / (int)(iVar22));
                            uVar1 = local_74->mdev->p_mctx[local_6c]->u8CtxId;
                            uVar28 = (((u64)(u32)((int)(uVar21) % (int)(100)) << 32) | (u32)((int)(uVar21) / (int)(100)));
                            uVar5 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->picHeight;
                            uVar9 = local_74->mdev->p_mctx[local_6c]->pOpenInfo->picWidth;
                            seq_printf(m, "%s   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  CQP  %2d.%02d  %4d  IQP:%d  PQP:%d\n", puVar7, uVar1, uVar9, uVar5, g_VencMaxSupportRes.Width, g_VencMaxSupportRes.Height, local_74->mdev->p_mctx[local_6c]->pOpenInfo->subFrameSyncEnable, local_74->mdev->p_mctx[local_6c]->pOpenInfo->subFrameSyncMode, local_74->mdev->p_mctx[local_6c]->u32EncCnt, uVar21 / 100, (int)(uVar28 >> 0x20), iVar10, iVar11, iVar12);
                    }
                }
            }
            seq_printf(m, "fw critical_msg:%s\n", local_74->mdev->pshm_dev_info->critical_msg);
            seq_printf(m, "fw info        :  (not valid, comming soon)vpu_clk [%d]\n", local_74->mdev->pshm_dev_info->vpu_clk);
        }
        local_64 = local_64 + 1;
        local_74 = local_68;
        local_68 = (VencDevList_t *)(local_68->tList).pNext;
    }
    uVar21 = 0;
    seq_printf(m, "\n----VCPU STATUS-----\n");
    do
    {
        codec3_write_register(0,0x14,uVar21 | 0x200);
        uVar2 = codec3_read_register(0,0x1c);
        if (uVar21 < 0x10)
        {
            seq_printf(m, "0x%08x ", uVar2);
            if ((uVar21 & 3) == 3)
                seq_printf(m, "\n");
        }
        else
        {
            switch (uVar21)
            {
                case 0x10:
                    pcVar4 = "CR0: 0x%08x\t";
                    break;
                case 0x11:
                    pcVar4 = "CR1: 0x%08x\n";
                    break;
                case 0x12:
                    pcVar4 = "ML:  0x%08x\t";
                    break;
                case 0x13:
                    pcVar4 = "MH:  0x%08x\n";
                    break;
                case 0x15:
                    pcVar4 = "LR:  0x%08x\n";
                    break;
                case 0x16:
                    pcVar4 = "PC:  0x%08x\n";
                    break;
                case 0x17:
                    pcVar4 = "SR:  0x%08x\n";
                    break;
                case 0x18:
                    pcVar4 = "SSP: 0x%08x\n";
                    break;
                default:
                    goto LAB_0006aba2;
            }
            seq_printf(m,pcVar4,uVar2);
        }
    LAB_0006aba2:
        uVar21 = uVar21 + 1;
        if (uVar21 == 0x19)
        {
            iVar22 = 10;
            do
            {
                uVar21 = codec3_read_register(0,4);
                uVar2 = codec3_read_register(0,8);
                seq_printf(m, "PC=0x%x LR=0x%x\n", uVar21, uVar2);
                iVar22 = iVar22 + -1;
            } while (iVar22 != 0);
            CamOsMutexUnlock(&_gtVencProcMutex);
            return 0;
        }
    } while ( true );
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
    u16 uVar2;
    u8 uVar3;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;
    int iVar8;
    u8 *puVar9;
    VencDevList_t *pVVar10;
    MhalVencCtx **ppMVar11;
    EncWaveParam *pEVar12;
    int iVar13;
    shm_inst_t *psVar14;
    MhalVencCtx *pMVar15;
    int iVar16;
    u32 uVar17;
    u32 uVar18;
    u32 uVar19;
    u32 uVar20;
    u32 uVar21;
    u32 uVar22;
    u64 uVar23;
    int local_48;
    int local_44;
    VencDevList_t *local_40;

    CamOsMutexLock(&_gtVencProcMutex);
    if ((nShowCtxInfoDevId < 0) || (nShowCtxInfoCtxId < 0))
    {
        seq_printf(m, "Please Specify Dev and Ctx by Following Command:\n  echo [DevId] [CtxId] > /proc/mfe/ctx_info\n" );
    }
    else
    {
        local_48 = 0;
        local_44 = 0;
        pVVar10 = (VencDevList_t *)_gtVencDevList.tList.pNext;
        local_40 = (VencDevList_t *)(_gtVencDevList.tList.pNext)->pNext;
        while (pVVar10 != &_gtVencDevList)
        {
            if (pVVar10->mdev != NULL)
            {
                local_48 = 0;
                ppMVar11 = pVVar10->mdev->p_mctx;
                do
                {
                    pMVar15 = *ppMVar11;
                    if (((pMVar15 != NULL) && (local_44 == nShowCtxInfoDevId)) && (nShowCtxInfoCtxId == local_48))
                    {
                        pEVar12 = pMVar15->pWaveParam;
                        uVar3 = pMVar15->u8Qp;
                        iVar16 = pEVar12->intraPeriod;
                        uVar1 = pMVar15->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
                        uVar2 = pMVar15->pOpenInfo->frameRateInfoV2.frameRateInfoDen;
                        iVar6 = pEVar12->maxQpI;
                        iVar7 = pEVar12->minQpI;
                        iVar8 = pEVar12->maxQpP;
                        iVar13 = pEVar12->minQpP;
                        seq_printf(m,"Venc Dev%d-Ctx%d Info\n",local_44,local_48);
                        seq_printf(m,"    Resolution  :  %d x %d\n",pMVar15->pOpenInfo->picWidth, pMVar15->pOpenInfo->picHeight);
                        uVar4 = ((int)((u32)uVar1 * 100) / (int)(uVar2 + 1));
                        uVar23 = (((u64)(u32)((int)(uVar4) % (int)(100)) << 32) | (u32)((int)(uVar4) / (int)(100)));
                        seq_printf(m,"    FPS         :  %2d.%02d\n",uVar4 / 100,(int)(uVar23 >> 0x20));
                        seq_printf(m,"    GOP         :  %d\n",iVar16);
                        seq_printf(m,"    Frame Count :  %d\n",pMVar15->u32EncCnt);
                        seq_printf(m,"    Dev/CtxState:  %d ~ %d\n",pMVar15->state,pMVar15->eStatus);
                        seq_printf(m,"    QP          :  %d  i_qp[%d:%d]  p_qp[%d:%d]\n",uVar3,iVar7,iVar6, iVar13,iVar8);
                        puVar9 = "I";
                        if (pMVar15->eRefType != E_MHAL_VENC_REF_TYPE_BASE_IDR)
                        {
                            puVar9 = "P";
                        }
                        seq_printf(m,"    Type        :  %s\n",puVar9);
                        seq_printf(m,"    Size(Byte)  :  %d\n",pMVar15->u32EncSize);
                        seq_printf(m, "    EncCnt      :  Fire[%d]  Done[%d]  ISR[%d]  DoneISR[%d] HwErrISR[%d]  FireIn[%d]\n                   Firemid[%d] Fireout[%d] DoneIn[%d] Donemid[%d] Doneout[%d] Cancel[%d]\n" ,pMVar15->u_firecnt,pMVar15->u_donecnt,pMVar15->u_isrcnt, pMVar15->u_done_isrCnt,pMVar15->u_hwerr_isrCnt,pMVar15->u_fireincnt, pMVar15->u_firemidcnt,pMVar15->u_fireoutcnt,pMVar15->u_doneincnt, pMVar15->u_donemidcnt,pMVar15->u_doneoutcnt,pMVar15->u_cancelcnt);
                        seq_printf(m,"    Last GOP Size(byte):  %lld\n",pMVar15->rc_stat[4].gop_byte);
                        seq_printf(m,"    Real kbps   :  %d  %d  %d  %d kbps (1/3/5/10 Sec)\n", pMVar15->rc_stat[0].kbps,pMVar15->rc_stat[1].kbps,pMVar15->rc_stat[2].kbps, pMVar15->rc_stat[3].kbps);
                        uVar4 = pMVar15->rc_stat[0].fps_x100;
                        uVar21 = pMVar15->rc_stat[3].fps_x100;
                        uVar19 = pMVar15->rc_stat[2].fps_x100;
                        uVar5 = pMVar15->rc_stat[1].fps_x100;
                        seq_printf(m, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  (1/3/5/10 Sec)\n" ,uVar4 / 100,uVar4 % 100,uVar5 / 100,uVar5 % 100,uVar19 / 100,uVar19 % 100, uVar21 / 100,uVar21 % 100);
                        uVar21 = pMVar15->rc_stat[3].drop_fps;
                        uVar4 = pMVar15->rc_stat[0].drop_fps;
                        uVar19 = pMVar15->rc_stat[2].drop_fps;
                        uVar5 = pMVar15->rc_stat[1].drop_fps;
                        seq_printf(m, "    drop FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10 Sec)\n", uVar4 / 100,uVar4 % 100,uVar5 / 100,uVar5 % 100,uVar19 / 100,uVar19 % 100, uVar21 / 100,uVar21 % 100);
                        seq_printf(m, "    Enc Time(ms):  Total   Fire     Isr Isr->Done    Done  Done->Start  I-frame   P-frame\n" );
                        uVar22 = pMVar15->rc_stat[0].av_time_ms;
                        uVar21 = pMVar15->rc_stat[0].av_i_isr_time_ms;
                        uVar5 = pMVar15->rc_stat[0].av_isr_done_time_ms;
                        uVar20 = pMVar15->rc_stat[0].av_fire_time_ms;
                        uVar18 = pMVar15->rc_stat[0].av_isr_time_ms;
                        uVar17 = pMVar15->rc_stat[0].av_done_time_ms;
                        uVar19 = pMVar15->rc_stat[0].av_done_start_time_ms;
                        uVar4 = pMVar15->rc_stat[0].av_p_isr_time_ms / 100;
                        seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(1 Sec)\n" ,uVar22 / 100,uVar22 % 100,uVar20 / 100,uVar20 % 100,uVar18 / 100, uVar18 % 100,uVar5 / 100,uVar5 % 100,uVar17 / 100,uVar17 % 100,uVar19 / 100, uVar19 % 100,uVar21 / 100,uVar21 % 100,uVar4, pMVar15->rc_stat[0].av_p_isr_time_ms + uVar4 * -100);
                        uVar22 = pMVar15->rc_stat[1].av_time_ms;
                        uVar21 = pMVar15->rc_stat[1].av_i_isr_time_ms;
                        uVar5 = pMVar15->rc_stat[1].av_isr_done_time_ms;
                        uVar20 = pMVar15->rc_stat[1].av_fire_time_ms;
                        uVar18 = pMVar15->rc_stat[1].av_isr_time_ms;
                        uVar17 = pMVar15->rc_stat[1].av_done_time_ms;
                        uVar19 = pMVar15->rc_stat[1].av_done_start_time_ms;
                        uVar4 = pMVar15->rc_stat[1].av_p_isr_time_ms / 100;
                        seq_printf(m, "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(3 Sec)\n" ,uVar22 / 100,uVar22 % 100,uVar20 / 100,uVar20 % 100,uVar18 / 100, uVar18 % 100,uVar5 / 100,uVar5 % 100,uVar17 / 100,uVar17 % 100,uVar19 / 100, uVar19 % 100,uVar21 / 100,uVar21 % 100,uVar4, pMVar15->rc_stat[1].av_p_isr_time_ms + uVar4 * -100);
                        seq_printf(m, "    FW Enc Time(ms):    Seek    Encoding    Packaging    Total    EncStartToPackStart\n" );
                        uVar5 = pMVar15->FWPfStat[5].uSeekTime;
                        uVar17 = pMVar15->FWPfStat[5].uTimeEncStartToPackStart;
                        uVar4 = pMVar15->FWPfStat[5].uTotalTime;
                        uVar19 = pMVar15->FWPfStat[5].uEncodingTime;
                        uVar21 = pMVar15->FWPfStat[5].uPackagingTime;
                        uVar23 = (((u64)((u32)(uVar5) % (u32)(1000)) << 32) | ((u32)(uVar5) / (u32)(1000)));
                        seq_printf(m,"    LAST_1_SEC_AVG :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar5 / 1000,(int)(uVar23 >> 0x20),uVar19 / 1000,uVar19 % 1000,uVar21 / 1000, uVar21 % 1000,uVar4 / 1000,uVar4 % 1000,uVar17 / 1000,uVar17 % 1000);
                        uVar19 = pMVar15->FWPfStat[7].uSeekTime;
                        uVar17 = pMVar15->FWPfStat[7].uTimeEncStartToPackStart;
                        uVar21 = pMVar15->FWPfStat[7].uTotalTime;
                        uVar5 = pMVar15->FWPfStat[7].uEncodingTime;
                        uVar4 = pMVar15->FWPfStat[7].uPackagingTime;
                        seq_printf(m,"    LAST_3_SEC_AVG :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar19 / 1000,uVar19 % 1000,uVar5 / 1000,uVar5 % 1000,uVar4 / 1000, uVar4 % 1000,uVar21 / 1000,uVar21 % 1000,uVar17 / 1000,uVar17 % 1000);
                        uVar19 = pMVar15->FWPfStat[0].uSeekTime;
                        uVar4 = pMVar15->FWPfStat[0].uPackagingTime;
                        uVar21 = pMVar15->FWPfStat[0].uTotalTime;
                        uVar17 = pMVar15->FWPfStat[0].uTimeEncStartToPackStart;
                        uVar5 = pMVar15->FWPfStat[0].uEncodingTime;
                        seq_printf(m,"    LAST_I_FRAME   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar19 / 1000,uVar19 % 1000,uVar5 / 1000,uVar5 % 1000,uVar4 / 1000, uVar4 % 1000,uVar21 / 1000,uVar21 % 1000,uVar17 / 1000,uVar17 % 1000);
                        uVar19 = pMVar15->FWPfStat[1].uSeekTime;
                        uVar17 = pMVar15->FWPfStat[1].uTimeEncStartToPackStart;
                        uVar21 = pMVar15->FWPfStat[1].uTotalTime;
                        uVar5 = pMVar15->FWPfStat[1].uEncodingTime;
                        uVar4 = pMVar15->FWPfStat[1].uPackagingTime;
                        seq_printf(m,"    LAST_P_FRAME   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar19 / 1000,uVar19 % 1000,uVar5 / 1000,uVar5 % 1000,uVar4 / 1000, uVar4 % 1000,uVar21 / 1000,uVar21 % 1000,uVar17 / 1000,uVar17 % 1000);
                        uVar19 = pMVar15->FWPfStat[2].uSeekTime;
                        uVar17 = pMVar15->FWPfStat[2].uTimeEncStartToPackStart;
                        uVar21 = pMVar15->FWPfStat[2].uTotalTime;
                        uVar5 = pMVar15->FWPfStat[2].uEncodingTime;
                        uVar4 = pMVar15->FWPfStat[2].uPackagingTime;
                        seq_printf(m,"    MAX_ENCODING   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar19 / 1000,uVar19 % 1000,uVar5 / 1000,uVar5 % 1000,uVar4 / 1000, uVar4 % 1000,uVar21 / 1000,uVar21 % 1000,uVar17 / 1000,uVar17 % 1000);
                        uVar19 = pMVar15->FWPfStat[3].uSeekTime;
                        uVar17 = pMVar15->FWPfStat[3].uTimeEncStartToPackStart;
                        uVar21 = pMVar15->FWPfStat[3].uTotalTime;
                        uVar5 = pMVar15->FWPfStat[3].uEncodingTime;
                        uVar4 = pMVar15->FWPfStat[3].uPackagingTime;
                        seq_printf(m,"    MAX_PACKAGING  :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar19 / 1000,uVar19 % 1000,uVar5 / 1000,uVar5 % 1000,uVar4 / 1000, uVar4 % 1000,uVar21 / 1000,uVar21 % 1000,uVar17 / 1000,uVar17 % 1000);
                        uVar19 = pMVar15->FWPfStat[4].uSeekTime;
                        uVar4 = pMVar15->FWPfStat[4].uPackagingTime;
                        uVar21 = pMVar15->FWPfStat[4].uTotalTime;
                        uVar17 = pMVar15->FWPfStat[4].uTimeEncStartToPackStart;
                        uVar5 = pMVar15->FWPfStat[4].uEncodingTime;
                        seq_printf(m,"    MAX_TOTAL      :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n", uVar19 / 1000,uVar19 % 1000,uVar5 / 1000,uVar5 % 1000,uVar4 / 1000, uVar4 % 1000,uVar21 / 1000,uVar21 % 1000,uVar17 / 1000,uVar17 % 1000);
                        if (ENCODER_STATE_REGISTER_FB < pMVar15->state)
                        {
                            psVar14 = pMVar15->pshm_inst_info;
                            seq_printf(m, "    fw info:    :  id[%d]  num_processed_mb[%d]  runStage[%d]  doneStage[%d]  state[%d]  status[%d]  \ncmd[0x%x]  num[%d]  reason[0x%x]  num_subframe_dropped[%d]\n" ,psVar14->id,psVar14->num_processed_mb,psVar14->runStage,psVar14->doneStage ,psVar14->state,psVar14->status,psVar14->cmd,psVar14->frame_num, psVar14->reason,psVar14->num_subframe_dropped);
                        }
                        break;
                    }
                    local_48 = local_48 + 1;
                    ppMVar11 = ppMVar11 + 1;
                } while (local_48 != 0x10);
            }
            if ((nShowCtxInfoDevId == local_44) && (local_48 == nShowCtxInfoCtxId)) break;
            local_44 = local_44 + 1;
            pVVar10 = local_40;
            local_40 = (VencDevList_t *)(local_40->tList).pNext;
        }
        if ((nShowCtxInfoDevId != local_44) || (local_48 != nShowCtxInfoCtxId))
        {
            seq_printf(m,"Venc Dev%d-Ctx%d is Invalid Instance\n", nShowCtxInfoDevId, nShowCtxInfoCtxId);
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

void VencProcInit(MhalVencDev *mdev)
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

void VencProcDeInit(MhalVencDev *mdev)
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
