#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/moduleparam.h>
#include <linux/stat.h>
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_venc.h"
#include "../../hal/i6b0/fwVPU_if.h"
#include "cam_os_wrapper.h"
#include "../../hal/i6b0/common/inc/mhve_def.h"
#include "vdi/vdi.h"
#include "vpuapi/vpuapi.h"
#include "vpuapi/vpuapifunc.h"
#include "../../hal/i6b0/mhve_ios.h"
#include "../common/inc/drv_venc_module.h"
#include "inc/drv_venc_wrapper.h"
#include "../common/inc/drv_venc_sys.h"
#include "inc/drv_venc_proc.h"
#include "../common/inc/drv_venc_clk.h"
#include "../../hal/i6b0/common/inc/hal_math.h"
#include "../../../../include/venc/neon.h"
#include "misc/mhal_venc_debug.h"
#include "../common/inc/drv_codec_module.h"
#include "vpuapi/product.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef PRODUCT_ID_521
#define PRODUCT_ID_521 6
#endif

#define VPU_ALIGN8(_x) (((_x) + 0x07) & ~0x07)
#define VPU_ALIGN16(_x) (((_x) + 0x0f) & ~0x0f)
#define VPU_ALIGN32(_x) (((_x) + 0x1f) & ~0x1f)
#define VPU_ALIGN64(_x) (((_x) + 0x3f) & ~0x3f)
#define VPU_ALIGN256(_x) (((_x) + 0xff) & ~0xff)
#define VPU_ALIGN4096(_x) (((_x) + 0xfff) / 4096 * 4096)
#define W_HEVC_ENC 0x01
#define W_AVC_ENC 0x03
#define W_SVAC_ENC 0x21
#define WAVE5_ENC_HEVC_MVCOL_BUF_SIZE(_w, _h) (VPU_ALIGN64(_w) / 64 * VPU_ALIGN64(_h) / 64 * 128)
#define WAVE5_ENC_AVC_MVCOL_BUF_SIZE(_w, _h) (VPU_ALIGN64(_w) * VPU_ALIGN64(_h) / 32)
#define WAVE5_FBC_LUMA_TABLE_SIZE(_w, _h) (VPU_ALIGN16(_h) * VPU_ALIGN256(_w) / 32)
#define WAVE5_FBC_CHROMA_TABLE_SIZE(_w, _h) (VPU_ALIGN16(_h) * VPU_ALIGN256((_w) / 2) / 32)
#define WAVE5_SUBSAMPLED_ONE_SIZE(_w, _h) (((((_w) / 4) + 15) & ~15) * ((((_h) / 4) + 7) & ~7))
#define WAVE5_AVC_SUBSAMPLED_ONE_SIZE(_w, _h) (((((_w) / 4) + 31) & ~31) * ((((_h) / 4) + 3) & ~3))
EncMMACB g_VencMMACB;
struct MhalVencDev_t *g_sstar_v2_venc_dev;

#define VEN_ALIGN_BITS(x, bits) (((x) + (1 << (bits)) - 1) & ~((1 << (bits)) - 1))

#define VENC_SETREG16(addr, val) (*(volatile u16 *)(addr) |= (val))

#define VEN_MEM_CALLOC(ptr, size)       \
    do                                  \
    {                                   \
        ven_mem_allc_release_cnt++;     \
        ptr = CamOsMemCalloc(1, size);  \
        if (ptr)                        \
            memset(ptr, 0, size);       \
    } while (0)

#define VEN_MEM_FREE(ptr)               \
    do                                  \
    {                                   \
        CamOsMemRelease(ptr);           \
        ven_mem_allc_release_cnt--;     \
    } while (0)

#define VEN_ERR(fmt, args...)                                                                 \
    do                                                                                        \
    {                                                                                         \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                      \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);    \
    } while (0)

#define VEN_WRN(fmt, args...)                                                                 \
    do                                                                                        \
    {                                                                                         \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                       \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);    \
    } while (0)

#define VEN_KMSG(fmt, args...)                                                                \
    do                                                                                        \
    {                                                                                         \
        if (ven_log_filters[ven_log_tag].log_level > 1)                                       \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);    \
        else if (ven_log_filters[ven_log_tag].log_level == 1)                                 \
            CamOsPrintf("\0017[ven-k][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_MSG(fmt, args...) CamOsPrintf("[ven-m][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args)

#define VEN_NOTE(fmt, args...)                                                                                       \
    CamOsPrintf(ven_log_filters[ven_log_tag].log_level > 1 ? "[ven-w][%s] " fmt : "\0017[ven-w][%s] " fmt, \
                ven_log_filters[ven_log_tag].tag_str, ##args)

#define VEN_FW_MAX_SIZE     0x80000
#define FW_VPU_VERSION_DRV  0x3031333130313032ULL
#define FW_VPU_SHM_VER_DRV  0x3330

#define VEN_INFO(fmt, args...)                                                                \
    do                                                                                        \
    {                                                                                         \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                       \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);    \
    } while (0)

#define VEN_DBG(fmt, args...)                                                                 \
    do                                                                                        \
    {                                                                                         \
        if (ven_log_filters[ven_log_tag].log_level > 3)                                       \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);    \
    } while (0)

#define VEN_CHECK_VERSION(ptr, type, ver)                                                    \
    ({                                                                                       \
        MS_U32 _rval = 0;                                                                    \
        if ((ptr)->stVerCtl.u32Size != sizeof(type) || (ptr)->stVerCtl.u32Version != (ver))  \
        {                                                                                    \
            VEN_ERR("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n",     \
                    (ptr)->stVerCtl.u32Size, sizeof(type), (ptr)->stVerCtl.u32Version, (ver)); \
            _rval = 1;                                                                       \
        }                                                                                    \
        _rval;                                                                               \
    })

struct _performance_stati
{
    uint64 total_time[2];
    u32 total_frame[2];
    u32 av_time[2];
    CamOsTimespec_t start[2];
};

typedef struct _performance_stati performance_stati;

uint64 _VencTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop);
int _VenGenSeiNalu(char *UserData, int Len, int Idx, char *SeiData, MHAL_VENC_Idx_e eCmd);
void allocInstCommonInfo(MhalVencCtx *pCtx, CodStd eCodecType);
void initVuiInfo(MhalVencCtx *pCtx);
static int copyVuiInfo(MhalVencCtx *pCtx);
void initSeiInfo(MhalVencCtx *pCtx, CodStd eCodecType);
static int copySeiInfo(MhalVencCtx *pCtx, MHAL_VENC_SEI_TYPE_e enPayLoadType);
void ResetgopParameter(EncOpenInfo *pEncOP);
static inline void ResetCtxConfig(MhalVencCtx *pCtx);
static inline int32 SetShmParam(MhalVencCtx *pCtx);
static inline int32 SetEncOpenParamDefault(EncOpenInfo *pEncOP, int bitFormat);
static inline uint32 SetSequenceInfo(MhalVencCtx *ctx);
static void hevc_fill_map(int subCtuStartX, int subCtuEndX, int subCtuStartY, int subCtuEndY, int mbWidth, int roiqp, int *pCtuAddr, int *pCtuAddrHor, EncCustomMap *pCustomMapBuf);
int _PutUserData(MhalVencCtx *pCtx, void *pUserData, int size, MHAL_VENC_Idx_e eCmd);
static inline unsigned int get_inst_idx(unsigned int reg_val);
static int venc_dev_preset(struct MhalVencDev_t *venc_dev);
static int MHAL_VENC_LoadFirmware(void);
static inline int MHAL_VENC_DevReset(MHAL_VENC_DEV_HANDLE hDev, MS_U8 u8Reset);
static inline int MHAL_VENC_AllocWorkBuf(MhalVencCtx *pCtx);
static inline int MHAL_VENC_AllocMemory(MhalVencCtx *pCtx);
struct MhalVencDev_t *MHAL_VENC_Get_GDev(void);
void MHAL_VENC_Release_GDev(void);
MS_S32 MHAL_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev);
MS_S32 MHAL_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_VENC_Wrapper_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_Wrapper_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst, MHAL_VENC_ModeType_e eCodecType);
MS_S32 MHAL_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_VENC_Wrapper_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_Wrapper_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_VENC_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_VENC_Wrapper_IsrProc(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_VENC_Wrapper_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_VENC_Wrapper_EncodeCancel(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_VENC_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus);
MS_U32 MHAL_NEON_VENC_ACCMAP(MS_U8 *pCustomMap, MS_S32 size, MS_S32 *sumqp);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_WRAPPER;

char g_venc_fw_path[128];

static char fw_path[128];

static performance_stati VencDoneStart;

EncResolution g_VencMaxSupportRes = {2688, 1952};

EncRingBlockOption g_VencHwRingBlockOpt;

static uint8 g_u8ErrFlag;

vpuBuffer_t g_devshm_vdb;

uint8 u8VencDevReset;

unsigned int AVBR_SAD_THD = 2;

unsigned int AVBR_MOTION_RESPONSE_LEVEL = 5;

unsigned int AVBR_MD_DOWN_SPEED_RATIO;

unsigned int AVBR_STILL_BITRATE_COMPENSATE;

unsigned int GRADIENT_MODEL_LEVEL;

unsigned int RC_SCENE_RECOVER_PATCH;

unsigned int CHANGE_RC_MODEL_FORCE_I = 1;

module_param(AVBR_SAD_THD, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_MOTION_RESPONSE_LEVEL, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_MD_DOWN_SPEED_RATIO, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_STILL_BITRATE_COMPENSATE, uint, S_IRUGO | S_IWUSR);
module_param(GRADIENT_MODEL_LEVEL, uint, S_IRUGO | S_IWUSR);
module_param(RC_SCENE_RECOVER_PATCH, uint, S_IRUGO | S_IWUSR);
module_param(CHANGE_RC_MODEL_FORCE_I, uint, S_IRUGO | S_IWUSR);
module_param_string(fw_load_path, fw_path, sizeof(fw_path), S_IRUGO | S_IWUSR);

uint64 _VencTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop)
{
    return (uint64)(stop->nSec - start->nSec) * 1000000000 + ((uint64)stop->nNanoSec - start->nNanoSec);
}


int _VenGenSeiNalu(char *UserData, int Len, int Idx, char *SeiData, MHAL_VENC_Idx_e eCmd)
{
    int iVar2;
    int iVar3;
    char *pcVar4;
    bool bVar5;

    iVar2 = Len + 0x10;
    bVar5 = eCmd == E_MHAL_VENC_264_USER_DATA;
    SeiData[0] = 0;
    SeiData[1] = 0;
    SeiData[2] = 0;
    SeiData[3] = 1;
    if (bVar5)
    {
        SeiData[4] = 6;
        SeiData[5] = 5;
        iVar3 = 6;
    }
    else
    {
        SeiData[4] = 'N';
        SeiData[5] = 1;
        SeiData[6] = 5;
        iVar3 = 7;
    }
    pcVar4 = SeiData + iVar3;
    for (; iVar3 = (int)pcVar4 - (int)SeiData, 0xfe < iVar2; iVar2 = iVar2 + -0xff)
    {
        *pcVar4 = -1;
        pcVar4 = pcVar4 + 1;
    }
    SeiData[iVar3] = (char)iVar2;
    for (pcVar4 = SeiData + iVar3 + 1; (int)pcVar4 - (int)SeiData <= iVar3 + 0x10; pcVar4 = pcVar4 + 1 )
    {
        if (Idx == 0)
        {
            *pcVar4 = -0x56;
        }
        else if (Idx == 1)
        {
            *pcVar4 = 'U';
        }
        else if (Idx == 2)
        {
            *pcVar4 = 'f';
        }
        else if (Idx == 3)
        {
            *pcVar4 = 'w';
        }
    }
    memcpy(SeiData + iVar3 + 0x11,UserData,Len);
    iVar2 = iVar3 + 0x11 + Len;
    SeiData[iVar2] = -0x80;
    return iVar2 + 1;
}

void allocInstCommonInfo(MhalVencCtx *pCtx, CodStd eCodecType)
{
    int iVar1;
    unsigned long uVar2;
    unsigned long uVar3;
    CodStd CVar4;
    uint32 uVar5;
    unsigned long uVar6;
    char buf_name[16];

    memset(buf_name, 0, sizeof(buf_name));
    if (((pCtx->hostEncConfig).vbInstCommonBuf.virt_addr == 0) && ((pCtx->hostEncConfig).vbInstCommonBuf.phys_addr == 0))
    {
        CamOsSnprintf(buf_name, 0x10, "venc_inst_%d", pCtx->u8CtxId);
        CVar4 = pCtx->pOpenInfo->bitstreamFormat;
        (pCtx->hostEncConfig).vbSeiMessageBuf.size = 0xd8;
        (pCtx->hostEncConfig).vbUserDataBuf.size = 0x620;
        uVar5 = (CVar4 == STD_AVC) ? 0x110 : 0x164;
        (pCtx->hostEncConfig).vbVuiBuf.size = uVar5;
        (pCtx->hostEncConfig).vbInstCommonBuf.size = uVar5 + 0x6f8;
        iVar1 = _codec3_allocate_MMA_alloc (pCtx,&(pCtx->hostEncConfig).vbInstCommonBuf,NULL,buf_name,true);
        if (iVar1 != 0)
        {
            (pCtx->hostEncConfig).vbInstCommonBuf.size = 0;
            (pCtx->hostEncConfig).vbInstCommonBuf.virt_addr = 0;
            iVar1 = ven_log_filters[10].log_level;
            (pCtx->hostEncConfig).vbSeiMessageBuf.phys_addr = 0;
            (pCtx->hostEncConfig).vbVuiBuf.phys_addr = 0;
            (pCtx->hostEncConfig).vbUserDataBuf.phys_addr = 0;
            if (-1 < iVar1)
                CamOsPrintf("[ven-e][%s] %s:%d allocate venc_inst_com buf error.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0xe4);
        }
        else
        {
            if ((pCtx->hostEncConfig).vbInstCommonBuf.size != 0)
                memset((void *)(pCtx->hostEncConfig).vbInstCommonBuf.virt_addr, 0, (pCtx->hostEncConfig).vbInstCommonBuf.size);
            (*g_VencMMACB.Flush)((void *)(pCtx->hostEncConfig).vbInstCommonBuf.virt_addr, (pCtx->hostEncConfig).vbInstCommonBuf.size);
            uVar5 = (pCtx->hostEncConfig).vbVuiBuf.size;
            uVar2 = (pCtx->hostEncConfig).vbInstCommonBuf.virt_addr;
            uVar3 = (pCtx->hostEncConfig).vbInstCommonBuf.phys_addr;
            uVar6 = (pCtx->hostEncConfig).vbInstCommonBuf.base;
            (pCtx->hostEncConfig).vbVuiBuf.virt_addr = uVar2;
            uVar2 = uVar2 + uVar5;
            (pCtx->hostEncConfig).vbVuiBuf.phys_addr = uVar3;
            uVar3 = uVar3 + uVar5;
            (pCtx->hostEncConfig).vbVuiBuf.base = uVar6;
            uVar6 = uVar6 + uVar5;
            uVar5 = (pCtx->hostEncConfig).vbSeiMessageBuf.size;
            (pCtx->hostEncConfig).vbSeiMessageBuf.virt_addr = uVar2;
            (pCtx->hostEncConfig).vbSeiMessageBuf.phys_addr = uVar3;
            (pCtx->hostEncConfig).vbSeiMessageBuf.base = uVar6;
            (pCtx->hostEncConfig).vbUserDataBuf.virt_addr = uVar2 + uVar5;
            (pCtx->hostEncConfig).vbUserDataBuf.phys_addr = uVar3 + uVar5;
            (pCtx->hostEncConfig).vbUserDataBuf.base = uVar6 + uVar5;
        }
    }
}

void initVuiInfo(MhalVencCtx *pCtx)
{
    MhalVencCtx *pMVar1;
    int iVar2;
    CodStd CVar3;
    u32 *puVar4;

    CVar3 = pCtx->pOpenInfo->bitstreamFormat;
    if (CVar3 == STD_AVC)
    {
        __memzero(&pCtx->stAvcVuiInfo,0x110);
        pCtx->stAvcVuiInfo.st_aspect_ratio_info.b_aspect_ratio_info_present_flag = 0;
        pCtx->stAvcVuiInfo.st_video_signal.i_video_format = 5;
        pCtx->stAvcVuiInfo.st_aspect_ratio_info.i_aspect_ratio_idc = 1;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_cpb_size_scale = 2;
        pCtx->stAvcVuiInfo.st_aspect_ratio_info.i_sar_w = 1;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_bit_rate_value_minus1[0] = 0x5b8c;
        pCtx->stAvcVuiInfo.st_aspect_ratio_info.i_sar_h = 1;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_cpb_size_value_minus1[0] = 0xb70;
        pCtx->stAvcVuiInfo.st_overscan_info.b_overscan_info_present_flag = 0;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_initial_cpb_removal_delay_length_minus1 = 0x17;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_cpb_removal_delay_length_minus1 = 0x17;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_dpb_output_delay_length_minus1 = 0x17;
        pCtx->stAvcVuiInfo.st_overscan_info.b_overscan_appropriate_flag = 0;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_time_offset_length = 0x18;
        pCtx->stAvcVuiInfo.st_video_signal.b_video_signal_pres = 0;
        pCtx->stAvcVuiInfo.st_video_signal.b_video_full_range = 1;
        pCtx->stAvcVuiInfo.st_video_signal.b_colour_desc_pres = 0;
        pCtx->stAvcVuiInfo.st_video_signal.i_colour_primaries = 1;
        pCtx->stAvcVuiInfo.st_video_signal.i_transf_character = 1;
        pCtx->stAvcVuiInfo.st_video_signal.i_matrix_coeffs = 1;
        pCtx->stAvcVuiInfo.st_timing_info.b_timing_info_pres = 1;
        pCtx->stAvcVuiInfo.st_timing_info.i_num_units_in_tick = 0;
        pCtx->stAvcVuiInfo.st_timing_info.i_time_scale = 0;
        pCtx->stAvcVuiInfo.st_timing_info.b_fixed_frame_rate = 0;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_hrd_parameters_present_flag = 0;
        pCtx->stAvcVuiInfo.st_vcl_hrd.nal_hrd_parameters_present_flag = 0;
        pCtx->stAvcVuiInfo.low_delay_hrd_flag = 0;
        pCtx->stAvcVuiInfo.pic_struct_present_flag = 0;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_cpb_cnt_minus1 = 0;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_bit_rate_scale = 0;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_vbr_cbr_flag[0] = 0;
        pCtx->stAvcVuiInfo.st_bit_restric.bitstream_restriction_flag = 0;
        pCtx->stAvcVuiInfo.st_bit_restric.motion_vectors_over_pic_boundaries_flag = 0;
        pCtx->stAvcVuiInfo.st_bit_restric.max_bytes_per_pic_denom = 0;
        pCtx->stAvcVuiInfo.st_bit_restric.log2_max_mv_length_horizontal = 7;
        pCtx->stAvcVuiInfo.st_bit_restric.max_bits_per_mb_denom = 0;
        pCtx->stAvcVuiInfo.st_bit_restric.log2_max_mv_length_vertical = 6;
        pCtx->stAvcVuiInfo.st_bit_restric.num_reorder_frames = 0;
        pCtx->stAvcVuiInfo.st_bit_restric.max_dec_frame_buffering = 1;
        return;
    }
    if (CVar3 == STD_HEVC)
    {
        __memzero(&pCtx->stAvcVuiInfo,0x164);
        iVar2 = 0;
        puVar4 = (u32 *)((int)&pCtx->stAvcVuiInfo + 0xb0);
        pCtx->stAvcVuiInfo.st_video_signal.b_video_signal_pres = 0;
        pCtx->stAvcVuiInfo.st_video_signal.i_video_format = 5;
        pCtx->stAvcVuiInfo.st_video_signal.b_colour_desc_pres = 0;
        pCtx->stAvcVuiInfo.st_video_signal.b_video_full_range = 1;
        pCtx->stAvcVuiInfo.st_video_signal.i_colour_primaries = 1;
        pCtx->stAvcVuiInfo.st_video_signal.i_transf_character = 1;
        pCtx->stAvcVuiInfo.st_video_signal.i_matrix_coeffs = 1;
        pCtx->stHevcVuiInfo.st_chroma_loc_info.chroma_loc_info_present_flag = 0;
        pCtx->stHevcVuiInfo.neutral_chroma_indication_flag = 0;
        pCtx->stAvcVuiInfo.st_timing_info.b_timing_info_pres = 1;
        pCtx->stAvcVuiInfo.st_timing_info.i_num_units_in_tick = 0;
        pCtx->stAvcVuiInfo.st_timing_info.i_time_scale = 0;
        *(u8 *)((int)&pCtx->stAvcVuiInfo + 0x44) = 0;
        pCtx->stAvcVuiInfo.st_timing_info.b_fixed_frame_rate = 0;
        pMVar1 = pCtx;
        do
        {
            pMVar1->stHevcVuiInfo.st_hrd.fixed_pic_rate_general_flag[0] = 1;
            iVar2 = iVar2 + 1;
            pMVar1->stHevcVuiInfo.st_hrd.fixed_pic_rate_within_cvs_flag[0] = 1;
            pMVar1->stHevcVuiInfo.st_hrd.low_delay_hrd_flag[0] = 0;
            puVar4 = puVar4 + 1;
            *puVar4 = 1;
            pMVar1 = (MhalVencCtx *)((int)&pMVar1->pHandle + 1);
        } while (iVar2 != 4);
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_cpb_size_value_minus1[3] = 0x17;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_vbr_cbr_flag[1] = 0x17;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_cpb_removal_delay_length_minus1 = 0x17;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_dpb_output_delay_length_minus1 = 0x17;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_time_offset_length = 0x17;
        pCtx->stAvcVuiInfo.st_vcl_hrd.nal_vbr_cbr_flag[3] = 0x5eec;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_vbr_cbr_flag[2] = 0x40;
        pCtx->stAvcVuiInfo.st_nal_hrd.nal_vbr_cbr_flag[3] = 0x40;
        pCtx->stHevcVuiInfo.st_hrd.st_sublayer_nal_hrd.cbr_flag[0] = 0;
        pCtx->stAvcVuiInfo.st_vcl_hrd.nal_cpb_size_value_minus1[3] = 0x3d09;
        pCtx->stAvcVuiInfo.st_bit_restric.motion_vectors_over_pic_boundaries_flag = 0x3d09;
        pCtx->stAvcVuiInfo.st_vcl_hrd.nal_initial_cpb_removal_delay_length_minus1 = 0x2f76;
        pCtx->stAvcVuiInfo.st_vcl_hrd.nal_vbr_cbr_flag[0] = 0x7a12;
        pCtx->stAvcVuiInfo.st_bit_restric.max_bytes_per_pic_denom = 0x7a12;
        pCtx->stHevcVuiInfo.st_hrd.st_sublayer_nal_hrd.cbr_flag[1] = 1;
        *(u32 *)((int)&pCtx->stAvcVuiInfo + 0x15c) = 7;
        pCtx->stHevcVuiInfo.st_bit_restric.bitstream_restriction_flag = 0;
        pCtx->stHevcVuiInfo.st_bit_restric.tiles_fixed_structure_flag = 1;
        pCtx->stHevcVuiInfo.st_bit_restric.motion_vectors_over_pic_boundaries_flag = 1;
        pCtx->stHevcVuiInfo.st_bit_restric.restricted_ref_pic_lists_flag = 1;
        *(u32 *)((int)&pCtx->stAvcVuiInfo + 0x160) = 6;
    }
}

static int copyVuiInfo(MhalVencCtx *pCtx)
{
    EncOpenInfo *pEVar1;

    pEVar1 = pCtx->pOpenInfo;
    if ((pCtx->hostEncConfig).vbVuiBuf.phys_addr == 0)
    {
        (pCtx->hostEncConfig).vbVuiBuf.size = 0;
        (pCtx->hostEncConfig).vbVuiBuf.virt_addr = 0;
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] %s:%d vui buf not allocated\n",ven_log_filters[10].tag_str, __FUNCTION__,0x18d);
        }
        return -1;
    }
    memcpy((void *)(pCtx->hostEncConfig).vbVuiBuf.virt_addr,&pCtx->stAvcVuiInfo, (pCtx->hostEncConfig).vbVuiBuf.size);
    (*g_VencMMACB.Flush) ((void *)(pCtx->hostEncConfig).vbVuiBuf.virt_addr,(pCtx->hostEncConfig).vbVuiBuf.size);
    pEVar1->vuiRbspDataSize = (pCtx->hostEncConfig).vbVuiBuf.size;
    pEVar1->vuiRbspDataAddr = (pCtx->hostEncConfig).vbVuiBuf.phys_addr;
    pEVar1->enable_option = pEVar1->enable_option | 0x20;
    return 0;
}

void initSeiInfo(MhalVencCtx *pCtx, CodStd eCodecType)
{
    if (eCodecType == STD_AVC)
    {
        memset(&pCtx->stH264SeiMessage, 0, sizeof(h264_sei_mesage_t));
    }
    else if (eCodecType == STD_HEVC)
    {
        memset(&pCtx->stH265SeiMessage, 0, sizeof(h265_sei_mesage_t));
    }
}

static int copySeiInfo(MhalVencCtx *pCtx, MHAL_VENC_SEI_TYPE_e enPayLoadType)
{
    u32 *puVar1;
    u32 *puVar2;
    uint32 uVar3;
    u32 *puVar4;
    unsigned long uVar5;
    u32 *puVar6;

    uVar5 = (pCtx->hostEncConfig).vbSeiMessageBuf.virt_addr;
    if (uVar5 == 0)
    {
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] %s:%d sei buf not allocated\n",ven_log_filters[10].tag_str, __FUNCTION__,0x1b6);
        }
        return -1;
    }
    if (pCtx->pOpenInfo->bitstreamFormat == STD_AVC)
    {
        if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
        {
            puVar6 = (u32 *)(uVar5 + 4);
            puVar1 = puVar6;
            puVar4 = (u32 *)((int)&pCtx->stH264SeiMessage + 4);
            do
            {
                puVar2 = puVar4 + 1;
                *puVar1 = *puVar4;
                puVar1 = puVar1 + 1;
                puVar4 = puVar2;
            } while (puVar2 != (u32 *)((int)&pCtx->stH264SeiMessage + 0x28));
            uVar3 = 0x24;
        }
        else
        {
            if (enPayLoadType != E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
            {
                return 0;
            }
            puVar6 = (u32 *)(uVar5 + 0x28);
            puVar1 = puVar6;
            puVar4 = (u32 *)((int)&pCtx->stH264SeiMessage + 0x28);
            do
            {
                puVar2 = puVar4 + 1;
                *puVar1 = *puVar4;
                puVar1 = puVar1 + 1;
                puVar4 = puVar2;
            } while (puVar2 != (u32 *)((int)&pCtx->stH264SeiMessage + 0x38));
            uVar3 = 0x10;
        }
    }
    else if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
    {
        puVar6 = memcpy((void *)(uVar5 + 4),(void *)((int)&pCtx->stH264SeiMessage + 4),0x98);
        uVar3 = 0x98;
    }
    else
    {
        if (enPayLoadType != E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
        {
            return 0;
        }
        puVar6 = (u32 *)(uVar5 + 0x9c);
        puVar1 = puVar6;
        puVar4 = (u32 *)((int)&pCtx->stH264SeiMessage + 0x9c);
        do
        {
            puVar2 = puVar4 + 1;
            *puVar1 = *puVar4;
            puVar1 = puVar1 + 1;
            puVar4 = puVar2;
        } while ((shm_inst_t **)puVar2 != &pCtx->pshm_inst_info);
        uVar3 = 0x3c;
    }
    (*g_VencMMACB.Flush)(puVar6,uVar3);
    return 0;
}

void ResetgopParameter(EncOpenInfo *pEncOP)
{
    (pEncOP->EncStdParam).avcParam.frameCropLeft = 0;
    (pEncOP->EncStdParam).waveParam.gopParam.customGopSize = 1;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].picType = 1;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].pocOffset = 1;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].picQp = 0x20;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].refPocL0 = 0;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].refPocL1 = 0;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].temporalId = 0;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].numRefPicL0 = 1;
}

static void hevc_fill_map(int subCtuStartX, int subCtuEndX, int subCtuStartY, int subCtuEndY, int mbWidth, int roiqp, int *pCtuAddr, int *pCtuAddrHor, EncCustomMap *pCustomMapBuf)
{
    int x, y, subIdx;

    for (y = subCtuStartY; y < subCtuEndY; y++)
    {
        for (x = subCtuStartX; x < subCtuEndX; x++)
        {
            subIdx = (x & 1) | ((y & 1) << 1);

            switch (subIdx)
            {
                case 0:
                    pCustomMapBuf[*pCtuAddr].field.sub_ctu_qp_0 = roiqp;
                    pCustomMapBuf[*pCtuAddr].field.ctu_force_mode = 0;
                    break;
                case 1:
                    pCustomMapBuf[*pCtuAddr].field.sub_ctu_qp_1 = roiqp;
                    pCustomMapBuf[*pCtuAddr].field.ctu_force_mode = 0;
                    (*pCtuAddr)++;
                    break;
                case 2:
                    pCustomMapBuf[*pCtuAddr].field.sub_ctu_qp_2 = roiqp;
                    pCustomMapBuf[*pCtuAddr].field.ctu_force_mode = 0;
                    break;
                case 3:
                    pCustomMapBuf[*pCtuAddr].field.sub_ctu_qp_3 = roiqp;
                    pCustomMapBuf[*pCtuAddr].field.ctu_force_mode = 0;
                    (*pCtuAddr)++;
                    break;
            }
        }

        if (y & 1)
            *pCtuAddrHor += mbWidth;
        *pCtuAddr = *pCtuAddrHor;
    }
}

int _PutUserData(MhalVencCtx *pCtx, void *pUserData, int size, MHAL_VENC_Idx_e eCmd)
{
    short sVar1;
    int (*p_Var2)();
    void *pvVar3;
    int iVar4;
    int iVar5;

    iVar5 = (int)(pCtx->hostEncConfig).i_usr_cnt;
    if (iVar5 < 1)
    {
        sVar1 = (pCtx->hostEncConfig).i_usr_total_size;
        iVar4 = (int)(pCtx->hostEncConfig).i_usr_size;
        if (sVar1 - iVar4 < (size / 2) * 3 + 0x20)
        {
            if (sVar1 != 0)
            {
                if (-1 < ven_log_filters[10].log_level)
                {
                    CamOsPrintf("[ven-e][%s] user data no buffer\n",ven_log_filters[10].tag_str);
                }
                goto LAB_00059512;
            }
            (pCtx->hostEncConfig).p_usr_data = (u8 *)(pCtx->hostEncConfig).vbUserDataBuf.virt_addr;
            (pCtx->hostEncConfig).i_usr_total_size = (short)(pCtx->hostEncConfig).vbUserDataBuf.size;
        }
        iVar5 = _VenGenSeiNalu(pUserData,size,iVar5,(char *)((pCtx->hostEncConfig).p_usr_data + iVar4), eCmd);
        p_Var2 = g_VencMMACB.Flush;
        sVar1 = (short)iVar5 + (pCtx->hostEncConfig).i_usr_size;
        pvVar3 = (void *)(pCtx->hostEncConfig).vbUserDataBuf.virt_addr;
        (pCtx->hostEncConfig).i_usr_size = sVar1;
        (*p_Var2)(pvVar3,(int)sVar1);
        iVar5 = 0;
        (pCtx->hostEncConfig).i_usr_cnt = (pCtx->hostEncConfig).i_usr_cnt + 1;
    }
    else
    {
LAB_00059512:
        iVar5 = -1;
    }
    return iVar5;
}

static int venc_dev_preset(struct MhalVencDev_t *venc_dev)
{
    MS_U32 arrayProtectId[3];
    codec3_info_t *pcodec3_device;
    int32 s32Ret;

    *(volatile u16 *)0xFD226A88 = 0xFE;
    *(volatile u16 *)0xFD2C5200 = 7;
    *(volatile u16 *)0xFD2C5204 = 0x4040;
    if (g_hw_uart_enable)
    {
        *(volatile u16 *)0xFD203C0C |= 0x100;
        *(volatile u16 *)0xFD203D4C = (*(volatile u16 *)0xFD203D4C & 0xFFF) | 0x5000;
    }
    *(volatile u16 *)0xFD226A98 |= 1;
    *(volatile u16 *)0xFD226A84 |= 0xFE;
    *(volatile u16 *)0xFD226A84 &= ~0xFE;

    if (CamOsChipRevision() == 2)
    {
        g_VencHwRingBlockOpt.vlc_block_en = 1;
        g_VencHwRingBlockOpt.vlc_ring_en = 1;
    }
    else
    {
        g_VencHwRingBlockOpt.vlc_block_en = 0;
        g_VencHwRingBlockOpt.vlc_ring_en = 0;
    }
    g_VencHwRingBlockOpt.cinfo_block_en = 0;
    g_VencHwRingBlockOpt.cinfo_ring_en = 0;

    if (g_VencMMACB.GetMMaHeapName && g_VencMMACB.SetMiuProtectMMa)
    {
        arrayProtectId[0] = 1;
        arrayProtectId[1] = 0x70;
        arrayProtectId[2] = 2;
        memset(venc_dev->u8MMAHeapName, 0, sizeof(venc_dev->u8MMAHeapName));
        s32Ret = g_VencMMACB.GetMMaHeapName(venc_dev->u8MMAHeapName, sizeof(venc_dev->u8MMAHeapName), 0);
        if (s32Ret == 0 && venc_dev->u8MMAHeapName[0] != '\0')
            venc_dev->bMiuProtectHeapValid = true;
        else
        {
            VEN_MSG("%s:%d GetMMaHeapName s32Ret=0x%x, u8MMAHeapName=%s.\n", __FUNCTION__, 1390, s32Ret, venc_dev->u8MMAHeapName);
            venc_dev->bMiuProtectHeapValid = false;
        }
        if (venc_dev->bMiuProtectHeapValid)
        {
            s32Ret = g_VencMMACB.SetMiuProtectMMa(venc_dev->u8MMAHeapName, arrayProtectId, 3, 1);
            if (s32Ret == -2)
                VEN_WRN("%s:%d SetMiuProtectMMa is already disabled, s32Ret=0x%x.\n", __FUNCTION__, 1399, s32Ret);
            else if (s32Ret != 0)
                VEN_WRN("%s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n", __FUNCTION__, 1402, s32Ret);
        }
    }
    else
        venc_dev->bMiuProtectHeapValid = false;

    pcodec3_device = codec3_get_device_info(0);
    if (!pcodec3_device)
        VEN_ERR("%s:%d pcodec3_device is null.\n", __FUNCTION__, 1414);
    else
    {
        pcodec3_device->pu8MMAHeapName = venc_dev->u8MMAHeapName;
        pcodec3_device->bMiuProtectHeapValid = venc_dev->bMiuProtectHeapValid;
    }
    return 0;
}

static int MHAL_VENC_LoadFirmware(void)
{
    int s32Ret = 0;
    RetType retCode;
    unsigned int fileSize;
    uint64 fwVpuVerBin = 0;
    uint64 fwVpuVerDrv = FW_VPU_VERSION_DRV;
    uint16 fwVpuShmBin = 0;
    uint16 fwVpuShmDrv = FW_VPU_SHM_VER_DRV;
    char fwVerBin[24] = {0};
    int nread;
    struct file *filp;
    static mm_segment_t fs;

    if (g_venc_fw_path[0] != '\0')
    {
        filp = filp_open(g_venc_fw_path, O_RDONLY, 0644);
        if (!IS_ERR(filp))
        {
            VEN_MSG("fw path %s\n", g_venc_fw_path);
            goto LOAD_FW;
        }
    }

    if (fw_path[0] != '\0')
    {
        filp = filp_open(fw_path, O_RDONLY, 0644);
        if (!IS_ERR(filp))
        {
            VEN_MSG("fw_path %s\n", fw_path);
            goto LOAD_FW;
        }
    }

    filp = filp_open("/config/venc_fw/chagall.bin", O_RDONLY, 0644);
    if (!IS_ERR(filp))
    {
        VEN_MSG("fw_path %s\n", "/config/venc_fw/chagall.bin");
        goto LOAD_FW;
    }

    filp = filp_open("/data/ut/chagall.bin", O_RDONLY, 0644);
    if (IS_ERR(filp))
    {
        VEN_ERR("Open File Faild, PTR_ERR_filp=%ld path %s\n", PTR_ERR(filp), "/data/ut/chagall.bin");
        return -1;
    }
    VEN_MSG("fw_path %s", "/data/ut/chagall.bin");

LOAD_FW:
    fs = get_fs();
    set_fs(KERNEL_DS);

    fileSize = filp->f_op->llseek(filp, 0, SEEK_END);
    if (fileSize <= 0 || fileSize > VEN_FW_MAX_SIZE)
    {
        VEN_ERR("file size err.\n");
        s32Ret = -1;
    }
    else
    {
        filp->f_op->llseek(filp, 0, SEEK_SET);
        retCode = VPU_InitWithBitcode(0, (ushort *)filp, (fileSize + 1) >> 1);

        if (retCode != RETCODE_SUCCESS && retCode != RETCODE_CALLED_BEFORE)
        {
            VEN_ERR("Failed to vpu init with bitcode, ret: 0x%08x.\n", retCode);
            s32Ret = -1;
        }
        else
        {
            filp->f_op->llseek(filp, 0x1008, SEEK_SET);
            nread = vfs_read(filp, fwVerBin, sizeof(fwVerBin), &filp->f_pos);
            if (nread != sizeof(fwVerBin))
            {
                VEN_ERR("read fw bin version failed.\n");
            }
            fwVpuVerBin = *(uint64 *)&fwVerBin[0];
            fwVpuShmBin = *(uint16 *)&fwVerBin[18];
        }
    }

    set_fs(fs);
    filp_close(filp, NULL);

    if (fwVpuVerBin != fwVpuVerDrv)
    {
        VEN_WRN("fw ver:%016llx mismatch driver:%016llx\n", fwVpuVerBin & 0x0F0F0F0F0F0F0F0FULL, fwVpuVerDrv & 0x0F0F0F0F0F0F0F0FULL);
    }

    if (fwVpuShmBin != fwVpuShmDrv)
    {
        VEN_WRN("shm ver:0x%x mismatch driver:0x%x\n", fwVpuShmBin & 0x0F0F, fwVpuShmDrv & 0x0F0F);
    }

    return s32Ret;
}

struct MhalVencDev_t *MHAL_VENC_Get_GDev(void)
{
    struct MhalVencDev_t *venc_dev = g_sstar_v2_venc_dev;

    if (!venc_dev)
    {
        ven_mem_allc_release_cnt++;
        venc_dev = CamOsMemAlloc(sizeof(struct MhalVencDev_t));
        if (!venc_dev)
        {
            VEN_ERR("mem allocate fail [%s %d]\n", __FUNCTION__, 1859);
            return NULL;
        }
        memset(venc_dev, 0, sizeof(struct MhalVencDev_t));
    }
    g_sstar_v2_venc_dev = venc_dev;
    return venc_dev;
}


void MHAL_VENC_Release_GDev(void)
{
    if (g_sstar_v2_venc_dev != NULL)
    {
        CamOsMemRelease(memset(g_sstar_v2_venc_dev,0,0xc0));
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        g_sstar_v2_venc_dev = NULL;
    }
}

MS_S32 MHAL_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev)
{
    struct MhalVencDev_t *pMVar1;
    MS_S32 MVar2;
    int iVar3;

    pMVar1 = g_sstar_v2_venc_dev;
    if (g_sstar_v2_venc_dev == NULL)
    {
        pMVar1 = MHAL_VENC_Get_GDev();
        if (pMVar1 == NULL)
        {
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] [%s %d] allocate mem fail.\n",ven_log_filters[10].tag_str, __FUNCTION__,0x761);
            }
            return 0xc;
        }
    }
    else if (g_sstar_v2_venc_dev->b_vpuInit != 0)
    {
        g_sstar_v2_venc_dev->i_users = g_sstar_v2_venc_dev->i_users + 1;
        *phDev = pMVar1;
        return 0;
    }
    iVar3 = pMVar1->i_users + 1;
    pMVar1->i_users = iVar3;
    if (3 < ven_log_filters[10].log_level)
    {
        CamOsPrintf("[ven-d][%s] [%s %d] g_venc_dev->i_users=%d\n",ven_log_filters[10].tag_str, __FUNCTION__,0x767,iVar3);
    }
    if ((((g_VencMMACB.Alloc == NULL) || (g_VencMMACB.Free == NULL)) || (g_VencMMACB.Map == NULL)) || ((g_VencMMACB.Unmap == NULL || (g_VencMMACB.Flush == NULL))))
    {
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] venc MMA callback function is NULL!\n",ven_log_filters[10].tag_str);
        }
        MVar2 = 6;
    }
    else
    {
        venc_dev_init(pMVar1,0);
        venc_dev_preset(pMVar1);
        VencProcInit(pMVar1);
        __memzero((pMVar1->dev_stat).u32ResetNum,8);
        iVar3 = MHAL_VENC_LoadFirmware();
        if (iVar3 < 0)
        {
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str);
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>venc load firmware fail<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str);
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str);
            }
            MVar2 = 8;
        }
        else
        {
            MVar2 = 0;
            pMVar1->pshm_dev_info = (shm_dev_t *)g_devshm_vdb.virt_addr;
            *phDev = pMVar1;
            pMVar1->b_vpuInit = 1;
            u8VencDevReset = 0;
        }
    }
    return MVar2;
}

MS_S32 MHAL_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    char *pcVar1;
    RetType RVar2;
    MS_S32 MVar3;
    MHAL_VENC_DEV_HANDLE pVVar5;
    MHAL_VENC_DEV_HANDLE pVVar6;

    if (3 < ven_log_filters[10].log_level)
        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 1927);
    if (hDev != (MHAL_VENC_DEV_HANDLE)0x0 && g_sstar_v2_venc_dev != NULL)
    {
        pVVar5 = (MHAL_VENC_DEV_HANDLE)(*(int *)hDev + -1);
        *(MHAL_VENC_DEV_HANDLE *)hDev = pVVar5;
        if (3 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-d][%s] [%s %d] mdev->i_users=%d mdev->b_vpuInit=%d\n", ven_log_filters[10].tag_str, __FUNCTION__, 1931, pVVar5, *(u32 *)((int)hDev + 0x48));
            pVVar6 = pVVar5;
        }
        if (*(int *)hDev == 0)
        {
            MVar3 = 0;
            if (*(int *)((int)hDev + 0x48) != 0)
            {
                (*(volatile u16 *)0xFD226A84) = (*(volatile u16 *)0xFD226A84) | 0xfe;
                venc_dev_deinit(hDev);
                RVar2 = VPU_DeInit(0);
                pcVar1 = ven_log_filters[10].tag_str;
                if (RVar2 != RETCODE_SUCCESS)
                {
                    if (-1 >= ven_log_filters[10].log_level)
                        return 8;
                    CamOsPrintf("[ven-e][%s] Failed to vpu deinit, ret: 0x%08x.\n", ven_log_filters[10].tag_str, RVar2);
                    return 8;
                }
                if (2 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-i][%s] [%s %d] VPU_IsInit=0x%x\n", pcVar1, __FUNCTION__, 1945, VPU_IsInit(0));
                if (g_sstar_v2_venc_dev != NULL)
                {
                    *(u32 *)((int)hDev + 0x48) = 0;
                    VencProcDeInit(hDev);
                    *(u32 *)((int)hDev + 0x78) = 0;
                }
                memset(&g_VencMMACB,0,0x1c);
                return 0;
            }
            return MVar3;
        }
        return 0;
    }
    if (-1 < ven_log_filters[10].log_level)
    {
        CamOsPrintf("[ven-e][%s] [%s %d]dev:%p %p\n", ven_log_filters[10].tag_str, __FUNCTION__, 1958, hDev, g_sstar_v2_venc_dev);
        return 6;
    }
    return 6;
}

MS_S32 MHAL_VENC_Wrapper_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    int iVar1;
    RetType RVar2;
    char *a0;
    char *pcVar3;

    switch(eType)
    {
        case 0x80030013:
        case 0x80030017:
        if (ven_log_filters[10].log_level < 0)
        {
            return 0;
        }
        CamOsPrintf("[ven-e][%s] In %s E_MHAL_VENC_CLK is not support!\n",ven_log_filters[10].tag_str, __func__);
        return 0;
        case 0x80030014:
        if (pstParam != NULL)
        {
            if (((((g_VencMMACB.Alloc != NULL ) && (g_VencMMACB.Free != NULL)) && (g_VencMMACB.Map != NULL)) && ((g_VencMMACB.Unmap != NULL && (g_VencMMACB.Flush != NULL)))) && (0 < ven_log_filters[10].log_level))
            {
                CamOsPrintf("[ven-w][%s] venc MMA callback function duplicate registration Force OverWrite!!\n" ,ven_log_filters[10].tag_str);
            }
            __typeof__(g_VencMMACB.Map) fpMap = *(void **)((int)pstParam + 0x8);
            __typeof__(g_VencMMACB.Unmap) fpUnmap = *(void **)((int)pstParam + 0xc);
            __typeof__(g_VencMMACB.Alloc) fpAlloc = *(void **)((int)pstParam + 0x0);
            __typeof__(g_VencMMACB.Free) fpFree = *(void **)((int)pstParam + 0x4);
            __typeof__(g_VencMMACB.Flush) fpFlush = *(void **)((int)pstParam + 0x10);

            if (fpMap && fpUnmap && fpAlloc && fpFree && fpFlush)
            {
                g_VencMMACB.Alloc = fpAlloc;
                g_VencMMACB.Free = fpFree;
                g_VencMMACB.Map = fpMap;
                g_VencMMACB.Unmap = fpUnmap;
                g_VencMMACB.Flush = fpFlush;
                g_VencMMACB.GetMMaHeapName = *(void **)((int)pstParam + 0x14);
                g_VencMMACB.SetMiuProtectMMa = *(void **)((int)pstParam + 0x18);
                return 0;
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] venc MMA callback function is NULL!\n",ven_log_filters[10].tag_str) ;
            }
        }
        return 6;
        default:
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n",ven_log_filters[10].tag_str, __func__,eType);
        }
        return 3;
        case 0x80030016:
        if (pstParam == NULL)
        {
            return 6;
        }
        if ((g_sstar_v2_venc_dev != NULL) && (g_sstar_v2_venc_dev->b_vpuInit != 0))
        {
            if (ven_log_filters[10].log_level < 1)
            {
                return 0;
            }
            CamOsPrintf("[ven-w][%s] venc dev created, not support set E_MHAL_VENC_MAX_ENCODE_RESOLUTION, pls set before createdev\n" ,ven_log_filters[10].tag_str);
            return 0;
        }
        {
            MS_U32 u32Width = *(MS_U32 *)((int)pstParam + 8);
            MS_U32 u32Height = *(MS_U32 *)((int)pstParam + 0xc);

            if (u32Width * u32Height - 0xe1001U < 0x41ffff)
            {
                g_VencMaxSupportRes.Width = u32Width;
                g_VencMaxSupportRes.Height = u32Height;
                return 0;
            }
        }
        if (0 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-w][%s] illegal width and height. will use default value (%d %d)\n", ven_log_filters[10].tag_str,0xa80,0x7a0);
        }
        g_VencMaxSupportRes.Width = 0xa80;
        g_VencMaxSupportRes.Height = 0x7a0;
        return 0;
        case 0x80030019:
        if (pstParam == NULL)
        {
            return 6;
        }
        pcVar3 = (char *)strlen(pstParam);
        if (pcVar3 < (char *)0x80)
        {
            strncpy(g_venc_fw_path,pstParam,0x7f);
            return 0;
        }
        if (ven_log_filters[10].log_level < 0)
        {
            return 0;
        }
        RVar2 = 0x7f;
        a0 = "[ven-e][%s] wf_path  size(%d) overflow max_length:%d\n";
        break;
        case 0x8003001c:
        if (0 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-w][%s] dev recover flag %d\n",ven_log_filters[10].tag_str,(u32)g_u8ErrFlag) ;
        }
        if (hDev != (MHAL_VENC_DEV_HANDLE)0x0)
        {
            *(int *)((int)hDev + (u32)g_u8ErrFlag * 4 + 0x70) = *(int *)((int)hDev + (u32)g_u8ErrFlag * 4 + 0x70) + 1;
        }
        if (g_u8ErrFlag == 0)
        {
            venc_clock_on(*(struct venc_device **)((int)hDev + 0x4c),1);
            {
            u16 val = *(volatile u16 *)0xFD226A8C;

            *(volatile u16 *)0xFD226A8C = val | 1;
            *(volatile u16 *)0xFD226A8C = val & ~1;
        }
            venc_dev_preset(hDev);
            iVar1 = MHAL_VENC_LoadFirmware();
            if (-1 < iVar1)
            {
                u8VencDevReset = 0;
                g_u8ErrFlag = 0;
                return 0;
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str);
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>venc reload firmware fail<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str);
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str);
            }
            if (ven_log_filters[10].log_level < 1)
            {
                u8VencDevReset = 0;
                g_u8ErrFlag = 0;
                return 0;
            }
            pcVar3 = "[ven-w][%s] venc recover fail\n";
        }
        else
        {
            RVar2 = VPU_SWReset(0,SW_RESET_SAFETY,NULL);
            if (RVar2 == RETCODE_SUCCESS)
            {
                u8VencDevReset = 0;
                g_u8ErrFlag = 0;
                return 0;
            }
            if (ven_log_filters[10].log_level < 1)
            {
                u8VencDevReset = 0;
                g_u8ErrFlag = 0;
                return 0;
            }
            pcVar3 = "[ven-w][%s] vcpu recover fail\n";
        }
        CamOsPrintf(pcVar3,ven_log_filters[10].tag_str);
        u8VencDevReset = 0;
        g_u8ErrFlag = 0;
        return 0;
        case 0x8003001f:
        if ((*(u32 *)pstParam != 8) || (*(int *)((int)pstParam + 4) != 1))
        {
            if (ven_log_filters[10].log_level < 0)
            {
                return 3;
            }
            CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(u32 *)pstParam,8,*(u32 *)((int)pstParam + 4),1);
            return 3;
        }
        u8VencDevReset = 1;
        {
            u16 val = *(volatile u16 *)0xFD226A8C;

            *(volatile u16 *)0xFD226A8C = val | 1;
            *(volatile u16 *)0xFD226A8C = val & ~1;
        }
        (*(volatile u16 *)0xFD226A88) = 0xff;
        (*(volatile u16 *)0xFD226A84) = (*(volatile u16 *)0xFD226A84) | 0xfe;
        venc_clock_on(*(struct venc_device **)((int)hDev + 0x4c),0);
        RVar2 = VPU_DeInit(0);
        if (RVar2 == RETCODE_SUCCESS)
        {
            return 0;
        }
        if (ven_log_filters[10].log_level < 0)
        {
            return 0;
        }
        a0 = "[ven-e][%s] Failed to vpu deinit at %s, ret: 0x%08x.\n";
        pcVar3 = "MHAL_VENC_DevReset";
    }
    CamOsPrintf(a0,ven_log_filters[10].tag_str,pcVar3,RVar2);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar6;

    if (3 < ven_log_filters[10].log_level)
        CamOsPrintf("[ven-d][%s] [%s %d] >>>\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x860);
    if ((eType & 0xfffffffb) == 0x80030013)
    {
        if (ven_log_filters[10].log_level >= 0)
        {
            CamOsPrintf("[ven-e][%s] In %s E_MHAL_VENC_CLK is not support!\n", ven_log_filters[10].tag_str, __FUNCTION__);
            return 0;
        }
        return 0;
    }
    if (eType != 0x8003000e)
    {
        if (eType < 0x8003000f)
        {
            if (eType != 0x80030001)
            {
                if (eType != 0x80030003)
                {
                    if (ven_log_filters[10].log_level >= 0)
                    {
                        CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[10].tag_str, __FUNCTION__, eType);
                        return 3;
                    }
                    return 3;
                }
                if (pstParam == NULL)
                    return 6;
                iVar1 = *(int *)pstParam;
                if ((iVar1 == 100) && (*(int *)((int)pstParam + 4) == 2))
                {
                    memset(pstParam,0,100);
                    *(u32 *)((int)pstParam + 0x8) = 0x8;
                    *(u32 *)((int)pstParam + 0xc) = 0x2;
                    *(u32 *)((int)pstParam + 0x10) = 0x10;
                    *(u32 *)((int)pstParam + 0x14) = 0x10;
                    *(u32 *)((int)pstParam + 0x18) = 0x8;
                    *(u32 *)((int)pstParam + 0x1c) = 0x2;
                    *(u32 *)((int)pstParam + 0x20) = 0x20;
                    *(u32 *)((int)pstParam + 0x24) = 0x20;
                    *(u32 *)((int)pstParam + 0x28) = 0x20;
                    *(u32 *)((int)pstParam + 0x2c) = 0x20;
                    *(u32 *)((int)pstParam + 0x30) = 0x0;
                    *(u32 *)((int)pstParam + 0x34) = 0x20;
                    *(u32 *)((int)pstParam + 0x38) = 0x2;
                    *(u32 *)((int)pstParam + 0x3c) = 0x2;
                    return 0;
                }
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                uVar6 = 2;
                uVar2 = *(u32 *)((int)pstParam + 4);
                uVar3 = 100;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str, iVar1, uVar3, uVar2, uVar6);
                return 3;
            }
            if (pstParam == NULL || hDev == (MHAL_VENC_DEV_HANDLE)0x0 || *(int *)((int)hDev + 0x4c) == 0)
            {
                if (-1 >= ven_log_filters[10].log_level)
                    return 6;
                CamOsPrintf("[ven-e][%s] get device failed \n", ven_log_filters[10].tag_str);
                return 6;
            }
            *(u32 *)((int)pstParam + 8) = *(u32 *)(*(int *)((int)hDev + 0x4c) + 0x84);
            return 0;
        }
        if (eType != 0x8003001a)
        {
            if (eType != 0x8003001d)
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[10].tag_str, __FUNCTION__, eType);
                return 3;
            }
            if (pstParam == NULL)
                return 6;
            iVar1 = *(int *)pstParam;
            if ((iVar1 == 0x18) && (*(int *)((int)pstParam + 4) == 1))
            {
                memset(pstParam,0,0x18);
                *(u32 *)((int)pstParam + 8) = 0x30;
                *(u32 *)((int)pstParam + 0xc) = 0xc;
                *(u32 *)((int)pstParam + 0x10) = 0x1f;
                uVar6 = 0xffffffe0;
                *(u32 *)((int)pstParam + 0x14) = uVar6;
                return 0;
            }
            goto LAB_000634b4;
        }
        if (pstParam == NULL)
            return 6;
        iVar1 = *(int *)pstParam;
        if ((iVar1 == 0x18) && (*(int *)((int)pstParam + 4) == 2))
        {
            memset(pstParam,0,0x18);
            *(u8 *)((int)pstParam + 8) = 1;
                *(u8 *)((int)pstParam + 0x14) = 1;
                *(u8 *)((int)pstParam + 0x15) = 1;
            return 0;
        }
        if (ven_log_filters[10].log_level < 0)
            return 3;
        uVar6 = 2;
    }
    else
    {
        if (pstParam == NULL)
            return 6;
        iVar1 = *(int *)pstParam;
        if ((iVar1 == 0x18) && (*(int *)((int)pstParam + 4) == 1))
        {
            memset(pstParam,0,0x18);
            *(u32 *)((int)pstParam + 8) = 0x100;
            *(u32 *)((int)pstParam + 0xc) = 0x80;
            *(u32 *)((int)pstParam + 0x10) = 0xa80;
            uVar6 = 0x501000;
            *(u32 *)((int)pstParam + 0x14) = uVar6;
            return 0;
        }
    LAB_000634b4:
        if (ven_log_filters[10].log_level < 0)
            return 3;
        uVar6 = 1;
    }
    uVar2 = *(u32 *)((int)pstParam + 4);
    uVar3 = 0x18;
    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str, iVar1, uVar3, uVar2, uVar6);
    return 3;
}

static inline int32 SetEncOpenParamDefault(EncOpenInfo *pEncOP, int bitFormat)
{
    int32 productId;

    productId = VPU_GetProductId(pEncOP->coreIdx);

    pEncOP->enable_option = 0;
    pEncOP->bitstreamFormat = bitFormat;

    pEncOP->picWidth = 352;
    pEncOP->picHeight = 288;
    pEncOP->MESearchRange = 3;
    pEncOP->bitRate = 0;
    pEncOP->rcInitDelay = 0;
    pEncOP->meBlkMode = 0;
    pEncOP->frameSkipDisable = 1;
    pEncOP->gopSize = 30;

    pEncOP->sliceMode.sliceMode = 0;
    pEncOP->sliceMode.sliceSizeMode = 0;
    pEncOP->sliceMode.sliceSize = 0;
    pEncOP->intraRefreshNum = 0;
    pEncOP->rcIntraQp = -1;
    pEncOP->userQpMax = -1;
    pEncOP->userGamma = (uint32)(0.75 * 32768);
    pEncOP->rcIntervalMode = 1;
    pEncOP->mbInterval = 0;

    pEncOP->MEUseZeroPmv = 0;

    pEncOP->intraCostWeight = 400;

    pEncOP->EncStdParam.waveParam.scalingListEnable = 0;
    pEncOP->EncStdParam.waveParam.customLambdaEnable = 0;

    pEncOP->lineBufIntEnFlag = 1;
    pEncOP->subFrameSyncEnable = 0;
    pEncOP->subFrameSyncMode = 0;

    pEncOP->inPlaceBufferMode = INPLACE_MODE_SHORTTERM;

    pEncOP->bitrateChangePosition = 80;
    pEncOP->s8IQpDelta = 0;
    pEncOP->u32IFrmSizeThr = 0;
    pEncOP->u32PFrmSizeThr = 0;
    pEncOP->u32MaxIFrmSize = 0;
    pEncOP->u32MaxPFrmSize = 0;
    pEncOP->u32MaxIPProp = 0;
    pEncOP->u32MinStillPercent = 25;
    pEncOP->u32MotionSensitivity = 100;
    pEncOP->u8MotionResponseLevel = 5;
    pEncOP->u8MdDownSpeedRatio = 0;
    pEncOP->u8StillBitrateCompensate = 0;
    pEncOP->u8GradientLevel = 0;

    if (bitFormat == STD_HEVC || (bitFormat == STD_AVC && productId == PRODUCT_ID_521))
    {
        EncWaveParam *param = &pEncOP->EncStdParam.waveParam;
        int32 i;

        param->profile = (bitFormat == STD_HEVC) ? 1 : 2;

        param->level = 0;
        param->tier = 0;
        param->internalBitDepth = 8;
        pEncOP->srcBitDepth = 8;

        param->losslessEnable = 0;
        param->constIntraPredFlag = 0;
        param->useLongTerm = 0;

        param->decodingRefreshType = 2;
        param->intraQP = 32;
        param->intraPeriod = 30;

        param->pframeQP = 32;
        param->confWinTop = 0;
        param->confWinBot = 0;
        param->confWinLeft = 0;
        param->confWinRight = 0;

        param->independSliceMode = 0;
        param->independSliceModeArg = 0;

        param->dependSliceMode = 0;
        param->dependSliceModeArg = 0;

        param->intraRefreshMode = 0;
        param->intraRefreshArg = 0;
        param->useRecommendEncParam = 0;

        param->cuSizeMode = 7;
        param->tmvpEnable = 1;
        param->wppEnable = 0;
        param->maxNumMerge = 2;

        param->disableDeblk = 0;
        param->lfCrossSliceBoundaryEnable = 1;
        param->betaOffsetDiv2 = 0;
        param->tcOffsetDiv2 = 0;
        param->skipIntraTrans = 1;
        param->saoEnable = 1;
        param->intraNxNEnable = 1;

        pEncOP->rcEnable = 0;
        pEncOP->rcMode = RC_MODE_INVALID;
        pEncOP->frameRateInfo = 0;
        pEncOP->vbvBufferSize = 1000;

        param->roiEnable = 1;

        param->bitAllocMode = 0;
        for (i = 0; i < 8; i++)
            param->fixedBitRatio[i] = 1;
        param->cuLevelRCEnable = 1;
        param->hvsQPEnable = 1;
        param->hvsQpScale = 2;

        param->minQpI = 12;
        param->maxQpI = 48;
        param->minQpP = 12;
        param->maxQpP = 48;
        param->minQpB = 12;
        param->maxQpB = 48;
        param->maxDeltaQp = 10;

        ResetgopParameter(pEncOP);

        param->timeScale = 0;
        param->numTicksPocDiffOne = 0;
        param->numUnitsInTick = 0;

        param->chromaCbQpOffset = 0;
        param->chromaCrQpOffset = 0;
        param->initialRcQp = 63;

        param->nrYEnable = 0;
        param->nrCbEnable = 0;
        param->nrCrEnable = 0;
        param->nrNoiseEstEnable = 1;
        param->nrNoiseSigmaY = 0;
        param->nrNoiseSigmaCb = 0;
        param->nrNoiseSigmaCr = 0;
        param->nrIntraWeightY = 7;
        param->nrIntraWeightCb = 7;
        param->nrIntraWeightCr = 7;
        param->nrInterWeightY = 4;
        param->nrInterWeightCb = 4;
        param->nrInterWeightCr = 4;

        param->monochromeEnable = 0;
        param->strongIntraSmoothEnable = 1;

        param->weightPredEnable = 0;
        param->bgDetectEnable = 0;
        param->bgThrDiff = 8;
        param->bgThrMeanDiff = 1;
        param->bgLambdaQp = 32;
        param->bgDeltaQp = 3;

        param->customLambdaEnable = 0;
        param->customMDEnable = 0;
        param->pu04DeltaRate = 0;
        param->pu08DeltaRate = 0;
        param->pu16DeltaRate = 0;
        param->pu32DeltaRate = 0;
        param->pu04IntraPlanarDeltaRate = 0;
        param->pu04IntraDcDeltaRate = 0;
        param->pu04IntraAngleDeltaRate = 0;
        param->pu08IntraPlanarDeltaRate = 0;
        param->pu08IntraDcDeltaRate = 0;
        param->pu08IntraAngleDeltaRate = 0;
        param->pu16IntraPlanarDeltaRate = 0;
        param->pu16IntraDcDeltaRate = 0;
        param->pu16IntraAngleDeltaRate = 0;
        param->pu32IntraPlanarDeltaRate = 0;
        param->pu32IntraDcDeltaRate = 0;
        param->pu32IntraAngleDeltaRate = 0;
        param->cu08IntraDeltaRate = 0;
        param->cu08InterDeltaRate = 0;
        param->cu08MergeDeltaRate = 0;
        param->cu16IntraDeltaRate = 0;
        param->cu16InterDeltaRate = 0;
        param->cu16MergeDeltaRate = 0;
        param->cu32IntraDeltaRate = param->customMDEnable;
        param->cu32InterDeltaRate = param->customMDEnable;
        param->cu32MergeDeltaRate = param->customMDEnable;
        param->coefClearDisable = 0;

        param->rdoSkip = 1;
        param->lambdaScalingEnable = 1;

        param->transform8x8Enable = 1;
        param->avcSliceMode = 0;
        param->avcSliceArg = 0;
        param->intraMbRefreshMode = 0;
        param->intraMbRefreshArg = 1;
        param->mbLevelRcEnable = 1;
        param->entropyCodingMode = 1;
    }
    else
    {
        VEN_ERR("Invalid codec standard mode: bitFormat(%d) \n", bitFormat);
        return -1;
    }

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst, MHAL_VENC_ModeType_e eCodecType)
{
    struct MhalVencDev_t *pDev = (struct MhalVencDev_t *)hDev;
    RetType eResult;
    MHAL_ErrCode_e eRet = 0;
    MhalVencCtx *pCtx;
    EncOpenInfo *pEncOP;
    FrameBuffer_t *pSourceFrame;

    VEN_DBG("[%s %d] >>>\n", __FUNCTION__, 2277);

    if (pDev == NULL)
        return E_MHAL_ERR_NULL_PTR;
    if (!pDev->b_vpuInit)
    {
        VEN_ERR("Please call CREATE_DEVICE first!!! (b_vpuInit=%d).\n", __FUNCTION__, 2281, pDev->b_vpuInit);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    ven_mem_allc_release_cnt++;
    pCtx = CamOsMemCalloc(1, sizeof(MhalVencCtx));
    ven_mem_allc_release_cnt++;
    pEncOP = CamOsMemCalloc(1, sizeof(EncOpenInfo));
    ven_mem_allc_release_cnt++;
    pSourceFrame = CamOsMemCalloc(1, sizeof(FrameBuffer_t));
    if (pEncOP == NULL || pCtx == NULL || pSourceFrame == NULL)
    {
        VEN_ERR("memory alloc fail \n");
        eRet = E_MHAL_ERR_NOBUF;
        goto CREATE_INSTANCE_FREE;
    }

    memset(pCtx, 0, sizeof(MhalVencCtx));
    memset(pEncOP, 0, sizeof(EncOpenInfo));
    memset(pSourceFrame, 0, sizeof(FrameBuffer_t));

    eResult = Vpu_GetCodecInstance(&pCtx->pHandle);
    if (eResult != RETCODE_SUCCESS)
    {
        VEN_ERR("[%s %d] <<< Vpu_GetCodecInstanceIdx fail\n", __FUNCTION__, 2300);
        goto CREATE_INSTANCE_FREE;
    }

    pCtx->pHandle->CodecInfo->encInfo.openInfo = pEncOP;
    pCtx->pOpenInfo = pEncOP;
    pCtx->state = ENCODER_STATE_NULL;
    pCtx->encParam.sourceFrame = pSourceFrame;
    pCtx->pWaveParam = &pEncOP->EncStdParam.waveParam;

    pEncOP->coreIdx = 0;
    SetEncOpenParamDefault(pEncOP, (eCodecType == E_MHAL_VENC_MOD_TYPE_264E) ? STD_AVC : STD_HEVC);
    pCtx->intraPeriod = pEncOP->EncStdParam.waveParam.intraPeriod;

    if (CamOsChipRevision() == 2)
        pCtx->encParam.lowlantencyen = 1;
    else
        pCtx->encParam.lowlantencyen = 0;
    pCtx->recRefRingEnable = 1;
    pCtx->encParam.vcpuHostLowLatencyEn = 0;
    if (!pCtx->encParam.lowlantencyen && (g_VencHwRingBlockOpt.vlc_block_en || g_VencHwRingBlockOpt.vlc_ring_en
        || g_VencHwRingBlockOpt.cinfo_block_en || g_VencHwRingBlockOpt.cinfo_ring_en))
        VEN_ERR("close lowlatency mode, so need to close ring and block feature. vlc block:%d, vlc ring:%d, cinfo block:%d, cinfo ring:%d\n",
                g_VencHwRingBlockOpt.vlc_block_en, g_VencHwRingBlockOpt.vlc_ring_en, g_VencHwRingBlockOpt.cinfo_block_en, g_VencHwRingBlockOpt.cinfo_ring_en);

    {
        VpuAttr productInfo;

        eResult = VPU_GetProductInfo(pEncOP->coreIdx, &productInfo);
        if (eResult != RETCODE_SUCCESS)
        {
            VEN_INFO("<%s:%d> Failed to PrintVpuProductInfo(), result=%d.\n", __FUNCTION__, 2339, eResult);
            eRet = E_MHAL_ERR_ILLEGAL_PARAM;
            goto CREATE_INSTANCE_FREE;
        }

        pCtx->cyclePerTick = 32768;
        if (productInfo.supportNewTimer == 1)
            pCtx->cyclePerTick = 256;
    }

    pCtx->frameIdx = 0;
    pCtx->fbCount.reconFbNum = 0;
    pCtx->fbCount.srcFbNum = 0;

    pCtx->pOpenInfo->bitstreamBuffer = 0;
    pCtx->pOpenInfo->bitstreamBufferSize = 0;
    *phInst = pCtx;
    pCtx->pDevHandle = pDev;
    g_sstar_v2_venc_dev->inst_cnt++;
    pCtx->pDevHandle->p_mctx[pCtx->u8CtxId] = pCtx;
    pCtx->state = ENCODER_STATE_READY;

    initSeiInfo(pCtx, pCtx->pOpenInfo->bitstreamFormat);
    pCtx->pOpenInfo->encodeVuiRbsp = 1;
    initVuiInfo(pCtx);

    return eRet;

CREATE_INSTANCE_FREE:
    if (pSourceFrame)
        VEN_MEM_FREE(pSourceFrame);
    if (pEncOP)
        VEN_MEM_FREE(pEncOP);
    if (pCtx)
        VEN_MEM_FREE(pCtx);

    VEN_ERR("[%s %d] <<< CreateInstance fail\n", __FUNCTION__, 2369);
    return eRet;
}




MS_S32 MHAL_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE hInst)
{
    if (3 < ven_log_filters[10].log_level)
    {
        CamOsPrintf("[ven-d][%s] [%s %d] >>>\n",ven_log_filters[10].tag_str, __FUNCTION__,0x949);
    }
    MHAL_VENC_Wrapper_SetParam(hInst,0x80030005,NULL);
    *(u32 *)(*(int *)((int)hInst + 4) + (*(u8 *)((int)hInst + 0x4ad) + 2) * 4) = 0;
    *(u32 *)((int)hInst + 400) = 0;
    Vpu_ReleaseCodecInstance(hInst);
    if (*(void **)((int)hInst + 0x1e0) != NULL)
    {
        CamOsMemRelease(*(void **)((int)hInst + 0x1e0));
        *(u32 *)((int)hInst + 0x1e0) = 0;
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
    }
    if (*(void **)((int)hInst + 8) != NULL)
    {
        CamOsMemRelease(*(void **)((int)hInst + 8));
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        *(u32 *)((int)hInst + 8) = 0;
    }
    if (hInst != (MHAL_VENC_INST_HANDLE)0x0)
    {
        CamOsMemRelease(hInst);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
    }
    g_sstar_v2_venc_dev->inst_cnt = g_sstar_v2_venc_dev->inst_cnt + -1;
    return 0;
}

static inline int calculateVuiTimingInfo(MhalVencCtx *pCtx)
{
    EncOpenInfo *pstOpenInfo = pCtx->pOpenInfo;
    MS_U32 frame_rate_num = pstOpenInfo->frameRateInfo & 0xff;
    MS_U32 frame_rate_den = (pstOpenInfo->frameRateInfo >> 16) + 1;

    if (pstOpenInfo->bitstreamFormat == STD_AVC)
    {
        h264_vui_t *pvui = &pCtx->stAvcVuiInfo;

        if (pvui->st_timing_info.b_timing_info_pres)
        {
            if (pvui->st_timing_info.i_time_scale == 0
                || pvui->st_timing_info.i_time_scale
                       != pvui->st_timing_info.i_num_units_in_tick * frame_rate_num * 2 / frame_rate_den)
            {
                pvui->st_timing_info.i_num_units_in_tick = 1001;
                pvui->st_timing_info.i_time_scale = 2002 * frame_rate_num / frame_rate_den;
                return 1;
            }
        }
    }
    else if (pstOpenInfo->bitstreamFormat == STD_HEVC)
    {
        h265_vui_t *pvui = &pCtx->stHevcVuiInfo;

        if (pvui->st_timing_info.b_timing_info_pres)
        {
            if (pvui->st_timing_info.i_time_scale == 0
                || pvui->st_timing_info.i_time_scale
                       != pvui->st_timing_info.i_num_units_in_tick * frame_rate_num / frame_rate_den)
            {
                pvui->st_timing_info.i_num_units_in_tick = 1001;
                pvui->st_timing_info.i_time_scale = 1001 * frame_rate_num / frame_rate_den;
                return 1;
            }
        }
    }

    return 0;
}

static inline void ResetCtxConfig(MhalVencCtx *pCtx)
{
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    EncOpenInfo *pstOpenPara = pCtx->pOpenInfo;

    phostEncConfig->roi_enable = 0;
    phostEncConfig->bgSkip = 0;
    phostEncConfig->bgFps.i_src_frame_rate = 0;
    phostEncConfig->bgFps.i_dst_frame_rate = 0;
    memset(phostEncConfig->roiIndex, 0, sizeof(phostEncConfig->roiIndex));
    pCtx->encParam.customMapOpt.roiAvgQp = 0;
    pCtx->encParam.customMapOpt.addrCustomMap = 0;

    pstOpenPara->encodeVuiRbsp = 1;
    memset(&phostEncConfig->vbVuiBuf, 0, sizeof(vpuBuffer_t));
    memset(&phostEncConfig->vbSeiMessageBuf, 0, sizeof(vpuBuffer_t));
    memset(&phostEncConfig->vbInstCommonBuf, 0, sizeof(vpuBuffer_t));

    phostEncConfig->p_usr_data = NULL;
    phostEncConfig->i_usr_size = 0;
    phostEncConfig->i_usr_total_size = 0;

    pstOpenPara->enable_option &= ~0x20;
}

static inline int32 SetShmParam(MhalVencCtx *pCtx)
{
    EncOpenInfo *pstOpenPara = pCtx->pOpenInfo;

    if (pCtx->pshm_inst_info)
    {
        pCtx->pshm_inst_info->in_param.minqp_scaling =
            (pstOpenPara->bitstreamFormat == STD_HEVC) ? g_mheMinqpScaling : g_mfeMinqpScaling;
        pCtx->pshm_inst_info->in_param.rc_scene_recover = RC_SCENE_RECOVER_PATCH;
        pCtx->pshm_inst_info->in_param.bChangeRcForceI = CHANGE_RC_MODEL_FORCE_I;
        if (pCtx->pFlushCacheCb)
            pCtx->pFlushCacheCb(pCtx->pshm_inst_info, sizeof(shm_inst_t));
        else
            CamOsMemFlush(pCtx->pshm_inst_info, sizeof(shm_inst_t));
    }
    else
    {
        VEN_ERR("%s fail", __func__);
    }

    return 0;
}

static inline ENC_INT_STATUS HandlingInterruptFlag(MhalVencCtx *ctx)
{
    CamOsMsSleep(100);

    return ENC_INT_STATUS_NONE;
}

static inline uint32 SetSequenceInfo(MhalVencCtx *ctx)
{
    EncHandle handle = ctx->pHandle;
    RetType ret = RETCODE_SUCCESS;
    EncInitInfo *InitParam = &ctx->InitParam;
    int TimeoutCnt = 30;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;

    if (ctx->stateDoing == 0)
    {
        do
        {
            ret = VPU_EncIssueSeqInit(handle);
        } while (ret == RETCODE_QUEUEING_FAILURE);

        if (ret != RETCODE_SUCCESS)
        {
            VEN_ERR("%s:%d Failed to VPU_EncIssueSeqInit() ret(%d)\n", __FUNCTION__, 861, ret);
            return ret;
        }
    }

    ctx->stateDoing = 1;
    CamOsGetMonotonicTime(&timer_start);

    do
    {
        CamOsUsSleep(3000);
        if ((ret = VPU_EncCompleteSeqInit(handle, InitParam)) == RETCODE_SUCCESS)
            break;
    } while (--TimeoutCnt);

    if (ret != RETCODE_SUCCESS)
    {
        VEN_ERR("%s:%d FAILED TO ENC_PIC_HDR: ret(%d), SEQERR(%08x)\n", __FUNCTION__, 900, ret,
                InitParam->seqInitErrReason);
        return ret;
    }

    CamOsGetMonotonicTime(&timer);
    VEN_DBG("Time:%lld cnt:%d\n", _VencTimespecDiffNs(&timer_start, &timer) / 1000, TimeoutCnt);

    ctx->fbCount.reconFbNum = InitParam->minFrameBufferCount;
    VEN_INFO("[ENCODER] Required  reconFbCount=%d, srcFbCount=%d, %dx%d\n", InitParam->minFrameBufferCount,
             ctx->fbCount.srcFbNum, ctx->pOpenInfo->picWidth, ctx->pOpenInfo->picHeight);

    return 0;
}

static inline int MHAL_VENC_AllocWorkBuf(MhalVencCtx *pCtx)
{
    CodecInst *pInstance = pCtx->pHandle;
    MhalVencDev *pDev = pCtx->pDevHandle;
    EncInfo *pEncInfo = &pInstance->CodecInfo->encInfo;
    char szBufName[64] = {0};

    pCtx->stMiuProtectBuf.size = 0x31000;
    pCtx->stMiuProtectBuf.phys_addr = 0;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%s_%d", "venc_work", "venc_task", pCtx->u8CtxId);
    if (pDev->bMiuProtectHeapValid
        && !_codec3_allocate_MMA_alloc(NULL, &pCtx->stMiuProtectBuf, pDev->u8MMAHeapName, szBufName, 1))
    {
        pEncInfo->vbWork.size = 0x21000;
        pEncInfo->vbWork.phys_addr = pCtx->stMiuProtectBuf.phys_addr;
        pEncInfo->vbWork.base = pCtx->stMiuProtectBuf.base;
        pEncInfo->vbWork.virt_addr = pCtx->stMiuProtectBuf.virt_addr;
        VEN_INFO("%s:%d stMiuProtectBuf addr=%x, VA=0x%x,size=0x%x.\n", __FUNCTION__, 1595,
                 pCtx->stMiuProtectBuf.phys_addr, pCtx->stMiuProtectBuf.virt_addr, pCtx->stMiuProtectBuf.size);
        if (pEncInfo->vbWork.size)
        {
            memset((void *)pEncInfo->vbWork.virt_addr, 0, pEncInfo->vbWork.size);
            g_VencMMACB.Flush((void *)pEncInfo->vbWork.virt_addr, pEncInfo->vbWork.size);
        }
        pCtx->pshm_inst_info = (shm_inst_t *)(pEncInfo->vbWork.virt_addr + 0x20000);
        pCtx->bMiuProtectBufFlag = 1;
    }
    else
    {
        VEN_INFO("%s:%d bMiuProtectHeapValid=%d MHAL_VENC_AllocMiuProtectHeap return no mem.\n", __FUNCTION__, 1602,
                 pDev->bMiuProtectHeapValid);
        pCtx->stMiuProtectBuf.phys_addr = -1;
        pCtx->stMiuProtectBuf.virt_addr = 0;
        pCtx->stMiuProtectBuf.base = 0;
        pCtx->bMiuProtectBufFlag = 0;

        if (pInstance->productId == PRODUCT_ID_521)
            pEncInfo->vbWork.size = 0x21000;

        CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "venc_work", pCtx->u8CtxId);
        if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbWork, szBufName) < 0)
        {
            VEN_ERR("alloc %s memory failed\n", "venc_work");
            pEncInfo->vbWork.phys_addr = 0;
            pEncInfo->vbWork.size = 0;
            pEncInfo->vbWork.base = 0;
            pEncInfo->vbWork.virt_addr = 0;
            return -1;
        }
        codec3_clear_memory(pInstance->coreIdx, pEncInfo->vbWork.phys_addr, pEncInfo->vbWork.size, 0, 1);
        pCtx->pshm_inst_info = (shm_inst_t *)(pEncInfo->vbWork.virt_addr + 0x20000);
    }

    return 0;
}

static inline int MHAL_VENC_AllocMemory(MhalVencCtx *pCtx)
{
    CodecInst *pInstance = pCtx->pHandle;
    EncInfo *pEncInfo = &pInstance->CodecInfo->encInfo;
    EncOpenInfo *pOpenParam = pEncInfo->openInfo;
    int i;
    int frameBufNum = pCtx->InitParam.minFrameBufferCount;
    EncOpenInfo *pstOpenPara = pCtx->pOpenInfo;
    vpuBuffer_t stReconBuf;
    uint32 reconFbStride = VPU_ALIGN32(pstOpenPara->picWidth);
    uint32 reconFbHeight = VPU_ALIGN16(pstOpenPara->picHeight + (pOpenParam->inPlaceBufferMode ? 160 : 0));
    uint32 bufWidth = VPU_ALIGN8(pOpenParam->picWidth);
    uint32 bufHeight = VPU_ALIGN8(pOpenParam->picHeight);
    uint32 mvColSize;
    uint32 fbcYTblSize = WAVE5_FBC_LUMA_TABLE_SIZE(bufWidth, bufHeight);
    uint32 fbcCTblSize = WAVE5_FBC_CHROMA_TABLE_SIZE(bufWidth, bufHeight);
    uint32 subSampledSize;
    uint32 count = pCtx->fbCount.reconFbNum;
    char szBufName[32] = {0};

    if (pstOpenPara->inPlaceBufferMode)
    {
        if (pstOpenPara->inPlaceBufferMode + 1 < frameBufNum)
            VEN_WRN("inplace mode %d is more than 1 smaller than minFrameBufferCount %d\n",
                    pstOpenPara->inPlaceBufferMode, frameBufNum);

        frameBufNum = pCtx->InitParam.minFrameBufferCount - 1;
    }

    memset(pCtx->stReconFb, 0, sizeof(pCtx->stReconFb));
    for (i = 0; i < frameBufNum; i++)
    {
        stReconBuf.size = reconFbStride * reconFbHeight * 3 / 2;
        if (pstOpenPara->inPlaceBufferMode && (pCtx->pOpenInfo->picWidth % 32 > 0)
            && (pCtx->pOpenInfo->picWidth % 32 <= 16))
        {
            pOpenParam->reservedBufSize = reconFbStride * 4;
            stReconBuf.size += pOpenParam->reservedBufSize;
        }
        else
        {
            pOpenParam->reservedBufSize = 0;
        }
        CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "venc_rec", pCtx->u8CtxId, i);
        if (codec3_allocate_dma_memory(pCtx, pCtx->pOpenInfo->coreIdx, &stReconBuf, szBufName))
        {
            int j;

            for (j = 0; j < frameBufNum; j++)
            {
                if (pCtx->stReconFb[j].bufY)
                {
                    stReconBuf.phys_addr = pCtx->stReconFb[j].bufY;
                    stReconBuf.size = pCtx->stReconFb[j].size;
                    codec3_free_dma_memory(pCtx, pCtx->pOpenInfo->coreIdx, &stReconBuf);
                }
            }
            memset(pCtx->stReconFb, 0, sizeof(pCtx->stReconFb));
            VEN_ERR("stReconBuf.size: 0x%x.\n", stReconBuf.size);
            return -1;
        }
        pCtx->stReconFb[i].bufY = stReconBuf.phys_addr;
        pCtx->stReconFb[i].bufCb = (PhyAddr)-1;
        pCtx->stReconFb[i].bufCr = (PhyAddr)-1;
        pCtx->stReconFb[i].size = stReconBuf.size;
        pCtx->stReconFb[i].updateFbInfo = TRUE;
    }

    if ((pEncInfo->rotatAngle != 0 || pEncInfo->mirrorDirectInfo != 0)
        && !(pEncInfo->rotatAngle == 180 && pEncInfo->mirrorDirectInfo == MIRDIR_HOR_VER))
    {
        bufWidth = VPU_ALIGN32(pOpenParam->picWidth);
        bufHeight = VPU_ALIGN32(pOpenParam->picHeight);
    }

    if (pEncInfo->rotatAngle == 90 || pEncInfo->rotatAngle == 270)
    {
        bufWidth = VPU_ALIGN32(pOpenParam->picHeight);
        bufHeight = VPU_ALIGN32(pOpenParam->picWidth);
    }

    if (pInstance->codecMode == W_HEVC_ENC)
    {
        mvColSize = WAVE5_ENC_HEVC_MVCOL_BUF_SIZE(bufWidth, bufHeight);
        mvColSize = VPU_ALIGN16(mvColSize);
        pEncInfo->vpuBufMV.phys_addr = 0;
        pEncInfo->vpuBufMV.size = ((mvColSize * count + 4095) & ~4095) + 4096;
    }
    else if (pInstance->codecMode == W_AVC_ENC)
    {
        mvColSize = WAVE5_ENC_AVC_MVCOL_BUF_SIZE(bufWidth, bufHeight);
        pEncInfo->vpuBufMV.phys_addr = 0;
        pEncInfo->vpuBufMV.size = ((mvColSize * count + 4095) & ~4095) + 4096;
    }

    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "venc_mv", pCtx->u8CtxId);
    if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufMV, szBufName) < 0)
    {
        VEN_ERR("alloc %s memory failed\n", "venc_mv");
        pEncInfo->vpuBufMV.phys_addr = 0;
        pEncInfo->vpuBufMV.size = 0;
        pEncInfo->vpuBufMV.base = 0;
        pEncInfo->vpuBufMV.virt_addr = 0;
        return -1;
    }

    pEncInfo->vpuBufFbcYTbl.phys_addr = 0;
    pEncInfo->vpuBufFbcYTbl.size = ((fbcYTblSize * count + 4095) & ~4095) + 4096;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "venc_fbcty", pCtx->u8CtxId);
    if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufFbcYTbl, szBufName) < 0)
    {
        VEN_ERR("alloc %s memory failed\n", "venc_fbcty");
        pEncInfo->vpuBufFbcYTbl.phys_addr = 0;
        pEncInfo->vpuBufFbcYTbl.size = 0;
        pEncInfo->vpuBufFbcYTbl.base = 0;
        pEncInfo->vpuBufFbcYTbl.virt_addr = 0;
        return -1;
    }

    pEncInfo->vpuBufFbcCTbl.phys_addr = 0;
    pEncInfo->vpuBufFbcCTbl.size = ((fbcCTblSize * count + 4095) & ~4095) + 4096;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "venc_fbctc", pCtx->u8CtxId);
    if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufFbcCTbl, szBufName) < 0)
    {
        VEN_ERR("alloc %s memory failed\n", "venc_fbctc");
        pEncInfo->vpuBufFbcCTbl.phys_addr = 0;
        pEncInfo->vpuBufFbcCTbl.size = 0;
        pEncInfo->vpuBufFbcCTbl.base = 0;
        pEncInfo->vpuBufFbcCTbl.virt_addr = 0;
        return -1;
    }

    if (pOpenParam->bitstreamFormat == STD_AVC)
        subSampledSize = WAVE5_AVC_SUBSAMPLED_ONE_SIZE(bufWidth, bufHeight);
    else
        subSampledSize = WAVE5_SUBSAMPLED_ONE_SIZE(bufWidth, bufHeight);

    pEncInfo->vbSubSamBuf.size = ((subSampledSize * count + 4095) & ~4095) + 4096;
    pEncInfo->vbSubSamBuf.phys_addr = 0;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "venc_rdo", pCtx->u8CtxId);
    if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbSubSamBuf, szBufName) < 0)
    {
        VEN_ERR("alloc %s memory failed\n", "venc_fbctc");
        pEncInfo->vbSubSamBuf.phys_addr = 0;
        pEncInfo->vbSubSamBuf.size = 0;
        pEncInfo->vbSubSamBuf.base = 0;
        pEncInfo->vbSubSamBuf.virt_addr = 0;
        return -1;
    }

    pEncInfo->vbTask.size = pEncInfo->vlcBufSize * 3 + pEncInfo->paramBufSize * 4;
    pEncInfo->vbTask.phys_addr = 0;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "venc_task", pCtx->u8CtxId);

    if (pCtx->bMiuProtectBufFlag && pCtx->stMiuProtectBuf.size >= pEncInfo->vbWork.size + pEncInfo->vbTask.size)
    {
        pEncInfo->vbTask.phys_addr = pCtx->stMiuProtectBuf.phys_addr + pEncInfo->vbWork.size;
        pEncInfo->vbTask.base = pCtx->stMiuProtectBuf.base + pEncInfo->vbWork.size;
        pEncInfo->vbTask.virt_addr = pCtx->stMiuProtectBuf.virt_addr + pEncInfo->vbWork.size;
        pCtx->bMiuProtectTaskBufFlag = 1;
        VEN_INFO("%s:%d pEncInfo->vbTask addr=%x, VA=0x%x,size=0x%x.\n", __FUNCTION__, 1778,
                 pEncInfo->vbTask.phys_addr, pEncInfo->vbTask.virt_addr, pEncInfo->vbTask.size);
    }
    else
    {
        if (pCtx->bMiuProtectBufFlag)
            VEN_WRN("%s:%d miu protect buffer allocated but is not enough, need modify config of venc3.0 driver!!!!!",
                    __FUNCTION__, 1782);

        pCtx->bMiuProtectTaskBufFlag = 0;
        if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbTask, szBufName) < 0)
        {
            VEN_ERR("alloc %s memory failed\n", "venc_task");
            pEncInfo->vbTask.phys_addr = 0;
            pEncInfo->vbTask.size = 0;
            pEncInfo->vbTask.base = 0;
            pEncInfo->vbTask.virt_addr = 0;
            return -1;
        }
    }

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    RetType eResult = RETCODE_SUCCESS;
    MHAL_ErrCode_e eError = 0;
    EncOpenInfo *pstOpenPara = NULL;
    EncWaveParam *pWaveParam = NULL;
    HostEncConfig *phostEncConfig = NULL;

    if (pCtx == NULL || pCtx->pOpenInfo == NULL)
    {
        VEN_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __func__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state == ENCODER_STATE_NULL)
    {
        VEN_WRN("%s:%d SetParam/StreamOn/Off state:%d invalid\n", __FUNCTION__, 2416, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstOpenPara = pCtx->pOpenInfo;
    pWaveParam = &pstOpenPara->EncStdParam.waveParam;
    phostEncConfig = &pCtx->hostEncConfig;

    switch (eType)
    {
        case E_MHAL_VENC_IDX_STREAM_ON:
        {
            CodecInst *pInstance;
            EncInfo *pEncInfo;
            uint32 reconFbStride = VPU_ALIGN32(pCtx->pOpenInfo->picWidth);
            uint32 reconFbHeight =
                VPU_ALIGN16(pCtx->pOpenInfo->picHeight + (pstOpenPara->inPlaceBufferMode ? 160 : 0));

            pInstance = pCtx->pHandle;
            pEncInfo = &pInstance->CodecInfo->encInfo;
            memset(pEncInfo, 0, sizeof(EncInfo));
            pEncInfo->openInfo = pCtx->pOpenInfo;


            if (MHAL_VENC_AllocWorkBuf(pCtx))
            {
                eError = E_MHAL_ERR_NOMEM;
                break;
            }
            if (pCtx->state > ENCODER_STATE_READY)
            {
                VEN_ERR("%s:%d _CtxStreamOn state:%d invalid\n", __FUNCTION__, 2447, pCtx->state);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            SetShmParam(pCtx);

            eResult = VPU_EncOpen(pCtx);
            if (eResult != RETCODE_SUCCESS)
            {
                VEN_ERR("VPU_EncOpen failed Error code is 0x%x \n", eResult);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            VPU_EncGiveCommand(pCtx->pHandle, SET_SEC_AXI, &phostEncConfig->secAxiUse);
            VPU_EncGiveCommand(pCtx->pHandle, SET_CYCLE_PER_TICK, &pCtx->cyclePerTick);

            pCtx->subFrameSyncCfg.subFrameSyncOn = 0;

            pCtx->state = ENCODER_STATE_OPEN;
            pCtx->eStatus = CODEC_STATE_IDLE;

            if (SetSequenceInfo(pCtx))
            {
                VEN_ERR("SetSequenceInfo failed\n");
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pCtx->stateDoing = 0;
            pCtx->state = ENCODER_STATE_INIT_SEQ;

            if (pCtx->InitParam.minFrameBufferCount > 5)
            {
                VEN_ERR("_CtxStreamOn minFrameBufferCount(%d) is over %d.\n", pCtx->InitParam.minFrameBufferCount, 5);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (MHAL_VENC_AllocMemory(pCtx))
            {
                eError = E_MHAL_ERR_NOMEM;
                break;
            }

            {
                FrameBuffer_t *pReconFb = pCtx->stReconFb;

                pEncInfo->frmAllocateExt = 0;

                eResult = VPU_EncRegisterFrameBuffer(pCtx, pCtx->pHandle, pReconFb, pCtx->fbCount.reconFbNum,
                                                     reconFbStride, reconFbHeight, COMPRESSED_FRAME_MAP);
                if (eResult != RETCODE_SUCCESS)
                {
                    VEN_ERR("%s:%d Failed to VPU_EncRegisterFrameBuffer(%d)\n", __FUNCTION__, 2501, eResult);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }
            }

            pCtx->state = ENCODER_STATE_REGISTER_FB;

            allocInstCommonInfo(pCtx, pstOpenPara->bitstreamFormat);
            if (pstOpenPara->encodeVuiRbsp == 1 && !(pstOpenPara->enable_option & 0x20))
            {
                if (copyVuiInfo(pCtx))
                {
                    pstOpenPara->encodeVuiRbsp = 0;
                }
            }

            pCtx->state = ENCODER_STATE_STREAM_ON;
        }
        break;

        case E_MHAL_VENC_IDX_STREAM_OFF:
        {
            int j;
            vpuBuffer_t stReconBuf;
            ENC_INT_STATUS eIntStatus;

            VEN_DBG("[%s %d] >>>\n", __FUNCTION__, 2521);

            if (pCtx->state == ENCODER_STATE_READY)
                break;

            pCtx->state = ENCODER_STATE_OPEN;
            pCtx->eStatus = CODEC_STATE_IDLE;
            while (VPU_EncClose(pCtx, pCtx->pHandle) == RETCODE_VPU_STILL_RUNNING)
            {
                EncOutputInfo outputInfo;

                eIntStatus = HandlingInterruptFlag(pCtx);
                VEN_INFO("VPU_EncClose() : CLEAR REMAIN INTERRUPT\n");
                VPU_EncGetOutputInfo(pCtx->pHandle, &outputInfo);
            }

            for (j = 0; j < pCtx->InitParam.minFrameBufferCount; j++)
            {
                if (pCtx->stReconFb[j].bufY)
                {
                    stReconBuf.phys_addr = pCtx->stReconFb[j].bufY;
                    stReconBuf.size = pCtx->stReconFb[j].size;
                    codec3_free_dma_memory(pCtx, pCtx->pOpenInfo->coreIdx, &stReconBuf);
                }
            }

            if (phostEncConfig->vbInstCommonBuf.phys_addr && phostEncConfig->vbInstCommonBuf.virt_addr)
            {
                _codec3_allocate_MMA_free(pCtx, &phostEncConfig->vbInstCommonBuf);
                VEN_DBG("[%s %d] free vbVuiBuf\n", __FUNCTION__, 2561);
            }

            ResetCtxConfig(pCtx);
            pCtx->frameIdx = 0;
            pCtx->state = ENCODER_STATE_READY;
        }
        break;

        case E_MHAL_VENC_264_RESOLUTION:
        case E_MHAL_VENC_265_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pVEncRes = (MHAL_VENC_Resoluton_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncRes, MHAL_VENC_Resoluton_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncRes->u32Width > g_VencMaxSupportRes.Width
                || pVEncRes->u32Width * pVEncRes->u32Height
                       > g_VencMaxSupportRes.Width * g_VencMaxSupportRes.Height)
            {
                VEN_ERR("[%s %d] width(%u) height(%u) out of range\n", __FUNCTION__, 2583, pVEncRes->u32Width,
                        pVEncRes->u32Height, g_VencMaxSupportRes.Width,
                        g_VencMaxSupportRes.Height);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if ((pVEncRes->u32Width & 0x7) || (pVEncRes->u32Height & 0x1))
            {
                VEN_ERR("[%s %d] width(%u) 8 Align height(%u) 2 align\n", __FUNCTION__, 2588, pVEncRes->u32Width,
                        pVEncRes->u32Height);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncRes->u32Width != phostEncConfig->resolution_w || pVEncRes->u32Height != phostEncConfig->resolution_h
                || (phostEncConfig->crop_x == 0 && phostEncConfig->crop_y == 0
                    && pCtx->pOpenInfo->picWidth == 0 && pCtx->pOpenInfo->picHeight == 0))
            {
                phostEncConfig->crop_x = 0;
                phostEncConfig->crop_y = 0;
                pCtx->pOpenInfo->picWidth = pVEncRes->u32Width;
                pCtx->pOpenInfo->picHeight = pVEncRes->u32Height;
            }

            phostEncConfig->resolution_w = pVEncRes->u32Width;
            phostEncConfig->resolution_h = pVEncRes->u32Height;
            pCtx->u32MbsW = (eType == E_MHAL_VENC_264_RESOLUTION) ? (pstOpenPara->picWidth + 15) >> 4
                                                                  : (pstOpenPara->picWidth + 63) >> 6;
            pCtx->u32MbsH = (eType == E_MHAL_VENC_264_RESOLUTION) ? (pstOpenPara->picHeight + 15) >> 4
                                                                  : (pstOpenPara->picHeight + 63) >> 6;
            switch (pVEncRes->eFmt)
            {
                case E_MHAL_VENC_FMT_NV12:
                    pCtx->pOpenInfo->srcFormat = FORMAT_420;
                    pCtx->pOpenInfo->nv21 = 0;
                    pCtx->pOpenInfo->cbcrInterleave = 1;
                    pCtx->pOpenInfo->packedFormat = 0;
                    break;

                case E_MHAL_VENC_FMT_NV21:
                    pCtx->pOpenInfo->srcFormat = FORMAT_420;
                    pCtx->pOpenInfo->nv21 = 1;
                    pCtx->pOpenInfo->cbcrInterleave = 1;
                    pCtx->pOpenInfo->packedFormat = 0;
                    break;

                case E_MHAL_VENC_FMT_YUYV:
                    pCtx->pOpenInfo->srcFormat = FORMAT_422;
                    pCtx->pOpenInfo->nv21 = 0;
                    pCtx->pOpenInfo->cbcrInterleave = 0;
                    pCtx->pOpenInfo->packedFormat = 1;
                    break;

                case E_MHAL_VENC_FMT_YVYU:
                    pCtx->pOpenInfo->srcFormat = FORMAT_422;
                    pCtx->pOpenInfo->nv21 = 0;
                    pCtx->pOpenInfo->cbcrInterleave = 0;
                    pCtx->pOpenInfo->packedFormat = 2;
                    break;

                default:
                    pCtx->pOpenInfo->srcFormat = FORMAT_420;
                    pCtx->pOpenInfo->nv21 = 0;
                    pCtx->pOpenInfo->cbcrInterleave = 0;
                    pCtx->pOpenInfo->packedFormat = 0;
                    break;
            }

            pCtx->pOpenInfo->sourceEndian = 0;
            pCtx->pOpenInfo->cbcrOrder = 0;

            pWaveParam->confWinTop = 0;
            pWaveParam->confWinLeft = 0;
            if (pCtx->pOpenInfo->bitstreamFormat == STD_HEVC)
            {
                pWaveParam->confWinBot = VPU_ALIGN8(pCtx->pOpenInfo->picHeight) - pCtx->pOpenInfo->picHeight;
                pWaveParam->confWinRight = VPU_ALIGN8(pCtx->pOpenInfo->picWidth) - pCtx->pOpenInfo->picWidth;
            }
            else
            {
                pWaveParam->confWinBot = VPU_ALIGN16(pCtx->pOpenInfo->picHeight) - pCtx->pOpenInfo->picHeight;
                pWaveParam->confWinRight = VPU_ALIGN16(pCtx->pOpenInfo->picWidth) - pCtx->pOpenInfo->picWidth;
            }

        }
        break;

        case E_MHAL_VENC_264_CROP:
        case E_MHAL_VENC_265_CROP:
        {
            MHAL_VENC_CropCfg_t *pVEncCrop = (MHAL_VENC_CropCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncCrop, MHAL_VENC_CropCfg_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncCrop->stRect.u32W > phostEncConfig->resolution_w
                || pVEncCrop->stRect.u32H > phostEncConfig->resolution_h)
            {
                VEN_ERR("[%s %d] CropW(%d) CropH(%d) out of range(%d %d)\n", __FUNCTION__, 2676, pVEncCrop->stRect.u32W,
                        pVEncCrop->stRect.u32H, phostEncConfig->resolution_w, phostEncConfig->resolution_h);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (phostEncConfig->resolution_w < pVEncCrop->stRect.u32X + pVEncCrop->stRect.u32W
                || phostEncConfig->resolution_h < pVEncCrop->stRect.u32Y + pVEncCrop->stRect.u32H)
            {
                VEN_ERR("Crop Over Rectangle Crop(%d %d %d %d) w:%d h:%d\n",
                        pVEncCrop->stRect.u32X + pVEncCrop->stRect.u32W, pVEncCrop->stRect.u32Y + pVEncCrop->stRect.u32H,
                        phostEncConfig->resolution_w, phostEncConfig->resolution_h);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if ((pVEncCrop->stRect.u32X | pVEncCrop->stRect.u32Y) & 0xF)
            {
                VEN_ERR("Crop X:%d and Y:%d Need 16 Align\n", pVEncCrop->stRect.u32X, pVEncCrop->stRect.u32Y);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pCtx->pOpenInfo->picWidth = pVEncCrop->stRect.u32W;
            pCtx->pOpenInfo->picHeight = pVEncCrop->stRect.u32H;
            phostEncConfig->crop_x = pVEncCrop->stRect.u32X;
            phostEncConfig->crop_y = pVEncCrop->stRect.u32Y;
            pCtx->u32MbsW = (eType == E_MHAL_VENC_264_CROP) ? (pstOpenPara->picWidth + 15) >> 4
                                                            : (pstOpenPara->picWidth + 63) >> 6;
            pCtx->u32MbsH = (eType == E_MHAL_VENC_264_CROP) ? (pstOpenPara->picHeight + 15) >> 4
                                                            : (pstOpenPara->picHeight + 63) >> 6;

            pWaveParam->confWinTop = 0;
            pWaveParam->confWinLeft = 0;
            if (pCtx->pOpenInfo->bitstreamFormat == STD_HEVC)
            {
                pWaveParam->confWinBot = VPU_ALIGN8(pCtx->pOpenInfo->picHeight) - pCtx->pOpenInfo->picHeight;
                pWaveParam->confWinRight = VPU_ALIGN8(pCtx->pOpenInfo->picWidth) - pCtx->pOpenInfo->picWidth;
            }
            else
            {
                pWaveParam->confWinBot = VPU_ALIGN16(pCtx->pOpenInfo->picHeight) - pCtx->pOpenInfo->picHeight;
                pWaveParam->confWinRight = VPU_ALIGN16(pCtx->pOpenInfo->picWidth) - pCtx->pOpenInfo->picWidth;
            }

        }
        break;

        case E_MHAL_VENC_264_REF:
        case E_MHAL_VENC_265_REF:
        {
            MHAL_VENC_ParamRef_t *pVEncRef = (MHAL_VENC_ParamRef_t *)pstParam;
            EncOpenInfo *pEncOP = pCtx->pOpenInfo;

            if (VEN_CHECK_VERSION(pVEncRef, MHAL_VENC_ParamRef_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncRef->u32Enhance == 0)
            {
                phostEncConfig->useAsLongtermPeriod = 0;
                phostEncConfig->refLongtermPeriod = 0;
                pWaveParam->useLongTerm = 0;
                ResetgopParameter(pEncOP);
                if (pCtx->recRefRingEnable)
                    pstOpenPara->inPlaceBufferMode = 1;
                pCtx->eRefLayerMode = 0;
            }
            else if (pVEncRef->bEnablePred == 1 && pVEncRef->u32Enhance == 1)
            {
                phostEncConfig->useAsLongtermPeriod = 0;
                phostEncConfig->refLongtermPeriod = 0;
                phostEncConfig->longterm_pred_enable = 0;

                pWaveParam->gopPresetIdx = 0;

                pWaveParam->gopParam.customGopSize = 2;

                pWaveParam->gopParam.picParam[0].picType = 1;
                pWaveParam->gopParam.picParam[0].pocOffset = 1;
                pWaveParam->gopParam.picParam[0].refPocL0 = 0;
                pWaveParam->gopParam.picParam[0].refPocL1 = 0;
                pWaveParam->gopParam.picParam[0].temporalId = 0;
                pWaveParam->gopParam.picParam[0].numRefPicL0 = 1;

                pWaveParam->gopParam.picParam[1].picType = 1;
                pWaveParam->gopParam.picParam[1].pocOffset = 2;
                pWaveParam->gopParam.picParam[1].refPocL0 = 0;
                pWaveParam->gopParam.picParam[1].refPocL1 = 0;
                pWaveParam->gopParam.picParam[1].temporalId = 0;
                pWaveParam->gopParam.picParam[1].numRefPicL0 = 1;
                pWaveParam->useLongTerm = 0;

                if (pCtx->recRefRingEnable)
                    pstOpenPara->inPlaceBufferMode = 0;
                pCtx->eRefLayerMode = 1;
            }
            else if (pVEncRef->bEnablePred == 1 && pVEncRef->u32Enhance == 3 && pVEncRef->u32Base == 1)
            {
                phostEncConfig->useAsLongtermPeriod = 0;
                phostEncConfig->refLongtermPeriod = 0;
                phostEncConfig->longterm_pred_enable = 0;

                pWaveParam->gopPresetIdx = 0;

                pWaveParam->gopParam.customGopSize = 4;

                pWaveParam->gopParam.picParam[0].picType = 1;
                pWaveParam->gopParam.picParam[0].pocOffset = 1;
                pWaveParam->gopParam.picParam[0].refPocL0 = 0;
                pWaveParam->gopParam.picParam[0].refPocL1 = 0;
                pWaveParam->gopParam.picParam[0].temporalId = 0;
                pWaveParam->gopParam.picParam[0].numRefPicL0 = 1;

                pWaveParam->gopParam.picParam[1].picType = 1;
                pWaveParam->gopParam.picParam[1].pocOffset = 2;
                pWaveParam->gopParam.picParam[1].refPocL0 = 0;
                pWaveParam->gopParam.picParam[1].refPocL1 = 0;
                pWaveParam->gopParam.picParam[1].temporalId = 0;
                pWaveParam->gopParam.picParam[1].numRefPicL0 = 1;

                pWaveParam->gopParam.picParam[2].picType = 1;
                pWaveParam->gopParam.picParam[2].pocOffset = 3;
                pWaveParam->gopParam.picParam[2].refPocL0 = 2;
                pWaveParam->gopParam.picParam[2].refPocL1 = 0;
                pWaveParam->gopParam.picParam[2].temporalId = 0;
                pWaveParam->gopParam.picParam[2].numRefPicL0 = 1;

                pWaveParam->gopParam.picParam[3].picType = 1;
                pWaveParam->gopParam.picParam[3].pocOffset = 4;
                pWaveParam->gopParam.picParam[3].refPocL0 = 0;
                pWaveParam->gopParam.picParam[3].refPocL1 = 0;
                pWaveParam->gopParam.picParam[3].temporalId = 0;
                pWaveParam->gopParam.picParam[3].numRefPicL0 = 1;

                if (pCtx->recRefRingEnable)
                    pstOpenPara->inPlaceBufferMode = 0;
                pCtx->eRefLayerMode = 2;
            }
            else
            {
                if (pVEncRef->bEnablePred)
                    phostEncConfig->useAsLongtermPeriod = pVEncRef->u32Enhance + 1;
                else
                    phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;

                phostEncConfig->refLongtermPeriod = pVEncRef->u32Enhance + 1;
                phostEncConfig->longterm_pred_enable = pVEncRef->bEnablePred;
                ResetgopParameter(pEncOP);
                pWaveParam->useLongTerm = 1;
                if (pCtx->recRefRingEnable)
                    pstOpenPara->inPlaceBufferMode = 2;
                pCtx->eRefLayerMode = 0;
            }
        }
        break;

        case E_MHAL_VENC_264_ROI:
        case E_MHAL_VENC_265_ROI:
        {
            MHAL_VENC_RoiCfg_t *pVEncRoiCfg = (MHAL_VENC_RoiCfg_t *)pstParam;
            int roiBlockSize = (pCtx->pOpenInfo->bitstreamFormat == STD_AVC) ? 16 : 32;
            int roiBlockAlignment = (pCtx->pOpenInfo->bitstreamFormat == STD_AVC) ? 4 : 5;

            if (VEN_CHECK_VERSION(pVEncRoiCfg, MHAL_VENC_RoiCfg_t, 2))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_ROIAREA)
            {
                if (pstOpenPara->rcMode == RC_MODE_INVALID)
                {
                    VEN_ERR("CQP not support Roi\n");
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVEncRoiCfg->stAttrRoiArea.u32Index > 15)
                {
                    VEN_ERR("Roi u32Index invalid:%d [0, %d]\n", pVEncRoiCfg->stAttrRoiArea.u32Index, 15);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVEncRoiCfg->stAttrRoiArea.bEnable)
                {
                    if (pVEncRoiCfg->stAttrRoiArea.bAbsQp)
                    {
                        VEN_ERR("Not Support Abs Roi\n");
                        eError = E_MHAL_ERR_ILLEGAL_PARAM;
                        break;
                    }

                    if (pVEncRoiCfg->stAttrRoiArea.s32Qp < -32 || pVEncRoiCfg->stAttrRoiArea.s32Qp > 31)
                    {
                        VEN_ERR("Roi qp invalid qp:%d [%d,%d]\n", pVEncRoiCfg->stAttrRoiArea.s32Qp, -32, 31);
                        eError = E_MHAL_ERR_ILLEGAL_PARAM;
                        break;
                    }

                    if ((pVEncRoiCfg->stAttrRoiArea.stRect.u32X % roiBlockSize)
                        || (pVEncRoiCfg->stAttrRoiArea.stRect.u32Y % roiBlockSize)
                        || (pVEncRoiCfg->stAttrRoiArea.stRect.u32W % roiBlockSize)
                        || (pVEncRoiCfg->stAttrRoiArea.stRect.u32H % roiBlockSize))
                    {
                        VEN_ERR("Roi Must %d Align(%d %d %d %d)\n", roiBlockSize, pVEncRoiCfg->stAttrRoiArea.stRect.u32X,
                                pVEncRoiCfg->stAttrRoiArea.stRect.u32Y, pVEncRoiCfg->stAttrRoiArea.stRect.u32W,
                                pVEncRoiCfg->stAttrRoiArea.stRect.u32H);
                        eError = E_MHAL_ERR_ILLEGAL_PARAM;
                        break;
                    }

                    if (pVEncRoiCfg->stAttrRoiArea.stRect.u32X > VPU_ALIGN8(pCtx->pOpenInfo->picWidth)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32W > VPU_ALIGN8(pCtx->pOpenInfo->picWidth)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32Y > VPU_ALIGN8(pCtx->pOpenInfo->picHeight)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32H > VPU_ALIGN8(pCtx->pOpenInfo->picHeight)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32X + pVEncRoiCfg->stAttrRoiArea.stRect.u32W
                               > VPU_ALIGN8(pCtx->pOpenInfo->picWidth)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32Y + pVEncRoiCfg->stAttrRoiArea.stRect.u32H
                               > VPU_ALIGN8(pCtx->pOpenInfo->picHeight))
                    {
                        VEN_ERR("Roi Rec Over Size (%d %d %d %d) W:%d H:%d\n", pVEncRoiCfg->stAttrRoiArea.stRect.u32X,
                                pVEncRoiCfg->stAttrRoiArea.stRect.u32Y, pVEncRoiCfg->stAttrRoiArea.stRect.u32W,
                                pVEncRoiCfg->stAttrRoiArea.stRect.u32H,
                                VPU_ALIGN8(pCtx->pOpenInfo->picWidth),
                                VPU_ALIGN8(pCtx->pOpenInfo->picHeight));
                        eError = E_MHAL_ERR_ILLEGAL_PARAM;
                        break;
                    }

                    if (phostEncConfig->qpmap_enable || phostEncConfig->force_mode_enable)
                    {
                        VEN_WRN("qpmap is already on, venc off qpmap for user\n");
                        phostEncConfig->qpmap_enable = 0;
                        phostEncConfig->force_mode_enable = 0;
                    }
                }

                if (pVEncRoiCfg->stAttrRoiArea.bEnable)
                {
                    RoiIdx *roiidx = &phostEncConfig->roiIndex[pVEncRoiCfg->stAttrRoiArea.u32Index];

                    phostEncConfig->roi_enable |= (1 << pVEncRoiCfg->stAttrRoiArea.u32Index);
                    roiidx->enable = 1;
                    roiidx->roiqp = pVEncRoiCfg->stAttrRoiArea.s32Qp + 32;
                    roiidx->posx = pVEncRoiCfg->stAttrRoiArea.stRect.u32X >> roiBlockAlignment;
                    roiidx->posy = pVEncRoiCfg->stAttrRoiArea.stRect.u32Y >> roiBlockAlignment;
                    roiidx->recw = pVEncRoiCfg->stAttrRoiArea.stRect.u32W >> roiBlockAlignment;
                    roiidx->rech = pVEncRoiCfg->stAttrRoiArea.stRect.u32H >> roiBlockAlignment;
                }
                else
                {
                    RoiIdx *roiidx = &phostEncConfig->roiIndex[pVEncRoiCfg->stAttrRoiArea.u32Index];

                    phostEncConfig->roi_enable &= ~(1 << pVEncRoiCfg->stAttrRoiArea.u32Index);
                    roiidx->enable = 0;
                    roiidx->roiqp = 0;
                    roiidx->posx = 0;
                    roiidx->posy = 0;
                    roiidx->recw = 0;
                    roiidx->rech = 0;
                }
                phostEncConfig->hostBufReset = 1;
            }
            else if (pVEncRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_QPMAP)
            {
                if (pVEncRoiCfg->stAttrQpMap.bEnable && phostEncConfig->roi_enable)
                {
                    VEN_ERR("roi is already on, plz off it before set qpmap\n");
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                phostEncConfig->qpmap_enable = pVEncRoiCfg->stAttrQpMap.bEnable;
                phostEncConfig->force_mode_enable = pVEncRoiCfg->stAttrQpMap.bEnableMode;
                phostEncConfig->hostBufReset = 1;
            }
            else if (pVEncRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_BGFPS)
            {
                if (pstOpenPara->rcMode == RC_MODE_INVALID)
                {
                    VEN_ERR("CQP not support BGFps\n");
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVEncRoiCfg->RoiBgCtl.u32SrcFrmRate < pVEncRoiCfg->RoiBgCtl.u32DstFrmRate)
                {
                    VEN_ERR("Frame rate Invalid Src:%d Dest:%d\n", pVEncRoiCfg->RoiBgCtl.u32SrcFrmRate,
                            pVEncRoiCfg->RoiBgCtl.u32DstFrmRate);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (phostEncConfig->qpmap_enable)
                {
                    VEN_ERR("qpmap is already on, plz off it before set bgfps\n");
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                phostEncConfig->bgFps.i_src_frame_rate = pVEncRoiCfg->RoiBgCtl.u32SrcFrmRate;
                phostEncConfig->bgFps.i_dst_frame_rate = pVEncRoiCfg->RoiBgCtl.u32DstFrmRate;
                phostEncConfig->hostBufReset = 1;
            }
            else
            {
                VEN_WRN("invalid eRoiMode:%d\n", pVEncRoiCfg->eRoiMode);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (phostEncConfig->hostBufReset)
            {
                pCtx->encParam.customMapOpt.roiAvgQp = 0;
                pCtx->encParam.customMapOpt.addrCustomMap = 0;
            }
        }
        break;

        case E_MHAL_VENC_CUSTOMER_MAP_BUF:
        {
            MHAL_VENC_CustomerMapBuf_t *pVEncMapInfo = (MHAL_VENC_CustomerMapBuf_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncMapInfo, MHAL_VENC_CustomerMapBuf_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pCtx->eStatus == CODEC_STATE_BUSY)
            {
                VEN_WRN("plz set customer map buf without encoding\n");
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (phostEncConfig->vbHostMapBuf.phys_addr != (unsigned long)pVEncMapInfo->tCustomerMap.u64phyAddress
                || phostEncConfig->vbHostMapBuf.size != pVEncMapInfo->tCustomerMap.u32Size)
            {
                phostEncConfig->vbHostMapBuf.phys_addr = pVEncMapInfo->tCustomerMap.u64phyAddress;
                phostEncConfig->vbHostMapBuf.virt_addr = (unsigned long)pVEncMapInfo->tCustomerMap.pVirtualAddress;
                phostEncConfig->vbHostMapBuf.size = pVEncMapInfo->tCustomerMap.u32Size;
                phostEncConfig->hostBufReset = 1;
            }

            if (phostEncConfig->hostBufReset)
            {
                pCtx->encParam.customMapOpt.roiAvgQp = 0;
                pCtx->encParam.customMapOpt.addrCustomMap = 0;
            }
        }
        break;

        case E_MHAL_VENC_264_RC:
        case E_MHAL_VENC_265_RC:
        {
            MHAL_VENC_RcInfo_t *pVEncRcInfo = (MHAL_VENC_RcInfo_t *)pstParam;
            MS_U32 u32SrcFrmRate;
            MS_U32 u32VbvBufsize;
            MS_BOOL bFrmRateTransferFlag = FALSE;

            if (VEN_CHECK_VERSION(pVEncRcInfo, MHAL_VENC_RcInfo_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pCtx->eRcMode = pVEncRcInfo->eRcMode;
            if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264CBR || pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265CBR)
            {
                MS_U32 u32Gop;
                MS_U32 u32SrcFrmRateNum;
                MS_U32 u32SrcFrmRateDen;
                MS_U32 u32BitRate;

                if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264CBR)
                {
                    MHAL_VENC_H264Cbr_t *pstCbr = &pVEncRcInfo->stAttrH264Cbr;

                    u32Gop = pstCbr->u32Gop;
                    u32SrcFrmRateNum = pstCbr->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstCbr->u32SrcFrmRateDen;
                    u32BitRate = pstCbr->u32BitRate;
                }
                else
                {
                    MHAL_VENC_H265Cbr_t *pstCbr = &pVEncRcInfo->stAttrH265Cbr;

                    u32Gop = pstCbr->u32Gop;
                    u32SrcFrmRateNum = pstCbr->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstCbr->u32SrcFrmRateDen;
                    u32BitRate = pstCbr->u32BitRate;
                }

                if (u32Gop < 1 || u32Gop > 65535 || u32BitRate == 0)
                {
                    VEN_ERR("Cbr invalid parameter, gop:%d, bit rate:%d\n", u32Gop, u32BitRate);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pstOpenPara->rcEnable != 1 || pstOpenPara->rcMode != RC_MODE_CBR)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x716;

                    pstOpenPara->rcEnable = 1;
                    pstOpenPara->rcMode = RC_MODE_CBR;
                    pWaveParam->hvsQpScale = 2;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                if (pWaveParam->intraPeriod != u32Gop)
                {
                    pCtx->intraPeriod = u32Gop;
                    if (pWaveParam->intraPeriod)
                    {
                        pWaveParam->intraPeriod = u32Gop;
                        if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                            pstOpenPara->enable_option |= 0x2;

                        pCtx->frameIdx = 0;
                        if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                            phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
                    }
                }

                if (pstOpenPara->bitRate != u32BitRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x100;

                    pstOpenPara->bitRate = u32BitRate;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                while ((u32SrcFrmRateNum | u32SrcFrmRateDen) & 0xFFFF0000)
                {
                    u32SrcFrmRateNum >>= 1;
                    u32SrcFrmRateDen >>= 1;
                    bFrmRateTransferFlag = TRUE;
                }

                if (bFrmRateTransferFlag)
                    VEN_WRN("fps changed to %d/%d.\n", u32SrcFrmRateNum, u32SrcFrmRateDen);

                u32SrcFrmRate = ((u32SrcFrmRateDen ? (u32SrcFrmRateDen - 1) : 0) << 16) | u32SrcFrmRateNum;
                if (pstOpenPara->frameRateInfo != u32SrcFrmRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x4;

                    pstOpenPara->frameRateInfo = u32SrcFrmRate;
                    pWaveParam->timeScale = u32SrcFrmRateNum * 1000 / u32SrcFrmRateDen;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                u32VbvBufsize = iClip3((pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 5000
                                           / pstOpenPara->frameRateInfoV2.frameRateInfoNum,
                                       25000,
                                       pWaveParam->intraPeriod * (pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 1000
                                           / pstOpenPara->frameRateInfoV2.frameRateInfoNum);
                if (u32VbvBufsize != pstOpenPara->vbvBufferSize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x200;

                    pstOpenPara->vbvBufferSize = u32VbvBufsize;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }
            }
            else if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264VBR || pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265VBR)
            {
                MS_U32 u32Gop;
                MS_U32 u32SrcFrmRateNum;
                MS_U32 u32SrcFrmRateDen;
                MS_U32 u32MaxBitRate;
                MS_U32 u32MaxQp;
                MS_U32 u32MinQp;

                if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264VBR)
                {
                    MHAL_VENC_H264Vbr_t *pstVbr = &pVEncRcInfo->stAttrH264Vbr;

                    u32Gop = pstVbr->u32Gop;
                    u32SrcFrmRateNum = pstVbr->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstVbr->u32SrcFrmRateDen;
                    u32MaxBitRate = pstVbr->u32MaxBitRate;
                    u32MaxQp = pstVbr->u32MaxQp;
                    u32MinQp = pstVbr->u32MinQp;
                }
                else
                {
                    MHAL_VENC_H265Vbr_t *pstVbr = &pVEncRcInfo->stAttrH265Vbr;

                    u32Gop = pstVbr->u32Gop;
                    u32SrcFrmRateNum = pstVbr->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstVbr->u32SrcFrmRateDen;
                    u32MaxBitRate = pstVbr->u32MaxBitRate;
                    u32MaxQp = pstVbr->u32MaxQp;
                    u32MinQp = pstVbr->u32MinQp;
                }

                if (u32Gop < 1 || u32Gop > 65535 || u32MaxBitRate == 0 || u32SrcFrmRateDen == 0 || u32SrcFrmRateNum == 0)
                {
                    VEN_ERR("Vbr invalid Gop=%d u32MaxBitRate=%d u32SrcFrmRateDen=%d u32SrcFrmRateNum=%d\n", u32Gop,
                            u32MaxBitRate, u32SrcFrmRateDen, u32SrcFrmRateNum);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (u32MinQp < 12 || u32MinQp > 48 || u32MaxQp < 12 || u32MaxQp > 48 || u32MaxQp < u32MinQp)
                {
                    VEN_WRN("Vbr invalid QP set. u32MaxQp=%d u32MinQp=%d. QP range=[%d %d]\n", u32MaxQp, u32MinQp, 12, 48);
                    u32MinQp = (u32MinQp < 12) ? 12 : u32MinQp;
                    u32MaxQp = (u32MaxQp >= 48) ? 48 : u32MaxQp;
                }

                if (pstOpenPara->rcEnable != 1 || pstOpenPara->rcMode != RC_MODE_VBR)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x716;

                    pstOpenPara->rcEnable = 1;
                    pstOpenPara->rcMode = RC_MODE_VBR;
                    pWaveParam->hvsQpScale = 2;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                if (pWaveParam->intraPeriod != u32Gop)
                {
                    pCtx->intraPeriod = u32Gop;
                    if (pWaveParam->intraPeriod)
                    {
                        pWaveParam->intraPeriod = u32Gop;
                        if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                            pstOpenPara->enable_option |= 0x2;

                        pCtx->frameIdx = 0;
                        if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                            phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
                    }
                }

                if (pstOpenPara->bitrateChangePosition >= 5 && pstOpenPara->bitrateChangePosition <= 100
                    && pstOpenPara->bitRate != u32MaxBitRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x100;

                    pstOpenPara->bitRate = u32MaxBitRate;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                while ((u32SrcFrmRateNum | u32SrcFrmRateDen) & 0xFFFF0000)
                {
                    u32SrcFrmRateNum >>= 1;
                    u32SrcFrmRateDen >>= 1;
                    bFrmRateTransferFlag = TRUE;
                }

                if (bFrmRateTransferFlag)
                    VEN_WRN("fps changed to %d/%d.\n", u32SrcFrmRateNum, u32SrcFrmRateDen);

                u32SrcFrmRate = ((u32SrcFrmRateDen ? (u32SrcFrmRateDen - 1) : 0) << 16) | u32SrcFrmRateNum;
                if (pstOpenPara->frameRateInfo != u32SrcFrmRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x4;

                    pstOpenPara->frameRateInfo = u32SrcFrmRate;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                if (pWaveParam->maxQpP != u32MaxQp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pWaveParam->maxQpI = pWaveParam->maxQpP = pWaveParam->maxQpB = u32MaxQp;
                }

                if (pWaveParam->minQpP != u32MinQp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pWaveParam->minQpI = pWaveParam->minQpP = pWaveParam->minQpB = u32MinQp;
                }

                u32VbvBufsize = iClip3((pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 5000
                                           / pstOpenPara->frameRateInfoV2.frameRateInfoNum,
                                       25000,
                                       pWaveParam->intraPeriod * (pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 1000
                                           / pstOpenPara->frameRateInfoV2.frameRateInfoNum);
                if (u32VbvBufsize != pstOpenPara->vbvBufferSize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x200;

                    pstOpenPara->vbvBufferSize = u32VbvBufsize;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }
            }
            else if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264AVBR || pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265AVBR)
            {
                MS_U32 u32Gop;
                MS_U32 u32SrcFrmRateNum;
                MS_U32 u32SrcFrmRateDen;
                MS_U32 u32MaxBitRate;
                MS_U32 u32MaxQp;
                MS_U32 u32MinQp;

                if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264AVBR)
                {
                    MHAL_VENC_H264Avbr_t *pstAvbr = &pVEncRcInfo->stAttrH264Avbr;

                    u32Gop = pstAvbr->u32Gop;
                    u32SrcFrmRateNum = pstAvbr->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstAvbr->u32SrcFrmRateDen;
                    u32MaxBitRate = pstAvbr->u32MaxBitRate;
                    u32MaxQp = pstAvbr->u32MaxQp;
                    u32MinQp = pstAvbr->u32MinQp;
                }
                else
                {
                    MHAL_VENC_H265Avbr_t *pstAvbr = &pVEncRcInfo->stAttrH265Avbr;

                    u32Gop = pstAvbr->u32Gop;
                    u32SrcFrmRateNum = pstAvbr->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstAvbr->u32SrcFrmRateDen;
                    u32MaxBitRate = pstAvbr->u32MaxBitRate;
                    u32MaxQp = pstAvbr->u32MaxQp;
                    u32MinQp = pstAvbr->u32MinQp;
                }

                if (u32Gop < 1 || u32Gop > 65535 || u32MaxBitRate == 0 || u32SrcFrmRateDen == 0 || u32SrcFrmRateNum == 0)
                {
                    VEN_ERR("Avbr invalid Gop=%d u32MaxBitRate=%d u32SrcFrmRateDen=%d u32SrcFrmRateNum=%d\n", u32Gop,
                            u32MaxBitRate, u32SrcFrmRateDen, u32SrcFrmRateNum);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (u32MinQp < 12 || u32MinQp > 48 || u32MaxQp < 12 || u32MaxQp > 48 || u32MaxQp < u32MinQp)
                {
                    VEN_WRN("Avbr invalid QP set. u32MaxQp=%d u32MinQp=%d. QP range=[%d %d]\n", u32MaxQp, u32MinQp, 12, 48);
                    u32MinQp = (u32MinQp < 12) ? 12 : u32MinQp;
                    u32MaxQp = (u32MaxQp >= 48) ? 48 : u32MaxQp;
                }

                if (pstOpenPara->rcEnable != 1 || pstOpenPara->rcMode != RC_MODE_AVBR)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x716;

                    pstOpenPara->rcEnable = 1;
                    pstOpenPara->rcMode = RC_MODE_AVBR;
                    pWaveParam->hvsQpScale = 2;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                if (pWaveParam->intraPeriod != u32Gop)
                {
                    pCtx->intraPeriod = u32Gop;
                    if (pWaveParam->intraPeriod)
                    {
                        pWaveParam->intraPeriod = u32Gop;
                        if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                            pstOpenPara->enable_option |= 0x2;

                        pCtx->frameIdx = 0;
                        if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                            phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
                    }
                }

                if (pstOpenPara->bitrateChangePosition >= 5 && pstOpenPara->bitrateChangePosition <= 100
                    && pstOpenPara->bitRate != u32MaxBitRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x100;

                    pstOpenPara->bitRate = u32MaxBitRate;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                while ((u32SrcFrmRateNum | u32SrcFrmRateDen) & 0xFFFF0000)
                {
                    u32SrcFrmRateNum >>= 1;
                    u32SrcFrmRateDen >>= 1;
                    bFrmRateTransferFlag = TRUE;
                }

                if (bFrmRateTransferFlag)
                    VEN_WRN("fps changed to %d/%d.\n", u32SrcFrmRateNum, u32SrcFrmRateDen);

                u32SrcFrmRate = ((u32SrcFrmRateDen ? (u32SrcFrmRateDen - 1) : 0) << 16) | u32SrcFrmRateNum;
                if (pstOpenPara->frameRateInfo != u32SrcFrmRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x4;

                    pstOpenPara->frameRateInfo = u32SrcFrmRate;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                if (pWaveParam->maxQpP != u32MaxQp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pWaveParam->maxQpI = pWaveParam->maxQpP = pWaveParam->maxQpB = u32MaxQp;
                }

                if (pWaveParam->minQpP != u32MinQp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pWaveParam->minQpI = pWaveParam->minQpP = pWaveParam->minQpB = u32MinQp;
                }

                u32VbvBufsize = iClip3((pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 5000
                                           / pstOpenPara->frameRateInfoV2.frameRateInfoNum,
                                       25000,
                                       pWaveParam->intraPeriod * (pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 1000
                                           / pstOpenPara->frameRateInfoV2.frameRateInfoNum);
                if (u32VbvBufsize != pstOpenPara->vbvBufferSize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x200;

                    pstOpenPara->vbvBufferSize = u32VbvBufsize;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }
            }
            else if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264FIXQP
                     || pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265FIXQP)
            {
                MS_U32 u32Gop;
                MS_U32 u32SrcFrmRateNum;
                MS_U32 u32SrcFrmRateDen;
                MS_U32 u32IQp;
                MS_U32 u32PQp;

                if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264FIXQP)
                {
                    MHAL_VENC_H264FixQp_t *pstFixQP = &pVEncRcInfo->stAttrH264FixQp;

                    u32Gop = pstFixQP->u32Gop;
                    u32SrcFrmRateNum = pstFixQP->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstFixQP->u32SrcFrmRateDen;
                    u32IQp = pstFixQP->u32IQp;
                    u32PQp = pstFixQP->u32PQp;
                }
                else
                {
                    MHAL_VENC_H265FixQp_t *pstFixQP = &pVEncRcInfo->stAttrH265FixQp;

                    u32Gop = pstFixQP->u32Gop;
                    u32SrcFrmRateNum = pstFixQP->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstFixQP->u32SrcFrmRateDen;
                    u32IQp = pstFixQP->u32IQp;
                    u32PQp = pstFixQP->u32PQp;
                }

                if (u32IQp < 8 || u32IQp > 48 || u32PQp < 8 || u32PQp > 48 || u32SrcFrmRateNum == 0 || u32SrcFrmRateDen == 0
                    || u32Gop < 1 || u32Gop > 65535)
                {
                    VEN_ERR("fix qp:%d %d %d %d %d\n", u32IQp, u32PQp, u32SrcFrmRateNum, u32SrcFrmRateDen, u32Gop);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pstOpenPara->rcEnable != 0 || pstOpenPara->rcMode != RC_MODE_INVALID)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x716;

                    pstOpenPara->rcEnable = 0;
                    pstOpenPara->rcMode = RC_MODE_INVALID;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                if (pWaveParam->intraPeriod != u32Gop || pWaveParam->intraQP != u32IQp || pWaveParam->pframeQP != u32PQp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x2;

                    pCtx->intraPeriod = u32Gop;
                    if (pWaveParam->intraPeriod)
                    {
                        pWaveParam->intraPeriod = u32Gop;
                        pCtx->frameIdx = 0;
                        if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                            phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
                    }

                    pWaveParam->intraQP = u32IQp;
                    pWaveParam->pframeQP = u32PQp;
                }

                while ((u32SrcFrmRateNum | u32SrcFrmRateDen) & 0xFFFF0000)
                {
                    u32SrcFrmRateNum >>= 1;
                    u32SrcFrmRateDen >>= 1;
                    bFrmRateTransferFlag = TRUE;
                }

                if (bFrmRateTransferFlag)
                    VEN_WRN("fps changed to %d/%d.\n", u32SrcFrmRateNum, u32SrcFrmRateDen);

                u32SrcFrmRate = ((u32SrcFrmRateDen ? (u32SrcFrmRateDen - 1) : 0) << 16) | u32SrcFrmRateNum;
                if (pstOpenPara->frameRateInfo != u32SrcFrmRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x4;

                    pstOpenPara->frameRateInfo = u32SrcFrmRate;
                    pWaveParam->timeScale = u32SrcFrmRateNum * 1000 / u32SrcFrmRateDen;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                }

                if (phostEncConfig->roi_enable)
                {
                    VEN_ERR("CQP not support roi\n");
                    phostEncConfig->roi_enable = 0;
                    memset(phostEncConfig->roiIndex, 0, sizeof(phostEncConfig->roiIndex));
                    pCtx->encParam.customMapOpt.roiAvgQp = 0;
                    pCtx->encParam.customMapOpt.addrCustomMap = 0;
                }

                if (phostEncConfig->bgFps.i_src_frame_rate)
                {
                    VEN_ERR("CQP not support BGFps\n");
                    phostEncConfig->bgFps.i_src_frame_rate = 0;
                    phostEncConfig->bgFps.i_dst_frame_rate = 0;
                }
            }
            else
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (calculateVuiTimingInfo(pCtx) && (pstOpenPara->enable_option & 0x4))
            {
                copyVuiInfo(pCtx);
            }
        }
        break;

        case E_MHAL_VENC_264_RC_ADVANCE:
        case E_MHAL_VENC_265_RC_ADVANCE:
        {
            MHAL_VENC_ParamRcInfo_t *pVEncParamRcInfo = (MHAL_VENC_ParamRcInfo_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncParamRcInfo, MHAL_VENC_ParamRcInfo_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264CBR
                || pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265CBR)
            {
                MS_U32 u32MaxQp = 0;
                MS_U32 u32MinQp = 0;
                MS_S32 s32IPQPDelta = 0;
                MS_U32 u32MaxIQp = 0;
                MS_U32 u32MinIQp = 0;
                MS_U32 u32MaxIPProp = 0;
                MS_U32 u32MaxISize = 0;
                MS_U32 u32MaxPSize = 0;

                if (pstOpenPara->rcEnable == 0)
                {
                    VEN_ERR("bit rate control is closed now when set rc_advance for cbr, please open it first\n");
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264CBR)
                {
                    MHAL_VENC_ParamH264Cbr_t *pstCbr = &pVEncParamRcInfo->stParamH264Cbr;

                    s32IPQPDelta = pstCbr->s32IPQPDelta;
                    u32MaxIPProp = pstCbr->u32MaxIPProp;
                    u32MaxIQp = pstCbr->u32MaxIQp;
                    u32MinIQp = pstCbr->u32MinIQp;
                    u32MaxISize = pstCbr->u32MaxISize;
                    u32MaxPSize = pstCbr->u32MaxPSize;
                    u32MaxQp = pstCbr->u32MaxQp;
                    u32MinQp = pstCbr->u32MinQp;
                }
                else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265CBR)
                {
                    MHAL_VENC_ParamH265Cbr_t *pstCbr = &pVEncParamRcInfo->stParamH265Cbr;

                    s32IPQPDelta = pstCbr->s32IPQPDelta;
                    u32MaxIPProp = pstCbr->u32MaxIPProp;
                    u32MaxIQp = pstCbr->u32MaxIQp;
                    u32MinIQp = pstCbr->u32MinIQp;
                    u32MaxISize = pstCbr->u32MaxISize;
                    u32MaxPSize = pstCbr->u32MaxPSize;
                    u32MaxQp = pstCbr->u32MaxQp;
                    u32MinQp = pstCbr->u32MinQp;
                }

                if (u32MinQp < 12 || u32MinQp > 48 || u32MaxQp < 12 || u32MaxQp > 48 || u32MaxQp < u32MinQp
                    || u32MinIQp < 12 || u32MinIQp > 48 || u32MaxIQp < 12 || u32MaxIQp > 48 || u32MaxIQp < u32MinIQp)
                {
                    VEN_WRN("Cbr invalid QP set. u32MaxQp=%d u32MinQp=%d. u32MaxIQp=%d. u32MinIQp=%d. QP range=[%d %d]\n",
                            u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp, 12, 48);
                    u32MinQp = (u32MinQp < 12) ? 12 : u32MinQp;
                    u32MaxQp = (u32MaxQp >= 48) ? 48 : u32MaxQp;
                    u32MinIQp = (u32MinIQp < 12) ? 12 : u32MinIQp;
                    u32MaxIQp = (u32MaxIQp >= 48) ? 48 : u32MaxIQp;
                }

                if (u32MaxISize > 0x0FFFFFFF || u32MaxPSize > 0x0FFFFFFF)
                {
                    VEN_WRN("Cbr invalid Max I/P frame size set. u32MaxISize = %d. u32MaxPSize=%d. max frame size range "
                            "=[%d %d]\n",
                            u32MaxISize, u32MaxPSize, 0, 0x0FFFFFFF);
                    u32MaxISize = (u32MaxISize >= 0x0FFFFFFF) ? 0x0FFFFFFF : u32MaxISize;
                    u32MaxPSize = (u32MaxPSize >= 0x0FFFFFFF) ? 0x0FFFFFFF : u32MaxPSize;
                }

                if (u32MaxIPProp > 256)
                {
                    VEN_WRN("Cbr invalid u32MaxIPProp %d, must< %d\n", u32MaxIPProp, 256);
                    u32MaxIPProp = 256;
                }

                if (GRADIENT_MODEL_LEVEL > 3)
                    VEN_WRN("Cbr invalid parameters:GRADIENT_MODEL_LEVEL :%d\n", GRADIENT_MODEL_LEVEL);

                if (pstOpenPara->u32MaxIFrmSize != u32MaxISize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxIFrmSize = u32MaxISize;
                }

                if (pstOpenPara->u32MaxPFrmSize != u32MaxPSize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxPFrmSize = u32MaxPSize;
                }

                if (pstOpenPara->u32MaxIPProp != u32MaxIPProp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxIPProp = u32MaxIPProp;
                }

                if (pWaveParam->maxQpI != u32MaxIQp || pWaveParam->minQpI != u32MinIQp || pWaveParam->maxQpP != u32MaxQp
                    || pWaveParam->minQpP != u32MinQp)
                {
                    pWaveParam->maxQpI = u32MaxIQp;
                    pWaveParam->minQpI = u32MinIQp;
                    pWaveParam->maxQpP = u32MaxQp;
                    pWaveParam->minQpP = u32MinQp;
                    pWaveParam->maxQpB = u32MaxQp;
                    pWaveParam->minQpB = u32MinQp;
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;
                }

                if (pstOpenPara->s8IQpDelta != (int8)s32IPQPDelta)
                {
                    pstOpenPara->s8IQpDelta = s32IPQPDelta;
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;
                }

                if (pstOpenPara->u8GradientLevel != GRADIENT_MODEL_LEVEL)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u8GradientLevel = iClip3(0, 3, GRADIENT_MODEL_LEVEL);
                    VEN_DBG("GradientLevel=%d.\n", pstOpenPara->u8GradientLevel);
                }
            }
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264VBR
                     || pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265VBR)
            {
                MS_S32 s32IPQPDelta;
                MS_S32 s32ChangePos;
                MS_U32 u32MinIQP;
                MS_U32 u32MaxIPProp;
                MS_U32 u32MaxIQP;
                MS_U32 u32MaxISize;
                MS_U32 u32MaxPSize;

                if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264VBR)
                {
                    MHAL_VENC_ParamH264Vbr_t *pstVbr = &pVEncParamRcInfo->stParamH264Vbr;

                    s32IPQPDelta = pstVbr->s32IPQPDelta;
                    s32ChangePos = pstVbr->s32ChangePos;
                    u32MinIQP = pstVbr->u32MinIQP;
                    u32MaxIPProp = pstVbr->u32MaxIPProp;
                    u32MaxIQP = pstVbr->u32MaxIQP;
                    u32MaxISize = pstVbr->u32MaxISize;
                    u32MaxPSize = pstVbr->u32MaxPSize;
                }
                else
                {
                    MHAL_VENC_ParamH265Vbr_t *pstVbr = &pVEncParamRcInfo->stParamH265Vbr;

                    s32IPQPDelta = pstVbr->s32IPQPDelta;
                    s32ChangePos = pstVbr->s32ChangePos;
                    u32MinIQP = pstVbr->u32MinIQP;
                    u32MaxIPProp = pstVbr->u32MaxIPProp;
                    u32MaxIQP = pstVbr->u32MaxIQP;
                    u32MaxISize = pstVbr->u32MaxISize;
                    u32MaxPSize = pstVbr->u32MaxPSize;
                }

                if (s32ChangePos < 5 || s32ChangePos > 100)
                {
                    VEN_ERR("Vbr invalid parameters:s32IPQPDelta=%d, s32ChangePos=%d[5,100],u32MaxIPProp=%d,u32MaxIQP=%d,"
                            "u32MinIQP=%d,u32MaxISize=%d,u32MaxPSize=%d\n",
                            s32IPQPDelta, s32ChangePos, u32MaxIPProp, u32MaxIQP, u32MinIQP, u32MaxISize, u32MaxPSize);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (u32MinIQP < 12 || u32MinIQP > 48 || u32MaxIQP < 12 || u32MaxIQP > 48 || u32MinIQP > u32MaxIQP)
                {
                    VEN_WRN("Vbr invalid QP set. u32MaxIQP=%d. u32MinIQP=%d. QP range =[%d %d]\n", u32MaxIQP, u32MinIQP,
                            12, 48);
                    u32MinIQP = (u32MinIQP < 12) ? 12 : u32MinIQP;
                    u32MaxIQP = (u32MaxIQP >= 48) ? 48 : u32MaxIQP;
                }

                if (u32MaxISize > 0x0FFFFFFF || u32MaxPSize > 0x0FFFFFFF)
                {
                    VEN_WRN("Vbr invalid Max I/P frame size set. u32MaxISize = %d. u32MaxPSize=%d. max frame size range "
                            "=[%d %d]\n",
                            u32MaxISize, u32MaxPSize, 0, 0x0FFFFFFF);
                    u32MaxISize = (u32MaxISize >= 0x0FFFFFFF) ? 0x0FFFFFFF : u32MaxISize;
                    u32MaxPSize = (u32MaxPSize >= 0x0FFFFFFF) ? 0x0FFFFFFF : u32MaxPSize;
                }

                if (u32MaxIPProp > 256)
                {
                    VEN_WRN("Vbr invalid u32MaxIPProp %d, must< %d\n", u32MaxIPProp, 256);
                    u32MaxIPProp = 256;
                }

                if (GRADIENT_MODEL_LEVEL > 3)
                    VEN_WRN("Vbr invalid parameters:GRADIENT_MODEL_LEVEL :%d\n", GRADIENT_MODEL_LEVEL);

                if (pstOpenPara->u32MaxIFrmSize != u32MaxISize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxIFrmSize = u32MaxISize;
                }

                if (pstOpenPara->u32MaxPFrmSize != u32MaxPSize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxPFrmSize = u32MaxPSize;
                }

                if (pstOpenPara->u32MaxIPProp != u32MaxIPProp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxIPProp = u32MaxIPProp;
                }

                if (pstOpenPara->bitrateChangePosition != s32ChangePos)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->bitrateChangePosition = s32ChangePos;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                    VEN_DBG("pstOpenPara->bitRate=%d pstOpenPara->bitrateChangePosition=%d.\n", pstOpenPara->bitRate,
                            pstOpenPara->bitrateChangePosition);
                }

                if (pWaveParam->maxQpI != u32MaxIQP)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pWaveParam->maxQpI = u32MaxIQP;
                }

                if (pWaveParam->minQpI != u32MinIQP)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pWaveParam->minQpI = u32MinIQP;
                }

                if (pstOpenPara->s8IQpDelta != (int8)s32IPQPDelta)
                {
                    pstOpenPara->s8IQpDelta = s32IPQPDelta;
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;
                }

                if (pstOpenPara->u8GradientLevel != GRADIENT_MODEL_LEVEL)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u8GradientLevel = iClip3(0, 3, GRADIENT_MODEL_LEVEL);
                    VEN_DBG("%s,%d GradientLevel=%d.\n", __FUNCTION__, 3634, pstOpenPara->u8GradientLevel);
                }
                break;
            }
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264AVBR
                     || pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265AVBR)
            {
                MS_S32 s32IPQPDelta;
                MS_S32 s32ChangePos;
                MS_U32 u32MinIQP;
                MS_U32 u32MaxIPProp;
                MS_U32 u32MaxIQP;
                MS_U32 u32MaxISize;
                MS_U32 u32MaxPSize;
                MS_U32 u32MinStillPercent;
                MS_U32 u32MotionSensitivity;

                if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264AVBR)
                {
                    MHAL_VENC_ParamH264Avbr_t *pstAvbr = &pVEncParamRcInfo->stParamH264Avbr;

                    s32IPQPDelta = pstAvbr->s32IPQPDelta;
                    s32ChangePos = pstAvbr->s32ChangePos;
                    u32MinIQP = pstAvbr->u32MinIQP;
                    u32MaxIPProp = pstAvbr->u32MaxIPProp;
                    u32MaxIQP = pstAvbr->u32MaxIQP;
                    u32MaxISize = pstAvbr->u32MaxISize;
                    u32MaxPSize = pstAvbr->u32MaxPSize;
                    u32MinStillPercent = pstAvbr->u32MinStillPercent;
                    u32MotionSensitivity = pstAvbr->u32MotionSensitivity;
                }
                else
                {
                    MHAL_VENC_ParamH265Avbr_t *pstAvbr = &pVEncParamRcInfo->stParamH265Avbr;

                    s32IPQPDelta = pstAvbr->s32IPQPDelta;
                    s32ChangePos = pstAvbr->s32ChangePos;
                    u32MinIQP = pstAvbr->u32MinIQP;
                    u32MaxIPProp = pstAvbr->u32MaxIPProp;
                    u32MaxIQP = pstAvbr->u32MaxIQP;
                    u32MaxISize = pstAvbr->u32MaxISize;
                    u32MaxPSize = pstAvbr->u32MaxPSize;
                    u32MinStillPercent = pstAvbr->u32MinStillPercent;
                    u32MotionSensitivity = pstAvbr->u32MotionSensitivity;
                }

                if (s32ChangePos < 5 || s32ChangePos > 100)
                {
                    VEN_ERR("Avbr invalid parameters:s32IPQPDelta=%d, s32ChangePos=%d[5,100],u32MaxIPProp=%d,u32MaxIQP=%d,"
                            "u32MinIQP=%d,u32MaxISize=%d,u32MaxPSize=%d\n",
                            s32IPQPDelta, s32ChangePos, u32MaxIPProp, u32MaxIQP, u32MinIQP, u32MaxISize, u32MaxPSize);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (u32MinIQP < 12 || u32MinIQP > 48 || u32MaxIQP < 12 || u32MaxIQP > 48 || u32MinIQP > u32MaxIQP)
                {
                    VEN_WRN("Avbr invalid QP set. u32MaxIQP=%d. u32MinIQP=%d. QP range =[%d %d]\n", u32MaxIQP, u32MinIQP,
                            12, 48);
                    u32MinIQP = (u32MinIQP < 12) ? 12 : u32MinIQP;
                    u32MaxIQP = (u32MaxIQP >= 48) ? 48 : u32MaxIQP;
                }

                if (u32MaxISize > 0x0FFFFFFF || u32MaxPSize > 0x0FFFFFFF)
                {
                    VEN_WRN("Avbr invalid Max I/P frame size set. u32MaxISize = %d. u32MaxPSize=%d. max frame size range "
                            "=[%d %d]\n",
                            u32MaxISize, u32MaxPSize, 0, 0x0FFFFFFF);
                    u32MaxISize = (u32MaxISize >= 0x0FFFFFFF) ? 0x0FFFFFFF : u32MaxISize;
                    u32MaxPSize = (u32MaxPSize >= 0x0FFFFFFF) ? 0x0FFFFFFF : u32MaxPSize;
                }

                if (u32MaxIPProp > 256)
                {
                    VEN_WRN("Avbr invalid u32MaxIPProp %d, must< %d\n", u32MaxIPProp, 256);
                    u32MaxIPProp = 256;
                }

                if (u32MinStillPercent < 5 || u32MinStillPercent > 100)
                {
                    VEN_ERR("Avbr invalid parameters:s32IPQPDelta=%d, s32ChangePos=%d[5,100],u32MaxIPProp=%d,u32MaxIQP=%d,"
                            "u32MinIQP=%d,u32MaxISize=%d,u32MaxPSize=%d u32MinStillPercent=%d\n",
                            s32IPQPDelta, s32ChangePos, u32MaxIPProp, u32MaxIQP, u32MinIQP, u32MaxISize, u32MaxPSize,
                            u32MinStillPercent);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (u32MotionSensitivity > 100)
                {
                    VEN_ERR("Avbr invalid parameters:s32IPQPDelta=%d, s32ChangePos=%d[5,100],u32MaxIPProp=%d,u32MaxIQP=%d,"
                            "u32MinIQP=%d,u32MaxISize=%d,u32MaxPSize=%d u32MotionSensitivity=%d\n",
                            s32IPQPDelta, s32ChangePos, u32MaxIPProp, u32MaxIQP, u32MinIQP, u32MaxISize, u32MaxPSize,
                            u32MotionSensitivity);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (AVBR_MOTION_RESPONSE_LEVEL < 1 || AVBR_MOTION_RESPONSE_LEVEL > 5)
                    VEN_WRN("Avbr invalid parameters:AVBR_MOTION_RESPONSE_LEVEL:%d\n", AVBR_MOTION_RESPONSE_LEVEL);

                if (AVBR_MD_DOWN_SPEED_RATIO > 7)
                    VEN_WRN("Avbr invalid parameters:AVBR_MD_DOWN_SPEED_RATIO:%d\n", AVBR_MD_DOWN_SPEED_RATIO);

                if (AVBR_STILL_BITRATE_COMPENSATE > 4)
                    VEN_WRN("Avbr invalid parameters:AVBR_STILL_BITRATE_COMPENSATE:%d\n", AVBR_STILL_BITRATE_COMPENSATE);

                if (GRADIENT_MODEL_LEVEL > 3)
                    VEN_WRN("Avbr invalid parameters:GRADIENT_MODEL_LEVEL :%d\n", GRADIENT_MODEL_LEVEL);

                if (pstOpenPara->u32MaxIFrmSize != u32MaxISize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxIFrmSize = u32MaxISize;
                }

                if (pstOpenPara->u32MaxPFrmSize != u32MaxPSize)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxPFrmSize = u32MaxPSize;
                }

                if (pstOpenPara->u32MaxIPProp != u32MaxIPProp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MaxIPProp = u32MaxIPProp;
                }

                if (pstOpenPara->bitrateChangePosition != s32ChangePos)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->bitrateChangePosition = s32ChangePos;
                    pCtx->frameIdx = CHANGE_RC_MODEL_FORCE_I ? 0 : pCtx->frameIdx;
                    VEN_DBG("pstOpenPara->bitRate=%d pstOpenPara->bitrateChangePosition=%d.\n", pstOpenPara->bitRate,
                            pstOpenPara->bitrateChangePosition);
                }

                if (pstOpenPara->u32MinStillPercent != u32MinStillPercent)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u32MinStillPercent = u32MinStillPercent;
                    VEN_DBG("pstOpenPara->bitRate=%d pstOpenPara->u32MinStillPercent=%d.\n", pstOpenPara->bitRate,
                            u32MinStillPercent);
                }

                if (pstOpenPara->u32MotionSensitivity != u32MotionSensitivity)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pstOpenPara->u32MotionSensitivity = u32MotionSensitivity;
                    VEN_DBG("pstOpenPara->bitRate=%d pstOpenPara->u32MotionSensitivity=%d.\n", pstOpenPara->bitRate,
                            u32MotionSensitivity);
                }

                if (pstOpenPara->u8MotionResponseLevel != AVBR_MOTION_RESPONSE_LEVEL
                    || pstOpenPara->u8MdDownSpeedRatio != AVBR_MD_DOWN_SPEED_RATIO
                    || pstOpenPara->u8StillBitrateCompensate != AVBR_STILL_BITRATE_COMPENSATE)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pstOpenPara->u8MotionResponseLevel = iClip3(1, 5, AVBR_MOTION_RESPONSE_LEVEL);
                    pstOpenPara->u8MdDownSpeedRatio = iClip3(0, 7, AVBR_MD_DOWN_SPEED_RATIO);
                    pstOpenPara->u8StillBitrateCompensate = iClip3(0, 4, AVBR_STILL_BITRATE_COMPENSATE);
                    VEN_DBG("MotionResponseLevel=%d MdDownSpeedRatio=%d StillBitrateCompensate=%d.\n",
                            pstOpenPara->u8MotionResponseLevel, pstOpenPara->u8MdDownSpeedRatio,
                            pstOpenPara->u8StillBitrateCompensate);
                }

                if (pWaveParam->maxQpI != u32MaxIQP)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pWaveParam->maxQpI = u32MaxIQP;
                }

                if (pWaveParam->minQpI != u32MinIQP)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x400;

                    pWaveParam->minQpI = u32MinIQP;
                }

                if (pstOpenPara->s8IQpDelta != (int8)s32IPQPDelta)
                {
                    pstOpenPara->s8IQpDelta = s32IPQPDelta;
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;
                }

                if (pstOpenPara->u8GradientLevel != GRADIENT_MODEL_LEVEL)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;

                    pstOpenPara->u8GradientLevel = iClip3(0, 3, GRADIENT_MODEL_LEVEL);
                    VEN_DBG("%s,%d GradientLevel=%d.\n", __FUNCTION__, 3802, pstOpenPara->u8GradientLevel);
                }
                break;
            }

            if (pVEncParamRcInfo->eRcMode != E_MHAL_VENC_RC_PARAM_H264VBR
                && pVEncParamRcInfo->eRcMode != E_MHAL_VENC_RC_PARAM_H265VBR)
                pstOpenPara->bitrateChangePosition = 80;
        }
        break;

        case E_MHAL_VENC_264_USER_DATA:
        case E_MHAL_VENC_265_USER_DATA:
        {
            MHAL_VENC_UserData_t *pVEncUserData = (MHAL_VENC_UserData_t *)pstParam;

            allocInstCommonInfo(pCtx, pCtx->pOpenInfo->bitstreamFormat);
            if (VEN_CHECK_VERSION(pVEncUserData, MHAL_VENC_UserData_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (phostEncConfig->i_usr_cnt >= 1)
            {
                VEN_ERR("Cnt:%d  overflow max 4\n", phostEncConfig->i_usr_cnt);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncUserData->u32Len < 1 || pVEncUserData->u32Len > 1024 || pVEncUserData->pu8Data == NULL)
            {
                VEN_ERR("invalid input buffer:%p len:%d Range[1, 1024]\n", pVEncUserData->pu8Data, pVEncUserData->u32Len);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (_PutUserData(pCtx, pVEncUserData->pu8Data, pVEncUserData->u32Len, eType))
            {
                VEN_ERR("_PutUserData error.\n");
            }
        }
        break;

        case E_MHAL_VENC_ENABLE_IDR:
        {
            MHAL_VENC_EnableIdr_t *pVEncEnableIdr = (MHAL_VENC_EnableIdr_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncEnableIdr, MHAL_VENC_EnableIdr_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pWaveParam->intraPeriod == 0)
            {
                if (pVEncEnableIdr->bEnable == 1)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x2;

                    pWaveParam->intraPeriod = pCtx->intraPeriod;
                    pCtx->frameIdx = 0;
                }
            }
            else if (pVEncEnableIdr->bEnable == 0)
            {
                pCtx->intraPeriod = pWaveParam->intraPeriod;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x2;

                pWaveParam->intraPeriod = 0;
            }

            if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
        }
        break;

        case E_MHAL_VENC_RESTORE:
        case E_MHAL_VENC_INFO_DUMP:
            VEN_WRN("In %s command 0x%x is not ready!\n", __func__, eType);
            break;

        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pVEncFrameCfg = (MHAL_VENC_FrameCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncFrameCfg, MHAL_VENC_FrameCfg_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pCtx->s8QpOffset = pVEncFrameCfg->s8QpOffset;

            if (pstOpenPara->inPlaceBufferMode || pstOpenPara->subFrameSyncEnable || pCtx->encParam.vcpuHostLowLatencyEn)
            {
                if (pstOpenPara->u32IFrmSizeThr || pstOpenPara->u32PFrmSizeThr)
                {
                    VEN_WRN("Open inplace mode(%d) or sub frame sync(%d) or multi slice(%d), don't support re-encode, "
                            "close re-encode!!!\n",
                            pstOpenPara->inPlaceBufferMode, pstOpenPara->subFrameSyncEnable,
                            pCtx->encParam.vcpuHostLowLatencyEn);

                    pstOpenPara->u32IFrmSizeThr = 0;
                    pstOpenPara->u32PFrmSizeThr = 0;
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;
                }
            }
            else
            {
                if (pVEncFrameCfg->u32IFrmSizeThr != pstOpenPara->u32IFrmSizeThr
                    || pstOpenPara->u32PFrmSizeThr != pVEncFrameCfg->u32PFrmSizeThr)
                {
                    pstOpenPara->u32IFrmSizeThr = pVEncFrameCfg->u32IFrmSizeThr;
                    pstOpenPara->u32PFrmSizeThr = pVEncFrameCfg->u32PFrmSizeThr;
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10;
                }
            }
        }
        break;

        case E_MHAL_VENC_FLUSH_FUNC:
        {
            MHAL_VENC_FlushCacheCfg_t *pVencFlushCacheCfg = (MHAL_VENC_FlushCacheCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pVencFlushCacheCfg, MHAL_VENC_FlushCacheCfg_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVencFlushCacheCfg->pFlushCacheCb)
                pCtx->pFlushCacheCb = pVencFlushCacheCfg->pFlushCacheCb;
        }
        break;

        case E_MHAL_VENC_264_SEI:
        case E_MHAL_VENC_265_SEI:
            allocInstCommonInfo(pCtx, pstOpenPara->bitstreamFormat);
            if (!phostEncConfig->vbSeiMessageBuf.phys_addr)
            {
                VEN_WRN("%s:%d sei buffer error.\n", __FUNCTION__, 3945);
                break;
            }

            if (!phostEncConfig->vbSeiMessageBuf.virt_addr)
            {
                VEN_ERR("%s:%d phostEncConfig->vbSeiMessageBuf not init.\n", __FUNCTION__, 3949);
                break;
            }

            if (eType == E_MHAL_VENC_264_SEI)
            {
                MHAL_VENC_ParamH264Sei_t *pVencH264Sei = (MHAL_VENC_ParamH264Sei_t *)pstParam;

                if (VEN_CHECK_VERSION(pVencH264Sei, MHAL_VENC_ParamH264Sei_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVencH264Sei->enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
                {
                    int idex;
                    h264_buffering_priod_t *pH264SeiMsg = &pCtx->stH264SeiMessage.buffering_priod;

                    pH264SeiMsg->b_enable = 1;
                    for (idex = 0; idex < 4; idex++)
                    {
                        pH264SeiMsg->i_initial_cpb_removal_delay[idex] =
                            pVencH264Sei->stSeiBufferingPeriod.u32InitialCpbRemovalDelay[idex];
                        pH264SeiMsg->i_initial_cpb_removal_delay_offset[idex] =
                            pVencH264Sei->stSeiBufferingPeriod.u32InitialCpbRemovalDelayOffset[idex];
                    }
                }
                else if (pVencH264Sei->enPayLoadType == E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
                {
                    h264_pic_timing_t *pH264SeiMsg = &pCtx->stH264SeiMessage.pic_timing;

                    pH264SeiMsg->b_enable = 1;
                    pH264SeiMsg->i_cpb_removal_delay = pVencH264Sei->stSeiPicTiming.u32CpbRemovalDelay;
                    pH264SeiMsg->i_dpb_output_delay = pVencH264Sei->stSeiPicTiming.u32DpbOutPutDelay;
                    pH264SeiMsg->i_pic_struct = 0;
                }
                else
                {
                    VEN_ERR("Unsupport Sei payLoad Type:%d\n", pVencH264Sei->enPayLoadType);
                }

                copySeiInfo(pCtx, pVencH264Sei->enPayLoadType);
            }
            else
            {
                int idex;
                MHAL_VENC_ParamH265Sei_t *pVencH265Sei = (MHAL_VENC_ParamH265Sei_t *)pstParam;

                if (VEN_CHECK_VERSION(pVencH265Sei, MHAL_VENC_ParamH265Sei_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVencH265Sei->enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
                {
                    h265_buffering_priod_t *pH265SeiMsg = &pCtx->stH265SeiMessage.buffering_priod;

                    pH265SeiMsg->b_enable = 1;
                    pH265SeiMsg->irap_cpb_params_present_flag = pVencH265Sei->stSeiBufferingPeriod.u8IrapCpbParamsPresentFlag;
                    pH265SeiMsg->cpb_delay_offset = pVencH265Sei->stSeiBufferingPeriod.u32CpbDelayOffset;
                    pH265SeiMsg->dpb_delay_offset = pVencH265Sei->stSeiBufferingPeriod.u32DpbDelayOffset;
                    pH265SeiMsg->concatenation_flag = pVencH265Sei->stSeiBufferingPeriod.u8ConcatenationFlag;
                    pH265SeiMsg->au_cpb_removal_delay_delta_minus1 =
                        pVencH265Sei->stSeiBufferingPeriod.u32AuCpbRemovalDelayDeltaMinus1;
                    for (idex = 0; idex < 4; idex++)
                    {
                        pH265SeiMsg->nal_initial_cpb_removal_delay[idex] =
                            pVencH265Sei->stSeiBufferingPeriod.u32NalInitialCpbRemovalDelay[idex];
                        pH265SeiMsg->nal_initial_cpb_removal_offset[idex] =
                            pVencH265Sei->stSeiBufferingPeriod.u32NalInitialCpbRemovalOffset[idex];
                        pH265SeiMsg->nal_initial_alt_cpb_removal_delay[idex] =
                            pVencH265Sei->stSeiBufferingPeriod.u32NalInitialAltCpbRemovalDelay[idex];
                        pH265SeiMsg->nal_initial_alt_cpb_removal_offset[idex] =
                            pVencH265Sei->stSeiBufferingPeriod.u32NalInitialAltCpbRemovalOffset[idex];
                    }
                }
                else if (pVencH265Sei->enPayLoadType == E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
                {
                    h265_pic_timing_t *pH265SeiMsg = &pCtx->stH265SeiMessage.pic_timing;

                    pH265SeiMsg->b_enable = 1;
                    pH265SeiMsg->pic_struct = 0;
                    pH265SeiMsg->source_scan_type = 0;
                    pH265SeiMsg->duplicate_flag = 0;
                    pH265SeiMsg->au_cpb_removal_delay_minus1 = pVencH265Sei->stSeiPicTiming.u32AuCpbRemovalDelayMinus1;
                    pH265SeiMsg->pic_dpb_output_delay = pVencH265Sei->stSeiPicTiming.u32PicDpbOutputDelay;
                    pH265SeiMsg->pic_dpb_output_du_delay = pVencH265Sei->stSeiPicTiming.u32PicDpbOutputDuDelay;
                    pH265SeiMsg->num_decoding_units_minus1 = pVencH265Sei->stSeiPicTiming.u32NumDecodingUnitsMinus1;
                    pH265SeiMsg->du_common_cpb_removal_delay_flag =
                        pVencH265Sei->stSeiPicTiming.u8DuCommonCpbRemovalDelayFlag;
                    pH265SeiMsg->du_common_cpb_removal_delay_increment_minus1 =
                        pVencH265Sei->stSeiPicTiming.u32DuCommonCpbRemovalDelayIncrementMinus1;
                    for (idex = 0; idex < 4; idex++)
                    {
                        pH265SeiMsg->num_nalus_in_du_minus1[idex] = pVencH265Sei->stSeiPicTiming.u32NumNalusInDuMinus1[idex];
                        pH265SeiMsg->du_cpb_removal_delay_increment_minus1[idex] =
                            pVencH265Sei->stSeiPicTiming.u32DuCpbRemovalDelayIncrementMinus1[idex];
                    }
                }
                else
                {
                    VEN_ERR("Unsupport Sei payLoad Type:%d\n", pVencH265Sei->enPayLoadType);
                }

                copySeiInfo(pCtx, pVencH265Sei->enPayLoadType);
            }
            break;

        case E_MHAL_VENC_REC_REF_RING_ENABLE:
        {
            MHAL_VENC_RecRefRing_t *pVEncEnableRecRefRing = (MHAL_VENC_RecRefRing_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncEnableRecRefRing, MHAL_VENC_RecRefRing_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (!pVEncEnableRecRefRing->bEnable)
            {
                pstOpenPara->inPlaceBufferMode = 0;
            }
            else
            {
                if (!pstOpenPara->inPlaceBufferMode && pCtx->eRefLayerMode != 1)
                    pstOpenPara->inPlaceBufferMode = 1;
                pstOpenPara->u32IFrmSizeThr = 0;
                pstOpenPara->u32PFrmSizeThr = 0;
            }

            pCtx->recRefRingEnable = pVEncEnableRecRefRing->bEnable;
        }
        break;

        case E_MHAL_VENC_INTRA_REFRESH:
        {
            MHAL_VENC_IntraRefresh_t *pVEncIntraRefreshCfg = (MHAL_VENC_IntraRefresh_t *)pstParam;
            int intraRefreshMode;
            unsigned int intraMbRefreshArg;

            if (VEN_CHECK_VERSION(pVEncIntraRefreshCfg, MHAL_VENC_IntraRefresh_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            intraRefreshMode = pVEncIntraRefreshCfg->bEnable ? 1 : 0;
            intraMbRefreshArg = pVEncIntraRefreshCfg->u32RefreshLineNum;
            if (pstOpenPara->bitstreamFormat)
                intraMbRefreshArg = (intraMbRefreshArg + 1) >> 1;
            if (intraMbRefreshArg == 0)
                intraRefreshMode = 0;

            if (intraMbRefreshArg * pCtx->intraPeriod < pCtx->u32MbsH)
            {
                VEN_ERR("intraforce line:%d * gop:%d must >= Mb Height:%d\n", intraMbRefreshArg, pCtx->intraPeriod,
                        pCtx->u32MbsH);
                break;
            }

            if (pWaveParam->intraRefreshMode != intraRefreshMode || pWaveParam->intraRefreshArg != intraMbRefreshArg)
            {
                pWaveParam->intraRefreshMode = intraRefreshMode;
                pWaveParam->intraRefreshArg = intraMbRefreshArg;

                pWaveParam->intraMbRefreshMode = intraRefreshMode;
                pWaveParam->intraMbRefreshArg = intraMbRefreshArg;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x40;

                pCtx->frameIdx = 0;
            }
        }
        break;

        case E_MHAL_VENC_264_PROFILE:
        {
            MHAL_VENC_ParamH264Profile_t *pVEncH264Profile = (MHAL_VENC_ParamH264Profile_t *)pstParam;
            int profile;

            if (VEN_CHECK_VERSION(pVEncH264Profile, MHAL_VENC_ParamH264Profile_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncH264Profile->eProfile == E_MHAL_VENC_264_PROFILE_BP)
                profile = 0;
            else if (pVEncH264Profile->eProfile == E_MHAL_VENC_264_PROFILE_MP)
                profile = 1;
            else
                profile = 2;

            if (pWaveParam->profile == profile)
                break;

            pWaveParam->profile = profile;
            if (profile == 0 && (pWaveParam->entropyCodingMode != 0 || pWaveParam->transform8x8Enable != 0))
            {
                pWaveParam->entropyCodingMode = 0;
                pWaveParam->transform8x8Enable = 0;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x1;
            }
            else if (profile == 1 && (pWaveParam->entropyCodingMode != 1 || pWaveParam->transform8x8Enable != 0))
            {
                pWaveParam->entropyCodingMode = 1;
                pWaveParam->transform8x8Enable = 0;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x1;
            }
            else if (profile == 2 && (pWaveParam->entropyCodingMode != 1 || pWaveParam->transform8x8Enable != 1))
            {
                pWaveParam->entropyCodingMode = 1;
                pWaveParam->transform8x8Enable = 1;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x1;
            }

            if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                pstOpenPara->enable_option |= 0x8;

            pCtx->frameIdx = 0;
        }
        break;

        case E_MHAL_VENC_INPUT_MODE:
        {
            MHAL_VENC_InPutMode_t *pVencInputMode = (MHAL_VENC_InPutMode_t *)pstParam;

            if (VEN_CHECK_VERSION(pVencInputMode, MHAL_VENC_InPutMode_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVencInputMode->eInputMode == E_MHAL_VENC_INPUT_RING)
            {
                pstOpenPara->subFrameSyncEnable = 1;
                pCtx->pOpenInfo->subFrameSyncMode = 0;
                pstOpenPara->u32IFrmSizeThr = 0;
                pstOpenPara->u32PFrmSizeThr = 0;
                if (pVencInputMode->eBufMode == E_MHAL_VENC_RING_BUFFER_HALF)
                    pCtx->pOpenInfo->subFrameSyncMode |= 2;
            }
            else
            {
                pstOpenPara->subFrameSyncEnable = 0;
                pCtx->pOpenInfo->subFrameSyncMode = 0;
            }
        }
        break;

        case E_MHAL_VENC_264_DBLK:
        case E_MHAL_VENC_265_DBLK:
            if (eType == E_MHAL_VENC_264_DBLK)
            {
                MHAL_VENC_ParamH264Dblk_t *pVEncDblk = (MHAL_VENC_ParamH264Dblk_t *)pstParam;

                if (VEN_CHECK_VERSION(pVEncDblk, MHAL_VENC_ParamH264Dblk_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVEncDblk->disable_deblocking_filter_idc == pWaveParam->disableDeblk
                    && pVEncDblk->slice_beta_offset_div2 == pWaveParam->betaOffsetDiv2
                    && pVEncDblk->slice_alpha_c0_offset_div2 == pWaveParam->tcOffsetDiv2)
                    break;

                pWaveParam->disableDeblk = pVEncDblk->disable_deblocking_filter_idc;
                pWaveParam->betaOffsetDiv2 = pVEncDblk->slice_beta_offset_div2;
                pWaveParam->tcOffsetDiv2 = pVEncDblk->slice_alpha_c0_offset_div2;
                pWaveParam->lfCrossSliceBoundaryEnable = 1;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x1;

                pCtx->frameIdx = 0;
            }
            else
            {
                MS_U32 disable_deblocking_filter_idc;
                MHAL_VENC_ParamH265Dblk_t *pVEncDblk = (MHAL_VENC_ParamH265Dblk_t *)pstParam;

                if (VEN_CHECK_VERSION(pVEncDblk, MHAL_VENC_ParamH265Dblk_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pWaveParam->disableDeblk == 0 && pWaveParam->lfCrossSliceBoundaryEnable == 1)
                    disable_deblocking_filter_idc = 0;
                else if (pWaveParam->disableDeblk == 1 && pWaveParam->lfCrossSliceBoundaryEnable == 0)
                    disable_deblocking_filter_idc = 1;
                else if (pWaveParam->disableDeblk == 0 && pWaveParam->lfCrossSliceBoundaryEnable == 0)
                    disable_deblocking_filter_idc = 2;
                else
                    disable_deblocking_filter_idc = 0xFF;

                if (pVEncDblk->disable_deblocking_filter_idc == disable_deblocking_filter_idc
                    && pWaveParam->tcOffsetDiv2 == pVEncDblk->slice_tc_offset_div2
                    && pWaveParam->betaOffsetDiv2 == pVEncDblk->slice_beta_offset_div2)
                    break;

                if (pVEncDblk->disable_deblocking_filter_idc == 0)
                {
                    pWaveParam->disableDeblk = 0;
                    pWaveParam->lfCrossSliceBoundaryEnable = 1;
                }
                else if (pVEncDblk->disable_deblocking_filter_idc == 1)
                {
                    pWaveParam->disableDeblk = 1;
                    pWaveParam->lfCrossSliceBoundaryEnable = 0;
                }
                else if (pVEncDblk->disable_deblocking_filter_idc == 2)
                {
                    pWaveParam->disableDeblk = 0;
                    pWaveParam->lfCrossSliceBoundaryEnable = 0;
                }
                else
                {
                    VEN_ERR("not support mode disable_deblocking_filter_idc:%d [0,2]\n",
                            pVEncDblk->disable_deblocking_filter_idc);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                pWaveParam->betaOffsetDiv2 = pVEncDblk->slice_beta_offset_div2;
                pWaveParam->tcOffsetDiv2 = pVEncDblk->slice_tc_offset_div2;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x1;

                pCtx->frameIdx = 0;
            }
            break;

        case E_MHAL_VENC_264_ENTROPY:
        {
            MHAL_VENC_ParamH264Entropy_t *pVEncEntropy = (MHAL_VENC_ParamH264Entropy_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncEntropy, MHAL_VENC_ParamH264Entropy_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncEntropy->u32EntropyEncModeI != pVEncEntropy->u32EntropyEncModeP)
            {
                VEN_WRN("not support u32EntropyEncModeI(%d) != u32EntropyEncModeP(%d).\n",
                        pVEncEntropy->u32EntropyEncModeI, pVEncEntropy->u32EntropyEncModeP);
                break;
            }

            if (pWaveParam->profile == 0)
            {
                if (pVEncEntropy->u32EntropyEncModeI)
                {
                    VEN_WRN("Baseline profile don't support cabac!\n");
                    break;
                }
                pWaveParam->entropyCodingMode = pVEncEntropy->u32EntropyEncModeI;
                pCtx->frameIdx = 0;
            }
            else
            {
                if (pWaveParam->entropyCodingMode == pVEncEntropy->u32EntropyEncModeI)
                    break;

                pWaveParam->entropyCodingMode = pVEncEntropy->u32EntropyEncModeI;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x1;

                pCtx->frameIdx = 0;
            }
        }
        break;

        case E_MHAL_VENC_264_INTRA_PRED:
        {
            MHAL_VENC_ParamH264IntraPred_t *pVEncIntraPred = (MHAL_VENC_ParamH264IntraPred_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncIntraPred, MHAL_VENC_ParamH264IntraPred_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pWaveParam->constIntraPredFlag != pVEncIntraPred->bConstrainedIntraPredFlag)
            {
                pWaveParam->constIntraPredFlag = pVEncIntraPred->bConstrainedIntraPredFlag;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x1;
            }

            if (pWaveParam->cu16IntraDeltaRate != pVEncIntraPred->u32Intra16x16Penalty
                || pWaveParam->pu04DeltaRate != pVEncIntraPred->u32Intra4x4Penalty)
            {
                pWaveParam->cu16IntraDeltaRate = pVEncIntraPred->u32Intra16x16Penalty;
                pWaveParam->pu04DeltaRate = pVEncIntraPred->u32Intra4x4Penalty;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x200000;
            }
        }
        break;

        case E_MHAL_VENC_265_INTRA_PRED:
        {
            MHAL_VENC_ParamH265IntraPred_t *pVEncIntraPred = (MHAL_VENC_ParamH265IntraPred_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncIntraPred, MHAL_VENC_ParamH265IntraPred_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pWaveParam->constIntraPredFlag != pVEncIntraPred->bConstrainedIntraPredFlag)
            {
                pWaveParam->constIntraPredFlag = pVEncIntraPred->bConstrainedIntraPredFlag;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x1;
            }

            if (pWaveParam->cu32IntraDeltaRate != pVEncIntraPred->u32Intra32x32Penalty
                || pWaveParam->cu16IntraDeltaRate != pVEncIntraPred->u32Intra16x16Penalty
                || pWaveParam->cu08IntraDeltaRate != pVEncIntraPred->u32Intra8x8Penalty)
            {
                pWaveParam->cu32IntraDeltaRate = pVEncIntraPred->u32Intra32x32Penalty;
                pWaveParam->cu16IntraDeltaRate = pVEncIntraPred->u32Intra16x16Penalty;
                pWaveParam->cu08IntraDeltaRate = pVEncIntraPred->u32Intra8x8Penalty;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x200000;
            }

            if (pVEncIntraPred->bIntra32x32PredEn != ((pWaveParam->cuSizeMode & 7) >> 2))
            {
                pWaveParam->cuSizeMode = (pVEncIntraPred->bIntra32x32PredEn == 1) ? (pWaveParam->cuSizeMode | 4)
                                                                   : (pWaveParam->cuSizeMode & ~4);
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x40000;
            }

            if (pVEncIntraPred->bIntra16x16PredEn != ((pWaveParam->cuSizeMode & 3) >> 1))
            {
                pWaveParam->cuSizeMode = (pVEncIntraPred->bIntra16x16PredEn == 1) ? (pWaveParam->cuSizeMode | 2)
                                                                   : (pWaveParam->cuSizeMode & ~2);
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x40000;
            }

            if (pVEncIntraPred->bIntra8x8PredEn != ((pWaveParam->cuSizeMode & 1)))
            {
                pWaveParam->cuSizeMode = (pVEncIntraPred->bIntra8x8PredEn == 1) ? (pWaveParam->cuSizeMode | 1)
                                                                   : (pWaveParam->cuSizeMode & ~1);
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x40000;
            }
        }
        break;

        case E_MHAL_VENC_264_INTER_PRED:
            VEN_WRN("[%s %d]. venc3.0 do not support this para now. eType=0x%x\n", __FUNCTION__, 4354, eType);
            break;

        case E_MHAL_VENC_265_INTER_PRED:
        {
            MHAL_VENC_ParamH265InterPred_t *pVEncInterPred = (MHAL_VENC_ParamH265InterPred_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncInterPred, MHAL_VENC_ParamH265InterPred_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pWaveParam->cu32InterDeltaRate != pVEncInterPred->u32Inter32x32Penalty
                || pWaveParam->cu16InterDeltaRate != pVEncInterPred->u32Inter16x16Penalty
                || pWaveParam->cu08InterDeltaRate != pVEncInterPred->u32Inter8x8Penalty)
            {
                pWaveParam->cu32InterDeltaRate = pVEncInterPred->u32Inter32x32Penalty;
                pWaveParam->cu16InterDeltaRate = pVEncInterPred->u32Inter16x16Penalty;
                pWaveParam->cu08InterDeltaRate = pVEncInterPred->u32Inter8x8Penalty;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x200000;
            }
        }
        break;

        case E_MHAL_VENC_264_I_SPLIT_CTL:
        case E_MHAL_VENC_265_I_SPLIT_CTL:
        {
            MHAL_VENC_ParamSplit_t *pVEncSplit = (MHAL_VENC_ParamSplit_t *)pstParam;
            int sliceMode;
            int sliceArg;

            sliceArg = pCtx->u32MbsW * ((eType == E_MHAL_VENC_264_I_SPLIT_CTL) ? pVEncSplit->u32SliceRowCount
                                                                               : (pVEncSplit->u32SliceRowCount + 1) >> 1);
            sliceMode = pVEncSplit->bSplitEnable;
            if (sliceArg == 0)
                sliceMode = 0;

            if (sliceMode && (pVEncSplit->u32SliceRowCount & 0x1) && eType == E_MHAL_VENC_265_I_SPLIT_CTL)
                VEN_WRN("H265 multislice unit is 64x64, will change slice rows from [%d] to [%d].\n",
                        pVEncSplit->u32SliceRowCount, sliceArg * 2 / pCtx->u32MbsW);

            if (VEN_CHECK_VERSION(pVEncSplit, MHAL_VENC_ParamSplit_t, 2))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (eType == E_MHAL_VENC_264_I_SPLIT_CTL)
            {
                if (pWaveParam->avcSliceMode != sliceMode || pWaveParam->avcSliceArg != sliceArg)
                {
                    pWaveParam->avcSliceMode = sliceMode;
                    pWaveParam->avcSliceArg = sliceArg;
                    pCtx->encParam.vcpuHostLowLatencyEn = pVEncSplit->bSliceIrqEnable;
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10000;
                }
            }
            else if (eType == E_MHAL_VENC_265_I_SPLIT_CTL)
            {
                if (pWaveParam->independSliceMode != sliceMode || pWaveParam->independSliceModeArg != sliceArg)
                {
                    pWaveParam->independSliceMode = sliceMode;
                    pWaveParam->independSliceModeArg = sliceArg;
                    pCtx->encParam.vcpuHostLowLatencyEn = pVEncSplit->bSliceIrqEnable;
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x10000;
                }
            }

            if (pCtx->encParam.vcpuHostLowLatencyEn && (pstOpenPara->u32IFrmSizeThr || pstOpenPara->u32PFrmSizeThr))
            {
                VEN_WRN("Open multi slice, can't support re-encode now\n");
                pstOpenPara->u32IFrmSizeThr = 0;
                pstOpenPara->u32PFrmSizeThr = 0;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x10;
            }
        }
        break;

        case E_MHAL_VENC_264_TRANS:
        {
            MHAL_VENC_ParamH264Trans_t *pVEncTrans = (MHAL_VENC_ParamH264Trans_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncTrans, MHAL_VENC_ParamH264Trans_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncTrans->s32ChromaQpIndexOffset < -12 || pVEncTrans->s32ChromaQpIndexOffset > 12)
            {
                VEN_ERR("s32ChromaQpIndexOffset:%d Range [-12, 12]\n", pVEncTrans->s32ChromaQpIndexOffset);
                break;
            }

            pWaveParam->chromaCbQpOffset = pVEncTrans->s32ChromaQpIndexOffset;
            pWaveParam->chromaCrQpOffset = pVEncTrans->s32ChromaQpIndexOffset;
            if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                pstOpenPara->enable_option |= 0x1;

            pCtx->frameIdx = 0;
        }
        break;

        case E_MHAL_VENC_265_TRANS:
        {
            MHAL_VENC_ParamH265Trans_t *pVEncTrans = (MHAL_VENC_ParamH265Trans_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncTrans, MHAL_VENC_ParamH265Trans_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncTrans->s32CbQpOffset < -12 || pVEncTrans->s32CbQpOffset > 12 || pVEncTrans->s32CrQpOffset < -12
                || pVEncTrans->s32CrQpOffset > 12)
            {
                VEN_ERR("s32CrQpOffset:%d and  s32CrQpOffset:%d Range [-12, 12]\n", pVEncTrans->s32CbQpOffset,
                        pVEncTrans->s32CrQpOffset);
                break;
            }

            pWaveParam->chromaCbQpOffset = pVEncTrans->s32CbQpOffset;
            pWaveParam->chromaCrQpOffset = pVEncTrans->s32CrQpOffset;
            if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                pstOpenPara->enable_option |= 0x1;

            pCtx->frameIdx = 0;
        }
        break;

        case E_MHAL_VENC_264_VUI:
        case E_MHAL_VENC_265_VUI:
        {
            int idex;

            allocInstCommonInfo(pCtx, pstOpenPara->bitstreamFormat);
            if (!phostEncConfig->vbVuiBuf.phys_addr || !phostEncConfig->vbVuiBuf.virt_addr)
            {
                VEN_ERR("%s:%d vui buf error.\n", __FUNCTION__, 4554);
                break;
            }

            pstOpenPara->encodeVuiRbsp = 1;
            pstOpenPara->vuiRbspDataSize = phostEncConfig->vbVuiBuf.size;
            pstOpenPara->vuiRbspDataAddr = phostEncConfig->vbVuiBuf.phys_addr;
            pstOpenPara->enable_option |= 0x20;
            if (eType == E_MHAL_VENC_264_VUI)
            {
                MHAL_VENC_ParamH264Vui_t *pVEncVui = (MHAL_VENC_ParamH264Vui_t *)pstParam;
                h264_vui_t *pstVui = &pCtx->stAvcVuiInfo;

                pstVui->st_aspect_ratio_info.b_aspect_ratio_info_present_flag =
                    pVEncVui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
                pstVui->st_aspect_ratio_info.i_aspect_ratio_idc = pVEncVui->stVuiAspectRatio.u8AspectRatioIdc;
                pstVui->st_aspect_ratio_info.i_sar_w = pVEncVui->stVuiAspectRatio.u16SarWidth;
                pstVui->st_aspect_ratio_info.i_sar_h = pVEncVui->stVuiAspectRatio.u16SarHeight;
                pstVui->st_overscan_info.b_overscan_info_present_flag = pVEncVui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
                pstVui->st_overscan_info.b_overscan_appropriate_flag = pVEncVui->stVuiAspectRatio.u8OverscanAppropriateFlag;

                pstVui->st_timing_info.b_timing_info_pres = pVEncVui->stVuiTimeInfo.u8TimingInfoPresentFlag;
                pstVui->st_timing_info.i_num_units_in_tick = pVEncVui->stVuiTimeInfo.u32NumUnitsInTick;
                pstVui->st_timing_info.i_time_scale = pVEncVui->stVuiTimeInfo.u32TimeScale;
                pstVui->st_timing_info.b_fixed_frame_rate = pVEncVui->stVuiTimeInfo.u8FixedFrameRateFlag;

                pstVui->st_video_signal.b_video_signal_pres = pVEncVui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
                pstVui->st_video_signal.i_video_format = pVEncVui->stVuiVideoSignal.u8VideoFormat;
                pstVui->st_video_signal.b_video_full_range = pVEncVui->stVuiVideoSignal.u8VideoFullRangeFlag;
                pstVui->st_video_signal.b_colour_desc_pres = pVEncVui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
                pstVui->st_video_signal.i_colour_primaries = pVEncVui->stVuiVideoSignal.u8ColourPrimaries;
                pstVui->st_video_signal.i_transf_character = pVEncVui->stVuiVideoSignal.u8TransferCharacteristics;
                pstVui->st_video_signal.i_matrix_coeffs = pVEncVui->stVuiVideoSignal.u8MatrixCoefficients;

                pstVui->st_nal_hrd.nal_hrd_parameters_present_flag = pVEncVui->stVuiNalHrd.u8HrdParametersPresentFlag;
                pstVui->st_nal_hrd.nal_cpb_cnt_minus1 = pVEncVui->stVuiNalHrd.u8CpbCntMinus1;
                pstVui->st_nal_hrd.nal_bit_rate_scale = pVEncVui->stVuiNalHrd.u32BitRateScale;
                pstVui->st_nal_hrd.nal_cpb_size_scale = pVEncVui->stVuiNalHrd.u32CpbSizeScale;
                for (idex = 0; idex < 4; idex++)
                {
                    pstVui->st_nal_hrd.nal_bit_rate_value_minus1[idex] = pVEncVui->stVuiNalHrd.u32BitRateValueMinus1[idex];
                    pstVui->st_nal_hrd.nal_cpb_size_value_minus1[idex] = pVEncVui->stVuiNalHrd.u32CpbSizeValueMinus1[idex];
                    pstVui->st_nal_hrd.nal_vbr_cbr_flag[idex] = pVEncVui->stVuiNalHrd.u8CbrFlag[idex];
                }
                pstVui->st_nal_hrd.nal_initial_cpb_removal_delay_length_minus1 =
                    pVEncVui->stVuiNalHrd.u32InitialCpbRemovalDelayLengthMinus1 & 0x1F;
                pstVui->st_nal_hrd.nal_cpb_removal_delay_length_minus1 =
                    pVEncVui->stVuiNalHrd.u32CpbRemovalDelayLengthMinus1 & 0x1F;
                pstVui->st_nal_hrd.nal_dpb_output_delay_length_minus1 =
                    pVEncVui->stVuiNalHrd.u32DpbOutputDelayLengthMinus1 & 0x1F;

                pstVui->low_delay_hrd_flag = pVEncVui->u8LowDelayHrdFlag;
                pstVui->st_bit_restric.bitstream_restriction_flag =
                    pVEncVui->stBitStreamRestriction.u8BitSreamRstrictionFlag;
                pstVui->st_bit_restric.motion_vectors_over_pic_boundaries_flag =
                    pVEncVui->stBitStreamRestriction.u8MotionVectorsOverPicBoundariesFlag;
                pstVui->st_bit_restric.max_bits_per_mb_denom = pVEncVui->stBitStreamRestriction.u32MaxBitsPerMbDenom;
                pstVui->st_bit_restric.max_bytes_per_pic_denom = pVEncVui->stBitStreamRestriction.u32MaxBytesPerPicDenom;

                if (pstVui->st_timing_info.b_timing_info_pres
                    && (!pstVui->st_timing_info.i_num_units_in_tick || !pstVui->st_timing_info.i_time_scale))
                {
                    pstVui->st_timing_info.i_num_units_in_tick = 1001;
                    pstVui->st_timing_info.i_time_scale =
                        pstVui->st_timing_info.i_num_units_in_tick * pstOpenPara->frameRateInfoV2.frameRateInfoNum
                        / (pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 2;
                }

                if (pCtx->eRefLayerMode == 2)
                    pstVui->st_bit_restric.max_dec_frame_buffering = 2;
                else
                    pstVui->st_bit_restric.max_dec_frame_buffering = 1;
            }
            else
            {
                MHAL_VENC_ParamH265Vui_t *pVEncVui = (MHAL_VENC_ParamH265Vui_t *)pstParam;
                h265_vui_t *pstVui = &pCtx->stHevcVuiInfo;

                pstVui->st_aspect_ratio_info.b_aspect_ratio_info_present_flag =
                    pVEncVui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
                pstVui->st_aspect_ratio_info.i_aspect_ratio_idc = pVEncVui->stVuiAspectRatio.u8AspectRatioIdc;
                pstVui->st_aspect_ratio_info.i_sar_w = pVEncVui->stVuiAspectRatio.u16SarWidth;
                pstVui->st_aspect_ratio_info.i_sar_h = pVEncVui->stVuiAspectRatio.u16SarHeight;
                pstVui->st_overscan_info.b_overscan_info_present_flag = pVEncVui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
                pstVui->st_overscan_info.b_overscan_appropriate_flag = pVEncVui->stVuiAspectRatio.u8OverscanAppropriateFlag;

                pstVui->st_timing_info.b_timing_info_pres = pVEncVui->stVuiTimeInfo.u8TimingInfoPresentFlag;
                pstVui->st_timing_info.i_num_units_in_tick = pVEncVui->stVuiTimeInfo.u32NumUnitsInTick;
                pstVui->st_timing_info.i_time_scale = pVEncVui->stVuiTimeInfo.u32TimeScale;
                pstVui->st_timing_info.poc_proportional_to_timing_flag =
                    pVEncVui->stVuiTimeInfo.u8PocProportionalToTimingFlag;
                pstVui->st_timing_info.i_num_ticks_poc_diff_one_minus1 = pVEncVui->stVuiTimeInfo.u32NumTicksPocDiffOneMinus1;
                pstVui->st_timing_info.b_hrd_parameters_pres = pVEncVui->stVuiTimeInfo.u8HrdParametersPresentFlag;

                pstVui->st_video_signal.b_video_signal_pres = pVEncVui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
                pstVui->st_video_signal.i_video_format = pVEncVui->stVuiVideoSignal.u8VideoFormat;
                pstVui->st_video_signal.b_video_full_range = pVEncVui->stVuiVideoSignal.u8VideoFullRangeFlag;
                pstVui->st_video_signal.b_colour_desc_pres = pVEncVui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
                pstVui->st_video_signal.i_colour_primaries = pVEncVui->stVuiVideoSignal.u8ColourPrimaries;
                pstVui->st_video_signal.i_transf_character = pVEncVui->stVuiVideoSignal.u8TransferCharacteristics;
                pstVui->st_video_signal.i_matrix_coeffs = pVEncVui->stVuiVideoSignal.u8MatrixCoefficients;

                pstVui->st_hrd.nal_hrd_parameters_present_flag = pVEncVui->stVuiHrd.u8NalHrdParametersPresentFlag;
                pstVui->st_hrd.vcl_hrd_parameters_present_flag = pVEncVui->stVuiHrd.u8VclHrdParametersPresentFlag;
                if (pVEncVui->stVuiHrd.u8NalHrdParametersPresentFlag || pVEncVui->stVuiHrd.u8VclHrdParametersPresentFlag)
                {
                    pstVui->st_hrd.sub_pic_hrd_params_present_flag = pVEncVui->stVuiHrd.u8SubPicHrdParamsPresentFlag;
                    pstVui->st_hrd.tick_divisor_minus2 = pVEncVui->stVuiHrd.u32TickDivisorMinus2;
                    pstVui->st_hrd.du_cpb_removal_delay_increment_length_minus1 =
                        pVEncVui->stVuiHrd.u32DuCpbRemovalDelayIncrementLengthMinus1 & 0x1F;
                    pstVui->st_hrd.sub_pic_cpb_params_in_pic_timing_sei_flag =
                        pVEncVui->stVuiHrd.u8SubPicCpbParamsInPicTimingSeiFlag;
                    pstVui->st_hrd.dpb_output_delay_du_length_minus1 =
                        pVEncVui->stVuiHrd.u32DpbOutputDelayDuLengthMinus1 & 0x1F;
                    pstVui->st_hrd.bit_rate_scale = pVEncVui->stVuiHrd.u32BitRateScale;
                    pstVui->st_hrd.cpb_size_scale = pVEncVui->stVuiHrd.u32CpbSizeScale;
                    pstVui->st_hrd.cpb_size_du_scale = pVEncVui->stVuiHrd.u32cpbSizeDuScale;
                    pstVui->st_hrd.initial_cpb_removal_delay_length_minus1 =
                        pVEncVui->stVuiHrd.u32InitialCpbRemovalDelayLengthMinus1 & 0x1F;
                    pstVui->st_hrd.au_cpb_removal_delay_length_minus1 =
                        pVEncVui->stVuiHrd.u32AuCpbRemovalDelayLengthMinus1 & 0x1F;
                    pstVui->st_hrd.dpb_output_delay_length_minus1 = pVEncVui->stVuiHrd.u32DpbOutputDelayLengthMinus1 & 0x1F;
                    for (idex = 0; idex < 4; idex++)
                    {
                        pstVui->st_hrd.fixed_pic_rate_general_flag[idex] = pVEncVui->stVuiHrd.u8FixedPicRateGeneralFlag[idex];
                        pstVui->st_hrd.fixed_pic_rate_within_cvs_flag[idex] =
                            pVEncVui->stVuiHrd.u8FixedPicRateWithinCvsFlag[idex];
                        pstVui->st_hrd.elemental_duration_in_tc_minus1[idex] =
                            pVEncVui->stVuiHrd.u32ElementalDurationInTcMinus1[idex];
                        pstVui->st_hrd.low_delay_hrd_flag[idex] = pVEncVui->stVuiHrd.u8LowDelayHrdFlag[idex];
                        pstVui->st_hrd.cpb_cnt_minus1[idex] = pVEncVui->stVuiHrd.u32CpbCntMinus1[idex];

                        pstVui->st_hrd.st_sublayer_nal_hrd.bit_rate_value_minus1[idex] =
                            pVEncVui->stVuiHrd.stSubLayerNalHrd.u32BitRateValueMinus1[idex];
                        pstVui->st_hrd.st_sublayer_nal_hrd.cpb_size_value_minus1[idex] =
                            pVEncVui->stVuiHrd.stSubLayerNalHrd.u32CpbSizeValueMinus1[idex];
                        pstVui->st_hrd.st_sublayer_nal_hrd.cpb_size_du_value_minus1[idex] =
                            pVEncVui->stVuiHrd.stSubLayerNalHrd.u32CpbSizeDuValuMinus1[idex];
                        pstVui->st_hrd.st_sublayer_nal_hrd.bit_rate_du_value_minus1[idex] =
                            pVEncVui->stVuiHrd.stSubLayerNalHrd.u32BitRateDuValueMinus1[idex];
                        pstVui->st_hrd.st_sublayer_nal_hrd.cbr_flag[idex] = pVEncVui->stVuiHrd.stSubLayerNalHrd.u8CbrFlag[idex];

                        pstVui->st_hrd.st_sublayer_vcl_hrd.bit_rate_value_minus1[idex] =
                            pVEncVui->stVuiHrd.stSubLayerVclHrd.u32BitRateValueMinus1[idex];
                        pstVui->st_hrd.st_sublayer_vcl_hrd.cpb_size_value_minus1[idex] =
                            pVEncVui->stVuiHrd.stSubLayerVclHrd.u32CpbSizeValueMinus1[idex];
                        pstVui->st_hrd.st_sublayer_vcl_hrd.cpb_size_du_value_minus1[idex] =
                            pVEncVui->stVuiHrd.stSubLayerVclHrd.u32CpbSizeDuValuMinus1[idex];
                        pstVui->st_hrd.st_sublayer_vcl_hrd.bit_rate_du_value_minus1[idex] =
                            pVEncVui->stVuiHrd.stSubLayerVclHrd.u32BitRateDuValueMinus1[idex];
                        pstVui->st_hrd.st_sublayer_vcl_hrd.cbr_flag[idex] = pVEncVui->stVuiHrd.stSubLayerVclHrd.u8CbrFlag[idex];
                    }
                }

                if (pstVui->st_timing_info.b_timing_info_pres
                    && (!pstVui->st_timing_info.i_num_units_in_tick || !pstVui->st_timing_info.i_time_scale))
                {
                    pstVui->st_timing_info.i_num_units_in_tick = 1001;
                    pstVui->st_timing_info.i_time_scale =
                        pstVui->st_timing_info.i_num_units_in_tick * pstOpenPara->frameRateInfoV2.frameRateInfoNum
                        / (pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1);
                }

                pstVui->st_bit_restric.bitstream_restriction_flag =
                    pVEncVui->stBitStreamRestriction.u8BitSreamRstrictionFlag;
                pstVui->st_bit_restric.tiles_fixed_structure_flag =
                    pVEncVui->stBitStreamRestriction.u8TilesFixedStructureFlag;
                pstVui->st_bit_restric.motion_vectors_over_pic_boundaries_flag =
                    pVEncVui->stBitStreamRestriction.u8MotionVectorsOverPicBoundariesFlag;
                pstVui->st_bit_restric.restricted_ref_pic_lists_flag =
                    pVEncVui->stBitStreamRestriction.u8RestrictedRefPicListsFlag;
                pstVui->st_bit_restric.min_spatial_segmentation_idc =
                    pVEncVui->stBitStreamRestriction.u32MinSpatialSegmentationIdc;
                pstVui->st_bit_restric.max_bytes_per_pic_denom = pVEncVui->stBitStreamRestriction.u32MaxBytesPerPicDenom;
                pstVui->st_bit_restric.max_bits_per_mb_denom = pVEncVui->stBitStreamRestriction.u32MaxBitsPerCuDenom;
            }

            if (copyVuiInfo(pCtx))
            {
                pstOpenPara->encodeVuiRbsp = 0;
            }
        }
        break;

        case E_MHAL_VENC_MD_INFO:
        {
            MHAL_VENC_MD_INFO_t *pVEncMdInfo = (MHAL_VENC_MD_INFO_t *)pstParam;
            MS_U16 *pu16SadRangeRatio;
            MS_U16 u16MdPercentage = 0;
            int i;
            int avbr_sad_thd;

            if (VEN_CHECK_VERSION(pVEncMdInfo, MHAL_VENC_MD_INFO_t, 2))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pu16SadRangeRatio = pVEncMdInfo->u16SadRangeRatio;
            if (pu16SadRangeRatio == NULL)
            {
                VEN_ERR("MD info NULL");
                break;
            }

            avbr_sad_thd = iClip3(1, 16, AVBR_SAD_THD);
            for (i = 0; i < avbr_sad_thd; i++)
                u16MdPercentage += pu16SadRangeRatio[i];

            if (u16MdPercentage <= 256)
            {
                phostEncConfig->md_percentage = 100 - (100 * u16MdPercentage) / 256;
                phostEncConfig->md_info_period = 15;
            }
            else
            {
                VEN_ERR("MD info invalid {%d %d...}\n", pVEncMdInfo->u16SadRangeRatio[0], pVEncMdInfo->u16SadRangeRatio[1]);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
            }
        }
        break;

        default:
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
            {
                break;
            }
            VEN_WRN("In %s command 0x%x is not support!\n", __func__, eType);
            eError = E_MHAL_ERR_NOT_SUPPORT;
            break;
    }

    return eError;
}

MS_S32 MHAL_VENC_Wrapper_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    MHAL_ErrCode_e eError = 0;
    EncOpenInfo *pstOpenPara;
    EncWaveParam *pWaveParam;
    HostEncConfig *phostEncConfig;

    if (!pCtx || !pCtx->pOpenInfo)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 4774);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->state == ENCODER_STATE_NULL)
    {
        VEN_WRN("%s:%d _GetParam state:%d invalid\n", __FUNCTION__, 4778, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstOpenPara = pCtx->pOpenInfo;
    pWaveParam = &pstOpenPara->EncStdParam.waveParam;
    phostEncConfig = &pCtx->hostEncConfig;

    switch (eType)
    {
        case E_MHAL_VENC_264_RESOLUTION:
        case E_MHAL_VENC_265_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pVEncRes = (MHAL_VENC_Resoluton_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncRes, MHAL_VENC_Resoluton_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncRes->u32Width = pstOpenPara->picWidth;
            pVEncRes->u32Height = pCtx->pOpenInfo->picHeight;

            if (pCtx->pOpenInfo->srcFormat == FORMAT_420 && pCtx->pOpenInfo->nv21 == 0)
                pVEncRes->eFmt = E_MHAL_VENC_FMT_NV12;
            else if (pCtx->pOpenInfo->srcFormat == FORMAT_420 && pCtx->pOpenInfo->nv21 == 1)
                pVEncRes->eFmt = E_MHAL_VENC_FMT_NV21;
            else if (pCtx->pOpenInfo->srcFormat == FORMAT_422 && pCtx->pOpenInfo->packedFormat == 1)
                pVEncRes->eFmt = E_MHAL_VENC_FMT_YUYV;
            else if (pCtx->pOpenInfo->srcFormat == FORMAT_422 && pCtx->pOpenInfo->packedFormat == 2)
                pVEncRes->eFmt = E_MHAL_VENC_FMT_YVYU;
            else
            {
                VEN_ERR("[%s %d] unknow format type\n", __FUNCTION__, 4812);
                pVEncRes->eFmt = E_MHAL_VENC_FMT_NV12;
            }
            break;
        }
        case E_MHAL_VENC_264_CROP:
        case E_MHAL_VENC_265_CROP:
        {
            MHAL_VENC_CropCfg_t *pVEncCropCfg = (MHAL_VENC_CropCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncCropCfg, MHAL_VENC_CropCfg_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncCropCfg->stRect.u32X = pWaveParam->confWinLeft;
            pVEncCropCfg->stRect.u32Y = pWaveParam->confWinTop;
            pVEncCropCfg->stRect.u32W = pCtx->pOpenInfo->picWidth - (pWaveParam->confWinLeft + pWaveParam->confWinRight);
            pVEncCropCfg->stRect.u32H = pCtx->pOpenInfo->picHeight - (pWaveParam->confWinTop + pWaveParam->confWinBot);
            break;
        }
        case E_MHAL_VENC_264_RC:
        case E_MHAL_VENC_265_RC:
        {
            MHAL_VENC_RcInfo_t *pVEncRcInfo = (MHAL_VENC_RcInfo_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncRcInfo, MHAL_VENC_RcInfo_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pstOpenPara->rcEnable == 1)
            {
                pVEncRcInfo->eRcMode = pCtx->eRcMode;
                if (pCtx->eRcMode == E_MHAL_VENC_RC_MODE_H264CBR)
                {
                    MHAL_VENC_H264Cbr_t *pstCbr = &pVEncRcInfo->stAttrH264Cbr;

                    pstCbr->u32Gop = pWaveParam->intraPeriod;
                    pstCbr->u32StatTime = 0;
                    pstCbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstCbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstCbr->u32BitRate = pstOpenPara->bitRate;
                    pstCbr->u32FluctuateLevel = 0;
                }
                else if (pCtx->eRcMode == E_MHAL_VENC_RC_MODE_H265CBR)
                {
                    MHAL_VENC_H265Cbr_t *pstCbr = &pVEncRcInfo->stAttrH265Cbr;

                    pstCbr->u32Gop = pWaveParam->intraPeriod;
                    pstCbr->u32StatTime = 0;
                    pstCbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstCbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstCbr->u32BitRate = pstOpenPara->bitRate;
                    pstCbr->u32FluctuateLevel = 0;
                }
                else if (pCtx->eRcMode == E_MHAL_VENC_RC_MODE_H264VBR)
                {
                    MHAL_VENC_H264Vbr_t *pstVbr = &pVEncRcInfo->stAttrH264Vbr;

                    pstVbr->u32Gop = pWaveParam->intraPeriod;
                    pstVbr->u32StatTime = 0;
                    pstVbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstVbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstVbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstVbr->u32MaxQp = pWaveParam->maxQpP;
                    pstVbr->u32MinQp = pWaveParam->minQpP;
                }
                else if (pCtx->eRcMode == E_MHAL_VENC_RC_MODE_H265VBR)
                {
                    MHAL_VENC_H265Vbr_t *pstVbr = &pVEncRcInfo->stAttrH265Vbr;

                    pstVbr->u32Gop = pWaveParam->intraPeriod;
                    pstVbr->u32StatTime = 0;
                    pstVbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstVbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstVbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstVbr->u32MaxQp = pWaveParam->maxQpP;
                    pstVbr->u32MinQp = pWaveParam->minQpP;
                }
                else if (pCtx->eRcMode == E_MHAL_VENC_RC_MODE_H264AVBR)
                {
                    MHAL_VENC_H264Avbr_t *pstAvbr = &pVEncRcInfo->stAttrH264Avbr;

                    pstAvbr->u32Gop = pWaveParam->intraPeriod;
                    pstAvbr->u32StatTime = 0;
                    pstAvbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstAvbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstAvbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstAvbr->u32MaxQp = pWaveParam->maxQpP;
                    pstAvbr->u32MinQp = pWaveParam->minQpP;
                }
                else if (pCtx->eRcMode == E_MHAL_VENC_RC_MODE_H265AVBR)
                {
                    MHAL_VENC_H265Avbr_t *pstAvbr = &pVEncRcInfo->stAttrH265Avbr;

                    pstAvbr->u32Gop = pWaveParam->intraPeriod;
                    pstAvbr->u32StatTime = 0;
                    pstAvbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstAvbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstAvbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstAvbr->u32MaxQp = pWaveParam->maxQpP;
                    pstAvbr->u32MinQp = pWaveParam->minQpP;
                }
            }
            else if (pstOpenPara->rcEnable == 0)
            {
                pVEncRcInfo->eRcMode = (eType == E_MHAL_VENC_264_RC) ? E_MHAL_VENC_RC_MODE_H264FIXQP : E_MHAL_VENC_RC_MODE_H265FIXQP;
                pVEncRcInfo->stAttrH264FixQp.u32Gop = pWaveParam->intraPeriod;
                pVEncRcInfo->stAttrH264FixQp.u32IQp = pWaveParam->intraQP;
                pVEncRcInfo->stAttrH264FixQp.u32PQp = pWaveParam->pframeQP;
                pVEncRcInfo->stAttrH264FixQp.u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                pVEncRcInfo->stAttrH264FixQp.u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
            }
            else
            {
                VEN_WRN("not support now\n");
            }
            break;
        }
        case E_MHAL_VENC_264_RC_ADVANCE:
        case E_MHAL_VENC_265_RC_ADVANCE:
        {
            MHAL_VENC_ParamRcInfo_t *pVEncParamRcInfo = (MHAL_VENC_ParamRcInfo_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncParamRcInfo, MHAL_VENC_ParamRcInfo_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264CBR
                     || pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265CBR)
            {
                MHAL_VENC_ParamH264Cbr_t *pstCbr = &pVEncParamRcInfo->stParamH264Cbr;

                pstCbr->u32MaxQp = pWaveParam->maxQpP;
                pstCbr->u32MinQp = pWaveParam->minQpP;
                pstCbr->s32IPQPDelta = pstOpenPara->s8IQpDelta;
                pstCbr->u32MaxIQp = pWaveParam->maxQpI;
                pstCbr->u32MinIQp = pWaveParam->minQpI;
                pstCbr->u32MaxIPProp = pstOpenPara->u32MaxIPProp;
                pstCbr->u32MaxISize = pstOpenPara->u32MaxIFrmSize;
                pstCbr->u32MaxPSize = pstOpenPara->u32MaxPFrmSize;
            }
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264VBR
                     || pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265VBR)
            {
                MHAL_VENC_ParamH264Vbr_t *pstVbr = &pVEncParamRcInfo->stParamH264Vbr;

                pstVbr->s32IPQPDelta = pstOpenPara->s8IQpDelta;
                pstVbr->s32ChangePos = pstOpenPara->bitrateChangePosition;
                pstVbr->u32MinIQP = pWaveParam->minQpI;
                pstVbr->u32MaxIPProp = pstOpenPara->u32MaxIPProp;
                pstVbr->u32MaxIQP = pWaveParam->maxQpI;
                pstVbr->u32MaxISize = pstOpenPara->u32MaxIFrmSize;
                pstVbr->u32MaxPSize = pstOpenPara->u32MaxPFrmSize;
            }
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264AVBR
                     || pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265AVBR)
            {
                MHAL_VENC_ParamH264Avbr_t *pstAvbr = &pVEncParamRcInfo->stParamH264Avbr;

                pstAvbr->s32IPQPDelta = pstOpenPara->s8IQpDelta;
                pstAvbr->s32ChangePos = pstOpenPara->bitrateChangePosition;
                pstAvbr->u32MinIQP = pWaveParam->minQpI;
                pstAvbr->u32MaxIPProp = pstOpenPara->u32MaxIPProp;
                pstAvbr->u32MaxIQP = pWaveParam->maxQpI;
                pstAvbr->u32MaxISize = pstOpenPara->u32MaxIFrmSize;
                pstAvbr->u32MaxPSize = pstOpenPara->u32MaxPFrmSize;
                pstAvbr->u32MinStillPercent = pstOpenPara->u32MinStillPercent;
                pstAvbr->u32MaxStillQp = 0;
                pstAvbr->u32MotionSensitivity = pstOpenPara->u32MotionSensitivity;
            }
            else
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
            }
            break;
        }
        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pVEncFrameCfg = (MHAL_VENC_FrameCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncFrameCfg, MHAL_VENC_FrameCfg_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncFrameCfg->s8QpOffset = pCtx->s8QpOffset;
            pVEncFrameCfg->u32IFrmSizeThr = pstOpenPara->u32IFrmSizeThr;
            pVEncFrameCfg->u32PFrmSizeThr = pstOpenPara->u32PFrmSizeThr;
            break;
        }
        case E_MHAL_VENC_264_SEI:
        case E_MHAL_VENC_265_SEI:
        {
            int idex;

            VEN_DBG("[%s %d]\n", __FUNCTION__, 5082);
            if (eType == E_MHAL_VENC_264_SEI)
            {
                MHAL_VENC_ParamH264Sei_t *pVencH264Sei = (MHAL_VENC_ParamH264Sei_t *)pstParam;

                if (VEN_CHECK_VERSION(pVencH264Sei, MHAL_VENC_ParamH264Sei_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVencH264Sei->enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
                {
                    h264_buffering_priod_t *pH264SeiMsg = &pCtx->stH264SeiMessage.buffering_priod;

                    for (idex = 0; idex < 4; idex++)
                    {
                        pVencH264Sei->stSeiBufferingPeriod.u32InitialCpbRemovalDelay[idex] =
                            pH264SeiMsg->i_initial_cpb_removal_delay[idex];
                        pVencH264Sei->stSeiBufferingPeriod.u32InitialCpbRemovalDelayOffset[idex] =
                            pH264SeiMsg->i_initial_cpb_removal_delay_offset[idex];
                    }
                }
                else if (pVencH264Sei->enPayLoadType == E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
                {
                    h264_pic_timing_t *pH264SeiMsg = &pCtx->stH264SeiMessage.pic_timing;

                    pVencH264Sei->stSeiPicTiming.u32CpbRemovalDelay = pH264SeiMsg->i_cpb_removal_delay;
                    pVencH264Sei->stSeiPicTiming.u32DpbOutPutDelay = pH264SeiMsg->i_dpb_output_delay;
                }
                else
                {
                    VEN_ERR("Unsupport Sei payLoad Type:%d\n", pVencH264Sei->enPayLoadType);
                }
            }
            else
            {
                MHAL_VENC_ParamH265Sei_t *pVencH265Sei = (MHAL_VENC_ParamH265Sei_t *)pstParam;

                if (VEN_CHECK_VERSION(pVencH265Sei, MHAL_VENC_ParamH265Sei_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pVencH265Sei->enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
                {
                    h265_buffering_priod_t *pH265SeiMsg = &pCtx->stH265SeiMessage.buffering_priod;

                    pVencH265Sei->stSeiBufferingPeriod.u8IrapCpbParamsPresentFlag =
                        pH265SeiMsg->irap_cpb_params_present_flag;
                    pVencH265Sei->stSeiBufferingPeriod.u32CpbDelayOffset = pH265SeiMsg->cpb_delay_offset;
                    pVencH265Sei->stSeiBufferingPeriod.u32DpbDelayOffset = pH265SeiMsg->dpb_delay_offset;
                    pVencH265Sei->stSeiBufferingPeriod.u8ConcatenationFlag = pH265SeiMsg->concatenation_flag;
                    pVencH265Sei->stSeiBufferingPeriod.u32AuCpbRemovalDelayDeltaMinus1 =
                        pH265SeiMsg->au_cpb_removal_delay_delta_minus1;

                    for (idex = 0; idex < 4; idex++)
                    {
                        pVencH265Sei->stSeiBufferingPeriod.u32NalInitialCpbRemovalDelay[idex] =
                            pH265SeiMsg->nal_initial_cpb_removal_delay[idex];
                        pVencH265Sei->stSeiBufferingPeriod.u32NalInitialCpbRemovalOffset[idex] =
                            pH265SeiMsg->nal_initial_cpb_removal_offset[idex];
                        pVencH265Sei->stSeiBufferingPeriod.u32NalInitialAltCpbRemovalDelay[idex] =
                            pH265SeiMsg->nal_initial_alt_cpb_removal_delay[idex];
                        pVencH265Sei->stSeiBufferingPeriod.u32NalInitialAltCpbRemovalOffset[idex] =
                            pH265SeiMsg->nal_initial_alt_cpb_removal_offset[idex];
                    }
                }
                else if (pVencH265Sei->enPayLoadType == E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
                {
                    h265_pic_timing_t *pH265SeiMsg = &pCtx->stH265SeiMessage.pic_timing;

                    pVencH265Sei->stSeiPicTiming.u32AuCpbRemovalDelayMinus1 = pH265SeiMsg->au_cpb_removal_delay_minus1;
                    pVencH265Sei->stSeiPicTiming.u32PicDpbOutputDelay = pH265SeiMsg->pic_dpb_output_delay;
                    pVencH265Sei->stSeiPicTiming.u32PicDpbOutputDuDelay = pH265SeiMsg->pic_dpb_output_du_delay;
                    pVencH265Sei->stSeiPicTiming.u32NumDecodingUnitsMinus1 = pH265SeiMsg->num_decoding_units_minus1;
                    pVencH265Sei->stSeiPicTiming.u8DuCommonCpbRemovalDelayFlag =
                        pH265SeiMsg->du_common_cpb_removal_delay_flag;
                    pVencH265Sei->stSeiPicTiming.u32DuCommonCpbRemovalDelayIncrementMinus1 =
                        pH265SeiMsg->du_common_cpb_removal_delay_increment_minus1;

                    for (idex = 0; idex < 4; idex++)
                    {
                        pVencH265Sei->stSeiPicTiming.u32NumNalusInDuMinus1[idex] = pH265SeiMsg->num_nalus_in_du_minus1[idex];
                        pVencH265Sei->stSeiPicTiming.u32DuCpbRemovalDelayIncrementMinus1[idex] =
                            pH265SeiMsg->du_cpb_removal_delay_increment_minus1[idex];
                    }
                }
                else
                {
                    VEN_ERR("Unsupport Sei payLoad Type:%d\n", pVencH265Sei->enPayLoadType);
                }
            }
            break;
        }
        case E_MHAL_VENC_264_ROI:
        case E_MHAL_VENC_265_ROI:
        {
            MHAL_VENC_RoiCfg_t *pVEncRoiCfg = (MHAL_VENC_RoiCfg_t *)pstParam;
            int roiBlockAlignment = (pstOpenPara->bitstreamFormat == STD_AVC) ? 4 : 5;

            if (VEN_CHECK_VERSION(pVEncRoiCfg, MHAL_VENC_RoiCfg_t, 2))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_ROIAREA)
            {
                RoiIdx *roiidx = &phostEncConfig->roiIndex[pVEncRoiCfg->stAttrRoiArea.u32Index];

                pVEncRoiCfg->stAttrRoiArea.bEnable = roiidx->enable;
                pVEncRoiCfg->stAttrRoiArea.s32Qp = roiidx->roiqp - 32;
                pVEncRoiCfg->stAttrRoiArea.stRect.u32X = roiidx->posx << roiBlockAlignment;
                pVEncRoiCfg->stAttrRoiArea.stRect.u32Y = roiidx->posy << roiBlockAlignment;
                pVEncRoiCfg->stAttrRoiArea.stRect.u32W = roiidx->recw << roiBlockAlignment;
                pVEncRoiCfg->stAttrRoiArea.stRect.u32H = roiidx->rech << roiBlockAlignment;
            }
            else if (pVEncRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_QPMAP)
            {
                pVEncRoiCfg->stAttrQpMap.bEnable = phostEncConfig->qpmap_enable;
                pVEncRoiCfg->stAttrQpMap.bEnableMode = phostEncConfig->force_mode_enable;
            }
            else if (pVEncRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_BGFPS)
            {
                pVEncRoiCfg->RoiBgCtl.u32SrcFrmRate = phostEncConfig->bgFps.i_src_frame_rate;
                pVEncRoiCfg->RoiBgCtl.u32DstFrmRate = phostEncConfig->bgFps.i_dst_frame_rate;
            }
            else
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
            }
            break;
        }
        case E_MHAL_VENC_CUSTOMER_MAP_BUF:
        {
            MHAL_VENC_CustomerMapBuf_t *pVEncMapInfo = (MHAL_VENC_CustomerMapBuf_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncMapInfo, MHAL_VENC_CustomerMapBuf_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncMapInfo->tCustomerMap.u64phyAddress = phostEncConfig->vbHostMapBuf.phys_addr;
            pVEncMapInfo->tCustomerMap.pVirtualAddress = (void *)phostEncConfig->vbHostMapBuf.virt_addr;
            pVEncMapInfo->tCustomerMap.u32Size = phostEncConfig->vbHostMapBuf.size;
            break;
        }
        case E_MHAL_VENC_INTRA_REFRESH:
        {
            MHAL_VENC_IntraRefresh_t *pVEncIntraRefreshCfg = (MHAL_VENC_IntraRefresh_t *)pstParam;
            MS_BOOL intraRefreshMode = (pWaveParam->intraRefreshMode != 0);
            MS_U32 intraMbRefreshArg = (pstOpenPara->bitstreamFormat == STD_AVC) ? pWaveParam->intraRefreshArg
                                                                                  : pWaveParam->intraRefreshArg * 2;

            if (VEN_CHECK_VERSION(pVEncIntraRefreshCfg, MHAL_VENC_IntraRefresh_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncIntraRefreshCfg->bEnable = intraRefreshMode;
            pVEncIntraRefreshCfg->u32RefreshLineNum = intraMbRefreshArg;
            pVEncIntraRefreshCfg->u32ReqIQp = 0;
            break;
        }
        case E_MHAL_VENC_264_PROFILE:
        {
            MHAL_VENC_ParamH264Profile_t *pVEncProfile = (MHAL_VENC_ParamH264Profile_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncProfile, MHAL_VENC_ParamH264Profile_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncProfile->eProfile = pWaveParam->profile;
            break;
        }
        case E_MHAL_VENC_264_DBLK:
        case E_MHAL_VENC_265_DBLK:
        {
            if (eType == E_MHAL_VENC_264_DBLK)
            {
                MHAL_VENC_ParamH264Dblk_t *pVEncDblk = (MHAL_VENC_ParamH264Dblk_t *)pstParam;

                if (VEN_CHECK_VERSION(pVEncDblk, MHAL_VENC_ParamH264Dblk_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                pVEncDblk->disable_deblocking_filter_idc = pWaveParam->disableDeblk;
                pVEncDblk->slice_alpha_c0_offset_div2 = pWaveParam->tcOffsetDiv2;
                pVEncDblk->slice_beta_offset_div2 = pWaveParam->betaOffsetDiv2;
            }
            else
            {
                MHAL_VENC_ParamH265Dblk_t *pVEncDblk = (MHAL_VENC_ParamH265Dblk_t *)pstParam;

                if (VEN_CHECK_VERSION(pVEncDblk, MHAL_VENC_ParamH265Dblk_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (pWaveParam->disableDeblk == 0 && pWaveParam->lfCrossSliceBoundaryEnable == 1)
                {
                    pVEncDblk->disable_deblocking_filter_idc = 0;
                }
                else if (pWaveParam->disableDeblk == 1 && pWaveParam->lfCrossSliceBoundaryEnable == 0)
                {
                    pVEncDblk->disable_deblocking_filter_idc = 1;
                }
                else if (pWaveParam->disableDeblk == 0 && pWaveParam->lfCrossSliceBoundaryEnable == 0)
                {
                    pVEncDblk->disable_deblocking_filter_idc = 2;
                }
                else
                {
                    eError = -1;
                    break;
                }

                pVEncDblk->slice_tc_offset_div2 = pWaveParam->tcOffsetDiv2;
                pVEncDblk->slice_beta_offset_div2 = pWaveParam->betaOffsetDiv2;
            }
            break;
        }
        case E_MHAL_VENC_264_ENTROPY:
        {
            MHAL_VENC_ParamH264Entropy_t *pVEncEntropy = (MHAL_VENC_ParamH264Entropy_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncEntropy, MHAL_VENC_ParamH264Entropy_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncEntropy->u32EntropyEncModeI = pVEncEntropy->u32EntropyEncModeP = pWaveParam->entropyCodingMode;
            break;
        }
        case E_MHAL_VENC_264_I_SPLIT_CTL:
        case E_MHAL_VENC_265_I_SPLIT_CTL:
        {
            MHAL_VENC_ParamSplit_t *pVEncSplit = (MHAL_VENC_ParamSplit_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncSplit, MHAL_VENC_ParamSplit_t, 2))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (eType == E_MHAL_VENC_264_I_SPLIT_CTL)
            {
                pVEncSplit->bSplitEnable = pWaveParam->avcSliceMode;
                pVEncSplit->u32SliceRowCount = pWaveParam->avcSliceArg / pCtx->u32MbsW;
            }
            else if (eType == E_MHAL_VENC_265_I_SPLIT_CTL)
            {
                pVEncSplit->bSplitEnable = pWaveParam->independSliceMode;
                pVEncSplit->u32SliceRowCount = pWaveParam->independSliceModeArg * 2 / pCtx->u32MbsW;
            }
            else
            {
                break;
            }
            pVEncSplit->bSliceIrqEnable = pCtx->encParam.vcpuHostLowLatencyEn;
            break;
        }
        case E_MHAL_VENC_264_VUI:
        case E_MHAL_VENC_265_VUI:
        {
            if (eType == E_MHAL_VENC_264_VUI)
            {
                int idex;
                MHAL_VENC_ParamH264Vui_t *pVEncVui = (MHAL_VENC_ParamH264Vui_t *)pstParam;
                h264_vui_t *pstVui = &pCtx->stAvcVuiInfo;

                if (VEN_CHECK_VERSION(pVEncVui, MHAL_VENC_ParamH264Vui_t, 2))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                pVEncVui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = pstVui->st_aspect_ratio_info.b_aspect_ratio_info_present_flag;
                pVEncVui->stVuiAspectRatio.u8AspectRatioIdc = pstVui->st_aspect_ratio_info.i_aspect_ratio_idc;
                pVEncVui->stVuiAspectRatio.u16SarWidth = pstVui->st_aspect_ratio_info.i_sar_w;
                pVEncVui->stVuiAspectRatio.u16SarHeight = pstVui->st_aspect_ratio_info.i_sar_h;
                pVEncVui->stVuiAspectRatio.u8OverscanInfoPresentFlag = pstVui->st_overscan_info.b_overscan_info_present_flag;
                pVEncVui->stVuiAspectRatio.u8OverscanAppropriateFlag = pstVui->st_overscan_info.b_overscan_appropriate_flag;

                pVEncVui->stVuiTimeInfo.u8TimingInfoPresentFlag = pstVui->st_timing_info.b_timing_info_pres;
                pVEncVui->stVuiTimeInfo.u32NumUnitsInTick = pstVui->st_timing_info.i_num_units_in_tick;
                pVEncVui->stVuiTimeInfo.u32TimeScale = pstVui->st_timing_info.i_time_scale;
                pVEncVui->stVuiTimeInfo.u8FixedFrameRateFlag = pstVui->st_timing_info.b_fixed_frame_rate;

                pVEncVui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = pstVui->st_video_signal.b_video_signal_pres;
                pVEncVui->stVuiVideoSignal.u8VideoFormat = pstVui->st_video_signal.i_video_format;
                pVEncVui->stVuiVideoSignal.u8VideoFullRangeFlag = pstVui->st_video_signal.b_video_full_range;
                pVEncVui->stVuiVideoSignal.u8ColourDescriptionPresentFlag = pstVui->st_video_signal.b_colour_desc_pres;
                pVEncVui->stVuiVideoSignal.u8ColourPrimaries = pstVui->st_video_signal.i_colour_primaries;
                pVEncVui->stVuiVideoSignal.u8TransferCharacteristics = pstVui->st_video_signal.i_transf_character;
                pVEncVui->stVuiVideoSignal.u8MatrixCoefficients = pstVui->st_video_signal.i_matrix_coeffs;

                pVEncVui->stVuiNalHrd.u8HrdParametersPresentFlag = pstVui->st_nal_hrd.nal_hrd_parameters_present_flag;
                pVEncVui->stVuiNalHrd.u8CpbCntMinus1 = pstVui->st_nal_hrd.nal_cpb_cnt_minus1;
                pVEncVui->stVuiNalHrd.u32BitRateScale = pstVui->st_nal_hrd.nal_bit_rate_scale;
                pVEncVui->stVuiNalHrd.u32CpbSizeScale = pstVui->st_nal_hrd.nal_cpb_size_scale;
                for (idex = 0; idex < 4; idex++)
                {
                    pVEncVui->stVuiNalHrd.u32BitRateValueMinus1[idex] = pstVui->st_nal_hrd.nal_bit_rate_value_minus1[idex];
                    pVEncVui->stVuiNalHrd.u32CpbSizeValueMinus1[idex] = pstVui->st_nal_hrd.nal_cpb_size_value_minus1[idex];
                    pVEncVui->stVuiNalHrd.u8CbrFlag[idex] = pstVui->st_nal_hrd.nal_vbr_cbr_flag[idex];
                }
                pVEncVui->stVuiNalHrd.u32InitialCpbRemovalDelayLengthMinus1 =
                    pstVui->st_nal_hrd.nal_initial_cpb_removal_delay_length_minus1;
                pVEncVui->stVuiNalHrd.u32CpbRemovalDelayLengthMinus1 = pstVui->st_nal_hrd.nal_cpb_removal_delay_length_minus1;
                pVEncVui->stVuiNalHrd.u32DpbOutputDelayLengthMinus1 = pstVui->st_nal_hrd.nal_dpb_output_delay_length_minus1;

                pVEncVui->u8LowDelayHrdFlag = pstVui->low_delay_hrd_flag;
                pVEncVui->stBitStreamRestriction.u8BitSreamRstrictionFlag = pstVui->st_bit_restric.bitstream_restriction_flag;
                pVEncVui->stBitStreamRestriction.u8MotionVectorsOverPicBoundariesFlag =
                    pstVui->st_bit_restric.motion_vectors_over_pic_boundaries_flag;
                pVEncVui->stBitStreamRestriction.u32MaxBitsPerMbDenom = pstVui->st_bit_restric.max_bits_per_mb_denom;
                pVEncVui->stBitStreamRestriction.u32MaxBytesPerPicDenom = pstVui->st_bit_restric.max_bytes_per_pic_denom;
            }
            else
            {
                int idex;
                MHAL_VENC_ParamH265Vui_t *pVEncVui = (MHAL_VENC_ParamH265Vui_t *)pstParam;
                h265_vui_t *pstVui = &pCtx->stHevcVuiInfo;

                if (VEN_CHECK_VERSION(pVEncVui, MHAL_VENC_ParamH265Vui_t, 1))
                {
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                pVEncVui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = pstVui->st_aspect_ratio_info.b_aspect_ratio_info_present_flag;
                pVEncVui->stVuiAspectRatio.u8AspectRatioIdc = pstVui->st_aspect_ratio_info.i_aspect_ratio_idc;
                pVEncVui->stVuiAspectRatio.u16SarWidth = pstVui->st_aspect_ratio_info.i_sar_w;
                pVEncVui->stVuiAspectRatio.u16SarHeight = pstVui->st_aspect_ratio_info.i_sar_h;
                pVEncVui->stVuiAspectRatio.u8OverscanInfoPresentFlag = pstVui->st_overscan_info.b_overscan_info_present_flag;
                pVEncVui->stVuiAspectRatio.u8OverscanAppropriateFlag = pstVui->st_overscan_info.b_overscan_appropriate_flag;

                pVEncVui->stVuiTimeInfo.u8TimingInfoPresentFlag = pstVui->st_timing_info.b_timing_info_pres;
                pVEncVui->stVuiTimeInfo.u32NumUnitsInTick = pstVui->st_timing_info.i_num_units_in_tick;
                pVEncVui->stVuiTimeInfo.u32TimeScale = pstVui->st_timing_info.i_time_scale;
                pVEncVui->stVuiTimeInfo.u8PocProportionalToTimingFlag = pstVui->st_timing_info.poc_proportional_to_timing_flag;
                pVEncVui->stVuiTimeInfo.u32NumTicksPocDiffOneMinus1 = pstVui->st_timing_info.i_num_ticks_poc_diff_one_minus1;
                pVEncVui->stVuiTimeInfo.u8HrdParametersPresentFlag = pstVui->st_timing_info.b_hrd_parameters_pres;

                pVEncVui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = pstVui->st_video_signal.b_video_signal_pres;
                pVEncVui->stVuiVideoSignal.u8VideoFormat = pstVui->st_video_signal.i_video_format;
                pVEncVui->stVuiVideoSignal.u8VideoFullRangeFlag = pstVui->st_video_signal.b_video_full_range;
                pVEncVui->stVuiVideoSignal.u8ColourDescriptionPresentFlag = pstVui->st_video_signal.b_colour_desc_pres;
                pVEncVui->stVuiVideoSignal.u8ColourPrimaries = pstVui->st_video_signal.i_colour_primaries;
                pVEncVui->stVuiVideoSignal.u8TransferCharacteristics = pstVui->st_video_signal.i_transf_character;
                pVEncVui->stVuiVideoSignal.u8MatrixCoefficients = pstVui->st_video_signal.i_matrix_coeffs;

                pVEncVui->stVuiHrd.u8NalHrdParametersPresentFlag = pstVui->st_hrd.nal_hrd_parameters_present_flag;
                pVEncVui->stVuiHrd.u8VclHrdParametersPresentFlag = pstVui->st_hrd.vcl_hrd_parameters_present_flag;
                pVEncVui->stVuiHrd.u8SubPicHrdParamsPresentFlag = pstVui->st_hrd.sub_pic_hrd_params_present_flag;
                pVEncVui->stVuiHrd.u32TickDivisorMinus2 = pstVui->st_hrd.tick_divisor_minus2;
                pVEncVui->stVuiHrd.u32DuCpbRemovalDelayIncrementLengthMinus1 =
                    pstVui->st_hrd.du_cpb_removal_delay_increment_length_minus1;
                pVEncVui->stVuiHrd.u8SubPicCpbParamsInPicTimingSeiFlag = pstVui->st_hrd.sub_pic_cpb_params_in_pic_timing_sei_flag;
                pVEncVui->stVuiHrd.u32DpbOutputDelayDuLengthMinus1 = pstVui->st_hrd.dpb_output_delay_du_length_minus1;
                pVEncVui->stVuiHrd.u32BitRateScale = pstVui->st_hrd.bit_rate_scale;
                pVEncVui->stVuiHrd.u32CpbSizeScale = pstVui->st_hrd.cpb_size_scale;
                pVEncVui->stVuiHrd.u32cpbSizeDuScale = pstVui->st_hrd.cpb_size_du_scale;
                pVEncVui->stVuiHrd.u32InitialCpbRemovalDelayLengthMinus1 = pstVui->st_hrd.initial_cpb_removal_delay_length_minus1;
                pVEncVui->stVuiHrd.u32AuCpbRemovalDelayLengthMinus1 = pstVui->st_hrd.au_cpb_removal_delay_length_minus1;
                pVEncVui->stVuiHrd.u32DpbOutputDelayLengthMinus1 = pstVui->st_hrd.dpb_output_delay_length_minus1;
                for (idex = 0; idex < 4; idex++)
                {
                    pVEncVui->stVuiHrd.u8FixedPicRateGeneralFlag[idex] = pstVui->st_hrd.fixed_pic_rate_general_flag[idex];
                    pVEncVui->stVuiHrd.u8FixedPicRateWithinCvsFlag[idex] = pstVui->st_hrd.fixed_pic_rate_within_cvs_flag[idex];
                    pVEncVui->stVuiHrd.u32ElementalDurationInTcMinus1[idex] = pstVui->st_hrd.elemental_duration_in_tc_minus1[idex];
                    pVEncVui->stVuiHrd.u32CpbCntMinus1[idex] = pstVui->st_hrd.cpb_cnt_minus1[idex];
                    pVEncVui->stVuiHrd.u8LowDelayHrdFlag[idex] = pstVui->st_hrd.low_delay_hrd_flag[idex];

                    pVEncVui->stVuiHrd.stSubLayerNalHrd.u32BitRateValueMinus1[idex] =
                        pstVui->st_hrd.st_sublayer_nal_hrd.bit_rate_value_minus1[idex];
                    pVEncVui->stVuiHrd.stSubLayerNalHrd.u32CpbSizeValueMinus1[idex] =
                        pstVui->st_hrd.st_sublayer_nal_hrd.cpb_size_value_minus1[idex];
                    pVEncVui->stVuiHrd.stSubLayerNalHrd.u32CpbSizeDuValuMinus1[idex] =
                        pstVui->st_hrd.st_sublayer_nal_hrd.cpb_size_du_value_minus1[idex];
                    pVEncVui->stVuiHrd.stSubLayerNalHrd.u32BitRateDuValueMinus1[idex] =
                        pstVui->st_hrd.st_sublayer_nal_hrd.bit_rate_du_value_minus1[idex];
                    pVEncVui->stVuiHrd.stSubLayerNalHrd.u8CbrFlag[idex] = pstVui->st_hrd.st_sublayer_nal_hrd.cbr_flag[idex];

                    pVEncVui->stVuiHrd.stSubLayerVclHrd.u32BitRateValueMinus1[idex] =
                        pstVui->st_hrd.st_sublayer_vcl_hrd.bit_rate_value_minus1[idex];
                    pVEncVui->stVuiHrd.stSubLayerVclHrd.u32CpbSizeValueMinus1[idex] =
                        pstVui->st_hrd.st_sublayer_vcl_hrd.cpb_size_value_minus1[idex];
                    pVEncVui->stVuiHrd.stSubLayerVclHrd.u32CpbSizeDuValuMinus1[idex] =
                        pstVui->st_hrd.st_sublayer_vcl_hrd.cpb_size_du_value_minus1[idex];
                    pVEncVui->stVuiHrd.stSubLayerVclHrd.u32BitRateDuValueMinus1[idex] =
                        pstVui->st_hrd.st_sublayer_vcl_hrd.bit_rate_du_value_minus1[idex];
                    pVEncVui->stVuiHrd.stSubLayerVclHrd.u8CbrFlag[idex] = pstVui->st_hrd.st_sublayer_vcl_hrd.cbr_flag[idex];
                }

                pVEncVui->stBitStreamRestriction.u8BitSreamRstrictionFlag = pstVui->st_bit_restric.bitstream_restriction_flag;
                pVEncVui->stBitStreamRestriction.u8TilesFixedStructureFlag = pstVui->st_bit_restric.tiles_fixed_structure_flag;
                pVEncVui->stBitStreamRestriction.u8MotionVectorsOverPicBoundariesFlag =
                    pstVui->st_bit_restric.motion_vectors_over_pic_boundaries_flag;
                pVEncVui->stBitStreamRestriction.u8RestrictedRefPicListsFlag = pstVui->st_bit_restric.restricted_ref_pic_lists_flag;
                pVEncVui->stBitStreamRestriction.u32MinSpatialSegmentationIdc =
                    pstVui->st_bit_restric.min_spatial_segmentation_idc;
                pVEncVui->stBitStreamRestriction.u32MaxBytesPerPicDenom = pstVui->st_bit_restric.max_bytes_per_pic_denom;
                pVEncVui->stBitStreamRestriction.u32MaxBitsPerCuDenom = pstVui->st_bit_restric.max_bits_per_mb_denom;
            }
            break;
        }
        case E_MHAL_VENC_264_INTRA_PRED:
        {
            MHAL_VENC_ParamH264IntraPred_t *pVEncIntraPred = (MHAL_VENC_ParamH264IntraPred_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncIntraPred, MHAL_VENC_ParamH264IntraPred_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncIntraPred->bIntra16x16PredEn = 1;
            pVEncIntraPred->bIntraNxNPredEn = 1;
            pVEncIntraPred->bConstrainedIntraPredFlag = pWaveParam->constIntraPredFlag;
            pVEncIntraPred->u32Intra4x4Penalty = pWaveParam->pu04DeltaRate;
            pVEncIntraPred->u32Intra16x16Penalty = pWaveParam->cu16IntraDeltaRate;
            pVEncIntraPred->bIpcmEn = 0;
            break;
        }
        case E_MHAL_VENC_265_INTRA_PRED:
        {
            MHAL_VENC_ParamH265IntraPred_t *pVEncIntraPred = (MHAL_VENC_ParamH265IntraPred_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncIntraPred, MHAL_VENC_ParamH265IntraPred_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncIntraPred->bConstrainedIntraPredFlag = pWaveParam->constIntraPredFlag;
            pVEncIntraPred->bIntra32x32PredEn = (pWaveParam->cuSizeMode & 0x4) ? 1 : 0;
            pVEncIntraPred->bIntra16x16PredEn = (pWaveParam->cuSizeMode & 0x2) ? 1 : 0;
            pVEncIntraPred->bIntra8x8PredEn = (pWaveParam->cuSizeMode & 0x1) ? 1 : 0;
            pVEncIntraPred->u32Intra32x32Penalty = pWaveParam->cu32IntraDeltaRate;
            pVEncIntraPred->u32Intra16x16Penalty = pWaveParam->cu16IntraDeltaRate;
            pVEncIntraPred->u32Intra8x8Penalty = pWaveParam->cu08IntraDeltaRate;
            break;
        }
        case E_MHAL_VENC_264_INTER_PRED:
            VEN_WRN("[%s %d]. venc3.0 do not support this para now. eType=0x%x\n", __FUNCTION__, 5410, eType);
            break;
        case E_MHAL_VENC_265_INTER_PRED:
        {
            MHAL_VENC_ParamH265InterPred_t *pVEncInterPred = (MHAL_VENC_ParamH265InterPred_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncInterPred, MHAL_VENC_ParamH265InterPred_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncInterPred->u32Inter8x8Penalty = pWaveParam->cu08InterDeltaRate;
            pVEncInterPred->u32Inter16x16Penalty = pWaveParam->cu16InterDeltaRate;
            pVEncInterPred->u32Inter32x32Penalty = pWaveParam->cu32InterDeltaRate;
            break;
        }
        case E_MHAL_VENC_ENABLE_IDR:
        {
            MHAL_VENC_EnableIdr_t *pVEncEnableIdr = (MHAL_VENC_EnableIdr_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncEnableIdr, MHAL_VENC_EnableIdr_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncEnableIdr->bEnable = (pWaveParam->intraPeriod != 0);
            break;
        }
        case E_MHAL_VENC_REC_REF_RING_ENABLE:
            VEN_DBG("[%s %d]\n", __FUNCTION__, 5251);
            break;
        case E_MHAL_VENC_INFO_DUMP:
            VEN_DBG("[%s %d]\n", __FUNCTION__, 5280);
            break;
        default:
            VEN_DBG("[%s %d]\n", __FUNCTION__, 5643);
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
                break;

            VEN_ERR("In %s command 0x%x is not support!\n", __FUNCTION__, eType);
            eError = E_MHAL_ERR_NOT_SUPPORT;
            break;
    }

    VEN_DBG("[%s %d]\n", __FUNCTION__, 5652);
    return eError;
}


static inline void _CheckBackGroundSkip(MhalVencCtx *pCtx, EncParam *encParam, int frameIdx)
{
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    int bg_skip;

    if (phostEncConfig->bgFps.i_src_frame_rate > 0 && phostEncConfig->bgFps.i_dst_frame_rate >= 0
        && phostEncConfig->bgFps.i_src_frame_rate > phostEncConfig->bgFps.i_dst_frame_rate
        && encParam->customMapOpt.customRoiMapEnable)
    {
        int srcframerate = phostEncConfig->bgFps.i_src_frame_rate * 2;
        int dstframerate = phostEncConfig->bgFps.i_dst_frame_rate * 2;
        int data1, data0;

        if (frameIdx <= 0 || srcframerate == dstframerate)
            return;

        if (dstframerate == 0)
        {
            bg_skip = 1;
        }
        else
        {
            data0 = (frameIdx - 1) % srcframerate * dstframerate / srcframerate;
            data1 = frameIdx % srcframerate * dstframerate / srcframerate;
            bg_skip = (data0 == data1);
        }

        if (phostEncConfig->bgSkip != bg_skip)
        {
            phostEncConfig->bgSkip = bg_skip;
            phostEncConfig->hostBufReset = 1;
        }
    }
    else
    {
        phostEncConfig->bgSkip = 0;
    }
}

static inline void SetMapData(MhalVencCtx *pCtx, EncParam *encParam)
{
    EncOpenInfo *pstOpenPara = pCtx->pOpenInfo;
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    int curBufSize, sumQp = 0, mbWidth = pCtx->u32MbsW, mbHeight = pCtx->u32MbsH, mbCnt = mbWidth * mbHeight;

    if (pstOpenPara->bitstreamFormat == STD_AVC)
        curBufSize = mbCnt * sizeof(AvcEncCustomMap);
    else
        curBufSize = mbCnt * sizeof(EncCustomMap);

    if (phostEncConfig->vbHostMapBuf.size < curBufSize)
    {
        VEN_ERR("customer map buf not enough, need(%d) given(%d)\n", curBufSize, phostEncConfig->vbHostMapBuf.size);
        encParam->customMapOpt.customRoiMapEnable = 0;
        encParam->customMapOpt.customLambdaMapEnable = 0;
        encParam->customMapOpt.customModeMapEnable = 0;
        encParam->customMapOpt.customCoefDropEnable = 0;
        return;
    }

    if (!phostEncConfig->qpmap_enable && !phostEncConfig->force_mode_enable)
    {
        if (phostEncConfig->bgSkip)
            memset((void *)phostEncConfig->vbHostMapBuf.virt_addr, 0x60, curBufSize);
        else if (phostEncConfig->roi_enable)
            memset((void *)phostEncConfig->vbHostMapBuf.virt_addr, 0x20, curBufSize);
    }

    if (phostEncConfig->roi_enable)
    {
        if (pstOpenPara->bitstreamFormat == STD_AVC)
        {
            AvcEncCustomMap *customMapBuf = (AvcEncCustomMap *)phostEncConfig->vbHostMapBuf.virt_addr;
            int idx, x, y, startX, startY, width, height, mbAddr, mbAddrHor;

            if (encParam->customMapOpt.customRoiMapEnable == 1)
            {
                for (idx = 0; idx < 16; idx++)
                {
                    if (phostEncConfig->roiIndex[idx].enable)
                    {
                        startX = iClip3(0, mbWidth, phostEncConfig->roiIndex[idx].posx);
                        startY = iClip3(0, mbHeight, phostEncConfig->roiIndex[idx].posy);
                        width = iClip3(0, mbWidth, phostEncConfig->roiIndex[idx].recw);
                        height = iClip3(0, mbHeight, phostEncConfig->roiIndex[idx].rech);

                        mbAddr = mbAddrHor = startX + startY * mbWidth;
                        for (x = startX; x < startX + width; x++)
                        {
                            customMapBuf[mbAddr].field.mb_qp = phostEncConfig->roiIndex[idx].roiqp;
                            customMapBuf[mbAddr].field.mb_force_mode = 0;
                            mbAddr++;
                        }

                        for (y = startY + 1; y < startY + height; y++)
                        {
                            mbAddrHor += mbWidth;
                                memcpy(&customMapBuf[mbAddrHor], &customMapBuf[startX + startY * mbWidth], width);
                        }
                    }
                }
            }
        }
        else
        {
            EncCustomMap *customMapBuf = (EncCustomMap *)phostEncConfig->vbHostMapBuf.virt_addr;
            int idx, y, subCtuStartX, subCtuStartY, subCtuWidth, subCtuHeight;
            int ctuStartY, ctuEndY, ctuAddr = 0, ctuAddrHor = 0;

            if (encParam->customMapOpt.customRoiMapEnable == 1)
            {
                for (idx = 0; idx < 16; idx++)
                {
                    if (phostEncConfig->roiIndex[idx].enable)
                    {
                        subCtuStartX = iClip3(0, mbWidth * 2, phostEncConfig->roiIndex[idx].posx);
                        subCtuStartY = iClip3(0, mbHeight * 2, phostEncConfig->roiIndex[idx].posy);
                        subCtuWidth = iClip3(0, mbWidth * 2, phostEncConfig->roiIndex[idx].recw);
                        subCtuHeight = iClip3(0, mbHeight * 2, phostEncConfig->roiIndex[idx].rech);

                        ctuAddr = ctuAddrHor = (subCtuStartY >> 1) * mbWidth + (subCtuStartX >> 1);
                        if (subCtuStartY % 2 == 0)
                        {
                                hevc_fill_map(subCtuStartX, subCtuStartX + subCtuWidth, subCtuStartY, subCtuStartY + 2,
                                              mbWidth, phostEncConfig->roiIndex[idx].roiqp, &ctuAddr, &ctuAddrHor,
                                              customMapBuf);

                            ctuStartY = subCtuStartY / 2 + 1;
                            ctuAddrHor = (subCtuStartY >> 1) * mbWidth + (subCtuStartX >> 1);
                        }
                        else
                        {
                                hevc_fill_map(subCtuStartX, subCtuStartX + subCtuWidth, subCtuStartY, subCtuStartY + 3,
                                              mbWidth, phostEncConfig->roiIndex[idx].roiqp, &ctuAddr, &ctuAddrHor,
                                              customMapBuf);

                            ctuStartY = subCtuStartY / 2 + 2;
                            ctuAddrHor = (subCtuStartY >> 1) * mbWidth + (subCtuStartX >> 1) + mbWidth;
                        }

                        ctuEndY = (subCtuStartY + subCtuHeight) >> 1;
                        ctuAddr = ctuAddrHor;
                        for (y = ctuStartY; y < ctuEndY; y++)
                        {
                            ctuAddr += mbWidth;
                                memcpy(&customMapBuf[ctuAddr], &customMapBuf[ctuAddrHor], subCtuWidth * 2);
                        }

                        if (((subCtuStartY + subCtuHeight) & 1))
                        {
                            ctuAddr += mbWidth;
                                hevc_fill_map(subCtuStartX, subCtuStartX + subCtuWidth, subCtuStartY + subCtuHeight - 1,
                                              subCtuStartY + subCtuHeight, mbWidth, phostEncConfig->roiIndex[idx].roiqp,
                                              &ctuAddr, &ctuAddrHor, customMapBuf);
                        }
                    }
                }
            }
        }
    }

    kernel_neon_begin();
    MHAL_NEON_VENC_ACCMAP((MS_U8 *)phostEncConfig->vbHostMapBuf.virt_addr, curBufSize, &sumQp);
    kernel_neon_end();

    encParam->customMapOpt.roiAvgQp = (sumQp + (curBufSize >> 1)) / curBufSize;
    encParam->customMapOpt.addrCustomMap = phostEncConfig->vbHostMapBuf.phys_addr;
    if (pCtx->pFlushCacheCb)
        pCtx->pFlushCacheCb((void *)phostEncConfig->vbHostMapBuf.virt_addr, curBufSize);
    else
        CamOsMemFlush((void *)phostEncConfig->vbHostMapBuf.virt_addr, curBufSize);
}

static inline void SetCustomerMap(MhalVencCtx *pCtx, EncParam *encParam, uint32 frameIdx)
{
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;

    encParam->customMapOpt.customLambdaMapEnable = 0;
    encParam->customMapOpt.customCoefDropEnable = 0;
    if (phostEncConfig->roi_enable || phostEncConfig->qpmap_enable)
    {
        encParam->customMapOpt.customRoiMapEnable = 1;
    }
    else
    {
        encParam->customMapOpt.customRoiMapEnable = 0;
    }

    _CheckBackGroundSkip(pCtx, encParam, frameIdx);

    encParam->enSkipCtu = 0;
    if (phostEncConfig->bgSkip || phostEncConfig->force_mode_enable)
    {
        encParam->enSkipCtu = 1;
        encParam->customMapOpt.customModeMapEnable = 1;
    }
    else
    {
        encParam->customMapOpt.customModeMapEnable = 0;
    }

    if (phostEncConfig->hostBufReset
        && (encParam->customMapOpt.customRoiMapEnable || encParam->customMapOpt.customLambdaMapEnable
            || encParam->customMapOpt.customModeMapEnable || encParam->customMapOpt.customCoefDropEnable))
    {
        SetMapData(pCtx, encParam);
        phostEncConfig->hostBufReset = 0;
    }
}

static inline void SetEncPicParam(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf, EncParam *encParam)
{
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    uint32 frameIdx = pCtx->frameIdx % (uint32)pCtx->intraPeriod;

    encParam->picStreamBufferAddr = pstInOutBuf->phyOutputBuf;
    encParam->picStreamBufferSize = pstInOutBuf->u32OutputBufSize;

    encParam->srcIdx = 0;
    encParam->srcEndFlag = 0;
    if (phostEncConfig->resolution_w >= pstInOutBuf->u32InputYUVBuf1Stride)
        encParam->sourceFrame->stride = phostEncConfig->resolution_w;
    else
        encParam->sourceFrame->stride = pstInOutBuf->u32InputYUVBuf1Stride;
    encParam->sourceFrame->bufY = pstInOutBuf->phyInputYUVBuf1 + phostEncConfig->crop_x
                                  + phostEncConfig->crop_y * encParam->sourceFrame->stride;
    encParam->sourceFrame->bufCb = pstInOutBuf->phyInputYUVBuf2 + phostEncConfig->crop_x
                                   + phostEncConfig->crop_y * encParam->sourceFrame->stride / 2;
    encParam->sourceFrame->bufCr = -1;
    encParam->sourceFrame->cbcrInterleave = 1;
    encParam->sourceFrame->sourceLBurstEn = 0;
    encParam->skipPicture = 0;
    encParam->forceAllCtuCoefDropEnable = 0;

    encParam->forcePicQpEnable = 0;
    encParam->forcePicQpI = 0;
    encParam->forcePicQpP = 0;
    encParam->forcePicQpB = 0;
    if (pstInOutBuf->bRequestI)
    {
        pstInOutBuf->bRequestI = 0;
        encParam->forcePicTypeEnable = 1;
        encParam->forcePicType = 3;
        VEN_INFO("FLAGS_IDR set for ctx 0x%x. codec is 0x%x\n", pCtx->pHandle->instIndex, pCtx->pHandle->codecMode);
        pCtx->frameIdx = 0;
        frameIdx = 0;
    }
    else
    {
        encParam->forcePicTypeEnable = 0;
        encParam->forcePicType = 0;
    }

    if (phostEncConfig->useAsLongtermPeriod > 0 || phostEncConfig->refLongtermPeriod > 0)
    {
        encParam->useCurSrcAsLongtermPic =
            (phostEncConfig->useAsLongtermPeriod ? frameIdx % phostEncConfig->useAsLongtermPeriod : frameIdx) == 0 ? 1 : 0;
        encParam->useLongtermRef = (frameIdx % phostEncConfig->refLongtermPeriod) == 0 ? 1 : 0;
    }
    else
    {
        encParam->useCurSrcAsLongtermPic = 0;
        encParam->useLongtermRef = 0;
    }

    encParam->codeOption.implicitHeaderEncode = 1;
    encParam->codeOption.encodeAUD = 0;
    encParam->codeOption.encodeEOS = 0;
    encParam->codeOption.encodeEOB = 0;

    SetCustomerMap(pCtx, encParam, frameIdx);

    if (phostEncConfig->p_usr_data && phostEncConfig->i_usr_size)
    {
        encParam->prefix_sei_in.sei_data_addr = phostEncConfig->vbUserDataBuf.phys_addr;
        encParam->prefix_sei_in.sei_data_info.field.nal_enable = 1;
        encParam->prefix_sei_in.sei_data_info.field.nal_size = phostEncConfig->i_usr_size;
    }
    else
    {
        memset(&encParam->prefix_sei_in, 0, sizeof(encParam->prefix_sei_in));
    }

    if (phostEncConfig->vbSeiMessageBuf.size && phostEncConfig->vbSeiMessageBuf.phys_addr)
    {
        encParam->prefix_sei_message.sei_data_addr = phostEncConfig->vbSeiMessageBuf.phys_addr;
        encParam->prefix_sei_message.sei_data_info.field.nal_enable = 1;
        encParam->prefix_sei_message.sei_data_info.field.nal_size = phostEncConfig->vbSeiMessageBuf.size;
        VEN_DBG("%s:%d addr=0x%llx data=0x%x.\n", __FUNCTION__, 1244, encParam->prefix_sei_message.sei_data_addr,
                encParam->prefix_sei_message.sei_data_info.data);
    }
    else
    {
        memset(&encParam->prefix_sei_message, 0, sizeof(encParam->prefix_sei_message));
    }

    if (phostEncConfig->wp_param_flag & 0x1)
    {
        uint32 meanY, meanCb, meanCr, sigmaY, sigmaCb, sigmaCr;
        uint32 maxMean = (pCtx->pOpenInfo->bitstreamFormat == STD_AVC) ? 0xffff : (1 << pCtx->pOpenInfo->EncStdParam.waveParam.internalBitDepth) - 1;
        uint32 maxSigma = (pCtx->pOpenInfo->bitstreamFormat == STD_AVC) ? 0xffff : (1 << (pCtx->pOpenInfo->EncStdParam.waveParam.internalBitDepth + 6)) - 1;

        meanY = (maxMean < 255) ? maxMean : 255;
        meanCb = meanY;
        meanCr = meanY;
        sigmaY = (maxSigma < 255) ? maxSigma : 255;
        sigmaCb = sigmaY;
        sigmaCr = sigmaY;

        encParam->wpPixSigmaY = sigmaY;
        encParam->wpPixSigmaCb = sigmaCb;
        encParam->wpPixSigmaCr = sigmaCr;
        encParam->wpPixMeanY = meanY;
        encParam->wpPixMeanCb = meanCb;
        encParam->wpPixMeanCr = meanCr;
    }

    if (phostEncConfig->md_info_period)
        encParam->md_percentage = phostEncConfig->md_percentage;
    else
        encParam->md_percentage = 0xff;

    if (pstInOutBuf->u32Gardient)
        encParam->u16Gardient = (pstInOutBuf->u32Gardient > 0xffff) ? 0x7fff : pstInOutBuf->u32Gardient;
    else
        encParam->u16Gardient = 0xffff;

    encParam->s8QpOffset = pCtx->s8QpOffset;
    pCtx->s8QpOffset = 0;
    encParam->input_ring_param = (pstInOutBuf->u16RingBufStartline << 16) | pstInOutBuf->u16RingBufHeight;
}

MS_S32 MHAL_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    EncParam *encParam = NULL;
    RetType result;
    QueueStatusInfo qStatus = {0};
    VencDevStatic_t *pDevStat;
    int nRetryCount;

    VEN_DBG("[in %s %d] hInst:%p    pCtx->pHandle:%p    encParam:%p\n", __FUNCTION__, 5665, hInst, pCtx->pHandle,
            encParam);

    if (!pCtx || !pCtx->pHandle)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 5668);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->state < ENCODER_STATE_STREAM_ON)
    {
        VEN_ERR("Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__, 5672, pCtx->state);
        return E_MHAL_ERR_NOT_CONFIG;
    }
    pDevStat = &pCtx->pDevHandle->dev_stat;
    pCtx->u_fireincnt++;
    CamOsGetMonotonicTime(&pDevStat->encode_start_time);
    VencDoneStart.total_time[0] += _VencTimespecDiffNs(&pDevStat->utilization_end, &pDevStat->encode_start_time);
    VencDoneStart.total_time[1] += _VencTimespecDiffNs(&pDevStat->utilization_end, &pDevStat->encode_start_time);

    encParam = &pCtx->encParam;
    SetEncPicParam(pCtx, pstInOutBuf, encParam);
    memset(&qStatus, 0, sizeof(QueueStatusInfo));
    nRetryCount = 10;
    while (1)
    {
        VPU_EncGiveCommand(pCtx->pHandle, ENC_GET_QUEUE_STATUS, &qStatus);
        if (qStatus.instanceQueueCount != 4)
            break;

        VEN_WRN("[%s %d] COMMAND_QUEUE FULL\n", __FUNCTION__, 5693);
        nRetryCount--;
        if (nRetryCount == 0)
        {
            VEN_ERR("[%s %d] retry timeout, nRetryCount=%d, id=%d\n", __FUNCTION__, 5698, nRetryCount, pCtx->u8CtxId);
            return E_MHAL_ERR_BUSY;
        }
        CamOsUsSleep(5000);
    }

    pCtx->u_firemidcnt++;
    if (pCtx->pOpenInfo->enable_option)
    {
        result = VPU_EncGiveCommand(pCtx->pHandle, ENC_SET_PARA_CHANGE, pCtx->pOpenInfo);
        if (result == RETCODE_SUCCESS)
        {
            pCtx->pOpenInfo->enable_option = 0;
            VEN_INFO("[%s %d] ENC_SET_PARA_CHANGE queue successL\n", __FUNCTION__, 5709);
        }
        else if (result == RETCODE_QUEUEING_FAILURE)
        {
            VEN_WRN("[%s %d] ENC_SET_PARA_CHANGE Queue Full\n", __FUNCTION__, 5712);
        }
        else
        {
            VEN_ERR("[%s %d] VPU_EncGiveCommand[ENC_SET_PARA_CHANGE] failed Error code is 0x%x\n", __FUNCTION__, 5715,
                    result);
            ChekcAndPrintDebugInfo(pCtx->pHandle, 1, result);
            return E_MHAL_ERR_EXIST;
        }
    }

    pCtx->eStatus = CODEC_STATE_BUSY;
    pCtx->uEncodedSize = 0;
    pCtx->u_firecnt++;
    result = VPU_EncStartOneFrame(pCtx->pHandle, encParam);
    if (result == RETCODE_SUCCESS)
    {
        pCtx->frameIdx++;
        if (pCtx->hostEncConfig.md_info_period)
            pCtx->hostEncConfig.md_info_period--;
    }
    else if (result == RETCODE_QUEUEING_FAILURE)
    {
        VPU_EncGiveCommand(pCtx->pHandle, ENC_GET_QUEUE_STATUS, &qStatus);
        if (qStatus.instanceQueueCount == 0)
        {
            VEN_ERR("[%s %d] The queue[%d] is empty but it can't add a command\n", __FUNCTION__, 5733, pCtx->u8CtxId);
            return E_MHAL_ERR_BUSY;
        }
    }
    else
    {
        VEN_ERR("[%s %d] VPU_EncStartOneFrame failed Error code is 0x%x\n", __FUNCTION__, 5738, result);
        ChekcAndPrintDebugInfo(pCtx->pHandle, 1, result);
        HandleEncoderError(pCtx->pHandle, pCtx->frameIdx, NULL);
        return E_MHAL_ERR_EXIST;
    }

    pCtx->u_fireoutcnt++;
    {
        CamOsTimespec_t timer;

        CamOsGetMonotonicTime(&timer);
        pCtx->rc_stat[0].total_fire_time += _VencTimespecDiffNs(&pDevStat->encode_start_time, &timer);
        pCtx->rc_stat[1].total_fire_time += _VencTimespecDiffNs(&pDevStat->encode_start_time, &timer);
    }

    VEN_DBG("[%s %d]\n", __FUNCTION__, 5752);

    return 0;
}


static inline MHAL_VENC_REF_TYPE_e MHAL_VENC_CalcRefType(MhalVencCtx *pCtx, int picType, uint8 bEncDone)
{
    int intra_period_idx = pCtx->frameIdx % (uint32)pCtx->intraPeriod;
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    MHAL_VENC_REF_TYPE_e eRefType;

    if (bEncDone)
    {
        intra_period_idx = (intra_period_idx > 0) ? (intra_period_idx - 1) : (pCtx->intraPeriod - 1);
    }

    if ((bEncDone && picType == 0) || (!bEncDone && intra_period_idx == 0))
    {
        eRefType = E_MHAL_VENC_REF_TYPE_BASE_IDR;
        if (bEncDone)
            pCtx->frameIdx = 1;
    }
    else if (pCtx->eRefLayerMode == GOP_TWO_LAYER || pCtx->eRefLayerMode == GOP_THREE_LAYER)
    {
        if (intra_period_idx % 2 == 1)
        {
            eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
        }
        else
        {
        if (pCtx->eRefLayerMode == GOP_TWO_LAYER)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
        else if (intra_period_idx % 4 == 0)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
        else
            eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;

        if (intra_period_idx == pCtx->pOpenInfo->EncStdParam.waveParam.gopParam.customGopSize)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFTOIDR;
        }
    }
    else
    {
        if (phostEncConfig->useAsLongtermPeriod > 0 || phostEncConfig->refLongtermPeriod > 0)
        {
            if (intra_period_idx % phostEncConfig->refLongtermPeriod == 0)
            {
                if (phostEncConfig->longterm_pred_enable
                    && intra_period_idx % pCtx->intraPeriod != phostEncConfig->refLongtermPeriod)
                    eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
                else
                    eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFTOIDR;
            }
            else if ((intra_period_idx + 1) % phostEncConfig->refLongtermPeriod == 0)
                eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
            else
                eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;
        }
        else
        {
            if (intra_period_idx == 1)
                eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFTOIDR;
            else
                eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
        }
    }

    return eRefType;
}

MS_S32 MHAL_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    EncOutputInfo encOutputInfo;
    ENC_QUERY_WRPTR_SEL encWrPtrSel = 0;
    HostEncConfig *phostEncConfig;
    VencDevStatic_t *pDevStat;
    uint32 uClk2ndpuRate;
    VencFWPerformance_t FWPerformace;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;
    uint64 timer_ns_diff;
    performance_stati *pDoneStart = &VencDoneStart;

    CamOsGetMonotonicTime(&timer_start);

    VEN_DBG("[%s %d]\n", __FUNCTION__, 5777);

    if (!pCtx)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 5780);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (!pCtx->pHandle)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 5784);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (!pCtx->pDevHandle)
    {
        VEN_ERR("[%s %d] ERR pCtx->pDevHandle\n", __FUNCTION__, 5788);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (!pCtx->pDevHandle->venc_dev)
    {
        VEN_ERR("[%s %d] ERR pCtx->pDevHandle->venc_dev\n", __FUNCTION__, 5792);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->state < ENCODER_STATE_STREAM_ON)
    {
        VEN_ERR("Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__, 5796, pCtx->state);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    phostEncConfig = &pCtx->hostEncConfig;
    pDevStat = &pCtx->pDevHandle->dev_stat;

    pCtx->u_doneincnt++;
    VPU_EncGiveCommand(pCtx->pHandle, ENC_WRPTR_SEL, &encWrPtrSel);
    pCtx->u_donemidcnt++;
    memset(&encOutputInfo, 0, sizeof(EncOutputInfo));
    encOutputInfo.result = VPU_EncGetOutputInfo(pCtx->pHandle, &encOutputInfo);
    pCtx->u_donecnt++;
    if (encOutputInfo.result == RETCODE_REPORT_NOT_READY)
    {
        VEN_ERR("[%s %d] RETCODE_REPORT_NOT_READY\n", __FUNCTION__, 5810);
        return 0;
    }
    else if (encOutputInfo.result == RETCODE_VLC_BUF_FULL)
    {
        VEN_ERR("[%s %d] VLC BUFFER FULL!!! ALLOCATE MORE TASK BUFFER(%d)!!!\n", __FUNCTION__, 5814, 0);
    }
    else if (encOutputInfo.result != RETCODE_SUCCESS)
    {
        VEN_ERR("[%s %d] Failed to encode error[%d] = %d, %x. VPU_SW Reset\n", __FUNCTION__, 5818, pCtx->u8CtxId,
                encOutputInfo.result, encOutputInfo.errorReason);
        if (encOutputInfo.errorReason == 0x700)
        {
            pstEncRet->eStatus = E_MHAL_VENC_Result_Requset_I;
            return 0;
        }
        ChekcAndPrintDebugInfo(pCtx->pHandle, 1, encOutputInfo.result);
        HandleEncoderError(pCtx->pHandle, encOutputInfo.encPicCnt, &encOutputInfo);
        return 0;
    }
    else
    {
        phostEncConfig->i_usr_cnt = 0;
        phostEncConfig->i_usr_size = 0;
    }

    if (encOutputInfo.warnInfo & 0x800000)
    {
        pstEncRet->eStatus = E_MHAL_VENC_Result_INPUT_RING_OVERFLOW;
        VEN_ERR("input ring overflow!!!\n");
    }
    else
    {
        pstEncRet->eStatus = E_MHAL_VENC_Result_DEFAULT;
    }

    if (encOutputInfo.drop_cnt)
        VEN_WRN("venc drop  frame %d\n", encOutputInfo.drop_cnt);

    if (g_u8ErrFlag)
    {
        memset(&pstEncRet->stFrameInfo, 0, sizeof(MHAL_VENC_FrameInfo_t));
        pstEncRet->phyOutputBuf = 0;
        pstEncRet->u32OutputBufUsed = 0;
        pstEncRet->stFrameInfo.eRefType = E_MHAL_VENC_REF_TYPE_MAX;
        pstEncRet->eStatus = E_MHAL_VENC_Result_Requset_I;
    }
    else
    {
        pstEncRet->phyOutputBuf = encOutputInfo.rdPtr;
        pstEncRet->u32OutputBufUsed = encOutputInfo.bitstreamSize;
        pstEncRet->stFrameInfo.u32HeaderSize = 0;
        pstEncRet->stFrameInfo.u32MseMul256 = 0;
        pstEncRet->stFrameInfo.u64Sse = ((uint64)encOutputInfo.picDistortionHigh << 32) + encOutputInfo.picDistortionLow;
        pstEncRet->stFrameInfo.u32Psnr = 0;
        pstEncRet->stFrameInfo.pDumpInfo = NULL;
        pstEncRet->stFrameInfo.u32IntraCount = encOutputInfo.numOfIntra;
        pstEncRet->stFrameInfo.u32InterCount = encOutputInfo.numOfMerge + encOutputInfo.numOfSkipBlock;
        pstEncRet->stFrameInfo.u32SkipCount = encOutputInfo.numOfSkipBlock;
        pstEncRet->stFrameInfo.u32MergeCount = encOutputInfo.numOfMerge;
        pstEncRet->stFrameInfo.eRefType = MHAL_VENC_CalcRefType(pCtx, encOutputInfo.picType, 1);
    }

    pCtx->eStatus = CODEC_STATE_IDLE;
    pCtx->u_doneoutcnt++;

    pCtx->u32EncCnt++;
    pCtx->eRefType = pstEncRet->stFrameInfo.eRefType;
    pCtx->u32EncSize = encOutputInfo.bitstreamSize;
    pCtx->u8Qp = encOutputInfo.avgCtuQp;

    memset(&FWPerformace, 0, sizeof(VencFWPerformance_t));
    uClk2ndpuRate = pCtx->pDevHandle->venc_dev->clk_2ndpu_rate;
    FWPerformace.uSeekTime = (uint64)(encOutputInfo.encPrepareEndTick - encOutputInfo.encPrepareStartTick)
                             * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
    FWPerformace.uEncodingTime = (uint64)(encOutputInfo.encProcessingEndTick - encOutputInfo.encProcessingStartTick)
                                 * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
    FWPerformace.uPackagingTime = (uint64)(encOutputInfo.encEncodeEndTick - encOutputInfo.encEncodeStartTick)
                                  * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
    FWPerformace.uTotalTime = (uint64)(encOutputInfo.encEncodeEndTick - encOutputInfo.encHostCmdTick)
                              * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
    FWPerformace.uTimeEncStartToPackStart = (uint64)(encOutputInfo.encEncodeStartTick
                                                     - encOutputInfo.encProcessingStartTick)
                                            * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;

    VEN_INFO("RefType%d, SeekTime %u.%03u, EncodingTime %u.%03u, PackagingTime %u.%03u, TotalTime %u.%03u, "
             "EncodeStartToPackagingStartTime %u.%03u\n",
             pstEncRet->stFrameInfo.eRefType, FWPerformace.uSeekTime / 1000, FWPerformace.uSeekTime % 1000,
             FWPerformace.uEncodingTime / 1000, FWPerformace.uEncodingTime % 1000,
             FWPerformace.uPackagingTime / 1000, FWPerformace.uPackagingTime % 1000,
             FWPerformace.uTotalTime / 1000, FWPerformace.uTotalTime % 1000,
             FWPerformace.uTimeEncStartToPackStart / 1000, FWPerformace.uTimeEncStartToPackStart % 1000);

    if (pstEncRet->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        pCtx->FWPfStat[0] = FWPerformace;
    else
        pCtx->FWPfStat[1] = FWPerformace;

    if (FWPerformace.uEncodingTime >= pCtx->FWPfStat[2].uEncodingTime)
        pCtx->FWPfStat[2] = FWPerformace;

    if (FWPerformace.uPackagingTime >= pCtx->FWPfStat[3].uPackagingTime)
        pCtx->FWPfStat[3] = FWPerformace;

    if (FWPerformace.uTotalTime >= pCtx->FWPfStat[4].uTotalTime)
        pCtx->FWPfStat[4] = FWPerformace;

    CamOsGetMonotonicTime(&timer);
    pCtx->rc_stat[0].total_byte += pCtx->u32EncSize;
    pCtx->rc_stat[0].total_frame++;
    pCtx->rc_stat[0].total_drop_frame += encOutputInfo.drop_cnt;
    pCtx->rc_stat[1].total_byte += pCtx->u32EncSize;
    pCtx->rc_stat[1].total_frame++;
    pCtx->rc_stat[1].total_drop_frame += encOutputInfo.drop_cnt;
    pCtx->rc_stat[2].total_byte += pCtx->u32EncSize;
    pCtx->rc_stat[2].total_frame++;
    pCtx->rc_stat[2].total_drop_frame += encOutputInfo.drop_cnt;
    pCtx->rc_stat[3].total_byte += pCtx->u32EncSize;
    pCtx->rc_stat[3].total_frame++;
    pCtx->rc_stat[3].total_drop_frame += encOutputInfo.drop_cnt;
    pCtx->rc_stat[4].total_byte += pCtx->u32EncSize;
    pCtx->rc_stat[4].total_frame++;
    pCtx->rc_stat[0].total_time += _VencTimespecDiffNs(&pDevStat->encode_start_time, &timer);
    pCtx->rc_stat[1].total_time += _VencTimespecDiffNs(&pDevStat->encode_start_time, &timer);
    pCtx->rc_stat[0].total_isr_time += pDevStat->encode_total_ns0;
    pCtx->rc_stat[1].total_isr_time += pDevStat->encode_total_ns0;
    pCtx->rc_stat[0].total_isr_done_time += _VencTimespecDiffNs(&pDevStat->isr_end_time, &timer);
    pCtx->rc_stat[1].total_isr_done_time += _VencTimespecDiffNs(&pDevStat->isr_end_time, &timer);
    pCtx->rc_stat[0].total_done_time += _VencTimespecDiffNs(&timer_start, &timer);
    pCtx->rc_stat[1].total_done_time += _VencTimespecDiffNs(&timer_start, &timer);
    pDoneStart->total_frame[0]++;
    pDoneStart->total_frame[1]++;
    pCtx->FWPfStat[6].uSeekTime += FWPerformace.uSeekTime;
    pCtx->FWPfStat[6].uEncodingTime += FWPerformace.uEncodingTime;
    pCtx->FWPfStat[6].uPackagingTime += FWPerformace.uPackagingTime;
    pCtx->FWPfStat[6].uTotalTime += FWPerformace.uTotalTime;
    pCtx->FWPfStat[6].uTimeEncStartToPackStart += FWPerformace.uTimeEncStartToPackStart;
    pCtx->FWPfStat[8].uSeekTime += FWPerformace.uSeekTime;
    pCtx->FWPfStat[8].uEncodingTime += FWPerformace.uEncodingTime;
    pCtx->FWPfStat[8].uPackagingTime += FWPerformace.uPackagingTime;
    pCtx->FWPfStat[8].uTotalTime += FWPerformace.uTotalTime;
    pCtx->FWPfStat[8].uTimeEncStartToPackStart += FWPerformace.uTimeEncStartToPackStart;
    if (pstEncRet->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
    {
        pCtx->rc_stat[0].total_i_frame++;
        pCtx->rc_stat[1].total_i_frame++;
        pCtx->rc_stat[0].total_i_isr_done_time += pDevStat->encode_total_ns0;
        pCtx->rc_stat[1].total_i_isr_done_time += pDevStat->encode_total_ns0;
    }
    else
    {
        pCtx->rc_stat[0].total_p_frame++;
        pCtx->rc_stat[1].total_p_frame++;
        pCtx->rc_stat[0].total_p_isr_done_time += pDevStat->encode_total_ns0;
        pCtx->rc_stat[1].total_p_isr_done_time += pDevStat->encode_total_ns0;
    }
    pDevStat->encode_total_ns0 = 0;

    CamOsGetMonotonicTime(&timer);
    if (_VencTimespecDiffNs(&pDoneStart->start[0], &timer) > 1000000000 && pDoneStart->total_frame[0])
    {
        pDoneStart->start[0] = timer;
        pDoneStart->av_time[0] = CamOsMathDivU64(pDoneStart->total_time[0], pDoneStart->total_frame[0] * 10000,
                                                 &g_uiremainder);
        pDoneStart->total_time[0] = 0;
        pDoneStart->total_frame[0] = 0;
    }

    if (_VencTimespecDiffNs(&pDoneStart->start[1], &timer) > 3000000000ULL && pDoneStart->total_frame[1])
    {
        pDoneStart->start[1] = timer;
        pDoneStart->av_time[1] = CamOsMathDivU64(pDoneStart->total_time[1], pDoneStart->total_frame[1] * 10000,
                                                 &g_uiremainder);
        pDoneStart->total_time[1] = 0;
        pDoneStart->total_frame[1] = 0;
    }

    CamOsGetMonotonicTime(&timer);
    timer_ns_diff = _VencTimespecDiffNs(&pCtx->rc_stat[0].rc_calc_start, &timer);
    if (timer_ns_diff > 1000000000 && pCtx->rc_stat[0].total_frame)
    {
        uint64 temp = pCtx->rc_stat[0].total_byte * 8 * 1000000000;

        pCtx->rc_stat[0].rc_calc_start = timer;
        pCtx->rc_stat[0].kbps = CamOsMathDivU64(temp, timer_ns_diff * 1024, &g_uiremainder);
        pCtx->rc_stat[0].total_byte = 0;
        temp = (uint64)pCtx->rc_stat[0].total_drop_frame * 100 * 1000000000;
        pCtx->rc_stat[0].drop_fps = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
        temp = pCtx->rc_stat[0].total_frame * 100 * 1000000000;
        pCtx->rc_stat[0].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
        pCtx->rc_stat[0].av_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_time,
                                                      pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_fire_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_fire_time,
                                                           pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_isr_time,
                                                          pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_done_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_done_time,
                                                           pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_isr_done_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_isr_done_time,
                                                               pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_done_start_time_ms = pDoneStart->av_time[0];
        if (pCtx->rc_stat[0].total_i_frame)
        {
            pCtx->rc_stat[0].av_i_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_i_isr_done_time,
                                                                pCtx->rc_stat[0].total_i_frame * 10000,
                                                                &g_uiremainder);
            pCtx->rc_stat[0].total_i_frame = 0;
            pCtx->rc_stat[0].total_i_isr_done_time = 0;
        }

        if (pCtx->rc_stat[0].total_p_frame)
            pCtx->rc_stat[0].av_p_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_p_isr_done_time,
                                                                pCtx->rc_stat[0].total_p_frame * 10000,
                                                                &g_uiremainder);

        pCtx->FWPfStat[5].uSeekTime = pCtx->FWPfStat[6].uSeekTime / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[5].uEncodingTime = pCtx->FWPfStat[6].uEncodingTime / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[5].uPackagingTime = pCtx->FWPfStat[6].uPackagingTime / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[5].uTotalTime = pCtx->FWPfStat[6].uTotalTime / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[5].uTimeEncStartToPackStart = pCtx->FWPfStat[6].uTimeEncStartToPackStart
                                                     / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[6].uSeekTime = 0;
        pCtx->FWPfStat[6].uEncodingTime = 0;
        pCtx->FWPfStat[6].uPackagingTime = 0;
        pCtx->FWPfStat[6].uTotalTime = 0;
        pCtx->FWPfStat[6].uTimeEncStartToPackStart = 0;

        pCtx->rc_stat[0].total_frame = 0;
        pCtx->rc_stat[0].total_time = 0;
        pCtx->rc_stat[0].total_fire_time = 0;
        pCtx->rc_stat[0].total_isr_time = 0;
        pCtx->rc_stat[0].total_done_time = 0;
        pCtx->rc_stat[0].total_isr_done_time = 0;
        pCtx->rc_stat[0].total_p_frame = 0;
        pCtx->rc_stat[0].total_p_isr_done_time = 0;
        pCtx->rc_stat[0].total_drop_frame = 0;
    }

    CamOsGetMonotonicTime(&timer);
    timer_ns_diff = _VencTimespecDiffNs(&pCtx->rc_stat[1].rc_calc_start, &timer);
    if (timer_ns_diff > 3000000000ULL && pCtx->rc_stat[1].total_frame)
    {
        uint64 temp = pCtx->rc_stat[1].total_byte * 8 * 1000000000;

        pCtx->rc_stat[1].rc_calc_start = timer;
        pCtx->rc_stat[1].kbps = CamOsMathDivU64(temp, timer_ns_diff * 1024, &g_uiremainder);
        pCtx->rc_stat[1].total_byte = 0;
        temp = (uint64)pCtx->rc_stat[1].total_drop_frame * 100 * 1000000000;
        pCtx->rc_stat[1].drop_fps = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
        temp = pCtx->rc_stat[1].total_frame * 100 * 1000000000;
        pCtx->rc_stat[1].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
        pCtx->rc_stat[1].av_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_time,
                                                      pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_fire_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_fire_time,
                                                           pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_isr_time,
                                                          pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_done_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_done_time,
                                                           pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_isr_done_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_isr_done_time,
                                                               pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_done_start_time_ms = pDoneStart->av_time[1];
        if (pCtx->rc_stat[1].total_i_frame)
        {
            pCtx->rc_stat[1].av_i_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_i_isr_done_time,
                                                                pCtx->rc_stat[1].total_i_frame * 10000,
                                                                &g_uiremainder);
            pCtx->rc_stat[1].total_i_frame = 0;
            pCtx->rc_stat[1].total_i_isr_done_time = 0;
        }

        if (pCtx->rc_stat[1].total_p_frame)
            pCtx->rc_stat[1].av_p_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_p_isr_done_time,
                                                                pCtx->rc_stat[1].total_p_frame * 10000,
                                                                &g_uiremainder);

        pCtx->FWPfStat[7].uSeekTime = pCtx->FWPfStat[8].uSeekTime / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[7].uEncodingTime = pCtx->FWPfStat[8].uEncodingTime / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[7].uPackagingTime = pCtx->FWPfStat[8].uPackagingTime / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[7].uTotalTime = pCtx->FWPfStat[8].uTotalTime / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[7].uTimeEncStartToPackStart = pCtx->FWPfStat[8].uTimeEncStartToPackStart
                                                     / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[8].uSeekTime = 0;
        pCtx->FWPfStat[8].uEncodingTime = 0;
        pCtx->FWPfStat[8].uPackagingTime = 0;
        pCtx->FWPfStat[8].uTotalTime = 0;
        pCtx->FWPfStat[8].uTimeEncStartToPackStart = 0;

        pCtx->rc_stat[1].total_frame = 0;
        pCtx->rc_stat[1].total_time = 0;
        pCtx->rc_stat[1].total_fire_time = 0;
        pCtx->rc_stat[1].total_isr_time = 0;
        pCtx->rc_stat[1].total_done_time = 0;
        pCtx->rc_stat[1].total_isr_done_time = 0;
        pCtx->rc_stat[1].total_p_frame = 0;
        pCtx->rc_stat[1].total_p_isr_done_time = 0;
        pCtx->rc_stat[1].total_drop_frame = 0;
    }

    CamOsGetMonotonicTime(&timer);
    timer_ns_diff = _VencTimespecDiffNs(&pCtx->rc_stat[2].rc_calc_start, &timer);
    if (timer_ns_diff > 5000000000ULL)
    {
        uint64 temp = pCtx->rc_stat[2].total_byte * 8 * 1000000000;

        pCtx->rc_stat[2].rc_calc_start = timer;
        pCtx->rc_stat[2].kbps = CamOsMathDivU64(temp, timer_ns_diff * 1024, &g_uiremainder);
        pCtx->rc_stat[2].total_byte = 0;
        temp = (uint64)pCtx->rc_stat[2].total_drop_frame * 100 * 1000000000;
        pCtx->rc_stat[2].drop_fps = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
        temp = pCtx->rc_stat[2].total_frame * 100 * 1000000000;
        pCtx->rc_stat[2].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
        pCtx->rc_stat[2].total_frame = 0;
        pCtx->rc_stat[2].total_drop_frame = 0;
    }

    CamOsGetMonotonicTime(&timer);
    timer_ns_diff = _VencTimespecDiffNs(&pCtx->rc_stat[3].rc_calc_start, &timer);
    if (timer_ns_diff > 10000000000ULL)
    {
        uint64 temp = pCtx->rc_stat[3].total_byte * 8 * 1000000000;

        pCtx->rc_stat[3].rc_calc_start = timer;
        pCtx->rc_stat[3].kbps = CamOsMathDivU64(temp, timer_ns_diff * 1024, &g_uiremainder);
        pCtx->rc_stat[3].total_byte = 0;
        temp = (uint64)pCtx->rc_stat[3].total_drop_frame * 100 * 1000000000;
        pCtx->rc_stat[3].drop_fps = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
        temp = pCtx->rc_stat[3].total_frame * 100 * 1000000000;
        pCtx->rc_stat[3].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
        pCtx->rc_stat[3].total_frame = 0;
        pCtx->rc_stat[3].total_drop_frame = 0;
    }

    if (pstEncRet->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
    {
        pCtx->rc_stat[4].gop_byte = pCtx->rc_stat[4].total_byte - pCtx->u32EncSize;
        pCtx->rc_stat[4].total_byte = pCtx->u32EncSize;
    }

    CamOsGetMonotonicTime(&pDevStat->utilization_end);

    VEN_INFO("%5d     %5d %5d    %08x  %08x %8x     %2d     %2d %04x    %d  %8d %8d\n", encOutputInfo.encPicCnt,
             encOutputInfo.picType, encOutputInfo.reconFrameIndex, encOutputInfo.rdPtr, encOutputInfo.wrPtr,
             encOutputInfo.bitstreamSize, encOutputInfo.encSrcIdx, encOutputInfo.releaseSrcFlag,
             encOutputInfo.frameCycle, encOutputInfo.prepareCycle, encOutputInfo.processing,
             encOutputInfo.EncodedCycle);
    VEN_DBG("[%s %d]\n", __FUNCTION__, 6113);

    return 0;
}


MS_S32 MHAL_VENC_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6124);
    if (!pCtx)
    {
        VEN_ERR("[%s %d] ERR ctx\n", __FUNCTION__, 6127);
        return E_MHAL_ERR_NULL_PTR;
    }
    pstParam->u32IntrAlBufSize = 0;
    pstParam->u32IntrRefBufSize = 0;
    pstParam->stMfcodec.u32Size = 0;
    pstParam->u32RefBufNum = 0;
    VEN_DBG("[%s %d]\n", __FUNCTION__, 6137);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    return 0;
}

static inline unsigned int get_inst_idx(unsigned int reg_val)
{
    unsigned int inst_idx;

    reg_val &= 0xffff;
    for (inst_idx = 0; inst_idx < 16; inst_idx++)
    {
        if ((reg_val >> inst_idx) & 1)
            return inst_idx;
    }
    VEN_ERR("channel index overflow:%x\n", reg_val);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam)
{
    MhalVencDev *pDev = (MhalVencDev *)hDev;
    MhalVencCtx *pCtx = NULL;
    unsigned int intr_reason = 0;
    unsigned int intr_inst_index;
    unsigned int empty_inst;
    unsigned int done_inst;
    unsigned int other_inst;
    PhyAddr paRdPtr;
    PhyAddr paWrPtr;
    int size;
    ENC_QUERY_WRPTR_SEL encWrPtrSel = GET_ENC_PIC_DONE_WRPTR;

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6164);
    if (!pDev)
    {
        VEN_ERR("In %s:%d parameter pDev is null! pDev=%p\n", __FUNCTION__, 6167, pDev);
        return 3;
    }
    pstParam->eEncSts = E_MHAL_VENC_OTHERS;
    pstParam->phyCurrInBuf = 0;
    pstParam->phyCurrOutBuf = 0;
    pstParam->u32CurrOutBufSize = 0;
    {
        u16 val = *(volatile u16 *)0xFD226A8C;
        *(volatile u16 *)0xFD226A8C = val | 0x1;
        *(volatile u16 *)0xFD226A8C = val & ~0x1;
    }
    if (codec3_read_register(0, 0x44))
    {
        intr_reason = codec3_read_register(0, 0x4C);
        empty_inst = codec3_read_register(0, 0x1E4);
        done_inst = codec3_read_register(0, 0x1E8);
        other_inst = codec3_read_register(0, 0x1FC);
        VEN_DBG("[%s %d] irq reason=0x%x, empty_inst=0x%x, done_inst=0x%x, other_inst=0x%x \n", __FUNCTION__, 6192, intr_reason, empty_inst, done_inst, other_inst);
        if (intr_reason == 0x8000)
        {
            intr_inst_index = get_inst_idx(empty_inst);
            pCtx = pDev->p_mctx[intr_inst_index];
            empty_inst &= ~(1 << intr_inst_index);
            codec3_write_register(0, 0x1E4, empty_inst);
            if (pCtx->eStatus != 1 && pCtx->eStatus != 4 && pCtx->eStatus != 6)
                VEN_ERR("inst[%d] going wrong INT_BSBUF_FULL at status:%x !\n", intr_inst_index, pCtx->eStatus);
            pstParam->eEncSts = E_MHAL_VENC_BUF_RDY_UNDER_RUN;
            pCtx->eStatus = 4;
            encWrPtrSel = GET_ENC_BSBUF_FULL_WRPTR;
            VPU_EncGiveCommand(pCtx->pHandle, ENC_WRPTR_SEL, &encWrPtrSel);
            VPU_BitstreamBufGet(pCtx->pHandle, &paRdPtr, &paWrPtr, &size);
            pstParam->phyCurrInBuf = pCtx->encParam.sourceFrame->bufY;
            pstParam->phyCurrOutBuf = paRdPtr;
            pstParam->u32CurrOutBufSize = size;
            pCtx->uEncodedSize += size;
            pCtx->u_isrcnt++;
            if (size != pCtx->encParam.picStreamBufferSize)
                VEN_NOTE("inst[%d] picStreamBufferSize:0x%x != BufFullSzie:0x%x\n", intr_inst_index, pCtx->encParam.picStreamBufferSize, size);
            VEN_NOTE("BSP_FULL %p, %p, %x\n", (void *)paRdPtr, (void *)paWrPtr, size);
        }
        else if (intr_reason == 0x40 || intr_reason == 0x200)
        {
            intr_inst_index = get_inst_idx(done_inst);
            done_inst &= ~(1 << intr_inst_index);
            codec3_write_register(0, 0x1E8, done_inst);
        }
        else if (intr_reason & 0x100)
        {
            intr_inst_index = get_inst_idx(done_inst);
            pCtx = pDev->p_mctx[intr_inst_index];
            done_inst &= ~(1 << intr_inst_index);
            codec3_write_register(0, 0x1E8, done_inst);
            pstParam->eEncSts = E_MHAL_VENC_FRM_DONE;
            pCtx->eStatus = 2;
            pCtx->u_isrcnt++;
            pCtx->u_done_isrCnt++;
            CamOsGetMonotonicTime(&pDev->dev_stat.isr_end_time);
            pDev->dev_stat.encode_total_ns0 = _VencTimespecDiffNs(&pDev->dev_stat.encode_start_time, &pDev->dev_stat.isr_end_time);
        }
        else if (intr_reason == 0x2000)
        {
            intr_inst_index = done_inst & 0xF;
            pCtx = pDev->p_mctx[intr_inst_index];
            done_inst &= ~(1 << intr_inst_index);
            codec3_write_register(0, 0x1E8, done_inst);
            encWrPtrSel = GET_ENC_LOW_LATENCY_WRPTR;
            VPU_EncGiveCommand(pCtx->pHandle, ENC_WRPTR_SEL, &encWrPtrSel);
            VPU_BitstreamBufGet(pCtx->pHandle, &paRdPtr, &paWrPtr, &size);
            pstParam->phyCurrInBuf = pCtx->encParam.sourceFrame->bufY;
            pstParam->phyCurrOutBuf = paRdPtr;
            pstParam->u32CurrOutBufSize = size;
            pstParam->eEncSts = E_MHAL_VENC_SLICE_DONE;
            pCtx->eStatus = 6;
            pCtx->u_isrcnt++;
            VEN_NOTE("INT_WAVE5_ENC_LOW_LATENCY ll=%d, u_firecnt=0x%x, %p, %p, %x, in=0x%x,0x%x\n", pCtx->encParam.vcpuHostLowLatencyEn, pCtx->u_firecnt, (void *)paRdPtr, (void *)paWrPtr, size, pCtx->encParam.picStreamBufferAddr, pCtx->encParam.picStreamBufferSize);
        }
        else if (intr_reason != 0x800)
        {
            if (intr_reason != 0x1000)
            {
                VEN_ERR("unknowirq reason=0x%x, empty_inst=0x%x, done_inst=0x%x, other_inst=0x%x \n", intr_reason, empty_inst, done_inst, other_inst);
                intr_inst_index = other_inst & 0xFF;
                if (intr_inst_index < 16)
                {
                    pCtx = pDev->p_mctx[intr_inst_index];
                    if (pCtx)
                        pCtx->u_isrcnt++;
                }
            }
            else
            {
                intr_inst_index = get_inst_idx(empty_inst);
                pCtx = pDev->p_mctx[intr_inst_index];
                pstParam->eEncSts = E_MHAL_VENC_HW_TIMEOUT;
                pCtx->eStatus = 3;
                pCtx->u_isrcnt++;
                pCtx->u_hwerr_isrCnt++;
                empty_inst &= ~(1 << intr_inst_index);
                codec3_write_register(0, 0x1E4, empty_inst);
                VEN_WRN("instance %d error\n", intr_inst_index);
            }
        }
        else
        {
            intr_inst_index = get_inst_idx(empty_inst);
            pCtx = pDev->p_mctx[intr_inst_index];
            pstParam->eEncSts = E_MHAL_VENC_RE_ENCODE;
            VPU_BitstreamBufGet(pCtx->pHandle, &paRdPtr, &paWrPtr, &size);
            pstParam->phyCurrInBuf = pCtx->encParam.sourceFrame->bufY;
            pCtx->u_isrcnt++;
            empty_inst &= ~(1 << intr_inst_index);
            codec3_write_register(0, 0x1E4, empty_inst);
            VEN_NOTE("instance %d re-enocde\n", intr_inst_index);
        }
        pstParam->phInst = pCtx;
    }
    codec3_write_register(0, 0x34, intr_reason);
    codec3_write_register(0, 0x3C, 1);
    VEN_DBG("[%s %d]\n", __FUNCTION__, 6300);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    struct MhalVencDev_t *pDev = (struct MhalVencDev_t *)hDev;
    MhalVencCtx *pCtx = NULL;
    int i;

    if (!pDev)
    {
        VEN_ERR("[%s %d] ERR dev\n", __FUNCTION__, 6312);
        return E_MHAL_ERR_NULL_PTR;
    }

    for (i = 0; i < 16; i++)
    {
        pCtx = (MhalVencCtx *)pDev->p_mctx[i];
        if (pCtx && (pCtx->eStatus == CODEC_STATE_OUTBUF_FULL || pCtx->eStatus == 6))
            break;
    }

    if (i == 16)
    {
        VEN_ERR("[%s %d] no chn buf full\n", __FUNCTION__, 6324);
        return E_MHAL_ERR_NOT_PERM;
    }

    if (VPU_EncUpdateNewBitstreamBuffer(pCtx->pHandle, pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize) != RETCODE_SUCCESS)
    {
        VEN_ERR("[%s %d] update bitstream buffer fail\n", __FUNCTION__, 6329);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pCtx->encParam.picStreamBufferAddr = pstAddOutBuf->phyOutBuff;
    pCtx->encParam.picStreamBufferSize = pstAddOutBuf->u32OutBuffSize;

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6336);
    return 0;
}


MS_S32 MHAL_VENC_Wrapper_EncodeCancel(MHAL_VENC_INST_HANDLE hInst)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;

    if (!pCtx || !pCtx->pHandle)
        return E_MHAL_ERR_NULL_PTR;

    pCtx->u_cancelcnt++;

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6357);

    if (!pCtx)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 6360);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (!pCtx->pHandle)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 6364);
        return E_MHAL_ERR_NULL_PTR;
    }

    switch (pCtx->eStatus)
    {
        case CODEC_STATE_IDLE:
            *penStatus = E_MHAL_VENC_TASK_IDLE;
            break;
        case CODEC_STATE_BUSY:
        case CODEC_STATE_OUTBUF_FULL:
            *penStatus = E_MHAL_VENC_TASK_BUSY;
            break;
        case CODEC_STATE_DONE:
            *penStatus = E_MHAL_VENC_TASK_DONE;
            break;
        case CODEC_STATE_HW_TIMEOUT:
            *penStatus = E_MHAL_VENC_TASK_HW_TIMEOUT;
            g_u8ErrFlag = 1;
            break;
        default:
            *penStatus = E_MHAL_VENC_TASK_IDLE;
            break;
    }

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6388);
    return 0;
}
