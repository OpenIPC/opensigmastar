#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/fwVPU_if.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../vpuapi/vpuapifunc.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../misc/mhal_venc_debug.h"
#include "../vpuapi/product.h"
#include "../vpuapi/wave/wave5.h"
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include "cam_fs_wrapper.h"
#include "cam_os_util_list.h"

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

struct VencDevList_t
{
    struct CamOsListHead_t tList;
    MhalCodecDev *mdev;
};

typedef struct VencDevList_t VencDevList_t;

typedef enum
{
    E_SHOW_ALL = 65535,
    E_SHOW_VCPU_STATUS = 1,
    E_SHOW_CASE_2 = 2,
    E_SHOW_CASE_3 = 4,
    E_SHOW_CASE_MAX = 0x80000000,
} VencFwInfoLv_e;

static inline void DumpBuffer(const char *path, uint32 filelen, void *pBuf, uint64 phyaddr);
RetType Wave5VpuDumpBuffer(int32 coreIdx, char *path);
static int VencProcShowFwDbg(struct seq_file *m, void *v);
static int VencProcOpenFwDbg(struct inode *inode, struct file *file);
static ssize_t VencProcWriteFwDbg(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int VencProcShowDevInfo(struct seq_file *m, void *v);
static int VencProcOpenDevInfo(struct inode *inode, struct file *file);
static int VencProcShowCtxInfo(struct seq_file *m, void *v);
static int VencProcOpenCtxInfo(struct inode *inode, struct file *file);
static ssize_t VencProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
static inline int VencProcShowFwInfo(struct seq_file *m, void *v);
static int VencProcOpenFwInfo(struct inode *inode, struct file *file);
static ssize_t VencProcWriteFwInfo(struct file *file, const char *buffer, size_t count, loff_t *pos);
void VencProcInit(MhalCodecDev *mdev);
void VencProcDeInit(MhalCodecDev *mdev);

CamOsMutex_t gtVencProcMutex;
static VencDevList_t _gtVencDevList;
static u32 _gVencDevCnt = 0;
struct proc_dir_entry *_gpRootVencDir = NULL;
static s32 nShowCtxInfoDevId = -1;
static s32 nShowCtxInfoCtxId = -1;
static VencFwInfoLv_e geVencInfoLv = E_SHOW_ALL;

static inline void DumpBuffer(const char *path, uint32 filelen, void *pBuf, uint64 phyaddr)
{
    CamFsFd tFD;

    VLOG_MSG("CamFs Start[%s] len=0x%x pBuf=%p phyaddr=0x%llx.\n", path, filelen, pBuf, phyaddr);

    if (CamFsOpen(&tFD, path, O_RDWR | O_CREAT, 0644) != CAM_FS_OK)
    {
        VLOG_ERR("Open %s FAIL\n", path);
        return;
    }

    VLOG_MSG("Open %s filelen=%d SUCCESS\n", path, filelen);
    CamFsWrite(tFD, pBuf, filelen);
    CamFsClose(tFD);
}

RetType Wave5VpuDumpBuffer(int32 coreIdx, char *path)
{
    int i;
    char szBufName[64] = {0};
    codec3_info_t *pstCodec3 = codec3_get_device_info(coreIdx);

    CamOsSnprintf(szBufName, sizeof(szBufName), "%s/fw_%s.data", path, "code_buffer");
    DumpBuffer(szBufName, pstCodec3->vpu_code_memory.size, (void *)pstCodec3->vpu_code_memory.virt_addr,
               pstCodec3->vpu_code_memory.phys_addr);
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s/fw_%s.data", path, "ramlog_buffer");
    DumpBuffer(szBufName, pstCodec3->ramlog_vdb.size, (void *)pstCodec3->ramlog_vdb.virt_addr,
               pstCodec3->ramlog_vdb.phys_addr);

    for (i = 0; i < VENC_PROC_MAX_CTX; i++)
    {
        MhalCodecDev *pstMhalCodecDev = MHAL_VENC_Get_GDev();
        MhalVencCtx *pCtx = pstMhalCodecDev->p_mctx[i];

        if (pCtx)
        {
            CodecInst *pInstance = pCtx->pHandle;
            EncInfo *pEncInfo;

            if (!pInstance)
            {
                VLOG_MSG("enc ctx=%d pInstance is null.\n", pCtx->u8CtxId);
            }
            else
            {
                pEncInfo = &pInstance->CodecInfo->encInfo;

                CamOsSnprintf(szBufName, sizeof(szBufName), "%s/fw_%s_%d.data", path, "ven_work", pCtx->u8CtxId);
                DumpBuffer(szBufName, pEncInfo->vbWork.size, (void *)pEncInfo->vbWork.virt_addr,
                           pEncInfo->vbWork.phys_addr);
                CamOsSnprintf(szBufName, sizeof(szBufName), "%s/fw_%s_%d.data", path, "ven_task", pCtx->u8CtxId);
                DumpBuffer(szBufName, pEncInfo->vbTask.size, (void *)pEncInfo->vbTask.virt_addr,
                           pEncInfo->vbTask.phys_addr);
            }
        }
    }

    for (i = 0; i < VENC_PROC_MAX_CTX; i++)
    {
        MhalCodecDev *pstMhalCodecDev = MHAL_VDEC_Get_GDev();
        MhalVdecCtx *pCtx = pstMhalCodecDev->p_mctx[i];

        if (pCtx)
        {
            CodecInst *pInstance = pCtx->pHandle;
            DecInfo *pDecInfo;

            if (!pInstance)
            {
                VLOG_MSG("dec ctx=%d pInstance is null.\n", pCtx->u8CtxId);
            }
            else
            {
                pDecInfo = &pInstance->CodecInfo->decInfo;

                CamOsSnprintf(szBufName, sizeof(szBufName), "%s/fw_%s_%d.data", path, "vde_work", pCtx->u8CtxId);
                DumpBuffer(szBufName, pDecInfo->vbWork.size, (void *)pDecInfo->vbWork.virt_addr,
                           pDecInfo->vbWork.phys_addr);
            }
        }
    }

    return RETCODE_SUCCESS;
}

static int VencProcShowFwDbg(struct seq_file *m, void *v)
{
    seq_printf(m, "usage help:\n");
    seq_printf(m, "echo 1 > /proc/mhe/dbg_file: flush fw cache.\n");
    seq_printf(m, "echo 2 > /proc/mhe/dbg_file: dump fw status to ramlog buffer.\n");
    seq_printf(m, "echo 3 [path] > /proc/mhe/dbg_file: dump fw buffer to path(/vendor or /mnt).\n");

    return 0;
}

static int VencProcOpenFwDbg(struct inode *inode, struct file *file)
{
    return single_open(file, VencProcShowFwDbg, NULL);
}

static ssize_t VencProcWriteFwDbg(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char   buf[] = "0x00000000\n";
    char   path[64] = {0};
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long ulDbgCase = -1;
    int ret;

    if (CamOsCopyFromUpperLayer(buf, buffer, len))
        return count;

    buf[len] = 0;
    ret = sscanf(buf, "%li %s", &ulDbgCase, path);
    if (ret == 1 || ret == 2)
    {
        if (ulDbgCase == 1)
        {
            VLOG_MSG("%s:%d case 1 flush.\n", __FUNCTION__, 151);
            Wave5VpuFlush(0);
        }
        else if (ulDbgCase == 2)
        {
            VLOG_MSG("%s:%d case 2 query staus.\n", __FUNCTION__, 155);
            Wave5VpuQueryStatus(0);
        }
        else if (ulDbgCase == 3 && ret == 2)
        {
            VLOG_MSG("%s:%d case 3 dump buffer path=%s.\n", __FUNCTION__, 159, path);
            Wave5VpuDumpBuffer(0, path);
        }
        else
        {
            VLOG_MSG("%s:%d unsupport case 0x%x path=%s.\n", __FUNCTION__, 163, ulDbgCase, path);
        }
    }

    return strnlen(buf, len);
}

static const struct file_operations VencProcOpsFwDbg = {
    .owner   = THIS_MODULE,
    .open    = VencProcOpenFwDbg,
    .read    = seq_read,
    .write   = VencProcWriteFwDbg,
    .llseek  = seq_lseek,
    .release = single_release,
};

static int VencProcShowDevInfo(struct seq_file *m, void *v)
{
    int n_fps_num, n_fps_den, d_fps;
    RcMode i_method;
    int i_period, i_leadqp, i_p_qp, i_btrate;
    int i_iupperq, i_ilowerq, i_pupperq, i_plowerq, i_dqp;
    int i_bps_ratio, i_min_still_percent, i_motion_sensitivity, i_motion_response_level;
    int i_md_down_speed_ratio, i_still_bitrate_compensate, i_md_percentage, i_gradient_level;
    EncResolution *p_VencMaxSupportRes;
    codec3_info_t *pcodec3_device;
    struct CamOsListHead_t *ptPos, *ptQ;
    VencDevList_t *ptTmp;
    int nDevCnt = 0, nCtxCnt, nDevId = 0;
    MhalVencCtx *pCtx;
    MhalVdecCtx *pVdecCtx;

    CamOsMutexLock(&gtVencProcMutex);

    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtVencDevList.tList)
    {
        ptTmp = CAM_OS_LIST_ENTRY(ptPos, VencDevList_t, tList);
        nDevCnt++;
        if (ptTmp->mdev)
        {
            if (ptTmp->mdev == MHAL_VENC_Get_GDev())
            {
                pcodec3_device = codec3_get_device_info(0);
                p_VencMaxSupportRes = &pcodec3_device->VencMaxSupportRes;

                seq_printf(m, "VENC DevNum:%d mem_cnt:%d reset:%d  fw_reset:%d\n", nDevCnt, ven_mem_allc_release_cnt,
                           ptTmp->mdev->dev_stat.u32ResetNum[0], ptTmp->mdev->dev_stat.u32ResetNum[1]);
                seq_printf(m, "  Codec DevId CtxId   W    H  MAX_W MAX_H RING      FrmCnt  RC   FPS   GOP  RC-Params\n");
                seq_printf(m, "  -----------------------------------------------------------------------------------------\n");

                for (nCtxCnt = 0; nCtxCnt < VENC_PROC_MAX_CTX; nCtxCnt++)
                {
                    pCtx = ptTmp->mdev->p_mctx[nCtxCnt];
                    if (!pCtx)
                        continue;

                    i_period = pCtx->pWaveParam->intraPeriod;
                    n_fps_num = pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
                    n_fps_den = pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1;
                    i_method = pCtx->pOpenInfo->rcMode;
                    i_iupperq = pCtx->pWaveParam->maxQpI;
                    i_ilowerq = pCtx->pWaveParam->minQpI;
                    i_pupperq = pCtx->pWaveParam->maxQpP;
                    i_plowerq = pCtx->pWaveParam->minQpP;
                    i_dqp = pCtx->pOpenInfo->s8IQpDelta;
                    i_gradient_level = pCtx->pOpenInfo->u8GradientLevel;

                    switch (i_method)
                    {
                        case RC_MODE_INVALID:
                            i_leadqp = pCtx->pWaveParam->intraQP;
                            i_p_qp = pCtx->pWaveParam->pframeQP;
                            d_fps = n_fps_num * 100 / n_fps_den;
                            seq_printf(m, "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  CQP  %2d.%02d  %4d  IQP:%d  PQP:%d\n",
                                       pCtx->pOpenInfo->bitstreamFormat ? "H265" : "H264", nDevId, pCtx->u8CtxId,
                                       pCtx->pOpenInfo->picWidth, pCtx->pOpenInfo->picHeight,
                                       p_VencMaxSupportRes->Width, p_VencMaxSupportRes->Height,
                                       pCtx->pOpenInfo->subFrameSyncEnable, pCtx->pOpenInfo->subFrameSyncMode,
                                       pCtx->u32EncCnt, d_fps / 100, d_fps % 100, i_period, i_leadqp, i_p_qp);
                            break;
                        case RC_MODE_CBR:
                            i_btrate = pCtx->pOpenInfo->bitRate;
                            d_fps = n_fps_num * 100 / n_fps_den;
                            seq_printf(m,
                                       "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  CBR  %2d.%02d  %4d  BitR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta:%d gradient_level:%d\n",
                                       pCtx->pOpenInfo->bitstreamFormat ? "H265" : "H264", nDevId, pCtx->u8CtxId,
                                       pCtx->pOpenInfo->picWidth, pCtx->pOpenInfo->picHeight,
                                       p_VencMaxSupportRes->Width, p_VencMaxSupportRes->Height,
                                       pCtx->pOpenInfo->subFrameSyncEnable, pCtx->pOpenInfo->subFrameSyncMode,
                                       pCtx->u32EncCnt, d_fps / 100, d_fps % 100, i_period, i_btrate / 1000000,
                                       (i_btrate / 1000) % 1000, i_iupperq, i_ilowerq, i_pupperq, i_plowerq, i_dqp,
                                       i_gradient_level);
                            break;
                        case RC_MODE_VBR:
                            i_btrate = pCtx->pOpenInfo->bitRate;
                            i_bps_ratio = pCtx->pOpenInfo->bitrateChangePosition;
                            d_fps = n_fps_num * 100 / n_fps_den;
                            seq_printf(m,
                                       "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  VBR  %2d.%02d  %4d  MaxR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta:%d ChangePos: %d gradient_level:%d\n",
                                       pCtx->pOpenInfo->bitstreamFormat ? "H265" : "H264", nDevId, pCtx->u8CtxId,
                                       pCtx->pOpenInfo->picWidth, pCtx->pOpenInfo->picHeight,
                                       p_VencMaxSupportRes->Width, p_VencMaxSupportRes->Height,
                                       pCtx->pOpenInfo->subFrameSyncEnable, pCtx->pOpenInfo->subFrameSyncMode,
                                       pCtx->u32EncCnt, d_fps / 100, d_fps % 100, i_period, i_btrate / 1000000,
                                       (i_btrate / 1000) % 1000, i_iupperq, i_ilowerq, i_pupperq, i_plowerq, i_dqp,
                                       i_bps_ratio, i_gradient_level);
                            break;
                        case RC_MODE_AVBR:
                            i_btrate = pCtx->pOpenInfo->bitRate;
                            i_bps_ratio = pCtx->pOpenInfo->bitrateChangePosition;
                            i_min_still_percent = pCtx->pOpenInfo->u32MinStillPercent;
                            i_motion_sensitivity = pCtx->pOpenInfo->u32MotionSensitivity;
                            i_motion_response_level = pCtx->pOpenInfo->u8MotionResponseLevel;
                            i_md_down_speed_ratio = pCtx->pOpenInfo->u8MdDownSpeedRatio;
                            i_still_bitrate_compensate = pCtx->pOpenInfo->u8StillBitrateCompensate;
                            i_md_percentage = pCtx->encParam.md_percentage;
                            d_fps = n_fps_num * 100 / n_fps_den;
                            seq_printf(m,
                                       "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d AVBR  %2d.%02d  %4d  MaxR:%3d.%03dM I_QP:%d/%d  P_QP:%d/%d qpdelta: %d ChangePos:%d MinStillPercent:%d MotionSensitivity:%d MotionResponseLevel:%d MdDownSpeedRatio:%d StillBitrateCompensate:%d md_percentage:%d  i_gradient_level:%d\n",
                                       pCtx->pOpenInfo->bitstreamFormat ? "H265" : "H264", nDevId, pCtx->u8CtxId,
                                       pCtx->pOpenInfo->picWidth, pCtx->pOpenInfo->picHeight,
                                       p_VencMaxSupportRes->Width, p_VencMaxSupportRes->Height,
                                       pCtx->pOpenInfo->subFrameSyncEnable, pCtx->pOpenInfo->subFrameSyncMode,
                                       pCtx->u32EncCnt, d_fps / 100, d_fps % 100, i_period, i_btrate / 1000000,
                                       (i_btrate / 1000) % 1000, i_iupperq, i_ilowerq, i_pupperq, i_plowerq, i_dqp,
                                       i_bps_ratio, i_min_still_percent, i_motion_sensitivity, i_motion_response_level,
                                       i_md_down_speed_ratio, i_still_bitrate_compensate, i_md_percentage,
                                       i_gradient_level);
                            break;
                        case RC_MODE_UBR:
                            i_btrate = pCtx->pOpenInfo->bitRate;
                            d_fps = n_fps_num * 100 / n_fps_den;
                            seq_printf(m, "  %s    %2d   %2d  %4d  %4d  %4d  %4d %2d|%1d %10d  UBR  %2d.%02d  %4d  BitR:%3d.%03dM\n",
                                       pCtx->pOpenInfo->bitstreamFormat ? "H265" : "H264", nDevId, pCtx->u8CtxId,
                                       pCtx->pOpenInfo->picWidth, pCtx->pOpenInfo->picHeight,
                                       p_VencMaxSupportRes->Width, p_VencMaxSupportRes->Height,
                                       pCtx->pOpenInfo->subFrameSyncEnable, pCtx->pOpenInfo->subFrameSyncMode,
                                       pCtx->u32EncCnt, d_fps / 100, d_fps % 100, i_period, i_btrate / 1000000,
                                       (i_btrate / 1000) % 1000);
                            break;
                        default:
                            break;
                    }
                }
            }
            else if (ptTmp->mdev == MHAL_VDEC_Get_GDev())
            {
                seq_printf(m, "VDEC DevNum:%d mem_cnt:%d mi_reset:%d  fw_reset:%d\n", nDevCnt, ven_mem_allc_release_cnt,
                           ptTmp->mdev->dev_stat.u32ResetNum[0], ptTmp->mdev->dev_stat.u32ResetNum[1]);
                seq_printf(m,
                           "  Codec DevId CtxId   W    H  BS-Mode  Inplace|MaxV  Tile-Mode  Support-B  Scale-W  Scale-H  Crop-X  Crop-Y  Crop-W  Crop-H  Skip-Mode Cnt(Dec|Err|Warn)\n");
                seq_printf(m,
                           "  ------------------------------------------------------------------------------------------------------------------------------------------------------\n");
                for (nCtxCnt = 0; nCtxCnt < VENC_PROC_MAX_CTX; nCtxCnt++)
                {
                    pVdecCtx = ptTmp->mdev->p_mctx[nCtxCnt];
                    if (pVdecCtx)
                    {
                        seq_printf(m,
                                   "  %s    %2d   %2d  %4d  %4d    %d           %d|%d         %d          %d       %4d      %4d   %4d    %4d    %4d    %4d       %d     (%d %d %d)\n",
                                   pVdecCtx->pDecOpenInfo->bitstreamFormat ? "H265" : "H264", nDevId,
                                   pVdecCtx->u8CtxId, pVdecCtx->initialInfo.picWidth, pVdecCtx->initialInfo.picHeight,
                                   pVdecCtx->pDecOpenInfo->bitstreamMode, pVdecCtx->pDecOpenInfo->inPlaceBufferMode,
                                   pVdecCtx->pDecOpenInfo->maxVerticalMV, pVdecCtx->decParam.tile_mode,
                                   pVdecCtx->pDecOpenInfo->customDisableFlag, pVdecCtx->decParam.scaleWidth,
                                   pVdecCtx->decParam.scaleHeight, pVdecCtx->decParam.crop_x_st,
                                   pVdecCtx->decParam.crop_y_st,
                                   pVdecCtx->decParam.crop_x_end + 1 - pVdecCtx->decParam.crop_x_st,
                                   pVdecCtx->decParam.crop_y_end + 1 - pVdecCtx->decParam.crop_y_st,
                                   pVdecCtx->decParam.skipframeMode, pVdecCtx->u32DecCnt, pVdecCtx->u32DecErrCnt,
                                   pVdecCtx->u32DecWarnCnt);
                    }
                }
            }
            nDevId++;
        }

        if (nDevCnt == _gVencDevCnt)
        {
            seq_printf(m, "fw critical_msg:%s\n", ptTmp->mdev->pshm_dev_info->critical_msg);
            seq_printf(m, "fw info        :  vpu_clk [%u]\n", ptTmp->mdev->pshm_dev_info->vpu_clk);
            seq_printf(m, "fw info        :  dump_log_cnt [%u]\n", ptTmp->mdev->pshm_dev_info->u32DumpLogCnt);
        }
    }

    CamOsMutexUnlock(&gtVencProcMutex);

    return 0;
}

static int VencProcOpenDevInfo(struct inode *inode, struct file *file)
{
    return single_open(file, VencProcShowDevInfo, NULL);
}

static const struct file_operations VencProcOpsDevInfo = {
    .owner   = THIS_MODULE,
    .open    = VencProcOpenDevInfo,
    .read    = seq_read,
    .llseek  = seq_lseek,
    .release = single_release,
};

static int VencProcShowCtxInfo(struct seq_file *m, void *v)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    VencDevList_t *ptTmp;
    int nDevCnt = 0, nCtxCnt = 0;
    unsigned char bShowAll = 0;
    MhalVencCtx *pCtx;
    MhalVdecCtx *pVdecCtx;

    CamOsMutexLock(&gtVencProcMutex);

    if (nShowCtxInfoDevId < 0 || nShowCtxInfoCtxId < 0)
    {
        seq_printf(m,
                   "Please Specify DevId and CtxId by Following Command:\necho [DevId] [CtxId] > /proc/mhe/ctx_info DevId and CtxId Pls cat /proc/mhe/dev_info\n");
        seq_printf(m, "\nShow All Ctx Info\n");
        bShowAll = 1;
    }

    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtVencDevList.tList)
    {
        ptTmp = CAM_OS_LIST_ENTRY(ptPos, VencDevList_t, tList);
        if (ptTmp && ptTmp->mdev && (bShowAll || nShowCtxInfoDevId == nDevCnt))
        {
            if (ptTmp->mdev == MHAL_VENC_Get_GDev())
            {
                for (nCtxCnt = 0; nCtxCnt < VENC_PROC_MAX_CTX; nCtxCnt++)
                {
                    pCtx = ptTmp->mdev->p_mctx[nCtxCnt];
                    if (pCtx && (bShowAll || nShowCtxInfoCtxId == nCtxCnt))
                    {
                        int n_fps_num, n_fps_den, d_fps;
                        int i_period, i_enc_qp, i_ilowerq, i_iupperq, i_plowerq, i_pupperq;

                        i_period = pCtx->pWaveParam->intraPeriod;
                        i_enc_qp = pCtx->u8Qp;
                        n_fps_num = pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
                        n_fps_den = pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1;
                        i_ilowerq = pCtx->pWaveParam->minQpI;
                        i_iupperq = pCtx->pWaveParam->maxQpI;
                        i_plowerq = pCtx->pWaveParam->minQpP;
                        i_pupperq = pCtx->pWaveParam->maxQpP;

                        seq_printf(m, "Venc Dev%d-Ctx%d Info\n", nDevCnt, nCtxCnt);
                        seq_printf(m,
                                   "    Resolution   FPS    Gop Type State:Dev/Ctx Miu(W/T)    Size(Byte)   Cnt  Last_GOP_Size(byte)\n");
                        d_fps = n_fps_num * 100 / n_fps_den;
                        seq_printf(m, " Inf:%4dx%4d  %2d.%02d %5d    %s       %2d/%2d      %2d/%2d      %d        %d   %lld\n",
                                   pCtx->pOpenInfo->picWidth, pCtx->pOpenInfo->picHeight, d_fps / 100, d_fps % 100,
                                   i_period, pCtx->eRefType == 0 ? "I" : "P", pCtx->state, pCtx->eStatus,
                                   pCtx->bMiuProtectBufFlag, pCtx->bMiuProtectTaskBufFlag, pCtx->u32EncSize,
                                   pCtx->u32EncCnt, pCtx->rc_stat[4].gop_byte);
                        seq_printf(m, "    QP          :  %d  i_qp[%d:%d]  p_qp[%d:%d]\n", i_enc_qp, i_ilowerq, i_iupperq,
                                   i_plowerq, i_pupperq);
                        seq_printf(m,
                                   "    EncCnt      :  Fire[%d]  Done[%d]  ISR[%d]  DoneISR[%d] HwErrISR[%d]  FireIn[%d]\n                   Firemid[%d] Fireout[%d] DoneIn[%d] Donemid[%d] Doneout[%d] Cancel[%d]\n",
                                   pCtx->u_firecnt, pCtx->u_donecnt, pCtx->u_isrcnt, pCtx->u_done_isrCnt,
                                   pCtx->u_hwerr_isrCnt, pCtx->u_fireincnt, pCtx->u_firemidcnt, pCtx->u_fireoutcnt,
                                   pCtx->u_doneincnt, pCtx->u_donemidcnt, pCtx->u_doneoutcnt, pCtx->u_cancelcnt);
                        seq_printf(m, "    Real kbps   :  %d  %d  %d  %d kbps (1/3/5/10 Sec)\n", pCtx->rc_stat[0].kbps,
                                   pCtx->rc_stat[1].kbps, pCtx->rc_stat[2].kbps, pCtx->rc_stat[3].kbps);
                        seq_printf(m, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  (1/3/5/10 Sec)\n",
                                   pCtx->rc_stat[0].fps_x100 / 100, pCtx->rc_stat[0].fps_x100 % 100,
                                   pCtx->rc_stat[1].fps_x100 / 100, pCtx->rc_stat[1].fps_x100 % 100,
                                   pCtx->rc_stat[2].fps_x100 / 100, pCtx->rc_stat[2].fps_x100 % 100,
                                   pCtx->rc_stat[3].fps_x100 / 100, pCtx->rc_stat[3].fps_x100 % 100);
                        seq_printf(m, "    drop FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d (1/3/5/10 Sec)\n",
                                   pCtx->rc_stat[0].drop_fps / 100, pCtx->rc_stat[0].drop_fps % 100,
                                   pCtx->rc_stat[1].drop_fps / 100, pCtx->rc_stat[1].drop_fps % 100,
                                   pCtx->rc_stat[2].drop_fps / 100, pCtx->rc_stat[2].drop_fps % 100,
                                   pCtx->rc_stat[3].drop_fps / 100, pCtx->rc_stat[3].drop_fps % 100);
                        seq_printf(m,
                                   "    Enc Time(ms):  Total   Fire     Isr Isr->Done    Done  Done->Start  I-frame   P-frame\n");
                        seq_printf(m,
                                   "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(1 Sec)\n",
                                   pCtx->rc_stat[0].av_time_ms / 100, pCtx->rc_stat[0].av_time_ms % 100,
                                   pCtx->rc_stat[0].av_fire_time_ms / 100, pCtx->rc_stat[0].av_fire_time_ms % 100,
                                   pCtx->rc_stat[0].av_isr_time_ms / 100, pCtx->rc_stat[0].av_isr_time_ms % 100,
                                   pCtx->rc_stat[0].av_isr_done_time_ms / 100, pCtx->rc_stat[0].av_isr_done_time_ms % 100,
                                   pCtx->rc_stat[0].av_done_time_ms / 100, pCtx->rc_stat[0].av_done_time_ms % 100,
                                   pCtx->rc_stat[0].av_done_start_time_ms / 100,
                                   pCtx->rc_stat[0].av_done_start_time_ms % 100,
                                   pCtx->rc_stat[0].av_i_isr_time_ms / 100, pCtx->rc_stat[0].av_i_isr_time_ms % 100,
                                   pCtx->rc_stat[0].av_p_isr_time_ms / 100, pCtx->rc_stat[0].av_p_isr_time_ms % 100);
                        seq_printf(m,
                                   "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(3 Sec)\n",
                                   pCtx->rc_stat[1].av_time_ms / 100, pCtx->rc_stat[1].av_time_ms % 100,
                                   pCtx->rc_stat[1].av_fire_time_ms / 100, pCtx->rc_stat[1].av_fire_time_ms % 100,
                                   pCtx->rc_stat[1].av_isr_time_ms / 100, pCtx->rc_stat[1].av_isr_time_ms % 100,
                                   pCtx->rc_stat[1].av_isr_done_time_ms / 100, pCtx->rc_stat[1].av_isr_done_time_ms % 100,
                                   pCtx->rc_stat[1].av_done_time_ms / 100, pCtx->rc_stat[1].av_done_time_ms % 100,
                                   pCtx->rc_stat[1].av_done_start_time_ms / 100,
                                   pCtx->rc_stat[1].av_done_start_time_ms % 100,
                                   pCtx->rc_stat[1].av_i_isr_time_ms / 100, pCtx->rc_stat[1].av_i_isr_time_ms % 100,
                                   pCtx->rc_stat[1].av_p_isr_time_ms / 100, pCtx->rc_stat[1].av_p_isr_time_ms % 100);
                        seq_printf(m,
                                   "    FW Enc Time(ms):    Seek      Encoding      Packaging       Total      EncStartToPackStart\n");
                        seq_printf(m,
                                   "    LAST_1_SEC_AVG :%4u.%03u %3u.%03u|%u.%03u %3u.%03u|%u.%03u %4u.%03u|%u.%03u %18u.%03u\n",
                                   pCtx->FWPfStat[5].uSeekTime / 1000, pCtx->FWPfStat[5].uSeekTime % 1000,
                                   pCtx->FWPfStat[5].uEncodingHwTime / 1000, pCtx->FWPfStat[5].uEncodingHwTime % 1000,
                                   pCtx->FWPfStat[5].uEncodingTime / 1000, pCtx->FWPfStat[5].uEncodingTime % 1000,
                                   pCtx->FWPfStat[5].uPackagingHwTime / 1000, pCtx->FWPfStat[5].uPackagingHwTime % 1000,
                                   pCtx->FWPfStat[5].uPackagingTime / 1000, pCtx->FWPfStat[5].uPackagingTime % 1000,
                                   pCtx->FWPfStat[5].uEncPacketTotalTime / 1000,
                                   pCtx->FWPfStat[5].uEncPacketTotalTime % 1000, pCtx->FWPfStat[5].uTotalTime / 1000,
                                   pCtx->FWPfStat[5].uTotalTime % 1000,
                                   pCtx->FWPfStat[5].uTimeEncStartToPackStart / 1000,
                                   pCtx->FWPfStat[5].uTimeEncStartToPackStart % 1000);
                        seq_printf(m,
                                   "    LAST_3_SEC_AVG :%4u.%03u %3u.%03u|%u.%03u %3u.%03u|%u.%03u %4u.%03u|%u.%03u %18u.%03u\n",
                                   pCtx->FWPfStat[7].uSeekTime / 1000, pCtx->FWPfStat[7].uSeekTime % 1000,
                                   pCtx->FWPfStat[7].uEncodingHwTime / 1000, pCtx->FWPfStat[7].uEncodingHwTime % 1000,
                                   pCtx->FWPfStat[7].uEncodingTime / 1000, pCtx->FWPfStat[7].uEncodingTime % 1000,
                                   pCtx->FWPfStat[7].uPackagingHwTime / 1000, pCtx->FWPfStat[7].uPackagingHwTime % 1000,
                                   pCtx->FWPfStat[7].uPackagingTime / 1000, pCtx->FWPfStat[7].uPackagingTime % 1000,
                                   pCtx->FWPfStat[7].uEncPacketTotalTime / 1000,
                                   pCtx->FWPfStat[7].uEncPacketTotalTime % 1000, pCtx->FWPfStat[7].uTotalTime / 1000,
                                   pCtx->FWPfStat[7].uTotalTime % 1000,
                                   pCtx->FWPfStat[7].uTimeEncStartToPackStart / 1000,
                                   pCtx->FWPfStat[7].uTimeEncStartToPackStart % 1000);
                        seq_printf(m,
                                   "    LAST_I_FRAME   :%4u.%03u %3u.%03u|%u.%03u %3u.%03u|%u.%03u %4u.%03u|%u.%03u %18u.%03u\n",
                                   pCtx->FWPfStat[0].uSeekTime / 1000, pCtx->FWPfStat[0].uSeekTime % 1000,
                                   pCtx->FWPfStat[0].uEncodingHwTime / 1000, pCtx->FWPfStat[0].uEncodingHwTime % 1000,
                                   pCtx->FWPfStat[0].uEncodingTime / 1000, pCtx->FWPfStat[0].uEncodingTime % 1000,
                                   pCtx->FWPfStat[0].uPackagingHwTime / 1000, pCtx->FWPfStat[0].uPackagingHwTime % 1000,
                                   pCtx->FWPfStat[0].uPackagingTime / 1000, pCtx->FWPfStat[0].uPackagingTime % 1000,
                                   pCtx->FWPfStat[0].uEncPacketTotalTime / 1000,
                                   pCtx->FWPfStat[0].uEncPacketTotalTime % 1000, pCtx->FWPfStat[0].uTotalTime / 1000,
                                   pCtx->FWPfStat[0].uTotalTime % 1000,
                                   pCtx->FWPfStat[0].uTimeEncStartToPackStart / 1000,
                                   pCtx->FWPfStat[0].uTimeEncStartToPackStart % 1000);
                        seq_printf(m,
                                   "    LAST_P_FRAME   :%4u.%03u %3u.%03u|%u.%03u %3u.%03u|%u.%03u %4u.%03u|%u.%03u %18u.%03u\n",
                                   pCtx->FWPfStat[1].uSeekTime / 1000, pCtx->FWPfStat[1].uSeekTime % 1000,
                                   pCtx->FWPfStat[1].uEncodingHwTime / 1000, pCtx->FWPfStat[1].uEncodingHwTime % 1000,
                                   pCtx->FWPfStat[1].uEncodingTime / 1000, pCtx->FWPfStat[1].uEncodingTime % 1000,
                                   pCtx->FWPfStat[1].uPackagingHwTime / 1000, pCtx->FWPfStat[1].uPackagingHwTime % 1000,
                                   pCtx->FWPfStat[1].uPackagingTime / 1000, pCtx->FWPfStat[1].uPackagingTime % 1000,
                                   pCtx->FWPfStat[1].uEncPacketTotalTime / 1000,
                                   pCtx->FWPfStat[1].uEncPacketTotalTime % 1000, pCtx->FWPfStat[1].uTotalTime / 1000,
                                   pCtx->FWPfStat[1].uTotalTime % 1000,
                                   pCtx->FWPfStat[1].uTimeEncStartToPackStart / 1000,
                                   pCtx->FWPfStat[1].uTimeEncStartToPackStart % 1000);
                        seq_printf(m, "    MAX_ENCODING   :%4u.%03u  %8u.%03u  %8u.%03u  %8u.%03u %18u.%03u\n",
                                   pCtx->FWPfStat[2].uSeekTime / 1000, pCtx->FWPfStat[2].uSeekTime % 1000,
                                   pCtx->FWPfStat[2].uEncodingTime / 1000, pCtx->FWPfStat[2].uEncodingTime % 1000,
                                   pCtx->FWPfStat[2].uPackagingTime / 1000, pCtx->FWPfStat[2].uPackagingTime % 1000,
                                   pCtx->FWPfStat[2].uTotalTime / 1000, pCtx->FWPfStat[2].uTotalTime % 1000,
                                   pCtx->FWPfStat[2].uTimeEncStartToPackStart / 1000,
                                   pCtx->FWPfStat[2].uTimeEncStartToPackStart % 1000);
                        seq_printf(m, "    MAX_PACKAGING  :%4u.%03u  %8u.%03u  %8u.%03u  %8u.%03u %18u.%03u\n",
                                   pCtx->FWPfStat[3].uSeekTime / 1000, pCtx->FWPfStat[3].uSeekTime % 1000,
                                   pCtx->FWPfStat[3].uEncodingTime / 1000, pCtx->FWPfStat[3].uEncodingTime % 1000,
                                   pCtx->FWPfStat[3].uPackagingTime / 1000, pCtx->FWPfStat[3].uPackagingTime % 1000,
                                   pCtx->FWPfStat[3].uTotalTime / 1000, pCtx->FWPfStat[3].uTotalTime % 1000,
                                   pCtx->FWPfStat[3].uTimeEncStartToPackStart / 1000,
                                   pCtx->FWPfStat[3].uTimeEncStartToPackStart % 1000);
                        seq_printf(m, "    MAX_TOTAL      :%4u.%03u  %8u.%03u  %8u.%03u  %8u.%03u %18u.%03u\n",
                                   pCtx->FWPfStat[4].uSeekTime / 1000, pCtx->FWPfStat[4].uSeekTime % 1000,
                                   pCtx->FWPfStat[4].uEncodingTime / 1000, pCtx->FWPfStat[4].uEncodingTime % 1000,
                                   pCtx->FWPfStat[4].uPackagingTime / 1000, pCtx->FWPfStat[4].uPackagingTime % 1000,
                                   pCtx->FWPfStat[4].uTotalTime / 1000, pCtx->FWPfStat[4].uTotalTime % 1000,
                                   pCtx->FWPfStat[4].uTimeEncStartToPackStart / 1000,
                                   pCtx->FWPfStat[4].uTimeEncStartToPackStart % 1000);
                        seq_printf(m,
                                   "    customermap    :  roi 0x%x, bgFps %d/%d, qpMap %d, modeMap %d, preSumQp %d, mapAddr used frames %d\n",
                                   pCtx->hostEncConfig.roi_enable, pCtx->hostEncConfig.bgFps.i_src_frame_rate,
                                   pCtx->hostEncConfig.bgFps.i_dst_frame_rate, pCtx->hostEncConfig.qpmap_enable,
                                   pCtx->hostEncConfig.force_mode_enable, pCtx->hostEncConfig.preCusQpmapSumQp,
                                   pCtx->hostEncConfig.cusMapAddrStayeFraNum);
                        if (pCtx->hostEncConfig.roi_enable)
                        {
                            int roiIdx;
                            RoiIdx *roiidx;

                            for (roiIdx = 0; roiIdx < 16; roiIdx++)
                            {
                                roiidx = &pCtx->hostEncConfig.roiIndex[roiIdx];
                                if ((pCtx->hostEncConfig.roi_enable >> roiIdx) & 0x1)
                                {
                                    seq_printf(m, "    roi%2d          :  x %d, y %d, w %d, h %d, qp %d\n", roiIdx,
                                               roiidx->posx, roiidx->posy, roiidx->recw, roiidx->rech,
                                               roiidx->roiqp - 32);
                                }
                            }
                        }
                        if (pCtx->state > ENCODER_STATE_REGISTER_FB)
                        {
                            shm_inst_t *pshm_inst_info = pCtx->pshm_inst_info;

                            seq_printf(m,
                                       "    fw info:    :  id[%d]  num_processed_mb[%d]  runStage[%d]  doneStage[%d]  state[%d]  status[%d]  \n    cmd[0x%x]  num[%d]  reason[0x%x]  sfs(drop:%d off:%d)  Report(Retry:%d Err:%d) StageFix[%d] Timeout[%d])\n",
                                       pshm_inst_info->id, pshm_inst_info->num_processed_mb, pshm_inst_info->runStage,
                                       pshm_inst_info->doneStage, pshm_inst_info->state, pshm_inst_info->status,
                                       pshm_inst_info->cmd, pshm_inst_info->frame_num, pshm_inst_info->reason,
                                       pshm_inst_info->num_subframe_dropped, pshm_inst_info->num_subframe_force_off,
                                       pshm_inst_info->u16RepeortRetryCnt, pshm_inst_info->u16RepeortErrorCnt,
                                       pshm_inst_info->u16CmdNextStageFixCnt, pshm_inst_info->u16CmdTimeoutCnt);
                        }
                        if (!bShowAll)
                            break;
                    }
                }
            }
            else if (ptTmp->mdev == MHAL_VDEC_Get_GDev())
            {
                for (nCtxCnt = 0; nCtxCnt < VENC_PROC_MAX_CTX; nCtxCnt++)
                {
                    pVdecCtx = ptTmp->mdev->p_mctx[nCtxCnt];
                    if (pVdecCtx && (bShowAll || nShowCtxInfoCtxId == nCtxCnt))
                    {
                        seq_printf(m, "Vdec Dev%d-Ctx%d Info\n", nDevCnt, nCtxCnt);
                        seq_printf(m, "    Resolution   Type State:Dev/Ctx  Miu  Count:(Dec ERR WARN)   \n");
                        seq_printf(m, " Inf:%4dx%4d       %s    %2d/%2d       %2d     %d      %d     %d\n",
                                   pVdecCtx->initialInfo.picWidth, pVdecCtx->initialInfo.picHeight,
                                   pVdecCtx->ePicType ? "P" : "I", pVdecCtx->state, pVdecCtx->eStatus,
                                   pVdecCtx->bMiuProtectBufFlag, pVdecCtx->u32DecCnt, pVdecCtx->u32DecErrCnt,
                                   pVdecCtx->u32DecWarnCnt);
                        seq_printf(m,
                                   "    DecCnt      :  Fire[%d]  Done[%d]  ISR[%d]  DoneISR[%d] SeqInitISR[%d] HwErrISR[%d]\n                   Fire[%d/%d/%d]  Done[%d/%d/%d]  SeqInit[%d/%d]  SeqInitDone[%d/%d]\n",
                                   pVdecCtx->u_firecnt, pVdecCtx->u_donecnt, pVdecCtx->u_isrcnt,
                                   pVdecCtx->u_done_isrCnt, pVdecCtx->u_seqinit_isrCnt, pVdecCtx->u_hwerr_isrCnt,
                                   pVdecCtx->u_fireincnt, pVdecCtx->u_firemidcnt, pVdecCtx->u_fireoutcnt,
                                   pVdecCtx->u_doneincnt, pVdecCtx->u_donemidcnt, pVdecCtx->u_doneoutcnt,
                                   pVdecCtx->u_seqinitincnt, pVdecCtx->u_seqinitoutcnt, pVdecCtx->u_seqinitdoneincnt,
                                   pVdecCtx->u_seqinitdoneoutcnt);
                        seq_printf(m, "    Real FPS    :  %2d.%02d  %2d.%02d  %2d.%02d  %2d.%02d  (1/3/5/10 Sec)\n",
                                   pVdecCtx->stDecStatics[0].fps_x100 / 100, pVdecCtx->stDecStatics[0].fps_x100 % 100,
                                   pVdecCtx->stDecStatics[1].fps_x100 / 100, pVdecCtx->stDecStatics[1].fps_x100 % 100,
                                   pVdecCtx->stDecStatics[2].fps_x100 / 100, pVdecCtx->stDecStatics[2].fps_x100 % 100,
                                   pVdecCtx->stDecStatics[3].fps_x100 / 100, pVdecCtx->stDecStatics[3].fps_x100 % 100);
                        seq_printf(m,
                                   "    Dec Time(ms):  Total   Fire     Isr Isr->Done    Done  Done->Start  I-frame   P-frame\n");
                        seq_printf(m,
                                   "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(1 Sec)\n",
                                   pVdecCtx->stDecStatics[0].av_time_ms / 100, pVdecCtx->stDecStatics[0].av_time_ms % 100,
                                   pVdecCtx->stDecStatics[0].av_fire_time_ms / 100,
                                   pVdecCtx->stDecStatics[0].av_fire_time_ms % 100,
                                   pVdecCtx->stDecStatics[0].av_isr_time_ms / 100,
                                   pVdecCtx->stDecStatics[0].av_isr_time_ms % 100,
                                   pVdecCtx->stDecStatics[0].av_isr_done_time_ms / 100,
                                   pVdecCtx->stDecStatics[0].av_isr_done_time_ms % 100,
                                   pVdecCtx->stDecStatics[0].av_done_time_ms / 100,
                                   pVdecCtx->stDecStatics[0].av_done_time_ms % 100,
                                   pVdecCtx->stDecStatics[0].av_done_start_time_ms / 100,
                                   pVdecCtx->stDecStatics[0].av_done_start_time_ms % 100,
                                   pVdecCtx->stDecStatics[0].av_i_isr_time_ms / 100,
                                   pVdecCtx->stDecStatics[0].av_i_isr_time_ms % 100,
                                   pVdecCtx->stDecStatics[0].av_p_isr_time_ms / 100,
                                   pVdecCtx->stDecStatics[0].av_p_isr_time_ms % 100);
                        seq_printf(m,
                                   "                  %3d.%02d  %2d.%02d  %3d.%02d     %2d.%02d   %2d.%02d        %2d.%02d   %3d.%02d    %3d.%02d(3 Sec)\n",
                                   pVdecCtx->stDecStatics[1].av_time_ms / 100, pVdecCtx->stDecStatics[1].av_time_ms % 100,
                                   pVdecCtx->stDecStatics[1].av_fire_time_ms / 100,
                                   pVdecCtx->stDecStatics[1].av_fire_time_ms % 100,
                                   pVdecCtx->stDecStatics[1].av_isr_time_ms / 100,
                                   pVdecCtx->stDecStatics[1].av_isr_time_ms % 100,
                                   pVdecCtx->stDecStatics[1].av_isr_done_time_ms / 100,
                                   pVdecCtx->stDecStatics[1].av_isr_done_time_ms % 100,
                                   pVdecCtx->stDecStatics[1].av_done_time_ms / 100,
                                   pVdecCtx->stDecStatics[1].av_done_time_ms % 100,
                                   pVdecCtx->stDecStatics[1].av_done_start_time_ms / 100,
                                   pVdecCtx->stDecStatics[1].av_done_start_time_ms % 100,
                                   pVdecCtx->stDecStatics[1].av_i_isr_time_ms / 100,
                                   pVdecCtx->stDecStatics[1].av_i_isr_time_ms % 100,
                                   pVdecCtx->stDecStatics[1].av_p_isr_time_ms / 100,
                                   pVdecCtx->stDecStatics[1].av_p_isr_time_ms % 100);
                        seq_printf(m,
                                   "    FW Dec Time(ms):    Seek     Parsing     Decoding    Total   ParseStartToDecStart\n");
                        seq_printf(m, "    LAST_1_SEC_AVG :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n",
                                   pVdecCtx->stFWDecPfStat[5].uSeekTime / 1000, pVdecCtx->stFWDecPfStat[5].uSeekTime % 1000,
                                   pVdecCtx->stFWDecPfStat[5].uParsingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[5].uParsingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[5].uDecodingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[5].uDecodingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[5].uTotalTime / 1000,
                                   pVdecCtx->stFWDecPfStat[5].uTotalTime % 1000,
                                   pVdecCtx->stFWDecPfStat[5].uTimeParseStartToDecStart / 1000,
                                   pVdecCtx->stFWDecPfStat[5].uTimeParseStartToDecStart % 1000);
                        seq_printf(m, "    LAST_3_SEC_AVG :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n",
                                   pVdecCtx->stFWDecPfStat[7].uSeekTime / 1000, pVdecCtx->stFWDecPfStat[7].uSeekTime % 1000,
                                   pVdecCtx->stFWDecPfStat[7].uParsingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[7].uParsingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[7].uDecodingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[7].uDecodingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[7].uTotalTime / 1000,
                                   pVdecCtx->stFWDecPfStat[7].uTotalTime % 1000,
                                   pVdecCtx->stFWDecPfStat[7].uTimeParseStartToDecStart / 1000,
                                   pVdecCtx->stFWDecPfStat[7].uTimeParseStartToDecStart % 1000);
                        seq_printf(m, "    LAST_I_FRAME   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n",
                                   pVdecCtx->stFWDecPfStat[0].uSeekTime / 1000, pVdecCtx->stFWDecPfStat[0].uSeekTime % 1000,
                                   pVdecCtx->stFWDecPfStat[0].uParsingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[0].uParsingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[0].uDecodingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[0].uDecodingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[0].uTotalTime / 1000,
                                   pVdecCtx->stFWDecPfStat[0].uTotalTime % 1000,
                                   pVdecCtx->stFWDecPfStat[0].uTimeParseStartToDecStart / 1000,
                                   pVdecCtx->stFWDecPfStat[0].uTimeParseStartToDecStart % 1000);
                        seq_printf(m, "    LAST_P_FRAME   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n",
                                   pVdecCtx->stFWDecPfStat[1].uSeekTime / 1000, pVdecCtx->stFWDecPfStat[1].uSeekTime % 1000,
                                   pVdecCtx->stFWDecPfStat[1].uParsingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[1].uParsingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[1].uDecodingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[1].uDecodingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[1].uTotalTime / 1000,
                                   pVdecCtx->stFWDecPfStat[1].uTotalTime % 1000,
                                   pVdecCtx->stFWDecPfStat[1].uTimeParseStartToDecStart / 1000,
                                   pVdecCtx->stFWDecPfStat[1].uTimeParseStartToDecStart % 1000);
                        seq_printf(m, "    MAX_PARSING    :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n",
                                   pVdecCtx->stFWDecPfStat[2].uSeekTime / 1000, pVdecCtx->stFWDecPfStat[2].uSeekTime % 1000,
                                   pVdecCtx->stFWDecPfStat[2].uParsingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[2].uParsingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[2].uDecodingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[2].uDecodingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[2].uTotalTime / 1000,
                                   pVdecCtx->stFWDecPfStat[2].uTotalTime % 1000,
                                   pVdecCtx->stFWDecPfStat[2].uTimeParseStartToDecStart / 1000,
                                   pVdecCtx->stFWDecPfStat[2].uTimeParseStartToDecStart % 1000);
                        seq_printf(m, "    MAX_DECODING   :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n",
                                   pVdecCtx->stFWDecPfStat[3].uSeekTime / 1000, pVdecCtx->stFWDecPfStat[3].uSeekTime % 1000,
                                   pVdecCtx->stFWDecPfStat[3].uParsingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[3].uParsingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[3].uDecodingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[3].uDecodingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[3].uTotalTime / 1000,
                                   pVdecCtx->stFWDecPfStat[3].uTotalTime % 1000,
                                   pVdecCtx->stFWDecPfStat[3].uTimeParseStartToDecStart / 1000,
                                   pVdecCtx->stFWDecPfStat[3].uTimeParseStartToDecStart % 1000);
                        seq_printf(m, "    MAX_TOTAL      :%4u.%03u %7u.%03u %8u.%03u %4u.%03u %18u.%03u\n",
                                   pVdecCtx->stFWDecPfStat[4].uSeekTime / 1000, pVdecCtx->stFWDecPfStat[4].uSeekTime % 1000,
                                   pVdecCtx->stFWDecPfStat[4].uParsingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[4].uParsingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[4].uDecodingTime / 1000,
                                   pVdecCtx->stFWDecPfStat[4].uDecodingTime % 1000,
                                   pVdecCtx->stFWDecPfStat[4].uTotalTime / 1000,
                                   pVdecCtx->stFWDecPfStat[4].uTotalTime % 1000,
                                   pVdecCtx->stFWDecPfStat[4].uTimeParseStartToDecStart / 1000,
                                   pVdecCtx->stFWDecPfStat[4].uTimeParseStartToDecStart % 1000);
                        if (pVdecCtx->state > CODEC_STATE_READY)
                        {
                            shm_inst_t *pshm_inst_info = pVdecCtx->pshm_inst_info;

                            seq_printf(m,
                                       "    fw info:    :  id[%d]  runStage[%d]  doneStage[%d]  state[%d]  status[%d]\n    cmd[0x%x]  reason[0x%x]  Report(Retry:%d Err:%d) StageFix[%d] Timeout[%d]\n",
                                       pshm_inst_info->id, pshm_inst_info->runStage, pshm_inst_info->doneStage,
                                       pshm_inst_info->state, pshm_inst_info->status, pshm_inst_info->cmd,
                                       pshm_inst_info->reason, pshm_inst_info->u16RepeortRetryCnt,
                                       pshm_inst_info->u16RepeortErrorCnt, pshm_inst_info->u16CmdNextStageFixCnt,
                                       pshm_inst_info->u16CmdTimeoutCnt);
                        }
                        if (!bShowAll)
                            break;
                    }
                }
            }
        }

        if (nShowCtxInfoDevId == nDevCnt && nShowCtxInfoCtxId == nCtxCnt && !bShowAll)
            break;

        nDevCnt++;
    }

    if ((nShowCtxInfoDevId != nDevCnt || nShowCtxInfoCtxId != nCtxCnt) && !bShowAll)
        seq_printf(m, "Dev%d-Ctx%d is Invalid Instance\n", nShowCtxInfoDevId, nShowCtxInfoCtxId);

    CamOsMutexUnlock(&gtVencProcMutex);

    return 0;
}

static int VencProcOpenCtxInfo(struct inode *inode, struct file *file)
{
    return single_open(file, VencProcShowCtxInfo, NULL);
}

static ssize_t VencProcWriteCtxInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char   buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val[2];

    if (CamOsCopyFromUpperLayer(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li %li", &val[0], &val[1]) == 2)
    {
        CamOsMutexLock(&gtVencProcMutex);
        nShowCtxInfoDevId = val[0];
        nShowCtxInfoCtxId = val[1];
        CamOsMutexUnlock(&gtVencProcMutex);
    }

    return strnlen(buf, len);
}

static const struct file_operations VencProcOpsCtxInfo = {
    .owner   = THIS_MODULE,
    .open    = VencProcOpenCtxInfo,
    .read    = seq_read,
    .write   = VencProcWriteCtxInfo,
    .llseek  = seq_lseek,
    .release = single_release,
};

static inline int VencProcShowFwInfo(struct seq_file *m, void *v)
{
    if (geVencInfoLv & E_SHOW_VCPU_STATUS)
    {
        u32 coreIdx = 0;
        u32 i;
        u32 vcpu_reg[31] = {0};

        seq_printf(m, "\n----VCPU STATUS-----\n");
        for (i = 0; i < 25; i++)
        {
            codec3_write_register(coreIdx, W5_VPU_PDBG_CTRL, (1 << 9) | (i & 0xff));
            vcpu_reg[i] = codec3_read_register(coreIdx, W5_VPU_PDBG_RDATA_REG);

            if (i < 16)
            {
                seq_printf(m, "0x%08x ", vcpu_reg[i]);
                if ((i % 4) == 3)
                    seq_printf(m, "\n");
            }
            else
            {
                switch (i)
                {
                    case 16:
                        seq_printf(m, "CR0: 0x%08x\t", vcpu_reg[i]);
                        break;
                    case 17:
                        seq_printf(m, "CR1: 0x%08x\n", vcpu_reg[i]);
                        break;
                    case 18:
                        seq_printf(m, "ML:  0x%08x\t", vcpu_reg[i]);
                        break;
                    case 19:
                        seq_printf(m, "MH:  0x%08x\n", vcpu_reg[i]);
                        break;
                    case 21:
                        seq_printf(m, "LR:  0x%08x\n", vcpu_reg[i]);
                        break;
                    case 22:
                        seq_printf(m, "PC:  0x%08x\n", vcpu_reg[i]);
                        break;
                    case 23:
                        seq_printf(m, "SR:  0x%08x\n", vcpu_reg[i]);
                        break;
                    case 24:
                        seq_printf(m, "SSP: 0x%08x\n", vcpu_reg[i]);
                        break;
                    default:
                        break;
                }
            }
        }

        for (i = 0; i < 10; i++)
            seq_printf(m, "PC=0x%x LR=0x%x\n", codec3_read_register(coreIdx, W5_VCPU_CUR_PC),
                       codec3_read_register(coreIdx, W5_VCPU_CUR_LR));
    }

    return 0;
}

static int VencProcOpenFwInfo(struct inode *inode, struct file *file)
{
    return single_open(file, VencProcShowFwInfo, NULL);
}

static ssize_t VencProcWriteFwInfo(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    int    i;
    char   buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (CamOsCopyFromUpperLayer(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%ld", &val) == 1)
    {
        CamOsMutexLock(&gtVencProcMutex);
        if (val == 0)
        {
            geVencInfoLv = E_SHOW_ALL;
        }
        else
        {
            geVencInfoLv = 0;
            for (i = 0; val; i++)
            {
                if (val & 0x1)
                    geVencInfoLv |= E_SHOW_VCPU_STATUS;
                val >>= 1;
            }
        }
        CamOsMutexUnlock(&gtVencProcMutex);
    }

    return strnlen(buf, len);
}

static const struct file_operations VencProcOpsFwInfo = {
    .owner   = THIS_MODULE,
    .open    = VencProcOpenFwInfo,
    .read    = seq_read,
    .write   = VencProcWriteFwInfo,
    .llseek  = seq_lseek,
    .release = single_release,
};

void VencProcInit(MhalCodecDev *mdev)
{
    struct proc_dir_entry *pde;
    VencDevList_t *ptNewEntry;

    CamOsMutexLock(&gtVencProcMutex);

    if (_gVencDevCnt == 0)
    {
        _gpRootVencDir = proc_mkdir("mhe", NULL);
        if (!_gpRootVencDir)
        {
            VLOG_ERR("can not create proc\n");
            goto exit;
        }

        pde = proc_create("dev_info", 0444, _gpRootVencDir, &VencProcOpsDevInfo);
        pde = proc_create("ctx_info", 0444, _gpRootVencDir, &VencProcOpsCtxInfo);
        pde = proc_create("fw_info", 0444, _gpRootVencDir, &VencProcOpsFwInfo);
        pde = proc_create("fw_dbg", 0444, _gpRootVencDir, &VencProcOpsFwDbg);

        CAM_OS_INIT_LIST_HEAD(&_gtVencDevList.tList);
    }

    ptNewEntry = (VencDevList_t *)VENC_MEM_CALLOC(1, sizeof(VencDevList_t));
    if (ptNewEntry)
        memset(ptNewEntry, 0, sizeof(VencDevList_t));
    ptNewEntry->mdev = mdev;
    CAM_OS_LIST_ADD_TAIL(&ptNewEntry->tList, &_gtVencDevList.tList);
    _gVencDevCnt++;

exit:
    CamOsMutexUnlock(&gtVencProcMutex);
}

void VencProcDeInit(MhalCodecDev *mdev)
{
    struct CamOsListHead_t *ptPos, *ptQ;
    VencDevList_t *ptTmp;

    CamOsMutexLock(&gtVencProcMutex);

    if (_gVencDevCnt)
    {
        CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtVencDevList.tList)
        {
            ptTmp = CAM_OS_LIST_ENTRY(ptPos, VencDevList_t, tList);
            if (ptTmp && ptTmp->mdev == mdev)
            {
                CAM_OS_LIST_DEL(&ptTmp->tList);
                VENC_MEM_FREE(ptTmp);
                _gVencDevCnt--;
            }
        }

        if (_gVencDevCnt == 0)
        {
            remove_proc_entry("dev_info", _gpRootVencDir);
            remove_proc_entry("ctx_info", _gpRootVencDir);
            remove_proc_entry("fw_info", _gpRootVencDir);
            remove_proc_entry("fw_dbg", _gpRootVencDir);
            remove_proc_entry("mhe", NULL);
            _gpRootVencDir = NULL;
        }
    }

    CamOsMutexUnlock(&gtVencProcMutex);
}
