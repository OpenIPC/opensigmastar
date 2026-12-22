#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vcodec.h"
#include "../../pub/mhal_venc.h"
#include "../../../hal/m6/fwVPU_if.h"
#include "../../../hal/m6/mhve_ios.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../vpuapi/vpuapifunc.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_venc_module.h"
#include "../misc/mhal_venc_debug.h"
#include "../vpuapi/product.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../../common/inc/drv_codec_module.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../../../include/vcodec/neon.h"
#include "../inc/drv_venc_proc.h"

#include <linux/string.h>
#include <linux/moduleparam.h>
#include <linux/stat.h>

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

int _VenGenSeiNalu(char *UserData, int Len, int Idx, char *SeiData, MHAL_VENC_Idx_e eCmd);
static inline MS_BOOL _VencSpecForceDisable(MhalVencCtx *pCtx);
void allocInstCommonInfo(MhalVencCtx *pCtx, CodStd eCodecType);
static inline int calculateVuiTimingInfo(MhalVencCtx *pCtx);
void initVuiInfo(MhalVencCtx *pCtx);
static int copyVuiInfo(MhalVencCtx *pCtx);
inline void initSeiInfo(MhalVencCtx *pCtx, CodStd eCodecType);
static int copySeiInfo(MhalVencCtx *pCtx, MHAL_VENC_SEI_TYPE_e enPayLoadType);
void ResetgopParameter(EncOpenInfo *pEncOP);
static inline void ResetCtxConfig(MhalVencCtx *pCtx);
static inline int32 SetShmParam(MhalVencCtx *pCtx);
static inline int32 SetEncOpenParamDefault(EncOpenInfo *pEncOP, int bitFormat);
static inline ENC_INT_STATUS HandlingInterruptFlag(MhalVencCtx *ctx);
static inline uint32 SetSequenceInfo(MhalVencCtx *ctx);
static inline void _CheckBackGroundSkip(MhalVencCtx *pCtx, EncParam *encParam, int frameIdx);
static void hevc_fill_map(int subCtuStartX, int subCtuEndX, int subCtuStartY, int subCtuEndY, int mbWidth, int roiqp, int *pCtuAddr, int *pCtuAddrHor, EncCustomMap *pCustomMapBuf);
static inline int check_addr_reasonable(int addr, int size);
static inline void SetMapData(MhalVencCtx *pCtx, EncParam *encParam);
static inline void SetCustomerMap(MhalVencCtx *pCtx, EncParam *encParam, uint32 frameIdx);
int _PutUserData(MhalVencCtx *pCtx, void *pUserData, int size, MHAL_VENC_Idx_e eCmd);
static MS_S32 CheckInputBuf(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf);
static inline void SetEncPicParam(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf, EncParam *encParam);
static inline RingBufMode RingBufModeApi2Drv(MHAL_VENC_RingBufferMode_e ApiRingBufMode);
MS_U32 _UpdateVencDynamicSramInfo(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf);
static inline int MHAL_VENC_AllocWorkBuf(MhalVencCtx *pCtx);
static inline int MHAL_VENC_AllocMemory(MhalVencCtx *pCtx);
static inline int MHAL_VENC_ReleaseMemory(MhalVencCtx *pCtx);
static MHAL_VENC_REF_TYPE_e MHAL_VENC_CalcRefType(MhalVencCtx *pCtx, int picType, uint8 bEncDone);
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

static performance_stati VencDoneStart;

unsigned int AVBR_SAD_THD = 2;

unsigned int AVBR_MOTION_RESPONSE_LEVEL = 5;

unsigned int AVBR_MD_DOWN_SPEED_RATIO;

unsigned int AVBR_STILL_BITRATE_COMPENSATE;

unsigned int GRADIENT_MODEL_LEVEL;

unsigned int RC_SCENE_RECOVER_PATCH;

unsigned int RC_BITRATE_TOLERANCE = 6;

unsigned int CHANGE_RC_MODEL_FORCE_I = 1;

unsigned int CBR_FULL_RDO;

unsigned int HEVC_CUSTOM_MD;

module_param(AVBR_SAD_THD, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_MOTION_RESPONSE_LEVEL, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_MD_DOWN_SPEED_RATIO, uint, S_IRUGO | S_IWUSR);
module_param(AVBR_STILL_BITRATE_COMPENSATE, uint, S_IRUGO | S_IWUSR);
module_param(GRADIENT_MODEL_LEVEL, uint, S_IRUGO | S_IWUSR);
module_param(RC_SCENE_RECOVER_PATCH, uint, S_IRUGO | S_IWUSR);
module_param(RC_BITRATE_TOLERANCE, uint, S_IRUGO | S_IWUSR);
module_param(CHANGE_RC_MODEL_FORCE_I, uint, S_IRUGO | S_IWUSR);
module_param(CBR_FULL_RDO, uint, S_IRUGO | S_IWUSR);
module_param(HEVC_CUSTOM_MD, uint, S_IRUGO | S_IWUSR);

int _VenGenSeiNalu(char *UserData, int Len, int Idx, char *SeiData, MHAL_VENC_Idx_e eCmd)
{
    int i;
    int data_len;
    int total_len;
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
            SeiData[offset + i] = 0xAA;
        else if (Idx == 1)
            SeiData[offset + i] = 0x55;
        else if (Idx == 2)
            SeiData[offset + i] = 0x66;
        else if (Idx == 3)
            SeiData[offset + i] = 0x77;
    }
    offset += 16;

    memcpy(SeiData + offset, UserData, Len);
    offset += Len;
    SeiData[offset++] = 0x80;
    total_len = offset;

    return total_len;
}

static inline MS_BOOL _VencSpecForceDisable(MhalVencCtx *pCtx)
{
    if (pCtx->pDevHandle->u8SpecCheckNeed)
    {
        if (pCtx->pOpenInfo->picWidth * pCtx->pOpenInfo->picHeight * pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoNum
                / (pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1)
            > 3840 * 2176 * 20)
        {
            VEN_ERR("W:%d H:%d Fps(%d/%d) not support\n", pCtx->pOpenInfo->picWidth, pCtx->pOpenInfo->picHeight,
                    pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoNum,
                    pCtx->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1);
            return TRUE;
        }
    }
    return FALSE;
}

void allocInstCommonInfo(MhalVencCtx *pCtx, CodStd eCodecType)
{
    char buf_name[16] = {0};
    int size;

    if (pCtx->hostEncConfig.vbInstCommonBuf.virt_addr == 0 && pCtx->hostEncConfig.vbInstCommonBuf.phys_addr == 0)
    {
        size = 0x1000;
        CamOsSnprintf(buf_name, sizeof(buf_name), "%s_%d", "ven_inst", pCtx->u8CtxId);
        pCtx->hostEncConfig.vbVuiBuf.size = (pCtx->pOpenInfo->bitstreamFormat == STD_AVC) ? 0x110 : 0x170;
        pCtx->hostEncConfig.vbSeiMessageBuf.size = 0xE0;
        pCtx->hostEncConfig.vbUserDataBuf.size = 0x620;
        pCtx->hostEncConfig.vbInstCommonBuf.size = size;

        if (_codec3_allocate_MMA_alloc(pCtx, &pCtx->hostEncConfig.vbInstCommonBuf, NULL, buf_name, 1, MMA_CODEC_TYPE_ENCODE))
        {
            pCtx->hostEncConfig.vbInstCommonBuf.size = 0;
            pCtx->hostEncConfig.vbInstCommonBuf.virt_addr = 0;
            pCtx->hostEncConfig.vbSeiMessageBuf.phys_addr = 0;
            pCtx->hostEncConfig.vbVuiBuf.phys_addr = 0;
            pCtx->hostEncConfig.vbUserDataBuf.phys_addr = 0;
            VEN_ERR("%s:%d allocate venc_inst_com buf error.\n", __FUNCTION__, 171);
        }
        else
        {
            pCtx->hostEncConfig.vbVuiBuf.virt_addr = pCtx->hostEncConfig.vbInstCommonBuf.virt_addr;
            pCtx->hostEncConfig.vbVuiBuf.phys_addr = pCtx->hostEncConfig.vbInstCommonBuf.phys_addr;

            pCtx->hostEncConfig.vbSeiMessageBuf.virt_addr =
                pCtx->hostEncConfig.vbVuiBuf.virt_addr + pCtx->hostEncConfig.vbVuiBuf.size;
            pCtx->hostEncConfig.vbSeiMessageBuf.phys_addr =
                pCtx->hostEncConfig.vbVuiBuf.phys_addr + pCtx->hostEncConfig.vbVuiBuf.size;

            pCtx->hostEncConfig.vbUserDataBuf.virt_addr =
                pCtx->hostEncConfig.vbSeiMessageBuf.virt_addr + pCtx->hostEncConfig.vbSeiMessageBuf.size;
            pCtx->hostEncConfig.vbUserDataBuf.phys_addr =
                pCtx->hostEncConfig.vbSeiMessageBuf.phys_addr + pCtx->hostEncConfig.vbSeiMessageBuf.size;
        }
    }
}

static inline int calculateVuiTimingInfo(MhalVencCtx *pCtx)
{
    EncOpenInfo *pstOpenInfo = pCtx->pOpenInfo;
    MS_U32 frame_rate_num = pstOpenInfo->frameRateInfo & 0xffff;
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
    codec3_info_t *pcodec3_device;

    if (pCtx->hostEncConfig.vbVuiBuf.phys_addr == 0)
    {
        pCtx->hostEncConfig.vbVuiBuf.size = 0;
        pCtx->hostEncConfig.vbVuiBuf.virt_addr = 0;
        VEN_ERR("%s:%d vui buf not allocated\n", __FUNCTION__, 336);
        return -1;
    }

    memcpy((void *)pCtx->hostEncConfig.vbVuiBuf.virt_addr, &pCtx->stAvcVuiInfo, pCtx->hostEncConfig.vbVuiBuf.size);

    pcodec3_device = codec3_get_device_info(0);
    pcodec3_device->VencMMACB.Flush((void *)pCtx->hostEncConfig.vbVuiBuf.virt_addr, pCtx->hostEncConfig.vbVuiBuf.size);
    pstOpenPara->vuiRbspDataSize = pCtx->hostEncConfig.vbVuiBuf.size;
    pstOpenPara->vuiRbspDataAddr = pCtx->hostEncConfig.vbVuiBuf.phys_addr;
    pstOpenPara->enable_option |= 0x20;

    return 0;
}

inline void initSeiInfo(MhalVencCtx *pCtx, CodStd eCodecType)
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
    codec3_info_t *pcodec3_device;

    ph26xSei = (SeiMessage *)pCtx->hostEncConfig.vbSeiMessageBuf.virt_addr;
    if (ph26xSei == NULL)
    {
        VEN_ERR("%s:%d sei buf not allocated\n", __FUNCTION__, 379);
        return -1;
    }

    pcodec3_device = codec3_get_device_info(0);
    if (pCtx->pOpenInfo->bitstreamFormat == STD_AVC)
    {
        if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
        {
            ph26xSei->stH264SeiMessage.buffering_priod = pCtx->stH264SeiMessage.buffering_priod;
            pcodec3_device->VencMMACB.Flush(&ph26xSei->stH264SeiMessage.buffering_priod, sizeof(h264_buffering_priod_t));
        }
        else if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
        {
            ph26xSei->stH264SeiMessage.pic_timing = pCtx->stH264SeiMessage.pic_timing;
            pcodec3_device->VencMMACB.Flush(&ph26xSei->stH264SeiMessage.pic_timing, sizeof(h264_pic_timing_t));
        }
    }
    else
    {
        if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_BUFFERING_PERIOD)
        {
            ph26xSei->stH265SeiMessage.buffering_priod = pCtx->stH265SeiMessage.buffering_priod;
            pcodec3_device->VencMMACB.Flush(&ph26xSei->stH265SeiMessage.buffering_priod, sizeof(h265_buffering_priod_t));
        }
        else if (enPayLoadType == E_MHAL_VENC_SEI_TYPE_PIC_TIMING)
        {
            ph26xSei->stH265SeiMessage.pic_timing = pCtx->stH265SeiMessage.pic_timing;
            pcodec3_device->VencMMACB.Flush(&ph26xSei->stH265SeiMessage.pic_timing, sizeof(h265_pic_timing_t));
        }
    }

    return 0;
}

void ResetgopParameter(EncOpenInfo *pEncOP)
{
    EncWaveParam *param = &pEncOP->EncStdParam.waveParam;

    param->gopPresetIdx = 0;

    param->gopParam.customGopSize = 1;
    param->gopParam.picParam[0].picType = PIC_TYPE_P;
    param->gopParam.picParam[0].pocOffset = 1;
    param->gopParam.picParam[0].picQp = 32;
    param->gopParam.picParam[0].refPocL0 = 0;
    param->gopParam.picParam[0].refPocL1 = 0;
    param->gopParam.picParam[0].temporalId = 0;
    param->gopParam.picParam[0].numRefPicL0 = 1;
}

static inline void ResetCtxConfig(MhalVencCtx *pCtx)
{
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    EncOpenInfo *pstOpenPara = pCtx->pOpenInfo;

    phostEncConfig->roi_enable = 0;
    phostEncConfig->bgFps.i_src_frame_rate = 0;
    phostEncConfig->bgFps.i_dst_frame_rate = 0;
    phostEncConfig->preCusQpmapSumQp = 0;
    memset(phostEncConfig->roiIndex, 0, sizeof(phostEncConfig->roiIndex));
    pCtx->encParam.customMapOpt.roiAvgQp = 0;
    pCtx->encParam.customMapOpt.addrCustomMap = 0;

    pstOpenPara->encodeVuiRbsp = 1;
    memset(&phostEncConfig->vbVuiBuf, 0, sizeof(vpuBuffer_t));
    memset(&phostEncConfig->vbSeiMessageBuf, 0, sizeof(vpuBuffer_t));
    memset(&phostEncConfig->vbInstCommonBuf, 0, sizeof(vpuBuffer_t));

    phostEncConfig->p_usr_data = NULL;
    phostEncConfig->i_usr_total_size = 0;
    phostEncConfig->i_usr_size = 0;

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
        pCtx->pshm_inst_info->in_param.rc_bitrate_tolerance = iClip3(0, 15, RC_BITRATE_TOLERANCE);
        pCtx->pshm_inst_info->in_param.u8ChangeRcForceI = !!CHANGE_RC_MODEL_FORCE_I;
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
        pEncOP->u32RealtimeFps = 0;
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
        param->customMDEnable = (HEVC_CUSTOM_MD && bitFormat == STD_HEVC);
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

        param->enReportMvHisto = 0;
        param->reportMvHistoThreshold0 = 10;
        param->reportMvHistoThreshold1 = 20;
        param->reportMvHistoThreshold2 = 30;
        param->reportMvHistoThreshold3 = 40;

        param->s2SearchCenterEnable = 0;
        param->s2SearchCenterXDiv4 = 0;
        param->s2SearchCenterYDiv4 = 0;
        param->s2SearchRangeXDiv4 = 32;
        param->s2SearchRangeYDiv4 = 16;
    }
    else
    {
        VEN_ERR("Invalid codec standard mode: bitFormat(%d) \n", bitFormat);
        return -1;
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
            VEN_ERR("%s:%d Failed to VPU_EncIssueSeqInit() ret(%d)\n", __FUNCTION__, 811, ret);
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
        VEN_ERR("%s:%d FAILED TO ENC_PIC_HDR: ret(%d), SEQERR(%08x)\n", __FUNCTION__, 849, ret,
                InitParam->seqInitErrReason);
        return ret;
    }

    CamOsGetMonotonicTime(&timer);
    VEN_DBG("Time:%lld cnt:%d\n", CodecTimespecDiffNs(&timer_start, &timer) / 1000, TimeoutCnt);

    ctx->fbCount.reconFbNum = InitParam->minFrameBufferCount;
    VEN_INFO("[ENCODER] Required  reconFbCount=%d, srcFbCount=%d, %dx%d\n", InitParam->minFrameBufferCount,
             ctx->fbCount.srcFbNum, ctx->pOpenInfo->picWidth, ctx->pOpenInfo->picHeight);

    return 0;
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

static void hevc_fill_map(int subCtuStartX, int subCtuEndX, int subCtuStartY, int subCtuEndY, int mbWidth, int roiqp,
                          int *pCtuAddr, int *pCtuAddrHor, EncCustomMap *pCustomMapBuf)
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

static inline int check_addr_reasonable(int addr, int size)
{
    if (addr >= size)
    {
        VEN_WRN("check addr(%d) out of range (%d)\n", addr, size);
        return 0;
    }

    return 1;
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

    phostEncConfig->preCusQpmapSumQp = sumQp;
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
    if (phostEncConfig->qpmap_enable)
    {
        if (phostEncConfig->abs_qpmap && pCtx->pOpenInfo->rcMode != RC_MODE_INVALID)
        {
            VEN_WRN("abs qpmap must work with cqp\n");
            phostEncConfig->qpmap_enable = 0;
        }
        else if (!phostEncConfig->abs_qpmap && pCtx->pOpenInfo->rcMode == RC_MODE_INVALID)
        {
            VEN_WRN("no-abs qpmap must work without cqp\n");
            phostEncConfig->qpmap_enable = 0;
        }
    }

    if (phostEncConfig->roi_enable && pCtx->pOpenInfo->rcMode == RC_MODE_INVALID)
    {
        VEN_WRN("roi must work without cqp\n");
        phostEncConfig->roi_enable = 0;
        memset(phostEncConfig->roiIndex, 0, sizeof(phostEncConfig->roiIndex));
        encParam->customMapOpt.roiAvgQp = 0;
        encParam->customMapOpt.addrCustomMap = 0;
        memset(&phostEncConfig->bgFps, 0, sizeof(Bgfps));
    }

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

    if (phostEncConfig->vbHostMapBuf.size)
        phostEncConfig->cusMapAddrStayeFraNum++;
}

int _PutUserData(MhalVencCtx *pCtx, void *pUserData, int size, MHAL_VENC_Idx_e eCmd)
{
    int err = -1;
    HostEncConfig *pEncConfig = &pCtx->hostEncConfig;
    void *dst;
    codec3_info_t *pcodec3_device;

    if (pEncConfig->i_usr_cnt < 1)
    {
        if (pEncConfig->i_usr_total_size - pEncConfig->i_usr_size < size / 2 * 3 + 32)
        {
            if (pEncConfig->i_usr_total_size == 0)
            {
                pEncConfig->p_usr_data = (unsigned char *)pEncConfig->vbUserDataBuf.virt_addr;
                pEncConfig->i_usr_total_size = pEncConfig->vbUserDataBuf.size;
            }
            else
            {
                VEN_ERR("user data no buffer\n");
                return err;
            }
        }

        dst = pEncConfig->p_usr_data + pEncConfig->i_usr_size;

        pEncConfig->i_usr_size += _VenGenSeiNalu(pUserData, size, pEncConfig->i_usr_cnt, dst, eCmd);
        pcodec3_device = codec3_get_device_info(0);
        pcodec3_device->VencMMACB.Flush((void *)pEncConfig->vbUserDataBuf.virt_addr, pEncConfig->i_usr_size);
        pEncConfig->i_usr_cnt++;
        err = 0;
    }

    return err;
}

static MS_S32 CheckInputBuf(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    EncOpenInfo *pstOpenPara = pCtx->pOpenInfo;

    if (pstOpenPara->subFrameSyncEnable && pstInOutBuf->eInputMode == E_MHAL_VENC_INPUT_RING)
    {
        uint32 u32PicH = phostEncConfig->resolution_h;
        uint32 u32RingH = pstInOutBuf->u16RingBufHeight;

        if (((pstOpenPara->subFrameSyncMode == E_RING_BUF_ONE || pstOpenPara->subFrameSyncMode == E_RING_BUF_AUTO)
             && u32RingH < ALIGN(u32PicH, 2))
            || (pstOpenPara->subFrameSyncMode == E_RING_BUF_HALF && u32RingH != ALIGN(u32PicH / 2, 2)))
        {
            VEN_ERR("ring mode %d: %d lines do not fit a picture of %d lines\n", pstOpenPara->subFrameSyncMode, u32RingH,
                    u32PicH);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    if ((pstInOutBuf->u32InputYUVBuf1Stride & 31)
        || pstInOutBuf->u32InputYUVBuf1Stride < ALIGN(phostEncConfig->resolution_w, 32))
    {
        VEN_ERR("input stride %d, need a multiple of 32 and at least the width %d\n", pstInOutBuf->u32InputYUVBuf1Stride,
                phostEncConfig->resolution_w);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

static inline void SetEncPicParam(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf, EncParam *encParam)
{
    EncWaveParam *pWaveParam = &pCtx->pOpenInfo->EncStdParam.waveParam;
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    uint32 frameIdx = pCtx->frameIdx % pWaveParam->intraPeriod;

    encParam->picStreamBufferAddr = pstInOutBuf->phyOutputBuf;
    encParam->picStreamBufferSize = pstInOutBuf->u32OutputBufSize;

    encParam->srcIdx = pstInOutBuf->u16FrameIdx;
    encParam->srcEndFlag = 0;
    encParam->sourceFrame->stride = pstInOutBuf->u32InputYUVBuf1Stride;
    encParam->sourceFrame->bufY = pstInOutBuf->phyInputYUVBuf1 + phostEncConfig->crop_x
                                  + encParam->sourceFrame->stride * pstInOutBuf->u16RingBufStartline
                                  + phostEncConfig->crop_y * encParam->sourceFrame->stride;
    encParam->sourceFrame->bufCb = pstInOutBuf->phyInputYUVBuf2 + phostEncConfig->crop_x
                                   + phostEncConfig->crop_y * encParam->sourceFrame->stride / 2
                                   + encParam->sourceFrame->stride * pstInOutBuf->u16RingBufStartline / 2;
    encParam->sourceFrame->bufCr = -1;
    encParam->sourceFrame->cbcrInterleave = 1;
    encParam->sourceFrame->sourceLBurstEn = 0;
    encParam->skipPicture = 0;
    encParam->forceAllCtuCoefDropEnable = 0;

    encParam->forcePicQpEnable = (pCtx->pOpenInfo->rcMode == RC_MODE_UBR);
    encParam->forcePicQpI = iClip3(pWaveParam->minQpI, pWaveParam->maxQpI, pstInOutBuf->stUserRcFrame.u8FrameQP);
    encParam->forcePicQpP = iClip3(pWaveParam->minQpP, pWaveParam->maxQpP, pstInOutBuf->stUserRcFrame.u8FrameQP);
    encParam->forcePicQpB = iClip3(pWaveParam->minQpB, pWaveParam->maxQpB, pstInOutBuf->stUserRcFrame.u8FrameQP);
    encParam->u32PicTargetBits = pstInOutBuf->stUserRcFrame.u32PicTargetBits;
    if (pstInOutBuf->bRequestI || pCtx->frameIdx == 0)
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
        VEN_DBG("%s:%d addr=0x%llx data=0x%x.\n", __FUNCTION__, 1255, encParam->prefix_sei_message.sei_data_addr,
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

    if (pstInOutBuf->u32Gradient)
        encParam->u16Gradient = (pstInOutBuf->u32Gradient > 0xffff) ? 0x7fff : pstInOutBuf->u32Gradient;
    else
        encParam->u16Gradient = 0xffff;

    encParam->s8QpOffset = pCtx->s8QpOffset;
    pCtx->s8QpOffset = 0;
    encParam->u16RingBufHeight = pstInOutBuf->u16RingBufHeight;
    encParam->u16RingBufStartLine = pstInOutBuf->u16RingBufStartline;
    encParam->u32FrmSeqNum = pstInOutBuf->u32SourceSeqNum;
}

static inline RingBufMode RingBufModeApi2Drv(MHAL_VENC_RingBufferMode_e ApiRingBufMode)
{
    switch (ApiRingBufMode)
    {
        case E_MHAL_VENC_RING_BUFFER_ONE:
            return E_RING_BUF_ONE;
        case E_MHAL_VENC_RING_BUFFER_HALF:
            return E_RING_BUF_HALF;
        case E_MHAL_VENC_RING_BUFFER_TWO:
            return E_RING_BUF_TWO;
        case E_MHAL_VENC_RING_BUFFER_AUTO:
            return E_RING_BUF_AUTO;
        default:
            return E_RING_BUF_ONE;
    }
}

MS_U32 _UpdateVencDynamicSramInfo(MhalVencCtx *pCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    CodecInst *pInstance = pCtx->pHandle;
    EncInfo *pEncInfo = &pInstance->CodecInfo->encInfo;

    if (pstInOutBuf->stImiInfo.eImiMode == E_MHAL_VCODEC_IMI_MODE_DYNAMIC)
    {
        SecAxiUse *pSecAxiUse = &pCtx->hostEncConfig.secAxiUse;
        codec3_info_t *pstCodec3Device = codec3_get_device_info(0);

        if (pstInOutBuf->stImiInfo.stImiBuffer.u32Size
            < _CalculateMaxVencSramSize(pCtx->pOpenInfo->picWidth, pstCodec3Device->VencHwRingBlockOpt.skip_vlc_en))
        {
            VEN_ERR("%s:%d error sram addr=0x%llx, size=0x%x max size=0x%x,0x%x.\n", __FUNCTION__, 1336,
                    pstInOutBuf->stImiInfo.stImiBuffer.u64phyAddress, pstInOutBuf->stImiInfo.stImiBuffer.u32Size,
                    pstCodec3Device->u32VencMaxSramSize,
                    _CalculateMaxVencSramSize(pCtx->pOpenInfo->picWidth, pstCodec3Device->VencHwRingBlockOpt.skip_vlc_en));
            return E_MHAL_ERR_NOMEM;
        }

        pSecAxiUse->u.wave.useEncLfEnable = pSecAxiUse->u.wave.useEncRdoEnable = 1;
        VPU_EncGiveCommand(pCtx->pHandle, SET_SEC_AXI, pSecAxiUse);

        pEncInfo->IMIBufferInfo.eImiMode = E_CODEC3_IMI_MODE_DYNAMIC;
        pEncInfo->IMIBufferInfo.bufBase = pstInOutBuf->stImiInfo.stImiBuffer.u64phyAddress;
        pEncInfo->IMIBufferInfo.bufSize = pstInOutBuf->stImiInfo.stImiBuffer.u32Size;
    }
    else
    {
        VEN_ERR("%s:%d not support eImiMode=%d.\n", __FUNCTION__, 1351, pstInOutBuf->stImiInfo.eImiMode);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    return 0;
}

static inline int MHAL_VENC_AllocWorkBuf(MhalVencCtx *pCtx)
{
    int s32Ret = 0;
    CodecInst *pInstance = pCtx->pHandle;
    EncInfo *pEncInfo = &pInstance->CodecInfo->encInfo;
    char szBufName[64] = {0};
    MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();

    pEncInfo->vbWork.size = 0x21000;

    pCtx->stMiuProtectBuf.size = 0x31000;
    pCtx->stMiuProtectBuf.phys_addr = 0;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%s_%d", "ven_work", "ven_task", pCtx->u8CtxId);
    if (pVcodecAttr->bMiuProtectHeapValid
        && !_codec3_allocate_MMA_alloc(NULL, &pCtx->stMiuProtectBuf, pVcodecAttr->u8MMAHeapName, szBufName, 1,
                                       MMA_CODEC_TYPE_ENCODE))
    {
        pEncInfo->vbWork.phys_addr = pCtx->stMiuProtectBuf.phys_addr;
        pEncInfo->vbWork.virt_addr = pCtx->stMiuProtectBuf.virt_addr;
        VEN_INFO("%s:%d protect_chn=%d addr=%x, VA=0x%x,size=0x%x.\n", __FUNCTION__, 1373,
                 pVcodecAttr->u32VencMaxMiuProtectChn, pCtx->stMiuProtectBuf.phys_addr,
                 pCtx->stMiuProtectBuf.virt_addr, pCtx->stMiuProtectBuf.size);
        pCtx->pshm_inst_info = (shm_inst_t *)(pEncInfo->vbWork.virt_addr + 0x20000);
        pCtx->bMiuProtectBufFlag = 1;
    }
    else
    {
        VEN_INFO("%s:%d bMiuProtectHeapValid=%d protect_chn=%d, codec heap no mem, use mma heap.\n", __FUNCTION__,
                 1378, GetMhalVcodecAttr()->bMiuProtectHeapValid, pVcodecAttr->u32VencMaxMiuProtectChn);
        pCtx->stMiuProtectBuf.phys_addr = -1;
        pCtx->stMiuProtectBuf.virt_addr = 0;
        pCtx->bMiuProtectBufFlag = 0;

        CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "ven_work", pCtx->u8CtxId);
        if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbWork, szBufName, MMA_CODEC_TYPE_ENCODE,
                                       1)
            < 0)
        {
            VEN_ERR("alloc %s memory failed\n", szBufName);
            pEncInfo->vbWork.phys_addr = 0;
            pEncInfo->vbWork.size = 0;
            pEncInfo->vbWork.virt_addr = 0;
            return -1;
        }
        pCtx->pshm_inst_info = (shm_inst_t *)(pEncInfo->vbWork.virt_addr + 0x20000);
    }

    return s32Ret;
}

static inline int MHAL_VENC_AllocMemory(MhalVencCtx *pCtx)
{
    CodecInst *pInstance = pCtx->pHandle;
    EncInfo *pEncInfo = &pInstance->CodecInfo->encInfo;
    EncOpenInfo *pOpenParam = pEncInfo->openInfo;
    int i;
    int frameBufNum = pCtx->InitParam.minFrameBufferCount;
    EncOpenInfo *pstOpenPara = pCtx->pOpenInfo;
    uint32 reconFbStride = VPU_ALIGN32(pstOpenPara->picWidth);
    uint32 reconFbHeight = VPU_ALIGN16(pstOpenPara->picHeight + (pOpenParam->inPlaceBufferMode ? 256 : 0));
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
        pCtx->stReconBufInfo[i].size = reconFbStride * reconFbHeight * 3 / 2;
        if (pstOpenPara->inPlaceBufferMode && (pCtx->pOpenInfo->picWidth % 32 > 0)
            && (pCtx->pOpenInfo->picWidth % 32 <= 16))
        {
            pOpenParam->reservedBufSize = reconFbStride * 4;
            pCtx->stReconBufInfo[i].size += pOpenParam->reservedBufSize;
        }
        else
        {
            pOpenParam->reservedBufSize = 0;
        }
        pCtx->stReconBufInfo[i].size = VPU_ALIGN4096(pCtx->stReconBufInfo[i].size);
        CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "ven_rec", pCtx->u8CtxId, i);
        if (codec3_allocate_dma_memory(pCtx, pCtx->pOpenInfo->coreIdx, &pCtx->stReconBufInfo[i], szBufName,
                                       MMA_CODEC_TYPE_ENCODE, 0))
        {
            int j;

            for (j = 0; j < frameBufNum; j++)
            {
                if (pCtx->stReconBufInfo[j].phys_addr)
                {
                    codec3_free_dma_memory(pCtx, pCtx->pOpenInfo->coreIdx, &pCtx->stReconBufInfo[j],
                                           MMA_CODEC_TYPE_ENCODE);
                }
            }
            memset(pCtx->stReconFb, 0, sizeof(pCtx->stReconFb));
            VEN_ERR("stReconBuf.size: 0x%x.\n", pCtx->stReconBufInfo[i].size);
            return -1;
        }
        pCtx->stReconFb[i].bufY = pCtx->stReconBufInfo[i].phys_addr;
        pCtx->stReconFb[i].bufCb = (PhyAddr)-1;
        pCtx->stReconFb[i].bufCr = (PhyAddr)-1;
        pCtx->stReconFb[i].size = pCtx->stReconBufInfo[i].size;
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

    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "ven_mv", pCtx->u8CtxId);
    if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufMV, szBufName, MMA_CODEC_TYPE_ENCODE, 0)
        < 0)
    {
        VEN_ERR("alloc %s memory failed\n", szBufName);
        pEncInfo->vpuBufMV.phys_addr = 0;
        pEncInfo->vpuBufMV.size = 0;
        pEncInfo->vpuBufMV.virt_addr = 0;
        return -1;
    }

    pEncInfo->vpuBufFbcYTbl.phys_addr = 0;
    pEncInfo->vpuBufFbcYTbl.size = ((fbcYTblSize * count + 4095) & ~4095) + 4096;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "ven_fcty", pCtx->u8CtxId);
    if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufFbcYTbl, szBufName,
                                   MMA_CODEC_TYPE_ENCODE, 0)
        < 0)
    {
        VEN_ERR("alloc %s memory failed\n", szBufName);
        pEncInfo->vpuBufFbcYTbl.phys_addr = 0;
        pEncInfo->vpuBufFbcYTbl.size = 0;
        pEncInfo->vpuBufFbcYTbl.virt_addr = 0;
        return -1;
    }

    pEncInfo->vpuBufFbcCTbl.phys_addr = 0;
    pEncInfo->vpuBufFbcCTbl.size = ((fbcCTblSize * count + 4095) & ~4095) + 4096;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "ven_fctc", pCtx->u8CtxId);
    if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufFbcCTbl, szBufName,
                                   MMA_CODEC_TYPE_ENCODE, 0)
        < 0)
    {
        VEN_ERR("alloc %s memory failed\n", szBufName);
        pEncInfo->vpuBufFbcCTbl.phys_addr = 0;
        pEncInfo->vpuBufFbcCTbl.size = 0;
        pEncInfo->vpuBufFbcCTbl.virt_addr = 0;
        return -1;
    }

    if (pOpenParam->bitstreamFormat == STD_AVC)
        subSampledSize = WAVE5_AVC_SUBSAMPLED_ONE_SIZE(bufWidth, bufHeight);
    else
        subSampledSize = WAVE5_SUBSAMPLED_ONE_SIZE(bufWidth, bufHeight);

    pEncInfo->vbSubSamBuf.size = ((subSampledSize * count + 4095) & ~4095) + 4096;
    pEncInfo->vbSubSamBuf.phys_addr = 0;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "ven_rdo", pCtx->u8CtxId);
    if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbSubSamBuf, szBufName,
                                   MMA_CODEC_TYPE_ENCODE, 0)
        < 0)
    {
        VEN_ERR("alloc %s memory failed\n", szBufName);
        pEncInfo->vbSubSamBuf.phys_addr = 0;
        pEncInfo->vbSubSamBuf.size = 0;
        pEncInfo->vbSubSamBuf.virt_addr = 0;
        return -1;
    }

    pEncInfo->vbTask.size = VPU_ALIGN4096(pEncInfo->paramBufSize * 3);
    pEncInfo->vbTask.phys_addr = 0;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "ven_task", pCtx->u8CtxId);

    if (pCtx->bMiuProtectBufFlag && pCtx->stMiuProtectBuf.size >= pEncInfo->vbWork.size + pEncInfo->vbTask.size)
    {
        pEncInfo->vbTask.phys_addr = pCtx->stMiuProtectBuf.phys_addr + pEncInfo->vbWork.size;
        pEncInfo->vbTask.virt_addr = pCtx->stMiuProtectBuf.virt_addr + pEncInfo->vbWork.size;
        pCtx->bMiuProtectTaskBufFlag = 1;
        VEN_INFO("%s:%d pEncInfo->vbTask addr=%x, VA=0x%x,size=0x%x.\n", __FUNCTION__, 1539,
                 pEncInfo->vbTask.phys_addr, pEncInfo->vbTask.virt_addr, pEncInfo->vbTask.size);
    }
    else
    {
        if (pCtx->bMiuProtectBufFlag)
            VEN_WRN("%s:%d miu protect buffer allocated but is not enough, need modify config of venc3.0 driver!!!!!",
                    __FUNCTION__, 1543);

        pCtx->bMiuProtectTaskBufFlag = 0;
        if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbTask, szBufName,
                                       MMA_CODEC_TYPE_ENCODE, 1)
            < 0)
        {
            VEN_ERR("alloc %s memory failed\n", szBufName);
            pEncInfo->vbTask.phys_addr = 0;
            pEncInfo->vbTask.size = 0;
            pEncInfo->vbTask.virt_addr = 0;
            return -1;
        }
    }

    return 0;
}

static inline int MHAL_VENC_ReleaseMemory(MhalVencCtx *pCtx)
{
    int i;
    CodecInst *pInstance = pCtx->pHandle;
    EncInfo *pEncInfo = &pInstance->CodecInfo->encInfo;
    MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();

    if (pEncInfo->vbScratch.size)
        codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbScratch, MMA_CODEC_TYPE_ENCODE);

    if (!pCtx->bMiuProtectBufFlag && pEncInfo->vbWork.size)
        codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbWork, MMA_CODEC_TYPE_ENCODE);

    if (pCtx->bMiuProtectBufFlag)
        _codec3_allocate_MMA_free(pCtx, &pCtx->stMiuProtectBuf, MMA_CODEC_TYPE_ENCODE, pVcodecAttr->u8MMAHeapName);

    if (pEncInfo->vpuBufFrame.size)
    {
        if (pEncInfo->frmAllocateExt == 0)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufFrame, MMA_CODEC_TYPE_ENCODE);
    }

    if (pInstance->codecMode == W_HEVC_ENC || pInstance->codecMode == W_AVC_ENC || pInstance->codecMode == W_SVAC_ENC)
    {
        if (pEncInfo->vbSubSamBuf.size)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbSubSamBuf, MMA_CODEC_TYPE_ENCODE);

        if (pEncInfo->vpuBufMV.size)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufMV, MMA_CODEC_TYPE_ENCODE);

        if (pEncInfo->vpuBufFbcYTbl.size)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufFbcYTbl, MMA_CODEC_TYPE_ENCODE);

        if (pEncInfo->vpuBufFbcCTbl.size)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufFbcCTbl, MMA_CODEC_TYPE_ENCODE);
    }

    if (pEncInfo->vpuBufPPU.size)
    {
        if (pEncInfo->ppuAllocateExt == 0)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vpuBufPPU, MMA_CODEC_TYPE_ENCODE);
    }

    if (pEncInfo->vbSubSampFrame.size)
        codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbSubSampFrame, MMA_CODEC_TYPE_ENCODE);
    if (pEncInfo->vbMvcSubSampFrame.size)
        codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbMvcSubSampFrame, MMA_CODEC_TYPE_ENCODE);

    if ((!pCtx->bMiuProtectBufFlag || !pCtx->bMiuProtectTaskBufFlag) && pEncInfo->vbTask.size)
        codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pEncInfo->vbTask, MMA_CODEC_TYPE_ENCODE);

    for (i = 0; i < pCtx->InitParam.minFrameBufferCount; i++)
    {
        if (pCtx->stReconBufInfo[i].phys_addr)
        {
            codec3_free_dma_memory(pCtx, pCtx->pOpenInfo->coreIdx, &pCtx->stReconBufInfo[i], MMA_CODEC_TYPE_ENCODE);
        }
    }

    if (pCtx->hostEncConfig.vbInstCommonBuf.phys_addr && pCtx->hostEncConfig.vbInstCommonBuf.virt_addr)
    {
        _codec3_allocate_MMA_free(pCtx, &pCtx->hostEncConfig.vbInstCommonBuf, MMA_CODEC_TYPE_ENCODE, NULL);
        VEN_DBG("[%s %d] free vbVuiBuf\n", __FUNCTION__, 1617);
    }

    return 0;
}

static MHAL_VENC_REF_TYPE_e MHAL_VENC_CalcRefType(MhalVencCtx *pCtx, int picType, uint8 bEncDone)
{
    EncWaveParam *pWaveParam = &pCtx->pOpenInfo->EncStdParam.waveParam;
    int intra_period_idx = pCtx->frameIdx % pWaveParam->intraPeriod;
    HostEncConfig *phostEncConfig = &pCtx->hostEncConfig;
    MHAL_VENC_REF_TYPE_e eRefType;

    if (bEncDone)
    {
        intra_period_idx = (intra_period_idx > 0) ? (intra_period_idx - 1) : (pWaveParam->intraPeriod - 1);
    }

    if ((bEncDone && picType == PIC_TYPE_I) || (!bEncDone && intra_period_idx == 0))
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
    }
    else
    {
        if (phostEncConfig->useAsLongtermPeriod > 0 || phostEncConfig->refLongtermPeriod > 0)
        {
            if (intra_period_idx % phostEncConfig->refLongtermPeriod == 0)
            {
                if (phostEncConfig->longterm_pred_enable
                    && intra_period_idx % pWaveParam->intraPeriod != phostEncConfig->refLongtermPeriod)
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

MS_S32 MHAL_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev)
{
    MhalCodecDev *venc_dev = MHAL_VENC_Get_GDev();
    codec3_info_t *pcodec3_device;
    MS_S32 s32Ret;

    if (venc_dev && venc_dev->b_vpuInit)
    {
        venc_dev->i_users++;
        *phDev = venc_dev;
        return 0;
    }

    if (venc_dev == NULL)
    {
        venc_dev = MHAL_VENC_Alloc_GDev();
        if (venc_dev == NULL)
        {
            VEN_ERR("[%s %d] allocate mem fail.\n", __FUNCTION__, 1693);
            return E_MHAL_ERR_NOMEM;
        }
    }

    pcodec3_device = codec3_get_device_info(0);
    pcodec3_device->bVencDevReset = 0;

    VEN_DBG("[%s %d] g_venc_dev->i_users=%d\n", __FUNCTION__, 1702, venc_dev->i_users);
    if (!pcodec3_device->VencMMACB.Alloc || !pcodec3_device->VencMMACB.Free || !pcodec3_device->VencMMACB.Map
        || !pcodec3_device->VencMMACB.Unmap || !pcodec3_device->VencMMACB.Flush)
    {
        VEN_ERR("venc MMA callback function is NULL!\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    VencProcInit(venc_dev);

    CamOsMutexLock(&g_codec_dev_mutex);

    if (venc_dev->inst_cnt == 0 && (venc_dev->venc_dev == NULL || !venc_dev->venc_dev->b_vpuinit))
    {
        codec_miu_protect_enable(&pcodec3_device->VencMMACB);
        venc_dev_init(venc_dev, 0);
        if (codec_dev_preset())
        {
            VEN_ERR("%s:%d codec_dev_preset error.\n", __FUNCTION__, 1718);
            s32Ret = E_MHAL_ERR_NOT_CONFIG;
            goto undo;
        }
        memset(venc_dev->dev_stat.u32ResetNum, 0, sizeof(venc_dev->dev_stat.u32ResetNum));
        if (codec_load_firmware() < 0)
        {
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>>venc load firmware fail<<<<<<<<<<<<<<<<<<\n");
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            s32Ret = E_MHAL_ERR_NOT_SUPPORT;
            goto undo;
        }
        venc_dev->venc_dev->b_vpuinit = 1;
    }

    CamOsMutexUnlock(&g_codec_dev_mutex);

    venc_dev->pshm_dev_info = (shm_dev_t *)pcodec3_device->devshm_vdb.virt_addr;
    *phDev = venc_dev;
    venc_dev->i_users++;
    venc_dev->b_vpuInit = 1;

    return 0;

undo:
    venc_dev_deinit(venc_dev);
    codec_miu_protect_disable(&pcodec3_device->VencMMACB);
    CamOsMutexUnlock(&g_codec_dev_mutex);
    VencProcDeInit(venc_dev);
    return s32Ret;
}

MS_S32 MHAL_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    MhalCodecDev *mdev = (MhalCodecDev *)hDev;
    MhalCodecDev *mdev_venc = MHAL_VENC_Get_GDev();
    struct venc_device *venc_dev;
    MHAL_ErrCode_e eError = 0;
    RetType ret;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    VEN_DBG("[%s %d]\n", __FUNCTION__, 1756);
    if (mdev && mdev_venc && mdev == mdev_venc)
    {
        mdev->i_users--;
        venc_dev = mdev->venc_dev;
        VEN_DBG("[%s %d] mdev->i_users=%d mdev->b_vpuInit=%d\n", __FUNCTION__, 1761, mdev->i_users, mdev->b_vpuInit);

        if (mdev->i_users == 0 && mdev->b_vpuInit)
        {
            CamOsMutexLock(&g_codec_dev_mutex);

            if (venc_dev && venc_dev->inst_cnt == 0 && venc_dev->b_vpuinit)
            {
                VENC_SETREG16(0xFD2C5284, 0xFE);
                venc_dev_deinit(mdev);
                ret = VPU_DeInit(0);
                if (ret != RETCODE_SUCCESS)
                {
                    VEN_ERR("Failed to vpu deinit, ret: 0x%08x.\n", ret);
                    CamOsMutexUnlock(&g_codec_dev_mutex);
                    return E_MHAL_ERR_NOT_SUPPORT;
                }

                venc_dev->b_vpuinit = 0;

                codec_miu_protect_disable(&pcodec3_device->VencMMACB);
            }

            CamOsMutexUnlock(&g_codec_dev_mutex);

            VEN_INFO("[%s %d] VPU_IsInit=0x%x\n", __FUNCTION__, 1789, VPU_IsInit(0));
            mdev->b_vpuInit = 0;
            VencProcDeInit(mdev);
            mdev->pshm_dev_info = NULL;
            memset(&pcodec3_device->VencMMACB, 0, sizeof(EncMMACB));
            mdev->ISR_CB = NULL;
            mdev->RESET_CB = NULL;
        }
    }
    else
    {
        VEN_ERR("[%s %d]dev:%p %p\n", __FUNCTION__, 1809, hDev, mdev_venc);
        eError = E_MHAL_ERR_NULL_PTR;
    }

    return eError;
}

MS_S32 MHAL_VENC_Wrapper_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = 0;
    MHAL_VENC_MMA_CB_t *pVEncMMACB;
    codec3_info_t *pcodec3_device;
    MHAL_VCODEC_ISR_CB_t *pVencIsrCB;
    MHAL_VCODEC_RESET_CB_t *pVencResetCB;

    pcodec3_device = codec3_get_device_info(0);

    switch (eType)
    {
        case E_MHAL_VENC_MMA_CB:
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            pVEncMMACB = (MHAL_VENC_MMA_CB_t *)pstParam;
            if (!pVEncMMACB->Map || !pVEncMMACB->Unmap || !pVEncMMACB->AllocMma || !pVEncMMACB->FreeMma
                || !pVEncMMACB->Flush)
            {
                VEN_ERR("venc MMA callback function is NULL!\n");
                return E_MHAL_ERR_NULL_PTR;
            }

            pcodec3_device->VencMMACB.Alloc = pVEncMMACB->AllocMma;
            pcodec3_device->VencMMACB.Free = pVEncMMACB->FreeMma;
            pcodec3_device->VencMMACB.Map = pVEncMMACB->Map;
            pcodec3_device->VencMMACB.Unmap = pVEncMMACB->Unmap;
            pcodec3_device->VencMMACB.Flush = pVEncMMACB->Flush;
            pcodec3_device->VencMMACB.GetMMaHeapName = pVEncMMACB->GetMMaHeapName;
            pcodec3_device->VencMMACB.SetMiuProtectMMa = pVEncMMACB->SetMiuProtectMMa;
            break;

        case E_MHAL_VENC_ISR_CB:
        {
            MhalCodecDev *mdev = (MhalCodecDev *)hDev;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            pVencIsrCB = (MHAL_VCODEC_ISR_CB_t *)pstParam;
            if (VEN_CHECK_VERSION(pVencIsrCB, MHAL_VCODEC_ISR_CB_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (hDev)
                mdev->ISR_CB = pVencIsrCB->IsrCB;
            break;
        }

        case E_MHAL_VENC_MAX_ENCODE_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pVencMaxRes;
            MhalCodecDev *g_mhal_dev = MHAL_VENC_Get_GDev();

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            if (g_mhal_dev && g_mhal_dev->b_vpuInit)
            {
                VEN_KMSG("venc dev created, not support set E_MHAL_VENC_MAX_ENCODE_RESOLUTION, pls set before createdev\n");
                break;
            }

            pVencMaxRes = (MHAL_VENC_Resoluton_t *)pstParam;
            if (pVencMaxRes->u32Width <= 8192 && pVencMaxRes->u32Width * pVencMaxRes->u32Height <= 8192 * 4096)
            {
                pcodec3_device->VencMaxSupportRes.Width = pVencMaxRes->u32Width;
                pcodec3_device->VencMaxSupportRes.Height = pVencMaxRes->u32Height;
            }
            else
            {
                VEN_WRN("illegal w&h (%d %d). will use default val (%d %d)\n", pVencMaxRes->u32Width,
                        pVencMaxRes->u32Height, 4096, 2176);
                pcodec3_device->VencMaxSupportRes.Width = 4096;
                pcodec3_device->VencMaxSupportRes.Height = 2176;
            }
            break;
        }

        case E_MHAL_VENC_CLK:
        case E_MHAL_VENC_CLK_2NDPU:
        case E_MHAL_VENC_CLK_AXI:
            VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __func__);
            break;

        case E_MHAL_VENC_SET_FW_PATH:
        {
            char *path;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            path = (char *)pstParam;
            if (strlen(path) > sizeof(g_codec_fw_path) - 1)
            {
                VEN_ERR("wf_path  size(%d) overflow max_length:%d\n", strlen(path), sizeof(g_codec_fw_path) - 1);
            }
            else
            {
                strncpy(g_codec_fw_path, path, sizeof(g_codec_fw_path) - 1);
            }
            break;
        }

        case E_MHAL_VENC_HW_RESET:
        {
            int ret;
            MhalCodecDev *mdev = (MhalCodecDev *)hDev;
            MHAL_VCODEC_DevReset_t *pstResetPara = (MHAL_VCODEC_DevReset_t *)pstParam;

            if (pstParam == NULL || hDev == NULL)
                return E_MHAL_ERR_NULL_PTR;

            if (VEN_CHECK_VERSION(pstResetPara, MHAL_VCODEC_DevReset_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            VEN_WRN("venc recover flag %d, Dev reset %d\n", mdev->enErrState, pcodec3_device->bVencDevReset);
            CamOsMutexLock(&g_codec_dev_mutex);
            mdev->dev_stat.u32ResetNum[mdev->enErrState]++;
            if (mdev->enErrState == CODEC_ERR_ENC && !pcodec3_device->bVencDevReset)
            {
                codec_dev_resume();
                pstResetPara->eResetResult = E_MHAL_VCODEC_RESET_SUCCEED;
            }
            else
            {
                ret = codec_dev_reset(mdev, CODEC_VENC_RESET);
                if (ret == 1)
                {
                    VEN_WRN("venc recover wait fb\n");
                    pstResetPara->eResetResult = E_MHAL_VCODEC_RESET_WAIT_CB;
                }
                else if (ret == 0)
                {
                    pstResetPara->eResetResult = E_MHAL_VCODEC_RESET_SUCCEED;
                    VEN_WRN("venc recover succeed\n");
                }
                else
                {
                    pstResetPara->eResetResult = E_MHAL_VCODEC_RESET_FAIL;
                    VEN_WRN("venc recover fail\n");
                }
            }
            mdev->enErrState = CODEC_ERR_NONE;
            CamOsMutexUnlock(&g_codec_dev_mutex);
            break;
        }

        case E_MHAL_VENC_DEV_HW_PRERESET:
        {
            int s32Ret;
            MHAL_VCODEC_DevPreReset_t *pstPreResetPara = (MHAL_VCODEC_DevPreReset_t *)pstParam;

            VEN_WRN("venc pre reset\n");
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            if (VEN_CHECK_VERSION(pstPreResetPara, MHAL_VCODEC_DevPreReset_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            CamOsMutexLock(&g_codec_dev_mutex);
            s32Ret = codec_dev_reset(hDev, CODEC_VENC_PRE_RESET);
            if (s32Ret == 1)
            {
                VEN_WRN("venc pre recover wait cb\n");
                pstPreResetPara->ePreResetResult = E_MHAL_VCODEC_PRE_RESET_WAIT_CB;
            }
            else if (s32Ret == 0)
            {
                VEN_WRN("venc pre recover succeed\n");
                pstPreResetPara->ePreResetResult = E_MHAL_VCODEC_PRE_RESET_SUCCEED;
            }
            else
            {
                pstPreResetPara->ePreResetResult = E_MHAL_VCODEC_PRE_RESET_FAIL;
                VEN_WRN("venc pre recover fail\n");
            }
            CamOsMutexUnlock(&g_codec_dev_mutex);
            break;
        }

        case E_MHAL_VENC_RESET_CB:
        {
            MhalCodecDev *mdev = (MhalCodecDev *)hDev;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            pVencResetCB = (MHAL_VCODEC_RESET_CB_t *)pstParam;
            if (VEN_CHECK_VERSION(pVencResetCB, MHAL_VCODEC_RESET_CB_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (hDev)
                mdev->RESET_CB = pVencResetCB->ResetCB;
            break;
        }

        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            eError = E_MHAL_ERR_ILLEGAL_PARAM;
            break;
    }

    return eError;
}

MS_S32 MHAL_VENC_Wrapper_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MhalCodecDev *mdev = (MhalCodecDev *)hDev;
    MHAL_ErrCode_e eError = 0;
    MHAL_VENC_ParamInt_t *pVEncInt;
    MHAL_VENC_ResolutionAlign_t *pVEncResolutionAlign;
    MHAL_VENC_ResolutionSpec_t *pVEncResolutionSpec;

    VEN_DBG("[%s %d] >>>\n", __FUNCTION__, 2061);

    if (eType == E_MHAL_VENC_CLK || eType == E_MHAL_VENC_CLK_2NDPU || eType == E_MHAL_VENC_CLK_AXI)
    {
        VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __func__);
        return 0;
    }

    switch (eType)
    {
        case E_MHAL_VENC_HW_IRQ_NUM:
            pVEncInt = (MHAL_VENC_ParamInt_t *)pstParam;
            if (pVEncInt == NULL || mdev == NULL || mdev->venc_dev == NULL)
            {
                VEN_ERR("get device failed \n");
                return E_MHAL_ERR_NULL_PTR;
            }

            pVEncInt->u32Val = mdev->venc_dev->mhe_irq;
            break;

        case E_MHAL_VENC_HW_RESOLUTION_ALIGN:
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            pVEncResolutionAlign = (MHAL_VENC_ResolutionAlign_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncResolutionAlign, MHAL_VENC_ResolutionAlign_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            memset(pVEncResolutionAlign, 0, sizeof(MHAL_VENC_ResolutionAlign_t));

            pVEncResolutionAlign->u32AlignW = 8;
            pVEncResolutionAlign->u32AlignH = 2;
            pVEncResolutionAlign->u32AlignCropX = 16;
            pVEncResolutionAlign->u32AlignCropY = 16;
            pVEncResolutionAlign->u32AlignCropW = 8;
            pVEncResolutionAlign->u32AlignCropH = 2;
            pVEncResolutionAlign->u32AlignBufW = 32;
            pVEncResolutionAlign->u32AlignBufH = 32;

            pVEncResolutionAlign->tInputNormal.u32AlignBufW = 32;
            pVEncResolutionAlign->tInputNormal.u32AlignBufH = 32;

            pVEncResolutionAlign->tInputRing.u32AlignBufW = 32;
            pVEncResolutionAlign->tInputRing.u32AlignBufH = 2;
            pVEncResolutionAlign->tInputRing.u16AlignRingBufHeight = 2;
            break;

        case E_MHAL_VENC_HW_RESOLUTION_SPEC:
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            pVEncResolutionSpec = (MHAL_VENC_ResolutionSpec_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncResolutionSpec, MHAL_VENC_ResolutionSpec_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            memset(pVEncResolutionSpec, 0, sizeof(MHAL_VENC_ResolutionSpec_t));

            pVEncResolutionSpec->u32MinWidth = 256;
            pVEncResolutionSpec->u32MinHeight = 128;
            pVEncResolutionSpec->u32MaxWidth = 8192;
            pVEncResolutionSpec->u32MaxPixel = 8192 * 4096;
            break;

        case E_MHAL_VENC_EXTRA_CAPABILITY:
        {
            MHAL_VENC_EXTRA_CAPABILITY_t *pVEncExtraCapability;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            pVEncExtraCapability = (MHAL_VENC_EXTRA_CAPABILITY_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncExtraCapability, MHAL_VENC_EXTRA_CAPABILITY_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            memset(pVEncExtraCapability, 0, sizeof(MHAL_VENC_EXTRA_CAPABILITY_t));

            pVEncExtraCapability->bExternalRingSupport = TRUE;

            pVEncExtraCapability->u8MaxCountPerChn = 1;
            pVEncExtraCapability->bParallelChannelInqueue = TRUE;
            break;
        }

        case E_MHAL_VENC_DEV_SW_SPEC:
        {
            MHAL_VENC_DEV_SW_SPEC_t *pVEncSWSpec;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;

            pVEncSWSpec = (MHAL_VENC_DEV_SW_SPEC_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncSWSpec, MHAL_VENC_DEV_SW_SPEC_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            memset(pVEncSWSpec, 0, sizeof(MHAL_VENC_DEV_SW_SPEC_t));

            pVEncSWSpec->u32MaxQp = 48;
            pVEncSWSpec->u32MinQp = 12;
            pVEncSWSpec->s32RelativeQpMax = 31;
            pVEncSWSpec->s32RelativeQpMin = -32;
            break;
        }

        case E_MHAL_VENC_DEV_MAX_SRAM_SIZE:
        {
            MHAL_VENC_ParamInt_t *pVEncParam = (MHAL_VENC_ParamInt_t *)pstParam;
            MhalCodecDev *g_mhal_dev = MHAL_VENC_Get_GDev();
            codec3_info_t *pstCodec3Device = codec3_get_device_info(0);

            if (pVEncParam == NULL)
            {
                VEN_ERR("%s:%d pVEncParam is null.\n", __FUNCTION__, 2189);
                return E_MHAL_ERR_NULL_PTR;
            }

            if (g_mhal_dev == NULL || g_mhal_dev->b_vpuInit == 0)
            {
                VEN_KMSG("venc dev not created, not support get E_MHAL_VENC_DEV_MAX_SRAM_SIZE, pls set after createdev\n");
                return E_MHAL_ERR_SYS_NOTREADY;
            }

            if (VEN_CHECK_VERSION(pVEncParam, MHAL_VENC_ParamInt_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVEncParam->stVerCtl.u32Size = sizeof(MHAL_VENC_ParamInt_t);
            pVEncParam->u32Val = 0;
            pVEncParam->u32Val = (pstCodec3Device->u32VencMaxSramSize >= pstCodec3Device->u32VdecMaxSramSize)
                                     ? pstCodec3Device->u32VencMaxSramSize
                                     : pstCodec3Device->u32VdecMaxSramSize;
            break;
        }

        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            eError = E_MHAL_ERR_ILLEGAL_PARAM;
            break;
    }

    return eError;
}

MS_S32 MHAL_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst, MHAL_VENC_ModeType_e eCodecType)
{
    MhalCodecDev *pDev = (MhalCodecDev *)hDev;
    RetType eResult;
    MHAL_ErrCode_e eRet = 0;
    MhalVencCtx *pCtx;
    EncOpenInfo *pEncOP;
    FrameBuffer_t *pSourceFrame;
    codec3_info_t *pcodec3_device;

    VEN_DBG("[%s %d] >>>\n", __FUNCTION__, 2224);

    if (pDev == NULL)
        return E_MHAL_ERR_NULL_PTR;
    if (!pDev->b_vpuInit)
    {
        VEN_ERR("Please call CREATE_DEVICE first!!! (b_vpuInit=%d).\n", __FUNCTION__, 2228, pDev->b_vpuInit);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    VEN_MEM_CALLOC(pCtx, sizeof(MhalVencCtx));
    VEN_MEM_CALLOC(pEncOP, sizeof(EncOpenInfo));
    VEN_MEM_CALLOC(pSourceFrame, sizeof(FrameBuffer_t));
    if (pEncOP == NULL || pCtx == NULL || pSourceFrame == NULL)
    {
        VEN_ERR("memory alloc fail \n");
        eRet = E_MHAL_ERR_NOBUF;
        goto CREATE_INSTANCE_FREE;
    }

    memset(pCtx, 0, sizeof(MhalVencCtx));
    memset(pEncOP, 0, sizeof(EncOpenInfo));
    memset(pSourceFrame, 0, sizeof(FrameBuffer_t));

    CamOsMutexLock(&g_codec_dev_mutex);

    eResult = Vpu_GetCodecInstance(&pCtx->pHandle);
    if (eResult != RETCODE_SUCCESS)
    {
        VEN_ERR("[%s %d] <<< Vpu_GetCodecInstanceIdx fail\n", __FUNCTION__, 2250);
        eRet = E_MHAL_ERR_NOBUF;
        goto CREATE_INSTANCE_FAIL;
    }

    pCtx->u8CtxId = pCtx->pHandle->instIndex;
    pCtx->pHandle->CodecInfo->encInfo.openInfo = pEncOP;
    pCtx->pOpenInfo = pEncOP;
    pCtx->state = ENCODER_STATE_NULL;
    pCtx->encParam.sourceFrame = pSourceFrame;
    pCtx->pWaveParam = &pEncOP->EncStdParam.waveParam;

    pEncOP->coreIdx = 0;
    SetEncOpenParamDefault(pEncOP, (eCodecType == E_MHAL_VENC_MOD_TYPE_264E) ? STD_AVC : STD_HEVC);
    pcodec3_device = codec3_get_device_info(0);

    pCtx->encParam.lowlantencyen = 1;
    pCtx->recRefRingEnable = 1;
    pCtx->encParam.vcpuHostLowLatencyEn = 0;

    {
        VpuAttr productInfo;

        eResult = VPU_GetProductInfo(pEncOP->coreIdx, &productInfo);
        if (eResult != RETCODE_SUCCESS)
        {
            VEN_INFO("<%s:%d> Failed to PrintVpuProductInfo(), result=%d.\n", __FUNCTION__, 2290, eResult);
            eRet = E_MHAL_ERR_ILLEGAL_PARAM;
            goto CREATE_INSTANCE_FAIL;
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
    pDev->inst_cnt++;
    pDev->venc_dev->inst_cnt++;
    pCtx->pDevHandle->p_mctx[pCtx->u8CtxId] = pCtx;
    pCtx->state = ENCODER_STATE_READY;

    CamOsMutexUnlock(&g_codec_dev_mutex);

    initSeiInfo(pCtx, pCtx->pOpenInfo->bitstreamFormat);
    pCtx->pOpenInfo->encodeVuiRbsp = 1;
    initVuiInfo(pCtx);

    return eRet;

CREATE_INSTANCE_FAIL:
    CamOsMutexUnlock(&g_codec_dev_mutex);
CREATE_INSTANCE_FREE:
    if (pSourceFrame)
        VEN_MEM_FREE(pSourceFrame);
    if (pEncOP)
        VEN_MEM_FREE(pEncOP);
    if (pCtx)
        VEN_MEM_FREE(pCtx);

    VEN_ERR("[%s %d] <<< CreateInstance fail\n", __FUNCTION__, 2331);
    return eRet;
}

MS_S32 MHAL_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE hInst)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    MhalCodecDev *venc_dev = MHAL_VENC_Get_GDev();
    MHAL_ErrCode_e eError = 0;

    VEN_DBG("[%s %d] >>>\n", __FUNCTION__, 2340);

    if (pCtx == NULL || venc_dev == NULL)
    {
        VEN_ERR("[%s %d] Null\n", __FUNCTION__, 2343);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state > ENCODER_STATE_READY)
    {
        VEN_WRN("%s:%d Force StreamOff u8CtxId=%d state:%d invalid\n", __FUNCTION__, 2348, pCtx->u8CtxId, pCtx->state);
        MHAL_VENC_Wrapper_SetParam(hInst, E_MHAL_VENC_IDX_STREAM_OFF, NULL);
    }

    pCtx->pDevHandle->p_mctx[pCtx->u8CtxId] = NULL;
    pCtx->state = ENCODER_STATE_NULL;
    Vpu_ReleaseCodecInstance(pCtx->pHandle);

    if (pCtx->encParam.sourceFrame)
    {
        VEN_MEM_FREE(pCtx->encParam.sourceFrame);
        pCtx->encParam.sourceFrame = NULL;
    }
    if (pCtx->pOpenInfo)
    {
        VEN_MEM_FREE(pCtx->pOpenInfo);
        pCtx->pOpenInfo = NULL;
    }

    VEN_MEM_FREE(pCtx);

    CamOsMutexLock(&g_codec_dev_mutex);

    venc_dev->inst_cnt--;
    venc_dev->venc_dev->inst_cnt--;

    CamOsMutexUnlock(&g_codec_dev_mutex);

    return eError;
}

MS_S32 MHAL_VENC_Wrapper_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    RetType eResult = RETCODE_SUCCESS;
    MHAL_ErrCode_e eError = 0;
    EncOpenInfo *pstOpenPara = NULL;
    EncWaveParam *pWaveParam = NULL;
    HostEncConfig *phostEncConfig = NULL;
    codec3_info_t *pcodec3_device = NULL;

    if (pCtx == NULL || pCtx->pOpenInfo == NULL)
    {
        VEN_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __func__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state == ENCODER_STATE_NULL)
    {
        VEN_WRN("%s:%d SetParam/StreamOn/Off state:%d invalid\n", __FUNCTION__, 2399, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstOpenPara = pCtx->pOpenInfo;
    pWaveParam = &pstOpenPara->EncStdParam.waveParam;
    phostEncConfig = &pCtx->hostEncConfig;
    pcodec3_device = codec3_get_device_info(0);

    switch (eType)
    {
        case E_MHAL_VENC_IDX_STREAM_ON:
        {
            CodecInst *pInstance;
            EncInfo *pEncInfo;
            uint32 reconFbStride = VPU_ALIGN32(pCtx->pOpenInfo->picWidth);
            uint32 reconFbHeight =
                VPU_ALIGN16(pCtx->pOpenInfo->picHeight + (pstOpenPara->inPlaceBufferMode ? 256 : 0));

            pInstance = pCtx->pHandle;
            pEncInfo = &pInstance->CodecInfo->encInfo;
            memset(pEncInfo, 0, sizeof(EncInfo));
            pEncInfo->openInfo = pCtx->pOpenInfo;

            if (_VencSpecForceDisable(pCtx))
            {
                eError = E_MHAL_ERR_NOT_SUPPORT;
                break;
            }

            if (MHAL_VENC_AllocWorkBuf(pCtx))
            {
                eError = E_MHAL_ERR_NOMEM;
                break;
            }
            pCtx->state = ENCODER_STATE_WORKBUF_READY;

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
                    VEN_ERR("%s:%d Failed to VPU_EncRegisterFrameBuffer(%d)\n", __FUNCTION__, 2485, eResult);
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
            ENC_INT_STATUS eIntStatus;

            VEN_DBG("[%s %d] >>>\n", __FUNCTION__, 2507);

            if (pCtx->state <= ENCODER_STATE_READY)
            {
                VEN_WRN("%s:%d _CtxStreamOff u8CtxId=%d state:%d invalid\n", __FUNCTION__, 2510, pCtx->u8CtxId,
                        pCtx->state);
                break;
            }

            if (pCtx->state != ENCODER_STATE_WORKBUF_READY)
            {
                while (VPU_EncClose(pCtx, pCtx->pHandle) == RETCODE_VPU_STILL_RUNNING)
                {
                    EncOutputInfo outputInfo;

                    eIntStatus = HandlingInterruptFlag(pCtx);
                    VEN_INFO("VPU_EncClose() : CLEAR REMAIN INTERRUPT\n");
                    VPU_EncGetOutputInfo(pCtx->pHandle, &outputInfo);
                }
            }

            MHAL_VENC_ReleaseMemory(pCtx);
            ResetCtxConfig(pCtx);
            pCtx->frameIdx = 0;
            pCtx->state = ENCODER_STATE_READY;
            pCtx->eStatus = CODEC_STATE_IDLE;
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

            if (pVEncRes->u32Width > pcodec3_device->VencMaxSupportRes.Width
                || pVEncRes->u32Width * pVEncRes->u32Height
                       > pcodec3_device->VencMaxSupportRes.Width * pcodec3_device->VencMaxSupportRes.Height)
            {
                VEN_ERR("[%s %d] width(%u) height(%u) out of range\n", __FUNCTION__, 2551, pVEncRes->u32Width,
                        pVEncRes->u32Height, pcodec3_device->VencMaxSupportRes.Width,
                        pcodec3_device->VencMaxSupportRes.Height);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if ((pVEncRes->u32Width & 0x7) || (pVEncRes->u32Height & 0x1))
            {
                VEN_ERR("[%s %d] width(%u) 8 Align height(%u) 2 align\n", __FUNCTION__, 2556, pVEncRes->u32Width,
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

            if (_VencSpecForceDisable(pCtx))
            {
                eError = E_MHAL_ERR_NOT_SUPPORT;
                break;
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
                VEN_ERR("[%s %d] CropW(%d) CropH(%d) out of range(%d %d)\n", __FUNCTION__, 2644, pVEncCrop->stRect.u32W,
                        pVEncCrop->stRect.u32H, phostEncConfig->resolution_w, phostEncConfig->resolution_h);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (phostEncConfig->resolution_w < pVEncCrop->stRect.u32X + pVEncCrop->stRect.u32W
                || phostEncConfig->resolution_h < pVEncCrop->stRect.u32Y + pVEncCrop->stRect.u32H)
            {
                VEN_ERR("Crop Over Rectangle Crop(%d %d %d %d) w:%d h:%d\n", pVEncCrop->stRect.u32X,
                        pVEncCrop->stRect.u32W, pVEncCrop->stRect.u32Y, pVEncCrop->stRect.u32H,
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

            if (_VencSpecForceDisable(pCtx))
            {
                eError = E_MHAL_ERR_NOT_SUPPORT;
                break;
            }
        }
        break;

        case E_MHAL_VENC_264_REF:
        case E_MHAL_VENC_265_REF:
        {
            MHAL_VENC_ParamRef_t *pVEncRef = (MHAL_VENC_ParamRef_t *)pstParam;
            EncOpenInfo *pEncOP = pCtx->pOpenInfo;
            int32 refLayerMode = 0;
            int32 useLongTerm = 0;

            if (VEN_CHECK_VERSION(pVEncRef, MHAL_VENC_ParamRef_t, 1) || pVEncRef->u32Enhance == 0xFFFFFFFF)
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncRef->bEnablePred == 1 && pVEncRef->u32Enhance == 1)
                refLayerMode = 1;
            else if (pVEncRef->bEnablePred == 1 && pVEncRef->u32Enhance == 3 && pVEncRef->u32Base == 1)
                refLayerMode = 2;
            else if (pVEncRef->u32Enhance)
                useLongTerm = 1;

            if (pCtx->state > ENCODER_STATE_READY
                && (pCtx->eRefLayerMode != refLayerMode || (refLayerMode == 0 && pWaveParam->useLongTerm != useLongTerm)))
            {
                VEN_WRN("ref structure %d->%d longterm %d->%d must be set before the stream starts\n", pCtx->eRefLayerMode,
                        refLayerMode, pWaveParam->useLongTerm, useLongTerm);
                eError = E_MHAL_ERR_SYS_NOTREADY;
                break;
            }

            if (refLayerMode && pWaveParam->intraRefreshMode)
            {
                VEN_WRN("intra refresh is not available with ref layer mode %d\n", refLayerMode);
                pWaveParam->intraRefreshMode = 0;
                pWaveParam->intraRefreshArg = 0;
                pWaveParam->intraMbRefreshMode = 0;
                pWaveParam->intraMbRefreshArg = 0;
                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x40;
                pCtx->frameIdx = 0;
            }

            if (pVEncRef->u32Enhance == 0)
            {
                phostEncConfig->useAsLongtermPeriod = 0;
                phostEncConfig->refLongtermPeriod = 0;
                phostEncConfig->longterm_pred_enable = 0;
                pWaveParam->useLongTerm = 0;
                ResetgopParameter(pEncOP);
                if (pCtx->recRefRingEnable)
                    pstOpenPara->inPlaceBufferMode = 1;
                pCtx->eRefLayerMode = 0;
            }
            else if (refLayerMode == 1)
            {
                phostEncConfig->useAsLongtermPeriod = 0;
                phostEncConfig->refLongtermPeriod = 0;
                phostEncConfig->longterm_pred_enable = 0;

                pWaveParam->gopPresetIdx = 0;

                pWaveParam->gopParam.customGopSize = 2;

                pWaveParam->gopParam.picParam[0].picType = PIC_TYPE_P;
                pWaveParam->gopParam.picParam[0].pocOffset = 1;
                pWaveParam->gopParam.picParam[0].refPocL0 = 0;
                pWaveParam->gopParam.picParam[0].refPocL1 = 0;
                pWaveParam->gopParam.picParam[0].temporalId = 0;
                pWaveParam->gopParam.picParam[0].numRefPicL0 = 1;

                pWaveParam->gopParam.picParam[1].picType = PIC_TYPE_P;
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
            else if (refLayerMode == 2)
            {
                phostEncConfig->useAsLongtermPeriod = 0;
                phostEncConfig->refLongtermPeriod = 0;
                phostEncConfig->longterm_pred_enable = 0;

                pWaveParam->gopPresetIdx = 0;

                pWaveParam->gopParam.customGopSize = 4;

                pWaveParam->gopParam.picParam[0].picType = PIC_TYPE_P;
                pWaveParam->gopParam.picParam[0].pocOffset = 1;
                pWaveParam->gopParam.picParam[0].refPocL0 = 0;
                pWaveParam->gopParam.picParam[0].refPocL1 = 0;
                pWaveParam->gopParam.picParam[0].temporalId = 0;
                pWaveParam->gopParam.picParam[0].numRefPicL0 = 1;

                pWaveParam->gopParam.picParam[1].picType = PIC_TYPE_P;
                pWaveParam->gopParam.picParam[1].pocOffset = 2;
                pWaveParam->gopParam.picParam[1].refPocL0 = 0;
                pWaveParam->gopParam.picParam[1].refPocL1 = 0;
                pWaveParam->gopParam.picParam[1].temporalId = 0;
                pWaveParam->gopParam.picParam[1].numRefPicL0 = 1;

                pWaveParam->gopParam.picParam[2].picType = PIC_TYPE_P;
                pWaveParam->gopParam.picParam[2].pocOffset = 3;
                pWaveParam->gopParam.picParam[2].refPocL0 = 2;
                pWaveParam->gopParam.picParam[2].refPocL1 = 0;
                pWaveParam->gopParam.picParam[2].temporalId = 0;
                pWaveParam->gopParam.picParam[2].numRefPicL0 = 1;

                pWaveParam->gopParam.picParam[3].picType = PIC_TYPE_P;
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

                    if (pVEncRoiCfg->stAttrRoiArea.stRect.u32X > VEN_ALIGN_BITS(pCtx->pOpenInfo->picWidth, roiBlockAlignment)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32W > VEN_ALIGN_BITS(pCtx->pOpenInfo->picWidth, roiBlockAlignment)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32Y > VEN_ALIGN_BITS(pCtx->pOpenInfo->picHeight, roiBlockAlignment)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32H > VEN_ALIGN_BITS(pCtx->pOpenInfo->picHeight, roiBlockAlignment)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32X + pVEncRoiCfg->stAttrRoiArea.stRect.u32W
                               > VEN_ALIGN_BITS(pCtx->pOpenInfo->picWidth, roiBlockAlignment)
                        || pVEncRoiCfg->stAttrRoiArea.stRect.u32Y + pVEncRoiCfg->stAttrRoiArea.stRect.u32H
                               > VEN_ALIGN_BITS(pCtx->pOpenInfo->picHeight, roiBlockAlignment))
                    {
                        VEN_ERR("Roi Rec Over Size (%d %d %d %d) W:%d H:%d\n", pVEncRoiCfg->stAttrRoiArea.stRect.u32X,
                                pVEncRoiCfg->stAttrRoiArea.stRect.u32Y, pVEncRoiCfg->stAttrRoiArea.stRect.u32W,
                                pVEncRoiCfg->stAttrRoiArea.stRect.u32H,
                                VEN_ALIGN_BITS(pCtx->pOpenInfo->picWidth, roiBlockAlignment),
                                VEN_ALIGN_BITS(pCtx->pOpenInfo->picHeight, roiBlockAlignment));
                        eError = E_MHAL_ERR_ILLEGAL_PARAM;
                        break;
                    }

                    if (phostEncConfig->qpmap_enable || phostEncConfig->force_mode_enable)
                    {
                        VEN_WRN("qpmap is already on, venc off qpmap for user\n");
                        phostEncConfig->qpmap_enable = 0;
                        phostEncConfig->abs_qpmap = 0;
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
                phostEncConfig->abs_qpmap = pVEncRoiCfg->stAttrQpMap.bAbsQp;
                phostEncConfig->force_mode_enable = pVEncRoiCfg->stAttrQpMap.bEnableMode;
                phostEncConfig->hostBufReset = 1;
            }
            else if (pVEncRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_BGFPS)
            {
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
                phostEncConfig->preCusQpmapSumQp = 0;
                phostEncConfig->cusMapAddrStayeFraNum = 0;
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
            MS_U32 u32RealtimeFps;
            MS_BOOL bFrmRateTransferFlag = FALSE;

            if (VEN_CHECK_VERSION(pVEncRcInfo, MHAL_VENC_RcInfo_t, 2))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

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
                    pCtx->frameIdx = 0;
                }

                if (pWaveParam->intraPeriod != u32Gop)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x2;

                    pWaveParam->intraPeriod = u32Gop;
                    pCtx->frameIdx = 0;
                    if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                        phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
                }

                if (pstOpenPara->bitRate != u32BitRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x100;

                    pstOpenPara->bitRate = u32BitRate;
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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
                    u32MaxQp = uClip3(12, 48, u32MaxQp);
                    u32MinQp = uClip3(12, u32MaxQp, u32MinQp);
                }

                if (pstOpenPara->rcEnable != 1 || pstOpenPara->rcMode != RC_MODE_VBR)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x716;

                    pstOpenPara->rcEnable = 1;
                    pstOpenPara->rcMode = RC_MODE_VBR;
                    pCtx->frameIdx = 0;
                }

                if (pWaveParam->intraPeriod != u32Gop)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x2;

                    pWaveParam->intraPeriod = u32Gop;
                    pCtx->frameIdx = 0;
                    if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                        phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
                }

                if (pstOpenPara->bitrateChangePosition >= 5 && pstOpenPara->bitrateChangePosition <= 100
                    && pstOpenPara->bitRate != u32MaxBitRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x100;

                    pstOpenPara->bitRate = u32MaxBitRate;
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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
                    u32MaxQp = uClip3(12, 48, u32MaxQp);
                    u32MinQp = uClip3(12, u32MaxQp, u32MinQp);
                }

                if (pstOpenPara->rcEnable != 1 || pstOpenPara->rcMode != RC_MODE_AVBR)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x716;

                    pstOpenPara->rcEnable = 1;
                    pstOpenPara->rcMode = RC_MODE_AVBR;
                    pCtx->frameIdx = 0;
                }

                if (pWaveParam->intraPeriod != u32Gop)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x2;

                    pWaveParam->intraPeriod = u32Gop;
                    pCtx->frameIdx = 0;
                    if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                        phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
                }

                if (pstOpenPara->bitrateChangePosition >= 5 && pstOpenPara->bitrateChangePosition <= 100
                    && pstOpenPara->bitRate != u32MaxBitRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x100;

                    pstOpenPara->bitRate = u32MaxBitRate;
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
                }
            }
            else if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264UBR || pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265UBR)
            {
                MS_U32 u32Gop;
                MS_U32 u32SrcFrmRateNum;
                MS_U32 u32SrcFrmRateDen;
                MS_U32 u32MaxBitRate;
                MS_U32 u32MaxQp;
                MS_U32 u32MinQp;

                if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264UBR)
                {
                    MHAL_VENC_H264Ubr_t *pstUbr = &pVEncRcInfo->stAttrH264Ubr;

                    u32Gop = pstUbr->u32Gop;
                    u32SrcFrmRateNum = pstUbr->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstUbr->u32SrcFrmRateDen;
                    u32MaxBitRate = pstUbr->u32MaxBitRate;
                    u32MaxQp = pstUbr->u32MaxQp;
                    u32MinQp = pstUbr->u32MinQp;
                }
                else
                {
                    MHAL_VENC_H265Ubr_t *pstUbr = &pVEncRcInfo->stAttrH265Ubr;

                    u32Gop = pstUbr->u32Gop;
                    u32SrcFrmRateNum = pstUbr->u32SrcFrmRateNum;
                    u32SrcFrmRateDen = pstUbr->u32SrcFrmRateDen;
                    u32MaxBitRate = pstUbr->u32MaxBitRate;
                    u32MaxQp = pstUbr->u32MaxQp;
                    u32MinQp = pstUbr->u32MinQp;
                }

                if (u32Gop < 1 || u32Gop > 65535 || u32SrcFrmRateDen == 0 || u32SrcFrmRateNum == 0)
                {
                    VEN_ERR("Ubr invalid Gop=%d u32SrcFrmRateDen=%d u32SrcFrmRateNum=%d\n", u32Gop, u32SrcFrmRateDen,
                            u32SrcFrmRateNum);
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
                }

                if (u32MinQp < 12 || u32MinQp > 48 || u32MaxQp < 12 || u32MaxQp > 48 || u32MaxQp < u32MinQp)
                {
                    VEN_WRN("Ubr invalid QP set. u32MaxQp=%d u32MinQp=%d. QP range=[%d %d]\n", u32MaxQp, u32MinQp, 12, 48);
                    u32MaxQp = uClip3(12, 48, u32MaxQp);
                    u32MinQp = uClip3(12, u32MaxQp, u32MinQp);
                }

                if (pstOpenPara->rcEnable != 1 || pstOpenPara->rcMode != RC_MODE_UBR)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x716;

                    pstOpenPara->rcEnable = 1;
                    pstOpenPara->rcMode = RC_MODE_UBR;
                    pCtx->frameIdx = 0;
                }

                if (pWaveParam->intraPeriod != u32Gop)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x2;

                    pWaveParam->intraPeriod = u32Gop;
                    pCtx->frameIdx = 0;
                    if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                        phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;
                }

                if (pstOpenPara->bitRate != u32MaxBitRate)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x100;

                    pstOpenPara->bitRate = u32MaxBitRate;
                    pCtx->frameIdx = 0;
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
                    pCtx->frameIdx = 0;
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
                    pCtx->frameIdx = 0;
                }

                if (pWaveParam->intraPeriod != u32Gop || pWaveParam->intraQP != u32IQp || pWaveParam->pframeQP != u32PQp)
                {
                    if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->enable_option |= 0x2;

                    if (pWaveParam->intraPeriod != u32Gop)
                        pCtx->frameIdx = 0;
                    pWaveParam->intraPeriod = u32Gop;
                    if (pWaveParam->useLongTerm && !phostEncConfig->longterm_pred_enable)
                        phostEncConfig->useAsLongtermPeriod = pWaveParam->intraPeriod;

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
                    if (CHANGE_RC_MODEL_FORCE_I)
                        pCtx->frameIdx = 0;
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

            u32RealtimeFps = pstOpenPara->frameRateInfoV2.frameRateInfoNum / (pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1);
            if (pstOpenPara->u32RealtimeFps != u32RealtimeFps || u32RealtimeFps == 0)
            {
                if (u32RealtimeFps <= 2 && pCtx->pOpenInfo->subFrameSyncEnable)
                    VEN_WRN("realtime fps changed to %d.\n", u32RealtimeFps);

                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x80;

                pstOpenPara->u32RealtimeFps = (u32RealtimeFps < 1) ? 1 : u32RealtimeFps;
            }

            pWaveParam->rdoSkip = !(CBR_FULL_RDO && pstOpenPara->rcMode == RC_MODE_CBR);
            pCtx->eRcMode = pstOpenPara->rcMode;

            if (calculateVuiTimingInfo(pCtx) && (pstOpenPara->enable_option & 0x4))
            {
                copyVuiInfo(pCtx);
            }

            if (_VencSpecForceDisable(pCtx))
            {
                eError = E_MHAL_ERR_NOT_SUPPORT;
                break;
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
                    u32MaxQp = uClip3(12, 48, u32MaxQp);
                    u32MinQp = uClip3(12, u32MaxQp, u32MinQp);
                    u32MaxIQp = uClip3(12, 48, u32MaxIQp);
                    u32MinIQp = uClip3(12, u32MaxIQp, u32MinIQp);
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
                    u32MaxIQP = uClip3(12, 48, u32MaxIQP);
                    u32MinIQP = uClip3(12, u32MaxIQP, u32MinIQP);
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
                    pCtx->frameIdx = 0;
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
                    VEN_DBG("%s,%d GradientLevel=%d.\n", __FUNCTION__, 3664, pstOpenPara->u8GradientLevel);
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
                    u32MaxIQP = uClip3(12, 48, u32MaxIQP);
                    u32MinIQP = uClip3(12, u32MaxIQP, u32MinIQP);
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
                    pCtx->frameIdx = 0;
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
                    VEN_DBG("%s,%d GradientLevel=%d.\n", __FUNCTION__, 3826, pstOpenPara->u8GradientLevel);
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
                VEN_WRN("%s:%d sei buffer error.\n", __FUNCTION__, 3929);
                break;
            }

            if (!phostEncConfig->vbSeiMessageBuf.virt_addr)
            {
                VEN_ERR("%s:%d phostEncConfig->vbSeiMessageBuf not init.\n", __FUNCTION__, 3933);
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
                if (!pstOpenPara->inPlaceBufferMode && !pCtx->eRefLayerMode)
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
            int intraMbRefreshArg;

            if (VEN_CHECK_VERSION(pVEncIntraRefreshCfg, MHAL_VENC_IntraRefresh_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            intraRefreshMode = pVEncIntraRefreshCfg->bEnable ? 1 : 0;
            intraMbRefreshArg = pVEncIntraRefreshCfg->u32RefreshLineNum;
            if (pstOpenPara->bitstreamFormat)
                intraMbRefreshArg = (intraMbRefreshArg + 1) >> 1;
            if (pVEncIntraRefreshCfg->bEnable && intraMbRefreshArg * pWaveParam->intraPeriod < pCtx->u32MbsH)
            {
                VEN_ERR("intraforce line:%d * gop:%d must >= Mb Height:%d\n", intraMbRefreshArg, pWaveParam->intraPeriod,
                        pCtx->u32MbsH);
                break;
            }

            if (pCtx->eRefLayerMode == 1 || pCtx->eRefLayerMode == 2)
            {
                VEN_WRN("intra refresh is not available with ref layer mode %d\n", pCtx->eRefLayerMode);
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

            pCtx->pOpenInfo->subFrameSyncEnable = 0;
            pCtx->pOpenInfo->subFrameSyncMode = 0;
            if (pVencInputMode->eInputMode == E_MHAL_VENC_INPUT_RING)
            {
                pCtx->pOpenInfo->subFrameSyncEnable = 1;
                pstOpenPara->u32IFrmSizeThr = 0;
                pstOpenPara->u32PFrmSizeThr = 0;
                pCtx->pOpenInfo->subFrameSyncMode = RingBufModeApi2Drv(pVencInputMode->eBufMode);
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

                if (pVEncDblk->disable_deblocking_filter_idc > 2 || pVEncDblk->slice_beta_offset_div2 < -6
                    || pVEncDblk->slice_beta_offset_div2 > 6 || pVEncDblk->slice_alpha_c0_offset_div2 < -6
                    || pVEncDblk->slice_alpha_c0_offset_div2 > 6)
                {
                    VEN_WRN("not support idc:%d [0,2] beta:%d alpha:%d [-6,6]\n", pVEncDblk->disable_deblocking_filter_idc,
                            pVEncDblk->slice_beta_offset_div2, pVEncDblk->slice_alpha_c0_offset_div2);
                    break;
                }

                if ((pVEncDblk->disable_deblocking_filter_idc == 1) == pWaveParam->disableDeblk
                    && pVEncDblk->slice_beta_offset_div2 == pWaveParam->betaOffsetDiv2
                    && pVEncDblk->slice_alpha_c0_offset_div2 == pWaveParam->tcOffsetDiv2)
                    break;

                pWaveParam->disableDeblk = (pVEncDblk->disable_deblocking_filter_idc == 1);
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

                if (pVEncDblk->disable_deblocking_filter_idc > 2 || pVEncDblk->slice_beta_offset_div2 < -6
                    || pVEncDblk->slice_beta_offset_div2 > 6 || pVEncDblk->slice_tc_offset_div2 < -6
                    || pVEncDblk->slice_tc_offset_div2 > 6)
                {
                    VEN_WRN("not support idc:%d [0,2] beta:%d tc:%d [-6,6]\n", pVEncDblk->disable_deblocking_filter_idc,
                            pVEncDblk->slice_beta_offset_div2, pVEncDblk->slice_tc_offset_div2);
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

        case E_MHAL_VENC_264_I_SPLIT_CTL:
        case E_MHAL_VENC_265_I_SPLIT_CTL:
        {
            MHAL_VENC_ParamSplit_t *pVEncSplit = (MHAL_VENC_ParamSplit_t *)pstParam;
            int i32SliceRowInBlock;
            int sliceMode;
            int sliceArg;

            i32SliceRowInBlock = (eType == E_MHAL_VENC_264_I_SPLIT_CTL) ? pVEncSplit->u32SliceRowCount
                                                                         : (pVEncSplit->u32SliceRowCount + 1) >> 1;
            if (pVEncSplit->bSplitEnable && pCtx->u32MbsH < i32SliceRowInBlock)
            {
                VEN_ERR("error muti slice param: slice row from user:0x%x, height in mb 0x%x\n",
                        pVEncSplit->u32SliceRowCount, pCtx->u32MbsH);
                pstOpenPara->u32SliceRowCount = 0;
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            sliceMode = pVEncSplit->bSplitEnable;
            sliceArg = pCtx->u32MbsW * i32SliceRowInBlock;
            if (sliceArg == 0)
                sliceMode = 0;

            pstOpenPara->u32SliceRowCount = pVEncSplit->u32SliceRowCount;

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
                VEN_ERR("%s:%d vui buf error.\n", __FUNCTION__, 4414);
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

        case E_MHAL_VENC_REALTIME_FPS:
        {
            MHAL_VENC_ParamInt_t *pVEncFps = (MHAL_VENC_ParamInt_t *)pstParam;
            MS_U32 u32SrcFrmRate;

            if (VEN_CHECK_VERSION(pVEncFps, MHAL_VENC_ParamInt_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            u32SrcFrmRate = pVEncFps->u32Val;
            if (pstOpenPara->u32RealtimeFps != u32SrcFrmRate || u32SrcFrmRate == 0)
            {
                if (u32SrcFrmRate <= 2 && pCtx->pOpenInfo->subFrameSyncEnable)
                    VEN_WRN("TimeoutFps invalid u32SrcFrmRate=%d, change to 1\n", u32SrcFrmRate);

                if (pCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->enable_option |= 0x80;

                pstOpenPara->u32RealtimeFps = (u32SrcFrmRate < 1) ? 1 : u32SrcFrmRate;
                eError = 0;
            }
        }
        break;

        case E_MHAL_VENC_ENABLE_IDR:
        case E_MHAL_VENC_RESTORE:
        case E_MHAL_VENC_INFO_DUMP:
            break;

        case E_MHAL_VENC_264_INTRA_PRED:
        case E_MHAL_VENC_264_INTER_PRED:
            break;

        case E_MHAL_VENC_265_INTRA_PRED:
        case E_MHAL_VENC_265_INTER_PRED:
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
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 4669);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->state == ENCODER_STATE_NULL)
    {
        VEN_WRN("%s:%d _GetParam state:%d invalid\n", __FUNCTION__, 4673, pCtx->state);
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
                VEN_ERR("[%s %d] unknow format type\n", __FUNCTION__, 4707);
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
            u8 bIsH264 = (eType == E_MHAL_VENC_264_RC);

            if (VEN_CHECK_VERSION(pVEncRcInfo, MHAL_VENC_RcInfo_t, 2))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pstOpenPara->rcEnable == 1)
            {
                if (pCtx->eRcMode == RC_MODE_CBR && bIsH264)
                {
                    MHAL_VENC_H264Cbr_t *pstCbr = &pVEncRcInfo->stAttrH264Cbr;

                    pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_H264CBR;
                    pstCbr->u32Gop = pWaveParam->intraPeriod;
                    pstCbr->u32StatTime = 0;
                    pstCbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstCbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstCbr->u32BitRate = pstOpenPara->bitRate;
                    pstCbr->u32FluctuateLevel = 0;
                }
                else if (pCtx->eRcMode == RC_MODE_CBR && !bIsH264)
                {
                    MHAL_VENC_H265Cbr_t *pstCbr = &pVEncRcInfo->stAttrH265Cbr;

                    pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_H265CBR;
                    pstCbr->u32Gop = pWaveParam->intraPeriod;
                    pstCbr->u32StatTime = 0;
                    pstCbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstCbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstCbr->u32BitRate = pstOpenPara->bitRate;
                    pstCbr->u32FluctuateLevel = 0;
                }
                else if (pCtx->eRcMode == RC_MODE_VBR && bIsH264)
                {
                    MHAL_VENC_H264Vbr_t *pstVbr = &pVEncRcInfo->stAttrH264Vbr;

                    pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_H264VBR;
                    pstVbr->u32Gop = pWaveParam->intraPeriod;
                    pstVbr->u32StatTime = 0;
                    pstVbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstVbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstVbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstVbr->u32MaxQp = pWaveParam->maxQpP;
                    pstVbr->u32MinQp = pWaveParam->minQpP;
                }
                else if (pCtx->eRcMode == RC_MODE_VBR && !bIsH264)
                {
                    MHAL_VENC_H265Vbr_t *pstVbr = &pVEncRcInfo->stAttrH265Vbr;

                    pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_H265VBR;
                    pstVbr->u32Gop = pWaveParam->intraPeriod;
                    pstVbr->u32StatTime = 0;
                    pstVbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstVbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstVbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstVbr->u32MaxQp = pWaveParam->maxQpP;
                    pstVbr->u32MinQp = pWaveParam->minQpP;
                }
                else if (pCtx->eRcMode == RC_MODE_AVBR && bIsH264)
                {
                    MHAL_VENC_H264Avbr_t *pstAvbr = &pVEncRcInfo->stAttrH264Avbr;

                    pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_H264AVBR;
                    pstAvbr->u32Gop = pWaveParam->intraPeriod;
                    pstAvbr->u32StatTime = 0;
                    pstAvbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstAvbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstAvbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstAvbr->u32MaxQp = pWaveParam->maxQpP;
                    pstAvbr->u32MinQp = pWaveParam->minQpP;
                }
                else if (pCtx->eRcMode == RC_MODE_AVBR && !bIsH264)
                {
                    MHAL_VENC_H265Avbr_t *pstAvbr = &pVEncRcInfo->stAttrH265Avbr;

                    pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_H265AVBR;
                    pstAvbr->u32Gop = pWaveParam->intraPeriod;
                    pstAvbr->u32StatTime = 0;
                    pstAvbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstAvbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstAvbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstAvbr->u32MaxQp = pWaveParam->maxQpP;
                    pstAvbr->u32MinQp = pWaveParam->minQpP;
                }
                else if (pCtx->eRcMode == RC_MODE_UBR && bIsH264)
                {
                    MHAL_VENC_H264Ubr_t *pstUbr = &pVEncRcInfo->stAttrH264Ubr;

                    pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_H264UBR;
                    pstUbr->u32Gop = pWaveParam->intraPeriod;
                    pstUbr->u32StatTime = 0;
                    pstUbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstUbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstUbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstUbr->u32MaxQp = pWaveParam->maxQpP;
                    pstUbr->u32MinQp = pWaveParam->minQpP;
                }
                else if (pCtx->eRcMode == RC_MODE_UBR && !bIsH264)
                {
                    MHAL_VENC_H265Ubr_t *pstUbr = &pVEncRcInfo->stAttrH265Ubr;

                    pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_H265UBR;
                    pstUbr->u32Gop = pWaveParam->intraPeriod;
                    pstUbr->u32StatTime = 0;
                    pstUbr->u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
                    pstUbr->u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
                    pstUbr->u32MaxBitRate = pstOpenPara->bitRate;
                    pstUbr->u32MaxQp = pWaveParam->maxQpP;
                    pstUbr->u32MinQp = pWaveParam->minQpP;
                }
            }
            else if (pstOpenPara->rcEnable == 0)
            {
                pVEncRcInfo->eRcMode = bIsH264 ? E_MHAL_VENC_RC_MODE_H264FIXQP : E_MHAL_VENC_RC_MODE_H265FIXQP;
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

            if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264CBR)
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
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265CBR)
            {
                MHAL_VENC_ParamH265Cbr_t *pstCbr = &pVEncParamRcInfo->stParamH265Cbr;

                pstCbr->u32MaxQp = pWaveParam->maxQpP;
                pstCbr->u32MinQp = pWaveParam->minQpP;
                pstCbr->s32IPQPDelta = pstOpenPara->s8IQpDelta;
                pstCbr->u32MaxIQp = pWaveParam->maxQpI;
                pstCbr->u32MinIQp = pWaveParam->minQpI;
                pstCbr->u32MaxIPProp = pstOpenPara->u32MaxIPProp;
                pstCbr->u32MaxISize = pstOpenPara->u32MaxIFrmSize;
                pstCbr->u32MaxPSize = pstOpenPara->u32MaxPFrmSize;
            }
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264VBR)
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
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265VBR)
            {
                MHAL_VENC_ParamH265Vbr_t *pstVbr = &pVEncParamRcInfo->stParamH265Vbr;

                pstVbr->s32IPQPDelta = pstOpenPara->s8IQpDelta;
                pstVbr->s32ChangePos = pstOpenPara->bitrateChangePosition;
                pstVbr->u32MinIQP = pWaveParam->minQpI;
                pstVbr->u32MaxIPProp = pstOpenPara->u32MaxIPProp;
                pstVbr->u32MaxIQP = pWaveParam->maxQpI;
                pstVbr->u32MaxISize = pstOpenPara->u32MaxIFrmSize;
                pstVbr->u32MaxPSize = pstOpenPara->u32MaxPFrmSize;
            }
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264AVBR)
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
            else if (pVEncParamRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265AVBR)
            {
                MHAL_VENC_ParamH265Avbr_t *pstAvbr = &pVEncParamRcInfo->stParamH265Avbr;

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

            VEN_DBG("[%s %d]\n", __FUNCTION__, 4984);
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
                pVEncRoiCfg->stAttrRoiArea.bAbsQp = FALSE;
                pVEncRoiCfg->stAttrRoiArea.s32Qp = roiidx->roiqp - 32;
                pVEncRoiCfg->stAttrRoiArea.stRect.u32X = roiidx->posx << roiBlockAlignment;
                pVEncRoiCfg->stAttrRoiArea.stRect.u32Y = roiidx->posy << roiBlockAlignment;
                pVEncRoiCfg->stAttrRoiArea.stRect.u32W = roiidx->recw << roiBlockAlignment;
                pVEncRoiCfg->stAttrRoiArea.stRect.u32H = roiidx->rech << roiBlockAlignment;
            }
            else if (pVEncRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_QPMAP)
            {
                pVEncRoiCfg->stAttrQpMap.bEnable = phostEncConfig->qpmap_enable;
                pVEncRoiCfg->stAttrQpMap.bAbsQp = phostEncConfig->abs_qpmap;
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
        case E_MHAL_VENC_REC_REF_RING_ENABLE:
        {
            MHAL_VENC_RecRefRing_t *pVEncEnableRecRefRing = (MHAL_VENC_RecRefRing_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncEnableRecRefRing, MHAL_VENC_RecRefRing_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncEnableRecRefRing->bEnable = pCtx->recRefRingEnable;
            VEN_DBG("[%s %d]\n", __FUNCTION__, 5174);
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
        case E_MHAL_VENC_NEXT_FRAME_ATTR:
        {
            MHAL_VENC_NextFrameAttr_t *pVEncFrmAttr = (MHAL_VENC_NextFrameAttr_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncFrmAttr, MHAL_VENC_NextFrameAttr_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            pVEncFrmAttr->eFrameType = MHAL_VENC_CalcRefType(pCtx, -1, 0);
            pVEncFrmAttr->u32FrameIdx = pCtx->frameIdx % pWaveParam->intraPeriod;
            if ((phostEncConfig->useAsLongtermPeriod > 0 || phostEncConfig->refLongtermPeriod > 0)
                && pVEncFrmAttr->eFrameType <= E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE)
                pVEncFrmAttr->bLTRFrame = 1;
            else
                pVEncFrmAttr->bLTRFrame = 0;
            break;
        }
        case E_MHAL_VENC_264_TRANS:
        {
            MHAL_VENC_ParamH264Trans_t *pVEncTrans = (MHAL_VENC_ParamH264Trans_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncTrans, MHAL_VENC_ParamH264Trans_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }
            pVEncTrans->u32IntraTransMode = 0;
            pVEncTrans->u32InterTransMode = 0;
            pVEncTrans->s32ChromaQpIndexOffset = pWaveParam->chromaCbQpOffset;
            break;
        }
        case E_MHAL_VENC_265_TRANS:
        {
            MHAL_VENC_ParamH265Trans_t *pVEncTrans = (MHAL_VENC_ParamH265Trans_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncTrans, MHAL_VENC_ParamH265Trans_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }
            pVEncTrans->u32IntraTransMode = 0;
            pVEncTrans->u32InterTransMode = 0;
            pVEncTrans->s32CbQpOffset = pWaveParam->chromaCbQpOffset;
            pVEncTrans->s32CrQpOffset = pWaveParam->chromaCrQpOffset;
            break;
        }
        case E_MHAL_VENC_264_INTRA_PRED:
        case E_MHAL_VENC_264_INTER_PRED:
        case E_MHAL_VENC_265_INTRA_PRED:
        case E_MHAL_VENC_265_INTER_PRED:
        case E_MHAL_VENC_ENABLE_IDR:
        case E_MHAL_VENC_RESTORE:
        case E_MHAL_VENC_INFO_DUMP:
            break;
        default:
            VEN_DBG("[%s %d]\n", __FUNCTION__, 5520);
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
                break;

            VEN_ERR("In %s command 0x%x is not support!\n", __FUNCTION__, eType);
            eError = E_MHAL_ERR_NOT_SUPPORT;
            break;
    }

    VEN_DBG("[%s %d]\n", __FUNCTION__, 5529);
    return eError;
}

MS_S32 MHAL_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    MHAL_ErrCode_e eError;
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    EncParam *encParam = NULL;
    RetType result;
    QueueStatusInfo qStatus = {0};
    CodecDevStatic_t *pDevStat;
    int nRetryCount;

    VEN_DBG("[in %s %d] hInst:%p    pCtx->pHandle:%p    encParam:%p\n", __FUNCTION__, 5543, hInst, pCtx->pHandle,
            encParam);

    if (!pCtx || !pCtx->pHandle)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 5546);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->state < ENCODER_STATE_STREAM_ON)
    {
        VEN_ERR("Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__, 5550, pCtx->state);
        return E_MHAL_ERR_NOT_CONFIG;
    }
    if (_VencSpecForceDisable(pCtx))
    {
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    pDevStat = &pCtx->pDevHandle->dev_stat;
    pCtx->u_fireincnt++;
    CamOsGetMonotonicTime(&pDevStat->encode_start_time);
    VencDoneStart.total_time[0] += CodecTimespecDiffNs(&pDevStat->utilization_end, &pDevStat->encode_start_time);
    VencDoneStart.total_time[1] += CodecTimespecDiffNs(&pDevStat->utilization_end, &pDevStat->encode_start_time);

    eError = _UpdateVencDynamicSramInfo(pCtx, pstInOutBuf);
    if (eError)
    {
        VEN_ERR("_UpdateVencDynamicSramInfo return error=%d\n", eError);
        return eError;
    }

    eError = CheckInputBuf(pCtx, pstInOutBuf);
    if (eError)
        return eError;

    encParam = &pCtx->encParam;
    SetEncPicParam(pCtx, pstInOutBuf, encParam);
    memset(&qStatus, 0, sizeof(QueueStatusInfo));
    nRetryCount = 10;
    while (1)
    {
        VPU_EncGiveCommand(pCtx->pHandle, ENC_GET_QUEUE_STATUS, &qStatus);
        if (qStatus.instanceQueueCount != 3)
            break;

        VEN_WRN("[%s %d] COMMAND_QUEUE FULL\n", __FUNCTION__, 5574);
        nRetryCount--;
        if (nRetryCount == 0)
        {
            VEN_ERR("[%s %d] retry timeout, nRetryCount=%d, id=%d\n", __FUNCTION__, 5579, nRetryCount, pCtx->u8CtxId);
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
            VEN_INFO("[%s %d] ENC_SET_PARA_CHANGE queue successL\n", __FUNCTION__, 5590);
        }
        else if (result == RETCODE_QUEUEING_FAILURE)
        {
            VEN_WRN("[%s %d] ENC_SET_PARA_CHANGE Queue Full\n", __FUNCTION__, 5593);
        }
        else
        {
            VEN_ERR("[%s %d] VPU_EncGiveCommand[ENC_SET_PARA_CHANGE] failed Error code is 0x%x\n", __FUNCTION__, 5596,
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
            VEN_ERR("[%s %d] The queue[%d] is empty but it can't add a command\n", __FUNCTION__, 5614, pCtx->u8CtxId);
            return E_MHAL_ERR_BUSY;
        }
    }
    else
    {
        VEN_ERR("[%s %d] VPU_EncStartOneFrame failed Error code is 0x%x\n", __FUNCTION__, 5619, result);
        ChekcAndPrintDebugInfo(pCtx->pHandle, 1, result);
        HandleEncoderError(pCtx->pHandle, pCtx->frameIdx, NULL);
        return E_MHAL_ERR_EXIST;
    }

    pCtx->u_fireoutcnt++;
    {
        CamOsTimespec_t timer;

        CamOsGetMonotonicTime(&timer);
        pCtx->rc_stat[0].total_fire_time += CodecTimespecDiffNs(&pDevStat->encode_start_time, &timer);
        pCtx->rc_stat[1].total_fire_time += CodecTimespecDiffNs(&pDevStat->encode_start_time, &timer);
    }

    VEN_DBG("[%s %d]\n", __FUNCTION__, 5631);

    return eError;
}

MS_S32 MHAL_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;
    EncOutputInfo encOutputInfo;
    ENC_QUERY_WRPTR_SEL encWrPtrSel = 0;
    HostEncConfig *phostEncConfig;
    CodecDevStatic_t *pDevStat;
    uint32 uClk2ndpuRate;
    VcodecFWPerformance_t FWPerformace;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;
    uint64 timer_ns_diff;
    performance_stati *pDoneStart = &VencDoneStart;

    CamOsGetMonotonicTime(&timer_start);

    VEN_DBG("[%s %d]\n", __FUNCTION__, 5654);

    if (!pCtx)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 5657);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (!pCtx->pHandle)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 5661);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (!pCtx->pDevHandle)
    {
        VEN_ERR("[%s %d] ERR pCtx->pDevHandle\n", __FUNCTION__, 5665);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (!pCtx->pDevHandle->venc_dev)
    {
        VEN_ERR("[%s %d] ERR pCtx->pDevHandle->venc_dev\n", __FUNCTION__, 5669);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->state < ENCODER_STATE_STREAM_ON)
    {
        VEN_ERR("Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__, 5673, pCtx->state);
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
        VEN_ERR("[%s %d] RETCODE_REPORT_NOT_READY\n", __FUNCTION__, 5687);
        return E_MHAL_ERR_EXIST;
    }
    else if (encOutputInfo.result == RETCODE_VLC_BUF_FULL)
    {
        VEN_ERR("[%s %d] VLC BUFFER FULL!!! ALLOCATE MORE TASK BUFFER(%d)!!!\n", __FUNCTION__, 5691, 0);
        return E_MHAL_ERR_EXIST;
    }
    else if (encOutputInfo.result != RETCODE_SUCCESS)
    {
        VEN_ERR("[%s %d] Failed to encode error[%d] = %d, %x. VPU_SW Reset\n", __FUNCTION__, 5696, pCtx->u8CtxId,
                encOutputInfo.result, encOutputInfo.errorReason);
        if (encOutputInfo.errorReason == 0x700)
        {
            pstEncRet->eStatus = E_MHAL_VENC_Result_Requset_I;
        }
        else
        {
            ChekcAndPrintDebugInfo(pCtx->pHandle, 1, encOutputInfo.result);
            HandleEncoderError(pCtx->pHandle, encOutputInfo.encPicCnt, &encOutputInfo);
            return E_MHAL_ERR_EXIST;
        }
    }
    else
    {
        phostEncConfig->i_usr_cnt = 0;
        phostEncConfig->i_usr_size = 0;

        if ((encOutputInfo.warnInfo & 0x800000) || (encOutputInfo.warnInfo >= 1 && encOutputInfo.warnInfo <= 4))
        {
            pstEncRet->eStatus = E_MHAL_VENC_Result_INPUT_RING_OVERFLOW;
            VEN_ERR("input ring overflow. warn info %x!!!\n", encOutputInfo.warnInfo);
        }
        else
        {
            if (encOutputInfo.warnInfo == 5)
                VEN_WRN("vpe may not start but venc start\n");
            pstEncRet->eStatus = E_MHAL_VENC_Result_DEFAULT;
        }

        if (encOutputInfo.drop_cnt)
            VEN_WRN("venc drop  frame %d\n", encOutputInfo.drop_cnt);

        if (pCtx->enCtxErrState == CODEC_ERR_ENC)
        {
            memset(&pstEncRet->stFrameInfo, 0, sizeof(MHAL_VENC_FrameInfo_t));
            pstEncRet->phyOutputBuf = 0;
            pstEncRet->u32OutputBufUsed = 0;
            pstEncRet->stFrameInfo.eRefType = E_MHAL_VENC_REF_TYPE_MAX;
            pstEncRet->eStatus = E_MHAL_VENC_Result_Requset_I;
            pCtx->enCtxErrState = CODEC_ERR_NONE;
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
            pstEncRet->stFrameInfo.u8PicQp = encOutputInfo.avgCtuQp;
            pstEncRet->stFrameInfo.s32Poc = encOutputInfo.encPicPoc;
        }

        pCtx->eStatus = CODEC_STATE_IDLE;
        pCtx->u_doneoutcnt++;

        pCtx->u32EncCnt++;
        pCtx->eRefType = encOutputInfo.picType;
        pCtx->u32EncSize = encOutputInfo.bitstreamSize;
        pCtx->u8Qp = encOutputInfo.avgCtuQp;

        memset(&FWPerformace, 0, sizeof(VcodecFWPerformance_t));
        uClk2ndpuRate = pCtx->pDevHandle->venc_dev->clk_2ndpu_rate;
        FWPerformace.uSeekTime = (uint64)(encOutputInfo.encPrepareEndTick - encOutputInfo.encPrepareStartTick)
                                 * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
        FWPerformace.uEncodingTime = (uint64)(encOutputInfo.encProcessingEndTick - encOutputInfo.encProcessingStartTick)
                                     * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
        FWPerformace.uPackagingTime = (uint64)(encOutputInfo.encEncodeEndTick - encOutputInfo.encEncodeStartTick)
                                      * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
        FWPerformace.uEncodingHwTime = (uint64)(encOutputInfo.encVceSppHwTickLow & 0xfffff) * pCtx->cyclePerTick
                                       * 1000000 / uClk2ndpuRate;
        FWPerformace.uPackagingHwTime = (uint64)(((encOutputInfo.encVceSppHwTickHigh >> 24) << 12)
                                                 | (encOutputInfo.encVceSppHwTickLow >> 20))
                                        * pCtx->cyclePerTick * 1000000 / uClk2ndpuRate;
        FWPerformace.uEncPacketTotalTime = (uint64)(encOutputInfo.encVceSppHwTickHigh & 0xffffff) * pCtx->cyclePerTick
                                           * 1000000 / uClk2ndpuRate;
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
        pCtx->rc_stat[0].total_time += CodecTimespecDiffNs(&pDevStat->encode_start_time, &timer);
        pCtx->rc_stat[1].total_time += CodecTimespecDiffNs(&pDevStat->encode_start_time, &timer);
        pCtx->rc_stat[0].total_isr_time += pDevStat->encode_total_ns0;
        pCtx->rc_stat[1].total_isr_time += pDevStat->encode_total_ns0;
        pCtx->rc_stat[0].total_isr_done_time += CodecTimespecDiffNs(&pDevStat->isr_end_time, &timer);
        pCtx->rc_stat[1].total_isr_done_time += CodecTimespecDiffNs(&pDevStat->isr_end_time, &timer);
        pCtx->rc_stat[0].total_done_time += CodecTimespecDiffNs(&timer_start, &timer);
        pCtx->rc_stat[1].total_done_time += CodecTimespecDiffNs(&timer_start, &timer);
        pDoneStart->total_frame[0]++;
        pDoneStart->total_frame[1]++;
        pCtx->FWPfStat[6].uSeekTime += FWPerformace.uSeekTime;
        pCtx->FWPfStat[6].uEncodingTime += FWPerformace.uEncodingTime;
        pCtx->FWPfStat[6].uPackagingTime += FWPerformace.uPackagingTime;
        pCtx->FWPfStat[6].uEncodingHwTime += FWPerformace.uEncodingHwTime;
        pCtx->FWPfStat[6].uPackagingHwTime += FWPerformace.uPackagingHwTime;
        pCtx->FWPfStat[6].uEncPacketTotalTime += FWPerformace.uEncPacketTotalTime;
        pCtx->FWPfStat[6].uTotalTime += FWPerformace.uTotalTime;
        pCtx->FWPfStat[6].uTimeEncStartToPackStart += FWPerformace.uTimeEncStartToPackStart;
        pCtx->FWPfStat[8].uSeekTime += FWPerformace.uSeekTime;
        pCtx->FWPfStat[8].uEncodingTime += FWPerformace.uEncodingTime;
        pCtx->FWPfStat[8].uPackagingTime += FWPerformace.uPackagingTime;
        pCtx->FWPfStat[8].uEncodingHwTime += FWPerformace.uEncodingHwTime;
        pCtx->FWPfStat[8].uPackagingHwTime += FWPerformace.uPackagingHwTime;
        pCtx->FWPfStat[8].uEncPacketTotalTime += FWPerformace.uEncPacketTotalTime;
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
        if (CodecTimespecDiffNs(&pDoneStart->start[0], &timer) > 1000000000 && pDoneStart->total_frame[0])
        {
            pDoneStart->start[0] = timer;
            pDoneStart->av_time[0] = CamOsMathDivU64(pDoneStart->total_time[0], pDoneStart->total_frame[0] * 10000,
                                                     &g_uiremainder);
            pDoneStart->total_time[0] = 0;
            pDoneStart->total_frame[0] = 0;
        }

        if (CodecTimespecDiffNs(&pDoneStart->start[1], &timer) > 3000000000ULL && pDoneStart->total_frame[1])
        {
            pDoneStart->start[1] = timer;
            pDoneStart->av_time[1] = CamOsMathDivU64(pDoneStart->total_time[1], pDoneStart->total_frame[1] * 10000,
                                                     &g_uiremainder);
            pDoneStart->total_time[1] = 0;
            pDoneStart->total_frame[1] = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = CodecTimespecDiffNs(&pCtx->rc_stat[0].rc_calc_start, &timer);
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
            pCtx->FWPfStat[5].uEncodingHwTime = pCtx->FWPfStat[6].uEncodingHwTime / pCtx->rc_stat[0].total_frame;
            pCtx->FWPfStat[5].uPackagingHwTime = pCtx->FWPfStat[6].uPackagingHwTime / pCtx->rc_stat[0].total_frame;
            pCtx->FWPfStat[5].uEncPacketTotalTime = pCtx->FWPfStat[6].uEncPacketTotalTime / pCtx->rc_stat[0].total_frame;
            pCtx->FWPfStat[5].uTotalTime = pCtx->FWPfStat[6].uTotalTime / pCtx->rc_stat[0].total_frame;
            pCtx->FWPfStat[5].uTimeEncStartToPackStart = pCtx->FWPfStat[6].uTimeEncStartToPackStart
                                                         / pCtx->rc_stat[0].total_frame;
            pCtx->FWPfStat[6].uSeekTime = 0;
            pCtx->FWPfStat[6].uEncodingTime = 0;
            pCtx->FWPfStat[6].uPackagingTime = 0;
            pCtx->FWPfStat[6].uEncodingHwTime = 0;
            pCtx->FWPfStat[6].uPackagingHwTime = 0;
            pCtx->FWPfStat[6].uEncPacketTotalTime = 0;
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
        timer_ns_diff = CodecTimespecDiffNs(&pCtx->rc_stat[1].rc_calc_start, &timer);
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
            pCtx->FWPfStat[7].uEncodingHwTime = pCtx->FWPfStat[8].uEncodingHwTime / pCtx->rc_stat[1].total_frame;
            pCtx->FWPfStat[7].uPackagingHwTime = pCtx->FWPfStat[8].uPackagingHwTime / pCtx->rc_stat[1].total_frame;
            pCtx->FWPfStat[7].uEncPacketTotalTime = pCtx->FWPfStat[8].uEncPacketTotalTime / pCtx->rc_stat[1].total_frame;
            pCtx->FWPfStat[7].uTotalTime = pCtx->FWPfStat[8].uTotalTime / pCtx->rc_stat[1].total_frame;
            pCtx->FWPfStat[7].uTimeEncStartToPackStart = pCtx->FWPfStat[8].uTimeEncStartToPackStart
                                                         / pCtx->rc_stat[1].total_frame;
            pCtx->FWPfStat[8].uSeekTime = 0;
            pCtx->FWPfStat[8].uEncodingTime = 0;
            pCtx->FWPfStat[8].uPackagingTime = 0;
            pCtx->FWPfStat[8].uEncodingHwTime = 0;
            pCtx->FWPfStat[8].uPackagingHwTime = 0;
            pCtx->FWPfStat[8].uEncPacketTotalTime = 0;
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
        timer_ns_diff = CodecTimespecDiffNs(&pCtx->rc_stat[2].rc_calc_start, &timer);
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
        timer_ns_diff = CodecTimespecDiffNs(&pCtx->rc_stat[3].rc_calc_start, &timer);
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
        VEN_DBG("[%s %d]\n", __FUNCTION__, 6023);
    }

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)hInst;

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6034);

    if (!pCtx)
    {
        VEN_ERR("[%s %d] ERR ctx\n", __FUNCTION__, 6037);
        return E_MHAL_ERR_NULL_PTR;
    }

    pstParam->u32IntrAlBufSize = 0;
    pstParam->u32IntrRefBufSize = 0;
    pstParam->stMfcodec.u32Size = 0;
    pstParam->u32RefBufNum = 0;

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6047);
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam)
{
    MhalCodecDev *pDev = (MhalCodecDev *)hDev;
    codec_status_e codec_status = CODEC_STATE_NULL;
    MhalVencCtx *pEncCtx;

    if (!pDev)
    {
        VEN_KMSG("In %s:%d parameter pDev is null! pDev=%p\n", __FUNCTION__, 6064, pDev);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pDev != codec_irq_handler(pDev->venc_dev->mhe_irq, (MHAL_VCODEC_Status_t *)pstParam, &codec_status))
    {
        VEN_KMSG("In %s:%d parameter pDev=%p mismatch with mhal dev=%p\n", __FUNCTION__, 6069, pDev,
                 MHAL_VENC_Get_GDev());
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pEncCtx = (MhalVencCtx *)pstParam->phInst;
    if (pEncCtx)
        pEncCtx->eStatus = codec_status;

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    MhalCodecDev *pDev = (MhalCodecDev *)hDev;
    MhalVencCtx *pCtx;
    codec_status_e eTempStatus;
    int i;

    if (!pDev)
    {
        VEN_ERR("[%s %d] ERR dev\n", __FUNCTION__, 6088);
        return E_MHAL_ERR_NULL_PTR;
    }

    for (i = 0; i < 32; i++)
    {
        pCtx = (MhalVencCtx *)pDev->p_mctx[i];
        if (pCtx && (pCtx->eStatus == CODEC_STATE_OUTBUF_FULL || pCtx->eStatus == CODEC_STATE_SLICE_DONE))
        {
            eTempStatus = pCtx->eStatus;
            pCtx->eStatus = CODEC_STATE_BUSY;
            if (VPU_EncUpdateNewBitstreamBuffer(pCtx->pHandle, pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize)
                != RETCODE_SUCCESS)
            {
                VEN_ERR("[%s %d] update bitstream buffer fail\n", __FUNCTION__, 6107);
                pCtx->eStatus = eTempStatus;
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            pCtx->encParam.picStreamBufferAddr = pstAddOutBuf->phyOutBuff;
            pCtx->encParam.picStreamBufferSize = pstAddOutBuf->u32OutBuffSize;

            VEN_DBG("[%s %d]\n", __FUNCTION__, 6115);
            return 0;
        }
    }

    VEN_ERR("[%s %d] no chn buf full\n", __FUNCTION__, 6100);
    return E_MHAL_ERR_NOT_PERM;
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

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6136);

    if (!pCtx)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 6139);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (!pCtx->pHandle)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 6143);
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
            break;
        default:
            *penStatus = E_MHAL_VENC_TASK_IDLE;
            break;
    }

    VEN_DBG("[%s %d]\n", __FUNCTION__, 6166);
    return 0;
}
