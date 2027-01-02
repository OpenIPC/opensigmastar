#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/moduleparam.h>
#include <linux/stat.h>
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_venc.h"
#include "../../hal/i6e/fwVPU_if.h"
#include "cam_os_wrapper.h"
#include "../common/inc/drv_venc_sys.h"
#include "../../hal/i6e/common/inc/mhve_def.h"
#include "vdi/vdi.h"
#include "vpuapi/vpuapi.h"
#include "vpuapi/vpuapifunc.h"
#include "../../hal/i6e/mhve_ios.h"
#include "../common/inc/drv_codec_module.h"
#include "../common/inc/drv_venc_module.h"
#include "inc/drv_venc_wrapper.h"
#include "misc/mhal_venc_debug.h"
#include "vpuapi/product.h"
#include "../../hal/i6e/common/inc/hal_math.h"
#include "../../../../include/venc/neon.h"
#include "../common/inc/drv_venc_clk.h"
#include "inc/drv_venc_proc.h"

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
MhalVencDev *g_sstar_v2_venc_dev;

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
#define FW_VPU_VERSION_DRV  0x3132313035303232ULL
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
static MS_BOOL _VencSpecForceDisable(MhalVencCtx *pCtx);
void allocInstCommonInfo(MhalVencCtx *pCtx, CodStd eCodecType);
void initVuiInfo(MhalVencCtx *pCtx);
static int copyVuiInfo(MhalVencCtx *pCtx);
void initSeiInfo(MhalVencCtx *pCtx, CodStd eCodecType);
static int copySeiInfo(MhalVencCtx *pCtx, MHAL_VENC_SEI_TYPE_e enPayLoadType);
void ResetgopParameter(EncOpenInfo *pEncOP);
static void _CheckBackGroundSkip(MhalVencCtx *pCtx, EncParam *encParam, int frameIdx);
static void hevc_fill_map(int subCtuStartX, int subCtuEndX, int subCtuStartY, int subCtuEndY, int mbWidth, int roiqp, int *pCtuAddr, int *pCtuAddrHor, EncCustomMap *pCustomMapBuf);
static int check_addr_reasonable(int addr, int size);
int _PutUserData(MhalVencCtx *pCtx, void *pUserData, int size, MHAL_VENC_Idx_e eCmd);
static inline void SetEncPicParam(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf, EncParam *encParam);
static int venc_dev_preset(MhalVencDev *venc_dev);
static int MHAL_VENC_LoadFirmware(void);
MhalVencDev *MHAL_VENC_Get_GDev(void);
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

EncResolution g_VencMaxSupportRes = {3840, 2176};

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
unsigned int NORMAL_P_DISABLE_RPLM = 0;

unsigned int CHANGE_RC_MODEL_FORCE_I = 1;

module_param(AVBR_SAD_THD, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_MOTION_RESPONSE_LEVEL, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_MD_DOWN_SPEED_RATIO, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_STILL_BITRATE_COMPENSATE, uint, S_IRUGO | S_IWUSR);
module_param(GRADIENT_MODEL_LEVEL, uint, S_IRUGO | S_IWUSR);
module_param(RC_SCENE_RECOVER_PATCH, uint, S_IRUGO | S_IWUSR);
module_param(NORMAL_P_DISABLE_RPLM, uint, S_IRUGO | S_IWUSR);
module_param(CHANGE_RC_MODEL_FORCE_I, uint, S_IRUGO | S_IWUSR);
module_param_string(fw_load_path, fw_path, sizeof(fw_path), S_IRUGO | S_IWUSR);

uint64 _VencTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop)
{
    return (u64)(stop->nSec - start->nSec) * 1000000000 + (((u64)(-(stop->nNanoSec < start->nNanoSec)) << 32) | (stop->nNanoSec - start->nNanoSec));
}

int _VenGenSeiNalu(char *UserData, int Len, int Idx, char *SeiData, MHAL_VENC_Idx_e eCmd)
{
    int i;
    int data_len;
    int ren_len;
    int offset;

    data_len = Len + 16;
    SeiData[0] = 0x00;
    SeiData[1] = 0x00;
    SeiData[2] = 0x00;
    SeiData[3] = 0x01;
    if (eCmd == E_MHAL_VENC_264_USER_DATA)
    {
        SeiData[4] = 0x06;
        SeiData[5] = 0x05;
        offset = 6;
    }
    else
    {
        SeiData[4] = 0x4E;
        SeiData[5] = 0x01;
        SeiData[6] = 0x05;
        offset = 7;
    }
    ren_len = data_len;
    while (ren_len > 254)
    {
        SeiData[offset++] = 0xFF;
        ren_len -= 255;
    }
    SeiData[offset++] = ren_len;
    for (i = 0; i < 16; i++)
    {
        if (Idx == 0)
        {
            SeiData[offset + i] = 0xAA;
        }
        else if (Idx == 1)
        {
            SeiData[offset + i] = 0x55;
        }
        else if (Idx == 2)
        {
            SeiData[offset + i] = 0x66;
        }
        else if (Idx == 3)
            SeiData[offset + i] = 0x77;
    }
    offset += 16;
    memcpy(SeiData + offset, UserData, Len);
    offset += Len;
    SeiData[offset++] = 0x80;
    return offset;
}

static MS_BOOL _VencSpecForceDisable(MhalVencCtx *pCtx)
{
    u16 u16Id0 = *(volatile u16 *)0xFD203148;
    u16 u16Id1 = *(volatile u16 *)0xFD20314C;
    int s32Num;
    int s32Den;

    if ((u16Id0 & 3) != 3)
    {
        if (!(u16Id0 & 2))
            return 0;
    }
    else if ((u16Id1 & 3) == 3 || !(u16Id1 & 3) || !(u16Id1 & 0x10))
        return 0;
    s32Num = pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
    s32Den = pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1;
    if (pCtx->pOpenInfo->picWidth * pCtx->pOpenInfo->picHeight * s32Num / s32Den > 0xF400000)
    {
        VEN_ERR("0x%x 0x%x  W:%d H:%d Fps(%d/%d) not support\n", u16Id0, u16Id1, pCtx->pOpenInfo->picWidth, pCtx->pOpenInfo->picHeight, s32Num, s32Den);
        return 1;
    }
    return 0;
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

    buf_name[0] = 0;
    buf_name[1] = 0;
    buf_name[2] = 0;
    buf_name[3] = 0;
    buf_name[4] = 0;
    buf_name[5] = 0;
    buf_name[6] = 0;
    buf_name[7] = 0;
    buf_name[8] = 0;
    buf_name[9] = 0;
    buf_name[10] = 0;
    buf_name[0xb] = 0;
    buf_name[0xc] = 0;
    buf_name[0xd] = 0;
    buf_name[0xe] = 0;
    buf_name[0xf] = 0;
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
                CamOsPrintf("[ven-e][%s] %s:%d allocate venc_inst_com buf error.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0xe7);
        }
        else
        {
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
    if (pCtx->pOpenInfo->bitstreamFormat == STD_AVC)
    {
        h264_vui_t *pvui = &pCtx->stAvcVuiInfo;

        memset(pvui, 0, sizeof(h264_vui_t));
        pvui->st_aspect_ratio_info.b_aspect_ratio_info_present_flag = 0;
        pvui->st_aspect_ratio_info.i_aspect_ratio_idc = 1;
        pvui->st_aspect_ratio_info.i_sar_w = 1;
        pvui->st_aspect_ratio_info.i_sar_h = 1;

        pvui->st_overscan_info.b_overscan_info_present_flag = 0;
        pvui->st_overscan_info.b_overscan_appropriate_flag = 0;

        pvui->st_video_signal.b_video_signal_pres = 0;
        pvui->st_video_signal.i_video_format = 5;
        pvui->st_video_signal.b_video_full_range = 1;
        pvui->st_video_signal.b_colour_desc_pres = 0;
        pvui->st_video_signal.i_colour_primaries = 1;
        pvui->st_video_signal.i_transf_character = 1;
        pvui->st_video_signal.i_matrix_coeffs = 1;

        pvui->st_timing_info.b_timing_info_pres = 1;
        pvui->st_timing_info.i_num_units_in_tick = 0;
        pvui->st_timing_info.i_time_scale = 0;
        pvui->st_timing_info.b_fixed_frame_rate = 0;

        pvui->st_nal_hrd.nal_hrd_parameters_present_flag = 0;
        pvui->st_vcl_hrd.nal_hrd_parameters_present_flag = 0;
        pvui->low_delay_hrd_flag = 0;
        pvui->pic_struct_present_flag = 0;

        pvui->st_nal_hrd.nal_cpb_cnt_minus1 = 0;
        pvui->st_nal_hrd.nal_bit_rate_scale = 0;
        pvui->st_nal_hrd.nal_cpb_size_scale = 2;
        pvui->st_nal_hrd.nal_bit_rate_value_minus1[0] = 23436;
        pvui->st_nal_hrd.nal_cpb_size_value_minus1[0] = 2928;
        pvui->st_nal_hrd.nal_vbr_cbr_flag[0] = 0;
        pvui->st_nal_hrd.nal_initial_cpb_removal_delay_length_minus1 = 23;
        pvui->st_nal_hrd.nal_cpb_removal_delay_length_minus1 = 23;
        pvui->st_nal_hrd.nal_dpb_output_delay_length_minus1 = 23;
        pvui->st_nal_hrd.nal_time_offset_length = 24;

        pvui->st_bit_restric.bitstream_restriction_flag = 0;
        pvui->st_bit_restric.motion_vectors_over_pic_boundaries_flag = 0;
        pvui->st_bit_restric.max_bytes_per_pic_denom = 0;
        pvui->st_bit_restric.max_bits_per_mb_denom = 0;
        pvui->st_bit_restric.log2_max_mv_length_horizontal = 7;
        pvui->st_bit_restric.log2_max_mv_length_vertical = 6;
        pvui->st_bit_restric.num_reorder_frames = 0;
        pvui->st_bit_restric.max_dec_frame_buffering = 1;
    }
    else if (pCtx->pOpenInfo->bitstreamFormat == STD_HEVC)
    {
        int i;
        h265_vui_t *pvui = &pCtx->stHevcVuiInfo;

        memset(pvui, 0, sizeof(h265_vui_t));

        pvui->st_video_signal.i_video_format = 5;
        pvui->st_video_signal.b_video_full_range = 1;

        pvui->st_video_signal.i_colour_primaries = 1;
        pvui->st_video_signal.i_transf_character = 1;
        pvui->st_video_signal.i_matrix_coeffs = 1;

        pvui->st_chroma_loc_info.chroma_loc_info_present_flag = 0;
        pvui->neutral_chroma_indication_flag = 0;
        pvui->st_timing_info.b_timing_info_pres = 1;

        pvui->st_timing_info.poc_proportional_to_timing_flag = 0;

        for (i = 0; i < 4; i++)
        {
            pvui->st_hrd.fixed_pic_rate_general_flag[i] = 1;
            pvui->st_hrd.fixed_pic_rate_within_cvs_flag[i] = 1;
            pvui->st_hrd.low_delay_hrd_flag[i] = 0;
            pvui->st_hrd.cpb_cnt_minus1[i] = 1;
        }

        pvui->st_hrd.du_cpb_removal_delay_increment_length_minus1 = 23;
        pvui->st_hrd.dpb_output_delay_du_length_minus1 = 23;
        pvui->st_hrd.initial_cpb_removal_delay_length_minus1 = 23;
        pvui->st_hrd.au_cpb_removal_delay_length_minus1 = 23;
        pvui->st_hrd.dpb_output_delay_length_minus1 = 23;
        pvui->st_hrd.bit_rate_scale = 64;
        pvui->st_hrd.cpb_size_scale = 64;
        pvui->st_hrd.st_sublayer_nal_hrd.bit_rate_value_minus1[0] = 15625;
        pvui->st_hrd.st_sublayer_nal_hrd.cpb_size_value_minus1[0] = 24300;
        pvui->st_hrd.st_sublayer_nal_hrd.bit_rate_du_value_minus1[0] = 15625;
        pvui->st_hrd.st_sublayer_nal_hrd.cbr_flag[0] = 0;
        pvui->st_hrd.st_sublayer_nal_hrd.bit_rate_value_minus1[1] = 31250;
        pvui->st_hrd.st_sublayer_nal_hrd.cpb_size_value_minus1[1] = 12150;
        pvui->st_hrd.st_sublayer_nal_hrd.bit_rate_du_value_minus1[1] = 31250;
        pvui->st_hrd.st_sublayer_nal_hrd.cbr_flag[1] = 1;

        pvui->st_bit_restric.bitstream_restriction_flag = 0;
        pvui->st_bit_restric.tiles_fixed_structure_flag = 1;
        pvui->st_bit_restric.motion_vectors_over_pic_boundaries_flag = 1;
        pvui->st_bit_restric.restricted_ref_pic_lists_flag = 1;
        pvui->st_bit_restric.log2_max_mv_length_horizontal = 7;
        pvui->st_bit_restric.log2_max_mv_length_vertical = 6;
    }
}

static int copyVuiInfo(MhalVencCtx *pCtx)
{
    EncOpenInfo *pstOpenPara = pCtx->pOpenInfo;

    if (pCtx->hostEncConfig.vbVuiBuf.phys_addr == 0)
    {
        pCtx->hostEncConfig.vbVuiBuf.size = 0;
        pCtx->hostEncConfig.vbVuiBuf.virt_addr = 0;
        VEN_ERR("%s:%d vui buf not allocated\n", __FUNCTION__, 398);
        return -1;
    }

    memcpy((void *)pCtx->hostEncConfig.vbVuiBuf.virt_addr, &pCtx->stAvcVuiInfo, pCtx->hostEncConfig.vbVuiBuf.size);

    g_VencMMACB.Flush((void *)pCtx->hostEncConfig.vbVuiBuf.virt_addr, pCtx->hostEncConfig.vbVuiBuf.size);
    pstOpenPara->vuiRbspDataSize = pCtx->hostEncConfig.vbVuiBuf.size;
    pstOpenPara->vuiRbspDataAddr = pCtx->hostEncConfig.vbVuiBuf.phys_addr;
    pstOpenPara->enable_option |= 0x20;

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
    SeiMessage *ph26xSei;

    ph26xSei = (SeiMessage *)pCtx->hostEncConfig.vbSeiMessageBuf.virt_addr;
    if (ph26xSei == NULL)
    {
        VEN_ERR("%s:%d sei buf not allocated\n", __FUNCTION__, 439);
        return -1;
    }
    if (pCtx->pOpenInfo->bitstreamFormat == STD_AVC)
    {
        if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
        {
            ph26xSei->stH264SeiMessage.buffering_priod = pCtx->stH264SeiMessage.buffering_priod;
            g_VencMMACB.Flush(&ph26xSei->stH264SeiMessage.buffering_priod, sizeof(h264_buffering_priod_t));
        }
        else if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
        {
            ph26xSei->stH264SeiMessage.pic_timing = pCtx->stH264SeiMessage.pic_timing;
            g_VencMMACB.Flush(&ph26xSei->stH264SeiMessage.pic_timing, sizeof(h264_pic_timing_t));
        }
    }
    else if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
    {
        ph26xSei->stH265SeiMessage.buffering_priod = pCtx->stH265SeiMessage.buffering_priod;
        g_VencMMACB.Flush(&ph26xSei->stH265SeiMessage.buffering_priod, sizeof(h265_buffering_priod_t));
    }
    else if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
    {
        ph26xSei->stH265SeiMessage.pic_timing = pCtx->stH265SeiMessage.pic_timing;
        g_VencMMACB.Flush(&ph26xSei->stH265SeiMessage.pic_timing, sizeof(h265_pic_timing_t));
    }
    return 0;
}

void ResetgopParameter(EncOpenInfo *pEncOP)
{
    (pEncOP->EncStdParam).waveParam.gopPresetIdx = 0;
    (pEncOP->EncStdParam).waveParam.prefixNalEn = 0;
    (pEncOP->EncStdParam).waveParam.gopParam.customGopSize = 1;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].picType = 1;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].pocOffset = 1;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].picQp = 0x20;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].refPocL0 = 0;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].refPocL1 = 0;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].temporalId = 0;
    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].numRefPicL0 = 1;
}

static void _CheckBackGroundSkip(MhalVencCtx *pCtx, EncParam *encParam, int frameIdx)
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

static void hevc_fill_map(int subCtuStartX, int subCtuEndX, int subCtuStartY, int subCtuEndY, int mbWidth, int roiqp, int *pCtuAddr, int *pCtuAddrHor, EncCustomMap *pCustomMapBuf)
{
    u8 bVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;

    bVar1 = (u8)roiqp;
    do
    {
        if (subCtuEndY <= subCtuStartY)
        {
            return;
        }
        for (uVar4 = subCtuStartX; (int)uVar4 < subCtuEndX; uVar4 = uVar4 + 1)
        {
            iVar2 = *pCtuAddr;
            uVar3 = uVar4 & 1 | (subCtuStartY & 1U) << 1;
            if (uVar3 == 2)
            {
                *(u8 *)((int)pCustomMapBuf + iVar2 * 4 + 2) = *(u8 *)((int)pCustomMapBuf + iVar2 * 4 + 2) & 0xc0 | bVar1 & 0x3f;
LAB_000622e0:
                *(u8 *)(pCustomMapBuf + *pCtuAddr) = *(u8 *)(pCustomMapBuf + *pCtuAddr) & 0x3f;
            }
            else
            {
                if (uVar3 == 3)
                {
                    *(u8 *)((int)pCustomMapBuf + iVar2 * 4 + 3) = *(u8 *)((int)pCustomMapBuf + iVar2 * 4 + 3) & 0xc0 | bVar1 & 0x3f;
                }
                else
                {
                    if (uVar3 != 1)
                    {
                        *(u8 *)(pCustomMapBuf + iVar2) = *(u8 *)(pCustomMapBuf + iVar2) & 0xc0 | bVar1 & 0x3f;
                        goto LAB_000622e0;
                    }
                    *(u8 *)((int)pCustomMapBuf + iVar2 * 4 + 1) = *(u8 *)((int)pCustomMapBuf + iVar2 * 4 + 1) & 0xc0 | bVar1 & 0x3f;
                }
                *(u8 *)(pCustomMapBuf + *pCtuAddr) = *(u8 *)(pCustomMapBuf + *pCtuAddr) & 0x3f;
                *pCtuAddr = *pCtuAddr + 1;
            }
        }
        iVar2 = *pCtuAddrHor;
        if (subCtuStartY << 0x1f < 0)
        {
            iVar2 = iVar2 + mbWidth;
            *pCtuAddrHor = iVar2;
        }
        subCtuStartY = subCtuStartY + 1;
        *pCtuAddr = iVar2;
    } while( true );
}

static int check_addr_reasonable(int addr, int size)
{
    if (addr >= size)
    {
        VEN_WRN("check addr(%d) out of range (%d)\n", addr, size);
        return 0;
    }

    return 1;
}

static void SetMapData(MhalVencCtx *pCtx, EncParam *encParam)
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
                            if (check_addr_reasonable(mbAddr, mbCnt))
                            {
                                customMapBuf[mbAddr].field.mb_qp = phostEncConfig->roiIndex[idx].roiqp;
                                customMapBuf[mbAddr].field.mb_force_mode = 0;
                            }

                            mbAddr++;
                        }

                        for (y = startY + 1; y < startY + height; y++)
                        {
                            mbAddrHor += mbWidth;
                            if (check_addr_reasonable(mbAddrHor, mbCnt))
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
                            if (check_addr_reasonable(ctuAddr, mbCnt))
                                hevc_fill_map(subCtuStartX, subCtuStartX + subCtuWidth, subCtuStartY, subCtuStartY + 2,
                                              mbWidth, phostEncConfig->roiIndex[idx].roiqp, &ctuAddr, &ctuAddrHor,
                                              customMapBuf);

                            ctuStartY = subCtuStartY / 2 + 1;
                            ctuAddrHor = (subCtuStartY >> 1) * mbWidth + (subCtuStartX >> 1);
                        }
                        else
                        {
                            if (check_addr_reasonable(ctuAddr, mbCnt))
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
                            if (check_addr_reasonable(ctuAddr, mbCnt))
                                memcpy(&customMapBuf[ctuAddr], &customMapBuf[ctuAddrHor], subCtuWidth * 2);
                        }

                        if (((subCtuStartY + subCtuHeight) & 1) && subCtuHeight != 1)
                        {
                            ctuAddr += mbWidth;
                            if (check_addr_reasonable(ctuAddr, mbCnt))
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
        if (phostEncConfig->vbHostMapBuf.virt_addr && phostEncConfig->vbHostMapBuf.size)
        {
            encParam->customMapOpt.customRoiMapEnable = 1;
        }
        else
        {
            VEN_WRN("enable qpmap without map buf!\n");
            encParam->customMapOpt.customRoiMapEnable = 0;
        }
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

int _PutUserData(MhalVencCtx *pCtx, void *pUserData, int size, MHAL_VENC_Idx_e eCmd)
{
    short sVar1;
    int (*p_Var2)();
    int iVar4;
    int iVar5;
    int iVar6;

    iVar4 = (int)(pCtx->hostEncConfig).i_usr_cnt;
    if (iVar4 < 1)
    {
        iVar6 = (int)(pCtx->hostEncConfig).i_usr_total_size;
        iVar5 = (int)(pCtx->hostEncConfig).i_usr_size;
        if (iVar6 - iVar5 < (int)((size - (size >> 0x1f) & 0xfffffffeU) + size / 2 + 0x20))
        {
            if (iVar6 != 0)
            {
                if (-1 < ven_log_filters[10].log_level)
                {
                    CamOsPrintf("[ven-e][%s] user data no buffer\n", ven_log_filters[10].tag_str);
                    return -1;
                }
                return -1;
            }
            (pCtx->hostEncConfig).p_usr_data = (u8 *)(pCtx->hostEncConfig).vbUserDataBuf.virt_addr;
            (pCtx->hostEncConfig).i_usr_total_size = (short)(pCtx->hostEncConfig).vbUserDataBuf.size;
        }
        iVar4 = _VenGenSeiNalu(pUserData,size,iVar4,(char *)((pCtx->hostEncConfig).p_usr_data + iVar5), eCmd);
        p_Var2 = g_VencMMACB.Flush;
        sVar1 = (pCtx->hostEncConfig).i_usr_size + (short)iVar4;
        (pCtx->hostEncConfig).i_usr_size = sVar1;
        (*p_Var2)((void *)(pCtx->hostEncConfig).vbUserDataBuf.virt_addr,(int)sVar1);
        iVar4 = 0;
        (pCtx->hostEncConfig).i_usr_cnt = (pCtx->hostEncConfig).i_usr_cnt + 1;
        return iVar4;
    }
    return -1;
}

static void SetEncPicParam(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf, EncParam *encParam)
{
    EncWaveParam *pWaveParam = &pCtx->pOpenInfo->EncStdParam.waveParam;
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    uint32 frameIdx = pCtx->frameIdx;

    encParam->picStreamBufferAddr = pstInOutBuf->phyOutputBuf;
    encParam->picStreamBufferSize = pstInOutBuf->u32OutputBufSize;

    encParam->srcIdx = 0;
    encParam->srcEndFlag = 0;
    encParam->sourceFrame->stride = (pstInOutBuf->u32InputYUVBuf1Stride < phostEncConfig->resolution_w)
                                        ? phostEncConfig->resolution_w
                                        : pstInOutBuf->u32InputYUVBuf1Stride;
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
        frameIdx %= pCtx->intraPeriod;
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
        VEN_DBG("%s:%d addr=0x%llx data=0x%x.\n", __FUNCTION__, 1276, encParam->prefix_sei_message.sei_data_addr,
                encParam->prefix_sei_message.sei_data_info.data);
    }
    else
    {
        memset(&encParam->prefix_sei_message, 0, sizeof(encParam->prefix_sei_message));
    }

    if (phostEncConfig->wp_param_flag & 0x1)
    {
        uint32 meanY, meanCb, meanCr, sigmaY, sigmaCb, sigmaCr;
        uint32 maxMean = (pCtx->pOpenInfo->bitstreamFormat == STD_AVC) ? 0xffff : (1 << pWaveParam->internalBitDepth) - 1;
        uint32 maxSigma = (pCtx->pOpenInfo->bitstreamFormat == STD_AVC) ? 0xffff : (1 << (pWaveParam->internalBitDepth + 6)) - 1;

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

static int venc_dev_preset(MhalVencDev *venc_dev)
{
    int (*p_Var1)();
    int32 (*p_Var2)(uchar *, uint32 *, uint32, uchar);
    MhalVencDev *pMVar3;
    char *pcVar4;
    codec3_info_t *pcVar5;
    u32 uVar6;
    MhalVencDev *pMVar7;
    MS_U32 arrayProtectId[2];

    p_Var1 = g_VencMMACB.GetMMaHeapName;
    (*(volatile u16 *)0xFD2C5288) = 0xfe;
    (*(volatile u16 *)0xFD2C5200) = 6;
    (*(volatile u16 *)0xFD2C5204) = 0x4040;
    if (g_hw_uart_enable != 0)
    {
        (*(volatile u16 *)0xFD203DD4) = (*(volatile u16 *)0xFD203DD4) | 0x100;
        (*(volatile u16 *)0xFD2079B4) = (*(volatile u16 *)0xFD2079B4) | 0x10;
    }
    *(volatile u16 *)0xFD2C5284 |= 0xfe;
    *(volatile u16 *)0xFD2C5284 &= ~0xfe;
    g_VencHwRingBlockOpt.vlc_block_en = 0;
    g_VencHwRingBlockOpt.vlc_ring_en = 0;
    g_VencHwRingBlockOpt.cinfo_block_en = 0;
    g_VencHwRingBlockOpt.cinfo_ring_en = 0;
    pMVar3 = venc_dev;
    if ((g_VencMMACB.GetMMaHeapName != NULL) && (g_VencMMACB.SetMiuProtectMMa != NULL))
    {
        arrayProtectId[0] = 0x70;
        arrayProtectId[1] = 2;
        pMVar7 = venc_dev;
        memset(venc_dev->u8MMAHeapName,0,0x40);
        pMVar3 = (MhalVencDev *)(*p_Var1)(venc_dev->u8MMAHeapName,0x40,0);
        p_Var2 = g_VencMMACB.SetMiuProtectMMa;
        if ((pMVar3 == NULL) && (venc_dev->u8MMAHeapName[0] != 0))
        {
            venc_dev->bMiuProtectHeapValid = true;
            pMVar3 = (MhalVencDev *)(*p_Var2)(venc_dev->u8MMAHeapName,arrayProtectId,2,1);
            if (pMVar3 == (MhalVencDev *)0xfffffffe)
            {
                if (ven_log_filters[10].log_level < 1)
                {
                    pcVar5 = codec3_get_device_info(0);
                    if (pcVar5 != NULL)
                    {
                        pcVar5->pu8MMAHeapName = venc_dev->u8MMAHeapName;
                        pcVar5->bMiuProtectHeapValid = venc_dev->bMiuProtectHeapValid;
                    }
                    else if (-1 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-e][%s] %s:%d pcodec3_device is null.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x5aa);
                    return 0;
                }
                uVar6 = 0x59b;
                pcVar4 = "[ven-w][%s] %s:%d SetMiuProtectMMa is already disabled, s32Ret=0x%x.\n";
            }
            else
            {
                if ((pMVar3 == NULL) || (ven_log_filters[10].log_level < 1))
                {
                    pcVar5 = codec3_get_device_info(0);
                    if (pcVar5 != NULL)
                    {
                        pcVar5->pu8MMAHeapName = venc_dev->u8MMAHeapName;
                        pcVar5->bMiuProtectHeapValid = venc_dev->bMiuProtectHeapValid;
                    }
                    else if (-1 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-e][%s] %s:%d pcodec3_device is null.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x5aa);
                    return 0;
                }
                uVar6 = 0x59e;
                pcVar4 = "[ven-w][%s] %s:%d SetMiuProtectMMa invalid s32Ret=0x%x.\n";
            }
            CamOsPrintf(pcVar4,ven_log_filters[10].tag_str,__FUNCTION__,uVar6,pMVar3);
            pMVar7 = pMVar3;
            pcVar5 = codec3_get_device_info(0);
            if (pcVar5 != NULL)
            {
                pcVar5->pu8MMAHeapName = venc_dev->u8MMAHeapName;
                pcVar5->bMiuProtectHeapValid = venc_dev->bMiuProtectHeapValid;
            }
            else if (-1 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-e][%s] %s:%d pcodec3_device is null.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x5aa);
            return 0;
        }
        CamOsPrintf("[ven-m][%s] %s:%d GetMMaHeapName s32Ret=0x%x, u8MMAHeapName=%s.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x592, pMVar3, venc_dev->u8MMAHeapName);
    }
    venc_dev->bMiuProtectHeapValid = false;
    pMVar7 = pMVar3;
    pcVar5 = codec3_get_device_info(0);
    if (pcVar5 != NULL)
    {
        pcVar5->pu8MMAHeapName = venc_dev->u8MMAHeapName;
        pcVar5->bMiuProtectHeapValid = venc_dev->bMiuProtectHeapValid;
    }
    else if (-1 < ven_log_filters[10].log_level)
        CamOsPrintf("[ven-e][%s] %s:%d pcodec3_device is null.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x5aa);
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

        filp->f_op->llseek(filp, 0x1008, SEEK_SET);
        nread = vfs_read(filp, fwVerBin, sizeof(fwVerBin), &filp->f_pos);
        if (nread != sizeof(fwVerBin))
        {
            VEN_ERR("read fw bin version failed.\n");
        }
        fwVpuVerBin = *(uint64 *)&fwVerBin[0];
        fwVpuShmBin = *(uint16 *)&fwVerBin[18];

        if (retCode != RETCODE_SUCCESS && retCode != RETCODE_CALLED_BEFORE)
        {
            VEN_ERR("Failed to vpu init with bitcode, ret: 0x%08x.\n", retCode);
            s32Ret = -1;
        }
    }

    set_fs(fs);
    filp_close(filp, NULL);

    if (fwVpuVerBin != fwVpuVerDrv)
    {
        uint64 u64VerTemp = fwVpuVerDrv & 0x0F0F0F0F0F0F0F0FULL;

        fwVpuVerDrv = 0;
        while (u64VerTemp)
        {
            fwVpuVerDrv = (fwVpuVerDrv << 4) | (u64VerTemp & 0xF);
            u64VerTemp >>= 8;
        }

        u64VerTemp = fwVpuVerBin & 0x0F0F0F0F0F0F0F0FULL;
        fwVpuVerBin = 0;
        while (u64VerTemp)
        {
            fwVpuVerBin = (fwVpuVerBin << 4) | (u64VerTemp & 0xF);
            u64VerTemp >>= 8;
        }

        VEN_ERR("fw ver:%llx mismatch driver:%llx, pls check fwVPU_if.h and chagall.bin/chagall.h in folder mhal/chip_commom/venc/hal/xxx/\n", fwVpuVerBin, fwVpuVerDrv);
        return -1;
    }

    if (fwVpuShmBin != fwVpuShmDrv)
    {
        uint16 u16VerTemp = fwVpuShmDrv & 0x0F0F;

        fwVpuShmDrv = 0;
        while (u16VerTemp)
        {
            fwVpuShmDrv = (fwVpuShmDrv << 4) | (u16VerTemp & 0xF);
            u16VerTemp >>= 8;
        }

        u16VerTemp = fwVpuShmBin & 0x0F0F;
        fwVpuShmBin = 0;
        while (u16VerTemp)
        {
            fwVpuShmBin = (fwVpuShmBin << 4) | (u16VerTemp & 0xF);
            u16VerTemp >>= 8;
        }

        VEN_WRN("shm ver:0x%x mismatch driver:0x%x\n", fwVpuShmBin, fwVpuShmDrv);
    }

    return s32Ret;
}

static MHAL_VENC_REF_TYPE_e MHAL_VENC_CalcRefType(MhalVencCtx *pCtx, int picType, uint8 bEncDone)
{
    int intra_period_idx = pCtx->frameIdx % pCtx->intraPeriod;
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
            eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
        else if (pCtx->eRefLayerMode == GOP_TWO_LAYER)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
        else if (intra_period_idx % 4 == 0)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
        else
            eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;

        if (intra_period_idx % 2 != 1 && intra_period_idx == pCtx->pOpenInfo->EncStdParam.waveParam.gopParam.customGopSize)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFTOIDR;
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

MhalVencDev *MHAL_VENC_Get_GDev(void)
{
    MhalVencDev *p0;

    p0 = g_sstar_v2_venc_dev;
    if (g_sstar_v2_venc_dev == NULL)
    {
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
        p0 = CamOsMemAlloc(0xc0);
        if (p0 == NULL)
        {
            if (-1 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-e][%s] mem allocate fail [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x780);
        }
        else
        {
            memset(p0,0,0xc0);
            g_sstar_v2_venc_dev = p0;
        }
        return p0;
    }
    return p0;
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
    MhalVencDev *pMVar1;
    int iVar2;
    MS_U32 MVar3;

    pMVar1 = g_sstar_v2_venc_dev;
    if (g_sstar_v2_venc_dev != NULL)
    {
        if (g_sstar_v2_venc_dev->b_vpuInit != 0)
        {
            g_sstar_v2_venc_dev->i_users = g_sstar_v2_venc_dev->i_users + 1;
            *phDev = pMVar1;
            return 0;
        }
    }
    else
    {
        pMVar1 = MHAL_VENC_Get_GDev();
        if (pMVar1 == NULL)
        {
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] [%s %d] allocate mem fail.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x79e);
                return 0xc;
            }
            return 0xc;
        }
    }
    MVar3 = pMVar1->i_users + 1;
    pMVar1->i_users = MVar3;
    iVar2 = ven_log_filters[10].log_level;
    if (3 < ven_log_filters[10].log_level)
    {
        CamOsPrintf("[ven-d][%s] [%s %d] g_venc_dev->i_users=%d\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x7a4, MVar3);
        u32DevId = MVar3;
    }
    if (g_VencMMACB.Alloc == NULL || g_VencMMACB.Free == NULL || g_VencMMACB.Map == NULL || g_VencMMACB.Unmap == NULL || g_VencMMACB.Flush == NULL)
    {
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] venc MMA callback function is NULL!\n", ven_log_filters[10].tag_str);
            return 6;
        }
        return 6;
    }
    venc_dev_init(pMVar1,0);
    venc_dev_preset(pMVar1);
    VencProcInit(pMVar1);
    (pMVar1->dev_stat).u32ResetNum[0] = 0;
    (pMVar1->dev_stat).u32ResetNum[1] = 0;
    iVar2 = MHAL_VENC_LoadFirmware();
    if (-1 >= iVar2)
    {
        if (-1 < ven_log_filters[10].log_level && (CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str), -1 < ven_log_filters[10].log_level) && (CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>venc load firmware fail<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str), -1 < ven_log_filters[10].log_level))
        {
            CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str);
            return 8;
        }
        return 8;
    }
    pMVar1->pshm_dev_info = (shm_dev_t *)g_devshm_vdb.virt_addr;
    *phDev = pMVar1;
    pMVar1->b_vpuInit = 1;
    u8VencDevReset = 0;
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    char *pcVar1;
    RetType RVar2;
    MS_S32 MVar3;
    MHAL_VENC_DEV_HANDLE pVVar5;
    MHAL_VENC_DEV_HANDLE pVVar6;

    if (3 < ven_log_filters[10].log_level)
        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x7c4);
    if (hDev != (MHAL_VENC_DEV_HANDLE)0x0 && g_sstar_v2_venc_dev != NULL)
    {
        pVVar5 = (MHAL_VENC_DEV_HANDLE)(*(int *)hDev + -1);
        *(MHAL_VENC_DEV_HANDLE *)hDev = pVVar5;
        if (3 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-d][%s] [%s %d] mdev->i_users=%d mdev->b_vpuInit=%d\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x7c8, pVVar5, *(u32 *)((int)hDev + 0x48));
            pVVar6 = pVVar5;
        }
        if (*(int *)hDev == 0)
        {
            MVar3 = 0;
            if (*(int *)((int)hDev + 0x48) != 0)
            {
                (*(volatile u16 *)0xFD2C5284) = (*(volatile u16 *)0xFD2C5284) | 0xfe;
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
                    CamOsPrintf("[ven-i][%s] [%s %d] VPU_IsInit=0x%x\n", pcVar1, __FUNCTION__, 0x7d6, VPU_IsInit(0));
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
        CamOsPrintf("[ven-e][%s] [%s %d]dev:%p %p\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x7e3, hDev, g_sstar_v2_venc_dev);
        return 6;
    }
    return 6;
}

MS_S32 MHAL_VENC_Wrapper_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    u16 u16Reg;
    RetType RVar2;
    char *pcVar3;
    char *pcVar5;

    switch (eType)
    {
        case 0x80030013:
        case 0x80030017:
            if (ven_log_filters[10].log_level < 0)
                return 0;
            CamOsPrintf("[ven-e][%s] In %s E_MHAL_VENC_CLK is not support!\n", ven_log_filters[10].tag_str, __FUNCTION__);
            return 0;
        case 0x80030014:
            if (pstParam != NULL)
            {
                if (((g_VencMMACB.Alloc != NULL) && (g_VencMMACB.Free != NULL)) && ((g_VencMMACB.Map != NULL && (((g_VencMMACB.Unmap != NULL && (g_VencMMACB.Flush != NULL)) && (0 < ven_log_filters[10].log_level))))))
                    CamOsPrintf("[ven-w][%s] venc MMA callback function duplicate registration Force OverWrite!!\n", ven_log_filters[10].tag_str);
                if (((*(void **)((int)pstParam + 8) != NULL) && (*(void **)((int)pstParam + 0xc) != NULL)) && ((*(void **)pstParam != NULL && ((*(void **)((int)pstParam + 4) != NULL && (*(void **)((int)pstParam + 0x10) != NULL))))))
                {
                    g_VencMMACB.Alloc = *(void **)pstParam ;
                    g_VencMMACB.Free = *(void **)((int)pstParam + 4);
                    g_VencMMACB.Map = *(void **)((int)pstParam + 8);
                    g_VencMMACB.Unmap = *(void **)((int)pstParam + 0xc);
                    g_VencMMACB.Flush = *(void **)((int)pstParam + 0x10);
                    g_VencMMACB.GetMMaHeapName = *(void **)((int)pstParam + 0x14) ;
                    g_VencMMACB.SetMiuProtectMMa = *(void **)((int)pstParam + 0x18);
                    return 0;
                }
                if (-1 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-e][%s] venc MMA callback function is NULL!\n", ven_log_filters[10].tag_str);
            }
            return 6;
        case 0x80030016:
            if (pstParam == NULL)
                return 6;
            if ((g_sstar_v2_venc_dev != NULL) && (g_sstar_v2_venc_dev->b_vpuInit != 0))
            {
                if (ven_log_filters[10].log_level < 1)
                    return 0;
                CamOsPrintf("[ven-w][%s] venc dev created, not support set E_MHAL_VENC_MAX_ENCODE_RESOLUTION, pls set before createdev\n", ven_log_filters[10].tag_str);
                return 0;
            }
            if (*(int *)((int)pstParam + 0xc) * *(int *)((int)pstParam + 8) - 0xe1001U < 0x717000)
            {
                g_VencMaxSupportRes.Width = *(int *)((int)pstParam + 8);
                g_VencMaxSupportRes.Height = *(int *)((int)pstParam + 0xc);
                return 0;
            }
            if (0 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-w][%s] illegal width and height. will use default value (%d %d)\n", ven_log_filters[10].tag_str, 0xf00, 0x880);
            g_VencMaxSupportRes.Width = 0xf00;
            g_VencMaxSupportRes.Height = 0x880;
            return 0;
        case 0x80030019:
            if (pstParam == NULL)
                return 6;
            pcVar5 = (char *)strlen(pstParam);
            if (pcVar5 < (char *)0x80)
            {
                strncpy(g_venc_fw_path,pstParam,0x7f);
                return 0;
            }
            if (ven_log_filters[10].log_level < 0)
                return 0;
            RVar2 = 0x7f;
            pcVar3 = "[ven-e][%s] wf_path  size(%d) overflow max_length:%d\n";
            break;
        case 0x8003001c:
            if (0 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-w][%s] dev recover flag %d\n", ven_log_filters[10].tag_str, g_u8ErrFlag);
            if (hDev != (MHAL_VENC_DEV_HANDLE)0x0)
                *(int *)((int)hDev + ((u32)g_u8ErrFlag) * 4 + 0x70) = *(int *)((int)hDev + ((u32)g_u8ErrFlag) * 4 + 0x70) + 1;
            if ((g_u8ErrFlag) == 0)
            {
                venc_clock_on(*(struct venc_device **)((int)hDev + 0x4c),1);
                u16Reg = *(volatile u16 *)0xFD2C528C;
                *(volatile u16 *)0xFD2C528C = u16Reg | 0x1;
                *(volatile u16 *)0xFD2C528C = u16Reg & ~0x1;
                venc_dev_preset(hDev);
                if (-1 < MHAL_VENC_LoadFirmware())
                {
                    u8VencDevReset = 0;
                    g_u8ErrFlag = 0;
                    return 0;
                }
                if (((-1 < ven_log_filters[10].log_level) && (CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n" ,ven_log_filters[10].tag_str), -1 < ven_log_filters[10].log_level)) && (CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>venc reload firmware fail<<<<<<<<<<<<<<<<<\n" ,ven_log_filters[10].tag_str), -1 < ven_log_filters[10].log_level))
                    CamOsPrintf("[ven-e][%s] >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n", ven_log_filters[10].tag_str);
                if (ven_log_filters[10].log_level < 1)
                {
                    u8VencDevReset = 0;
                    g_u8ErrFlag = 0;
                    return 0;
                }
                pcVar5 = "[ven-w][%s] venc recover fail\n";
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
                pcVar5 = "[ven-w][%s] vcpu recover fail\n";
            }
            CamOsPrintf(pcVar5,ven_log_filters[10].tag_str);
            u8VencDevReset = 0;
            g_u8ErrFlag = 0;
            return 0;
        case 0x8003001f:
            if ((*(int *)pstParam != 8) || (*(int *)((int)pstParam + 4) != 1))
            {
                if (ven_log_filters[10].log_level >= 0)
                {
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str, *(int *)pstParam, 8, *(u32 *)((int)pstParam + 4), 1);
                    return 3;
                }
                return 3;
            }
            u8VencDevReset = 1;
            u16Reg = *(volatile u16 *)0xFD2C528C;
            *(volatile u16 *)0xFD2C528C = u16Reg | 0x1;
            *(volatile u16 *)0xFD2C528C = u16Reg & ~0x1;
            (*(volatile u16 *)0xFD2C5288) = 0xff;
            (*(volatile u16 *)0xFD2C5284) = (*(volatile u16 *)0xFD2C5284) | 0xfe;
            venc_clock_on(*(struct venc_device **)((int)hDev + 0x4c),0);
            RVar2 = VPU_DeInit(0);
            if (RVar2 == RETCODE_SUCCESS)
                return 0;
            if (ven_log_filters[10].log_level < 0)
                return 0;
            pcVar5 = "MHAL_VENC_DevReset";
            pcVar3 = "[ven-e][%s] Failed to vpu deinit at %s, ret: 0x%08x.\n";
            break;
        default:
            if (-1 >= ven_log_filters[10].log_level)
                return 3;
            CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[10].tag_str, __FUNCTION__, eType);
            return 3;
    }
    CamOsPrintf(pcVar3,ven_log_filters[10].tag_str,pcVar5,RVar2,hDev,eType);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar6;

    if (3 < ven_log_filters[10].log_level)
        CamOsPrintf("[ven-d][%s] [%s %d] >>>\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x89d);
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
                    *(u32 *)((int)pstParam + 8) = 8;
                    *(u32 *)((int)pstParam + 0xc) = 2;
                    *(u32 *)((int)pstParam + 0x18) = 8;
                    *(u32 *)((int)pstParam + 0x1c) = 2;
                    *(u32 *)((int)pstParam + 0x10) = 0x10;
                    *(u32 *)((int)pstParam + 0x14) = 0x10;
                    *(u32 *)((int)pstParam + 0x20) = 0x20;
                    *(u32 *)((int)pstParam + 0x24) = 0x20;
                    *(u32 *)((int)pstParam + 0x28) = 0x20;
                    *(u32 *)((int)pstParam + 0x2c) = 0x20;
                    *(u32 *)((int)pstParam + 0x34) = 0x20;
                    *(u32 *)((int)pstParam + 0x38) = 2;
                    *(u32 *)((int)pstParam + 0x3c) = 2;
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
            *(u16 *)((int)pstParam + 0x14) = 0x101;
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
            *(u32 *)((int)pstParam + 0x10) = 0xf00;
            uVar6 = 0x7f8000;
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

MS_S32 MHAL_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst, MHAL_VENC_ModeType_e eCodecType)
{
    MhalVencCtx *pCtx;
    EncOpenInfo *pEncOP;
    FrameBuffer_t *__s;
    RetType RVar2;
    int iVar3;
    int iVar4;
    MS_S32 MVar5;
    CodStd CVar6;
    VpuAttr productInfo;

    if (3 < ven_log_filters[10].log_level)
        CamOsPrintf("[ven-d][%s] [%s %d] >>>\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x922);
    if (hDev == (MHAL_VENC_DEV_HANDLE)0x0)
        return 6;
    if (*(int *)((int)hDev + 0x48) == 0)
    {
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] Please call CREATE_DEVICE first!!! (b_vpuInit=%d).\n", ven_log_filters[10].tag_str, __FUNCTION__);
            return 7;
        }
        return 7;
    }
    if ((u8ForceOneChannel != 0) && (0 < *(int *)((int)hDev + 4)))
    {
        if (-1 >= ven_log_filters[10].log_level)
            return 8;
        CamOsPrintf("[ven-e][%s] Channel Num %d Over\n", ven_log_filters[10].tag_str, __FUNCTION__);
        return 8;
    }
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    pCtx = (MhalVencCtx *)CamOsMemCalloc(1,0xbc8);
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    pEncOP = (EncOpenInfo *)CamOsMemCalloc(1,0x470);
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    __s = (FrameBuffer_t *)CamOsMemCalloc(1,0x54);
    if (((pEncOP == NULL) || (pCtx == NULL)) || (__s == NULL))
    {
        if (-1 < ven_log_filters[10].log_level)
            CamOsPrintf("[ven-e][%s] memory alloc fail \n", ven_log_filters[10].tag_str);
        MVar5 = 0xd;
        if (__s == NULL)
            goto LAB_00063624;
    }
    else
    {
        memset(pCtx,0,0xbc8);
        memset(pEncOP,0,0x470);
        memset(__s,0,0x54);
        RVar2 = Vpu_GetCodecInstance(pCtx);
        if (RVar2 != RETCODE_SUCCESS)
        {
            if (-1 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-e][%s] [%s %d] <<< Vpu_GetCodecInstanceIdx fail\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x93f);
            MVar5 = 0;
        }
        else
        {
            CVar6 = (eCodecType == E_MHAL_VENC_MOD_TYPE_264E) ? STD_AVC : STD_HEVC;
            (pCtx->pHandle->CodecInfo->encInfo).openInfo = pEncOP;
            pCtx->pWaveParam = (EncWaveParam *)&pEncOP->EncStdParam;
            pCtx->pOpenInfo = pEncOP;
            pCtx->state = ENCODER_STATE_NULL;
            (pCtx->encParam).sourceFrame = __s;
            pEncOP->coreIdx = 0;
            iVar3 = VPU_GetProductId(0);
            pEncOP->picWidth = 0x160;
            pEncOP->picHeight = 0x120;
            pEncOP->MESearchRange = 3;
            iVar4 = 1;
            pEncOP->enable_option = 0;
            pEncOP->frameSkipDisable = 1;
            pEncOP->gopSize = 0x1e;
            pEncOP->rcIntraQp = -1;
            pEncOP->userQpMax = -1;
            pEncOP->userGamma = 0x6000;
            pEncOP->rcIntervalMode = 1;
            pEncOP->intraCostWeight = 400;
            pEncOP->bitrateChangePosition = 0x50;
            pEncOP->bitstreamFormat = CVar6;
            pEncOP->bitRate = 0;
            pEncOP->rcInitDelay = 0;
            pEncOP->meBlkMode = 0;
            (pEncOP->sliceMode).sliceMode = 0;
            (pEncOP->sliceMode).sliceSizeMode = 0;
            (pEncOP->sliceMode).sliceSize = 0;
            pEncOP->intraRefreshNum = 0;
            pEncOP->mbInterval = 0;
            pEncOP->MEUseZeroPmv = 0;
            (pEncOP->EncStdParam).waveParam.scalingListEnable = 0;
            (pEncOP->EncStdParam).waveParam.customLambdaEnable = 0;
            pEncOP->lineBufIntEnFlag = 1;
            pEncOP->subFrameSyncEnable = 0;
            pEncOP->subFrameSyncMode = 0;
            pEncOP->inPlaceBufferMode = INPLACE_MODE_OFF;
            pEncOP->s8IQpDelta = 0;
            pEncOP->u32IFrmSizeThr = 0;
            pEncOP->u32PFrmSizeThr = 0;
            pEncOP->u32MaxIFrmSize = 0;
            pEncOP->u32MaxPFrmSize = 0;
            pEncOP->u32MinStillPercent = 0x19;
            pEncOP->u32MotionSensitivity = 100;
            pEncOP->u32MaxIPProp = 0;
            pEncOP->u8MotionResponseLevel = 5;
            pEncOP->u8MdDownSpeedRatio = 0;
            pEncOP->u8StillBitrateCompensate = 0;
            pEncOP->u8GradientLevel = 0;
            if (CVar6 == STD_HEVC)
            {
            LAB_000637b8:
                (pEncOP->EncStdParam).mp4Param.mp4DataPartitionEnable = iVar4;
                (pEncOP->EncStdParam).waveParam.intraQP = 0x20;
                (pEncOP->EncStdParam).waveParam.intraPeriod = 0x1e;
                (pEncOP->EncStdParam).mp4Param.mp4Verid = 8;
                pEncOP->srcBitDepth = 8;
                (pEncOP->EncStdParam).waveParam.pframeQP = 0x20;
                (pEncOP->EncStdParam).waveParam.confWinTop = 0;
                (pEncOP->EncStdParam).waveParam.cuSizeMode = 7;
                (pEncOP->EncStdParam).waveParam.tmvpEnable = 1;
                (pEncOP->EncStdParam).waveParam.decodingRefreshType = 2;
                (pEncOP->EncStdParam).waveParam.wppEnable = 0;
                (pEncOP->EncStdParam).waveParam.maxNumMerge = 2;
                (pEncOP->EncStdParam).mp4Param.mp4IntraDcVlcThr = 0;
                (pEncOP->EncStdParam).mp4Param.mp4HecEnable = 0;
                (pEncOP->EncStdParam).waveParam.losslessEnable = 0;
                (pEncOP->EncStdParam).waveParam.constIntraPredFlag = 0;
                (pEncOP->EncStdParam).waveParam.useLongTerm = 0;
                (pEncOP->EncStdParam).waveParam.confWinBot = 0;
                (pEncOP->EncStdParam).waveParam.confWinLeft = 0;
                (pEncOP->EncStdParam).waveParam.confWinRight = 0;
                (pEncOP->EncStdParam).waveParam.independSliceMode = 0;
                (pEncOP->EncStdParam).waveParam.independSliceModeArg = 0;
                (pEncOP->EncStdParam).waveParam.dependSliceMode = 0;
                (pEncOP->EncStdParam).waveParam.dependSliceModeArg = 0;
                (pEncOP->EncStdParam).waveParam.intraRefreshMode = 0;
                (pEncOP->EncStdParam).waveParam.intraRefreshArg = 0;
                (pEncOP->EncStdParam).waveParam.useRecommendEncParam = 0;
                (pEncOP->EncStdParam).waveParam.disableDeblk = 0;
                (pEncOP->EncStdParam).waveParam.lfCrossSliceBoundaryEnable = 1;
                (pEncOP->EncStdParam).waveParam.betaOffsetDiv2 = 0;
                (pEncOP->EncStdParam).waveParam.tcOffsetDiv2 = 0;
                (pEncOP->EncStdParam).waveParam.skipIntraTrans = 1;
                (pEncOP->EncStdParam).waveParam.saoEnable = 1;
                pEncOP->rcMode = RC_MODE_INVALID;
                pEncOP->vbvBufferSize = 1000;
                (pEncOP->EncStdParam).waveParam.hvsQPEnable = 1;
                (pEncOP->EncStdParam).waveParam.hvsQpScale = 2;
                (pEncOP->EncStdParam).waveParam.minQpI = 0xc;
                (pEncOP->EncStdParam).waveParam.maxQpI = 0x30;
                (pEncOP->EncStdParam).waveParam.minQpP = 0xc;
                (pEncOP->EncStdParam).waveParam.maxQpP = 0x30;
                (pEncOP->EncStdParam).waveParam.minQpB = 0xc;
                (pEncOP->EncStdParam).waveParam.maxQpB = 0x30;
                (pEncOP->EncStdParam).waveParam.maxDeltaQp = 10;
                (pEncOP->EncStdParam).waveParam.intraNxNEnable = 1;
                pEncOP->rcEnable = 0;
                pEncOP->frameRateInfo = 0;
                pEncOP->u32RealtimeFps = 0;
                (pEncOP->EncStdParam).waveParam.roiEnable = 1;
                (pEncOP->EncStdParam).waveParam.bitAllocMode = 0;
                (pEncOP->EncStdParam).waveParam.fixedBitRatio[0] = 1;
                (pEncOP->EncStdParam).waveParam.fixedBitRatio[1] = 1;
                (pEncOP->EncStdParam).waveParam.fixedBitRatio[2] = 1;
                (pEncOP->EncStdParam).waveParam.fixedBitRatio[3] = 1;
                (pEncOP->EncStdParam).waveParam.fixedBitRatio[4] = 1;
                (pEncOP->EncStdParam).waveParam.fixedBitRatio[5] = 1;
                (pEncOP->EncStdParam).waveParam.fixedBitRatio[6] = 1;
                (pEncOP->EncStdParam).waveParam.fixedBitRatio[7] = 1;
                (pEncOP->EncStdParam).waveParam.cuLevelRCEnable = 1;
                ResetgopParameter(pEncOP);
                (pEncOP->EncStdParam).waveParam.nrIntraWeightY = 7;
                (pEncOP->EncStdParam).waveParam.nrIntraWeightCb = 7;
                (pEncOP->EncStdParam).waveParam.nrIntraWeightCr = 7;
                (pEncOP->EncStdParam).waveParam.nrInterWeightY = 4;
                (pEncOP->EncStdParam).waveParam.nrInterWeightCb = 4;
                (pEncOP->EncStdParam).waveParam.nrInterWeightCr = 4;
                (pEncOP->EncStdParam).waveParam.timeScale = 0;
                (pEncOP->EncStdParam).waveParam.numTicksPocDiffOne = 0;
                (pEncOP->EncStdParam).waveParam.numUnitsInTick = 0;
                (pEncOP->EncStdParam).waveParam.chromaCbQpOffset = 0;
                (pEncOP->EncStdParam).waveParam.chromaCrQpOffset = 0;
                (pEncOP->EncStdParam).waveParam.initialRcQp = 0x3f;
                (pEncOP->EncStdParam).waveParam.nrYEnable = 0;
                (pEncOP->EncStdParam).waveParam.nrCbEnable = 0;
                (pEncOP->EncStdParam).waveParam.nrCrEnable = 0;
                (pEncOP->EncStdParam).waveParam.nrNoiseEstEnable = 1;
                (pEncOP->EncStdParam).waveParam.nrNoiseSigmaY = 0;
                (pEncOP->EncStdParam).waveParam.nrNoiseSigmaCb = 0;
                (pEncOP->EncStdParam).waveParam.nrNoiseSigmaCr = 0;
                (pEncOP->EncStdParam).waveParam.monochromeEnable = 0;
                (pEncOP->EncStdParam).waveParam.strongIntraSmoothEnable = 1;
                (pEncOP->EncStdParam).waveParam.weightPredEnable = 0;
                (pEncOP->EncStdParam).waveParam.bgDetectEnable = 0;
                (pEncOP->EncStdParam).waveParam.bgThrDiff = 8;
                (pEncOP->EncStdParam).waveParam.bgThrMeanDiff = 1;
                (pEncOP->EncStdParam).waveParam.bgLambdaQp = 0x20;
                (pEncOP->EncStdParam).waveParam.bgDeltaQp = 3;
                (pEncOP->EncStdParam).waveParam.customLambdaEnable = 0;
                (pEncOP->EncStdParam).waveParam.customMDEnable = 0;
                (pEncOP->EncStdParam).waveParam.pu04DeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu08DeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu16DeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu32DeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu04IntraPlanarDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu04IntraDcDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu04IntraAngleDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu08IntraPlanarDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu08IntraDcDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu08IntraAngleDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu16IntraPlanarDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu16IntraDcDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu16IntraAngleDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu32IntraPlanarDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu32IntraDcDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.pu32IntraAngleDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu08IntraDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu08InterDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu08MergeDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu16IntraDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu16InterDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu16MergeDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu32IntraDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu32InterDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.cu32MergeDeltaRate = 0;
                (pEncOP->EncStdParam).waveParam.coefClearDisable = 0;
                (pEncOP->EncStdParam).waveParam.rdoSkip = 1;
                (pEncOP->EncStdParam).waveParam.lambdaScalingEnable = 1;
                (pEncOP->EncStdParam).waveParam.transform8x8Enable = 1;
                (pEncOP->EncStdParam).waveParam.avcSliceMode = 0;
                (pEncOP->EncStdParam).waveParam.avcSliceArg = 0;
                (pEncOP->EncStdParam).waveParam.intraMbRefreshMode = 0;
                (pEncOP->EncStdParam).waveParam.intraMbRefreshArg = 1;
                (pEncOP->EncStdParam).waveParam.mbLevelRcEnable = 1;
                (pEncOP->EncStdParam).waveParam.entropyCodingMode = 1;
            }
            else
            {
                if ((CVar6 == STD_AVC) && (iVar3 == 6))
                {
                    iVar4 = 2;
                    goto LAB_000637b8;
                }
                if (-1 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-e][%s] Invalid codec standard mode: bitFormat(%d) \n", ven_log_filters[10].tag_str, CVar6);
            }
            pCtx->intraPeriod = (pEncOP->EncStdParam).waveParam.intraPeriod;
            pCtx->recRefRingEnable = 0;
            (pCtx->encParam).lowlantencyen = 0;
            (pCtx->encParam).vcpuHostLowLatencyEn = 0;
            if ((((g_VencHwRingBlockOpt.vlc_block_en != 0 || g_VencHwRingBlockOpt.vlc_ring_en != 0) || g_VencHwRingBlockOpt.cinfo_block_en != 0) || g_VencHwRingBlockOpt.cinfo_ring_en != 0) && (-1 < ven_log_filters[10].log_level))
                CamOsPrintf("[ven-e][%s] close lowlatency mode, so need to close ring and block feature. vlc block:%d, vlc ring:%d, cinfo block:%d, cinfo ring:%d\n", ven_log_filters[10].tag_str, g_VencHwRingBlockOpt.vlc_block_en, g_VencHwRingBlockOpt.vlc_ring_en, g_VencHwRingBlockOpt.cinfo_block_en, g_VencHwRingBlockOpt.cinfo_ring_en);
            RVar2 = VPU_GetProductInfo(pEncOP->coreIdx,&productInfo);
            if (RVar2 == RETCODE_SUCCESS)
            {
                pCtx->cyclePerTick = 0x8000;
                pCtx->frameIdx = 0;
                (pCtx->fbCount).reconFbNum = 0;
                (pCtx->fbCount).srcFbNum = 0;
                if (productInfo.supportNewTimer == 1)
                    pCtx->cyclePerTick = 0x100;
                pCtx->pOpenInfo->bitstreamBuffer = 0;
                pCtx->pOpenInfo->bitstreamBufferSize = 0;
                *phInst = pCtx;
                pCtx->pDevHandle = hDev;
                g_sstar_v2_venc_dev->inst_cnt = g_sstar_v2_venc_dev->inst_cnt + 1;
                pCtx->pDevHandle->p_mctx[pCtx->u8CtxId] = pCtx;
                pCtx->state = ENCODER_STATE_READY;
                initSeiInfo(pCtx,pCtx->pOpenInfo->bitstreamFormat);
                pCtx->pOpenInfo->encodeVuiRbsp = 1;
                initVuiInfo(pCtx);
                return 0;
            }
            if (2 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-i][%s] <%s:%d> Failed to PrintVpuProductInfo(), result=%d.\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x966, RVar2);
            MVar5 = 3;
        }
    }
    CamOsMemRelease(__s);
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
LAB_00063624:
    if (pEncOP != NULL)
    {
        CamOsMemRelease(pEncOP);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
    }
    if (pCtx != NULL)
    {
        CamOsMemRelease(pCtx);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
    }
    if (-1 < ven_log_filters[10].log_level)
    {
        CamOsPrintf("[ven-e][%s] [%s %d] <<< CreateInstance fail\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x984);
        return MVar5;
    }
    return MVar5;
}

MS_S32 MHAL_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE hInst)
{
    if (3 < ven_log_filters[10].log_level)
    {
        CamOsPrintf("[ven-d][%s] [%s %d] >>>\n",ven_log_filters[10].tag_str, __FUNCTION__,0x98c);
    }
    MHAL_VENC_Wrapper_SetParam(hInst,0x80030005,NULL);
    *(u32 *)(*(int *)((int)hInst + 4) + (*(u8 *)((int)hInst + 0x4fd) + 2) * 4) = 0;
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

MS_S32 MHAL_VENC_Wrapper_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    EncOutputInfo stOutputInfo;
    bool bVar1;
    char *pcVar2;
    u8 bVar3;
    MS_BOOL MVar4;
    int iVar5;
    RetType RVar6;
    u32 uVar7;
    int iVar8;
    u8 *puVar9;
    u32 uVar10;
    u8 *puVar11;
    u32 *puVar13;
    u32 uVar14;
    int iVar15;
    int iVar16;
    int iVar17;
    u32 *puVar18;
    int iVar19;
    u32 uVar20;
    u32 uVar21;
    u32 *puVar22;
    u32 *puVar23;
    int iVar24;
    int iVar25;
    int iVar26;
    FrameBuffer_t *bufArray;
    EncOpenInfo *pEncOP;
    u16 *puVar27;
    vpuBuffer_t *pvVar28;
    int *piVar29;
    int iVar30;
    MS_S32 MVar31;
    EncHandle handle;
    u32 uVar32;
    int iVar33;
    u32 uVar34;
    uint32 uVar35;
    uint32 uVar36;
    MHAL_VENC_INST_HANDLE pVVar37;
    int iVar38;
    u32 uVar39;
    FrameBuffer_t *pFVar40;
    u32 uVar41;
    u8 *pbVar42;
    u64 uVar43;
    uint64 a;
    int iVar44;
    uint32 uStack_1e0;
    u32 uStack_1dc;
    s8 cStack_1d8;
    MHAL_VENC_INST_HANDLE pVStack_1d4;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;
    char szBufName[64];
    u8 *puVar12;

    if ((hInst == (MHAL_VENC_INST_HANDLE)0x0) || (pEncOP = *(EncOpenInfo **)((int)hInst + 8), pEncOP == NULL))
    {
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] In %s parameter mctx is null! pCtx=%p, err = %x\n", ven_log_filters[10].tag_str,__FUNCTION__,hInst,6);
            return 6;
        }
        return 6;
    }
    uVar10 = *(u32 *)((int)hInst + 400);
    if (uVar10 == 0)
    {
        if (ven_log_filters[10].log_level < 1)
            return 3;
        CamOsPrintf("[ven-w][%s] %s:%d SetParam/StreamOn/Off state:%d invalid\n", ven_log_filters[10].tag_str,__FUNCTION__,0x9b3,0);
        return 3;
    }
    if (0x8001000e < eType)
    {
        switch (eType)
        {
            case 0x80030004:
                iVar15 = pEncOP->picWidth;
                iVar8 = pEncOP->picHeight;
                if (pEncOP->inPlaceBufferMode == INPLACE_MODE_OFF)
                {
                    iVar19 = 0;
                }
                else
                    iVar19 = 0xa0;
                puVar18 = *(u32 **)(*(int *)hInst + 0x20);
                memset(puVar18,0,0x1a20);
                *puVar18 = *(u32 *)((int)hInst + 8);
                bVar3 = _VencSpecForceDisable(hInst);
                *(u32 *)&szBufName = (bVar3);
                if (*(u32 *)&szBufName != 0)
                    return 8;
                iVar33 = *(int *)hInst;
                iVar38 = *(int *)((int)hInst + 4);
                iVar30 = *(int *)(iVar33 + 0x20);
                memset(szBufName + 4,0,0x3c);
                *(u32 *)((int)hInst + 0xbb4) = 0;
                *(u32 *)((int)hInst + 0xbb0) = 0x31000;
                uVar10 = (u32)*(u8 *)((int)hInst + 0x4fd);
                CamOsSnprintf(szBufName,0x40,"%s_%s_%d","venc_work","venc_task",uVar10);
                if (*(s8 *)(iVar38 + 0xbc) == 0)
                {
                LAB_00063d20:
                    if (2 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-i][%s] %s:%d bMiuProtectHeapValid=%d MHAL_VENC_AllocMiuProtectHeap return no mem.\n" ,ven_log_filters[10].tag_str,"MHAL_VENC_AllocWorkBuf",0x681, *(u8 *)(iVar38 + 0xbc));
                    *(u32 *)((int)hInst + 0xbb4) = 0xffffffff;
                    *(u32 *)((int)hInst + 3000) = 0;
                    *(u32 *)((int)hInst + 0xbbc) = 0;
                    *(u8 *)((int)hInst + 0xbc0) = 0;
                    if (((EncOpenInfo *)iVar33)->picHeight == 6)
                        *(u32 *)(iVar30 + 0x15a0) = 0x21000;
                    CamOsSnprintf(szBufName,0x40,"%s_%d","venc_work",*(u8 *)((int)hInst + 0x4fd)) ;
                    iVar44 = 1;
                    iVar33 = codec3_allocate_dma_memory (hInst,*(unsigned long *)(iVar33 + 8),(vpuBuffer_t *)(iVar30 + 0x15a0),szBufName, 1);
                    if (iVar33 < 0)
                    {
                        if (-1 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-e][%s] alloc %s memory failed\n",ven_log_filters[10].tag_str, "venc_work");
                        *(u32 *)(iVar30 + 0x15a8) = 0;
                        *(u32 *)(iVar30 + 0x15a4) = 0;
                        ((vpuBuffer_t *)(iVar30 + 0x15a0))->size = 0;
                        *(u32 *)(iVar30 + 0x15ac) = 0;
                        return 0xc;
                    }
                    *(int *)((int)hInst + 0xbac) = *(int *)(iVar30 + 0x15ac) + 0x20000;
                }
                else
                {
                    iVar44 = 1;
                    iVar5 = _codec3_allocate_MMA_alloc (NULL,(vpudrv_buffer_t *)((int)hInst + 0xbb0), (u8 *)(iVar38 + 0x7c),szBufName,true);
                    if (iVar5 != 0)
                        goto LAB_00063d20;
                    *(u32 *)(iVar30 + 0x15a8) = *(u32 *)((int)hInst + 3000);
                    *(u32 *)(iVar30 + 0x15a4) = *(u32 *)((int)hInst + 0xbb4);
                    *(u32 *)(iVar30 + 0x15a0) = 0x21000;
                    uVar32 = *(u32 *)((int)hInst + 0xbbc);
                    *(u32 *)(iVar30 + 0x15ac) = uVar32;
                    if (2 < ven_log_filters[10].log_level)
                    {
                        iVar44 = *(int *)((int)hInst + 0xbb4);
                        CamOsPrintf("[ven-i][%s] %s:%d stMiuProtectBuf addr=%x, VA=0x%x,size=0x%x.\n", ven_log_filters[10].tag_str,"MHAL_VENC_AllocWorkBuf",0x67c,iVar44,uVar32, *(u32 *)((int)hInst + 0xbb0));
                        uVar10 = uVar32;
                    }
                    *(int *)((int)hInst + 0xbac) = *(int *)(iVar30 + 0x15ac) + 0x20000;
                    *(u8 *)((int)hInst + 0xbc0) = 1;
                }
                if (1 < *(u32 *)((int)hInst + 400))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] %s:%d _CtxStreamOn state:%d invalid\n",ven_log_filters[10].tag_str, __FUNCTION__,0x9d2,*(u32 *)((int)hInst + 400));
                    return 3;
                }
                if (*(int *)((int)hInst + 0xbac) == 0)
                {
                    if (-1 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-e][%s] %s fail",ven_log_filters[10].tag_str,"SetShmParam");
                }
                else
                {
                    if (*(int *)(*(int *)((int)hInst + 8) + 8) == 0xc)
                    {
                        puVar13 = &g_mheMinqpScaling;
                    }
                    else
                        puVar13 = &g_mfeMinqpScaling;
                    *(short *)(*(int *)((int)hInst + 0xbac) + 0x2c) = (short)*puVar13;
                    *(short *)(*(int *)((int)hInst + 0xbac) + 0x2e) = (short)RC_SCENE_RECOVER_PATCH;
                    if (*(int *)((int)hInst + 0x96c) == 0 && pEncOP->EncStdParam.waveParam.useLongTerm == 0)
                        *(u8 *)(*(int *)((int)hInst + 0xbac) + 0x31) = (u8)NORMAL_P_DISABLE_RPLM;
                    else
                        *(u8 *)(*(int *)((int)hInst + 0xbac) + 0x31) = 0;
                    *(s8 *)(*(int *)((int)hInst + 0xbac) + 0x30) = (s8)CHANGE_RC_MODEL_FORCE_I;
                    if (*(void **)((int)hInst + 0x4f0) == NULL)
                    {
                        CamOsMemFlush(*(void **)((int)hInst + 0xbac),0x34);
                    }
                    else
                        ((int (*)())*(void **)((int)hInst + 0x4f0))(*(void **)((int)hInst + 0xbac),0x34);
                }
                RVar6 = VPU_EncOpen(hInst);
                if (RVar6 != RETCODE_SUCCESS)
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] VPU_EncOpen failed Error code is 0x%x \n", ven_log_filters[10].tag_str,RVar6);
                    return 3;
                }
                VPU_EncGiveCommand(*(EncHandle *)hInst,SET_SEC_AXI,(void *)((int)hInst + 0x134));
                VPU_EncGiveCommand(*(EncHandle *)hInst,SET_CYCLE_PER_TICK,(void *)((int)hInst + 0x1d8));
                handle = *(EncHandle *)hInst;
                *(u32 *)((int)hInst + 400) = 2;
                *(u32 *)((int)hInst + 0x194) = 0;
                *(u32 *)((int)hInst + 0x1c4) = 0;
                if (*(int *)((int)hInst + 0x18c) == 0)
                {
                    do
                    {
                        RVar6 = VPU_EncIssueSeqInit(handle);
                    } while (RVar6 == RETCODE_QUEUEING_FAILURE);
                    if (RVar6 != RETCODE_SUCCESS)
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] %s:%d Failed to VPU_EncIssueSeqInit() ret(%d)\n", ven_log_filters[10].tag_str,"SetSequenceInfo",0x365,RVar6);
                        goto LAB_00063ea0;
                    }
                }
                iVar30 = 0x1e;
                *(u32 *)((int)hInst + 0x18c) = 1;
                CamOsGetMonotonicTime(&timer_start);
                do
                {
                    CamOsUsSleep(3000);
                    RVar6 = VPU_EncCompleteSeqInit(handle,(EncInitInfo *)((int)hInst + 0x19c));
                    if (RVar6 == RETCODE_SUCCESS)
                    {
                        CamOsGetMonotonicTime(&timer);
                        pcVar2 = ven_log_filters[10].tag_str;
                        if (3 < ven_log_filters[10].log_level)
                        {
                            a = _VencTimespecDiffNs(&timer_start,&timer);
                            uVar43 = ((u64)(a) / (u64)(1000));
                            CamOsPrintf("[ven-d][%s] Time:%lld cnt:%d\n",pcVar2,uVar43, iVar30);
                            iVar44 = iVar30;
                        }
                        iVar30 = ven_log_filters[10].log_level;
                        *(u32 *)((int)hInst + 0x180) = *(u32 *)((int)hInst + 0x19c);
                        if (2 < iVar30)
                        {
                            uVar10 = (u32)((EncOpenInfo *)*(int *)((int)hInst + 8))->picHeight;
                            iVar44 = ((EncOpenInfo *)*(int *)((int)hInst + 8))->picWidth;
                            CamOsPrintf("[ven-i][%s] [ENCODER] Required  reconFbCount=%d, srcFbCount=%d, %dx%d\n", ven_log_filters[10].tag_str,*(u32 *)((int)hInst + 0x19c), *(u32 *)((int)hInst + 0x184),iVar44,uVar10);
                        }
                        uVar32 = *(u32 *)((int)hInst + 0x19c);
                        *(u32 *)((int)hInst + 0x18c) = 0;
                        *(u32 *)((int)hInst + 400) = 3;
                        if (5 < (int)uVar32)
                        {
                            if (ven_log_filters[10].log_level < 0)
                                return 3;
                            CamOsPrintf("[ven-e][%s] _CtxStreamOn minFrameBufferCount(%d) is over %d.\n", ven_log_filters[10].tag_str,uVar32,5);
                            return 3;
                        }
                        iVar30 = *(int *)hInst;
                        iVar5 = *(int *)((int)hInst + 8);
                        piVar29 = *(int **)(iVar30 + 0x20);
                        iVar33 = *piVar29;
                        uVar34 = ((EncOpenInfo *)iVar5)->picWidth + 0x1fU & 0xffffffe0;
                        iVar38 = ((EncOpenInfo *)iVar5)->picHeight;
                        if (((EncOpenInfo *)iVar33)->inPlaceBufferMode == 0)
                        {
                            iVar16 = 0;
                        }
                        else
                            iVar16 = 0xa0;
                        iVar24 = ((EncOpenInfo *)iVar33)->picWidth;
                        iVar25 = ((EncOpenInfo *)iVar33)->picHeight;
                        szBufName[0] = 0;
                        szBufName[1] = 0;
                        szBufName[2] = 0;
                        szBufName[3] = 0;
                        iVar26 = *(int *)((int)hInst + 0x180);
                        memset(szBufName + 4,0,0x1c);
                        iVar17 = ((EncOpenInfo *)iVar5)->inPlaceBufferMode;
                        if (iVar17 != 0)
                        {
                            if ((iVar17 + 1U < uVar32) && (0 < ven_log_filters[10].log_level))
                                CamOsPrintf("[ven-w][%s] inplace mode %d is more than 1 smaller than minFrameBufferCount %d\n" ,ven_log_filters[10].tag_str,iVar17,uVar32);
                            uVar32 = *(int *)((int)hInst + 0x19c) - 1;
                        }
                        bufArray = (FrameBuffer_t *)((int)hInst + 0x2f0);
                        memset(bufArray,0,0x1a4);
                        uVar39 = 0;
                        iVar44 = uVar34 * 4;
                        pVVar37 = hInst;
                        pFVar40 = bufArray;
                        goto LAB_000673d8;
                    }
                    iVar30 = iVar30 + -1;
                } while (iVar30 != 0);
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] %s:%d FAILED TO ENC_PIC_HDR: ret(%d), SEQERR(%08x)\n", ven_log_filters[10].tag_str,"SetSequenceInfo",0x38b,RVar6, *(u32 *)((int)hInst + 0x1a8));
            LAB_00063ea0:
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] SetSequenceInfo failed\n",ven_log_filters[10].tag_str);
                return 3;
            case 0x80030005:
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d] >>>\n",ven_log_filters[10].tag_str, __FUNCTION__,0xa1b);
                if (*(int *)((int)hInst + 400) == 1)
                    return 0;
                *(u32 *)((int)hInst + 400) = 2;
                *(u32 *)((int)hInst + 0x194) = 0;
                while (RVar6 = VPU_EncClose(hInst,*(EncHandle *)hInst), RVar6 == RETCODE_VPU_STILL_RUNNING)
                {
                    CamOsMsSleep(100);
                    if (2 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-i][%s] VPU_EncClose() : CLEAR REMAIN INTERRUPT\n", ven_log_filters[10].tag_str);
                    VPU_EncGetOutputInfo(*(EncHandle *)hInst,&stOutputInfo);
                }
                pvVar28 = (vpuBuffer_t *)((int)hInst + 0x494);
                for (iVar15 = 0; iVar15 < *(int *)((int)hInst + 0x19c); iVar15 = iVar15 + 1)
                {
                    if (pvVar28->phys_addr != 0)
                        codec3_free_dma_memory(hInst,(unsigned long)((EncOpenInfo *)*(int *)((int)hInst + 8))->coreIdx,pvVar28);
                    pvVar28 = pvVar28 + 1;
                }
                if (((*(int *)((int)hInst + 0x150) != 0) && (*(int *)((int)hInst + 0x158) != 0)) && (_codec3_allocate_MMA_free(hInst,(vpudrv_buffer_t *)((int)hInst + 0x14c)), 3 < ven_log_filters[10].log_level))
                    CamOsPrintf("[ven-d][%s] [%s %d] free vbVuiBuf\n",ven_log_filters[10].tag_str, __FUNCTION__,0xa41);
                iVar15 = *(int *)((int)hInst + 8);
                uVar10 = CamOsChipRevision();
                if (uVar10 == 1)
                    imi_commom_addr_used = imi_commom_addr_used & ~(1 << (*(u32 *)(*(int *)hInst + 4) & 0xff));
                *(u32 *)((int)hInst + 0x20) = 0;
                *(u8 *)((int)hInst + 0xe6) = 0;
                *(u32 *)((int)hInst + 0xe8) = 0;
                *(u32 *)((int)hInst + 0xec) = 0;
                memset((void *)((int)hInst + 0x26),0,0xc0);
                *(u32 *)((int)hInst + 0x268) = 0;
                *(u32 *)((int)hInst + 0x27c) = 0;
                ((EncOpenInfo *)iVar15)->encodeVuiRbsp = 1;
                memset((void *)((int)hInst + 0x15c),0,0x10);
                memset((void *)((int)hInst + 0x16c),0,0x10);
                memset((vpudrv_buffer_t *)((int)hInst + 0x14c),0,0x10);
                *(u32 *)((int)hInst + 0x118) = 0;
                *(u32 *)((int)hInst + 0x11c) = 0;
                ((EncOpenInfo *)iVar15)->enable_option = (u32)((EncOpenInfo *)iVar15)->enable_option & 0xffffffdf;
                *(u32 *)((int)hInst + 0x188) = 0;
                *(u32 *)((int)hInst + 400) = 1;
                return 0;
            default:
                goto LAB_00063a9c;
            case 0x80030007:
                if ((*(int *)pstParam != 0xc) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0xc, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                iVar15 = (pEncOP->EncStdParam).waveParam.intraPeriod;
                if (iVar15 == 0)
                {
                    if (*(s8 *)((int)pstParam + 8) == 1)
                    {
                        if (3 < uVar10)
                            pEncOP->enable_option = pEncOP->enable_option | 2;
                        (pEncOP->EncStdParam).waveParam.intraPeriod = *(int *)((int)hInst + 0x4e4);
                        *(u32 *)((int)hInst + 0x188) = 0;
                    }
                }
                else if (*(s8 *)((int)pstParam + 8) == 0)
                {
                    *(int *)((int)hInst + 0x4e4) = iVar15;
                    if (3 < uVar10)
                        pEncOP->enable_option = pEncOP->enable_option | 2;
                    (pEncOP->EncStdParam).waveParam.intraPeriod = 0;
                }
                if ((pEncOP->EncStdParam).waveParam.useLongTerm == 0)
                    return 0;
                if (*(int *)((int)hInst + 0xf8) != 0)
                    return 0;
                *(int *)((int)hInst + 0xf0) = (pEncOP->EncStdParam).waveParam.intraPeriod;
                return 0;
            case 0x8003000b:
                if (ven_log_filters[10].log_level < 1)
                    return 0;
                CamOsPrintf("[ven-w][%s] In %s command 0x%x is not ready!\n",ven_log_filters[10].tag_str, __FUNCTION__,0x8003000b);
                return 0;
            case 0x8003000c:
                if ((*(int *)pstParam != 0x14) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x14, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                *(u8 *)((int)hInst + 0x4fc) = *(u8 *)((int)pstParam + 8);
                if ((pEncOP->inPlaceBufferMode == INPLACE_MODE_OFF) && ((pEncOP->subFrameSyncEnable == 0 && (*(s8 *)((int)hInst + 0x2d1) == 0))))
                {
                    if ((*(uint32 *)((int)pstParam + 0xc) == pEncOP->u32IFrmSizeThr) && (pEncOP->u32PFrmSizeThr == *(uint32 *)((int)pstParam + 0x10)))
                        return 0;
                    pEncOP->u32IFrmSizeThr = *(uint32 *)((int)pstParam + 0xc);
                    pEncOP->u32PFrmSizeThr = *(uint32 *)((int)pstParam + 0x10);
                    if (*(u32 *)((int)hInst + 400) < 4)
                        return 0;
                    pEncOP->enable_option = pEncOP->enable_option | 0x10;
                    return 0;
                }
                if ((pEncOP->u32IFrmSizeThr == 0) && (pEncOP->u32PFrmSizeThr == 0))
                    return 0;
                if (0 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-w][%s] Open inplace mode(%d) or sub frame sync(%d) or multi slice(%d), don\'t support re-encode, close re-encode!!!\n" ,ven_log_filters[10].tag_str,pEncOP->inPlaceBufferMode, pEncOP->subFrameSyncEnable,*(u8 *)((int)hInst + 0x2d1));
                pEncOP->u32IFrmSizeThr = 0;
                pEncOP->u32PFrmSizeThr = 0;
                if (*(u32 *)((int)hInst + 400) < 4)
                    return 0;
                pEncOP->enable_option = pEncOP->enable_option | 0x10;
                return 0;
            case 0x8003000d:
                if ((*(int *)pstParam == 0xc) && (*(int *)((int)pstParam + 4) == 1))
                {
                    if (*(int *)((int)pstParam + 8) == 0)
                        return 0;
                    *(int *)((int)hInst + 0x4f0) = *(int *)((int)pstParam + 8);
                    return 0;
                }
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0xc, *(u32 *)((int)pstParam + 4),1);
                return 3;
            case 0x8003000f:
            case 0x80030015:
                return 0;
            case 0x80030010:
                if ((*(int *)pstParam != 0x14) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x14, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                uVar10 = *(u32 *)((int)pstParam + 0xc);
                if (pEncOP->bitstreamFormat != STD_AVC)
                    uVar10 = uVar10 + 1 >> 1;
                if (uVar10 == 0)
                {
                    iVar15 = 0;
                }
                else
                {
                    iVar15 = 0;
                    if (*(s8 *)((int)pstParam + 8) != 0)
                        iVar15 = 1;
                }
                if (uVar10 * *(int *)((int)hInst + 0x4e4) < *(u32 *)((int)hInst + 0x4f8))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 0;
                    CamOsPrintf("[ven-e][%s] intraforce line:%d * gop:%d must >= Mb Height:%d\n", ven_log_filters[10].tag_str,uVar10,*(int *)((int)hInst + 0x4e4), *(u32 *)((int)hInst + 0x4f8));
                    return 0;
                }
                if (((pEncOP->EncStdParam).waveParam.intraRefreshMode == iVar15) && ((pEncOP->EncStdParam).waveParam.intraRefreshArg == uVar10))
                    return 0;
                (pEncOP->EncStdParam).waveParam.intraRefreshMode = iVar15;
                (pEncOP->EncStdParam).waveParam.intraRefreshArg = uVar10;
                (pEncOP->EncStdParam).waveParam.intraMbRefreshMode = iVar15;
                (pEncOP->EncStdParam).waveParam.intraMbRefreshArg = uVar10;
                if (*(u32 *)((int)hInst + 400) < 4)
                    goto LAB_000666c2;
                uVar10 = pEncOP->enable_option | 0x40;
                break;
            case 0x80030011:
                if (ven_log_filters[10].log_level < 1)
                    return 0;
                CamOsPrintf("[ven-w][%s] In %s command 0x%x is not ready!\n",ven_log_filters[10].tag_str, __FUNCTION__,0x80030011);
                return 0;
            case 0x80030018:
                if ((*(int *)pstParam != 0x20) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x20, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                if (*(int *)((int)hInst + 0x194) != 1)
                {
                    if ((*(int *)((int)hInst + 0x10) == *(int *)((int)pstParam + 8)) && (*(int *)((int)hInst + 0xc) == *(int *)((int)pstParam + 0x14)))
                    {
                        if (*(int *)((int)hInst + 0x1c) == 0)
                            return 0;
                    }
                    else
                    {
                        *(int *)((int)hInst + 0x10) = *(int *)((int)pstParam + 8);
                        *(u32 *)((int)hInst + 0x18) = *(u32 *)((int)pstParam + 0x10);
                        *(u32 *)((int)hInst + 0xc) = *(u32 *)((int)pstParam + 0x14);
                        *(u32 *)((int)hInst + 0x1c) = 1;
                    }
                    *(u32 *)((int)hInst + 0x268) = 0;
                    *(u32 *)((int)hInst + 0x27c) = 0;
                    return 0;
                }
                if (ven_log_filters[10].log_level < 1)
                    return 3;
                CamOsPrintf("[ven-w][%s] plz set customer map buf without encoding\n", ven_log_filters[10].tag_str);
                return 3;
            case 0x8003001b:
                if ((*(int *)pstParam != 0x28) || (*(int *)((int)pstParam + 4) != 2))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x28, *(u32 *)((int)pstParam + 4),2);
                    return 3;
                }
                if (pstParam == (MHAL_VENC_Param_t *)0xfffffff8)
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 0;
                    CamOsPrintf("[ven-e][%s] MD info NULL",ven_log_filters[10].tag_str);
                    return 0;
                }
                puVar27 = (u16 *)((int)pstParam + 6);
                iVar15 = iClip3(1,0x10,AVBR_SAD_THD);
                uVar10 = 0;
                for (iVar8 = 0; iVar8 < iVar15; iVar8 = iVar8 + 1)
                {
                    puVar27 = puVar27 + 1;
                    uVar10 = *puVar27 + uVar10 & 0xffff;
                }
                if (0x100 < uVar10)
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] MD info invalid {%d %d...}\n",ven_log_filters[10].tag_str, *(u16 *)((int)pstParam + 8),*(u16 *)((int)pstParam + 10));
                    return 3;
                }
                *(s8 *)((int)hInst + 0x17c) = 'd' - (s8)(uVar10 * 100 >> 8);
                *(u8 *)((int)hInst + 0x17d) = 0xf;
                return 0;
            case E_MHAL_VENC_REALTIME_FPS:
                if ((*(int *)pstParam != 0xc) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0xc, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                uVar35 = *(u32 *)((int)pstParam + 8);
                if (pEncOP->u32RealtimeFps == uVar35)
                {
                    if (uVar35 != 0)
                        return 0;
                }
                else if (2 < uVar35)
                    goto LAB_00067286;
                if ((pEncOP->subFrameSyncEnable != 0) && (0 < ven_log_filters[10].log_level))
                    CamOsPrintf("[ven-w][%s] TimeoutFps invalid u32SrcFrmRate=%d, change to 1\n", ven_log_filters[10].tag_str,uVar35);
            LAB_00067286:
                if (3 < *(u32 *)((int)hInst + 400))
                    pEncOP->enable_option = pEncOP->enable_option | 0x80;
                if (uVar35 == 0)
                    uVar35 = 1;
                pEncOP->u32RealtimeFps = uVar35;
                return 0;
        }
        goto LAB_000666be;
    }
    if (eType < 0x80010000)
    {
        switch (eType)
        {
            case 0x80000000:
                goto code_r0x000645b2;
            case 0x80000001:
                goto code_r0x000647e8;
            case 0x80000002:
                goto code_r0x00064914;
            case 0x80000003:
                goto code_r0x00066e08;
            case 0x80000004:
                goto code_r0x000667a0;
            case 0x80000005:
                if ((*(int *)pstParam != 0x10) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x10, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                iVar15 = *(int *)((int)pstParam + 8);
                if (iVar15 != *(int *)((int)pstParam + 0xc))
                {
                    if (ven_log_filters[10].log_level < 1)
                        return 0;
                    CamOsPrintf("[ven-w][%s] not support u32EntropyEncModeI(%d) != u32EntropyEncModeP(%d).\n", ven_log_filters[10].tag_str, iVar15, *(int *)((int)pstParam + 0xc));
                    return 0;
                }
                if ((pEncOP->EncStdParam).mp4Param.mp4DataPartitionEnable == 0)
                {
                    if (iVar15 == 0)
                    {
                        (pEncOP->EncStdParam).waveParam.entropyCodingMode = 0;
                        *(u32 *)((int)hInst + 0x188) = 0;
                        return 0;
                    }
                    if (ven_log_filters[10].log_level < 1)
                        return 0;
                    CamOsPrintf("[ven-w][%s] Baseline profile don\'t support cabac!\n", ven_log_filters[10].tag_str);
                    return 0;
                }
                if (iVar15 == (pEncOP->EncStdParam).waveParam.entropyCodingMode)
                    return 0;
                (pEncOP->EncStdParam).waveParam.entropyCodingMode = iVar15;
                goto LAB_0006682e;
            case 0x80000006:
                if ((*(int *)pstParam != 0x14) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x14, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                if (0x18 < *(int *)((int)pstParam + 0x10) + 0xcU)
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 0;
                    CamOsPrintf("[ven-e][%s] s32ChromaQpIndexOffset:%d Range [-12, 12]\n", ven_log_filters[10].tag_str, *(int *)((int)pstParam + 0x10));
                    return 0;
                }
                (pEncOP->EncStdParam).waveParam.chromaCbQpOffset = *(int *)((int)pstParam + 0x10);
                iVar15 = *(int *)((int)pstParam + 0x10);
                goto LAB_00066d9c;
            case 0x80000007:
                if ((*(int *)pstParam != 0x18) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x18, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                if (((u32)*(u8 *)((int)pstParam + 10) != (pEncOP->EncStdParam).waveParam.constIntraPredFlag) && ((pEncOP->EncStdParam).waveParam.constIntraPredFlag = (u32)*(u8 *)((int)pstParam + 10), 3 < *(u32 *)((int)hInst + 400)))
                    pEncOP->enable_option = pEncOP->enable_option | 1;
                if ((*(int *)((int)pstParam + 0xc) == (pEncOP->EncStdParam).waveParam.cu16IntraDeltaRate) && (*(int *)((int)pstParam + 0x10) == (pEncOP->EncStdParam).waveParam.pu04DeltaRate))
                    return 0;
                (pEncOP->EncStdParam).waveParam.cu16IntraDeltaRate = *(int *)((int)pstParam + 0xc);
                (pEncOP->EncStdParam).waveParam.pu04DeltaRate = *(int *)((int)pstParam + 0x10);
                if (*(u32 *)((int)hInst + 400) < 4)
                    return 0;
                pEncOP->enable_option = pEncOP->enable_option | 0x200000;
                return 0;
            case 0x80000008:
                if (ven_log_filters[10].log_level < 1)
                    return 0;
                CamOsPrintf("[ven-w][%s] [%s %d]. venc3.0 do not support this para now. eType=0x%x\n", ven_log_filters[10].tag_str,__FUNCTION__,0x114f,0x80000008);
                return 0;
            case 0x80000009:
                goto code_r0x00066c1c;
            case 0x8000000a:
                if ((*(int *)pstParam != 0xc) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0xc, *(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                if (*(int *)((int)pstParam + 8) == 0x42)
                {
                    iVar15 = 0;
                }
                else if (*(int *)((int)pstParam + 8) == 0x4d)
                {
                    iVar15 = 1;
                }
                else
                    iVar15 = 2;
                if ((pEncOP->EncStdParam).mp4Param.mp4DataPartitionEnable == iVar15)
                    return 0;
                iVar8 = (pEncOP->EncStdParam).waveParam.entropyCodingMode;
                (pEncOP->EncStdParam).mp4Param.mp4DataPartitionEnable = iVar15;
                if (iVar15 == 0)
                {
                    if ((iVar8 != 0) || ((pEncOP->EncStdParam).waveParam.transform8x8Enable != 0))
                    {
                        iVar15 = 0;
                    LAB_00066746:
                        (pEncOP->EncStdParam).waveParam.entropyCodingMode = iVar15;
                    LAB_00066766:
                        (pEncOP->EncStdParam).waveParam.transform8x8Enable = iVar15;
                        if (*(u32 *)((int)hInst + 400) < 4)
                            goto LAB_000666c2;
                        pEncOP->enable_option = pEncOP->enable_option | 1;
                    }
                }
                else if (iVar15 == 1)
                {
                    if ((iVar8 != 1) || ((pEncOP->EncStdParam).waveParam.transform8x8Enable != 0))
                    {
                        (pEncOP->EncStdParam).waveParam.entropyCodingMode = 1;
                        iVar15 = 0;
                        goto LAB_00066766;
                    }
                }
                else if ((iVar8 != 1) || ((pEncOP->EncStdParam).waveParam.transform8x8Enable != 1))
                {
                    iVar15 = 1;
                    goto LAB_00066746;
                }
                if (*(u32 *)((int)hInst + 400) < 4)
                    goto LAB_000666c2;
                uVar10 = pEncOP->enable_option | 8;
                goto LAB_000666be;
            case 0x8000000b:
                goto code_r0x00064a74;
            case 0x8000000c:
                goto code_r0x00064ea2;
            case 0x8000000d:
                goto code_r0x000657aa;
            case 0x8000000e:
                goto code_r0x0006616e;
            case 0x8000000f:
                goto code_r0x00066420;
            default:
                goto LAB_00063a9c;
        }
    }
    switch (eType)
    {
        case 0x80010000:
            goto code_r0x000645b2;
        case 0x80010001:
        code_r0x000647e8:
            if ((*(int *)pstParam != 0x1c) || (*(int *)((int)pstParam + 4) != 1))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x1c, *(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            uVar10 = *(u32 *)((int)pstParam + 0x14);
            uVar32 = *(u32 *)((int)hInst + 0x110);
            if (uVar32 < uVar10)
            {
            LAB_0006482e:
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] [%s %d] CropW(%d) CropH(%d) out of range(%d %d)\n", ven_log_filters[10].tag_str,__FUNCTION__,0xab4,uVar10, *(u32 *)((int)pstParam + 0x18),uVar32,*(u32 *)((int)hInst + 0x114));
                return 3;
            }
            uVar34 = *(u32 *)((int)pstParam + 0x18);
            uVar39 = *(u32 *)((int)hInst + 0x114);
            if (uVar39 < uVar34)
                goto LAB_0006482e;
            uVar41 = uVar10 + *(u32 *)((int)pstParam + 0xc);
            if ((uVar32 < uVar41) || (uVar39 < uVar34 + *(u32 *)((int)pstParam + 0x10)))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] Crop Over Rectangle Crop(%d %d %d %d) w:%d h:%d\n", ven_log_filters[10].tag_str,uVar41,*(int *)((int)pstParam + 0x10) + uVar34,uVar32, uVar39);
                return 3;
            }
            if (((*(u32 *)((int)pstParam + 0xc) | *(u32 *)((int)pstParam + 0x10)) & 0xf) != 0)
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] Crop X:%d and Y:%d Need 16 Align\n", ven_log_filters[10].tag_str, *(u32 *)((int)pstParam + 0xc), *(u32 *)((int)pstParam + 0x10));
                return 3;
            }
            pEncOP->picWidth = uVar10;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->picHeight = *(u32 *)((int)pstParam + 0x18);
            *(u32 *)((int)hInst + 0x108) = *(u32 *)((int)pstParam + 0xc);
            *(u32 *)((int)hInst + 0x10c) = *(u32 *)((int)pstParam + 0x10);
            if (eType == 0x80000001)
            {
                iVar15 = pEncOP->picWidth + 0xf >> 4;
            }
            else
                iVar15 = pEncOP->picWidth + 0x3f >> 6;
            *(int *)((int)hInst + 0x4f4) = iVar15;
            if (eType == 0x80000001)
            {
                iVar15 = pEncOP->picHeight + 0xf >> 4;
            }
            else
                iVar15 = pEncOP->picHeight + 0x3f >> 6;
            *(int *)((int)hInst + 0x4f8) = iVar15;
            goto LAB_00064742;
        case 0x80010002:
        code_r0x00064914:
            if ((*(int *)pstParam != 0x18) || (*(int *)((int)pstParam + 4) != 1))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x18, *(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            iVar15 = *(int *)((int)pstParam + 0xc);
            if (iVar15 == 0)
            {
                *(u32 *)((int)hInst + 0xf0) = 0;
                *(u32 *)((int)hInst + 0xf4) = 0;
                (pEncOP->EncStdParam).waveParam.useLongTerm = 0;
                ResetgopParameter(pEncOP);
                if (*(int *)((int)hInst + 0x4e8) != 0)
                    pEncOP->inPlaceBufferMode = INPLACE_MODE_SHORTTERM;
                goto LAB_00064960;
            }
            if (*(s8 *)((int)pstParam + 0x10) == 1)
            {
                if (iVar15 == 1)
                {
                    *(u32 *)((int)hInst + 0xf0) = 0;
                    *(u32 *)((int)hInst + 0xf4) = 0;
                    *(u32 *)((int)hInst + 0xf8) = 0;
                    (pEncOP->EncStdParam).waveParam.gopPresetIdx = 0;
                    (pEncOP->EncStdParam).waveParam.prefixNalEn = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.customGopSize = 2;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].picType = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].pocOffset = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].refPocL0 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].refPocL1 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].temporalId = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].numRefPicL0 = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].picType = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].pocOffset = 2;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].refPocL0 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].refPocL1 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].temporalId = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].numRefPicL0 = 1;
                    (pEncOP->EncStdParam).waveParam.useLongTerm = 0;
                    if (*(int *)((int)hInst + 0x4e8) != 0)
                        pEncOP->inPlaceBufferMode = INPLACE_MODE_OFF;
                    *(u32 *)((int)hInst + 0x96c) = 1;
                    return 0;
                }
                if ((iVar15 == 3) && (*(int *)((int)pstParam + 8) == 1))
                {
                    *(u32 *)((int)hInst + 0xf0) = 0;
                    *(u32 *)((int)hInst + 0xf4) = 0;
                    *(u32 *)((int)hInst + 0xf8) = 0;
                    (pEncOP->EncStdParam).waveParam.gopPresetIdx = 0;
                    (pEncOP->EncStdParam).waveParam.prefixNalEn = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.customGopSize = 4;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].picType = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].pocOffset = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].refPocL0 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].refPocL1 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].temporalId = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[0].numRefPicL0 = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].picType = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].pocOffset = 2;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].refPocL0 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].refPocL1 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].temporalId = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[1].numRefPicL0 = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[2].picType = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[2].pocOffset = 3;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[2].refPocL0 = 2;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[2].refPocL1 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[2].temporalId = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[2].numRefPicL0 = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[3].picType = 1;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[3].pocOffset = 4;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[3].refPocL0 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[3].refPocL1 = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[3].temporalId = 0;
                    (pEncOP->EncStdParam).waveParam.gopParam.picParam[3].numRefPicL0 = 1;
                    if (*(int *)((int)hInst + 0x4e8) != 0)
                        pEncOP->inPlaceBufferMode = INPLACE_MODE_OFF;
                    *(u32 *)((int)hInst + 0x96c) = 2;
                    return 0;
                }
            LAB_00064a3c:
                iVar15 = iVar15 + 1;
            }
            else
            {
                if (*(s8 *)((int)pstParam + 0x10) != 0)
                    goto LAB_00064a3c;
                iVar15 = (pEncOP->EncStdParam).waveParam.intraPeriod;
            }
            *(int *)((int)hInst + 0xf0) = iVar15;
            *(int *)((int)hInst + 0xf4) = *(int *)((int)pstParam + 0xc) + 1;
            *(u32 *)((int)hInst + 0xf8) = (u32)*(u8 *)((int)pstParam + 0x10);
            ResetgopParameter(pEncOP);
            (pEncOP->EncStdParam).waveParam.useLongTerm = 1;
            if (*(int *)((int)hInst + 0x4e8) != 0)
                pEncOP->inPlaceBufferMode = INPLACE_MODE_LONGTERM;
        LAB_00064960:
            *(u32 *)((int)hInst + 0x96c) = 0;
            return 0;
        case 0x80010003:
        code_r0x00066e08:
            allocInstCommonInfo(hInst,pEncOP->bitstreamFormat);
            if ((*(int *)((int)hInst + 0x160) == 0) || (*(int *)((int)hInst + 0x168) == 0))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 0;
                CamOsPrintf("[ven-e][%s] %s:%d vui buf error.\n",ven_log_filters[10].tag_str, __FUNCTION__,0x1217);
                return 0;
            }
            pEncOP->encodeVuiRbsp = 1;
            pEncOP->vuiRbspDataSize = *(uint32 *)((int)hInst + 0x15c);
            pEncOP->vuiRbspDataAddr = *(PhyAddr *)((int)hInst + 0x160);
            pEncOP->enable_option = pEncOP->enable_option | 0x20;
            *(u32 *)((int)hInst + 0x970) = (u32)*(u8 *)((int)pstParam + 8);
            *(u32 *)((int)hInst + 0x974) = (u32)*(u8 *)((int)pstParam + 9);
            *(u32 *)((int)hInst + 0x978) = (u32)*(u16 *)((int)pstParam + 0xc);
            *(u32 *)((int)hInst + 0x97c) = (u32)*(u16 *)((int)pstParam + 0xe);
            *(u32 *)((int)hInst + 0x980) = (u32)*(u8 *)((int)pstParam + 10);
            *(u32 *)((int)hInst + 0x984) = (u32)*(u8 *)((int)pstParam + 0xb);
            if (eType == 0x80000003)
            {
                bVar3 = *(u8 *)((int)pstParam + 0x10);
                *(u32 *)((int)hInst + 0x9a4) = (u32)bVar3;
                iVar15 = *(int *)((int)pstParam + 0x14);
                *(int *)((int)hInst + 0x9a8) = iVar15;
                iVar8 = *(int *)((int)pstParam + 0x18);
                *(int *)((int)hInst + 0x9ac) = iVar8;
                *(u32 *)((int)hInst + 0x9b0) = (u32)*(u8 *)((int)pstParam + 0x11);
                *(u32 *)((int)hInst + 0x988) = (u32)*(u8 *)((int)pstParam + 0x1c);
                *(u32 *)((int)hInst + 0x98c) = (u32)*(u8 *)((int)pstParam + 0x1d);
                *(u32 *)((int)hInst + 0x990) = (u32)*(u8 *)((int)pstParam + 0x1e);
                *(u32 *)((int)hInst + 0x994) = (u32)*(u8 *)((int)pstParam + 0x1f);
                *(u32 *)((int)hInst + 0x998) = (u32)*(u8 *)((int)pstParam + 0x20);
                *(u32 *)((int)hInst + 0x99c) = (u32)*(u8 *)((int)pstParam + 0x21);
                *(u32 *)((int)hInst + 0x9a0) = (u32)*(u8 *)((int)pstParam + 0x22);
                *(u32 *)((int)hInst + 0x9b8) = (u32)*(u8 *)((int)pstParam + 0x24);
                *(u32 *)((int)hInst + 0x9bc) = (u32)*(u8 *)((int)pstParam + 0x25);
                *(u32 *)((int)hInst + 0x9c0) = *(u32 *)((int)pstParam + 0x28);
                *(u32 *)((int)hInst + 0x9c4) = *(u32 *)((int)pstParam + 0x2c);
                puVar18 = (u32 *)((int)hInst + 0x9c8);
                puVar23 = (u32 *)((int)pstParam + 0x30);
                pbVar42 = (u8 *)((int)pstParam + 0x50);
                do
                {
                    puVar22 = puVar23 + 1;
                    *puVar18 = *puVar23;
                    puVar18[4] = puVar23[4];
                    puVar18[8] = (u32)*pbVar42;
                    puVar18 = puVar18 + 1;
                    puVar23 = puVar22;
                    pbVar42 = pbVar42 + 1;
                } while ((u32 *)((int)pstParam + 0x40) != puVar22);
                *(u32 *)((int)hInst + 0x9f8) = *(u32 *)((int)pstParam + 0x54) & 0x1f;
                *(u32 *)((int)hInst + 0x9fc) = *(u32 *)((int)pstParam + 0x58) & 0x1f;
                *(u32 *)((int)hInst + 0xa00) = *(u32 *)((int)pstParam + 0x5c) & 0x1f;
                *(u32 *)((int)hInst + 0xa58) = (u32)*(u8 *)((int)pstParam + 0x60);
                *(u32 *)((int)hInst + 0xa60) = (u32)*(u8 *)((int)pstParam + 100);
                *(u32 *)((int)hInst + 0xa64) = (u32)*(u8 *)((int)pstParam + 0x65);
                *(u32 *)((int)hInst + 0xa6c) = *(u32 *)((int)pstParam + 0x6c);
                *(u32 *)((int)hInst + 0xa68) = *(u32 *)((int)pstParam + 0x68);
                if ((bVar3 != 0) && ((iVar15 == 0 || (iVar8 == 0))))
                {
                    *(u32 *)((int)hInst + 0x9a8) = 0x3e9;
                    uVar10 = ((u32)((u32)pEncOP->frameRateInfoV2.frameRateInfoNum * 0x3e9) / (u32)(pEncOP->frameRateInfoV2.frameRateInfoDen + 1));
                    *(u32 *)((int)hInst + 0x9ac) = uVar10 << 1;
                }
                iVar15 = *(int *)((int)hInst + 0x96c);
                if (iVar15 != 2)
                    iVar15 = 1;
                *(int *)((int)hInst + 0xa7c) = iVar15;
            }
            else
            {
                bVar3 = *(u8 *)((int)pstParam + 0x10);
                *(u32 *)((int)hInst + 0x9a4) = (u32)bVar3;
                iVar8 = *(int *)((int)pstParam + 0x14);
                *(int *)((int)hInst + 0x9a8) = iVar8;
                iVar15 = *(int *)((int)pstParam + 0x18);
                *(int *)((int)hInst + 0x9ac) = iVar15;
                *(u8 *)((int)hInst + 0x9b4) = *(u8 *)((int)pstParam + 0x1c);
                *(u32 *)((int)hInst + 0x9b0) = *(u32 *)((int)pstParam + 0x20);
                *(u8 *)((int)hInst + 0x9b5) = *(u8 *)((int)pstParam + 0x24);
                *(u32 *)((int)hInst + 0x988) = (u32)*(u8 *)((int)pstParam + 0x28);
                *(u32 *)((int)hInst + 0x98c) = (u32)*(u8 *)((int)pstParam + 0x29);
                *(u32 *)((int)hInst + 0x990) = (u32)*(u8 *)((int)pstParam + 0x2a);
                *(u32 *)((int)hInst + 0x994) = (u32)*(u8 *)((int)pstParam + 0x2b);
                *(u32 *)((int)hInst + 0x998) = (u32)*(u8 *)((int)pstParam + 0x2c);
                *(u32 *)((int)hInst + 0x99c) = (u32)*(u8 *)((int)pstParam + 0x2d);
                *(u32 *)((int)hInst + 0x9a0) = (u32)*(u8 *)((int)pstParam + 0x2e);
                *(u8 *)((int)hInst + 0x9dc) = *(u8 *)((int)pstParam + 0x30);
                *(u8 *)((int)hInst + 0x9dd) = *(u8 *)((int)pstParam + 0x31);
                if (*(short *)((int)pstParam + 0x30) != 0)
                {
                    *(u8 *)((int)hInst + 0x9de) = *(u8 *)((int)pstParam + 0x32);
                    *(u32 *)((int)hInst + 0x9e0) = *(u32 *)((int)pstParam + 0x34);
                    *(u32 *)((int)hInst + 0x9e4) = *(u32 *)((int)pstParam + 0x38) & 0x1f;
                    *(u8 *)((int)hInst + 0x9e8) = *(u8 *)((int)pstParam + 0x3c);
                    *(u32 *)((int)hInst + 0x9ec) = *(u32 *)((int)pstParam + 0x40) & 0x1f;
                    *(u32 *)((int)hInst + 0x9f0) = *(u32 *)((int)pstParam + 0x44);
                    *(u32 *)((int)hInst + 0x9f4) = *(u32 *)((int)pstParam + 0x48);
                    *(u32 *)((int)hInst + 0x9f8) = *(u32 *)((int)pstParam + 0x4c);
                    *(u32 *)((int)hInst + 0x9fc) = *(u32 *)((int)pstParam + 0x50) & 0x1f;
                    *(u32 *)((int)hInst + 0xa00) = *(u32 *)((int)pstParam + 0x54) & 0x1f;
                    *(u32 *)((int)hInst + 0xa04) = *(u32 *)((int)pstParam + 0x58) & 0x1f;
                    puVar9 = (u8 *)((int)hInst + 0xa08);
                    puVar12 = (u8 *)((int)pstParam + 0x5c);
                    puVar18 = (u32 *)((int)pstParam + 100);
                    puVar23 = (u32 *)((int)hInst + 0xa10);
                    do
                    {
                        puVar11 = puVar12 + 1;
                        *puVar9 = *puVar12;
                        puVar9[4] = puVar12[4];
                        *puVar23 = *puVar18;
                        puVar9[0x18] = puVar12[0x18];
                        puVar23[5] = puVar18[5];
                        puVar23[9] = puVar18[9];
                        puVar23[0xd] = puVar18[0xd];
                        puVar23[0x11] = puVar18[0x11];
                        puVar23[0x15] = puVar18[0x15];
                        puVar9[0x6c] = puVar12[0x6c];
                        puVar23[0x1a] = puVar18[0x1a];
                        puVar23[0x1e] = puVar18[0x1e];
                        puVar23[0x22] = puVar18[0x22];
                        puVar23[0x26] = puVar18[0x26];
                        puVar9[0xb0] = puVar12[0xb0];
                        puVar9 = puVar9 + 1;
                        puVar12 = puVar11;
                        puVar18 = puVar18 + 1;
                        puVar23 = puVar23 + 1;
                    } while ((u8 *)((int)pstParam + 0x60) != puVar11);
                }
                if ((bVar3 != 0) && ((iVar8 == 0 || (iVar15 == 0))))
                {
                    *(u32 *)((int)hInst + 0x9a8) = 0x3e9;
                    uVar10 = ((u32)((u32)pEncOP->frameRateInfoV2.frameRateInfoNum * 0x3e9) / (u32)(pEncOP->frameRateInfoV2.frameRateInfoDen + 1));
                    *(u32 *)((int)hInst + 0x9ac) = uVar10;
                }
                *(u8 *)((int)hInst + 0xabc) = *(u8 *)((int)pstParam + 0x110);
                *(u8 *)((int)hInst + 0xabd) = *(u8 *)((int)pstParam + 0x111);
                *(u8 *)((int)hInst + 0xabe) = *(u8 *)((int)pstParam + 0x112);
                *(u8 *)((int)hInst + 0xabf) = *(u8 *)((int)pstParam + 0x113);
                *(u32 *)((int)hInst + 0xac0) = *(u32 *)((int)pstParam + 0x114);
                *(u32 *)((int)hInst + 0xac4) = *(u32 *)((int)pstParam + 0x118);
                *(u32 *)((int)hInst + 0xac8) = *(u32 *)((int)pstParam + 0x11c);
            }
            iVar15 = copyVuiInfo(hInst);
            if (iVar15 == 0)
                return 0;
            pEncOP->encodeVuiRbsp = 0;
            return 0;
        case 0x80010004:
        code_r0x000667a0:
            iVar15 = *(int *)pstParam;
            if (eType == 0x80000004)
            {
                if ((iVar15 != 0x14) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,iVar15,0x14,*(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                if (((*(int *)((int)pstParam + 8) == (pEncOP->EncStdParam).waveParam.disableDeblk) && (*(int *)((int)pstParam + 0x10) == (pEncOP->EncStdParam).waveParam.betaOffsetDiv2)) && (*(int *)((int)pstParam + 0xc) == (pEncOP->EncStdParam).waveParam.tcOffsetDiv2))
                    return 0;
                (pEncOP->EncStdParam).waveParam.disableDeblk = *(int *)((int)pstParam + 8);
                (pEncOP->EncStdParam).waveParam.betaOffsetDiv2 = *(int *)((int)pstParam + 0x10);
                (pEncOP->EncStdParam).waveParam.tcOffsetDiv2 = *(int *)((int)pstParam + 0xc);
                (pEncOP->EncStdParam).waveParam.lfCrossSliceBoundaryEnable = 1;
            }
            else
            {
                if ((iVar15 != 0x14) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,iVar15,0x14,*(u32 *)((int)pstParam + 4),1);
                    return 3;
                }
                iVar15 = (pEncOP->EncStdParam).waveParam.disableDeblk;
                if (iVar15 == 0)
                {
                    iVar15 = (pEncOP->EncStdParam).waveParam.lfCrossSliceBoundaryEnable;
                    if (iVar15 == 1)
                    {
                        iVar15 = 0;
                    }
                    else if (iVar15 == 0)
                    {
                        iVar15 = 2;
                    }
                    else
                        iVar15 = 0xff;
                }
                else if (iVar15 == 1)
                {
                    iVar15 = 1;
                    if ((pEncOP->EncStdParam).waveParam.lfCrossSliceBoundaryEnable != 0)
                        iVar15 = 0xff;
                }
                else
                    iVar15 = 0xff;
                iVar8 = *(int *)((int)pstParam + 8);
                if (((iVar8 == iVar15) && ((pEncOP->EncStdParam).waveParam.tcOffsetDiv2 == *(int *)((int)pstParam + 0xc))) && ((pEncOP->EncStdParam).waveParam.betaOffsetDiv2 == *(int *)((int)pstParam + 0x10)))
                    return 0;
                if (iVar8 == 0)
                {
                    iVar15 = 1;
                    (pEncOP->EncStdParam).waveParam.disableDeblk = 0;
                }
                else if (iVar8 == 1)
                {
                    iVar15 = 0;
                    (pEncOP->EncStdParam).waveParam.disableDeblk = 1;
                }
                else
                {
                    if (iVar8 != 2)
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] not support mode disable_deblocking_filter_idc:%d [0,2]\n", ven_log_filters[10].tag_str, iVar8);
                        return 3;
                    }
                    iVar15 = 0;
                    (pEncOP->EncStdParam).waveParam.disableDeblk = 0;
                }
                (pEncOP->EncStdParam).waveParam.lfCrossSliceBoundaryEnable = iVar15;
                (pEncOP->EncStdParam).waveParam.betaOffsetDiv2 = *(int *)((int)pstParam + 0x10);
                (pEncOP->EncStdParam).waveParam.tcOffsetDiv2 = *(int *)((int)pstParam + 0xc);
            }
            goto LAB_0006682e;
        case 0x80010005:
            if ((*(int *)pstParam != 0x1c) || (*(int *)((int)pstParam + 4) != 1))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x1c, *(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            iVar15 = *(int *)((int)pstParam + 0x14);
            if ((0x18 < iVar15 + 0xcU) || (0x18 < *(int *)((int)pstParam + 0x18) + 0xcU))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 0;
                CamOsPrintf("[ven-e][%s] s32CrQpOffset:%d and  s32CrQpOffset:%d Range [-12, 12]\n", ven_log_filters[10].tag_str,iVar15,*(u32 *)((int)pstParam + 0x18));
                return 0;
            }
            (pEncOP->EncStdParam).waveParam.chromaCbQpOffset = iVar15;
            iVar15 = *(int *)((int)pstParam + 0x18);
        LAB_00066d9c:
            (pEncOP->EncStdParam).waveParam.chromaCrQpOffset = iVar15;
        LAB_0006682e:
            if (3 < *(u32 *)((int)hInst + 400))
            {
                uVar10 = pEncOP->enable_option | 1;
            LAB_000666be:
                pEncOP->enable_option = uVar10;
            }
        LAB_000666c2:
            *(u32 *)((int)hInst + 0x188) = 0;
            return 0;
        case 0x80010006:
            if ((*(int *)pstParam == 0x18) && (*(int *)((int)pstParam + 4) == 1))
            {
                if (((u32)*(u8 *)((int)pstParam + 0xb) != (pEncOP->EncStdParam).waveParam.constIntraPredFlag) && ((pEncOP->EncStdParam).waveParam.constIntraPredFlag = (u32)*(u8 *)((int)pstParam + 0xb) , 3 < *(u32 *)((int)hInst + 400)))
                    pEncOP->enable_option = pEncOP->enable_option | 1;
                if (((*(int *)((int)pstParam + 0xc) != (pEncOP->EncStdParam).waveParam.cu32IntraDeltaRate) || (*(int *)((int)pstParam + 0x10) != (pEncOP->EncStdParam).waveParam.cu16IntraDeltaRate)) || (*(int *)((int)pstParam + 0x14) != (pEncOP->EncStdParam).waveParam.cu08IntraDeltaRate))
                {
                    (pEncOP->EncStdParam).waveParam.cu32IntraDeltaRate = *(int *)((int)pstParam + 0xc);
                    (pEncOP->EncStdParam).waveParam.cu16IntraDeltaRate = *(int *)((int)pstParam + 0x10);
                    (pEncOP->EncStdParam).waveParam.cu08IntraDeltaRate = *(int *)((int)pstParam + 0x14);
                    if (3 < *(u32 *)((int)hInst + 400))
                        pEncOP->enable_option = pEncOP->enable_option | 0x200000;
                }
                uVar10 = (pEncOP->EncStdParam).waveParam.cuSizeMode;
                if ((u32)*(u8 *)((int)pstParam + 8) != (uVar10 & 7) >> 2)
                {
                    if (*(u8 *)((int)pstParam + 8) == 1)
                    {
                        uVar10 = uVar10 | 4;
                    }
                    else
                        uVar10 = uVar10 & 0xfffffffb;
                    (pEncOP->EncStdParam).waveParam.cuSizeMode = uVar10;
                    if (3 < *(u32 *)((int)hInst + 400))
                        pEncOP->enable_option = pEncOP->enable_option | 0x40000;
                }
                uVar10 = (pEncOP->EncStdParam).waveParam.cuSizeMode;
                if ((u32)*(u8 *)((int)pstParam + 9) != (uVar10 & 3) >> 1)
                {
                    if (*(u8 *)((int)pstParam + 9) == 1)
                    {
                        uVar10 = uVar10 | 2;
                    }
                    else
                        uVar10 = uVar10 & 0xfffffffd;
                    (pEncOP->EncStdParam).waveParam.cuSizeMode = uVar10;
                    if (3 < *(u32 *)((int)hInst + 400))
                        pEncOP->enable_option = pEncOP->enable_option | 0x40000;
                }
                uVar10 = (pEncOP->EncStdParam).waveParam.cuSizeMode;
                if ((u32)*(u8 *)((int)pstParam + 10) == (uVar10 & 1))
                    return 0;
                if (*(u8 *)((int)pstParam + 10) == 1)
                {
                    uVar10 = uVar10 | 1;
                }
                else
                    uVar10 = uVar10 & 0xfffffffe;
                (pEncOP->EncStdParam).waveParam.cuSizeMode = uVar10;
                if (*(u32 *)((int)hInst + 400) < 4)
                    return 0;
                pEncOP->enable_option = pEncOP->enable_option | 0x40000;
                return 0;
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x18, *(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            break;
        case 0x80010007:
            if ((*(int *)pstParam == 0x28) && (*(int *)((int)pstParam + 4) == 1))
            {
                if ((*(int *)((int)pstParam + 0x20) == (pEncOP->EncStdParam).waveParam.cu32InterDeltaRate) && ((*(int *)((int)pstParam + 0x1c) == (pEncOP->EncStdParam).waveParam.cu16InterDeltaRate && (*(int *)((int)pstParam + 0x18) == (pEncOP->EncStdParam).waveParam.cu08InterDeltaRate))))
                    return 0;
                (pEncOP->EncStdParam).waveParam.cu32InterDeltaRate = *(int *)((int)pstParam + 0x20);
                (pEncOP->EncStdParam).waveParam.cu16InterDeltaRate = *(int *)((int)pstParam + 0x1c);
                (pEncOP->EncStdParam).waveParam.cu08InterDeltaRate = *(int *)((int)pstParam + 0x18);
                if (*(u32 *)((int)hInst + 400) < 4)
                    return 0;
                pEncOP->enable_option = pEncOP->enable_option | 0x200000;
                return 0;
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x28, *(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            break;
        case 0x80010008:
        code_r0x00066c1c:
            uVar32 = *(u32 *)((int)pstParam + 0xc);
            uVar10 = uVar32;
            if (eType != 0x80000009)
                uVar10 = uVar32 + 1 >> 1;
            iVar15 = *(u32 *)((int)hInst + 0x4f4) * uVar10;
            if (iVar15 == 0)
            {
                uVar10 = 0;
            }
            else
            {
                uVar10 = (u32)*(u8 *)((int)pstParam + 8);
                if (((uVar10 != 0) && ((uVar32 & 1) != 0)) && ((eType == 0x80010008 && (0 < ven_log_filters[10].log_level))))
                {
                    uVar34 = ((u32)(iVar15 * 2) / (u32)(*(u32 *)((int)hInst + 0x4f4)));
                    CamOsPrintf("[ven-w][%s] H265 multislice unit is 64x64, will change slice rows from [%d] to [%d].\n" ,ven_log_filters[10].tag_str,uVar32,uVar34);
                }
            }
            if ((*(int *)pstParam != 0x14) || (*(int *)((int)pstParam + 4) != 2))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x14, *(u32 *)((int)pstParam + 4),2);
                return 3;
            }
            if (eType == 0x80000009)
            {
                if (((pEncOP->EncStdParam).waveParam.avcSliceMode == uVar10) && ((pEncOP->EncStdParam).waveParam.avcSliceArg == iVar15))
                    goto LAB_00066cd6;
                (pEncOP->EncStdParam).waveParam.avcSliceMode = uVar10;
                (pEncOP->EncStdParam).waveParam.avcSliceArg = iVar15;
            }
            else
            {
                if ((eType != 0x80010008) || (((pEncOP->EncStdParam).waveParam.independSliceMode == uVar10 && ((pEncOP->EncStdParam).waveParam.independSliceModeArg == iVar15))))
                    goto LAB_00066cd6;
                (pEncOP->EncStdParam).waveParam.independSliceMode = uVar10;
                (pEncOP->EncStdParam).waveParam.independSliceModeArg = iVar15;
            }
            *(u8 *)((int)hInst + 0x2d1) = *(u8 *)((int)pstParam + 0x10);
            if (3 < *(u32 *)((int)hInst + 400))
                pEncOP->enable_option = pEncOP->enable_option | 0x10000;
        LAB_00066cd6:
            if (*(s8 *)((int)hInst + 0x2d1) == 0)
                return 0;
            if ((pEncOP->u32IFrmSizeThr == 0) && (pEncOP->u32PFrmSizeThr == 0))
                return 0;
            if (0 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-w][%s] Open multi slice, can\'t support re-encode now\n", ven_log_filters[10].tag_str);
            pEncOP->u32IFrmSizeThr = 0;
            pEncOP->u32PFrmSizeThr = 0;
            if (*(u32 *)((int)hInst + 400) < 4)
                return 0;
            pEncOP->enable_option = pEncOP->enable_option | 0x10;
            return 0;
        case 0x80010009:
        code_r0x00064a74:
            if (pEncOP->bitstreamFormat == STD_AVC)
            {
                uVar10 = 0x10;
                iVar15 = 4;
            }
            else
            {
                uVar10 = 0x20;
                iVar15 = 5;
            }
            if ((*(int *)pstParam != 0x28) || (*(int *)((int)pstParam + 4) != 2))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x28, *(u32 *)((int)pstParam + 4),2);
                return 3;
            }
            iVar8 = *(int *)((int)pstParam + 8);
            if (iVar8 == 0)
            {
                if (pEncOP->rcMode == RC_MODE_INVALID)
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] CQP not support Roi\n",ven_log_filters[10].tag_str);
                    return 3;
                }
                if (0xf < *(u32 *)((int)pstParam + 0xc))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] Roi u32Index invalid:%d [0, %d]\n",ven_log_filters[10].tag_str, *(u32 *)((int)pstParam + 0xc),0xf);
                    return 3;
                }
                if (*(s8 *)((int)pstParam + 0x10) == 0)
                {
                LAB_00064cc2:
                    iVar15 = *(u32 *)((int)pstParam + 0xc) * 0xc;
                    *(u32 *)((int)hInst + 0x20) = *(u32 *)((int)hInst + 0x20) & ~(1 << (*(u32 *)((int)pstParam + 0xc) & 0xff));
                    *(u16 *)((int)hInst + iVar15 + 0x26) = 0;
                    *(u16 *)((int)hInst + iVar15 + 0x28) = 0;
                    *(u16 *)((int)hInst + iVar15 + 0x2a) = 0;
                    *(u16 *)((int)hInst + iVar15 + 0x2c) = 0;
                    *(u16 *)((int)hInst + iVar15 + 0x2e) = 0;
                    *(u16 *)((int)hInst + iVar15 + 0x30) = 0;
                }
                else
                {
                    if (*(s8 *)((int)pstParam + 0x11) != 0)
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] Not Support Abs Roi\n",ven_log_filters[10].tag_str);
                        return 3;
                    }
                    if (0x3f < *(int *)((int)pstParam + 0x14) + 0x20U)
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] Roi qp invalid qp:%d [%d,%d]\n",ven_log_filters[10].tag_str, *(int *)((int)pstParam + 0x14),0xffffffe0,0x1f);
                        return 3;
                    }
                    uVar32 = *(u32 *)((int)pstParam + 0x18);
                    uVar43 = (((u64)((u32)(uVar32) % (u32)(uVar10)) << 32) | ((u32)(uVar32) / (u32)(uVar10)));
                    if ((int)(uVar43 >> 0x20) != 0)
                    {
                    LAB_00064bb2:
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] Roi Must %d Align(%d %d %d %d)\n",ven_log_filters[10].tag_str, uVar10,uVar32,*(u32 *)((int)pstParam + 0x1c), *(u32 *)((int)pstParam + 0x20),*(u32 *)((int)pstParam + 0x24));
                        return 3;
                    }
                    uVar34 = *(u32 *)((int)pstParam + 0x1c);
                    uVar43 = (((u64)((u32)(uVar34) % (u32)(uVar10)) << 32) | ((u32)(uVar34) / (u32)(uVar10)));
                    if ((int)(uVar43 >> 0x20) != 0)
                        goto LAB_00064bb2;
                    uVar39 = *(u32 *)((int)pstParam + 0x20);
                    uVar43 = (((u64)((u32)(uVar39) % (u32)(uVar10)) << 32) | ((u32)(uVar39) / (u32)(uVar10)));
                    if ((int)(uVar43 >> 0x20) != 0)
                        goto LAB_00064bb2;
                    uVar41 = *(u32 *)((int)pstParam + 0x24);
                    uVar43 = (((u64)((u32)(uVar41) % (u32)(uVar10)) << 32) | ((u32)(uVar41) / (u32)(uVar10)));
                    if ((int)(uVar43 >> 0x20) != 0)
                        goto LAB_00064bb2;
                    iVar8 = 1 << iVar15;
                    uVar10 = -iVar8;
                    uVar14 = pEncOP->picWidth + -1 + iVar8 & uVar10;
                    if (((((uVar14 < uVar32) || (uVar14 < uVar39)) || (uVar7 = pEncOP->picHeight + -1 + iVar8 & uVar10, uVar7 < uVar34)) || ((uVar7 < uVar41 || (uVar14 < uVar32 + uVar39)))) || (uVar7 < uVar34 + uVar41))
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] Roi Rec Over Size (%d %d %d %d) W:%d H:%d\n", ven_log_filters[10].tag_str,uVar32,uVar34,uVar39,uVar41,uVar14, uVar10 & iVar8 + pEncOP->picHeight + -1);
                        return 3;
                    }
                    if (*(short *)((int)hInst + 0x24) != 0)
                    {
                        if (0 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-w][%s] qpmap is already on, venc off qpmap for user\n", ven_log_filters[10].tag_str);
                        *(u16 *)((int)hInst + 0x24) = 0;
                        if (*(s8 *)((int)pstParam + 0x10) == 0)
                            goto LAB_00064cc2;
                    }
                    iVar8 = *(u32 *)((int)pstParam + 0xc) * 0xc;
                    *(u32 *)((int)hInst + 0x20) = 1 << (*(u32 *)((int)pstParam + 0xc) & 0xff) | *(u32 *)((int)hInst + 0x20);
                    *(u16 *)((int)hInst + iVar8 + 0x26) = 1;
                    *(short *)((int)hInst + iVar8 + 0x28) = (short)*(u32 *)((int)pstParam + 0x14) + 0x20;
                    *(short *)((int)hInst + iVar8 + 0x2a) = (short)(*(u32 *)((int)pstParam + 0x18) >> iVar15);
                    *(short *)((int)hInst + iVar8 + 0x2c) = (short)(*(u32 *)((int)pstParam + 0x1c) >> iVar15);
                    *(short *)((int)hInst + iVar8 + 0x2e) = (short)(*(u32 *)((int)pstParam + 0x20) >> iVar15);
                    *(short *)((int)hInst + iVar8 + 0x30) = (short)(*(u32 *)((int)pstParam + 0x24) >> iVar15);
                }
            }
            else
            {
                if (iVar8 == 1)
                {
                    if ((*(s8 *)((int)pstParam + 0xc) != 0) && (*(int *)((int)hInst + 0x20) != 0))
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] roi is already on, plz off it before set qpmap\n", ven_log_filters[10].tag_str);
                        return 3;
                    }
                    MVar31 = 0;
                    *(bool *)((int)hInst + 0x24) = *(s8 *)((int)pstParam + 0xc) != 0;
                    *(bool *)((int)hInst + 0x25) = *(s8 *)((int)pstParam + 0xe) != 0;
                    *(u32 *)((int)hInst + 0x1c) = 1;
                    goto LAB_00064d38;
                }
                if (iVar8 != 2)
                {
                    if (0 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-w][%s] invalid eRoiMode:%d\n",ven_log_filters[10].tag_str,iVar8);
                    MVar31 = 3;
                    goto LAB_00064d38;
                }
                if (pEncOP->rcMode == RC_MODE_INVALID)
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] CQP not support BGFps\n",ven_log_filters[10].tag_str);
                    return 3;
                }
                if (*(u32 *)((int)pstParam + 0x14) < *(u32 *)((int)pstParam + 0x18))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] Frame rate Invalid Src:%d Dest:%d\n", ven_log_filters[10].tag_str, *(u32 *)((int)pstParam + 0x14), *(u32 *)((int)pstParam + 0x18));
                    return 3;
                }
                if (*(s8 *)((int)hInst + 0x24) != 0)
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] qpmap is already on, plz off it before set bgfps\n", ven_log_filters[10].tag_str);
                    return 3;
                }
                *(u32 *)((int)hInst + 0xe8) = *(u32 *)((int)pstParam + 0x14);
                *(u32 *)((int)hInst + 0xec) = *(u32 *)((int)pstParam + 0x18);
            }
            MVar31 = 0;
            *(u32 *)((int)hInst + 0x1c) = 1;
        LAB_00064d38:
            if (*(int *)((int)hInst + 0x1c) != 0)
            {
                *(u32 *)((int)hInst + 0x268) = 0;
                *(u32 *)((int)hInst + 0x27c) = 0;
                return MVar31;
            }
            return MVar31;
        case 0x8001000a:
        code_r0x00064ea2:
            if ((*(int *)pstParam != 0xb0) || (*(int *)((int)pstParam + 4) != 1))
            {
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0xb0, *(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            *(u32 *)((int)hInst + 0x4ec) = *(u32 *)((int)pstParam + 8);
            uVar32 = CHANGE_RC_MODEL_FORCE_I;
            iVar15 = *(int *)((int)pstParam + 8);
            if ((iVar15 == 1) || (iVar15 == 5))
            {
                iVar15 = *(int *)((int)pstParam + 0xc);
                uVar41 = *(u32 *)((int)pstParam + 0x14);
                uVar39 = *(u32 *)((int)pstParam + 0x18);
                uVar34 = *(u32 *)((int)pstParam + 0x1c);
                if ((0xfffe < iVar15 - 1U) || (uVar34 == 0))
                {
                    if (ven_log_filters[10].log_level < 0)
                        return 3;
                    CamOsPrintf("[ven-e][%s] Cbr invalid parameter, gop:%d, bit rate:%d\n", ven_log_filters[10].tag_str, iVar15, uVar34);
                    return 3;
                }
                if ((pEncOP->rcEnable != 1) || (pEncOP->rcMode != RC_MODE_CBR))
                {
                    if (3 < uVar10)
                        pEncOP->enable_option = pEncOP->enable_option | 0x716;
                    pEncOP->rcEnable = 1;
                    uVar20 = 0;
                    pEncOP->rcMode = RC_MODE_CBR;
                    if (uVar32 == 0)
                        uVar20 = *(u32 *)((int)hInst + 0x188);
                    *(u32 *)((int)hInst + 0x188) = uVar20;
                }
                if (((pEncOP->EncStdParam).waveParam.intraPeriod != iVar15) && (*(int *)((int)hInst + 0x4e4) = iVar15, (pEncOP->EncStdParam).waveParam.intraPeriod != 0 ))
                {
                    uVar10 = *(u32 *)((int)hInst + 400);
                    (pEncOP->EncStdParam).waveParam.intraPeriod = iVar15;
                    if (3 < uVar10)
                        pEncOP->enable_option = pEncOP->enable_option | 2;
                    *(u32 *)((int)hInst + 0x188) = 0;
                    if (((pEncOP->EncStdParam).waveParam.useLongTerm != 0) && (*(int *)((int)hInst + 0xf8) == 0) )
                        *(int *)((int)hInst + 0xf0) = (pEncOP->EncStdParam).waveParam.intraPeriod;
                }
                if (pEncOP->bitRate != uVar34)
                {
                    uVar32 = *(u32 *)((int)hInst + 400);
                    pEncOP->bitRate = uVar34;
                    uVar10 = CHANGE_RC_MODEL_FORCE_I;
                    if (3 < uVar32)
                        pEncOP->enable_option = pEncOP->enable_option | 0x100;
                    if (uVar10 == 0)
                    {
                        uVar20 = *(u32 *)((int)hInst + 0x188);
                    }
                    else
                        uVar20 = 0;
                    *(u32 *)((int)hInst + 0x188) = uVar20;
                }
                bVar1 = false;
                for (; ((uVar41 | uVar39) & 0xffff0000) != 0; uVar41 = uVar41 >> 1)
                {
                    uVar39 = uVar39 >> 1;
                    bVar1 = true;
                }
                if ((bVar1) && (0 < ven_log_filters[10].log_level))
                    CamOsPrintf("[ven-w][%s] fps changed to %d/%d.\n",ven_log_filters[10].tag_str,uVar41,uVar39) ;
                if (uVar39 == 0)
                {
                    uVar10 = 0;
                }
                else
                    uVar10 = (uVar39 - 1) * 0x10000;
                if (pEncOP->frameRateInfo != (uVar10 | uVar41))
                {
                    uVar32 = *(u32 *)((int)hInst + 400);
                    pEncOP->frameRateInfo = uVar10 | uVar41;
                    if (3 < uVar32)
                        pEncOP->enable_option = pEncOP->enable_option | 4;
                    uVar10 = ((u32)(uVar41 * 1000) / (u32)(uVar39));
                    (pEncOP->EncStdParam).waveParam.timeScale = uVar10;
                    if (CHANGE_RC_MODEL_FORCE_I == 0)
                    {
                        uVar20 = *(u32 *)((int)hInst + 0x188);
                    }
                    else
                        uVar20 = 0;
                    *(u32 *)((int)hInst + 0x188) = uVar20;
                }
                uVar10 = (u32)pEncOP->frameRateInfoV2.frameRateInfoDen;
                iVar15 = (pEncOP->EncStdParam).waveParam.intraPeriod;
                uVar32 = (u32)pEncOP->frameRateInfoV2.frameRateInfoNum;
                iVar15 = ((int)((uVar10 * iVar15 + iVar15) * 1000) / (int)(uVar32));
                iVar8 = ((int)((uVar10 + 1) * 5000) / (int)(uVar32));
                iVar15 = iClip3(iVar8,25000,iVar15);
                if (iVar15 != pEncOP->vbvBufferSize)
                {
                    uVar10 = *(u32 *)((int)hInst + 400);
                    pEncOP->vbvBufferSize = iVar15;
                    if (3 < uVar10)
                        pEncOP->enable_option = pEncOP->enable_option | 0x200;
                    uVar20 = 0;
                    if (CHANGE_RC_MODEL_FORCE_I == 0)
                        uVar20 = *(u32 *)((int)hInst + 0x188);
                    *(u32 *)((int)hInst + 0x188) = uVar20;
                }
            }
            else
            {
                if ((iVar15 == 2) || (iVar15 == 6))
                {
                    iVar15 = *(int *)((int)pstParam + 0xc);
                    uVar34 = *(u32 *)((int)pstParam + 0x14);
                    uVar32 = *(u32 *)((int)pstParam + 0x18);
                    uVar41 = *(u32 *)((int)pstParam + 0x1c);
                    uVar39 = *(u32 *)((int)pstParam + 0x20);
                    uVar10 = *(u32 *)((int)pstParam + 0x24);
                    if ((0xfffe < iVar15 - 1U) || (((uVar41 == 0 || (uVar32 == 0)) || (uVar34 == 0))))
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] Vbr invalid Gop=%d u32MaxBitRate=%d u32SrcFrmRateDen=%d u32SrcFrmRateNum=%d\n" ,ven_log_filters[10].tag_str,iVar15,uVar41,uVar32,uVar34);
                        return 3;
                    }
                    if (((0x24 < uVar10 - 0xc) || (0x24 < uVar39 - 0xc)) || (uVar39 < uVar10))
                    {
                        if (0 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-w][%s] Vbr invalid QP set. u32MaxQp=%d u32MinQp=%d. QP range=[%d %d]\n" ,ven_log_filters[10].tag_str,uVar39,uVar10,0xc,0x30);
                        if (uVar10 < 0xc)
                            uVar10 = 0xc;
                        if (0x2f < uVar39)
                            uVar39 = 0x30;
                    }
                    if ((pEncOP->rcEnable != 1) || (pEncOP->rcMode != RC_MODE_VBR))
                    {
                        if (3 < *(u32 *)((int)hInst + 400))
                            pEncOP->enable_option = pEncOP->enable_option | 0x716;
                        pEncOP->rcEnable = 1;
                        pEncOP->rcMode = RC_MODE_VBR;
                        if (CHANGE_RC_MODEL_FORCE_I == 0)
                        {
                            uVar20 = *(u32 *)((int)hInst + 0x188);
                        }
                        else
                            uVar20 = 0;
                        *(u32 *)((int)hInst + 0x188) = uVar20;
                    }
                    if (((pEncOP->EncStdParam).waveParam.intraPeriod != iVar15) && (*(int *)((int)hInst + 0x4e4) = iVar15, (pEncOP->EncStdParam).waveParam.intraPeriod != 0))
                    {
                        uVar14 = *(u32 *)((int)hInst + 400);
                        (pEncOP->EncStdParam).waveParam.intraPeriod = iVar15;
                        if (3 < uVar14)
                            pEncOP->enable_option = pEncOP->enable_option | 2;
                        *(u32 *)((int)hInst + 0x188) = 0;
                        if (((pEncOP->EncStdParam).waveParam.useLongTerm != 0) && (*(int *)((int)hInst + 0xf8) == 0))
                            *(int *)((int)hInst + 0xf0) = (pEncOP->EncStdParam).waveParam.intraPeriod;
                    }
                    if ((pEncOP->bitrateChangePosition - 5U < 0x60) && (pEncOP->bitRate != uVar41))
                    {
                        uVar14 = *(u32 *)((int)hInst + 400);
                        pEncOP->bitRate = uVar41;
                        if (3 < uVar14)
                            pEncOP->enable_option = pEncOP->enable_option | 0x100;
                        if (CHANGE_RC_MODEL_FORCE_I == 0)
                        {
                            uVar20 = *(u32 *)((int)hInst + 0x188);
                        }
                        else
                            uVar20 = 0;
                        *(u32 *)((int)hInst + 0x188) = uVar20;
                    }
                    bVar1 = false;
                    for (; ((uVar34 | uVar32) & 0xffff0000) != 0; uVar34 = uVar34 >> 1)
                    {
                        uVar32 = uVar32 >> 1;
                        bVar1 = true;
                    }
                }
                else
                {
                    if ((iVar15 != 3) && (iVar15 != 7))
                    {
                        if ((iVar15 != 4) && (iVar15 != 8))
                            return 3;
                        uVar32 = *(u32 *)((int)pstParam + 0x14);
                        iVar8 = *(int *)((int)pstParam + 0x18);
                        iVar15 = *(int *)((int)pstParam + 0xc);
                        uVar34 = *(u32 *)((int)pstParam + 0x10);
                        iVar19 = *(int *)((int)pstParam + 0x1c);
                        if ((((0x28 < iVar8 - 8U) || (0x28 < iVar19 - 8U)) || (uVar34 == 0)) || ((uVar32 == 0 || (0xfffe < iVar15 - 1U))))
                        {
                            if (ven_log_filters[10].log_level < 0)
                                return 3;
                            CamOsPrintf("[ven-e][%s] fix qp:%d %d %d %d %d\n",ven_log_filters[10].tag_str,iVar8, iVar19,uVar34,uVar32,iVar15);
                            return 3;
                        }
                        if ((pEncOP->rcEnable != 0) || (pEncOP->rcMode != RC_MODE_INVALID))
                        {
                            pEncOP->rcMode = RC_MODE_INVALID;
                            uVar39 = CHANGE_RC_MODEL_FORCE_I;
                            if (3 < uVar10)
                                pEncOP->enable_option = pEncOP->enable_option | 0x716;
                            uVar20 = 0;
                            pEncOP->rcEnable = 0;
                            if (uVar39 == 0)
                                uVar20 = *(u32 *)((int)hInst + 0x188);
                            *(u32 *)((int)hInst + 0x188) = uVar20;
                        }
                        if ((((pEncOP->EncStdParam).waveParam.intraPeriod != iVar15) || ((pEncOP->EncStdParam).waveParam.intraQP != iVar8)) || ((pEncOP->EncStdParam).waveParam.pframeQP != iVar19))
                        {
                            *(int *)((int)hInst + 0x4e4) = iVar15;
                            if (3 < *(u32 *)((int)hInst + 400))
                                pEncOP->enable_option = pEncOP->enable_option | 2;
                            if ((pEncOP->EncStdParam).waveParam.intraPeriod != 0)
                            {
                                (pEncOP->EncStdParam).waveParam.intraPeriod = iVar15;
                                *(u32 *)((int)hInst + 0x188) = 0;
                                if (((pEncOP->EncStdParam).waveParam.useLongTerm != 0) && (*(int *)((int)hInst + 0xf8) == 0))
                                    *(int *)((int)hInst + 0xf0) = (pEncOP->EncStdParam).waveParam.intraPeriod;
                            }
                            (pEncOP->EncStdParam).waveParam.intraQP = iVar8;
                            (pEncOP->EncStdParam).waveParam.pframeQP = iVar19;
                        }
                        bVar1 = false;
                        for (; ((uVar34 | uVar32) & 0xffff0000) != 0; uVar34 = uVar34 >> 1)
                        {
                            uVar32 = uVar32 >> 1;
                            bVar1 = true;
                        }
                        if ((bVar1) && (0 < ven_log_filters[10].log_level))
                            CamOsPrintf("[ven-w][%s] fps changed to %d/%d.\n",ven_log_filters[10].tag_str,uVar34, uVar32);
                        if (uVar32 == 0)
                        {
                            uVar10 = 0;
                        }
                        else
                            uVar10 = (uVar32 - 1) * 0x10000;
                        if (pEncOP->frameRateInfo != (uVar10 | uVar34))
                        {
                            uVar39 = *(u32 *)((int)hInst + 400);
                            pEncOP->frameRateInfo = uVar10 | uVar34;
                            if (3 < uVar39)
                                pEncOP->enable_option = pEncOP->enable_option | 4;
                            uVar10 = ((u32)(uVar34 * 1000) / (u32)(uVar32));
                            (pEncOP->EncStdParam).waveParam.timeScale = uVar10;
                            uVar20 = 0;
                            if (CHANGE_RC_MODEL_FORCE_I == 0)
                                uVar20 = *(u32 *)((int)hInst + 0x188);
                            *(u32 *)((int)hInst + 0x188) = uVar20;
                        }
                        if (*(int *)((int)hInst + 0x20) != 0)
                        {
                            if (-1 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-e][%s] CQP not support roi\n",ven_log_filters[10].tag_str);
                            *(u32 *)((int)hInst + 0x20) = 0;
                            memset((void *)((int)hInst + 0x26),0,0xc0);
                            *(u32 *)((int)hInst + 0x268) = 0;
                            *(u32 *)((int)hInst + 0x27c) = 0;
                        }
                        if (*(int *)((int)hInst + 0xe8) != 0)
                        {
                            if (-1 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-e][%s] CQP not support BGFps\n",ven_log_filters[10].tag_str);
                            *(u32 *)((int)hInst + 0xe8) = 0;
                            *(u32 *)((int)hInst + 0xec) = 0;
                        }
                        goto LAB_00065096;
                    }
                    iVar15 = *(int *)((int)pstParam + 0xc);
                    uVar34 = *(u32 *)((int)pstParam + 0x14);
                    uVar32 = *(u32 *)((int)pstParam + 0x18);
                    uVar41 = *(u32 *)((int)pstParam + 0x1c);
                    uVar39 = *(u32 *)((int)pstParam + 0x20);
                    uVar10 = *(u32 *)((int)pstParam + 0x24);
                    if ((((0xfffe < iVar15 - 1U) || (uVar41 == 0)) || (uVar32 == 0)) || (uVar34 == 0))
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] Avbr invalid Gop=%d u32MaxBitRate=%d u32SrcFrmRateDen=%d u32SrcFrmRateNum=%d\n" ,ven_log_filters[10].tag_str,iVar15,uVar41,uVar32,uVar34);
                        return 3;
                    }
                    if (((0x24 < uVar10 - 0xc) || (0x24 < uVar39 - 0xc)) || (uVar39 < uVar10))
                    {
                        if (0 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-w][%s] Avbr invalid QP set. u32MaxQp=%d u32MinQp=%d. QP range=[%d %d]\n" ,ven_log_filters[10].tag_str,uVar39,uVar10,0xc,0x30);
                        if (uVar10 < 0xc)
                            uVar10 = 0xc;
                        if (0x2f < uVar39)
                            uVar39 = 0x30;
                    }
                    if ((pEncOP->rcEnable != 1) || (pEncOP->rcMode != RC_MODE_AVBR))
                    {
                        if (3 < *(u32 *)((int)hInst + 400))
                            pEncOP->enable_option = pEncOP->enable_option | 0x716;
                        pEncOP->rcEnable = 1;
                        pEncOP->rcMode = RC_MODE_AVBR;
                        if (CHANGE_RC_MODEL_FORCE_I == 0)
                        {
                            uVar20 = *(u32 *)((int)hInst + 0x188);
                        }
                        else
                            uVar20 = 0;
                        *(u32 *)((int)hInst + 0x188) = uVar20;
                    }
                    if (((pEncOP->EncStdParam).waveParam.intraPeriod != iVar15) && (*(int *)((int)hInst + 0x4e4) = iVar15, (pEncOP->EncStdParam).waveParam.intraPeriod != 0))
                    {
                        uVar14 = *(u32 *)((int)hInst + 400);
                        (pEncOP->EncStdParam).waveParam.intraPeriod = iVar15;
                        if (3 < uVar14)
                            pEncOP->enable_option = pEncOP->enable_option | 2;
                        *(u32 *)((int)hInst + 0x188) = 0;
                        if (((pEncOP->EncStdParam).waveParam.useLongTerm != 0) && (*(int *)((int)hInst + 0xf8) == 0))
                            *(int *)((int)hInst + 0xf0) = (pEncOP->EncStdParam).waveParam.intraPeriod;
                    }
                    if ((pEncOP->bitrateChangePosition - 5U < 0x60) && (pEncOP->bitRate != uVar41))
                    {
                        uVar14 = *(u32 *)((int)hInst + 400);
                        pEncOP->bitRate = uVar41;
                        if (3 < uVar14)
                            pEncOP->enable_option = pEncOP->enable_option | 0x100;
                        if (CHANGE_RC_MODEL_FORCE_I == 0)
                        {
                            uVar20 = *(u32 *)((int)hInst + 0x188);
                        }
                        else
                            uVar20 = 0;
                        *(u32 *)((int)hInst + 0x188) = uVar20;
                    }
                    bVar1 = false;
                    for (; ((uVar34 | uVar32) & 0xffff0000) != 0; uVar34 = uVar34 >> 1)
                    {
                        uVar32 = uVar32 >> 1;
                        bVar1 = true;
                    }
                }
                uVar20 = 0;
                if ((bVar1) && (0 < ven_log_filters[10].log_level))
                    CamOsPrintf("[ven-w][%s] fps changed to %d/%d.\n",ven_log_filters[10].tag_str,uVar34,uVar32) ;
                uVar41 = 0;
                if (uVar32 != 0)
                    uVar41 = (uVar32 - 1) * 0x10000;
                if (pEncOP->frameRateInfo != (uVar41 | uVar34))
                {
                    uVar32 = *(u32 *)((int)hInst + 400);
                    pEncOP->frameRateInfo = uVar41 | uVar34;
                    if (3 < uVar32)
                        pEncOP->enable_option = pEncOP->enable_option | 4;
                    if (CHANGE_RC_MODEL_FORCE_I == 0)
                    {
                        uVar21 = *(u32 *)((int)hInst + 0x188);
                    }
                    else
                        uVar21 = 0;
                    *(u32 *)((int)hInst + 0x188) = uVar21;
                }
                if ((pEncOP->EncStdParam).waveParam.maxQpP != uVar39)
                {
                    uVar32 = *(u32 *)((int)hInst + 400);
                    (pEncOP->EncStdParam).waveParam.maxQpB = uVar39;
                    (pEncOP->EncStdParam).waveParam.maxQpP = uVar39;
                    (pEncOP->EncStdParam).waveParam.maxQpI = uVar39;
                    if (3 < uVar32)
                        pEncOP->enable_option = pEncOP->enable_option | 0x400;
                }
                if ((pEncOP->EncStdParam).waveParam.minQpP != uVar10)
                {
                    uVar32 = *(u32 *)((int)hInst + 400);
                    (pEncOP->EncStdParam).waveParam.minQpB = uVar10;
                    (pEncOP->EncStdParam).waveParam.minQpP = uVar10;
                    (pEncOP->EncStdParam).waveParam.minQpI = uVar10;
                    if (3 < uVar32)
                        pEncOP->enable_option = pEncOP->enable_option | 0x400;
                }
                uVar10 = (u32)pEncOP->frameRateInfoV2.frameRateInfoDen;
                iVar15 = (pEncOP->EncStdParam).waveParam.intraPeriod;
                uVar32 = (u32)pEncOP->frameRateInfoV2.frameRateInfoNum;
                iVar15 = ((int)((uVar10 * iVar15 + iVar15) * 1000) / (int)(uVar32));
                iVar8 = ((int)((uVar10 + 1) * 5000) / (int)(uVar32));
                iVar15 = iClip3(iVar8,25000,iVar15);
                if (iVar15 != pEncOP->vbvBufferSize)
                {
                    uVar10 = *(u32 *)((int)hInst + 400);
                    pEncOP->vbvBufferSize = iVar15;
                    if (3 < uVar10)
                        pEncOP->enable_option = pEncOP->enable_option | 0x200;
                    if (CHANGE_RC_MODEL_FORCE_I == 0)
                        uVar20 = *(u32 *)((int)hInst + 0x188);
                    *(u32 *)((int)hInst + 0x188) = uVar20;
                }
            }
        LAB_00065096:
            uVar35 = ((int)((u32)pEncOP->frameRateInfoV2.frameRateInfoNum) / (int)(pEncOP->frameRateInfoV2.frameRateInfoDen + 1));
            if (pEncOP->u32RealtimeFps == uVar35)
            {
                if (uVar35 == 0)
                {
                LAB_00065738:
                    if ((((EncOpenInfo *)*(int *)((int)hInst + 8))->subFrameSyncEnable != 0) && (0 < ven_log_filters[10].log_level) )
                        CamOsPrintf("[ven-w][%s] realtime fps changed to %d.\n",ven_log_filters[10].tag_str,uVar35 );
                    goto LAB_00065756;
                }
            }
            else
            {
                if ((int)uVar35 < 3)
                    goto LAB_00065738;
            LAB_00065756:
                if (3 < *(u32 *)((int)hInst + 400))
                    pEncOP->enable_option = pEncOP->enable_option | 0x80;
                if (uVar35 == 0)
                    uVar35 = 1;
                pEncOP->u32RealtimeFps = uVar35;
            }
            uVar10 = *(u32 *)(*(int *)((int)hInst + 8) + 0x20);
            iVar15 = *(int *)(*(int *)((int)hInst + 8) + 8);
            uVar32 = uVar10 & 0xff;
            uVar10 = uVar10 >> 0x10;
            if (iVar15 == 0)
            {
                if (*(int *)((int)hInst + 0x9a4) == 0)
                    goto LAB_00065108;
                uVar34 = *(u32 *)((int)hInst + 0x9ac);
                if ((uVar34 != 0) && (uVar39 = ((u32)(uVar32 * *(int *)((int)hInst + 0x9a8) * 2) / (u32)(uVar10 + 1)), uVar34 == uVar39))
                    goto LAB_00065108;
                iVar15 = 0x7d2;
                *(u32 *)((int)hInst + 0x9a8) = 0x3e9;
            }
            else
            {
                if ((iVar15 != 0xc) || (*(int *)((int)hInst + 0x9a4) == 0))
                    goto LAB_00065108;
                uVar34 = *(u32 *)((int)hInst + 0x9ac);
                if ((uVar34 != 0) && (uVar39 = ((u32)(uVar32 * *(int *)((int)hInst + 0x9a8)) / (u32)(uVar10 + 1)), uVar34 == uVar39 ))
                    goto LAB_00065108;
                iVar15 = 0x3e9;
                *(u32 *)((int)hInst + 0x9a8) = 0x3e9;
            }
            uVar10 = ((u32)(uVar32 * iVar15) / (u32)(uVar10 + 1));
            *(u32 *)((int)hInst + 0x9ac) = uVar10;
            if (pEncOP->enable_option << 0x1d < 0)
                copyVuiInfo(hInst);
        LAB_00065108:
            MVar4 = _VencSpecForceDisable(hInst);
            if (MVar4 == 0)
                return 0;
            return 8;
        case 0x8001000b:
        code_r0x000657aa:
            if ((*(int *)pstParam == 0x34) && (*(int *)((int)pstParam + 4) == 1))
            {
                iVar15 = *(int *)((int)pstParam + 8);
                if ((iVar15 == 1) || (iVar15 == 4))
                {
                    if (pEncOP->rcEnable == 0)
                    {
                        if (ven_log_filters[10].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] bit rate control is closed now when set rc_advance for cbr, please open it first\n" ,ven_log_filters[10].tag_str);
                        return 3;
                    }
                    if ((iVar15 == 1) || (iVar15 == 4))
                    {
                        cStack_1d8 = (s8)*(u32 *)((int)pstParam + 0x14);
                        uStack_1e0 = *(u32 *)((int)pstParam + 0x20);
                        uStack_1dc = *(u32 *)((int)pstParam + 0x24);
                        uVar10 = *(u32 *)((int)pstParam + 0x28);
                        uVar32 = *(u32 *)((int)pstParam + 0x10);
                        uVar34 = *(u32 *)((int)pstParam + 0xc);
                        uVar39 = *(u32 *)((int)pstParam + 0x18);
                        uVar41 = *(u32 *)((int)pstParam + 0x1c);
                    }
                    else
                    {
                        uVar10 = 0;
                        uStack_1e0 = 0;
                        uStack_1dc = 0;
                        cStack_1d8 = 0;
                        uVar32 = uVar10;
                        uVar34 = uVar10;
                        uVar39 = uVar10;
                        uVar41 = uVar10;
                    }
                    if (((((0x24 < uVar32 - 0xc) || (0x24 < uVar34 - 0xc)) || (uVar34 < uVar32)) || ((0x24 < uVar41 - 0xc || (0x24 < uVar39 - 0xc)))) || (uVar39 < uVar41))
                    {
                        if (0 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-w][%s] Cbr invalid QP set. u32MaxQp=%d u32MinQp=%d. u32MaxIQp=%d. u32MinIQp=%d. QP range=[%d %d]\n" ,ven_log_filters[10].tag_str,uVar34,uVar32,uVar39,uVar41,0xc,0x30);
                        if (uVar32 < 0xc)
                            uVar32 = 0xc;
                        if (0x2f < uVar34)
                            uVar34 = 0x30;
                        if (uVar41 < 0xc)
                            uVar41 = 0xc;
                        if (0x2f < uVar39)
                            uVar39 = 0x30;
                    }
                    if ((0xfffffff < uStack_1dc) || (0xfffffff < uVar10))
                    {
                        if (0 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-w][%s] Cbr invalid Max I/P frame size set. u32MaxISize = %d. u32MaxPSize=%d. max frame size range =[%d %d]\n" ,ven_log_filters[10].tag_str,uStack_1dc,uVar10,0,0xfffffff);
                        if (0xffffffe < uStack_1dc)
                            uStack_1dc = 0xfffffff;
                        if (0xffffffe < uVar10)
                            uVar10 = 0xfffffff;
                    }
                    if (0x100 < uStack_1e0)
                    {
                        if (0 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-w][%s] Cbr invalid u32MaxIPProp %d, must< %d\n", ven_log_filters[10].tag_str, uStack_1e0, 0x100);
                        uStack_1e0 = 0x100;
                    }
                    if ((3 < GRADIENT_MODEL_LEVEL) && (0 < ven_log_filters[10].log_level))
                        CamOsPrintf("[ven-w][%s] Cbr invalid parameters:GRADIENT_MODEL_LEVEL :%d\n", ven_log_filters[10].tag_str, GRADIENT_MODEL_LEVEL);
                    if (pEncOP->u32MaxIFrmSize != uStack_1dc)
                    {
                        if (3 < *(u32 *)((int)hInst + 400))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        pEncOP->u32MaxIFrmSize = uStack_1dc;
                    }
                    if ((pEncOP->u32MaxPFrmSize != uVar10) && (uVar14 = *(u32 *)((int)hInst + 400), pEncOP->u32MaxPFrmSize = uVar10, 3 < uVar14))
                        pEncOP->enable_option = pEncOP->enable_option | 0x10;
                    if (pEncOP->u32MaxIPProp != uStack_1e0)
                    {
                        if (3 < *(u32 *)((int)hInst + 400))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        pEncOP->u32MaxIPProp = uStack_1e0;
                    }
                    if (((((pEncOP->EncStdParam).waveParam.maxQpI != uVar39) || ((pEncOP->EncStdParam).waveParam.minQpI != uVar41)) || ((pEncOP->EncStdParam).waveParam.maxQpP != uVar34)) || ((pEncOP->EncStdParam).waveParam.minQpP != uVar32))
                    {
                        (pEncOP->EncStdParam).waveParam.minQpI = uVar41;
                        (pEncOP->EncStdParam).waveParam.maxQpI = uVar39;
                        (pEncOP->EncStdParam).waveParam.minQpP = uVar32;
                        (pEncOP->EncStdParam).waveParam.maxQpP = uVar34;
                        (pEncOP->EncStdParam).waveParam.minQpB = uVar32;
                        (pEncOP->EncStdParam).waveParam.maxQpB = uVar34;
                        if (3 < *(u32 *)((int)hInst + 400))
                            pEncOP->enable_option = pEncOP->enable_option | 0x400;
                    }
                    if ((pEncOP->s8IQpDelta != cStack_1d8) && (pEncOP->s8IQpDelta = cStack_1d8, 3 < *(u32 *)((int)hInst + 400)))
                        pEncOP->enable_option = pEncOP->enable_option | 0x10;
                    uVar10 = GRADIENT_MODEL_LEVEL;
                    if (pEncOP->u8GradientLevel != GRADIENT_MODEL_LEVEL)
                    {
                        if (3 < *(u32 *)((int)hInst + 400))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        uVar10 = iClip3(0,3,uVar10);
                        pEncOP->u8GradientLevel = (uint8)uVar10;
                        if (3 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-d][%s] GradientLevel=%d.\n",ven_log_filters[10].tag_str,uVar10 & 0xff) ;
                    }
                }
                else
                {
                    if ((iVar15 == 2) || (iVar15 == 5))
                    {
                        uVar20 = *(u32 *)((int)pstParam + 0xc);
                        iVar15 = *(int *)((int)pstParam + 0x10);
                        uVar34 = *(u32 *)((int)pstParam + 0x14);
                        uVar35 = *(u32 *)((int)pstParam + 0x18);
                        uVar39 = *(u32 *)((int)pstParam + 0x1c);
                        uVar32 = *(u32 *)((int)pstParam + 0x20);
                        uVar10 = *(u32 *)((int)pstParam + 0x24);
                        if (0x5f < iVar15 - 5U)
                        {
                            if (ven_log_filters[10].log_level < 0)
                                return 3;
                            CamOsPrintf("[ven-e][%s] Vbr invalid parameters:s32IPQPDelta=%d, s32ChangePos=%d[5,100],u32MaxIPProp=%d,u32MaxIQP=%d,u32MinIQP=%d,u32MaxISize=%d,u32MaxPSize=%d\n" ,ven_log_filters[10].tag_str,uVar20,iVar15,uVar35,uVar39,uVar34,uVar32, uVar10);
                            return 3;
                        }
                        if (((0x24 < uVar34 - 0xc) || (0x24 < uVar39 - 0xc)) || (uVar39 < uVar34))
                        {
                            if (0 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-w][%s] Vbr invalid QP set. u32MaxIQP=%d. u32MinIQP=%d. QP range =[%d %d]\n" ,ven_log_filters[10].tag_str,uVar39,uVar34,0xc,0x30);
                            if (uVar34 < 0xc)
                                uVar34 = 0xc;
                            if (0x2f < uVar39)
                                uVar39 = 0x30;
                        }
                        if ((0xfffffff < uVar32) || (0xfffffff < uVar10))
                        {
                            if (0 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-w][%s] Vbr invalid Max I/P frame size set. u32MaxISize = %d. u32MaxPSize=%d. max frame size range =[%d %d]\n" ,ven_log_filters[10].tag_str,uVar32,uVar10,0,0xfffffff);
                            if (0xffffffe < uVar32)
                                uVar32 = 0xfffffff;
                            if (0xffffffe < uVar10)
                                uVar10 = 0xfffffff;
                        }
                        if (0x100 < uVar35)
                        {
                            if (0 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-w][%s] Vbr invalid u32MaxIPProp %d, must< %d\n", ven_log_filters[10].tag_str,uVar35,0x100);
                            uVar35 = 0x100;
                        }
                        if ((3 < GRADIENT_MODEL_LEVEL) && (0 < ven_log_filters[10].log_level))
                            CamOsPrintf("[ven-w][%s] Vbr invalid parameters:GRADIENT_MODEL_LEVEL :%d\n", ven_log_filters[10].tag_str, GRADIENT_MODEL_LEVEL);
                        if ((pEncOP->u32MaxIFrmSize != uVar32) && (uVar41 = *(u32 *)((int)hInst + 400), pEncOP->u32MaxIFrmSize = uVar32, 3 < uVar41))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        if ((pEncOP->u32MaxPFrmSize != uVar10) && (uVar32 = *(u32 *)((int)hInst + 400), pEncOP->u32MaxPFrmSize = uVar10, 3 < uVar32))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        if ((pEncOP->u32MaxIPProp != uVar35) && (uVar10 = *(u32 *)((int)hInst + 400), pEncOP->u32MaxIPProp = uVar35, 3 < uVar10))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        if (pEncOP->bitrateChangePosition != iVar15)
                        {
                            uVar10 = *(u32 *)((int)hInst + 400);
                            pEncOP->bitrateChangePosition = iVar15;
                            if (3 < uVar10)
                                pEncOP->enable_option = pEncOP->enable_option | 0x10;
                            if (CHANGE_RC_MODEL_FORCE_I == 0)
                            {
                                uVar21 = *(u32 *)((int)hInst + 0x188);
                            }
                            else
                                uVar21 = 0;
                            *(u32 *)((int)hInst + 0x188) = uVar21;
                            if (3 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-d][%s] pstOpenPara->bitRate=%d pstOpenPara->bitrateChangePosition=%d.\n" ,ven_log_filters[10].tag_str,pEncOP->bitRate,pEncOP->bitrateChangePosition );
                        }
                        if (((pEncOP->EncStdParam).waveParam.maxQpI != uVar39) && (uVar10 = *(u32 *)((int)hInst + 400), (pEncOP->EncStdParam).waveParam.maxQpI = uVar39, 3 < uVar10))
                            pEncOP->enable_option = pEncOP->enable_option | 0x400;
                        if (((pEncOP->EncStdParam).waveParam.minQpI != uVar34) && (uVar10 = *(u32 *)((int)hInst + 400), (pEncOP->EncStdParam).waveParam.minQpI = uVar34, 3 < uVar10))
                            pEncOP->enable_option = pEncOP->enable_option | 0x400;
                        *(u8 *)((char *)&uStack_1e0 + 0) = (s8)uVar20;
                        if ((pEncOP->s8IQpDelta != (s8)uStack_1e0) && (pEncOP->s8IQpDelta = (s8)uStack_1e0, 3 < *(u32 *)((int)hInst + 400)))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        uVar10 = GRADIENT_MODEL_LEVEL;
                        if (pEncOP->u8GradientLevel == GRADIENT_MODEL_LEVEL)
                            return 0;
                        if (3 < *(u32 *)((int)hInst + 400))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        uVar10 = iClip3(0,3,uVar10);
                        pEncOP->u8GradientLevel = (uint8)uVar10;
                        if (ven_log_filters[10].log_level < 4)
                            return 0;
                        CamOsPrintf("[ven-d][%s] %s,%d GradientLevel=%d.\n",ven_log_filters[10].tag_str, __FUNCTION__,0xe7f,uVar10 & 0xff);
                        return 0;
                    }
                    if ((iVar15 == 3) || (iVar15 == 6))
                    {
                        uVar20 = *(u32 *)((int)pstParam + 0xc);
                        iVar15 = *(int *)((int)pstParam + 0x10);
                        uVar10 = *(u32 *)((int)pstParam + 0x24);
                        uVar35 = *(uint32 *)((int)pstParam + 0x28);
                        uVar39 = *(u32 *)((int)pstParam + 0x14);
                        uVar36 = *(u32 *)((int)pstParam + 0x18);
                        uVar41 = *(u32 *)((int)pstParam + 0x1c);
                        uVar32 = *(u32 *)((int)pstParam + 0x20);
                        uVar34 = *(u32 *)((int)pstParam + 0x30);
                        if (0x5f < iVar15 - 5U)
                        {
                            if (ven_log_filters[10].log_level < 0)
                                return 3;
                            CamOsPrintf("[ven-e][%s] Avbr invalid parameters:s32IPQPDelta=%d, s32ChangePos=%d[5,100],u32MaxIPProp=%d,u32MaxIQP=%d,u32MinIQP=%d,u32MaxISize=%d,u32MaxPSize=%d\n" ,ven_log_filters[10].tag_str,uVar20,iVar15,uVar36,uVar41,uVar39,uVar32, uVar10);
                            return 3;
                        }
                        if (((0x24 < uVar39 - 0xc) || (0x24 < uVar41 - 0xc)) || (uVar41 < uVar39))
                        {
                            if (0 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-w][%s] Avbr invalid QP set. u32MaxIQP=%d. u32MinIQP=%d. QP range =[%d %d]\n" ,ven_log_filters[10].tag_str,uVar41,uVar39,0xc,0x30);
                            if (uVar39 < 0xc)
                                uVar39 = 0xc;
                            if (0x2f < uVar41)
                                uVar41 = 0x30;
                        }
                        if ((0xfffffff < uVar32) || (0xfffffff < uVar10))
                        {
                            if (0 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-w][%s] Avbr invalid Max I/P frame size set. u32MaxISize = %d. u32MaxPSize=%d. max frame size range =[%d %d]\n" ,ven_log_filters[10].tag_str,uVar32,uVar10,0,0xfffffff);
                            if (0xffffffe < uVar32)
                                uVar32 = 0xfffffff;
                            if (0xffffffe < uVar10)
                                uVar10 = 0xfffffff;
                        }
                        if (0x100 < uVar36)
                        {
                            if (0 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-w][%s] Avbr invalid u32MaxIPProp %d, must< %d\n", ven_log_filters[10].tag_str,uVar36,0x100);
                            uVar36 = 0x100;
                        }
                        if (0x5f < uVar35 - 5)
                        {
                            if (ven_log_filters[10].log_level < 0)
                                return 3;
                            CamOsPrintf("[ven-e][%s] Avbr invalid parameters:s32IPQPDelta=%d, s32ChangePos=%d[5,100],u32MaxIPProp=%d,u32MaxIQP=%d,u32MinIQP=%d,u32MaxISize=%d,u32MaxPSize=%d u32MinStillPercent=%d\n" ,ven_log_filters[10].tag_str,uVar20,iVar15,uVar36,uVar41,uVar39,uVar32, uVar10,uVar35);
                            return 3;
                        }
                        if (100 < uVar34)
                        {
                            if (ven_log_filters[10].log_level < 0)
                                return 3;
                            CamOsPrintf("[ven-e][%s] Avbr invalid parameters:s32IPQPDelta=%d, s32ChangePos=%d[5,100],u32MaxIPProp=%d,u32MaxIQP=%d,u32MinIQP=%d,u32MaxISize=%d,u32MaxPSize=%d u32MotionSensitivity=%d\n" ,ven_log_filters[10].tag_str,uVar20,iVar15,uVar36,uVar41,uVar39,uVar32, uVar10,uVar34);
                            return 3;
                        }
                        if ((4 < AVBR_MOTION_RESPONSE_LEVEL - 1) && (0 < ven_log_filters[10].log_level))
                            CamOsPrintf("[ven-w][%s] Avbr invalid parameters:AVBR_MOTION_RESPONSE_LEVEL:%d\n", ven_log_filters[10].tag_str, AVBR_MOTION_RESPONSE_LEVEL);
                        if ((7 < AVBR_MD_DOWN_SPEED_RATIO) && (0 < ven_log_filters[10].log_level))
                            CamOsPrintf("[ven-w][%s] Avbr invalid parameters:AVBR_MD_DOWN_SPEED_RATIO:%d\n", ven_log_filters[10].tag_str, AVBR_MD_DOWN_SPEED_RATIO);
                        if ((4 < AVBR_STILL_BITRATE_COMPENSATE) && (0 < ven_log_filters[10].log_level))
                            CamOsPrintf("[ven-w][%s] Avbr invalid parameters:AVBR_STILL_BITRATE_COMPENSATE:%d\n", ven_log_filters[10].tag_str, AVBR_STILL_BITRATE_COMPENSATE);
                        if ((3 < GRADIENT_MODEL_LEVEL) && (0 < ven_log_filters[10].log_level))
                            CamOsPrintf("[ven-w][%s] Avbr invalid parameters:GRADIENT_MODEL_LEVEL :%d\n", ven_log_filters[10].tag_str, GRADIENT_MODEL_LEVEL);
                        if ((pEncOP->u32MaxIFrmSize != uVar32) && (uVar14 = *(u32 *)((int)hInst + 400), pEncOP->u32MaxIFrmSize = uVar32, 3 < uVar14))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        if ((pEncOP->u32MaxPFrmSize != uVar10) && (uVar32 = *(u32 *)((int)hInst + 400), pEncOP->u32MaxPFrmSize = uVar10, 3 < uVar32))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        if ((pEncOP->u32MaxIPProp != uVar36) && (uVar10 = *(u32 *)((int)hInst + 400), pEncOP->u32MaxIPProp = uVar36, 3 < uVar10))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        if (pEncOP->bitrateChangePosition != iVar15)
                        {
                            if (3 < *(u32 *)((int)hInst + 400))
                                pEncOP->enable_option = pEncOP->enable_option | 0x10;
                            pEncOP->bitrateChangePosition = iVar15;
                            if (CHANGE_RC_MODEL_FORCE_I == 0)
                            {
                                uVar21 = *(u32 *)((int)hInst + 0x188);
                            }
                            else
                                uVar21 = 0;
                            *(u32 *)((int)hInst + 0x188) = uVar21;
                            if (3 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-d][%s] pstOpenPara->bitRate=%d pstOpenPara->bitrateChangePosition=%d.\n" ,ven_log_filters[10].tag_str,pEncOP->bitRate,pEncOP->bitrateChangePosition );
                        }
                        if (pEncOP->u32MinStillPercent != uVar35)
                        {
                            if (3 < *(u32 *)((int)hInst + 400))
                                pEncOP->enable_option = pEncOP->enable_option | 0x10;
                            pEncOP->u32MinStillPercent = uVar35;
                            if (3 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-d][%s] pstOpenPara->bitRate=%d pstOpenPara->u32MinStillPercent=%d.\n" ,ven_log_filters[10].tag_str,pEncOP->bitRate,uVar35);
                        }
                        if (pEncOP->u32MotionSensitivity != uVar34)
                        {
                            if (3 < *(u32 *)((int)hInst + 400))
                                pEncOP->enable_option = pEncOP->enable_option | 0x400;
                            pEncOP->u32MotionSensitivity = uVar34;
                            if (3 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-d][%s] pstOpenPara->bitRate=%d pstOpenPara->u32MotionSensitivity=%d.\n" ,ven_log_filters[10].tag_str,pEncOP->bitRate,uVar34);
                        }
                        uVar10 = AVBR_MOTION_RESPONSE_LEVEL;
                        if (((pEncOP->u8MotionResponseLevel != AVBR_MOTION_RESPONSE_LEVEL) || (pEncOP->u8MdDownSpeedRatio != AVBR_MD_DOWN_SPEED_RATIO)) || (pEncOP->u8StillBitrateCompensate != AVBR_STILL_BITRATE_COMPENSATE))
                        {
                            if (3 < *(u32 *)((int)hInst + 400))
                                pEncOP->enable_option = pEncOP->enable_option | 0x400;
                            iVar15 = iClip3(1,5,uVar10);
                            pEncOP->u8MotionResponseLevel = (uint8)iVar15;
                            iVar15 = iClip3(0,7,AVBR_MD_DOWN_SPEED_RATIO);
                            pEncOP->u8MdDownSpeedRatio = (uint8)iVar15;
                            uVar10 = iClip3(0,4,AVBR_STILL_BITRATE_COMPENSATE);
                            pEncOP->u8StillBitrateCompensate = (uint8)uVar10;
                            if (3 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-d][%s] MotionResponseLevel=%d MdDownSpeedRatio=%d StillBitrateCompensate=%d.\n" ,ven_log_filters[10].tag_str,pEncOP->u8MotionResponseLevel, pEncOP->u8MdDownSpeedRatio,uVar10 & 0xff);
                        }
                        if (((pEncOP->EncStdParam).waveParam.maxQpI != uVar41) && (uVar10 = *(u32 *)((int)hInst + 400), (pEncOP->EncStdParam).waveParam.maxQpI = uVar41, 3 < uVar10))
                            pEncOP->enable_option = pEncOP->enable_option | 0x400;
                        if (((pEncOP->EncStdParam).waveParam.minQpI != uVar39) && (uVar10 = *(u32 *)((int)hInst + 400), (pEncOP->EncStdParam).waveParam.minQpI = uVar39, 3 < uVar10))
                            pEncOP->enable_option = pEncOP->enable_option | 0x400;
                        *(u8 *)((char *)&pVStack_1d4 + 0) = (s8)uVar20;
                        if ((pEncOP->s8IQpDelta != (s8)pVStack_1d4) && (pEncOP->s8IQpDelta = (s8)pVStack_1d4, 3 < *(u32 *)((int)hInst + 400)))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        uVar10 = GRADIENT_MODEL_LEVEL;
                        if (pEncOP->u8GradientLevel == GRADIENT_MODEL_LEVEL)
                            return 0;
                        if (3 < *(u32 *)((int)hInst + 400))
                            pEncOP->enable_option = pEncOP->enable_option | 0x10;
                        uVar10 = iClip3(0,3,uVar10);
                        pEncOP->u8GradientLevel = (uint8)uVar10;
                        if (ven_log_filters[10].log_level < 4)
                            return 0;
                        CamOsPrintf("[ven-d][%s] %s,%d GradientLevel=%d.\n",ven_log_filters[10].tag_str, __FUNCTION__,0xf27,uVar10 & 0xff);
                        return 0;
                    }
                }
                if (*(int *)((int)pstParam + 8) == 2)
                    return 0;
                if (*(int *)((int)pstParam + 8) == 5)
                    return 0;
                pEncOP->bitrateChangePosition = 0x50;
                return 0;
            }
            if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x34, *(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            break;
        case 0x8001000c:
        code_r0x0006616e:
            allocInstCommonInfo(hInst,pEncOP->bitstreamFormat);
            if ((*(int *)pstParam == 0x10) && (*(int *)((int)pstParam + 4) == 1))
            {
                if (*(short *)((int)hInst + 0x120) < 1)
                {
                    iVar15 = *(int *)((int)pstParam + 0xc);
                    if ((iVar15 - 1U < 0x400) && (*(void **)((int)pstParam + 8) != NULL))
                    {
                        iVar15 = _PutUserData(hInst,*(void **)((int)pstParam + 8),iVar15,eType);
                        if (iVar15 == 0)
                            return 0;
                        if (ven_log_filters[10].log_level < 0)
                            return 0;
                        CamOsPrintf("[ven-e][%s] _PutUserData error.\n",ven_log_filters[10].tag_str);
                        return 0;
                    }
                    if (-1 < ven_log_filters[10].log_level)
                    {
                        CamOsPrintf("[ven-e][%s] invalid input buffer:%p len:%d Range[1, 1024]\n", ven_log_filters[10].tag_str,*(u32 *)((int)pstParam + 8),iVar15);
                        return 3;
                    }
                }
                else if (-1 < ven_log_filters[10].log_level)
                {
                    CamOsPrintf("[ven-e][%s] Cnt:%d  overflow max 4\n", ven_log_filters[10].tag_str, *(short *)((int)hInst + 0x120));
                    return 3;
                }
            }
            else if (-1 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x10, *(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            break;
        default:
        LAB_00063a9c:
            if (eType + 0x7ffcffff < 0x21)
                return 0;
            if (ven_log_filters[10].log_level < 1)
                return 8;
            CamOsPrintf("[ven-w][%s] In %s command 0x%x is not support!\n",ven_log_filters[10].tag_str, __FUNCTION__,eType);
            return 8;
        case 0x8001000e:
        code_r0x00066420:
            allocInstCommonInfo(hInst,pEncOP->bitstreamFormat);
            if (*(int *)((int)hInst + 0x170) == 0)
            {
                if (ven_log_filters[10].log_level < 1)
                    return 0;
                CamOsPrintf("[ven-w][%s] %s:%d sei buffer error.\n",ven_log_filters[10].tag_str, __FUNCTION__,0xfb6);
                return 0;
            }
            if (*(int *)((int)hInst + 0x178) == 0)
            {
                if (ven_log_filters[10].log_level < 0)
                    return 0;
                CamOsPrintf("[ven-e][%s] %s:%d phostEncConfig->vbSeiMessageBuf not init.\n", ven_log_filters[10].tag_str,__FUNCTION__,0xfba);
                return 0;
            }
            iVar15 = *(int *)pstParam;
            if (eType == 0x8000000f)
            {
                if ((iVar15 == 0x2c) && (*(int *)((int)pstParam + 4) == 1))
                {
                    if (*(int *)((int)pstParam + 8) == 0)
                    {
                        *(u8 *)((int)hInst + 0xad8) = 1;
                        puVar18 = (u32 *)((int)hInst + 0xadc);
                        puVar23 = (u32 *)((int)pstParam + 0xc);
                        do
                        {
                            puVar22 = puVar23 + 1;
                            *puVar18 = *puVar23;
                            puVar18[4] = puVar23[4];
                            puVar18 = puVar18 + 1;
                            puVar23 = puVar22;
                        } while ((u32 *)((int)pstParam + 0x1c) != puVar22);
                    }
                    else if (*(int *)((int)pstParam + 8) == 1)
                    {
                        *(u8 *)((int)hInst + 0xafc) = 1;
                        *(u32 *)((int)hInst + 0xb00) = *(u32 *)((int)pstParam + 0xc);
                        *(u32 *)((int)hInst + 0xb04) = *(u32 *)((int)pstParam + 0x10);
                        *(u32 *)((int)hInst + 0xb08) = 0;
                    }
                    else if (-1 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-e][%s] Unsupport Sei payLoad Type:%d\n", ven_log_filters[10].tag_str, *(u32 *)((int)pstParam + 0x8));
                    copySeiInfo(hInst,*(MHAL_VENC_SEI_TYPE_e *)((int)pstParam + 8));
                    return 0;
                }
                if (ven_log_filters[10].log_level < 0)
                    return 3;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,iVar15,0x2c,*(u32 *)((int)pstParam + 4),1);
                return 3;
            }
            if ((iVar15 == 0x60) && (*(int *)((int)pstParam + 4) == 1))
            {
                if (*(int *)((int)pstParam + 8) == 0)
                {
                    *(u8 *)((int)hInst + 0xad8) = 1;
                    *(u8 *)((int)hInst + 0xad9) = *(u8 *)((int)pstParam + 0xc);
                    *(u32 *)((int)hInst + 0xadc) = *(u32 *)((int)pstParam + 0x10);
                    *(u32 *)((int)hInst + 0xae0) = *(u32 *)((int)pstParam + 0x14);
                    *(u8 *)((int)hInst + 0xae4) = *(u8 *)((int)pstParam + 0x18);
                    *(u32 *)((int)hInst + 0xae8) = *(u32 *)((int)pstParam + 0x1c);
                    puVar18 = (u32 *)((int)hInst + 0xaec);
                    puVar23 = (u32 *)((int)pstParam + 0x20);
                    do
                    {
                        puVar22 = puVar23 + 1;
                        *puVar18 = *puVar23;
                        puVar18[4] = puVar23[4];
                        puVar18[8] = puVar23[8];
                        puVar18[0xc] = puVar23[0xc];
                        puVar18 = puVar18 + 1;
                        puVar23 = puVar22;
                    } while ((u32 *)((int)pstParam + 0x30) != puVar22);
                }
                else if (*(int *)((int)pstParam + 8) == 1)
                {
                    *(u32 *)((int)hInst + 0xb70) = 1;
                    *(u32 *)((int)hInst + 0xb74) = *(u32 *)((int)pstParam + 0xc);
                    *(u32 *)((int)hInst + 0xb78) = *(u32 *)((int)pstParam + 0x10);
                    *(u32 *)((int)hInst + 0xb7c) = *(u32 *)((int)pstParam + 0x14);
                    *(u32 *)((int)hInst + 0xb80) = *(u32 *)((int)pstParam + 0x18);
                    *(u8 *)((int)hInst + 0xb84) = *(u8 *)((int)pstParam + 0x1c);
                    *(u32 *)((int)hInst + 0xb88) = *(u32 *)((int)pstParam + 0x20);
                    puVar18 = (u32 *)((int)hInst + 0xb8c);
                    puVar23 = (u32 *)((int)pstParam + 0x24);
                    do
                    {
                        puVar22 = puVar23 + 1;
                        *puVar18 = *puVar23;
                        puVar18[4] = puVar23[4];
                        puVar18 = puVar18 + 1;
                        puVar23 = puVar22;
                    } while ((u32 *)((int)pstParam + 0x34) != puVar22);
                }
                else if (-1 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-e][%s] Unsupport Sei payLoad Type:%d\n", ven_log_filters[10].tag_str, *(u32 *)((int)pstParam + 0x8));
                copySeiInfo(hInst,*(MHAL_VENC_SEI_TYPE_e *)((int)pstParam + 8));
                return 0;
            }
            if (ven_log_filters[10].log_level < 0)
                return 3;
            CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,iVar15,0x60,*(u32 *)((int)pstParam + 4),1);
            return 3;
    }
    return 3;
LAB_000673d8:
    if ((int)uVar32 <= (int)uVar39)
        goto code_r0x000673de;
    *(u32 *)((int)pVVar37 + 0x494) = (iVar38 + 0xf + iVar16 & 0xfffffff0U) * uVar34 * 3 >> 1;
    if (((EncOpenInfo *)iVar5)->inPlaceBufferMode == 0)
    {
    LAB_00063fe6:
        ((EncOpenInfo *)iVar33)->reservedBufSize = 0;
    }
    else
    {
        uVar41 = (u32)((EncOpenInfo *)*(int *)((int)hInst + 8))->picWidth;
        uVar10 = -uVar41;
        uVar41 = uVar41 & 0x1f;
        if (-1 < (int)uVar10)
            uVar41 = -(uVar10 & 0x1f);
        if (0xf < uVar41 - 1)
            goto LAB_00063fe6;
        ((EncOpenInfo *)iVar33)->reservedBufSize = iVar44;
        *(int *)((int)pVVar37 + 0x494) = *(int *)((int)pVVar37 + 0x494) + iVar44;
    }
    uVar10 = uVar39;
    CamOsSnprintf(szBufName,0x20,"%s_%d_%d","venc_rec",*(u8 *)((int)hInst + 0x4fd),uVar39);
    iVar17 = codec3_allocate_dma_memory (hInst,(unsigned long)((EncOpenInfo *)*(int *)((int)hInst + 8))->coreIdx, (vpuBuffer_t *)((int)pVVar37 + 0x494),szBufName,0);
    if (iVar17 != 0)
    {
        pVStack_1d4 = hInst;
        do
        {
            if (*(int *)((int)pVStack_1d4 + 0x2f0) != 0)
            {
                uVar20 = *(u32 *)((int)pVStack_1d4 + 0x328);
                *(int *)((int)hInst + uVar39 * 0x10 + 0x498) = *(int *)((int)pVStack_1d4 + 0x2f0);
                *(u32 *)((int)hInst + uVar39 * 0x10 + 0x494) = uVar20;
                codec3_free_dma_memory (hInst,(unsigned long)((EncOpenInfo *)*(int *)((int)hInst + 8))->coreIdx, (vpuBuffer_t *)((int)pVVar37 + 0x494));
            }
            pVStack_1d4 = (MHAL_VENC_INST_HANDLE)((int)pVStack_1d4 + 0x54);
        } while ((MHAL_VENC_INST_HANDLE)(uVar32 * 0x54 + (int)hInst) != pVStack_1d4);
        memset(bufArray,0,0x1a4);
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] stReconBuf.size: 0x%x.\n",ven_log_filters[10].tag_str, *(u32 *)((int)hInst + uVar39 * 0x10 + 0x494));
            return 0xc;
        }
        return 0xc;
    }
    pFVar40->bufY = *(PhyAddr *)((int)pVVar37 + 0x498);
    pFVar40->bufCb = 0xffffffff;
    pFVar40->bufCr = 0xffffffff;
    pFVar40->size = *(int *)((int)pVVar37 + 0x494);
    uVar39 = uVar39 + 1;
    pFVar40->updateFbInfo = 1;
    pVVar37 = (MHAL_VENC_INST_HANDLE)((int)pVVar37 + 0x10);
    pFVar40 = pFVar40 + 1;
    goto LAB_000673d8;
code_r0x000673de:
    uVar39 = iVar24 + 7U & 0xfffffff8;
    iVar38 = piVar29[0x544];
    uVar41 = iVar25 + 7U & 0xfffffff8;
    uVar32 = uVar39;
    uVar34 = uVar41;
    if (iVar38 == 0)
    {
        if (piVar29[0x543] != 0)
        {
        LAB_00064090:
            uVar34 = ((EncOpenInfo *)iVar33)->picWidth + 0x1fU & 0xffffffe0;
            uVar14 = ((EncOpenInfo *)iVar33)->picHeight + 0x1fU & 0xffffffe0;
            uVar32 = uVar14;
            if ((iVar38 != 0x5a) && (iVar38 != 0x10e))
            {
                uVar32 = uVar34;
                uVar34 = uVar14;
            }
        }
    }
    else if ((iVar38 != 0xb4) || (piVar29[0x543] != 3))
        goto LAB_00064090;
    if (*(int *)(iVar30 + 0xc) == 1)
    {
        piVar29[0x575] = 0;
        uVar14 = (uVar32 + 0x3f >> 6) * (uVar34 + 0x3f & 0xffffffc0) * 2;
    LAB_00067430:
        piVar29[0x574] = (iVar26 * uVar14 + 0xfff & 0xfffff000) + 0x1000;
    }
    else if (*(int *)(iVar30 + 0xc) == 3)
    {
        piVar29[0x575] = 0;
        uVar14 = (uVar32 + 0x3f & 0xffffffc0) * (uVar34 + 0x3f & 0xffffffc0) >> 5;
        goto LAB_00067430;
    }
    CamOsSnprintf(szBufName,0x20,"%s_%d","venc_mv",*(u8 *)((int)hInst + 0x4fd));
    iVar38 = codec3_allocate_dma_memory (hInst,*(unsigned long *)(iVar30 + 8),(vpuBuffer_t *)(piVar29 + 0x574),szBufName,0);
    if (iVar38 < 0)
    {
        if (-1 < ven_log_filters[10].log_level)
            CamOsPrintf("[ven-e][%s] alloc %s memory failed\n",ven_log_filters[10].tag_str,"venc_mv");
        piVar29[0x576] = 0;
        piVar29[0x575] = 0;
        piVar29[0x574] = 0;
        piVar29[0x577] = 0;
        return 0xc;
    }
    piVar29[0x57d] = 0;
    uVar10 = uVar41 + 0xf & 0xfffffff0;
    piVar29[0x57c] = (iVar26 * (uVar10 * (uVar39 + 0xff & 0xffffff00) >> 5) + 0xfff & 0xfffff000) + 0x1000;
    CamOsSnprintf(szBufName,0x20,"%s_%d","venc_fbcty",*(u8 *)((int)hInst + 0x4fd));
    iVar38 = codec3_allocate_dma_memory (hInst,*(unsigned long *)(iVar30 + 8),(vpuBuffer_t *)(piVar29 + 0x57c),szBufName,0);
    if (iVar38 < 0)
    {
        if (-1 < ven_log_filters[10].log_level)
            CamOsPrintf("[ven-e][%s] alloc %s memory failed\n",ven_log_filters[10].tag_str,"venc_fbcty");
        piVar29[0x57e] = 0;
        piVar29[0x57d] = 0;
        piVar29[0x57c] = 0;
        piVar29[0x57f] = 0;
        return 0xc;
    }
    piVar29[0x581] = 0;
    pvVar28 = (vpuBuffer_t *)(piVar29 + 0x580);
    pvVar28->size = (iVar26 * (uVar10 * ((uVar39 >> 1) + 0xff & 0xffffff00) >> 5) + 0xfff & 0xfffff000) + 0x1000;
    CamOsSnprintf(szBufName,0x20,"%s_%d","venc_fbctc",*(u8 *)((int)hInst + 0x4fd));
    iVar38 = codec3_allocate_dma_memory(hInst,*(unsigned long *)(iVar30 + 8),pvVar28,szBufName,0);
    if (iVar38 < 0)
    {
        if (-1 < ven_log_filters[10].log_level)
            CamOsPrintf("[ven-e][%s] alloc %s memory failed\n",ven_log_filters[10].tag_str,"venc_fbctc");
        piVar29[0x582] = 0;
        piVar29[0x581] = 0;
        pvVar28->size = 0;
        piVar29[0x583] = 0;
        return 0xc;
    }
    if (*(int *)(iVar33 + 8) == 0)
    {
        uVar32 = (uVar32 >> 2) + 0x1f & 0xffffffe0;
        uVar10 = (uVar34 >> 2) + 3 & 0xfffffffc;
    }
    else
    {
        uVar32 = (uVar32 >> 2) + 0xf & 0xfffffff0;
        uVar10 = (uVar34 >> 2) + 7 & 0xfffffff8;
    }
    piVar29[0x58c] = (iVar26 * uVar32 * uVar10 + 0xfff & 0xfffff000) + 0x1000;
    piVar29[0x58d] = 0;
    CamOsSnprintf(szBufName,0x20,"%s_%d","venc_rdo",*(u8 *)((int)hInst + 0x4fd));
    iVar33 = codec3_allocate_dma_memory (hInst,*(unsigned long *)(iVar30 + 8),(vpuBuffer_t *)(piVar29 + 0x58c),szBufName,0);
    if (iVar33 < 0)
    {
        if (-1 < ven_log_filters[10].log_level)
            CamOsPrintf("[ven-e][%s] alloc %s memory failed\n",ven_log_filters[10].tag_str,"venc_fbctc");
        piVar29[0x58e] = 0;
        piVar29[0x58d] = 0;
        piVar29[0x58c] = 0;
        piVar29[0x58f] = 0;
        return 0xc;
    }
    piVar29[0x594] = piVar29[0x681] * 3 + piVar29[0x682] * 4;
    piVar29[0x595] = 0;
    CamOsSnprintf(szBufName,0x20,"%s_%d","venc_task",*(u8 *)((int)hInst + 0x4fd));
    iVar33 = ven_log_filters[10].log_level;
    if (*(s8 *)((int)hInst + 0xbc0) != 0)
    {
        iVar38 = piVar29[0x568];
        if ((u32)(piVar29[0x594] + iVar38) <= *(u32 *)((int)hInst + 0xbb0))
        {
            piVar29[0x596] = *(int *)((int)hInst + 3000) + iVar38;
            piVar29[0x595] = *(int *)((int)hInst + 0xbb4) + iVar38;
            piVar29[0x597] = iVar38 + *(int *)((int)hInst + 0xbbc);
            *(u8 *)((int)hInst + 0xbc1) = 1;
            if (2 < iVar33)
                CamOsPrintf("[ven-i][%s] %s:%d pEncInfo->vbTask addr=%x, VA=0x%x,size=0x%x.\n", ven_log_filters[10].tag_str,"MHAL_VENC_AllocMemory",0x72f,piVar29[0x595], piVar29[0x597],piVar29[0x594]);
            goto LAB_00064352;
        }
        if (0 < ven_log_filters[10].log_level)
            CamOsPrintf("[ven-w][%s] %s:%d miu protect buffer allocated but is not enough, need modify config of venc3.0 driver!!!!!" ,ven_log_filters[10].tag_str,"MHAL_VENC_AllocMemory",0x733);
    }
    *(u8 *)((int)hInst + 0xbc1) = 0;
    iVar30 = codec3_allocate_dma_memory (hInst,*(unsigned long *)(iVar30 + 8),(vpuBuffer_t *)(piVar29 + 0x594),szBufName,1 );
    if (iVar30 < 0)
    {
        if (-1 < ven_log_filters[10].log_level)
            CamOsPrintf("[ven-e][%s] alloc %s memory failed\n",ven_log_filters[10].tag_str,"venc_task");
        piVar29[0x596] = 0;
        piVar29[0x595] = 0;
        piVar29[0x594] = 0;
        piVar29[0x597] = 0;
        return 0xc;
    }
LAB_00064352:
    puVar18[0x534] = 0;
    RVar6 = VPU_EncRegisterFrameBuffer (hInst,*(EncHandle *)hInst,bufArray,*(int *)((int)hInst + 0x180), iVar15 + 0x1fU & 0xffffffe0,iVar8 + 0xf + iVar19 & 0xfffffff0, COMPRESSED_FRAME_MAP);
    if (RVar6 == RETCODE_SUCCESS)
    {
        *(u32 *)((int)hInst + 400) = 4;
        allocInstCommonInfo(hInst,pEncOP->bitstreamFormat);
        if (((pEncOP->encodeVuiRbsp == 1) && (-1 < pEncOP->enable_option << 0x1a)) && (iVar15 = copyVuiInfo(hInst), iVar15 != 0))
            pEncOP->encodeVuiRbsp = 0;
        *(u32 *)((int)hInst + 400) = 5;
        return 0;
    }
    if (ven_log_filters[10].log_level < 0)
        return 3;
    CamOsPrintf("[ven-e][%s] %s:%d Failed to VPU_EncRegisterFrameBuffer(%d)\n", ven_log_filters[10].tag_str,__FUNCTION__,0xa08,RVar6);
    return 3;
code_r0x000645b2:
    if ((*(int *)pstParam != 0x14) || (*(int *)((int)pstParam + 4) != 1))
    {
        if (ven_log_filters[10].log_level < 0)
            return 3;
        CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str,*(int *)pstParam,0x14,*(u32 *)((int)pstParam + 4) ,1);
        return 3;
    }
    uVar10 = *(u32 *)((int)pstParam + 8);
    if (((u32)g_VencMaxSupportRes.Width < uVar10) || (uVar32 = *(u32 *)((int)pstParam + 0xc), (u32)(g_VencMaxSupportRes.Width * g_VencMaxSupportRes.Height) <= uVar32 * uVar10 && uVar32 * uVar10 - g_VencMaxSupportRes.Width * g_VencMaxSupportRes.Height != 0))
    {
        if (ven_log_filters[10].log_level < 0)
            return 3;
        CamOsPrintf("[ven-e][%s] [%s %d] width(%u) height(%u) out of range\n", ven_log_filters[10].tag_str,__FUNCTION__,0xa57,uVar10, *(u32 *)((int)pstParam + 0xc));
        return 3;
    }
    if ((uVar10 & 7) != 0 || (uVar32 & 1) != 0)
    {
        if (ven_log_filters[10].log_level < 0)
            return 3;
        CamOsPrintf("[ven-e][%s] [%s %d] width(%u) 8 Align height(%u) 2 align\n", ven_log_filters[10].tag_str,__FUNCTION__,0xa5c,uVar10,uVar32);
        return 3;
    }
    if (((uVar10 != *(u32 *)((int)hInst + 0x110)) || (uVar32 != *(u32 *)((int)hInst + 0x114))) || ((*(int *)((int)hInst + 0x108) == 0 && (((*(int *)((int)hInst + 0x10c) == 0 && (pEncOP->picWidth == 0)) && (pEncOP->picHeight == 0))) )))
    {
        *(u32 *)((int)hInst + 0x108) = 0;
        *(u32 *)((int)hInst + 0x10c) = 0;
        pEncOP->picWidth = *(int *)((int)pstParam + 8);
        ((EncOpenInfo *)*(int *)((int)hInst + 8))->picHeight = *(u32 *)((int)pstParam + 0xc);
    }
    iVar15 = *(int *)((int)hInst + 8);
    *(u32 *)((int)hInst + 0x110) = *(u32 *)((int)pstParam + 8);
    *(u32 *)((int)hInst + 0x114) = *(u32 *)((int)pstParam + 0xc);
    if (eType == 0x80000000)
    {
        iVar8 = pEncOP->picWidth + 0xf >> 4;
    }
    else
        iVar8 = pEncOP->picWidth + 0x3f >> 6;
    *(int *)((int)hInst + 0x4f4) = iVar8;
    if (eType == 0x80000000)
    {
        iVar8 = pEncOP->picHeight + 0xf >> 4;
    }
    else
        iVar8 = pEncOP->picHeight + 0x3f >> 6;
    *(int *)((int)hInst + 0x4f8) = iVar8;
    switch (*(u32 *)((int)pstParam + 0x10))
    {
        case 0:
            ((EncOpenInfo *)iVar15)->srcFormat = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->nv21 = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->cbcrInterleave = 1;
            break;
        case 1:
            ((EncOpenInfo *)iVar15)->srcFormat = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->nv21 = 1;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->cbcrInterleave = 1;
            break;
        case 2:
            ((EncOpenInfo *)iVar15)->srcFormat = 1;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->nv21 = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->cbcrInterleave = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->packedFormat = 1;
            goto LAB_00064730;
        case 3:
            ((EncOpenInfo *)iVar15)->srcFormat = 1;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->nv21 = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->cbcrInterleave = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->packedFormat = 2;
            goto LAB_00064730;
        default:
            ((EncOpenInfo *)iVar15)->srcFormat = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->nv21 = 0;
            ((EncOpenInfo *)*(int *)((int)hInst + 8))->cbcrInterleave = 0;
    }
    ((EncOpenInfo *)*(int *)((int)hInst + 8))->packedFormat = 0;
LAB_00064730:
    ((EncOpenInfo *)*(int *)((int)hInst + 8))->sourceEndian = 0;
    ((EncOpenInfo *)*(int *)((int)hInst + 8))->cbcrOrder = 0;
LAB_00064742:
    (pEncOP->EncStdParam).waveParam.confWinTop = 0;
    (pEncOP->EncStdParam).waveParam.confWinLeft = 0;
    iVar15 = ((EncOpenInfo *)*(int *)((int)hInst + 8))->picHeight;
    if (*(int *)(*(int *)((int)hInst + 8) + 8) == 0xc)
    {
        (pEncOP->EncStdParam).waveParam.confWinBot = (iVar15 + 7U & 0xfffffff8) - iVar15;
        iVar15 = ((EncOpenInfo *)*(int *)((int)hInst + 8))->picWidth;
        uVar10 = iVar15 + 7U & 0xfffffff8;
    }
    else
    {
        (pEncOP->EncStdParam).waveParam.confWinBot = (iVar15 + 0xfU & 0xfffffff0) - iVar15;
        iVar15 = ((EncOpenInfo *)*(int *)((int)hInst + 8))->picWidth;
        uVar10 = iVar15 + 0xfU & 0xfffffff0;
    }
    (pEncOP->EncStdParam).waveParam.confWinRight = uVar10 - iVar15;
    MVar4 = _VencSpecForceDisable(hInst);
    if (MVar4 == 0)
        return 0;
    return 8;
}

MS_S32 MHAL_VENC_Wrapper_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    u8 *puVar1;
    u8 *puVar2;
    int iVar4;
    u32 *puVar5;
    u32 uVar6;
    u32 uVar7;
    u32 *puVar8;
    int iVar9;
    u32 *puVar10;
    MS_S32 MVar11;
    int iVar12;
    MHAL_VENC_INST_HANDLE pVVar13;
    MHAL_VENC_IDX MVar14;
    MHAL_VENC_Param_t *pMVar15;
    u8 *puVar3;

    if ((hInst == (MHAL_VENC_INST_HANDLE)0x0) || (iVar12 = *(int *)((int)hInst + 8), iVar12 == 0))
    {
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] [%s %d] ERR inst\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x130f);
            return 6;
        }
        return 6;
    }
    if (*(int *)((int)hInst + 400) == 0)
    {
        if (0 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-w][%s] %s:%d _GetParam state:%d invalid\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1313, 0);
            return 3;
        }
        return 3;
    }
    pVVar13 = hInst;
    MVar14 = eType;
    pMVar15 = pstParam;
    if (0x8001000e < eType)
    {
        switch (eType)
        {
            case 0x80030007:
                iVar4 = *(int *)pstParam;
                if ((iVar4 != 0xc) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level >= 0)
                    {
                        hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                        uVar7 = 0xc;
                        eType = 1;
                        goto LAB_000677d0;
                    }
                    MVar11 = 3;
                    pstParam = pMVar15;
                    if (3 < ven_log_filters[10].log_level)
                    {
                        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                        return MVar11;
                    }
                    return MVar11;
                }
                *(bool *)((int)pstParam + 8) = ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.intraPeriod != 0;
                break;
            case 0x8003000c:
                iVar4 = *(int *)pstParam;
                if ((iVar4 == 0x14) && (*(int *)((int)pstParam + 4) == 1))
                {
                    *(u8 *)((int)pstParam + 8) = *(u8 *)((int)hInst + 0x4fc);
                    *(u32 *)((int)pstParam + 0xc) = (u32)((EncOpenInfo *)iVar12)->u32IFrmSizeThr;
                    uVar7 = (u32)((EncOpenInfo *)iVar12)->u32PFrmSizeThr;
                    *(u32 *)((int)pstParam + 0x10) = uVar7;
                    pVVar13 = hInst;
                    MVar14 = eType;
                    goto LAB_0006775a;
                }
            LAB_00067a2c:
                if (-1 < ven_log_filters[10].log_level)
                {
                    hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                    uVar7 = 0x14;
                    eType = 1;
                    goto LAB_000677d0;
                }
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            case 0x8003000f:
                if (3 < ven_log_filters[10].log_level)
                {
                    uVar7 = 0x14ec;
                LAB_00067c8a:
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, uVar7);
                    pVVar13 = hInst;
                    MVar14 = eType;
                    pMVar15 = pstParam;
                }
                break;
            case 0x80030010:
                iVar9 = ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.intraRefreshArg;
                if (*(int *)(iVar12 + 8) != 0)
                    iVar9 = iVar9 << 1;
                iVar4 = *(int *)pstParam;
                if ((iVar4 != 0x14) || (*(int *)((int)pstParam + 4) != 1))
                    goto LAB_00067a2c;
                iVar12 = ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.intraRefreshMode;
                *(int *)((int)pstParam + 0xc) = iVar9;
                *(bool *)((int)pstParam + 8) = iVar12 != 0;
            LAB_00067782:
                MVar11 = 0;
                *(u32 *)((int)pstParam + 0x10) = 0;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            case 0x80030011:
                if (3 < ven_log_filters[10].log_level)
                {
                    uVar7 = 0x1509;
                    goto LAB_00067c8a;
                }
                break;
            case 0x80030018:
                iVar4 = *(int *)pstParam;
                if ((iVar4 == 0x20) && (*(int *)((int)pstParam + 4) == 1))
                {
                    MVar11 = 0;
                    *(u32 *)((int)pstParam + 8) = *(u32 *)((int)hInst + 0x10);
                    *(u32 *)((int)pstParam + 0xc) = 0;
                    *(u32 *)((int)pstParam + 0x10) = *(u32 *)((int)hInst + 0x18);
                    *(u32 *)((int)pstParam + 0x14) = *(u32 *)((int)hInst + 0xc);
                    if (3 < ven_log_filters[10].log_level)
                    {
                        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                        return MVar11;
                    }
                    return MVar11;
                }
                if (-1 < ven_log_filters[10].log_level)
                {
                    hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                    uVar7 = 0x20;
                    eType = 1;
                    goto LAB_000677d0;
                }
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            default:
                goto LAB_000675f4;
        }
        goto LAB_0006775a;
    }
    if (0x8000ffff < eType)
    {
        switch (eType)
        {
            case 0x80010000:
                goto code_r0x00067724;
            case 0x80010001:
                goto code_r0x000677ae;
            case 0x80010003:
                goto code_r0x00067edc;
            case 0x80010004:
                goto code_r0x00067cfe;
            case 0x80010005:
                iVar4 = *(int *)pstParam;
                if ((iVar4 == 0x1c) && (*(int *)((int)pstParam + 4) == 1))
                {
                    *(u32 *)((int)pstParam + 0x14) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.chromaCbQpOffset;
                    uVar7 = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.chromaCrQpOffset;
                    *(u32 *)((int)pstParam + 8) = 0;
                    *(u32 *)((int)pstParam + 0xc) = 0;
                    *(u32 *)((int)pstParam + 0x18) = uVar7;
                    goto LAB_00067782;
                }
            LAB_000677ba:
                if (ven_log_filters[10].log_level < 0)
                {
                    MVar11 = 3;
                    pstParam = pMVar15;
                    if (3 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                    return MVar11;
                }
                eType = 1;
                hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                uVar7 = 0x1c;
                goto LAB_000677d0;
            case 0x80010006:
                iVar4 = *(int *)pstParam;
                if ((iVar4 != 0x18) || (*(int *)((int)pstParam + 4) != 1))
                    goto LAB_00067d9a;
                *(s8 *)((int)pstParam + 0xb) = (s8)(u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.constIntraPredFlag;
                *(u8 *)((int)pstParam + 8) = (u8)((u32)(((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cuSizeMode << 0x1d) >> 0x1f);
                *(u8 *)((int)pstParam + 9) = (u8)((u32)(((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cuSizeMode << 0x1e) >> 0x1f);
                *(u8 *)((int)pstParam + 10) = (u8)(u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cuSizeMode & 1;
                *(u32 *)((int)pstParam + 0xc) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cu32IntraDeltaRate;
                *(u32 *)((int)pstParam + 0x10) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cu16IntraDeltaRate;
                *(u32 *)((int)pstParam + 0x14) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cu08IntraDeltaRate;
                break;
            case 0x80010007:
                iVar4 = *(int *)pstParam;
                if ((iVar4 != 0x28) || (*(int *)((int)pstParam + 4) != 1))
                {
                    if (ven_log_filters[10].log_level < 0)
                    {
                        MVar11 = 3;
                        pstParam = pMVar15;
                        if (3 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                        return MVar11;
                    }
                    eType = 1;
                    hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                    uVar7 = 0x28;
                    goto LAB_000677d0;
                }
                *(u32 *)((int)pstParam + 0x18) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cu08InterDeltaRate;
                *(u32 *)((int)pstParam + 0x1c) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cu16InterDeltaRate;
                *(u32 *)((int)pstParam + 0x20) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cu32InterDeltaRate;
                break;
            case 0x80010008:
                goto code_r0x00067e64;
            case 0x80010009:
                goto code_r0x00067bb8;
            case 0x8001000a:
                goto code_r0x00067804;
            case 0x8001000b:
                goto code_r0x00067912;
            case 0x8001000e:
                goto code_r0x00067a54;
            default:
                goto LAB_000675f4;
        }
        goto LAB_0006775a;
    }
    switch (eType)
    {
        case 0x80000000:
        code_r0x00067724:
            iVar4 = *(int *)pstParam;
            if ((iVar4 == 0x14) && (*(int *)((int)pstParam + 4) == 1))
            {
                *(u32 *)((int)pstParam + 8) = (u32)((EncOpenInfo *)iVar12)->picWidth;
                *(u32 *)((int)pstParam + 0xc) = (u32)((EncOpenInfo *)*(int *)((int)hInst + 8))->picHeight;
                iVar12 = *(int *)((int)hInst + 8);
                if (((EncOpenInfo *)iVar12)->srcFormat == 0)
                {
                    if (((EncOpenInfo *)iVar12)->nv21 == 0)
                        goto LAB_00067782;
                    uVar6 = 1;
                    if (((EncOpenInfo *)iVar12)->nv21 == 1)
                    {
                        MVar11 = 0;
                        *(u32 *)((int)pstParam + 0x10) = uVar6;
                        if (3 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                        return MVar11;
                    }
                }
                else if (((EncOpenInfo *)iVar12)->srcFormat == 1)
                {
                    if (((EncOpenInfo *)iVar12)->packedFormat == 1)
                    {
                        uVar7 = 2;
                    }
                    else
                    {
                        if (((EncOpenInfo *)iVar12)->packedFormat != 2)
                        {
                            if (-1 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-e][%s] [%s %d] unknow format type\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1335);
                            goto LAB_00067782;
                        }
                        uVar7 = 3;
                    }
                    *(u32 *)((int)pstParam + 0x10) = uVar7;
                    pVVar13 = hInst;
                    MVar14 = eType;
                    goto LAB_0006775a;
                }
                if (-1 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-e][%s] [%s %d] unknow format type\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1335);
                goto LAB_00067782;
            }
            goto LAB_00067d12;
        case 0x80000001:
        code_r0x000677ae:
            iVar4 = *(int *)pstParam;
            if ((iVar4 != 0x1c) || (*(int *)((int)pstParam + 4) != 1))
                goto LAB_000677ba;
            *(u32 *)((int)pstParam + 0xc) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.confWinLeft;
            *(u32 *)((int)pstParam + 0x10) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.confWinTop;
            *(int *)((int)pstParam + 0x14) = ((EncOpenInfo *)*(int *)((int)hInst + 8))->picWidth - (((EncOpenInfo *)iVar12)->EncStdParam.waveParam.confWinRight + ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.confWinLeft);
            iVar12 = ((EncOpenInfo *)*(int *)((int)hInst + 8))->picHeight - (((EncOpenInfo *)iVar12)->EncStdParam.waveParam.confWinBot + ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.confWinTop);
            goto LAB_00067800;
        case 0x80000003:
        code_r0x00067edc:
            iVar4 = *(int *)pstParam;
            if (eType == 0x80000003)
            {
                if ((iVar4 == 0x70) && (*(int *)((int)pstParam + 4) == 2))
                {
                    *(s8 *)((int)pstParam + 8) = (s8)*(u32 *)((int)hInst + 0x970);
                    *(s8 *)((int)pstParam + 9) = (s8)*(u32 *)((int)hInst + 0x974);
                    *(short *)((int)pstParam + 0xc) = (short)*(u32 *)((int)hInst + 0x978);
                    *(short *)((int)pstParam + 0xe) = (short)*(u32 *)((int)hInst + 0x97c);
                    *(s8 *)((int)pstParam + 10) = (s8)*(u32 *)((int)hInst + 0x980);
                    *(s8 *)((int)pstParam + 0xb) = (s8)*(u32 *)((int)hInst + 0x984);
                    *(s8 *)((int)pstParam + 0x10) = (s8)*(u32 *)((int)hInst + 0x9a4);
                    *(u32 *)((int)pstParam + 0x14) = *(u32 *)((int)hInst + 0x9a8);
                    *(u32 *)((int)pstParam + 0x18) = *(u32 *)((int)hInst + 0x9ac);
                    *(s8 *)((int)pstParam + 0x11) = (s8)*(u32 *)((int)hInst + 0x9b0);
                    *(s8 *)((int)pstParam + 0x1c) = (s8)*(u32 *)((int)hInst + 0x988);
                    *(s8 *)((int)pstParam + 0x1d) = (s8)*(u32 *)((int)hInst + 0x98c);
                    *(s8 *)((int)pstParam + 0x1e) = (s8)*(u32 *)((int)hInst + 0x990);
                    *(s8 *)((int)pstParam + 0x1f) = (s8)*(u32 *)((int)hInst + 0x994);
                    *(s8 *)((int)pstParam + 0x20) = (s8)*(u32 *)((int)hInst + 0x998);
                    *(s8 *)((int)pstParam + 0x21) = (s8)*(u32 *)((int)hInst + 0x99c);
                    *(s8 *)((int)pstParam + 0x22) = (s8)*(u32 *)((int)hInst + 0x9a0);
                    *(s8 *)((int)pstParam + 0x24) = (s8)*(u32 *)((int)hInst + 0x9b8);
                    *(s8 *)((int)pstParam + 0x25) = (s8)*(u32 *)((int)hInst + 0x9bc);
                    *(u32 *)((int)pstParam + 0x28) = *(u32 *)((int)hInst + 0x9c0);
                    *(u32 *)((int)pstParam + 0x2c) = *(u32 *)((int)hInst + 0x9c4);
                    puVar1 = (u8 *)((int)pstParam + 0x50);
                    puVar5 = (u32 *)((int)pstParam + 0x30);
                    puVar10 = (u32 *)((int)hInst + 0x9c8);
                    do
                    {
                        puVar8 = puVar10 + 1;
                        *puVar5 = *puVar10;
                        puVar5[4] = puVar10[4];
                        *puVar1 = (s8)puVar10[8];
                        puVar1 = puVar1 + 1;
                        puVar5 = puVar5 + 1;
                        puVar10 = puVar8;
                    } while (puVar8 != (u32 *)((int)hInst + 0x9d8));
                    *(u32 *)((int)pstParam + 0x54) = *(u32 *)((int)hInst + 0x9f8);
                    *(u32 *)((int)pstParam + 0x58) = *(u32 *)((int)hInst + 0x9fc);
                    *(u32 *)((int)pstParam + 0x5c) = *(u32 *)((int)hInst + 0xa00);
                    *(s8 *)((int)pstParam + 0x60) = (s8)*(u32 *)((int)hInst + 0xa58);
                    *(s8 *)((int)pstParam + 100) = (s8)*(u32 *)((int)hInst + 0xa60);
                    *(s8 *)((int)pstParam + 0x65) = (s8)*(u32 *)((int)hInst + 0xa64);
                    *(u32 *)((int)pstParam + 0x6c) = *(u32 *)((int)hInst + 0xa6c);
                    *(u32 *)((int)pstParam + 0x68) = *(u32 *)((int)hInst + 0xa68);
                    goto LAB_0006775a;
                }
                if (ven_log_filters[10].log_level < 0)
                {
                    MVar11 = 3;
                    pstParam = pMVar15;
                    if (3 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                    return MVar11;
                }
                eType = 2;
                hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                uVar7 = 0x70;
            }
            else
            {
                if ((iVar4 == 0x120) && (*(int *)((int)pstParam + 4) == 1))
                {
                    *(s8 *)((int)pstParam + 8) = (s8)*(u32 *)((int)hInst + 0x970);
                    *(s8 *)((int)pstParam + 9) = (s8)*(u32 *)((int)hInst + 0x974);
                    *(short *)((int)pstParam + 0xc) = (short)*(u32 *)((int)hInst + 0x978);
                    *(short *)((int)pstParam + 0xe) = (short)*(u32 *)((int)hInst + 0x97c);
                    *(s8 *)((int)pstParam + 10) = (s8)*(u32 *)((int)hInst + 0x980);
                    *(s8 *)((int)pstParam + 0xb) = (s8)*(u32 *)((int)hInst + 0x984);
                    *(s8 *)((int)pstParam + 0x10) = (s8)*(u32 *)((int)hInst + 0x9a4);
                    *(u32 *)((int)pstParam + 0x14) = *(u32 *)((int)hInst + 0x9a8);
                    *(u32 *)((int)pstParam + 0x18) = *(u32 *)((int)hInst + 0x9ac);
                    *(u8 *)((int)pstParam + 0x1c) = *(u8 *)((int)hInst + 0x9b4);
                    *(u32 *)((int)pstParam + 0x20) = *(u32 *)((int)hInst + 0x9b0);
                    *(u8 *)((int)pstParam + 0x24) = *(u8 *)((int)hInst + 0x9b5);
                    *(s8 *)((int)pstParam + 0x28) = (s8)*(u32 *)((int)hInst + 0x988);
                    *(s8 *)((int)pstParam + 0x29) = (s8)*(u32 *)((int)hInst + 0x98c);
                    *(s8 *)((int)pstParam + 0x2a) = (s8)*(u32 *)((int)hInst + 0x990);
                    *(s8 *)((int)pstParam + 0x2b) = (s8)*(u32 *)((int)hInst + 0x994);
                    *(s8 *)((int)pstParam + 0x2c) = (s8)*(u32 *)((int)hInst + 0x998);
                    *(s8 *)((int)pstParam + 0x2d) = (s8)*(u32 *)((int)hInst + 0x99c);
                    *(s8 *)((int)pstParam + 0x2e) = (s8)*(u32 *)((int)hInst + 0x9a0);
                    *(u8 *)((int)pstParam + 0x30) = *(u8 *)((int)hInst + 0x9dc);
                    *(u8 *)((int)pstParam + 0x31) = *(u8 *)((int)hInst + 0x9dd);
                    *(u8 *)((int)pstParam + 0x32) = *(u8 *)((int)hInst + 0x9de);
                    *(u32 *)((int)pstParam + 0x34) = *(u32 *)((int)hInst + 0x9e0);
                    *(u32 *)((int)pstParam + 0x38) = *(u32 *)((int)hInst + 0x9e4);
                    *(u8 *)((int)pstParam + 0x3c) = *(u8 *)((int)hInst + 0x9e8);
                    *(u32 *)((int)pstParam + 0x40) = *(u32 *)((int)hInst + 0x9ec);
                    *(u32 *)((int)pstParam + 0x44) = *(u32 *)((int)hInst + 0x9f0);
                    *(u32 *)((int)pstParam + 0x48) = *(u32 *)((int)hInst + 0x9f4);
                    *(u32 *)((int)pstParam + 0x4c) = *(u32 *)((int)hInst + 0x9f8);
                    *(u32 *)((int)pstParam + 0x50) = *(u32 *)((int)hInst + 0x9fc);
                    *(u32 *)((int)pstParam + 0x54) = *(u32 *)((int)hInst + 0xa00);
                    *(u32 *)((int)pstParam + 0x58) = *(u32 *)((int)hInst + 0xa04);
                    puVar1 = (u8 *)((int)pstParam + 0x5c);
                    puVar3 = (u8 *)((int)hInst + 0xa08);
                    puVar5 = (u32 *)((int)hInst + 0xa10);
                    puVar10 = (u32 *)((int)pstParam + 100);
                    do
                    {
                        puVar2 = puVar3 + 1;
                        *puVar1 = *puVar3;
                        puVar1[4] = puVar3[4];
                        *puVar10 = *puVar5;
                        puVar10[5] = puVar5[5];
                        puVar1[0x18] = puVar3[0x18];
                        puVar10[9] = puVar5[9];
                        puVar10[0xd] = puVar5[0xd];
                        puVar10[0x11] = puVar5[0x11];
                        puVar10[0x15] = puVar5[0x15];
                        puVar1[0x6c] = puVar3[0x6c];
                        puVar10[0x1a] = puVar5[0x1a];
                        puVar10[0x1e] = puVar5[0x1e];
                        puVar10[0x22] = puVar5[0x22];
                        puVar10[0x26] = puVar5[0x26];
                        puVar1[0xb0] = puVar3[0xb0];
                        puVar1 = puVar1 + 1;
                        puVar3 = puVar2;
                        puVar5 = puVar5 + 1;
                        puVar10 = puVar10 + 1;
                    } while ((u8 *)((int)hInst + 0xa0c) != puVar2);
                    *(u8 *)((int)pstParam + 0x110) = *(u8 *)((int)hInst + 0xabc);
                    *(u8 *)((int)pstParam + 0x111) = *(u8 *)((int)hInst + 0xabd);
                    *(u8 *)((int)pstParam + 0x112) = *(u8 *)((int)hInst + 0xabe);
                    *(u8 *)((int)pstParam + 0x113) = *(u8 *)((int)hInst + 0xabf);
                    *(u32 *)((int)pstParam + 0x114) = *(u32 *)((int)hInst + 0xac0);
                    *(u32 *)((int)pstParam + 0x118) = *(u32 *)((int)hInst + 0xac4);
                    *(u32 *)((int)pstParam + 0x11c) = *(u32 *)((int)hInst + 0xac8);
                    goto LAB_0006775a;
                }
                if (ven_log_filters[10].log_level < 0)
                {
                    MVar11 = 3;
                    pstParam = pMVar15;
                    if (3 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                    return MVar11;
                }
                eType = 1;
                hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                uVar7 = 0x120;
            }
            break;
        case 0x80000004:
        code_r0x00067cfe:
            iVar4 = *(int *)pstParam;
            if (eType == 0x80000004)
            {
                if ((iVar4 == 0x14) && (*(int *)((int)pstParam + 4) == 1))
                {
                    iVar4 = ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.disableDeblk;
                    goto LAB_00067d24;
                }
            }
            else if ((iVar4 == 0x14) && (*(int *)((int)pstParam + 4) == 1))
            {
                iVar4 = ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.disableDeblk;
                if (iVar4 == 0)
                {
                    if (((EncOpenInfo *)iVar12)->EncStdParam.waveParam.lfCrossSliceBoundaryEnable != 1)
                    {
                        if (((EncOpenInfo *)iVar12)->EncStdParam.waveParam.lfCrossSliceBoundaryEnable != 0)
                        {
                            MVar11 = -1;
                            if (3 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                            return MVar11;
                        }
                        iVar4 = 2;
                    }
                }
                else if ((iVar4 != 1) || (((EncOpenInfo *)iVar12)->EncStdParam.waveParam.lfCrossSliceBoundaryEnable != 0))
                {
                    MVar11 = -1;
                    if (3 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                    return MVar11;
                }
            LAB_00067d24:
                *(int *)((int)pstParam + 8) = iVar4;
                *(u32 *)((int)pstParam + 0xc) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.tcOffsetDiv2;
                uVar7 = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.betaOffsetDiv2;
                *(u32 *)((int)pstParam + 0x10) = uVar7;
                pVVar13 = hInst;
                MVar14 = eType;
                goto LAB_0006775a;
            }
            goto LAB_00067d12;
        case 0x80000005:
            iVar4 = *(int *)pstParam;
            if ((iVar4 == 0x10) && (*(int *)((int)pstParam + 4) == 1))
            {
                uVar7 = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.entropyCodingMode;
                *(u32 *)((int)pstParam + 0xc) = uVar7;
                *(u32 *)((int)pstParam + 8) = uVar7;
                goto LAB_0006775a;
            }
            if (ven_log_filters[10].log_level < 0)
            {
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            eType = 1;
            hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
            uVar7 = 0x10;
            break;
        case 0x80000006:
            iVar4 = *(int *)pstParam;
            if ((iVar4 == 0x14) && (*(int *)((int)pstParam + 4) == 1))
            {
                uVar7 = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.chromaCbQpOffset;
                MVar11 = 0;
                *(u32 *)((int)pstParam + 8) = 0;
                *(u32 *)((int)pstParam + 0xc) = 0;
                *(u32 *)((int)pstParam + 0x10) = uVar7;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
        LAB_00067d12:
            if (-1 < ven_log_filters[10].log_level)
            {
                eType = 1;
            LAB_00067e7e:
                hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                uVar7 = 0x14;
                break;
            }
            MVar11 = 3;
            pstParam = pMVar15;
            if (3 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
            return MVar11;
        case 0x80000007:
            iVar4 = *(int *)pstParam;
            if ((iVar4 == 0x18) && (*(int *)((int)pstParam + 4) == 1))
            {
                MVar11 = 0;
                *(s8 *)((int)pstParam + 10) = (s8)(u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.constIntraPredFlag;
                *(u16 *)((int)pstParam + 8) = 0x101;
                *(u32 *)((int)pstParam + 0x10) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.pu04DeltaRate;
                uVar7 = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.cu16IntraDeltaRate;
                *(u8 *)((int)pstParam + 0xb) = 0;
                *(u32 *)((int)pstParam + 0xc) = uVar7;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
        LAB_00067d9a:
            if (ven_log_filters[10].log_level < 0)
            {
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            eType = 1;
            hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
            uVar7 = 0x18;
            break;
        case 0x80000008:
            if (0 < ven_log_filters[10].log_level)
            {
                pVVar13 = (MHAL_VENC_INST_HANDLE)0x80000008;
                CamOsPrintf("[ven-w][%s] [%s %d]. venc3.0 do not support this para now. eType=0x%x\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x158b, 0x80000008);
                MVar14 = eType;
                pMVar15 = pstParam;
            }
            goto LAB_0006775a;
        case 0x80000009:
        code_r0x00067e64:
            iVar4 = *(int *)pstParam;
            if ((iVar4 == 0x14) && (*(int *)((int)pstParam + 4) == 2))
            {
                if (eType == 0x80000009)
                {
                    *(s8 *)((int)pstParam + 8) = (s8)(u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.avcSliceMode;
                    uVar7 = *(u32 *)((int)hInst + 0x4f4);
                    iVar12 = ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.avcSliceArg;
                }
                else
                {
                    if (eType != 0x80010008)
                        goto LAB_0006775a;
                    *(s8 *)((int)pstParam + 8) = (s8)(u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.independSliceMode;
                    uVar7 = *(u32 *)((int)hInst + 0x4f4);
                    iVar12 = ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.independSliceModeArg << 1;
                }
                uVar7 = ((iVar12) / (uVar7));
                *(u32 *)((int)pstParam + 0xc) = uVar7;
                *(u8 *)((int)pstParam + 0x10) = *(u8 *)((int)hInst + 0x2d1);
                MVar14 = eType;
                goto LAB_0006775a;
            }
            if (ven_log_filters[10].log_level < 0)
            {
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            eType = 2;
            goto LAB_00067e7e;
        case 0x8000000a:
            iVar4 = *(int *)pstParam;
            if ((iVar4 != 0xc) || (*(int *)((int)pstParam + 4) != 1))
            {
                if (-1 < ven_log_filters[10].log_level)
                {
                    eType = 1;
                    hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                    uVar7 = 0xc;
                    break;
                }
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            uVar7 = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.profile;
            *(u32 *)((int)pstParam + 8) = uVar7;
            goto LAB_0006775a;
        case 0x8000000b:
        code_r0x00067bb8:
            iVar4 = *(int *)pstParam;
            if (*(int *)(iVar12 + 8) == 0)
            {
                iVar12 = 4;
            }
            else
                iVar12 = 5;
            if ((iVar4 != 0x28) || (*(int *)((int)pstParam + 4) != 2))
            {
                if (-1 < ven_log_filters[10].log_level)
                {
                    eType = 2;
                    hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                    uVar7 = 0x28;
                    goto LAB_000677d0;
                }
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            iVar4 = *(int *)((int)pstParam + 8);
            if (iVar4 == 0)
            {
                iVar4 = *(int *)((int)pstParam + 0xc) * 0xc;
                *(s8 *)((int)pstParam + 0x10) = (s8)*(u16 *)((int)hInst + iVar4 + 0x26);
                *(int *)((int)pstParam + 0x14) = *(short *)((int)hInst + iVar4 + 0x28) + -0x20;
                *(int *)((int)pstParam + 0x18) = (int)*(short *)((int)hInst + iVar4 + 0x2a) << iVar12;
                *(int *)((int)pstParam + 0x1c) = (int)*(short *)((int)hInst + iVar4 + 0x2c) << iVar12;
                *(int *)((int)pstParam + 0x20) = (int)*(short *)((int)hInst + iVar4 + 0x2e) << iVar12;
                iVar12 = (int)*(short *)((int)hInst + iVar4 + 0x30) << iVar12;
                MVar11 = 0;
                *(int *)((int)pstParam + 0x24) = iVar12;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            if (iVar4 == 1)
            {
                *(u8 *)((int)pstParam + 0xc) = *(u8 *)((int)hInst + 0x24);
                *(u8 *)((int)pstParam + 0xe) = *(u8 *)((int)hInst + 0x25);
                goto LAB_0006775a;
            }
            if (iVar4 != 2)
            {
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            *(u32 *)((int)pstParam + 0x14) = *(u32 *)((int)hInst + 0xe8);
            iVar12 = *(int *)((int)hInst + 0xec);
        LAB_00067800:
            *(int *)((int)pstParam + 0x18) = iVar12;
        LAB_0006775a:
            MVar11 = 0;
            hInst = pVVar13;
            eType = MVar14;
            pstParam = pMVar15;
            if (3 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
            return MVar11;
        case 0x8000000c:
        code_r0x00067804:
            iVar4 = *(int *)pstParam;
            if ((iVar4 == 0xb0) && (*(int *)((int)pstParam + 4) == 1))
            {
                if (((EncOpenInfo *)iVar12)->rcEnable == 1)
                {
                    iVar4 = *(int *)((int)hInst + 0x4ec);
                    *(int *)((int)pstParam + 8) = iVar4;
                    if ((iVar4 == 1) || (iVar4 == 5))
                    {
                        uVar7 = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.intraPeriod;
                        MVar11 = 0;
                        *(u32 *)((int)pstParam + 0x10) = 0;
                        *(u32 *)((int)pstParam + 0xc) = uVar7;
                        *(u32 *)((int)pstParam + 0x14) = (u32)*(u16 *)(iVar12 + 0x20);
                        *(u32 *)((int)pstParam + 0x18) = *(u16 *)(iVar12 + 0x22) + 1;
                        *(u32 *)((int)pstParam + 0x1c) = (u32)((EncOpenInfo *)iVar12)->bitRate;
                        *(u32 *)((int)pstParam + 0x20) = 0;
                        if (3 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                        return MVar11;
                    }
                    if ((((iVar4 != 2) && (iVar4 != 6)) && (iVar4 != 3)) && (iVar4 != 7))
                        goto LAB_0006775a;
                    uVar7 = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.intraPeriod;
                    *(u32 *)((int)pstParam + 0x10) = 0;
                    *(u32 *)((int)pstParam + 0xc) = uVar7;
                    *(u32 *)((int)pstParam + 0x14) = (u32)*(u16 *)(iVar12 + 0x20);
                    *(u32 *)((int)pstParam + 0x18) = *(u16 *)(iVar12 + 0x22) + 1;
                    *(u32 *)((int)pstParam + 0x1c) = (u32)((EncOpenInfo *)iVar12)->bitRate;
                    *(u32 *)((int)pstParam + 0x20) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.maxQpP;
                    iVar12 = ((EncOpenInfo *)iVar12)->EncStdParam.waveParam.minQpP;
                    MVar11 = 0;
                    *(int *)((int)pstParam + 0x24) = iVar12;
                    if (3 < ven_log_filters[10].log_level)
                        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                    return MVar11;
                }
                if (((EncOpenInfo *)iVar12)->rcEnable != 0)
                {
                    if (0 < ven_log_filters[10].log_level)
                    {
                        CamOsPrintf("[ven-w][%s] not support now\n", ven_log_filters[10].tag_str);
                        pVVar13 = hInst;
                        MVar14 = eType;
                        pMVar15 = pstParam;
                    }
                    goto LAB_0006775a;
                }
                if (eType == 0x8000000c)
                {
                    uVar7 = 4;
                }
                else
                    uVar7 = 8;
                *(u32 *)((int)pstParam + 8) = uVar7;
                *(u32 *)((int)pstParam + 0xc) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.intraPeriod;
                *(u32 *)((int)pstParam + 0x18) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.intraQP;
                *(u32 *)((int)pstParam + 0x1c) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.pframeQP;
                *(u32 *)((int)pstParam + 0x14) = *(u16 *)(iVar12 + 0x22) + 1;
                uVar6 = (u32)*(u16 *)(iVar12 + 0x20);
                MVar11 = 0;
                *(u32 *)((int)pstParam + 0x10) = uVar6;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            if (ven_log_filters[10].log_level < 0)
            {
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            eType = 1;
            hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
            uVar7 = 0xb0;
            break;
        case 0x8000000d:
        code_r0x00067912:
            iVar4 = *(int *)pstParam;
            if ((iVar4 == 0x34) && (*(int *)((int)pstParam + 4) == 1))
            {
                iVar4 = *(int *)((int)pstParam + 8);
                if ((iVar4 == 1) || (iVar4 == 4))
                {
                    *(u32 *)((int)pstParam + 0xc) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.maxQpP;
                    *(u32 *)((int)pstParam + 0x10) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.minQpP;
                    *(int *)((int)pstParam + 0x14) = (int)(s8)((EncOpenInfo *)iVar12)->s8IQpDelta;
                    *(u32 *)((int)pstParam + 0x18) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.maxQpI;
                    *(u32 *)((int)pstParam + 0x1c) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.minQpI;
                    *(u32 *)((int)pstParam + 0x20) = (u32)((EncOpenInfo *)iVar12)->u32MaxIPProp;
                    *(u32 *)((int)pstParam + 0x24) = (u32)((EncOpenInfo *)iVar12)->u32MaxIFrmSize;
                    *(u32 *)((int)pstParam + 0x28) = (u32)((EncOpenInfo *)iVar12)->u32MaxPFrmSize;
                }
                else
                {
                    if ((iVar4 != 2) && (iVar4 != 5))
                    {
                        if ((iVar4 == 3) || (iVar4 == 6))
                        {
                            MVar11 = 0;
                            *(int *)((int)pstParam + 0xc) = (int)(s8)((EncOpenInfo *)iVar12)->s8IQpDelta;
                            *(u32 *)((int)pstParam + 0x10) = (u32)((EncOpenInfo *)iVar12)->bitrateChangePosition;
                            *(u32 *)((int)pstParam + 0x14) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.minQpI;
                            *(u32 *)((int)pstParam + 0x18) = (u32)((EncOpenInfo *)iVar12)->u32MaxIPProp;
                            *(u32 *)((int)pstParam + 0x1c) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.maxQpI;
                            *(u32 *)((int)pstParam + 0x20) = (u32)((EncOpenInfo *)iVar12)->u32MaxIFrmSize;
                            *(u32 *)((int)pstParam + 0x24) = (u32)((EncOpenInfo *)iVar12)->u32MaxPFrmSize;
                            uVar7 = (u32)((EncOpenInfo *)iVar12)->u32MinStillPercent;
                            *(u32 *)((int)pstParam + 0x2c) = 0;
                            *(u32 *)((int)pstParam + 0x28) = uVar7;
                            *(u32 *)((int)pstParam + 0x30) = (u32)((EncOpenInfo *)iVar12)->u32MotionSensitivity;
                            if (3 < ven_log_filters[10].log_level)
                                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                            return MVar11;
                        }
                        MVar11 = 3;
                        pstParam = pMVar15;
                        if (3 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                        return MVar11;
                    }
                    *(int *)((int)pstParam + 0xc) = (int)(s8)((EncOpenInfo *)iVar12)->s8IQpDelta;
                    *(u32 *)((int)pstParam + 0x10) = (u32)((EncOpenInfo *)iVar12)->bitrateChangePosition;
                    *(u32 *)((int)pstParam + 0x14) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.minQpI;
                    *(u32 *)((int)pstParam + 0x18) = (u32)((EncOpenInfo *)iVar12)->u32MaxIPProp;
                    *(u32 *)((int)pstParam + 0x1c) = (u32)((EncOpenInfo *)iVar12)->EncStdParam.waveParam.maxQpI;
                    *(u32 *)((int)pstParam + 0x20) = (u32)((EncOpenInfo *)iVar12)->u32MaxIFrmSize;
                    *(u32 *)((int)pstParam + 0x24) = (u32)((EncOpenInfo *)iVar12)->u32MaxPFrmSize;
                }
                goto LAB_0006775a;
            }
            if (ven_log_filters[10].log_level < 0)
            {
                MVar11 = 3;
                pstParam = pMVar15;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            eType = 1;
            hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
            uVar7 = 0x34;
            break;
        case 0x8000000f:
        code_r0x00067a54:
            if (3 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1443);
            iVar4 = *(int *)pstParam;
            if (eType == 0x8000000f)
            {
                if ((iVar4 == 0x2c) && (*(int *)((int)pstParam + 4) == 1))
                {
                    iVar12 = *(int *)((int)pstParam + 8);
                    if (iVar12 == 0)
                    {
                        puVar5 = (u32 *)((int)hInst + 0xadc);
                        puVar10 = (u32 *)((int)pstParam + 0xc);
                        do
                        {
                            puVar8 = puVar5 + 1;
                            *puVar10 = *puVar5;
                            puVar10[4] = puVar5[4];
                            puVar5 = puVar8;
                            puVar10 = puVar10 + 1;
                        } while ((u32 *)((int)hInst + 0xaec) != puVar8);
                    }
                    else
                    {
                        if (iVar12 == 1)
                        {
                            *(u32 *)((int)pstParam + 0xc) = *(u32 *)((int)hInst + 0xb00);
                            uVar7 = *(u32 *)((int)hInst + 0xb04);
                            hInst = pVVar13;
                            eType = MVar14;
                            *(u32 *)((int)pstParam + 0x10) = uVar7;
                            pVVar13 = hInst;
                            MVar14 = eType;
                            goto LAB_0006775a;
                        }
                    LAB_00067b86:
                        if (-1 < ven_log_filters[10].log_level)
                            CamOsPrintf("[ven-e][%s] Unsupport Sei payLoad Type:%d\n", ven_log_filters[10].tag_str, iVar12);
                    }
                    goto LAB_0006775a;
                }
                hInst = pVVar13;
                eType = MVar14;
                if (-1 < ven_log_filters[10].log_level)
                {
                    hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                    uVar7 = 0x2c;
                LAB_00067a92:
                    eType = 1;
                    pstParam = pMVar15;
                    break;
                }
            }
            else
            {
                if ((iVar4 == 0x60) && (*(int *)((int)pstParam + 4) == 1))
                {
                    iVar12 = *(int *)((int)pstParam + 8);
                    if (iVar12 == 0)
                    {
                        *(u8 *)((int)pstParam + 0xc) = *(u8 *)((int)hInst + 0xad9);
                        *(u32 *)((int)pstParam + 0x10) = *(u32 *)((int)hInst + 0xadc);
                        *(u32 *)((int)pstParam + 0x14) = *(u32 *)((int)hInst + 0xae0);
                        *(u8 *)((int)pstParam + 0x18) = *(u8 *)((int)hInst + 0xae4);
                        *(u32 *)((int)pstParam + 0x1c) = *(u32 *)((int)hInst + 0xae8);
                        puVar5 = (u32 *)((int)hInst + 0xaec);
                        puVar10 = (u32 *)((int)pstParam + 0x20);
                        do
                        {
                            puVar8 = puVar5 + 1;
                            *puVar10 = *puVar5;
                            puVar10[4] = puVar5[4];
                            puVar10[8] = puVar5[8];
                            puVar10[0xc] = puVar5[0xc];
                            puVar5 = puVar8;
                            puVar10 = puVar10 + 1;
                        } while ((u32 *)((int)hInst + 0xafc) != puVar8);
                    }
                    else
                    {
                        if (iVar12 != 1)
                            goto LAB_00067b86;
                        *(u32 *)((int)pstParam + 0xc) = *(u32 *)((int)hInst + 0xb74);
                        *(u32 *)((int)pstParam + 0x10) = *(u32 *)((int)hInst + 0xb78);
                        *(u32 *)((int)pstParam + 0x14) = *(u32 *)((int)hInst + 0xb7c);
                        *(u32 *)((int)pstParam + 0x18) = *(u32 *)((int)hInst + 0xb80);
                        *(u8 *)((int)pstParam + 0x1c) = *(u8 *)((int)hInst + 0xb84);
                        *(u32 *)((int)pstParam + 0x20) = *(u32 *)((int)hInst + 0xb88);
                        puVar5 = (u32 *)((int)hInst + 0xb8c);
                        puVar10 = (u32 *)((int)pstParam + 0x24);
                        do
                        {
                            puVar8 = puVar5 + 1;
                            *puVar10 = *puVar5;
                            puVar10[4] = puVar5[4];
                            puVar5 = puVar8;
                            puVar10 = puVar10 + 1;
                        } while ((u32 *)((int)hInst + 0xb9c) != puVar8);
                    }
                    goto LAB_0006775a;
                }
                hInst = pVVar13;
                eType = MVar14;
                if (-1 < ven_log_filters[10].log_level)
                {
                    hInst = *(MHAL_VENC_INST_HANDLE *)((int)pstParam + 4);
                    uVar7 = 0x60;
                    goto LAB_00067a92;
                }
            }
            MVar11 = 3;
            pstParam = pMVar15;
            if (3 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
            return MVar11;
        default:
        LAB_000675f4:
            if (3 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16ae);
            pVVar13 = hInst;
            pMVar15 = pstParam;
            if (0x20 < eType + 0x7ffcffff)
            {
                if (-1 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[10].tag_str, __FUNCTION__, eType);
                MVar11 = 8;
                eType = MVar14;
                if (3 < ven_log_filters[10].log_level)
                    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
                return MVar11;
            }
            goto LAB_0006775a;
    }
LAB_000677d0:
    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[10].tag_str, iVar4, uVar7, hInst, eType);
    pMVar15 = pstParam;
    MVar11 = 3;
    pstParam = pMVar15;
    if (3 < ven_log_filters[10].log_level)
    {
        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x16b7);
        return MVar11;
    }
    return MVar11;
}

MS_S32 MHAL_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    EncParam *encParam = NULL;
    RetType result;
    QueueStatusInfo qStatus = {0};
    VencDevStatic_t *pDevStat;
    int nRetryCount;

    VEN_DBG("[in %s %d] hInst:%p    pCtx->pHandle:%p    encParam:%p\n", __FUNCTION__, 0x16c4, hInst, pCtx->pHandle,
            encParam);

    if (!pCtx || !pCtx->pHandle)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 0x16c7);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->state < ENCODER_STATE_STREAM_ON)
    {
        VEN_ERR("Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__);
        return E_MHAL_ERR_NOT_CONFIG;
    }
    if (_VencSpecForceDisable(pCtx))
    {
        return E_MHAL_ERR_NOT_SUPPORT;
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

        VEN_WRN("[%s %d] COMMAND_QUEUE FULL\n", __FUNCTION__, 0x16e0);
        nRetryCount--;
        if (nRetryCount == 0)
        {
            VEN_ERR("[%s %d] retry timeout, nRetryCount=%d, id=%d\n", __FUNCTION__, 0x16e5, nRetryCount, pCtx->u8CtxId);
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
            VEN_INFO("[%s %d] ENC_SET_PARA_CHANGE queue successL\n", __FUNCTION__, 0x16f0);
        }
        else if (result == RETCODE_QUEUEING_FAILURE)
        {
            VEN_WRN("[%s %d] ENC_SET_PARA_CHANGE Queue Full\n", __FUNCTION__, 0x16f3);
        }
        else
        {
            VEN_ERR("[%s %d] VPU_EncGiveCommand[ENC_SET_PARA_CHANGE] failed Error code is 0x%x\n", __FUNCTION__, 0x16f6,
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
            VEN_ERR("[%s %d] The queue[%d] is empty but it can't add a command\n", __FUNCTION__, 0x1708, pCtx->u8CtxId);
            return E_MHAL_ERR_BUSY;
        }
    }
    else
    {
        VEN_ERR("[%s %d] VPU_EncStartOneFrame failed Error code is 0x%x\n", __FUNCTION__, 0x170d, result);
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

    VEN_DBG("[%s %d]\n", __FUNCTION__, 0x171b);

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    EncOutputInfo encOutputInfo;
    ENC_QUERY_WRPTR_SEL encWrPtrSel = 0;
    VencDevStatic_t *pDevStat;
    uint32 uClk2ndpuRate;
    VencFWPerformance_t FWPerformace;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;
    uint64 timer_ns_diff;
    performance_stati *pDoneStart = &VencDoneStart;

    CamOsGetMonotonicTime(&timer_start);
    VEN_DBG("[%s %d]\n", __FUNCTION__, 5940);
    if (!pCtx)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 5943);
        return 6;
    }
    if (!pCtx->pHandle)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 5947);
        return 6;
    }
    if (!pCtx->pDevHandle)
    {
        VEN_ERR("[%s %d] ERR pCtx->pDevHandle\n", __FUNCTION__, 5951);
        return 6;
    }
    if (!pCtx->pDevHandle->venc_dev)
    {
        VEN_ERR("[%s %d] ERR pCtx->pDevHandle->venc_dev\n", __FUNCTION__, 5955);
        return 6;
    }
    if (pCtx->state < ENCODER_STATE_STREAM_ON)
    {
        VEN_ERR("Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__);
        return 7;
    }
    pDevStat = &pCtx->pDevHandle->dev_stat;
    pCtx->u_doneincnt++;
    VPU_EncGiveCommand(pCtx->pHandle, ENC_WRPTR_SEL, &encWrPtrSel);
    pCtx->u_donemidcnt++;
    memset(&encOutputInfo, 0, sizeof(EncOutputInfo));
    encOutputInfo.result = VPU_EncGetOutputInfo(pCtx->pHandle, &encOutputInfo);
    pCtx->u_donecnt++;
    if (encOutputInfo.result == RETCODE_REPORT_NOT_READY)
    {
        VEN_ERR("[%s %d] RETCODE_REPORT_NOT_READY\n", __FUNCTION__, 5973);
        return 0;
    }
    if (encOutputInfo.result == RETCODE_VLC_BUF_FULL)
    {
        VEN_ERR("[%s %d] VLC BUFFER FULL!!! ALLOCATE MORE TASK BUFFER(%d)!!!\n", __FUNCTION__, 5977, 0);
    }
    else
    {
        if (encOutputInfo.result != RETCODE_SUCCESS)
        {
            VEN_ERR("[%s %d] Failed to encode error[%d] = %d, %x. VPU_SW Reset\n", __FUNCTION__, 5981, pCtx->u8CtxId, encOutputInfo.result, encOutputInfo.errorReason);
            if (encOutputInfo.errorReason == 0x700)
            {
                pstEncRet->eStatus = E_MHAL_VENC_Result_Requset_I;
                return 0;
            }
            ChekcAndPrintDebugInfo(pCtx->pHandle, 1, encOutputInfo.result);
            HandleEncoderError(pCtx->pHandle, encOutputInfo.encPicCnt, &encOutputInfo);
            return 0;
        }
        (&pCtx->hostEncConfig)->i_usr_cnt = 0;
        (&pCtx->hostEncConfig)->i_usr_size = 0;
    }
    if (encOutputInfo.warnInfo & 0x800000)
    {
        pstEncRet->eStatus = E_MHAL_VENC_Result_INPUT_RING_OVERFLOW;
        VEN_ERR("input ring overflow!!!\n");
    }
    else
        pstEncRet->eStatus = E_MHAL_VENC_Result_DEFAULT;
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
    FWPerformace.uTimeEncStartToPackStart = (uint64)(encOutputInfo.encEncodeStartTick - encOutputInfo.encProcessingStartTick)
    * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
    VEN_INFO("RefType%d, SeekTime %u.%03u, EncodingTime %u.%03u, PackagingTime %u.%03u, TotalTime %u.%03u, " "EncodeStartToPackagingStartTime %u.%03u\n", pstEncRet->stFrameInfo.eRefType, FWPerformace.uSeekTime / 1000, FWPerformace.uSeekTime % 1000, FWPerformace.uEncodingTime / 1000, FWPerformace.uEncodingTime % 1000, FWPerformace.uPackagingTime / 1000, FWPerformace.uPackagingTime % 1000, FWPerformace.uTotalTime / 1000, FWPerformace.uTotalTime % 1000, FWPerformace.uTimeEncStartToPackStart / 1000, FWPerformace.uTimeEncStartToPackStart % 1000);
    if (pstEncRet->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
    {
        pCtx->FWPfStat[0] = FWPerformace;
    }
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
        pDoneStart->av_time[0] = CamOsMathDivU64(pDoneStart->total_time[0], pDoneStart->total_frame[0] * 10000, &g_uiremainder);
        pDoneStart->total_time[0] = 0;
        pDoneStart->total_frame[0] = 0;
    }
    if (_VencTimespecDiffNs(&pDoneStart->start[1], &timer) > 3000000000ULL && pDoneStart->total_frame[1])
    {
        pDoneStart->start[1] = timer;
        pDoneStart->av_time[1] = CamOsMathDivU64(pDoneStart->total_time[1], pDoneStart->total_frame[1] * 10000, &g_uiremainder);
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
        pCtx->rc_stat[0].av_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_time, pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_fire_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_fire_time, pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_isr_time, pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_done_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_done_time, pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_isr_done_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_isr_done_time, pCtx->rc_stat[0].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[0].av_done_start_time_ms = pDoneStart->av_time[0];
        if (pCtx->rc_stat[0].total_i_frame)
        {
            pCtx->rc_stat[0].av_i_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_i_isr_done_time, pCtx->rc_stat[0].total_i_frame * 10000, &g_uiremainder);
            pCtx->rc_stat[0].total_i_frame = 0;
            pCtx->rc_stat[0].total_i_isr_done_time = 0;
        }
        if (pCtx->rc_stat[0].total_p_frame)
            pCtx->rc_stat[0].av_p_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[0].total_p_isr_done_time, pCtx->rc_stat[0].total_p_frame * 10000, &g_uiremainder);
        pCtx->FWPfStat[5].uSeekTime = pCtx->FWPfStat[6].uSeekTime / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[5].uEncodingTime = pCtx->FWPfStat[6].uEncodingTime / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[5].uPackagingTime = pCtx->FWPfStat[6].uPackagingTime / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[5].uTotalTime = pCtx->FWPfStat[6].uTotalTime / pCtx->rc_stat[0].total_frame;
        pCtx->FWPfStat[5].uTimeEncStartToPackStart = pCtx->FWPfStat[6].uTimeEncStartToPackStart / pCtx->rc_stat[0].total_frame;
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
        pCtx->rc_stat[1].av_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_time, pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_fire_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_fire_time, pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_isr_time, pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_done_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_done_time, pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_isr_done_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_isr_done_time, pCtx->rc_stat[1].total_frame * 10000, &g_uiremainder);
        pCtx->rc_stat[1].av_done_start_time_ms = pDoneStart->av_time[1];
        if (pCtx->rc_stat[1].total_i_frame)
        {
            pCtx->rc_stat[1].av_i_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_i_isr_done_time, pCtx->rc_stat[1].total_i_frame * 10000, &g_uiremainder);
            pCtx->rc_stat[1].total_i_frame = 0;
            pCtx->rc_stat[1].total_i_isr_done_time = 0;
        }
        if (pCtx->rc_stat[1].total_p_frame)
            pCtx->rc_stat[1].av_p_isr_time_ms = CamOsMathDivU64(pCtx->rc_stat[1].total_p_isr_done_time, pCtx->rc_stat[1].total_p_frame * 10000, &g_uiremainder);
        pCtx->FWPfStat[7].uSeekTime = pCtx->FWPfStat[8].uSeekTime / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[7].uEncodingTime = pCtx->FWPfStat[8].uEncodingTime / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[7].uPackagingTime = pCtx->FWPfStat[8].uPackagingTime / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[7].uTotalTime = pCtx->FWPfStat[8].uTotalTime / pCtx->rc_stat[1].total_frame;
        pCtx->FWPfStat[7].uTimeEncStartToPackStart = pCtx->FWPfStat[8].uTimeEncStartToPackStart / pCtx->rc_stat[1].total_frame;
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
    VEN_INFO("%5d     %5d %5d    %08x  %08x %8x     %2d     %2d %04x    %d  %8d %8d\n", encOutputInfo.encPicCnt, encOutputInfo.picType, encOutputInfo.reconFrameIndex, encOutputInfo.rdPtr, encOutputInfo.wrPtr, encOutputInfo.bitstreamSize, encOutputInfo.encSrcIdx, encOutputInfo.releaseSrcFlag, encOutputInfo.frameCycle, encOutputInfo.prepareCycle, encOutputInfo.processing, encOutputInfo.EncodedCycle);
    VEN_DBG("[%s %d]\n", __FUNCTION__, 6276);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6287);
    if (!pCtx)
    {
        VEN_ERR("[%s %d] ERR ctx\n", __FUNCTION__, 6290);
        return E_MHAL_ERR_NULL_PTR;
    }
    pstParam->u32IntrAlBufSize = 0;
    pstParam->u32IntrRefBufSize = 0;
    pstParam->stMfcodec.u32Size = 0;
    pstParam->u32RefBufNum = 0;
    VEN_DBG("[%s %d]\n", __FUNCTION__, 6300);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    return 0;
}

static inline u32 _VencGetInstIdx(u32 reg_val)
{
    u32 i;
    u32 bit = 0;

    for (i = 0; i < 16; i++)
    {
        bit = ((reg_val & 0xffff) >> i) & 1;
        if (bit)
            return i;
    }
    VEN_ERR("channel index overflow:%x\n", bit);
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

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6327);
    if (!pDev)
    {
        VEN_ERR("In %s:%d parameter pDev is null! pDev=%p\n", __FUNCTION__, 6330, pDev);
        return 3;
    }
    pstParam->eEncSts = E_MHAL_VENC_OTHERS;
    pstParam->phyCurrInBuf = 0;
    pstParam->phyCurrOutBuf = 0;
    pstParam->u32CurrOutBufSize = 0;
    {
        u16 val = *(volatile u16 *)0xFD2C528C;
        *(volatile u16 *)0xFD2C528C = val | 0x1;
        *(volatile u16 *)0xFD2C528C = val & ~0x1;
    }
    if (codec3_read_register(0, 0x44))
    {
        intr_reason = codec3_read_register(0, 0x4C);
        empty_inst = codec3_read_register(0, 0x1E4);
        done_inst = codec3_read_register(0, 0x1E8);
        other_inst = codec3_read_register(0, 0x1FC);
        VEN_DBG("[%s %d] irq reason=0x%x, empty_inst=0x%x, done_inst=0x%x, other_inst=0x%x \n", __FUNCTION__, 6355, intr_reason, empty_inst, done_inst, other_inst);
        if (intr_reason == 0x8000)
        {
            intr_inst_index = _VencGetInstIdx(empty_inst);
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
            intr_inst_index = _VencGetInstIdx(done_inst);
            done_inst &= ~(1 << intr_inst_index);
            codec3_write_register(0, 0x1E8, done_inst);
        }
        else if (intr_reason & 0x100)
        {
            intr_inst_index = _VencGetInstIdx(done_inst);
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
                intr_inst_index = _VencGetInstIdx(empty_inst);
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
            intr_inst_index = _VencGetInstIdx(empty_inst);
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
    VEN_DBG("[%s %d]\n", __FUNCTION__, 6463);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    u32 *puVar3;
    u32 *puVar4;

    if (hDev == (MHAL_VENC_DEV_HANDLE)0x0)
    {
        if (-1 < ven_log_filters[10].log_level)
        {
            CamOsPrintf("[ven-e][%s] [%s %d] ERR dev\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x194b);
            return 6;
        }
        return 6;
    }
    puVar4 = (u32 *)((int)hDev + 8);
    do
    {
        puVar3 = puVar4 + 1;
        puVar4 = (u32 *)*puVar4;
        if ((puVar4 != NULL) && ((puVar4[0x65] & 0xfffffffd) == 4))
        {
            if ((VPU_EncUpdateNewBitstreamBuffer ((EncHandle)*puVar4,(PhyAddr)pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize)) != RETCODE_SUCCESS)
            {
                if (-1 >= ven_log_filters[10].log_level)
                    return 3;
                CamOsPrintf("[ven-e][%s] [%s %d] update bitstream buffer fail\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x195c);
                return 3;
            }
            puVar4[0x7d] = pstAddOutBuf->phyOutBuff;
            puVar4[0x7e] = pstAddOutBuf->u32OutBuffSize;
            if (3 < ven_log_filters[10].log_level)
            {
                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1963);
                return 0;
            }
            return 0;
        }
        puVar4 = puVar3;
    } while ((u32 *)((int)hDev + 0x48) != puVar3);
    if (-1 < ven_log_filters[10].log_level)
    {
        CamOsPrintf("[ven-e][%s] [%s %d] no chn buf full\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1957);
        return 9;
    }
    return 9;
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
    char *pcVar1;
    u32 uVar2;
    MHAL_VENC_InstanceStatus_e MVar3;

    if (3 < ven_log_filters[10].log_level)
        CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1978);
    if (hInst == (MHAL_VENC_INST_HANDLE)0x0)
    {
        if (ven_log_filters[10].log_level < 0)
            return 6;
        uVar2 = 0x197b;
        pcVar1 = "[ven-e][%s] [%s %d] ERR inst\n";
        CamOsPrintf(pcVar1,ven_log_filters[10].tag_str,__FUNCTION__,uVar2);
        return 6;
    }
    if (*(int *)hInst == 0)
    {
        if (ven_log_filters[10].log_level >= 0)
        {
            uVar2 = 0x197f;
            pcVar1 = "[ven-e][%s] [%s %d] ERR inst handle\n";
            CamOsPrintf(pcVar1,ven_log_filters[10].tag_str,__FUNCTION__,uVar2);
            return 6;
        }
        return 6;
    }
    switch (*(u32 *)((int)hInst + 0x194))
    {
        case 1:
        case 4:
            MVar3 = E_MHAL_VENC_TASK_BUSY;
            break;
        case 2:
            MVar3 = E_MHAL_VENC_TASK_DONE;
            break;
        case 3:
            *penStatus = E_MHAL_VENC_TASK_HW_TIMEOUT;
            g_u8ErrFlag = 1;
            if (3 < ven_log_filters[10].log_level)
                CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1997);
            return 0;
        default:
            MVar3 = E_MHAL_VENC_TASK_IDLE;
    }
    *penStatus = MVar3;
    if (3 >= ven_log_filters[10].log_level)
        return 0;
    CamOsPrintf("[ven-d][%s] [%s %d]\n", ven_log_filters[10].tag_str, __FUNCTION__, 0x1997);
    return 0;
}
