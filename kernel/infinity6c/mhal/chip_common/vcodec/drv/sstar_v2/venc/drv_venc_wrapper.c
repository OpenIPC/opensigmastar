#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../pub/mhal_vcodec.h"
#include "../../pub/mhal_venc.h"
#include "../../../hal/i6c/fwVPU_if.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../vpuapi/vpuapifunc.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ios.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ops.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_venc_module.h"
#include "../vpuapi/product.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../../common/inc/drv_codec_module.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../../../include/vcodec/mhal_drv_neon.h"
#include "../inc/drv_venc_proc.h"
#include "../inc/drv_venc_wrapper.h"

#include <linux/string.h>
#include <linux/moduleparam.h>
#include <linux/stat.h>
#include <asm/neon.h>

#define PRODUCT_ID_521 6

#define VPU_ALIGN2(_x)    (((_x) + 0x01) & ~0x01)
#define VPU_ALIGN4(_x)    (((_x) + 0x03) & ~0x03)
#define VPU_ALIGN8(_x)    (((_x) + 0x07) & ~0x07)
#define VPU_ALIGN16(_x)   (((_x) + 0x0f) & ~0x0f)
#define VPU_ALIGN32(_x)   (((_x) + 0x1f) & ~0x1f)
#define VPU_ALIGN64(_x)   (((_x) + 0x3f) & ~0x3f)
#define VPU_ALIGN256(_x)  (((_x) + 0xff) & ~0xff)
#define VPU_ALIGN4096(_x) (((_x) + 0xfff) & ~0xfff)

#define W_HEVC_ENC 0x01
#define W_AVC_ENC  0x03

#define WAVE5_ENC_HEVC_MVCOL_BUF_SIZE(_w, _h)   (VPU_ALIGN64(_w) / 64 * VPU_ALIGN64(_h) / 64 * 128)
#define WAVE5_ENC_AVC_MVCOL_BUF_SIZE(_w, _h)    (VPU_ALIGN64(_w) * VPU_ALIGN64(_h) / 32)
#define WAVE5_FBC_LUMA_TABLE_SIZE(_w, _h)       (VPU_ALIGN16(_h) * VPU_ALIGN256(_w) / 32)
#define WAVE5_FBC_CHROMA_TABLE_SIZE(_w, _h)     (VPU_ALIGN16(_h) * VPU_ALIGN256((_w) / 2) / 32)
#define WAVE5_SUBSAMPLED_ONE_SIZE(_w, _h)       (VPU_ALIGN16((_w) / 4) * VPU_ALIGN8((_h) / 4))
#define WAVE5_AVC_SUBSAMPLED_ONE_SIZE(_w, _h)   (VPU_ALIGN32((_w) / 4) * VPU_ALIGN4((_h) / 4))

#define VEN_ALIGN_BITS(x, bits) (((x) + (1 << (bits)) - 1) & ~((1 << (bits)) - 1))

#define VENC_WORK_BUF_SIZE       0x1C000
#define VENC_SHM_INST_OFFSET     0x1A000
#define VENC_VUI_BUF_SIZE        0x1000
#define VENC_MIN_BUF_SIZE        0x2000
#define VENC_INST_COMMON_SIZE    0x2000
#define VENC_SEI_BUF_SIZE        0xE0
#define VENC_USER_DATA_BUF_SIZE  0x620
#define VENC_SAD_RESULT_BUF_SIZE 0x20
#define VENC_MAGIC_NUM           0x55AAAA55
#define VENC_MAX_ROI_NUM         16
#define VENC_REG_SPACE_SIZE      0x80000
#define VENC_MIN_QP              12
#define VENC_MAX_QP              48

#define VEN_ERR(fmt, args...)  CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)
#define VEN_KERN(fmt, args...) CamOsPrintf("\0017[ven-k][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)
#define VEN_MSG(fmt, args...)  CamOsPrintf("[ven-m][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_MEM_CALLOC(ptr, size)         \
    do                                    \
    {                                     \
        g_s32VenMemAllcReleaseCnt++;      \
        (ptr) = CamOsMemCalloc(1, size);  \
        if (ptr)                          \
            memset((void *)(ptr), 0, size); \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define VEN_CHECK_VERSION(ptr, type, ver)                                                      \
    ({                                                                                         \
        MS_U32 _rval = 0;                                                                      \
        if ((ptr)->stVerCtl.u32Size != sizeof(type) || (ptr)->stVerCtl.u32Version != (ver))    \
        {                                                                                      \
            VEN_ERR("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n",       \
                    (ptr)->stVerCtl.u32Size, sizeof(type), (ptr)->stVerCtl.u32Version, (ver)); \
            _rval = 1;                                                                         \
        }                                                                                      \
        _rval;                                                                                 \
    })

#define VEN_SET_OPTION(ctx, openpara, opt)         \
    do                                             \
    {                                              \
        if ((ctx)->state > ENCODER_STATE_INIT_SEQ) \
            (openpara)->u32EnableOption |= (opt);  \
    } while (0)

#define VEN_INREG16(x)     (*(volatile unsigned short *)(x))
#define VEN_OUTREG16(x, y) (*(volatile unsigned short *)(x) = (y))

#define VENC_CHECK_MIU_ADDR(dev, addr, size)                   \
    ((addr) >= (dev)->u64RegAddrBase + VENC_REG_SPACE_SIZE     \
     && (addr) + (size) - (dev)->u64RegAddrBase <= 0xfffeefff)

#define VENC_TICK_TO_US(tick, cycle, clk) ((uint32)((uint64)(tick) * (cycle) * 1000000 / (clk)))

extern uint32 g_u32MfeMinqpScaling[];
extern uint32 g_u32MheMinqpScaling[];
extern uint8  g_bDisableDeviceVenc1;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_WRAPPER;

uint g_u32AvbrSadThd                 = 2;
uint g_u32AvbrMotionResponseLevel    = 5;
uint g_u32AvbrMdDownSpeedRatio       = 0;
uint g_u32AvbrStillBitrateCompensate = 0;
uint g_u32AvbrMaxStillQp             = 40;
uint g_u32GradientModelLevel         = 0;
uint g_u32RcSceneRecoverPatch        = 0;
uint g_u32RcBitrateTolerance         = 6;
uint g_u32ChangeRcModelForceI        = 1;
uint g_u32ScdnMode                   = 0x20;
uint g_u32VpsTimeInfoEn              = 0;
uint g_u32CustAvcSps                 = 0;
uint g_u32MoreClipQPRange            = 1;
uint g_u32DramSizeRefine             = 0;

module_param_named(AVBR_SAD_THD, g_u32AvbrSadThd, uint, S_IRUGO | S_IWUSR);
module_param_named(AVBR_MOTION_RESPONSE_LEVEL, g_u32AvbrMotionResponseLevel, uint, S_IRUGO | S_IWUSR);
module_param_named(AVBR_MD_DOWN_SPEED_RATIO, g_u32AvbrMdDownSpeedRatio, uint, S_IRUGO | S_IWUSR);
module_param_named(AVBR_STILL_BITRATE_COMPENSATE, g_u32AvbrStillBitrateCompensate, uint, S_IRUGO | S_IWUSR);
module_param_named(GRADIENT_MODEL_LEVEL, g_u32GradientModelLevel, uint, S_IRUGO | S_IWUSR);
module_param_named(RC_SCENE_RECOVER_PATCH, g_u32RcSceneRecoverPatch, uint, S_IRUGO | S_IWUSR);
module_param_named(RC_BITRATE_TOLERANCE, g_u32RcBitrateTolerance, uint, S_IRUGO | S_IWUSR);
module_param_named(CHANGE_RC_MODEL_FORCE_I, g_u32ChangeRcModelForceI, uint, S_IRUGO | S_IWUSR);
module_param_named(SCDN_MODE, g_u32ScdnMode, uint, S_IRUGO | S_IWUSR);
module_param_named(VPS_TIME_INFO, g_u32VpsTimeInfoEn, uint, S_IRUGO | S_IWUSR);
module_param_named(CUST_AVC_SPS, g_u32CustAvcSps, uint, S_IRUGO | S_IWUSR);
module_param_named(MORE_CLIP_QP_RANGE, g_u32MoreClipQPRange, uint, S_IRUGO | S_IWUSR);
module_param_named(DRAM_SIZE_REFINE, g_u32DramSizeRefine, uint, S_IRUGO | S_IWUSR);

static inline int32 _VencWrapperGenSeiNalu(uint8 *pu8UserData, uint32 u32Len, int32 s32Idx, uint8 *pu8SeiData,
                                           MHAL_VENC_Idx_e eCmd)
{
    int32  i;
    uint32 u32DataLen;
    uint32 u32Offset;

    pu8SeiData[0] = 0;
    pu8SeiData[1] = 0;
    pu8SeiData[2] = 0;
    pu8SeiData[3] = 1;
    if (eCmd == E_MHAL_VENC_264_USER_DATA)
    {
        pu8SeiData[4] = 6;
        pu8SeiData[5] = 5;
        u32Offset     = 6;
    }
    else
    {
        pu8SeiData[4] = 0x4e;
        pu8SeiData[5] = 1;
        pu8SeiData[6] = 5;
        u32Offset     = 7;
    }

    u32DataLen = u32Len + 16;
    while (u32DataLen >= 0xff)
    {
        pu8SeiData[u32Offset++] = 0xff;
        u32DataLen -= 0xff;
    }
    pu8SeiData[u32Offset++] = u32DataLen;

    for (i = 0; i < 16; i++)
    {
        if (s32Idx == 0)
            pu8SeiData[u32Offset + i] = 0xaa;
    }
    u32Offset += 16;

    memcpy(pu8SeiData + u32Offset, pu8UserData, u32Len);
    u32Offset += u32Len;
    pu8SeiData[u32Offset++] = 0x80;

    return u32Offset;
}

static MS_BOOL _VencWrapperSpecForceDisable(MhalVencCtx *pstCtx)
{
    uint32 u32MaxPixelPerChannel;
    int32  s32Width, s32Height, s32FpsNum, s32FpsDen;

    if (pstCtx->pDevHandle->u8SpecCheckNeed == 0)
        return 0;

    if (pstCtx->pDevHandle->u8SpecCheckNeed == 1)
        u32MaxPixelPerChannel = 0xAADC000;
    else if (pstCtx->pDevHandle->u8SpecCheckNeed == 2)
        u32MaxPixelPerChannel = 0xCA80000;
    else
        return 0;

    s32Width  = pstCtx->pOpenInfo->picWidth;
    s32Height = pstCtx->pOpenInfo->picHeight;
    s32FpsNum = pstCtx->pOpenInfo->frameRateInfoV2.frameRateInfoNum;
    s32FpsDen = pstCtx->pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1;

    if ((uint32)(s32Width * s32Height * s32FpsNum / s32FpsDen) > u32MaxPixelPerChannel)
    {
        VEN_ERR("W:%d H:%d Fps(%d/%d) not support Value:%d\n", s32Width, s32Height, s32FpsNum, s32FpsDen,
                pstCtx->pDevHandle->u8SpecCheckNeed);
        return 1;
    }

    return 0;
}

static inline int32 _VencWrapperCopyScalingList(MhalVencCtx *pstCtx)
{
    return -1;
}

static inline void _VencWrapperAllocInstCommonInfo(MhalVencCtx *pstCtx, CodStd eCodecType)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    uint8          u8BufName[16]    = {0};
    codec3_info_t *pstCodec3Device;

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);

    if (pstHostEncConfig->vbInstCommonBuf.pVirtAddr && pstHostEncConfig->vbInstCommonBuf.u64PhysAddr)
        return;

    CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_inst", pstCtx->u8CtxId,
                  pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);

    pstHostEncConfig->vbSeiMessageBuf.size = VENC_SEI_BUF_SIZE;
    pstHostEncConfig->vbUserDataBuf.size   = VENC_USER_DATA_BUF_SIZE;
    pstHostEncConfig->stScalListBuf.size   = 0;
    pstHostEncConfig->vbSadResultBuf.size  = VENC_SAD_RESULT_BUF_SIZE;
    pstHostEncConfig->vbInstCommonBuf.size = VENC_INST_COMMON_SIZE;

    if (DrvVcodecVdiMmaAlloc(pstCodec3Device, pstCtx, &pstHostEncConfig->vbInstCommonBuf, NULL, (char *)u8BufName, 1,
                             MMA_CODEC_TYPE_ENCODE)
        == 0)
    {
        pstHostEncConfig->vbSeiMessageBuf.u64PhysAddr = pstHostEncConfig->vbInstCommonBuf.u64PhysAddr;
        pstHostEncConfig->vbSeiMessageBuf.pVirtAddr   = pstHostEncConfig->vbInstCommonBuf.pVirtAddr;
        pstHostEncConfig->vbUserDataBuf.u64PhysAddr =
            pstHostEncConfig->vbSeiMessageBuf.u64PhysAddr + (int32)pstHostEncConfig->vbSeiMessageBuf.size;
        pstHostEncConfig->vbUserDataBuf.pVirtAddr =
            pstHostEncConfig->vbSeiMessageBuf.pVirtAddr + pstHostEncConfig->vbSeiMessageBuf.size;
        pstHostEncConfig->stScalListBuf.u64PhysAddr =
            pstHostEncConfig->vbUserDataBuf.u64PhysAddr + (int32)pstHostEncConfig->vbUserDataBuf.size;
        pstHostEncConfig->stScalListBuf.pVirtAddr =
            pstHostEncConfig->vbUserDataBuf.pVirtAddr + pstHostEncConfig->vbUserDataBuf.size;
        pstHostEncConfig->vbSadResultBuf.u64PhysAddr =
            pstHostEncConfig->stScalListBuf.u64PhysAddr + (int32)pstHostEncConfig->stScalListBuf.size;
        pstHostEncConfig->vbSadResultBuf.pVirtAddr =
            pstHostEncConfig->stScalListBuf.pVirtAddr + pstHostEncConfig->stScalListBuf.size;
    }
    else
    {
        pstHostEncConfig->vbSeiMessageBuf.u64PhysAddr = 0;
        pstHostEncConfig->vbUserDataBuf.u64PhysAddr   = 0;
        pstHostEncConfig->stScalListBuf.u64PhysAddr   = 0;
        pstHostEncConfig->vbInstCommonBuf.size        = 0;
        pstHostEncConfig->vbInstCommonBuf.pVirtAddr   = NULL;
        VEN_ERR("%s:%d allocate venc_inst_com buf error.\n", __FUNCTION__, 413);
    }

    if (pstCtx->stEncOpsPara.stSadInfo.u8SADEnable && pstCtx->stEncOpsPara.stSadInfo.stSadResultBuf.u32Size == 0)
    {
        pstCtx->stEncOpsPara.stSadInfo.stSadResultBuf.pVirtualAddress = pstHostEncConfig->vbSadResultBuf.pVirtAddr;
        pstCtx->stEncOpsPara.stSadInfo.stSadResultBuf.u64phyAddress   = pstHostEncConfig->vbSadResultBuf.u64PhysAddr;
        pstCtx->stEncOpsPara.stSadInfo.stSadResultBuf.u32Size         = pstHostEncConfig->vbSadResultBuf.size;
    }
}

static inline void _VencWrapperInitVuiInfo(MhalVencCtx *pstCtx)
{
    int s32CustAvcSpsEn = g_u32CustAvcSps ? 1 : 0;

    pstCtx->pOpenInfo->encodeVuiRbsp = 1;

    if (pstCtx->pOpenInfo->bitstreamFormat == STD_AVC)
    {
        h264_vui_t *pstVui = &pstCtx->stAvcVuiInfo;

        memset(pstVui, 0, sizeof(h264_vui_t));

        pstVui->stAspectRatioInfo.bAspectRatioInfoPresentFlag = 0;
        pstVui->stAspectRatioInfo.s32AspectRatioIdc           = 1;
        pstVui->stAspectRatioInfo.s32SarW                     = 1;
        pstVui->stAspectRatioInfo.s32SarH                     = 1;

        pstVui->stOverscanInfo.bOverscanInfoPresentFlag = 0;
        pstVui->stOverscanInfo.bOverscanAppropriateFlag = 0;

        pstVui->stVideoSignal.bVideoSignalPres   = s32CustAvcSpsEn;
        pstVui->stVideoSignal.s32VideoFormat     = 5;
        pstVui->stVideoSignal.bVideoFullRange    = 1;
        pstVui->stVideoSignal.bColourDescPres    = s32CustAvcSpsEn;
        pstVui->stVideoSignal.s32ColourPrimaries = 1;
        pstVui->stVideoSignal.s32TransfCharacter = 1;
        pstVui->stVideoSignal.s32MatrixCoeffs    = 1;

        pstVui->stTimingInfo.bTimingInfoPres    = 1;
        pstVui->stTimingInfo.u32NumUnitsInTick  = 0;
        pstVui->stTimingInfo.u32TimeScale       = 0;
        pstVui->stTimingInfo.bFixedFrameRate    = s32CustAvcSpsEn;

        pstVui->stNalHrd.s32NalHrdParametersPresentFlag           = 0;
        pstVui->stVclHrd.s32NalHrdParametersPresentFlag           = 0;
        pstVui->s32LowDelayHrdFlag                                = 0;
        pstVui->stNalHrd.s32NalCpbCntMinus1                       = 0;
        pstVui->stNalHrd.s32NalBitRateScale                       = 0;
        pstVui->stNalHrd.s32NalCpbSizeScale                       = 2;
        pstVui->stNalHrd.s32NalBitRateValueMinus1[0]              = 23436;
        pstVui->stNalHrd.s32NalCpbSizeValueMinus1[0]              = 2928;
        pstVui->stNalHrd.s32NalVbrCbrFlag[0]                      = 0;
        pstVui->stNalHrd.s32NalInitialCpbRemovalDelayLengthMinus1 = 23;
        pstVui->stNalHrd.s32NalCpbRemovalDelayLengthMinus1        = 23;
        pstVui->stNalHrd.s32NalDpbOutputDelayLengthMinus1         = 23;
        pstVui->stNalHrd.s32NalTimeOffsetLength                   = 24;
        pstVui->s32PicStructPresentFlag                           = s32CustAvcSpsEn;

        if (s32CustAvcSpsEn)
        {
            pstVui->stBitRestric.s32BitstreamRestrictionFlag           = 1;
            pstVui->stBitRestric.s32MotionVectorsOverPicBoundariesFlag = 1;
            pstVui->stBitRestric.s32MaxBytesPerPicDenom                = 2;
            pstVui->stBitRestric.s32MaxBitsPerMbDenom                  = 1;
            pstVui->stBitRestric.s32Log2MaxMvLengthHorizontal          = 16;
            pstVui->stBitRestric.s32Log2MaxMvLengthVertical            = 16;
        }
        else
        {
            pstVui->stBitRestric.s32BitstreamRestrictionFlag           = 0;
            pstVui->stBitRestric.s32MotionVectorsOverPicBoundariesFlag = 0;
            pstVui->stBitRestric.s32MaxBytesPerPicDenom                = 0;
            pstVui->stBitRestric.s32MaxBitsPerMbDenom                  = 0;
            pstVui->stBitRestric.s32Log2MaxMvLengthHorizontal          = 7;
            pstVui->stBitRestric.s32Log2MaxMvLengthVertical            = 6;
        }
        pstVui->stBitRestric.s32NumReorderFrames     = 0;
        pstVui->stBitRestric.s32MaxDecFrameBuffering = 1;
    }
    else if (pstCtx->pOpenInfo->bitstreamFormat == STD_HEVC)
    {
        int32       i;
        h265_vui_t *pstVui = &pstCtx->stHevcVuiInfo;

        memset(pstVui, 0, sizeof(h265_vui_t));

        pstVui->stVideoSignal.s32VideoFormat     = 5;
        pstVui->stVideoSignal.bVideoFullRange    = 1;
        pstVui->stVideoSignal.s32ColourPrimaries = 1;
        pstVui->stVideoSignal.s32TransfCharacter = 1;
        pstVui->stVideoSignal.s32MatrixCoeffs    = 1;

        pstVui->stChromaLocInfo.u8ChromaLocInfoPresentFlag = 0;
        pstVui->u8NeutralChromaIndicationFlag              = 0;

        pstVui->stTimingInfo.bTimingInfoPres              = 1;
        pstVui->stTimingInfo.u8PocProportionalToTimingFlag = 0;

        for (i = 0; i < 4; i++)
        {
            pstVui->stHrd.u8FixedPicRateGeneralFlag[i]   = 1;
            pstVui->stHrd.u8FixedPicRateWithinCvsFlag[i] = 1;
            pstVui->stHrd.u8LowDelayHrdFlag[i]           = 0;
            pstVui->stHrd.u32CpbCntMinus1[i]             = 1;
        }
        pstVui->stHrd.u32DuCpbRemovalDelayIncrementLengthMinus1 = 23;
        pstVui->stHrd.u32DpbOutputDelayDuLengthMinus1           = 23;
        pstVui->stHrd.u32InitialCpbRemovalDelayLengthMinus1     = 23;
        pstVui->stHrd.u32AuCpbRemovalDelayLengthMinus1          = 23;
        pstVui->stHrd.u32DpbOutputDelayLengthMinus1             = 23;
        pstVui->stHrd.u32BitRateScale                           = 64;
        pstVui->stHrd.u32CpbSizeScale                           = 64;
        pstVui->stHrd.stSublayerNalHrd.u32BitRateValueMinus1[0]   = 15625;
        pstVui->stHrd.stSublayerNalHrd.u32BitRateDuValueMinus1[0] = 15625;
        pstVui->stHrd.stSublayerNalHrd.u32BitRateValueMinus1[1]   = 31250;
        pstVui->stHrd.stSublayerNalHrd.u32BitRateDuValueMinus1[1] = 31250;
        pstVui->stHrd.stSublayerNalHrd.u8CbrFlag[0]               = 0;
        pstVui->stHrd.stSublayerNalHrd.u8CbrFlag[1]               = 1;
        pstVui->stHrd.stSublayerNalHrd.u32CpbSizeValueMinus1[0]   = 24300;
        pstVui->stHrd.stSublayerNalHrd.u32CpbSizeValueMinus1[1]   = 12150;

        pstVui->stBitRestric.u8BitstreamRestrictionFlag          = 0;
        pstVui->stBitRestric.u8TilesFixedStructureFlag           = 1;
        pstVui->stBitRestric.u8MotionVectorsOverPicBoundariesFlag = 1;
        pstVui->stBitRestric.u8RestrictedRefPicListsFlag         = 1;
        pstVui->stBitRestric.s32Log2MaxMvLengthHorizontal        = 7;
        pstVui->stBitRestric.s32Log2MaxMvLengthVertical          = 6;
    }
}

static int32 _VencWrapperCopyVuiInfo(MhalVencCtx *pstCtx)
{
    EncOpenInfo   *pstOpenPara = pstCtx->pOpenInfo;
    codec3_info_t *pstCodec3Device;

    if (pstCtx->hostEncConfig.vbVuiBuf.u64PhysAddr)
    {
        if (pstOpenPara->bitstreamFormat == STD_AVC)
        {
            if (pstCtx->eRefLayerMode == GOP_THREE_LAYER)
                pstCtx->stAvcVuiInfo.stBitRestric.s32MaxDecFrameBuffering = 2;
            else
                pstCtx->stAvcVuiInfo.stBitRestric.s32MaxDecFrameBuffering =
                    pstOpenPara->EncStdParam.waveParam.useLongTerm ? 2 : 1;
        }

        memcpy(pstCtx->hostEncConfig.vbVuiBuf.pVirtAddr, &pstCtx->stAvcVuiInfo, pstCtx->hostEncConfig.vbVuiBuf.size);
        pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
        pstCodec3Device->stVencMmaCb.Flush(pstCtx->hostEncConfig.vbVuiBuf.pVirtAddr,
                                           pstCtx->hostEncConfig.vbVuiBuf.size);
        pstOpenPara->vuiRbspDataSize = pstCtx->hostEncConfig.vbVuiBuf.size;
        pstOpenPara->vuiRbspDataAddr = pstCtx->hostEncConfig.vbVuiBuf.u64PhysAddr;
    }
    else
    {
        pstCtx->hostEncConfig.vbVuiBuf.size      = 0;
        pstCtx->hostEncConfig.vbVuiBuf.pVirtAddr = NULL;
    }
    pstOpenPara->u32EnableOption |= 0x20;

    return 0;
}

static inline int32 _VencWrapperCalculateVuiTimingInfo(MhalVencCtx *pstCtx)
{
    EncOpenInfo *pstOpenInfo     = pstCtx->pOpenInfo;
    uint32       u32FrameRateNum = pstOpenInfo->frameRateInfo & 0xff;
    uint32       u32FrameRateDen = (pstOpenInfo->frameRateInfo >> 16) + 1;

    if (pstOpenInfo->bitstreamFormat == STD_AVC)
    {
        h264_vui_t *pstVui = &pstCtx->stAvcVuiInfo;

        if (!pstVui->stTimingInfo.bTimingInfoPres)
            return 0;
        if (pstVui->stTimingInfo.u32TimeScale
            && pstVui->stTimingInfo.u32TimeScale
                   == pstVui->stTimingInfo.u32NumUnitsInTick * u32FrameRateNum * 2 / u32FrameRateDen)
            return 0;
        pstVui->stTimingInfo.u32NumUnitsInTick = 1001;
        pstVui->stTimingInfo.u32TimeScale      = 2002 * u32FrameRateNum / u32FrameRateDen;
    }
    else if (pstOpenInfo->bitstreamFormat == STD_HEVC)
    {
        h265_vui_t *pstVui = &pstCtx->stHevcVuiInfo;

        if (!pstVui->stTimingInfo.bTimingInfoPres)
            return 0;
        if (pstVui->stTimingInfo.u32TimeScale
            && pstVui->stTimingInfo.u32TimeScale
                   == pstVui->stTimingInfo.u32NumUnitsInTick * u32FrameRateNum / u32FrameRateDen)
            return 0;
        pstVui->stTimingInfo.u32NumUnitsInTick = 1001;
        pstVui->stTimingInfo.u32TimeScale      = 1001 * u32FrameRateNum / u32FrameRateDen;
    }
    else
    {
        return 0;
    }

    return 1;
}

static inline void _VencWrapperInitSeiInfo(MhalVencCtx *pstCtx, CodStd eCodecType)
{
    pstCtx->u8SeiEnable = 0;
    if (eCodecType == STD_AVC)
        memset(&pstCtx->stH264SeiMessage, 0, sizeof(pstCtx->stH264SeiMessage));
    else if (eCodecType == STD_HEVC)
        memset(&pstCtx->stH265SeiMessage, 0, sizeof(pstCtx->stH265SeiMessage));
}

static inline void _VencWrapperResetgopParameter(EncOpenInfo *pstEncOP)
{
    EncWaveParam *pstParam = &pstEncOP->EncStdParam.waveParam;

    pstParam->gopPresetIdx                     = 0;
    pstParam->u32PrefixNalEn                   = 0;
    pstParam->gopParam.customGopSize           = 1;
    pstParam->gopParam.picParam[0].picType     = 1;
    pstParam->gopParam.picParam[0].pocOffset   = 1;
    pstParam->gopParam.picParam[0].picQp       = 32;
    pstParam->gopParam.picParam[0].refPocL0    = 0;
    pstParam->gopParam.picParam[0].refPocL1    = 0;
    pstParam->gopParam.picParam[0].temporalId  = 0;
    pstParam->gopParam.picParam[0].numRefPicL0 = 1;
}

static inline int32 _VencWrapperCalculateSadInfo(HostEncConfig *pstHostEncConfig, uint16 *pu16SadRangeRatio,
                                                 uint32 u32MaxSadBlockCnt)
{
    int32  s32AvbrSadThd;
    uint16 u16MdBlockCnt = 0;
    int32  i;

    if (pstHostEncConfig == NULL || pu16SadRangeRatio == NULL)
    {
        VEN_ERR("MD info NULL");
        return E_MHAL_ERR_NULL_PTR;
    }

    s32AvbrSadThd = HalVcodecMathIntClip3(1, 16, g_u32AvbrSadThd);
    for (i = 0; i < s32AvbrSadThd; i++)
        u16MdBlockCnt += pu16SadRangeRatio[i];

    if (u16MdBlockCnt > u32MaxSadBlockCnt)
    {
        VEN_ERR("MD info invalid {%d %d...}, max:%d\n", pu16SadRangeRatio[0], pu16SadRangeRatio[1], u32MaxSadBlockCnt);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstHostEncConfig->u8MdPercentage = 100 - u16MdBlockCnt * 100 / u32MaxSadBlockCnt;
    pstHostEncConfig->mdInfoPeriod   = 15;

    return 0;
}

static inline void _VencWrapperInitVencReg(MhalVencCtx *pstCtx)
{
    uint32     u32InternalCodec3DevId = pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId;
    VencReg_t *pstVencReg             = &pstCtx->stVencReg;

    pstVencReg->cmdqBuf      = NULL;
    pstVencReg->cmdqCount    = 0;
    pstVencReg->cmdqEnable   = 0;
    pstVencReg->u8UseMemCmdq = 0;

    pstVencReg->stVencSadTable.regs = pstVencReg;
    if (u32InternalCodec3DevId == 0)
        pstVencReg->stVencSadTable.base = (void *)0xFD2D1600;
    else
        VEN_ERR("%s %d. venc core id %d error\n", __FUNCTION__, 793, u32InternalCodec3DevId);

    pstVencReg->stVencScdnTable.base = (void *)0xFD2D1800;
    pstVencReg->stVencScdnTable.regs = pstVencReg;
}

static inline void _VencWrapperDeinitVencReg(MhalVencCtx *pstCtx)
{
    VencReg_t *pstVencReg = &pstCtx->stVencReg;

    if (pstVencReg->cmdqBuf)
    {
        VEN_MEM_FREE(pstVencReg->cmdqBuf);
        pstVencReg->cmdqBuf = NULL;
    }
}

static inline E_VENC_SAD_ScaleDown _VencWrapperTransScaleRation(MHAL_VENC_Scale_Down_Ratio_e eSclDownRatio)
{
    E_VENC_SAD_ScaleDown eSclDown;

    switch (eSclDownRatio)
    {
        case E_MHAL_VENC_SCALE_DOWN_1:
            eSclDown = E_VENC_SCALE_DOWN_1;
            break;
        case E_MHAL_VENC_SCALE_DOWN_2:
            eSclDown = E_VENC_SCALE_DOWN_2;
            break;
        case E_MHAL_VENC_SCALE_DOWN_4:
            eSclDown = E_VENC_SCALE_DOWN_4;
            break;
        case E_MHAL_VENC_SCALE_DOWN_8:
            eSclDown = E_VENC_SCALE_DOWN_8;
            break;
        default:
            eSclDown = E_VENC_SCALE_DOWN_INVALID;
            VEN_ERR("set sad scale down para %d invalid. force to 1\n", eSclDownRatio);
            break;
    }

    return eSclDown;
}

static inline MHAL_ErrCode_e _VencWrapperSetSADConfig(MhalVencCtx *pstCtx, uint8 u8RestFlag)
{
    EncSADInfo *pstSadInfo = &pstCtx->stEncOpsPara.stSadInfo;

    if (u8RestFlag)
    {
        uint32 u32SclWidth;
        uint32 u32SclHeight;
        uint8  u8HScaleDownRatio = pstSadInfo->eHScaleDownRatio;
        uint8  u8VScaleDownRatio = pstSadInfo->eVScaleDownRatio;
        uint8  u8BufName[32]     = {0};

        u32SclWidth = pstCtx->pOpenInfo->picWidth / u8HScaleDownRatio;
        if (pstCtx->pOpenInfo->picWidth % u8HScaleDownRatio)
            u32SclWidth++;
        u32SclHeight = pstCtx->pOpenInfo->picHeight / u8VScaleDownRatio;
        if (pstCtx->pOpenInfo->picHeight % u8VScaleDownRatio)
            u32SclHeight++;

        if (u32SclWidth > 1024 || u32SclHeight > 1024)
        {
            VEN_ERR("scale width %d and scale height %d need to be smaller than 1024x1024. ratio(%d %d)\n", u32SclWidth,
                    u32SclHeight, u8HScaleDownRatio, u8VScaleDownRatio);
            memset(pstSadInfo, 0, sizeof(EncSADInfo));
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }

        if (pstCtx->vbSadPicBase.size == 0)
        {
            pstCtx->vbSadPicBase.size = VPU_ALIGN4096(VPU_ALIGN16(u32SclWidth) * VPU_ALIGN8(u32SclHeight));
            if (pstCtx->vbSadPicBase.size < VENC_MIN_BUF_SIZE)
                pstCtx->vbSadPicBase.size = VENC_MIN_BUF_SIZE;
            pstCtx->vbSadPicBase.u64PhysAddr = 0;
            CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_sad", pstCtx->u8CtxId,
                          pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
            if (DrvVcodecVdiAllocateDmaMemory(pstCtx, pstCtx->pOpenInfo->coreIdx, &pstCtx->vbSadPicBase,
                                              (char *)u8BufName, MMA_CODEC_TYPE_ENCODE, 0)
                < 0)
            {
                VEN_ERR("alloc %s memory failed\n", u8BufName);
                memset(pstSadInfo, 0, sizeof(EncSADInfo));
                return E_MHAL_ERR_NOMEM;
            }
        }

        pstSadInfo->stSadPicBaseBuf.pVirtualAddress = pstCtx->vbSadPicBase.pVirtAddr;
        pstSadInfo->stSadPicBaseBuf.u64phyAddress   = pstCtx->vbSadPicBase.u64PhysAddr;
        pstSadInfo->stSadPicBaseBuf.u32Size         = pstCtx->vbSadPicBase.size;
        pstSadInfo->stSadResultBuf.pVirtualAddress  = pstCtx->hostEncConfig.vbSadResultBuf.pVirtAddr;
        pstSadInfo->stSadResultBuf.u64phyAddress    = pstCtx->hostEncConfig.vbSadResultBuf.u64PhysAddr;
        pstSadInfo->stSadResultBuf.u32Size          = pstCtx->hostEncConfig.vbSadResultBuf.size;

        if (pstSadInfo->stSadResultBuf.pVirtualAddress)
        {
            memset(pstSadInfo->stSadResultBuf.pVirtualAddress, 0, pstSadInfo->stSadResultBuf.u32Size);
            if (pstCtx->pFlushCacheCb)
                pstCtx->pFlushCacheCb(pstSadInfo->stSadResultBuf.pVirtualAddress, pstSadInfo->stSadResultBuf.u32Size);
            else
                CamOsMemFlush(pstSadInfo->stSadResultBuf.pVirtualAddress, pstSadInfo->stSadResultBuf.u32Size);
        }

        HalVencOpsCalcSADFactor(u32SclWidth, u32SclHeight, &pstSadInfo->u8RightFactor, &pstSadInfo->u8BottomFactor,
                                &pstSadInfo->u8RightBottomFactor);
        pstSadInfo->u32MaxSadBlockCnt = VPU_ALIGN8(u32SclWidth) * VPU_ALIGN8(u32SclHeight) / 64;
        pstSadInfo->u8SADEnable       = 1;
        pstSadInfo->u8CurFrmSADEn     = 0;
        pstSadInfo->u8FrmCalcSADEn    = 0;
    }
    else
    {
        if (pstCtx->vbSadPicBase.size)
            DrvVcodecVdiFreeDmaMemory(pstCtx, pstCtx->pOpenInfo->coreIdx, &pstCtx->vbSadPicBase,
                                      MMA_CODEC_TYPE_ENCODE);
        pstSadInfo->stSadPicBaseBuf.pVirtualAddress = NULL;
        pstSadInfo->stSadPicBaseBuf.u64phyAddress   = 0;
        pstSadInfo->stSadPicBaseBuf.u32Size         = 0;
        pstSadInfo->u8SADEnable                     = 0;
        pstSadInfo->u8CurFrmSADEn                   = 0;
        pstSadInfo->u8FrmCalcSADEn                  = 0;
    }

    return 0;
}

static inline uint32 _VencWrapperCalcHvsdBestRatio(uint16 u16HvsdIn, uint16 u16HvsdOut)
{
    uint64 u64Temp;
    uint64 u64Temp2 = 0;

    u64Temp = (uint64)(int64_t)(u16HvsdIn - 1) << 20;

    return (uint32)CamOsMathDivU64(u64Temp, (uint64)(int64_t)(u16HvsdOut - 1), &u64Temp2) - 1;
}

static inline uint8 _VencWrapperGetHvsdTableIdx(uint32 u32Ratio)
{
    MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
    int             i;
    uint32          u32RatioCompare;
    uint32          u32RatioSelect = 0;
    uint8           u8Tbl          = 0xff;

    for (i = 0; i < 2; i++)
    {
        if (pstVcodecAttr->pau8VencHvsdFilterTable[i][0] == NULL)
            continue;
        u32RatioCompare = ((pstVcodecAttr->au16Ratio[i] >> 8) << 20) / (pstVcodecAttr->au16Ratio[i] & 0xff);
        if (u32Ratio < u32RatioCompare)
            continue;
        if (u8Tbl == 0xff || u32RatioSelect < u32RatioCompare)
        {
            u8Tbl          = i;
            u32RatioSelect = u32RatioCompare;
        }
    }

    return u8Tbl;
}

static inline MS_BOOL _VencWrapperCheckScdnOutputBuff(MHAL_VENC_InOutBuf_t *pstInOutBuf, uint16 u16OutYuvWidth,
                                                      uint16 u16OutYuvHeight)
{
    MHAL_VENC_Buffer_t *pstBuf = pstInOutBuf->stOutputYuvBuf;

    if (pstBuf[0].u32Srtide == 0 || pstBuf[1].u32Srtide == 0)
        return 0;
    if ((pstBuf[0].u32Srtide & 0xf) || (pstBuf[1].u32Srtide & 0xf))
        return 0;
    if (pstBuf[0].u32Srtide < u16OutYuvWidth || pstBuf[1].u32Srtide < u16OutYuvWidth)
        return 0;
    if (pstBuf[0].u64phyAddress == 0 || pstBuf[1].u64phyAddress == 0)
        return 0;
    if (pstBuf[0].u64phyAddress < pstBuf[1].u64phyAddress
        && pstBuf[0].u64phyAddress + pstBuf[0].u32Srtide * u16OutYuvHeight > pstBuf[1].u64phyAddress)
        return 0;
    if (pstBuf[1].u64phyAddress < pstBuf[0].u64phyAddress
        && pstBuf[1].u64phyAddress + (pstBuf[1].u32Srtide * u16OutYuvHeight / 2) > pstBuf[0].u64phyAddress)
        return 0;

    return 1;
}

static inline MS_BOOL _VencWrapperCheckScdnParam(MhalVencCtx *pstCtx, uint16 u16OutYuvWidth, uint16 u16OutYuvHeight)
{
    uint16 u16InWidth  = pstCtx->pOpenInfo->picWidth;
    uint16 u16InHeight = pstCtx->pOpenInfo->picHeight;

    if (u16OutYuvWidth < 64 || u16OutYuvHeight < 64)
        return 0;
    if (u16OutYuvWidth > u16InWidth || u16OutYuvHeight > u16InHeight)
        return 0;
    if ((u16OutYuvWidth & 7) || (u16OutYuvHeight & 1))
        return 0;
    if (u16OutYuvWidth * 16 < u16InWidth || u16OutYuvHeight * 16 < u16InHeight)
        return 0;

    return 1;
}

static inline void _VencWrapperGetDdaOutSize(EncScdnInfo *pstScdnInfo)
{
    uint16 u16InWidth   = pstScdnInfo->u16InputWidth;
    uint16 u16OutWidth  = pstScdnInfo->u16OutputWidth;
    uint16 u16InHeight  = pstScdnInfo->u16InputHeight;
    uint16 u16OutHeight = pstScdnInfo->u16OutputHeight;
    uint8  u8VDdaMode;
    uint8  u8VsdMode;

    if (pstScdnInfo->eScdnMode == E_VENC_SCDN_FORCE_DDA)
    {
        pstScdnInfo->stDdaInfo.u16DdaOutWidth  = u16OutWidth;
        pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
    }
    else if (pstScdnInfo->eScdnMode == E_VENC_SCDN_AUTO || pstScdnInfo->eScdnMode == E_VENC_SCDN_FORCE_HVSD)
    {
        u8VDdaMode = (u16OutHeight * 4 < u16InHeight) ? 1 : 0;
        if (u16OutHeight * 16 > u16InHeight * 15 && u16OutHeight < u16InHeight)
            u8VDdaMode = 1;

        if ((u8VDdaMode || u16OutWidth * 4 < u16InWidth) && u16OutWidth > 1024)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth  = u16OutWidth;
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
            return;
        }

        pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16InWidth;
        if (u16OutWidth * 4 < u16InWidth)
            pstScdnInfo->stDdaInfo.u16DdaOutWidth = (u16OutWidth * 4 > 1023) ? 1024 : u16OutWidth * 4;
        if (!u8VDdaMode)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16InHeight;
            return;
        }

        if (u16OutWidth * 4 < u16InWidth)
        {
            if (u16InHeight & 7)
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
        }
        else if (u16InWidth > 1024)
        {
            if (u16InHeight & 7)
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
            else
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = 1024;
        }

        if ((u16OutHeight * 16 <= u16InHeight * 15 || u16OutHeight >= u16InHeight) && !(u16InHeight & 7))
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight * 4;
        else
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
    }
    else if (pstScdnInfo->eScdnMode == E_VENC_SCDN_SYNC_SCL)
    {
        u8VDdaMode                             = (u16OutHeight * 2 < u16InHeight) ? 1 : 0;
        pstScdnInfo->stDdaInfo.u16DdaOutHeight = u8VDdaMode ? u16OutHeight : u16InHeight;
        if (u16OutHeight == u16InHeight)
            u8VDdaMode = 0;
        u8VsdMode = (pstScdnInfo->stDdaInfo.u16DdaOutHeight != u16OutHeight) ? 1 : 0;
        if (u16OutHeight * 16 > u16InHeight * 15 && u16OutHeight < u16InHeight)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
            u8VsdMode                              = 0;
            u8VDdaMode                             = 1;
        }
        if (u8VDdaMode && u8VsdMode && ((u16InHeight & 7) || u16OutWidth > 1024))
        {
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
            u8VsdMode                              = 0;
        }

        pstScdnInfo->stDdaInfo.u16DdaOutWidth = (u16OutWidth * 2 >= u16InWidth) ? u16InWidth : u16OutWidth;
        if (u8VDdaMode)
        {
            if (u16InWidth > 1024 && (pstScdnInfo->stDdaInfo.u16DdaOutWidth != u16OutWidth || u8VsdMode))
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = (u16OutWidth * 2 < u16InWidth) ? u16OutWidth : 1024;
            if (u16OutWidth > 1024)
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
            if ((u16InHeight & 7) && pstScdnInfo->stDdaInfo.u16DdaOutWidth != u16InWidth
                && pstScdnInfo->stDdaInfo.u16DdaOutWidth != u16OutWidth)
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
        }
        else if (u8VsdMode)
        {
            if (u16InWidth > 1024 && pstScdnInfo->stDdaInfo.u16DdaOutWidth != u16InWidth)
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
            if (u16OutWidth > 1024)
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16InWidth;
        }
        else if (pstScdnInfo->stDdaInfo.u16DdaOutWidth != u16InWidth
                 && pstScdnInfo->stDdaInfo.u16DdaOutWidth != u16OutWidth)
        {
            if (u16InWidth > 1024)
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
            if (u16OutWidth > 1024)
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
        }
    }
}

static inline void _VencWrapperSetDdaHConfig(EncScdnInfo *pstScdnInfo)
{
    uint32 u32InSize  = pstScdnInfo->u16InputWidth;
    uint32 u32OutSize = pstScdnInfo->stDdaInfo.u16DdaOutWidth;

    if (u32InSize != u32OutSize && u32InSize)
        pstScdnInfo->stDdaInfo.u16DdaHsclRatio = (u32OutSize << 16) / u32InSize + 1;
}

static inline void _VencWrapperSetDdaVConfig(EncScdnInfo *pstScdnInfo)
{
    uint32 u32InSize  = pstScdnInfo->u16InputHeight;
    uint32 u32OutSize = pstScdnInfo->stDdaInfo.u16DdaOutHeight;

    if (u32InSize != u32OutSize && u32InSize)
        pstScdnInfo->stDdaInfo.u16DdaVsclRatio = (u32OutSize << 16) / u32InSize + 1;
}

static inline void _VencWrapperGetHvsdOutSize(EncScdnInfo *pstScdnInfo)
{
    pstScdnInfo->stHvsdInfo.stHsdInfo.u16OutSize = pstScdnInfo->u16OutputWidth;
    pstScdnInfo->stHvsdInfo.stVsdInfo.u16OutSize = pstScdnInfo->u16OutputHeight;
}

static void _VencWrapperSetHvsdSubInfo(EncHvsdSubInfo *pstSubInfo, uint16 u16InSize, uint16 u16OutSize, uint8 u8Idx)
{
    MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
    uint8           u8TableIdx;

    if (u16InSize == u16OutSize || u16InSize == 0)
        return;

    pstSubInfo->u32Ratio    = _VencWrapperCalcHvsdBestRatio(u16InSize, u16OutSize);
    pstSubInfo->eFilterMode = (g_u32ScdnMode >> 4) & 0xf;
    if (pstSubInfo->eFilterMode == E_VENC_HVSD_BICUBIC)
        pstSubInfo->eFilterSource = (g_u32ScdnMode >> 8) & 0x3;

    if (pstSubInfo->eFilterSource == E_VENC_HVSD_FILTER_FROM_SRAM)
    {
        u8TableIdx = _VencWrapperGetHvsdTableIdx((u16InSize << 20) / u16OutSize);
        if (u8TableIdx >= 2)
        {
            pstSubInfo->eFilterSource = E_VENC_HVSD_FILTER_FROM_FIXED_LUT;
            return;
        }
        pstSubInfo->u8TableId = u8TableIdx;
        pstSubInfo->pu8Table  = pstVcodecAttr->pau8VencHvsdFilterTable[u8TableIdx][u8Idx];
    }
}

static inline void _VencWrapperSetHvsdConfig(EncScdnInfo *pstScdnInfo)
{
    uint16 u16InSize;
    uint16 u16OutSize;

    _VencWrapperGetHvsdOutSize(pstScdnInfo);

    u16InSize  = pstScdnInfo->stDdaInfo.u16DdaOutWidth;
    u16OutSize = pstScdnInfo->stHvsdInfo.stHsdInfo.u16OutSize;
    _VencWrapperSetHvsdSubInfo(&pstScdnInfo->stHvsdInfo.stHsdInfo, u16InSize, u16OutSize, 0);

    u16InSize  = pstScdnInfo->stDdaInfo.u16DdaOutHeight;
    u16OutSize = pstScdnInfo->stHvsdInfo.stVsdInfo.u16OutSize;
    _VencWrapperSetHvsdSubInfo(&pstScdnInfo->stHvsdInfo.stVsdInfo, u16InSize, u16OutSize, 1);
}

static inline void _VencWrapperSetScdnConfig(MhalVencCtx *pstCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    MhalVencCtx *pstNextCtx      = pstCtx->pstNextCtx;
    EncScdnInfo *pstScdnInfo     = &pstCtx->stEncOpsPara.stScdnInfo;
    uint16       u16OutputWidth  = 0;
    uint16       u16OutputHeight = 0;

    if (!pstCtx->encParam.u8OutputYuv)
        return;

    if (pstNextCtx)
    {
        u16OutputWidth  = pstNextCtx->pOpenInfo->picWidth;
        u16OutputHeight = pstNextCtx->pOpenInfo->picHeight;
    }
    else if (pstInOutBuf->stOutputYuvResolution.u32Width && pstInOutBuf->stOutputYuvResolution.u32Height)
    {
        u16OutputWidth  = pstInOutBuf->stOutputYuvResolution.u32Width;
        u16OutputHeight = pstInOutBuf->stOutputYuvResolution.u32Height;
    }

    if (!_VencWrapperCheckScdnParam(pstCtx, u16OutputWidth, u16OutputHeight)
        || !_VencWrapperCheckScdnOutputBuff(pstInOutBuf, u16OutputWidth, u16OutputHeight))
    {
        memset(pstScdnInfo, 0, sizeof(EncScdnInfo));
        pstCtx->encParam.u8OutputYuv = 0;
        return;
    }

    if (pstScdnInfo->u16InputWidth != pstCtx->pOpenInfo->picWidth
        || pstScdnInfo->u16InputHeight != pstCtx->pOpenInfo->picHeight || pstScdnInfo->u16OutputWidth != u16OutputWidth
        || pstScdnInfo->u16OutputHeight != u16OutputHeight)
    {
        memset(pstScdnInfo, 0, sizeof(EncScdnInfo));
        if (pstCtx->pOpenInfo->picWidth == u16OutputWidth && pstCtx->pOpenInfo->picHeight == u16OutputHeight)
            pstScdnInfo->u8ByPassMode = 1;

        if (u16OutputWidth > 2048 && !pstScdnInfo->u8ByPassMode)
            return;

        pstScdnInfo->u16InputWidth   = pstCtx->pOpenInfo->picWidth;
        pstScdnInfo->u16InputHeight  = pstCtx->pOpenInfo->picHeight;
        pstScdnInfo->u16OutputWidth  = u16OutputWidth;
        pstScdnInfo->u16OutputHeight = u16OutputHeight;
        pstScdnInfo->eScdnMode       = g_u32ScdnMode & 0xf;
        if (!pstScdnInfo->u8ByPassMode)
        {
            _VencWrapperGetDdaOutSize(pstScdnInfo);
            _VencWrapperSetDdaHConfig(pstScdnInfo);
            _VencWrapperSetDdaVConfig(pstScdnInfo);
            _VencWrapperSetHvsdConfig(pstScdnInfo);
        }
        pstScdnInfo->u8ScdnEnable        = 1;
        pstScdnInfo->u8Avg444To420       = 1;
        pstScdnInfo->u16OutputBuffStrideY = pstInOutBuf->stOutputYuvBuf[0].u32Srtide;
        pstScdnInfo->u16OutputBuffStrideC = pstInOutBuf->stOutputYuvBuf[1].u32Srtide;
    }

    if (pstScdnInfo->u8ScdnEnable)
    {
        pstScdnInfo->u32OutputBuffBaseY = pstCtx->encParam.stOutputYuvBuf[0].u64phyAddress >> 4;
        pstScdnInfo->u32OutputBuffBaseC = pstCtx->encParam.stOutputYuvBuf[1].u64phyAddress >> 4;
    }
}

static inline void _VencWrapperCreateCmdq(uint32 u32InternalCodec3DevId)
{
    codec3_info_t             *pstCodec3Device;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    int32                      s32CmdqId;
    MHAL_CMDQ_BufDescript_t    stCmdqBufDesp;

    if (u32InternalCodec3DevId != 0)
        return;

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalCodec3DevId);
    if (pstCodec3Device->pstCmdq)
        return;

    s32CmdqId = MHAL_CMDQ_GetFreeId();
    if (s32CmdqId < 0)
    {
        VEN_ERR("no more cmdq id\n");
        return;
    }

    stCmdqBufDesp.u32CmdqBufSize      = 0x100;
    stCmdqBufDesp.u32CmdqBufSizeAlign = 16;
    pstCmdqInf                        = MHAL_CMDQ_GetSysCmdqService(s32CmdqId, &stCmdqBufDesp, 0);
    if (pstCmdqInf == NULL)
    {
        VEN_ERR("get cmdq service failed\n");
        return;
    }

    pstCodec3Device->pstCmdq   = pstCmdqInf;
    pstCodec3Device->s32CmdqId = s32CmdqId;
    pstCmdqInf->MHAL_CMDQ_GetBankAddress(pstCmdqInf, &pstCodec3Device->u32CmdqBank);
}

static inline void _VencWrapperDestroyCmdq(uint32 u32InternalCodec3DevId)
{
    codec3_info_t *pstCodec3Device;

    if (u32InternalCodec3DevId != 0)
        return;

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalCodec3DevId);
    if (pstCodec3Device->pstCmdq)
    {
        MHAL_CMDQ_ReleaseSysCmdqService(pstCodec3Device->s32CmdqId);
        MHAL_CMDQ_ReleaseId(pstCodec3Device->s32CmdqId);
        pstCodec3Device->s32CmdqId   = -1;
        pstCodec3Device->pstCmdq     = NULL;
        pstCodec3Device->u32CmdqBank = 0;
        VEN_MSG("release cmdq\n");
    }
}

static inline void _VencWrapperPrepareMemCmdqBuffAddress(MhalVencCtx *pstCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    EncParam                  *pstEncParam     = &pstCtx->encParam;
    codec3_info_t             *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstCtx->pHandle->coreIdx);
    MHAL_CMDQ_CmdqInterface_t *pstMemCmdq      = pstInOutBuf->pCmdQ;

    if (pstMemCmdq)
    {
        ss_miu_addr_t u64CmdqBuffMiuAddrStart = 0;
        ss_miu_addr_t u64CmdqBuffMiuAddrEnd;
        int32         s32CmdqBuffUsed;
        uint32        u32CmdqBank   = pstCodec3Device->u32CmdqBank;
        uint32        u32PollBank   = 0x168c;
        uint32        u32PollOffset = 0x25;

        if (u32CmdqBank == 0 || u32CmdqBank > 0xffff)
        {
            VEN_ERR("Cmdq Bank(%x) is invalid\n", u32CmdqBank);
            return;
        }

        pstCtx->pstMemCmdq      = pstMemCmdq;
        pstCtx->u32CmdqBank     = u32CmdqBank;
        pstCtx->s32CmdqBuffUsed = pstMemCmdq->MHAL_CMDQ_GetMemCmdqUsedSize(pstMemCmdq);
        if (pstCtx->stVencReg.cmdqCount)
            pstMemCmdq->MHAL_CMDQ_WriteRegCmdqMaskMulti(
                pstMemCmdq, (MHAL_CMDQ_MultiCmdBufMask_t *)pstCtx->stVencReg.cmdqBuf, pstCtx->stVencReg.cmdqCount);
        pstMemCmdq->MHAL_CMDQ_WriteRegCmdq(pstMemCmdq, (u32PollBank << 8) | (u32PollOffset << 1), 0xc3d9);

        MHAL_CMDQ_GetMemCmdqBufAddr(pstMemCmdq, &u64CmdqBuffMiuAddrStart);
        s32CmdqBuffUsed = pstMemCmdq->MHAL_CMDQ_GetMemCmdqUsedSize(pstMemCmdq);
        if (s32CmdqBuffUsed < 0)
            VEN_ERR("cmdq buff used size(%d) < 0\n", s32CmdqBuffUsed);
        if (s32CmdqBuffUsed & 0xf)
        {
            pstMemCmdq->MHAL_CMDQ_WriteRegCmdq(pstMemCmdq, (u32CmdqBank << 8) | (0x78 << 1), 0);
            s32CmdqBuffUsed = pstMemCmdq->MHAL_CMDQ_GetMemCmdqUsedSize(pstMemCmdq);
            if (s32CmdqBuffUsed < 0)
                VEN_ERR("cmdq buff used size(%d) < 0\n", s32CmdqBuffUsed);
        }
        u64CmdqBuffMiuAddrEnd = u64CmdqBuffMiuAddrStart + s32CmdqBuffUsed;

        pstEncParam->u32CmdqRegBank          = u32CmdqBank;
        pstEncParam->u32CmdqBuffMiuAddrStart = u64CmdqBuffMiuAddrStart >> 4;
        pstEncParam->u32CmdqBuffMiuAddrEnd   = u64CmdqBuffMiuAddrEnd >> 4;
    }
    else
    {
        pstEncParam->u32CmdqBuffMiuAddrStart = 0;
        pstEncParam->u32CmdqBuffMiuAddrEnd   = 0;
        pstEncParam->u32CmdqRegBank          = 0;
    }
}

static inline int32 _VencWrapperFrameCfgParamsCheck(MhalVencCtx *pstCtx, EncOpenInfo *pstOpenPara, MHAL_VENC_Idx_e eType)
{
    if (pstOpenPara->inPlaceBufferMode == INPLACE_MODE_OFF && !pstOpenPara->subFrameSyncEnable
        && !pstCtx->encParam.vcpuHostLowLatencyEn)
        return 1;

    if (pstOpenPara->u32IFrmSizeThr || pstOpenPara->u32PFrmSizeThr)
    {
        pstOpenPara->u32IFrmSizeThr = 0;
        pstOpenPara->u32PFrmSizeThr = 0;
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
    }

    return 0;
}

static void _VencWrapperResetCtxConfig(MhalVencCtx *pstCtx)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncOpenInfo   *pstOpenPara      = pstCtx->pOpenInfo;
    EncWaveParam  *pstWaveParam     = &pstOpenPara->EncStdParam.waveParam;

    pstHostEncConfig->roiEnable             = 0;
    pstHostEncConfig->bgFps.s32SrcFrameRate = 0;
    pstHostEncConfig->bgFps.s32DstFrameRate = 0;
    pstHostEncConfig->preCusQpmapSumQp      = 0;
    memset(pstHostEncConfig->roiIndex, 0, sizeof(pstHostEncConfig->roiIndex));
    memset(pstHostEncConfig->roiIndexBackup, 0, sizeof(pstHostEncConfig->roiIndexBackup));
    pstCtx->encParam.customMapOpt.roiAvgQp                      = 0;
    pstCtx->encParam.customMapOpt.addrCustomMap                 = 0;
    pstCtx->encParam.customMapOpt.bCustomSmartVideoCodingEnable = 0;

    pstWaveParam->intraRefreshMode        = 0;
    pstWaveParam->intraRefreshArg         = 0;
    pstWaveParam->intraMbRefreshMode      = 0;
    pstWaveParam->intraMbRefreshArg       = 0;
    pstOpenPara->u32SliceRowCount         = 0;
    pstWaveParam->avcSliceMode            = 0;
    pstWaveParam->avcSliceArg             = 0;
    pstWaveParam->independSliceMode       = 0;
    pstWaveParam->independSliceModeArg    = 0;
    pstCtx->encParam.vcpuHostLowLatencyEn = 0;
    pstOpenPara->encodeVuiRbsp            = 1;

    _VencWrapperSetSADConfig(pstCtx, 0);
    memset(&pstCtx->stEncOpsPara.stSadInfo, 0, sizeof(EncSADInfo));

    memset(&pstHostEncConfig->vbVuiBuf, 0, sizeof(vpuBuffer_t));
    memset(&pstHostEncConfig->vbSeiMessageBuf, 0, sizeof(vpuBuffer_t));
    memset(&pstHostEncConfig->vbSadResultBuf, 0, sizeof(vpuBuffer_t));
    memset(&pstHostEncConfig->vbInstCommonBuf, 0, sizeof(vpuBuffer_t));
    pstHostEncConfig->pUsrData      = NULL;
    pstHostEncConfig->iUsrTotalSize = 0;
    pstHostEncConfig->iUsrSize      = 0;
    pstOpenPara->u32EnableOption &= ~0x20;
}

static inline int32 _VencWrapperSetShmParam(MhalVencCtx *pstCtx)
{
    uint32 u32DevId;

    if (pstCtx->pShmInstInfo == NULL)
    {
        VEN_ERR("%s fail", __func__);
        return -1;
    }

    u32DevId = pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId;
    if (pstCtx->pOpenInfo->bitstreamFormat == STD_HEVC)
        pstCtx->pShmInstInfo->stInParam.u16MinQpScaling = g_u32MheMinqpScaling[u32DevId];
    else
        pstCtx->pShmInstInfo->stInParam.u16MinQpScaling = g_u32MfeMinqpScaling[u32DevId];

    pstCtx->pShmInstInfo->stInParam.u16RcSceneRecover     = g_u32RcSceneRecoverPatch;
    pstCtx->pShmInstInfo->stInParam.u16RcBitrateTolerance = HalVcodecMathIntClip3(0, 15, g_u32RcBitrateTolerance);
    pstCtx->pShmInstInfo->stInParam.u8ChangeRcForceI      = pstCtx->bChangeRcModelForceI;
    pstCtx->pShmInstInfo->stInParam.u8VpsTimeInfoEn       = g_u32VpsTimeInfoEn;
    pstCtx->pShmInstInfo->stInParam.u8CustAvcSps          = g_u32CustAvcSps;
    pstCtx->pShmInstInfo->stInParam.u8MoreIQpClipRange    = g_u32MoreClipQPRange;

    if (pstCtx->pFlushCacheCb)
        pstCtx->pFlushCacheCb(pstCtx->pShmInstInfo, 0x100);
    else
        CamOsMemFlush(pstCtx->pShmInstInfo, 0x100);

    return 0;
}

static inline int32 _VencWrapperAllocWorkBuf(MhalVencCtx *pstCtx)
{
    CodecInst      *pstInstance   = pstCtx->pHandle;
    EncInfo        *pstEncInfo    = &pstInstance->CodecInfo->encInfo;
    uint8           u8BufName[64] = {0};
    unsigned long   u64CoreIdx    = pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId;
    MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
    codec3_info_t  *pstCodec3Device;

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u64CoreIdx);

    pstEncInfo->vbWork.size             = VENC_WORK_BUF_SIZE;
    pstCtx->stMiuProtectBuf.size        = VENC_WORK_BUF_SIZE;
    pstCtx->stMiuProtectBuf.u64PhysAddr = 0;
    CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%s_%d_%d", "ven_work", "ven_task", pstCtx->u8CtxId,
                  u64CoreIdx);
    if (pstVcodecAttr->bMiuProtectHeapValid
        && !DrvVcodecVdiMmaAlloc(pstCodec3Device, NULL, &pstCtx->stMiuProtectBuf, pstVcodecAttr->u8MMAHeapName,
                                 (char *)u8BufName, 1, MMA_CODEC_TYPE_ENCODE))
    {
        pstEncInfo->vbWork.u64PhysAddr = pstCtx->stMiuProtectBuf.u64PhysAddr;
        pstEncInfo->vbWork.pVirtAddr   = pstCtx->stMiuProtectBuf.pVirtAddr;
        pstCtx->bMiuProtectBufFlag     = 1;
    }
    else
    {
        pstCtx->stMiuProtectBuf.u64PhysAddr = 0;
        pstCtx->stMiuProtectBuf.pVirtAddr   = NULL;
        pstCtx->bMiuProtectBufFlag          = 0;
        CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_work", pstCtx->u8CtxId,
                      pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
        if (DrvVcodecVdiAllocateDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vbWork, (char *)u8BufName,
                                          MMA_CODEC_TYPE_ENCODE, 1)
            < 0)
        {
            VEN_ERR("alloc %s memory failed\n", u8BufName);
            pstEncInfo->vbWork.u64PhysAddr = 0;
            pstEncInfo->vbWork.size        = 0;
            pstEncInfo->vbWork.pVirtAddr   = NULL;
            return -1;
        }
    }

    pstCtx->pShmInstInfo = pstEncInfo->vbWork.pVirtAddr + VENC_SHM_INST_OFFSET;
    pstCtx->hostEncConfig.vbVuiBuf.pVirtAddr =
        pstEncInfo->vbWork.pVirtAddr + pstEncInfo->vbWork.size - VENC_VUI_BUF_SIZE;
    pstCtx->hostEncConfig.vbVuiBuf.u64PhysAddr =
        pstEncInfo->vbWork.u64PhysAddr + pstEncInfo->vbWork.size - VENC_VUI_BUF_SIZE;
    pstCtx->hostEncConfig.vbVuiBuf.size =
        (pstCtx->pOpenInfo->bitstreamFormat == STD_AVC) ? VPU_ALIGN16(sizeof(h264_vui_t)) : VPU_ALIGN16(sizeof(h265_vui_t));

    if (DrvVcodecVdiGetDumpRegBuffer(u64CoreIdx, pstCtx->u8CtxId, &pstEncInfo->vbDumpReg))
    {
        VEN_ERR("%s:%d %d-%d error.\n", __FUNCTION__, 3020, u64CoreIdx, pstCtx->u8CtxId);
        return -1;
    }

    return 0;
}

static inline int32 _VencWrapperAllocMemory(MhalVencCtx *pstCtx)
{
    CodecInst   *pstInstance       = pstCtx->pHandle;
    EncInfo     *pstEncInfo        = &pstInstance->CodecInfo->encInfo;
    EncOpenInfo *pstOpenParam      = pstEncInfo->openInfo;
    EncOpenInfo *pstOpenPara       = pstCtx->pOpenInfo;
    int32        s32ReconNum       = pstCtx->stInitParam.minFrameBufferCount;
    int32        s32FrameBufNum    = s32ReconNum;
    int32        s32ExtraLine      = 0;
    uint32       u32ReconFbStride  = VPU_ALIGN32((uint32)pstOpenPara->picWidth);
    uint32       u32ReconFbHeight;
    uint32       u32BufWidth;
    uint32       u32BufHeight;
    uint32       u32MvColSize;
    uint32       u32FbcYTblSize;
    uint32       u32FbcCTblSize;
    uint32       u32SubSampledSize;
    int32        s32MvCount;
    uint8        u8BufName[32] = {0};
    int32        i, j;

    if (pstOpenParam->inPlaceBufferMode)
        s32ExtraLine = pstOpenParam->u8DramSizeRefineFlag ? 160 : 256;
    u32ReconFbHeight = VPU_ALIGN16((uint32)(pstOpenPara->picHeight + s32ExtraLine));
    u32BufWidth      = VPU_ALIGN8((uint32)pstOpenParam->picWidth);
    u32BufHeight     = VPU_ALIGN8((uint32)pstOpenParam->picHeight);
    s32MvCount       = pstOpenParam->u8DramSizeRefineFlag ? 1 : s32ReconNum;
    if (pstOpenPara->inPlaceBufferMode)
        s32FrameBufNum = s32ReconNum - 1;

    memset(pstCtx->stReconFb, 0, sizeof(pstCtx->stReconFb));
    for (i = 0; i < s32FrameBufNum; i++)
    {
        if (pstOpenParam->u8DramSizeRefineFlag)
        {
            if (pstOpenParam->inPlaceBufferMode == INPLACE_MODE_OFF
                || (i == 0 && pstOpenPara->inPlaceBufferMode == INPLACE_MODE_LONGTERM
                    && pstCtx->hostEncConfig.useAsLongtermPeriod == pstOpenParam->EncStdParam.waveParam.intraPeriod))
                u32ReconFbHeight = VPU_ALIGN16((uint32)pstCtx->pOpenInfo->picHeight);
            else
                u32ReconFbHeight = VPU_ALIGN16((uint32)(pstCtx->pOpenInfo->picHeight + 160));
        }

        pstCtx->stReconBufInfo[i].size = u32ReconFbStride * u32ReconFbHeight * 3 / 2;
        if (pstOpenPara->inPlaceBufferMode && (pstCtx->pOpenInfo->picWidth % 32 > 0)
            && (pstCtx->pOpenInfo->picWidth % 32 <= 16))
        {
            pstOpenParam->reservedBufSize = u32ReconFbStride * 4;
            pstCtx->stReconBufInfo[i].size += pstOpenParam->reservedBufSize;
        }
        else
        {
            pstOpenParam->reservedBufSize = 0;
        }
        pstCtx->stReconBufInfo[i].size = VPU_ALIGN4096(pstCtx->stReconBufInfo[i].size);
        if (pstCtx->stReconBufInfo[i].size < VENC_MIN_BUF_SIZE)
            pstCtx->stReconBufInfo[i].size = VENC_MIN_BUF_SIZE;

        CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%d_%d_%d", "ven_rec", pstCtx->u8CtxId, i,
                      pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
        if (DrvVcodecVdiAllocateDmaMemory(pstCtx, pstCtx->pOpenInfo->coreIdx, &pstCtx->stReconBufInfo[i],
                                          (char *)u8BufName, MMA_CODEC_TYPE_ENCODE, 0))
        {
            for (j = 0; j < s32FrameBufNum; j++)
            {
                if (pstCtx->stReconBufInfo[j].u64PhysAddr)
                    DrvVcodecVdiFreeDmaMemory(pstCtx, pstCtx->pOpenInfo->coreIdx, &pstCtx->stReconBufInfo[j],
                                              MMA_CODEC_TYPE_ENCODE);
            }
            memset(pstCtx->stReconFb, 0, sizeof(pstCtx->stReconFb));
            VEN_ERR("stReconBuf.size: 0x%x.\n", pstCtx->stReconBufInfo[i].size);
            return -1;
        }
        pstCtx->stReconFb[i].bufY         = pstCtx->stReconBufInfo[i].u64PhysAddr;
        pstCtx->stReconFb[i].bufCb        = 0;
        pstCtx->stReconFb[i].bufCr        = 0;
        pstCtx->stReconFb[i].size         = pstCtx->stReconBufInfo[i].size;
        pstCtx->stReconFb[i].height       = u32ReconFbHeight;
        pstCtx->stReconFb[i].updateFbInfo = 1;
    }

    if (pstInstance->codecMode == W_HEVC_ENC)
    {
        pstEncInfo->vpuBufMV.u64PhysAddr = 0;
        u32MvColSize                     = VPU_ALIGN64(u32BufWidth) / 64 * VPU_ALIGN64(u32BufHeight) * 2;
        pstEncInfo->vpuBufMV.size        = VPU_ALIGN4096(u32MvColSize * s32MvCount) + 4096;
    }
    else if (pstInstance->codecMode == W_AVC_ENC)
    {
        pstEncInfo->vpuBufMV.u64PhysAddr = 0;
        u32MvColSize                     = WAVE5_ENC_AVC_MVCOL_BUF_SIZE(u32BufWidth, u32BufHeight);
        pstEncInfo->vpuBufMV.size        = VPU_ALIGN4096(u32MvColSize * s32MvCount) + 4096;
    }
    if (pstEncInfo->vpuBufMV.size < VENC_MIN_BUF_SIZE)
        pstEncInfo->vpuBufMV.size = VENC_MIN_BUF_SIZE;
    CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_mv", pstCtx->u8CtxId,
                  pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
    if (DrvVcodecVdiAllocateDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vpuBufMV, (char *)u8BufName,
                                      MMA_CODEC_TYPE_ENCODE, 0)
        < 0)
    {
        VEN_ERR("alloc %s memory failed\n", u8BufName);
        pstEncInfo->vpuBufMV.u64PhysAddr = 0;
        pstEncInfo->vpuBufMV.size        = 0;
        pstEncInfo->vpuBufMV.pVirtAddr   = NULL;
        return -1;
    }

    u32FbcYTblSize                       = WAVE5_FBC_LUMA_TABLE_SIZE(u32BufWidth, u32BufHeight);
    pstEncInfo->vpuBufFbcYTbl.u64PhysAddr = 0;
    pstEncInfo->vpuBufFbcYTbl.size        = VPU_ALIGN4096(u32FbcYTblSize * s32ReconNum) + 4096;
    if (pstEncInfo->vpuBufFbcYTbl.size < VENC_MIN_BUF_SIZE)
        pstEncInfo->vpuBufFbcYTbl.size = VENC_MIN_BUF_SIZE;
    CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_fcty", pstCtx->u8CtxId,
                  pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
    if (DrvVcodecVdiAllocateDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vpuBufFbcYTbl, (char *)u8BufName,
                                      MMA_CODEC_TYPE_ENCODE, 0)
        < 0)
    {
        VEN_ERR("alloc %s memory failed\n", u8BufName);
        pstEncInfo->vpuBufFbcYTbl.u64PhysAddr = 0;
        pstEncInfo->vpuBufFbcYTbl.size        = 0;
        pstEncInfo->vpuBufFbcYTbl.pVirtAddr   = NULL;
        return -1;
    }

    u32FbcCTblSize                       = WAVE5_FBC_CHROMA_TABLE_SIZE(u32BufWidth, u32BufHeight);
    pstEncInfo->vpuBufFbcCTbl.u64PhysAddr = 0;
    pstEncInfo->vpuBufFbcCTbl.size        = VPU_ALIGN4096(u32FbcCTblSize * s32ReconNum) + 4096;
    if (pstEncInfo->vpuBufFbcCTbl.size < VENC_MIN_BUF_SIZE)
        pstEncInfo->vpuBufFbcCTbl.size = VENC_MIN_BUF_SIZE;
    CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_fctc", pstCtx->u8CtxId,
                  pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
    if (DrvVcodecVdiAllocateDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vpuBufFbcCTbl, (char *)u8BufName,
                                      MMA_CODEC_TYPE_ENCODE, 0)
        < 0)
    {
        VEN_ERR("alloc %s memory failed\n", u8BufName);
        pstEncInfo->vpuBufFbcCTbl.u64PhysAddr = 0;
        pstEncInfo->vpuBufFbcCTbl.size        = 0;
        pstEncInfo->vpuBufFbcCTbl.pVirtAddr   = NULL;
        return -1;
    }

    if (pstOpenParam->bitstreamFormat == STD_AVC)
        u32SubSampledSize = WAVE5_AVC_SUBSAMPLED_ONE_SIZE(u32BufWidth, u32BufHeight);
    else
        u32SubSampledSize = WAVE5_SUBSAMPLED_ONE_SIZE(u32BufWidth, u32BufHeight);
    pstEncInfo->vbSubSamBuf.size = VPU_ALIGN4096(u32SubSampledSize * s32ReconNum) + 4096;
    if (pstEncInfo->vbSubSamBuf.size < VENC_MIN_BUF_SIZE)
        pstEncInfo->vbSubSamBuf.size = VENC_MIN_BUF_SIZE;
    pstEncInfo->vbSubSamBuf.u64PhysAddr = 0;
    CamOsSnprintf((char *)u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_rdo", pstCtx->u8CtxId,
                  pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
    if (DrvVcodecVdiAllocateDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vbSubSamBuf, (char *)u8BufName,
                                      MMA_CODEC_TYPE_ENCODE, 0)
        < 0)
    {
        VEN_ERR("alloc %s memory failed\n", u8BufName);
        pstEncInfo->vbSubSamBuf.u64PhysAddr = 0;
        pstEncInfo->vbSubSamBuf.size        = 0;
        pstEncInfo->vbSubSamBuf.pVirtAddr   = NULL;
        return -1;
    }

    pstEncInfo->vbTask.size        = 0;
    pstEncInfo->vbTask.u64PhysAddr = 0;

    return 0;
}

static int32 _VencWrapperReleaseMemory(MhalVencCtx *pstCtx)
{
    CodecInst      *pstInstance = pstCtx->pHandle;
    EncInfo        *pstEncInfo  = &pstInstance->CodecInfo->encInfo;
    codec3_info_t  *pstCodec3Device;
    MhalVcodecAttr *pstVcodecAttr;
    int32           i;

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
    pstVcodecAttr   = DrvVcodec40GetMhalVcodecAttr();

    if (pstEncInfo->vbScratch.size)
        DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vbScratch, MMA_CODEC_TYPE_ENCODE);

    if (!pstCtx->bMiuProtectBufFlag && pstEncInfo->vbWork.size)
        DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vbWork, MMA_CODEC_TYPE_ENCODE);
    if (pstCtx->bMiuProtectBufFlag)
        DrvVcodecVdiMmaFree(pstCodec3Device, pstCtx, &pstCtx->stMiuProtectBuf, MMA_CODEC_TYPE_ENCODE,
                            pstVcodecAttr->u8MMAHeapName);

    if (pstEncInfo->vpuBufFrame.size)
    {
        if (pstEncInfo->frmAllocateExt == 0)
            DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vpuBufFrame, MMA_CODEC_TYPE_ENCODE);
    }

    if (pstInstance->codecMode == W_HEVC_ENC || pstInstance->codecMode == W_AVC_ENC)
    {
        if (pstEncInfo->vbSubSamBuf.size)
            DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vbSubSamBuf, MMA_CODEC_TYPE_ENCODE);

        if (pstEncInfo->vpuBufMV.size)
            DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vpuBufMV, MMA_CODEC_TYPE_ENCODE);

        if (pstEncInfo->vpuBufFbcYTbl.size)
            DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vpuBufFbcYTbl, MMA_CODEC_TYPE_ENCODE);

        if (pstEncInfo->vpuBufFbcCTbl.size)
            DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vpuBufFbcCTbl, MMA_CODEC_TYPE_ENCODE);
    }

    if (pstEncInfo->vpuBufPPU.size)
    {
        if (pstEncInfo->ppuAllocateExt == 0)
            DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vpuBufPPU, MMA_CODEC_TYPE_ENCODE);
    }

    if (pstEncInfo->vbSubSampFrame.size)
        DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vbSubSampFrame, MMA_CODEC_TYPE_ENCODE);
    if (pstEncInfo->vbMvcSubSampFrame.size)
        DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vbMvcSubSampFrame, MMA_CODEC_TYPE_ENCODE);

    if ((!pstCtx->bMiuProtectBufFlag || !pstCtx->bMiuProtectTaskBufFlag) && pstEncInfo->vbTask.size)
        DrvVcodecVdiFreeDmaMemory(pstCtx, pstInstance->coreIdx, &pstEncInfo->vbTask, MMA_CODEC_TYPE_ENCODE);

    for (i = 0; i < pstCtx->stInitParam.minFrameBufferCount; i++)
    {
        if (pstCtx->stReconBufInfo[i].u64PhysAddr)
            DrvVcodecVdiFreeDmaMemory(pstCtx, pstCtx->pOpenInfo->coreIdx, &pstCtx->stReconBufInfo[i],
                                      MMA_CODEC_TYPE_ENCODE);
    }

    if (pstCtx->hostEncConfig.vbInstCommonBuf.u64PhysAddr && pstCtx->hostEncConfig.vbInstCommonBuf.pVirtAddr)
        DrvVcodecVdiMmaFree(pstCodec3Device, pstCtx, &pstCtx->hostEncConfig.vbInstCommonBuf, MMA_CODEC_TYPE_ENCODE,
                            NULL);

    return 0;
}

static inline int32 _VencWrapperSetSequenceInfo(MhalVencCtx *pstCtx)
{
    EncHandle      pstEncHandle = pstCtx->pHandle;
    RetType eRet         = RETCODE_SUCCESS;
    int32          s32Timeout   = 30;
    int32          s32Retry     = 3000;
    CamOsTimespec_t stTimer;
    CamOsTimespec_t stTimerStart;

    pstCtx->subFrameSyncCfg.subFrameSyncOn = 0;
    if (pstCtx->stateDoing == 0)
    {
        do
        {
            eRet = DrvVcodecVpuApiEncIssueSeqInit(pstEncHandle);
            if (eRet != RETCODE_QUEUEING_FAILURE)
                break;
            CamOsUsSleep(1000);
        } while (--s32Retry);
        if (eRet != RETCODE_SUCCESS)
        {
            VEN_ERR("%s:%d Failed to DrvVcodecVpuApiEncIssueSeqInit() ret(%d)\n", __FUNCTION__, 1952, eRet);
            return -1;
        }
    }

    pstCtx->stateDoing = 1;
    CamOsGetMonotonicTime(&stTimerStart);
    do
    {
        CamOsUsSleep(3000);
        eRet = DrvVcodecVpuApiEncCompleteSeqInit(pstEncHandle, &pstCtx->stInitParam);
        if (eRet == RETCODE_SUCCESS)
        {
            CamOsGetMonotonicTime(&stTimer);
            break;
        }
        s32Timeout--;
    } while (s32Timeout);

    if (s32Timeout == 0)
    {
        VEN_ERR("%s:%d FAILED TO ENC_PIC_HDR: ret(%d), SEQERR(%08x)\n", __FUNCTION__, 1991, eRet,
                pstCtx->stInitParam.seqInitErrReason);
        return -1;
    }

    pstCtx->stateDoing         = 0;
    pstCtx->state              = ENCODER_STATE_INIT_SEQ;
    pstCtx->fbCount.reconFbNum = pstCtx->stInitParam.minFrameBufferCount;

    return 0;
}

static int32 _VencWrapperSetParamStreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, uint32 u32InternalCodec3DevId)
{
    MhalVencCtx *pstCtx         = pstInstHandle;
    EncOpenInfo *pstOpenPara    = pstCtx->pOpenInfo;
    CodecInst   *pstInstance    = pstCtx->pHandle;
    int32        s32FrameStride = VPU_ALIGN32((uint32)pstOpenPara->picWidth);
    EncInfo     *pstEncInfo     = &pstInstance->CodecInfo->encInfo;
    int32        s32Ret;
    RetType eRet;

    memset(pstEncInfo, 0, sizeof(EncInfo));
    pstEncInfo->openInfo = pstCtx->pOpenInfo;

    if (pstCtx->eStatus > CODEC_STATE_IDLE || pstCtx->state > ENCODER_STATE_READY)
    {
        VEN_ERR("%s:%d Error eStatus=%d,%d ctx=%d,dev=%d.\n", __FUNCTION__, 3430, pstCtx->eStatus, pstCtx->state,
                pstCtx->u8CtxId, pstInstance->coreIdx);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    if (_VencWrapperSpecForceDisable(pstCtx))
    {
        s32Ret = E_MHAL_ERR_NOT_SUPPORT;
        goto fail;
    }

    if (_VencWrapperAllocWorkBuf(pstCtx) < 0)
    {
        s32Ret = E_MHAL_ERR_NOMEM;
        goto fail;
    }
    pstCtx->state = ENCODER_STATE_WORKBUF_READY;

    _VencWrapperAllocInstCommonInfo(pstCtx, pstOpenPara->bitstreamFormat);

    if (pstOpenPara->encodeVuiRbsp == 1)
    {
        if (_VencWrapperCopyVuiInfo(pstCtx))
            pstOpenPara->encodeVuiRbsp = 0;
    }
    if (pstOpenPara->EncStdParam.waveParam.scalingListEnable)
    {
        if (_VencWrapperCopyScalingList(pstCtx) < 0)
            pstOpenPara->EncStdParam.waveParam.scalingListEnable = 0;
    }

    if (pstCtx->state > ENCODER_STATE_WORKBUF_READY)
    {
        VEN_ERR("%s:%d _CtxStreamOn state:%d invalid\n", __FUNCTION__, 3465, pstCtx->state);
        s32Ret = E_MHAL_ERR_ILLEGAL_PARAM;
        goto fail;
    }

    _VencWrapperSetShmParam(pstCtx);

    eRet = DrvVcodecVpuApiEncOpen(pstCtx, u32InternalCodec3DevId);
    if (eRet != RETCODE_SUCCESS)
    {
        VEN_ERR("DrvVcodecVpuApiEncOpen failed Error code is 0x%x \n", eRet);
        s32Ret = E_MHAL_ERR_ILLEGAL_PARAM;
        goto fail;
    }
    DrvVcodecVpuApiEncGiveCommand(pstCtx->pHandle, SET_SEC_AXI, &pstCtx->hostEncConfig.secAxiUse);
    DrvVcodecVpuApiEncGiveCommand(pstCtx->pHandle, SET_CYCLE_PER_TICK, &pstCtx->cyclePerTick);
    pstCtx->state   = ENCODER_STATE_OPEN;
    pstCtx->eStatus = CODEC_STATE_IDLE;

    if (_VencWrapperSetSequenceInfo(pstCtx) < 0)
    {
        VEN_ERR("SetSequenceInfo failed\n");
        s32Ret = E_MHAL_ERR_ILLEGAL_PARAM;
        goto fail;
    }

    if (pstCtx->stInitParam.minFrameBufferCount > 5)
    {
        VEN_ERR("_CtxStreamOn minFrameBufferCount(%d) is over %d.\n", pstCtx->stInitParam.minFrameBufferCount, 5);
        s32Ret = E_MHAL_ERR_ILLEGAL_PARAM;
        goto fail;
    }

    if (_VencWrapperAllocMemory(pstCtx) < 0)
    {
        s32Ret = E_MHAL_ERR_NOMEM;
        goto fail;
    }
    pstEncInfo->frmAllocateExt = 0;

    eRet = DrvVcodecVpuApiEncRegisterFrameBuffer(pstCtx, pstCtx->pHandle, pstCtx->stReconFb, pstCtx->fbCount.reconFbNum,
                                                 s32FrameStride, 0, COMPRESSED_FRAME_MAP);
    if (eRet != RETCODE_SUCCESS)
    {
        VEN_ERR("%s:%d Failed to DrvVcodecVpuApiEncRegisterFrameBuffer(%d)\n", __FUNCTION__, 3524, eRet);
        s32Ret = E_MHAL_ERR_ILLEGAL_PARAM;
        goto fail;
    }
    pstCtx->state = ENCODER_STATE_STREAM_ON;

    return 0;

fail:
    _VencWrapperReleaseMemory(pstCtx);
    _VencWrapperResetCtxConfig(pstCtx);
    pstCtx->state = ENCODER_STATE_READY;

    return s32Ret;
}

static int32 _VencWrapperSetParamStreamOff(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    MhalVencCtx  *pstCtx = pstInstHandle;
    int32         s32Ret = 0;
    int32         s32Retry = 100;
    EncOutputInfo outputInfo;

    if (pstCtx == NULL)
    {
        VEN_ERR("[%s %d] pstCtx == %p.\n", __FUNCTION__, 3560, pstCtx);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCtx->eStatus > CODEC_STATE_IDLE)
    {
        VEN_ERR("%s:%d Error eStatus=%d,%d ctx=%d,dev=%d.\n", __FUNCTION__, 3565, pstCtx->eStatus, pstCtx->state,
                pstCtx->u8CtxId, pstCtx->pHandle->coreIdx);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    if (pstCtx->state >= ENCODER_STATE_OPEN)
    {
        while (DrvVcodecVpuApiEncClose(pstCtx, pstCtx->pHandle) == RETCODE_VPU_STILL_RUNNING)
        {
            if (--s32Retry == 0)
            {
                VEN_ERR("%s:%d ctx=%d close timeout.\n", __FUNCTION__, 3575, pstCtx->u8CtxId);
                return E_MHAL_ERR_BUSY;
            }
            CamOsMsSleep(100);
            DrvVcodecVpuApiEncGetOutputInfo(pstCtx->pHandle, &outputInfo);
        }
        s32Ret = 0;
    }
    else if (pstCtx->state != ENCODER_STATE_WORKBUF_READY)
    {
        return s32Ret;
    }

    _VencWrapperReleaseMemory(pstCtx);
    _VencWrapperResetCtxConfig(pstCtx);
    pstCtx->frameIdx = 0;
    pstCtx->eStatus  = CODEC_STATE_IDLE;
    pstCtx->state    = ENCODER_STATE_READY;

    return s32Ret;
}

static int32 _VencWrapperSetCropInfo(MhalVencCtx *pstCtx, uint8 u8H264, uint32 u32CropX, uint32 u32CropY,
                                     uint32 u32CropW, uint32 u32CropH)
{
    EncOpenInfo  *pstOpenPara      = pstCtx->pOpenInfo;
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncWaveParam *pstParam         = &pstOpenPara->EncStdParam.waveParam;

    pstOpenPara->picWidth   = u32CropW;
    pstOpenPara->picHeight  = u32CropH;
    pstHostEncConfig->cropX = u32CropX;
    pstHostEncConfig->cropY = u32CropY;

    pstCtx->u32MbsW =
        (u8H264 == 1) ? (pstOpenPara->picWidth + 15) >> 4 : (pstOpenPara->picWidth + 63) >> 6;
    pstCtx->u32MbsH =
        (u8H264 == 1) ? (pstOpenPara->picHeight + 15) >> 4 : (pstOpenPara->picHeight + 63) >> 6;

    pstParam->confWinTop  = 0;
    pstParam->confWinLeft = 0;
    if (u8H264 == 1)
    {
        pstParam->confWinBot   = VPU_ALIGN16(pstCtx->pOpenInfo->picHeight) - pstCtx->pOpenInfo->picHeight;
        pstParam->confWinRight = VPU_ALIGN16(pstCtx->pOpenInfo->picWidth) - pstCtx->pOpenInfo->picWidth;
    }
    else
    {
        pstParam->confWinBot   = VPU_ALIGN8(pstCtx->pOpenInfo->picHeight) - pstCtx->pOpenInfo->picHeight;
        pstParam->confWinRight = VPU_ALIGN8(pstCtx->pOpenInfo->picWidth) - pstCtx->pOpenInfo->picWidth;
    }

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    MhalCodecDev  *pstMhalCodecDev;
    codec3_info_t *pstCodec3Device;
    struct venc_device *pstVencDev;
    unsigned long  u64CoreIdx;
    MS_S32         s32Ret = 0;

    pstMhalCodecDev = DrvVcodecGetVencDev(u32DevId);
    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 6223, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    if (pstMhalCodecDev == NULL)
    {
        VEN_ERR("[%s %d] vcodec ko insmod fail, not expected enter here.\n", __FUNCTION__, 6235);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstMhalCodecDev->s32Users++;
    if (pstMhalCodecDev->bVpuInit)
    {
        *ppstDevHandle = pstMhalCodecDev;
        return 0;
    }

    u64CoreIdx                     = pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId;
    pstCodec3Device                = DrvVcodecVdiGetDeviceInfo(u64CoreIdx);
    pstCodec3Device->bVencDevReset = 0;
    pstVencDev                     = pstMhalCodecDev->pstVencDev;
    pstCodec3Device->coreIdx       = u64CoreIdx;
    pstCodec3Device->pstMhveReg    = (void *)&pstVencDev->regBanks;

    if (pstCodec3Device->stVencMmaCb.Alloc == NULL || pstCodec3Device->stVencMmaCb.Free == NULL
        || pstCodec3Device->stVencMmaCb.Map == NULL || pstCodec3Device->stVencMmaCb.Unmap == NULL
        || pstCodec3Device->stVencMmaCb.Flush == NULL)
    {
        VEN_ERR("venc MMA callback function is NULL!\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    DrvVcodecProcInit(pstMhalCodecDev);

    if (pstMhalCodecDev->instCnt == 0 && pstMhalCodecDev->pstVencDev->bVpuInit == 0)
    {
        DrvVencDevInit(pstMhalCodecDev->pstVencDev);
        if (DrvVcodec40CodecDevPreset(u64CoreIdx))
        {
            VEN_ERR("%s:%d error.\n", __FUNCTION__, 6264);
            s32Ret = E_MHAL_ERR_NOT_CONFIG;
            goto fail;
        }
        DrvVcodec40CodecMiuProtectEnable(&pstCodec3Device->stVencMmaCb);
        pstMhalCodecDev->u32ResetNum[0] = 0;
        pstMhalCodecDev->u32ResetNum[1] = 0;
        pstMhalCodecDev->u32ResetNum[2] = 0;
        if (DrvVcodec40CodecLoadFirmware(u64CoreIdx) < 0)
        {
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>>venc load firmware fail<<<<<<<<<<<<<<<<<<\n");
            s32Ret = E_MHAL_ERR_NOT_SUPPORT;
            DrvVcodec40CodecMiuProtectDisable(&pstCodec3Device->stVencMmaCb);
            goto fail;
        }
        pstMhalCodecDev->pstVencDev->bVpuInit = 1;
    }
    pstMhalCodecDev->pShmDevInfo = pstCodec3Device->stDevShmVdb.pVirtAddr;
    _VencWrapperCreateCmdq(u64CoreIdx);

    *ppstDevHandle            = pstMhalCodecDev;
    pstMhalCodecDev->bVpuInit = 1;

    return 0;

fail:
    DrvVencDevDeinit(pstMhalCodecDev->pstVencDev);
    pstMhalCodecDev->s32Users--;

    return s32Ret;
}

MS_S32 MHAL_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    MhalCodecDev  *pstMhalCodecDev;
    codec3_info_t *pstCodec3Device;
    struct venc_device *pstVencDev;
    uint32         u32DevId   = ((MhalCodecDev *)pstDevHandle)->pstVencDev->u32DevId;
    unsigned long  u64CoreIdx = ((MhalCodecDev *)pstDevHandle)->pstVencDev->u32InternalCodec3DevId;
    MS_S32         s32Ret     = 0;
    RetType eRet;

    pstMhalCodecDev = DrvVcodecGetVencDev(u32DevId);
    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u64CoreIdx);

    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 6317, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    if (pstDevHandle && pstMhalCodecDev && pstDevHandle == pstMhalCodecDev)
    {
        pstMhalCodecDev->s32Users--;
        if (pstMhalCodecDev->s32Users == 0 && pstMhalCodecDev->bVpuInit)
        {
            pstVencDev = pstMhalCodecDev->pstVencDev;
            _VencWrapperDestroyCmdq(u64CoreIdx);
            if (pstVencDev && pstVencDev->instCnt == 0 && pstVencDev->bVpuInit)
            {
                VEN_OUTREG16(pstVencDev->regBase[4] + pstVencDev->regOffset[6] * 4,
                             VEN_INREG16(pstVencDev->regBase[4] + pstVencDev->regOffset[6] * 4) | 0xfe);
                DrvVencDevDeinit(pstMhalCodecDev->pstVencDev);
                eRet = DrvVcodecVpuApiDeInit(u64CoreIdx);
                if (eRet != RETCODE_SUCCESS)
                {
                    VEN_ERR("Failed to vpu deinit, ret: 0x%08x.\n", eRet);
                    s32Ret = E_MHAL_ERR_NOT_SUPPORT;
                }
                pstVencDev->bVpuInit = 0;
                DrvVcodec40CodecMiuProtectDisable(&pstCodec3Device->stVencMmaCb);
            }
            pstMhalCodecDev->bVpuInit = 0;
            DrvVcodecProcDeInit(pstMhalCodecDev);
            pstMhalCodecDev->pShmDevInfo = NULL;
            memset(&pstCodec3Device->stVencMmaCb, 0, sizeof(pstCodec3Device->stVencMmaCb));
            pstMhalCodecDev->ISR_CB   = NULL;
            pstMhalCodecDev->RESET_CB = NULL;
        }
        return s32Ret;
    }

    VEN_ERR("[%s %d]dev:%p %p\n", __FUNCTION__, 6371, pstDevHandle, pstMhalCodecDev);

    return E_MHAL_ERR_NULL_PTR;
}

MS_S32 MHAL_VENC_Wrapper_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MhalCodecDev  *pstDevice = pstDevHandle;
    MhalCodecDev  *pstMhalCodecDev;
    codec3_info_t *pstCodec3Device;
    uint32         u32DevId;
    uint32         u32InternalCodec3DevId;

    u32DevId               = DrvVcodec40MhalDevHandle2DevId(pstDevHandle, 0);
    u32InternalCodec3DevId = DrvVcodec40MhalDevId2CodecDevId(u32DevId, 0);
    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 6392, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }
    if (u32InternalCodec3DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 6394, u32InternalCodec3DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalCodec3DevId);

    switch (eType)
    {
        case E_MHAL_VENC_MMA_CB:
        {
            MHAL_VENC_MMA_CB_t *pstMmaCb = (MHAL_VENC_MMA_CB_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (pstMmaCb->Map && pstMmaCb->Unmap && pstMmaCb->AllocMma && pstMmaCb->FreeMma && pstMmaCb->Flush)
            {
                pstCodec3Device->stVencMmaCb.Alloc            = (void *)pstMmaCb->AllocMma;
                pstCodec3Device->stVencMmaCb.Free             = (void *)pstMmaCb->FreeMma;
                pstCodec3Device->stVencMmaCb.Map              = (void *)pstMmaCb->Map;
                pstCodec3Device->stVencMmaCb.Unmap            = (void *)pstMmaCb->Unmap;
                pstCodec3Device->stVencMmaCb.Flush            = (void *)pstMmaCb->Flush;
                pstCodec3Device->stVencMmaCb.GetMMaHeapName   = (void *)pstMmaCb->GetMMaHeapName;
                pstCodec3Device->stVencMmaCb.SetMiuProtectMMa = (void *)pstMmaCb->SetMiuProtectMMa;
            }
            else
            {
                VEN_ERR("venc MMA callback function is NULL!\n");
                return E_MHAL_ERR_NULL_PTR;
            }
            break;
        }
        case E_MHAL_VENC_CLK:
        case E_MHAL_VENC_CLK_2NDPU:
        case E_MHAL_VENC_CLK_AXI:
            VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __FUNCTION__);
            break;
        case E_MHAL_VENC_SET_FW_PATH:
        {
            int s32Size;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            s32Size = strlen((char *)pstParam);
            if (s32Size > (int)sizeof(g_u8CodecFwPath) - 1)
                VEN_ERR("wf_path  size(%d) overflow maxLength:%d\n", s32Size, sizeof(g_u8CodecFwPath) - 1);
            else
                strncpy((char *)g_u8CodecFwPath, (char *)pstParam, sizeof(g_u8CodecFwPath) - 1);
            break;
        }
        case E_MHAL_VENC_MAX_ENCODE_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pstRes = (MHAL_VENC_Resoluton_t *)pstParam;

            pstMhalCodecDev = DrvVcodecGetVencDev(u32DevId);
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (pstMhalCodecDev && pstMhalCodecDev->bVpuInit)
            {
                VEN_KERN(
                    "venc dev created, not support set E_MHAL_VENC_MAX_ENCODE_RESOLUTION, pls set before createdev\n");
                break;
            }
            if (pstRes->u32Width > 8192 || pstRes->u32Width * pstRes->u32Height > 8192 * 4096)
            {
                pstCodec3Device->stVencMaxSupportRes.s32Width  = 3840;
                pstCodec3Device->stVencMaxSupportRes.s32Height = 2176;
            }
            else
            {
                pstCodec3Device->stVencMaxSupportRes.s32Width  = pstRes->u32Width;
                pstCodec3Device->stVencMaxSupportRes.s32Height = pstRes->u32Height;
            }
            break;
        }
        case E_MHAL_VENC_ISR_CB:
        {
            MHAL_VENC_ISR_CB_t *pstIsrCb = (MHAL_VENC_ISR_CB_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstIsrCb, MHAL_VENC_ISR_CB_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstDevice == NULL || pstDevice->s32MagicNum != VENC_MAGIC_NUM)
            {
                VEN_ERR("CHECK DEV MAGIC NUM FAIL!\n");
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            pstDevice->ISR_CB = pstIsrCb->IsrCB;
            break;
        }
        case E_MHAL_VENC_RESET_CB:
        {
            MHAL_VENC_RESET_CB_t *pstResetCb = (MHAL_VENC_RESET_CB_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstResetCb, MHAL_VENC_RESET_CB_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstDevice == NULL || pstDevice->s32MagicNum != VENC_MAGIC_NUM)
            {
                VEN_ERR("CHECK DEV MAGIC NUM FAIL!\n");
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            pstDevice->RESET_CB = pstResetCb->ResetCB;
            break;
        }
        case E_MHAL_VENC_HW_RESET:
        {
            MHAL_VENC_DevReset_t *pstReset = (MHAL_VENC_DevReset_t *)pstParam;
            int                   s32Ret;

            if (VEN_CHECK_VERSION(pstReset, MHAL_VENC_DevReset_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstDevice == NULL || pstDevice->s32MagicNum != VENC_MAGIC_NUM)
            {
                VEN_ERR("CHECK DEV MAGIC NUM FAIL!\n");
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            CamOsMutexLock(&pstDevice->pstVencDev->stDeviceMutex);
            pstDevice->u32ResetNum[pstDevice->enErrState]++;
            if (pstDevice->enErrState == 1 && pstCodec3Device->bVencDevReset == 0)
            {
                pstDevice->enErrState = 0;
                DrvVcodecDevResume(u32InternalCodec3DevId);
                pstReset->eResetResult = E_MHAL_VENC_RESET_SUCCEED;
            }
            else
            {
                s32Ret = DrvVcodecDevReset(pstDevice, CODEC_VENC_RESET);
                if (s32Ret == 1)
                    pstReset->eResetResult = E_MHAL_VENC_RESET_WAIT_CB;
                else if (s32Ret == 0)
                    pstReset->eResetResult = E_MHAL_VENC_RESET_SUCCEED;
                else
                    pstReset->eResetResult = E_MHAL_VENC_RESET_FAIL;
            }
            CamOsMutexUnlock(&pstDevice->pstVencDev->stDeviceMutex);
            break;
        }
        case E_MHAL_VENC_DEV_HW_PRERESET:
        {
            MHAL_VENC_DevPreReset_t *pstPreReset = (MHAL_VENC_DevPreReset_t *)pstParam;
            int                      s32Ret;

            if (VEN_CHECK_VERSION(pstPreReset, MHAL_VENC_DevPreReset_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstDevice == NULL || pstDevice->s32MagicNum != VENC_MAGIC_NUM)
            {
                VEN_ERR("CHECK DEV MAGIC NUM FAIL!\n");
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            CamOsMutexLock(&pstDevice->pstVencDev->stDeviceMutex);
            s32Ret = DrvVcodecDevReset(pstDevice, CODEC_VENC_PRE_RESET);
            if (s32Ret == 1)
                pstPreReset->ePreResetResult = E_MHAL_VENC_PRE_RESET_WAIT_CB;
            else if (s32Ret == 0)
                pstPreReset->ePreResetResult = E_MHAL_VENC_PRE_RESET_SUCCEED;
            else
                pstPreReset->ePreResetResult = E_MHAL_VENC_PRE_RESET_FAIL;
            CamOsMutexUnlock(&pstDevice->pstVencDev->stDeviceMutex);
            break;
        }
        case E_MHAL_VENC_DEV_BASE_ADDR:
        {
            MHAL_VENC_BaseAddr_t *pstBaseAddr = (MHAL_VENC_BaseAddr_t *)pstParam;

            pstMhalCodecDev = DrvVcodecGetVencDev(u32DevId);
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstBaseAddr, MHAL_VENC_BaseAddr_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstMhalCodecDev && pstMhalCodecDev->bVpuInit)
            {
                VEN_KERN("venc dev created, not support set E_MHAL_VENC_DEV_BASE_ADDR, pls set before createdev\n");
                break;
            }
            if (pstBaseAddr->u64BaseAddr > 0xFFFF00000ULL)
            {
                VEN_ERR("E_MHAL_VENC_DEV_BASE_ADDR BaseAddr > 0xFFFF(16bit reg max) * 0x100000(1MB)\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            if (pstBaseAddr->u64BaseAddr & 0xFFFFF)
                pstBaseAddr->u64BaseAddr &= 0xFFFF00000ULL;
            if (pstBaseAddr->u64BaseAddr >= 0x100000)
                pstCodec3Device->u64RegAddrBase = pstBaseAddr->u64BaseAddr - 0x100000;
            else
                pstCodec3Device->u64RegAddrBase = pstBaseAddr->u64BaseAddr;
            break;
        }
        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __FUNCTION__, eType);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MhalCodecDev *pstDevice = pstDevHandle;
    uint32        u32DevId;
    uint32        u32InternalCodec3DevId;

    u32DevId               = DrvVcodec40MhalDevHandle2DevId(pstDevHandle, 0);
    u32InternalCodec3DevId = DrvVcodec40MhalDevId2CodecDevId(u32DevId, 0);
    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 6743, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }
    if (u32InternalCodec3DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 6744, u32InternalCodec3DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    if (eType == E_MHAL_VENC_CLK || eType == E_MHAL_VENC_CLK_2NDPU || eType == E_MHAL_VENC_CLK_AXI)
    {
        VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __FUNCTION__);
        return 0;
    }

    switch (eType)
    {
        case E_MHAL_VENC_HW_IRQ_NUM:
        {
            MHAL_VENC_ParamInt_t *pstInt = (MHAL_VENC_ParamInt_t *)pstParam;

            if (pstParam == NULL || pstDevice == NULL || pstDevice->pstVencDev == NULL)
            {
                VEN_ERR("get device failed \n");
                return E_MHAL_ERR_NULL_PTR;
            }
            pstInt->u32Val = pstDevice->pstVencDev->mheIrq;
            break;
        }
        case E_MHAL_VENC_HW_RESOLUTION_ALIGN:
        {
            MHAL_VENC_ResolutionAlign_t *pstAlign = (MHAL_VENC_ResolutionAlign_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstAlign, MHAL_VENC_ResolutionAlign_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(pstAlign, 0, sizeof(MHAL_VENC_ResolutionAlign_t));
            pstAlign->u32AlignW                 = 8;
            pstAlign->u32AlignH                 = 2;
            pstAlign->u32AlignCropW             = 8;
            pstAlign->u32AlignCropH             = 2;
            pstAlign->u32AlignCropX             = 16;
            pstAlign->u32AlignCropY             = 16;
            pstAlign->u32AlignBufW              = 32;
            pstAlign->u32AlignBufH              = 32;
            pstAlign->tInputNormal.u32AlignBufW = 32;
            pstAlign->tInputNormal.u32AlignBufH = 32;
            pstAlign->tInputRing.u32AlignBufW   = 32;
            pstAlign->tInputRing.u32AlignBufH   = 2;
            pstAlign->tInputRing.u16AlignRingBufHeight = 2;
            break;
        }
        case E_MHAL_VENC_HW_RESOLUTION_SPEC:
        {
            MHAL_VENC_ResolutionSpec_t *pstSpec = (MHAL_VENC_ResolutionSpec_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstSpec, MHAL_VENC_ResolutionSpec_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(pstSpec, 0, sizeof(MHAL_VENC_ResolutionSpec_t));
            pstSpec->u32MinWidth  = 256;
            pstSpec->u32MinHeight = 128;
            pstSpec->u32MaxWidth  = 8192;
            pstSpec->u32MaxPixel  = 8192 * 4096;
            break;
        }
        case E_MHAL_VENC_EXTRA_CAPABILITY:
        {
            MHAL_VENC_EXTRA_CAPABILITY_t *pstCap = (MHAL_VENC_EXTRA_CAPABILITY_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstCap, MHAL_VENC_EXTRA_CAPABILITY_t, 7))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(pstCap, 0, sizeof(MHAL_VENC_EXTRA_CAPABILITY_t));
            pstCap->bExternalRingSupport   = 1;
            pstCap->u8MaxCountPerChn       = 1;
            pstCap->u8MaxCountPerDev       = 2;
            pstCap->u8MaxChannelNumPerDev  = 64;
            pstCap->bParallelChannelInqueue = 1;
            pstCap->u32MaxDeviceNum        = g_bDisableDeviceVenc1 ? 0 : 1;
            pstCap->bInputCompressSupport  = 1;
            pstCap->bGopSupport            = 1;
            break;
        }
        case E_MHAL_VENC_DEV_SW_SPEC:
        {
            MHAL_VENC_DEV_SW_SPEC_t *pstSpec = (MHAL_VENC_DEV_SW_SPEC_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstSpec, MHAL_VENC_DEV_SW_SPEC_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(pstSpec, 0, sizeof(MHAL_VENC_DEV_SW_SPEC_t));
            pstSpec->u32MaxQp         = VENC_MAX_QP;
            pstSpec->u32MinQp         = VENC_MIN_QP;
            pstSpec->s32RelativeQpMax = 31;
            pstSpec->s32RelativeQpMin = -32;
            break;
        }
        case E_MHAL_VENC_DEV_MAX_SRAM_SIZE:
        {
            MHAL_VENC_ParamInt_t *pstInt          = (MHAL_VENC_ParamInt_t *)pstParam;
            MhalCodecDev         *pstMhalCodecDev = DrvVcodecGetVencDev(u32DevId);
            codec3_info_t        *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalCodec3DevId);

            if (pstParam == NULL)
            {
                VEN_ERR("%s:%d pVEncParam is null.\n", __FUNCTION__, 6921);
                return E_MHAL_ERR_NULL_PTR;
            }
            if (pstMhalCodecDev == NULL || pstMhalCodecDev->bVpuInit == 0)
            {
                VEN_ERR(
                    "dev not created:%p, not support get E_MHAL_VENC_DEV_MAX_SRAM_SIZE, pls set after createdev\n",
                    pstMhalCodecDev);
                return E_MHAL_ERR_SYS_NOTREADY;
            }
            if (VEN_CHECK_VERSION(pstInt, MHAL_VENC_ParamInt_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstInt->u32Val = 0;
            pstInt->u32Val = pstCodec3Device->u32VencMaxSramSize;
            break;
        }
        case E_MHAL_VENC_HW_CMDQ_BUF_LEN:
        {
            MHAL_VENC_ParamInt_t *pstInt        = (MHAL_VENC_ParamInt_t *)pstParam;
            MhalVcodecAttr       *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();

            if (pstParam == NULL)
            {
                VEN_ERR("%s:%d pVEncParam is null.\n", __FUNCTION__, 6951);
                return E_MHAL_ERR_NULL_PTR;
            }
            if (VEN_CHECK_VERSION(pstInt, MHAL_VENC_ParamInt_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstInt->u32Val = 0x400;
            if (pstVcodecAttr->pau8VencHvsdFilterTable[0][0] || pstVcodecAttr->pau8VencHvsdFilterTable[1][0])
                pstInt->u32Val = 0x1800;
            break;
        }
        case E_MHAL_VENC_DEV_SUPPORT:
        {
            MHAL_VENC_DevSupport_t *pstSupport = (MHAL_VENC_DevSupport_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstSupport, MHAL_VENC_DevSupport_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstSupport->bDevSupport = 1;
            break;
        }
        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __FUNCTION__, eType);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

static inline int32 _VencWrapperSetEncOpenParamDefault(EncOpenInfo *pstEncOP, CodStd eBitFormat, uint32 u32CoreIdx)
{
    EncWaveParam *pstParam = &pstEncOP->EncStdParam.waveParam;
    int32         i;
    int32         s32ProductId;

    pstEncOP->coreIdx         = u32CoreIdx;
    s32ProductId              = DrvVcodecVpuApiGetProductId(pstEncOP->coreIdx);
    pstEncOP->bitstreamFormat = eBitFormat;

    pstEncOP->u32EnableOption          = 0;
    pstEncOP->bitRate                  = 0;
    pstEncOP->bSmartVideoCodingEnable  = 0;
    pstEncOP->u32SmartVideoCodingBitRate = 0;
    pstEncOP->rcInitDelay              = 0;
    pstEncOP->picWidth                 = 352;
    pstEncOP->picHeight                = 288;
    pstEncOP->lineBufIntEnFlag         = 1;
    pstEncOP->s32MeSearchRange         = 3;
    pstEncOP->meBlkMode                = 0;
    pstEncOP->inPlaceBufferMode        = INPLACE_MODE_SHORTTERM;
    pstEncOP->frameSkipDisable         = 1;
    pstEncOP->gopSize                  = 30;
    pstEncOP->sliceMode.sliceMode      = 0;
    pstEncOP->sliceMode.sliceSizeMode  = 0;
    pstEncOP->sliceMode.sliceSize      = 0;
    pstEncOP->intraRefreshNum          = 0;
    pstEncOP->rcIntraQp                = -1;
    pstEncOP->userQpMax                = -1;
    pstEncOP->userGamma                = 0x6000;
    pstEncOP->rcIntervalMode           = 1;
    pstEncOP->mbInterval               = 0;
    pstEncOP->intraCostWeight          = 400;
    pstEncOP->s32MeUseZeroPmv          = 0;
    pstEncOP->bitrateChangePosition    = 80;
    pstParam->scalingListEnable        = 0;
    pstParam->customLambdaEnable       = 0;
    pstEncOP->subFrameSyncEnable       = 0;
    pstEncOP->subFrameSyncMode         = 0;
    pstEncOP->s8IQpDelta               = 0;
    pstEncOP->u32IFrmSizeThr           = 0;
    pstEncOP->u32PFrmSizeThr           = 0;
    pstEncOP->u32MaxIFrmSize           = 0;
    pstEncOP->u32MaxPFrmSize           = 0;
    pstEncOP->u32MaxIPProp             = 0;
    pstEncOP->u32MinStillPercent       = 35;
    pstEncOP->u32MotionSensitivity     = 100;
    pstEncOP->u8MotionResponseLevel    = 5;
    pstEncOP->u8MdDownSpeedRatio       = 0;
    pstEncOP->u8StillBitrateCompensate = 0;
    pstEncOP->u8MaxStillQp             = 40;
    pstEncOP->u8GradientLevel          = 0;
    pstEncOP->u8DramSizeRefineFlag     = (g_u32DramSizeRefine == 1) ? 1 : 0;

    if (eBitFormat == STD_HEVC || (eBitFormat == STD_AVC && s32ProductId == PRODUCT_ID_521))
    {
        if (eBitFormat == STD_HEVC)
            pstParam->profile = 1;
        else
            pstParam->profile = 2;
        pstParam->level                = 0;
        pstParam->tier                 = 0;
        pstParam->internalBitDepth     = 8;
        pstEncOP->srcBitDepth          = 8;
        pstParam->losslessEnable       = 0;
        pstParam->constIntraPredFlag   = 0;
        pstParam->useLongTerm          = 0;
        pstParam->decodingRefreshType  = 2;
        pstParam->intraQP              = 32;
        pstParam->intraPeriod          = 30;
        pstParam->pframeQP             = 32;
        pstParam->confWinTop           = 0;
        pstParam->confWinBot           = 0;
        pstParam->confWinLeft          = 0;
        pstParam->confWinRight         = 0;
        pstParam->independSliceMode    = 0;
        pstParam->independSliceModeArg = 0;
        pstParam->dependSliceMode      = 0;
        pstParam->dependSliceModeArg   = 0;
        pstParam->intraRefreshMode     = 0;
        pstParam->intraRefreshArg      = 0;
        pstParam->useRecommendEncParam = 0;
        pstParam->cuSizeMode           = 7;
        pstParam->tmvpEnable           = (g_u32DramSizeRefine == 1) ? 0 : 1;
        pstParam->wppEnable            = 0;
        pstParam->maxNumMerge          = 2;
        pstParam->disableDeblk         = 0;
        pstParam->lfCrossSliceBoundaryEnable = 1;
        pstParam->betaOffsetDiv2       = 0;
        pstParam->tcOffsetDiv2         = 0;
        pstParam->skipIntraTrans       = 1;
        pstParam->saoEnable            = 1;
        pstParam->intraNxNEnable       = 1;

        pstEncOP->rcEnable       = 0;
        pstEncOP->rcMode         = RC_MODE_INVALID;
        pstEncOP->frameRateInfo  = 0;
        pstEncOP->u32RealtimeFps = 1;
        pstEncOP->vbvBufferSize  = 1000;

        pstParam->roiEnable    = 1;
        pstParam->bitAllocMode = 0;
        for (i = 0; i < 8; i++)
            pstParam->fixedBitRatio[i] = 1;
        pstParam->cuLevelRCEnable = 1;
        pstParam->hvsQPEnable     = 1;
        pstParam->hvsQpScale      = 2;

        pstParam->minQpI     = VENC_MIN_QP;
        pstParam->maxQpI     = VENC_MAX_QP;
        pstParam->minQpP     = VENC_MIN_QP;
        pstParam->maxQpP     = VENC_MAX_QP;
        pstParam->minQpB     = VENC_MIN_QP;
        pstParam->maxQpB     = VENC_MAX_QP;
        pstParam->maxDeltaQp = 10;

        _VencWrapperResetgopParameter(pstEncOP);

        pstParam->timeScale          = 0;
        pstParam->numTicksPocDiffOne = 0;
        pstParam->numUnitsInTick     = 0;

        pstParam->chromaCbQpOffset = 0;
        pstParam->chromaCrQpOffset = 0;
        pstParam->initialRcQp      = 63;

        pstParam->nrYEnable        = 0;
        pstParam->nrCbEnable       = 0;
        pstParam->nrCrEnable       = 0;
        pstParam->nrNoiseEstEnable = 1;
        pstParam->nrNoiseSigmaY    = 0;
        pstParam->nrNoiseSigmaCb   = 0;
        pstParam->nrNoiseSigmaCr   = 0;
        pstParam->nrIntraWeightY   = 7;
        pstParam->nrIntraWeightCb  = 7;
        pstParam->nrIntraWeightCr  = 7;
        pstParam->nrInterWeightY   = 4;
        pstParam->nrInterWeightCb  = 4;
        pstParam->nrInterWeightCr  = 4;

        pstParam->monochromeEnable        = 0;
        pstParam->strongIntraSmoothEnable = 1;

        pstParam->weightPredEnable = 0;
        pstParam->bgDetectEnable   = 0;
        pstParam->bgThrDiff        = 8;
        pstParam->bgThrMeanDiff    = 1;
        pstParam->bgLambdaQp       = 32;
        pstParam->bgDeltaQp        = 3;

        pstParam->customMDEnable           = 0;
        pstParam->pu04DeltaRate            = 0;
        pstParam->pu08DeltaRate            = 0;
        pstParam->pu16DeltaRate            = 0;
        pstParam->pu32DeltaRate            = 0;
        pstParam->pu04IntraPlanarDeltaRate = 0;
        pstParam->pu04IntraDcDeltaRate     = 0;
        pstParam->pu04IntraAngleDeltaRate  = 0;
        pstParam->pu08IntraPlanarDeltaRate = 0;
        pstParam->pu08IntraDcDeltaRate     = 0;
        pstParam->pu08IntraAngleDeltaRate  = 0;
        pstParam->pu16IntraPlanarDeltaRate = 0;
        pstParam->pu16IntraDcDeltaRate     = 0;
        pstParam->pu16IntraAngleDeltaRate  = 0;
        pstParam->pu32IntraPlanarDeltaRate = 0;
        pstParam->pu32IntraDcDeltaRate     = 0;
        pstParam->pu32IntraAngleDeltaRate  = 0;
        pstParam->cu08IntraDeltaRate       = 0;
        pstParam->cu08InterDeltaRate       = 0;
        pstParam->cu08MergeDeltaRate       = 0;
        pstParam->cu16IntraDeltaRate       = 0;
        pstParam->cu16InterDeltaRate       = 0;
        pstParam->cu16MergeDeltaRate       = 0;
        pstParam->cu32IntraDeltaRate       = 0;
        pstParam->cu32InterDeltaRate       = 0;
        pstParam->cu32MergeDeltaRate       = 0;
        pstParam->coefClearDisable         = 0;

        pstParam->rdoSkip             = 1;
        pstParam->lambdaScalingEnable = 1;
        pstParam->transform8x8Enable  = 1;
        pstParam->avcSliceMode        = 0;
        pstParam->avcSliceArg         = 0;
        pstParam->intraMbRefreshMode  = 0;
        pstParam->intraMbRefreshArg   = 1;
        pstParam->mbLevelRcEnable     = 1;
        pstParam->entropyCodingMode   = 1;

        pstParam->enReportMvHisto         = 0;
        pstParam->reportMvHistoThreshold0 = 10;
        pstParam->reportMvHistoThreshold1 = 20;
        pstParam->reportMvHistoThreshold2 = 30;
        pstParam->reportMvHistoThreshold3 = 40;

        pstParam->s2SearchCenterEnable = (g_u32DramSizeRefine == 1) ? 1 : 0;
        pstParam->s2SearchCenterXDiv4  = 0;
        pstParam->s2SearchCenterYDiv4  = 0;
        pstParam->s2SearchRangeXDiv4   = 32;
        pstParam->s2SearchRangeYDiv4   = 16;
    }
    else
    {
        VEN_ERR("Invalid codec standard mode: bitFormat(%d) \n", eBitFormat);
        return 0;
    }

    return 1;
}

MS_S32 MHAL_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle,
                                        MHAL_VENC_ModeType_e eCodecType)
{
    MhalCodecDev  *pstMhalCodecDev = pstDevHandle;
    MhalVencCtx   *pstCtx          = NULL;
    EncOpenInfo   *pstEncOP        = NULL;
    FrameBuffer_t *pstSrcFrame     = NULL;
    uint32         u32DevId;
    MS_S32         s32Ret = 0;

    if (pstMhalCodecDev == NULL)
        return E_MHAL_ERR_NULL_PTR;

    if (pstMhalCodecDev->bVpuInit == 0)
    {
        VEN_ERR("%s:%d Please call CREATE_DEVICE first!!! (bVpuInit=%d).\n", __FUNCTION__, 7017, pstMhalCodecDev->bVpuInit);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    u32DevId = pstMhalCodecDev->pstVencDev->u32DevId;
    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 7021, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    VEN_MEM_CALLOC(pstCtx, sizeof(MhalVencCtx));
    VEN_MEM_CALLOC(pstEncOP, sizeof(EncOpenInfo));
    VEN_MEM_CALLOC(pstSrcFrame, sizeof(FrameBuffer_t));
    if (pstEncOP == NULL || pstCtx == NULL || pstSrcFrame == NULL)
    {
        VEN_ERR("memory alloc fail \n");
        s32Ret = E_MHAL_ERR_NOBUF;
        goto free_mem;
    }
    memset(pstCtx, 0, sizeof(MhalVencCtx));
    memset(pstEncOP, 0, sizeof(EncOpenInfo));
    memset(pstSrcFrame, 0, sizeof(FrameBuffer_t));

    CamOsMutexLock(&pstMhalCodecDev->pstVencDev->stDeviceMutex);
    if (DrvVcodecVpuApiGetCodecInstance(pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId, &pstCtx->pHandle)
        != RETCODE_SUCCESS)
    {
        VEN_ERR("[%s %d] <<< DrvVcodecVpuApiGetCodecInstanceIdx fail\n", __FUNCTION__, 7040);
        s32Ret = E_MHAL_ERR_NOBUF;
        goto fail;
    }

    pstCtx->state                               = ENCODER_STATE_NULL;
    pstCtx->encParam.sourceFrame                = pstSrcFrame;
    pstCtx->u8CtxId                             = pstCtx->pHandle->instIndex;
    pstCtx->pHandle->CodecInfo->encInfo.openInfo = pstEncOP;
    pstCtx->pOpenInfo                           = pstEncOP;
    pstCtx->pWaveParam                          = &pstEncOP->EncStdParam.waveParam;

    _VencWrapperSetEncOpenParamDefault(pstEncOP, (eCodecType == E_MHAL_VENC_MOD_TYPE_264E) ? STD_AVC : STD_HEVC,
                                       pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId);

    pstCtx->encParam.lowlantencyen                 = 1;
    pstCtx->encParam.vcpuHostLowLatencyEn = 0;
    pstCtx->frameIdx                      = 0;
    pstCtx->fbCount.reconFbNum            = 0;
    pstCtx->fbCount.srcFbNum              = 0;
    pstCtx->recRefRingEnable              = 1;
    pstCtx->eInputCompressMode            = 0;
    pstCtx->cyclePerTick                  = 256;
    pstCtx->bChangeRcModelForceI          = g_u32ChangeRcModelForceI;
    pstCtx->pOpenInfo->bitstreamBuffer    = 0;
    pstCtx->pOpenInfo->bitstreamBufferSize = 0;

    *ppstInstHandle     = pstCtx;
    pstCtx->pDevHandle  = pstMhalCodecDev;
    pstMhalCodecDev->instCnt++;
    pstMhalCodecDev->pstVencDev->instCnt++;
    pstMhalCodecDev->pCtx[pstCtx->u8CtxId] = pstCtx;
    pstCtx->state                          = ENCODER_STATE_READY;
    CamOsMutexUnlock(&pstMhalCodecDev->pstVencDev->stDeviceMutex);

    _VencWrapperInitSeiInfo(pstCtx, pstCtx->pOpenInfo->bitstreamFormat);
    _VencWrapperInitVuiInfo(pstCtx);
    _VencWrapperInitVencReg(pstCtx);

    return 0;

fail:
    CamOsMutexUnlock(&pstMhalCodecDev->pstVencDev->stDeviceMutex);
free_mem:
    if (pstSrcFrame)
        VEN_MEM_FREE(pstSrcFrame);
    if (pstEncOP)
        VEN_MEM_FREE(pstEncOP);
    if (pstCtx)
        VEN_MEM_FREE(pstCtx);
    VEN_ERR("[%s %d] <<< CreateInstance fail\n", __FUNCTION__, 7118);

    return s32Ret;
}

MS_S32 MHAL_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    MhalVencCtx  *pstCtx   = pstInstHandle;
    uint32        u32DevId = pstCtx->pDevHandle->pstVencDev->u32DevId;
    MhalCodecDev *pstMhalCodecDev;

    pstMhalCodecDev = DrvVcodecGetVencDev(u32DevId);
    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 7128, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    if (pstCtx == NULL)
    {
        VEN_ERR("[%s %d] Null\n", __FUNCTION__, 7133);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCtx->state > ENCODER_STATE_READY)
        MHAL_VENC_Wrapper_SetParam(pstInstHandle, E_MHAL_VENC_IDX_STREAM_OFF, NULL);

    if (pstCtx->eStatus > CODEC_STATE_IDLE)
    {
        VEN_ERR("%s:%d Error eStatus=%d,%d ctx=%d,dev=%d.\n", __FUNCTION__, 7144, pstCtx->eStatus, pstCtx->state,
                pstCtx->u8CtxId, pstMhalCodecDev->pstVencDev->u32DevId);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    pstCtx->pDevHandle->pCtx[pstCtx->u8CtxId] = NULL;
    pstCtx->state                             = ENCODER_STATE_NULL;
    DrvVcodecVpuApiReleaseCodecInstance(pstCtx->pHandle);
    if (pstCtx->encParam.sourceFrame)
    {
        VEN_MEM_FREE(pstCtx->encParam.sourceFrame);
        pstCtx->encParam.sourceFrame = NULL;
    }
    if (pstCtx->pOpenInfo)
    {
        VEN_MEM_FREE(pstCtx->pOpenInfo);
        pstCtx->pOpenInfo = NULL;
    }
    _VencWrapperDeinitVencReg(pstCtx);
    VEN_MEM_FREE(pstCtx);

    pstMhalCodecDev->instCnt--;
    CamOsMutexLock(&pstMhalCodecDev->pstVencDev->stDeviceMutex);
    pstMhalCodecDev->pstVencDev->instCnt--;
    CamOsMutexUnlock(&pstMhalCodecDev->pstVencDev->stDeviceMutex);

    return 0;
}

static inline int _VencWrapperRingBufModeApi2Drv(MHAL_VENC_RingBufferMode_e eBufMode)
{
    switch (eBufMode)
    {
        case E_MHAL_VENC_RING_BUFFER_HALF:
        case E_MHAL_VENC_RING_BUFFER_WITHIN_ONE_ANY:
        case E_MHAL_VENC_RING_BUFFER_AUTO:
        case E_MHAL_VENC_RING_BUFFER_UDMA:
            return eBufMode;
        default:
            return 0;
    }
}

static inline MHAL_ErrCode_e _VencWrapperSetParamResolution(MhalVencCtx *pstCtx, EncOpenInfo *pstOpenPara,
                                                            MHAL_VENC_Resoluton_t *pstVencRes, MHAL_VENC_Idx_e eType,
                                                            codec3_info_t *pstCodec3Device)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncWaveParam  *pstParam;
    MHAL_ErrCode_e eRet;

    if (VEN_CHECK_VERSION(pstVencRes, MHAL_VENC_Resoluton_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstVencRes->u32Width > pstCodec3Device->stVencMaxSupportRes.s32Width
        || pstVencRes->u32Width * pstVencRes->u32Height
               > pstCodec3Device->stVencMaxSupportRes.s32Width * pstCodec3Device->stVencMaxSupportRes.s32Height)
    {
        VEN_ERR("[%s %d] width(%u) height(%u) out of range\n", __FUNCTION__, 3626, pstVencRes->u32Width,
                pstVencRes->u32Height, pstCodec3Device->stVencMaxSupportRes.s32Width,
                pstCodec3Device->stVencMaxSupportRes.s32Height);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if ((pstVencRes->u32Width & 7) || (pstVencRes->u32Height & 1))
    {
        VEN_ERR("[%s %d] width(%u) 8 Align height(%u) 2 align\n", __FUNCTION__, 3632, pstVencRes->u32Width,
                pstVencRes->u32Height);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstOpenPara = pstCtx->pOpenInfo;
    pstParam    = &pstOpenPara->EncStdParam.waveParam;
    if (pstVencRes->u32Width != pstHostEncConfig->resolutionW || pstVencRes->u32Height != pstHostEncConfig->resolutionH
        || (pstHostEncConfig->cropX == 0 && pstHostEncConfig->cropY == 0 && pstOpenPara->picWidth == 0
            && pstOpenPara->picHeight == 0))
    {
        pstHostEncConfig->cropX      = 0;
        pstHostEncConfig->cropY      = 0;
        pstCtx->pOpenInfo->picWidth  = pstVencRes->u32Width;
        pstCtx->pOpenInfo->picHeight = pstVencRes->u32Height;
    }
    pstHostEncConfig->resolutionW = pstVencRes->u32Width;
    pstHostEncConfig->resolutionH = pstVencRes->u32Height;

    pstCtx->u32MbsW = (eType == E_MHAL_VENC_264_RESOLUTION) ? (pstOpenPara->picWidth + 15) >> 4
                                                            : (pstOpenPara->picWidth + 63) >> 6;
    pstCtx->u32MbsH = (eType == E_MHAL_VENC_264_RESOLUTION) ? (pstOpenPara->picHeight + 15) >> 4
                                                            : (pstOpenPara->picHeight + 63) >> 6;

    if (pstVencRes->eFmt == E_MHAL_VENC_FMT_NV12)
    {
        pstCtx->pOpenInfo->srcFormat      = 0;
        pstCtx->pOpenInfo->nv21           = 0;
        pstCtx->pOpenInfo->cbcrInterleave = 1;
        pstCtx->pOpenInfo->packedFormat   = 0;
    }
    else if (pstVencRes->eFmt == E_MHAL_VENC_FMT_NV21)
    {
        pstCtx->pOpenInfo->srcFormat      = 0;
        pstCtx->pOpenInfo->nv21           = 1;
        pstCtx->pOpenInfo->cbcrInterleave = 1;
        pstCtx->pOpenInfo->packedFormat   = 0;
    }
    else
    {
        pstCtx->pOpenInfo->srcFormat      = 0;
        pstCtx->pOpenInfo->nv21           = 0;
        pstCtx->pOpenInfo->cbcrInterleave = 0;
        pstCtx->pOpenInfo->packedFormat   = 0;
    }
    pstCtx->pOpenInfo->sourceEndian = 0;
    pstCtx->pOpenInfo->cbcrOrder    = 0;

    pstParam->confWinTop  = 0;
    pstParam->confWinLeft = 0;
    if (pstCtx->pOpenInfo->bitstreamFormat == STD_HEVC)
    {
        pstParam->confWinBot   = VPU_ALIGN8(pstCtx->pOpenInfo->picHeight) - pstCtx->pOpenInfo->picHeight;
        pstParam->confWinRight = VPU_ALIGN8(pstCtx->pOpenInfo->picWidth) - pstCtx->pOpenInfo->picWidth;
    }
    else
    {
        pstParam->confWinBot   = VPU_ALIGN16(pstCtx->pOpenInfo->picHeight) - pstCtx->pOpenInfo->picHeight;
        pstParam->confWinRight = VPU_ALIGN16(pstCtx->pOpenInfo->picWidth) - pstCtx->pOpenInfo->picWidth;
    }

    if (_VencWrapperSpecForceDisable(pstCtx))
        return E_MHAL_ERR_NOT_SUPPORT;

    if (pstCtx->stEncOpsPara.stSadInfo.u8SADEnable)
    {
        _VencWrapperSetSADConfig(pstCtx, 0);
        eRet = _VencWrapperSetSADConfig(pstCtx, 1);
        if (eRet)
        {
            VEN_ERR("%s %d. set sad config fail\n", __FUNCTION__, 3703);
            return eRet;
        }
    }

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamCrop(MhalVencCtx *pstCtx, MHAL_VENC_CropCfg_t *pstCrop,
                                                      MHAL_VENC_Idx_e eType)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    uint32         u32CropX, u32CropY, u32CropW, u32CropH;
    MHAL_ErrCode_e eRet;

    if (VEN_CHECK_VERSION(pstCrop, MHAL_VENC_CropCfg_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    u32CropX = pstCrop->stRect.u32X;
    u32CropY = pstCrop->stRect.u32Y;
    u32CropW = pstCrop->stRect.u32W;
    u32CropH = pstCrop->stRect.u32H;

    if (u32CropW > pstHostEncConfig->resolutionW || u32CropH > pstHostEncConfig->resolutionH)
    {
        VEN_ERR("[%s %d] CropW(%d) CropH(%d) out of range(%d %d)\n", __FUNCTION__, 3771, u32CropW, u32CropH,
                pstHostEncConfig->resolutionW, pstHostEncConfig->resolutionH);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (u32CropX + u32CropW > pstHostEncConfig->resolutionW || u32CropY + u32CropH > pstHostEncConfig->resolutionH)
    {
        VEN_ERR("Crop Over Rectangle Crop(%d %d %d %d) w:%d h:%d\n", u32CropX, u32CropW, u32CropY, u32CropH,
                pstHostEncConfig->resolutionW, pstHostEncConfig->resolutionH);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pstCtx->eInputCompressMode == 1)
    {
        if ((u32CropW & 7) || (u32CropH & 1) || (u32CropX & 63) || (u32CropY & 63))
        {
            VEN_ERR("open decompress, Crop X:%d,Y:%d,W %d,H %d Need 64 Align\n", u32CropX, u32CropY, u32CropW, u32CropH);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }
    else if (pstCtx->eInputCompressMode == 2)
    {
        VEN_ERR("open input ifc, can't support crop\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    else
    {
        if ((u32CropW & 7) || (u32CropH & 1) || (u32CropX & 15) || (u32CropY & 15))
        {
            VEN_ERR("Crop X:%d and Y:%d Need 16 Align\n", u32CropX, u32CropY);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }

        if (pstCtx->pOpenInfo->bitstreamFormat == STD_HEVC
            && u32CropY + VPU_ALIGN32(u32CropH) > VPU_ALIGN32(pstHostEncConfig->resolutionH))
        {
            VEN_ERR("H265 Crop Y:%u + H:%u(32 align:%u) over than pic_height:%d(32 align:%d)\n", u32CropY, u32CropH,
                    VPU_ALIGN32(u32CropH), pstHostEncConfig->resolutionH, VPU_ALIGN32(pstHostEncConfig->resolutionH));
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    if (pstCtx->pstNextCtx)
    {
        VEN_ERR("enable subring, can't support crop. ctx %d next bind with %d\n", pstCtx->u8CtxId,
                ((MhalVencCtx *)pstCtx->pstNextCtx)->u8CtxId);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    _VencWrapperSetCropInfo(pstCtx, eType == E_MHAL_VENC_264_CROP, u32CropX, u32CropY, u32CropW, u32CropH);

    if (_VencWrapperSpecForceDisable(pstCtx))
        return E_MHAL_ERR_NOT_SUPPORT;

    if (pstCtx->stEncOpsPara.stSadInfo.u8SADEnable)
    {
        _VencWrapperSetSADConfig(pstCtx, 0);
        eRet = _VencWrapperSetSADConfig(pstCtx, 1);
        if (eRet)
        {
            VEN_ERR("%s %d. set sad config fail\n", __FUNCTION__, 3843);
            return eRet;
        }
    }

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamRef(MhalVencCtx *pstCtx, MHAL_VENC_ParamRef_t *pstRef)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncOpenInfo   *pstOpenPara      = pstCtx->pOpenInfo;
    EncWaveParam  *pstParam         = &pstOpenPara->EncStdParam.waveParam;
    int            s32LayerMode     = GOP_NORMAL_LAYER;
    uint32         u32UseLongTerm   = 0;

    if (VEN_CHECK_VERSION(pstRef, MHAL_VENC_ParamRef_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstRef->u32Enhance == 0)
    {
        s32LayerMode   = GOP_NORMAL_LAYER;
        u32UseLongTerm = 0;
    }
    else if (pstRef->bEnablePred == 1 && pstRef->u32Enhance == 1)
    {
        s32LayerMode   = GOP_TWO_LAYER;
        u32UseLongTerm = 0;
    }
    else if (pstRef->bEnablePred == 1 && pstRef->u32Enhance == 3 && pstRef->u32Base == 1)
    {
        s32LayerMode   = GOP_THREE_LAYER;
        u32UseLongTerm = 0;
    }
    else
    {
        s32LayerMode   = GOP_NORMAL_LAYER;
        u32UseLongTerm = 1;
    }

    if (pstCtx->eRefLayerMode != s32LayerMode
        || (s32LayerMode == GOP_NORMAL_LAYER && pstParam->useLongTerm != u32UseLongTerm))
    {
        if (pstCtx->state > ENCODER_STATE_READY)
            return E_MHAL_ERR_SYS_NOTREADY;
    }

    if (s32LayerMode == GOP_TWO_LAYER || s32LayerMode == GOP_THREE_LAYER)
    {
        if (pstParam->intraRefreshMode)
        {
            pstParam->intraRefreshMode   = 0;
            pstParam->intraRefreshArg    = 0;
            pstParam->intraMbRefreshMode = 0;
            pstParam->intraMbRefreshArg  = 0;
            VEN_SET_OPTION(pstCtx, pstOpenPara, 0x40);
            pstCtx->frameIdx = 0;
        }
    }

    pstCtx->eRefLayerMode = s32LayerMode;
    if (s32LayerMode == GOP_NORMAL_LAYER)
    {
        if (u32UseLongTerm)
        {
            pstHostEncConfig->useAsLongtermPeriod =
                pstRef->bEnablePred ? pstRef->u32Enhance + 1 : pstParam->intraPeriod;
            pstHostEncConfig->refLongtermPeriod     = pstRef->u32Enhance + 1;
            pstHostEncConfig->s32LongtermPredEnable = pstRef->bEnablePred;
            _VencWrapperResetgopParameter(pstOpenPara);
            pstParam->useLongTerm = 1;
            if (pstCtx->recRefRingEnable)
                pstOpenPara->inPlaceBufferMode = INPLACE_MODE_LONGTERM;
        }
        else
        {
            pstHostEncConfig->useAsLongtermPeriod   = 0;
            pstHostEncConfig->refLongtermPeriod     = 0;
            pstHostEncConfig->s32LongtermPredEnable = 0;
            pstParam->useLongTerm                   = 0;
            _VencWrapperResetgopParameter(pstOpenPara);
            if (pstCtx->recRefRingEnable)
                pstOpenPara->inPlaceBufferMode = INPLACE_MODE_SHORTTERM;
        }
    }
    else
    {
        pstHostEncConfig->useAsLongtermPeriod   = 0;
        pstHostEncConfig->refLongtermPeriod     = 0;
        pstHostEncConfig->s32LongtermPredEnable = 0;
        pstParam->useLongTerm                   = 0;
        pstParam->gopPresetIdx                  = 0;
        pstParam->u32PrefixNalEn                = 0;
        if (s32LayerMode == GOP_TWO_LAYER)
        {
            pstParam->gopParam.customGopSize           = 2;
            pstParam->gopParam.picParam[0].picType     = 1;
            pstParam->gopParam.picParam[0].pocOffset   = 1;
            pstParam->gopParam.picParam[0].refPocL0    = 0;
            pstParam->gopParam.picParam[0].refPocL1    = 0;
            pstParam->gopParam.picParam[0].temporalId  = 0;
            pstParam->gopParam.picParam[0].numRefPicL0 = 1;
            pstParam->gopParam.picParam[1].picType     = 1;
            pstParam->gopParam.picParam[1].pocOffset   = 2;
            pstParam->gopParam.picParam[1].refPocL0    = 0;
            pstParam->gopParam.picParam[1].refPocL1    = 0;
            pstParam->gopParam.picParam[1].temporalId  = 0;
            pstParam->gopParam.picParam[1].numRefPicL0 = 1;
        }
        else
        {
            pstParam->gopParam.customGopSize           = 4;
            pstParam->gopParam.picParam[0].picType     = 1;
            pstParam->gopParam.picParam[0].pocOffset   = 1;
            pstParam->gopParam.picParam[0].refPocL0    = 0;
            pstParam->gopParam.picParam[0].refPocL1    = 0;
            pstParam->gopParam.picParam[0].temporalId  = 0;
            pstParam->gopParam.picParam[0].numRefPicL0 = 1;
            pstParam->gopParam.picParam[1].picType     = 1;
            pstParam->gopParam.picParam[1].pocOffset   = 2;
            pstParam->gopParam.picParam[1].refPocL0    = 0;
            pstParam->gopParam.picParam[1].refPocL1    = 0;
            pstParam->gopParam.picParam[1].temporalId  = 0;
            pstParam->gopParam.picParam[1].numRefPicL0 = 1;
            pstParam->gopParam.picParam[2].picType     = 1;
            pstParam->gopParam.picParam[2].pocOffset   = 3;
            pstParam->gopParam.picParam[2].refPocL0    = 2;
            pstParam->gopParam.picParam[2].refPocL1    = 0;
            pstParam->gopParam.picParam[2].temporalId  = 0;
            pstParam->gopParam.picParam[2].numRefPicL0 = 1;
            pstParam->gopParam.picParam[3].picType     = 1;
            pstParam->gopParam.picParam[3].pocOffset   = 4;
            pstParam->gopParam.picParam[3].refPocL0    = 0;
            pstParam->gopParam.picParam[3].refPocL1    = 0;
            pstParam->gopParam.picParam[3].temporalId  = 0;
            pstParam->gopParam.picParam[3].numRefPicL0 = 1;
        }
        if (pstCtx->recRefRingEnable)
            pstOpenPara->inPlaceBufferMode = INPLACE_MODE_OFF;
    }

    _VencWrapperFrameCfgParamsCheck(pstCtx, pstOpenPara, E_MHAL_VENC_264_REF);

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamMapBuf(MhalVencCtx *pstCtx, MHAL_VENC_CustomerMapBuf_t *pstMapBuf)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;

    if (VEN_CHECK_VERSION(pstMapBuf, MHAL_VENC_CustomerMapBuf_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstCtx->eStatus == CODEC_STATE_BUSY)
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstHostEncConfig->vbHostMapBuf.u64PhysAddr != pstMapBuf->tCustomerMap.u64phyAddress
        || pstHostEncConfig->vbHostMapBuf.size != pstMapBuf->tCustomerMap.u32Size)
    {
        pstHostEncConfig->vbHostMapBuf.u64PhysAddr = pstMapBuf->tCustomerMap.u64phyAddress;
        pstHostEncConfig->vbHostMapBuf.pVirtAddr   = pstMapBuf->tCustomerMap.pVirtualAddress;
        pstHostEncConfig->vbHostMapBuf.size        = pstMapBuf->tCustomerMap.u32Size;
        pstHostEncConfig->hostBufReset             = 1;
    }

    if (pstHostEncConfig->hostBufReset)
    {
        pstCtx->encParam.customMapOpt.roiAvgQp      = 0;
        pstHostEncConfig->preCusQpmapSumQp          = 0;
        pstHostEncConfig->cusMapAddrStayeFraNum     = 0;
        pstCtx->encParam.customMapOpt.addrCustomMap = 0;
    }

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamRingEnable(MhalVencCtx *pstCtx, MHAL_VENC_RecRefRing_t *pstRing)
{
    EncOpenInfo *pstOpenPara = pstCtx->pOpenInfo;

    if (VEN_CHECK_VERSION(pstRing, MHAL_VENC_RecRefRing_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstRing->bEnable)
    {
        if (pstOpenPara->inPlaceBufferMode == INPLACE_MODE_OFF && pstCtx->eRefLayerMode == GOP_NORMAL_LAYER)
            pstOpenPara->inPlaceBufferMode = INPLACE_MODE_SHORTTERM;
    }
    else
    {
        pstOpenPara->inPlaceBufferMode = INPLACE_MODE_OFF;
    }
    pstCtx->recRefRingEnable = pstRing->bEnable;
    _VencWrapperFrameCfgParamsCheck(pstCtx, pstOpenPara, E_MHAL_VENC_REC_REF_RING_ENABLE);

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamFrameCfg(MhalVencCtx *pstCtx, MHAL_VENC_FrameCfg_t *pstFrameCfg)
{
    EncOpenInfo *pstOpenPara = pstCtx->pOpenInfo;

    if (VEN_CHECK_VERSION(pstFrameCfg, MHAL_VENC_FrameCfg_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    pstCtx->s8QpOffset = pstFrameCfg->s8QpOffset;
    if (!_VencWrapperFrameCfgParamsCheck(pstCtx, pstOpenPara, E_MHAL_VENC_FRAME_CFG))
        return 0;

    if (pstOpenPara->u32IFrmSizeThr != pstFrameCfg->u32IFrmSizeThr
        || pstOpenPara->u32PFrmSizeThr != pstFrameCfg->u32PFrmSizeThr)
    {
        pstOpenPara->u32IFrmSizeThr = pstFrameCfg->u32IFrmSizeThr;
        pstOpenPara->u32PFrmSizeThr = pstFrameCfg->u32PFrmSizeThr;
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
    }

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamVui(MhalVencCtx *pstCtx, MHAL_VENC_Param_t *pstParam,
                                                     MHAL_VENC_Idx_e eType)
{
    EncOpenInfo *pstOpenPara = pstCtx->pOpenInfo;
    int32        i;

    pstOpenPara->encodeVuiRbsp = 1;
    pstOpenPara->u32EnableOption |= 0x20;

    if (eType == E_MHAL_VENC_264_VUI)
    {
        MHAL_VENC_ParamH264Vui_t *pstH264Vui = (MHAL_VENC_ParamH264Vui_t *)pstParam;
        h264_vui_t               *pstVui     = &pstCtx->stAvcVuiInfo;

        pstVui->stAspectRatioInfo.bAspectRatioInfoPresentFlag = pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
        pstVui->stAspectRatioInfo.s32AspectRatioIdc           = pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc;
        pstVui->stAspectRatioInfo.s32SarW                     = pstH264Vui->stVuiAspectRatio.u16SarWidth;
        pstVui->stAspectRatioInfo.s32SarH                     = pstH264Vui->stVuiAspectRatio.u16SarHeight;
        pstVui->stOverscanInfo.bOverscanInfoPresentFlag       = pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
        pstVui->stOverscanInfo.bOverscanAppropriateFlag       = pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag;

        pstVui->stTimingInfo.bTimingInfoPres   = pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag;
        pstVui->stTimingInfo.u32NumUnitsInTick = pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick;
        pstVui->stTimingInfo.u32TimeScale      = pstH264Vui->stVuiTimeInfo.u32TimeScale;
        pstVui->stTimingInfo.bFixedFrameRate   = pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag;

        pstVui->stVideoSignal.bVideoSignalPres   = pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
        pstVui->stVideoSignal.s32VideoFormat     = pstH264Vui->stVuiVideoSignal.u8VideoFormat;
        pstVui->stVideoSignal.bVideoFullRange    = pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag;
        pstVui->stVideoSignal.bColourDescPres    = pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
        pstVui->stVideoSignal.s32ColourPrimaries = pstH264Vui->stVuiVideoSignal.u8ColourPrimaries;
        pstVui->stVideoSignal.s32TransfCharacter = pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics;
        pstVui->stVideoSignal.s32MatrixCoeffs    = pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients;

        pstVui->stNalHrd.s32NalHrdParametersPresentFlag = pstH264Vui->stVuiNalHrd.u8HrdParametersPresentFlag;
        pstVui->stNalHrd.s32NalCpbCntMinus1             = pstH264Vui->stVuiNalHrd.u8CpbCntMinus1;
        pstVui->stNalHrd.s32NalBitRateScale             = pstH264Vui->stVuiNalHrd.u32BitRateScale;
        pstVui->stNalHrd.s32NalCpbSizeScale             = pstH264Vui->stVuiNalHrd.u32CpbSizeScale;
        for (i = 0; i < 4; i++)
        {
            pstVui->stNalHrd.s32NalBitRateValueMinus1[i] = pstH264Vui->stVuiNalHrd.u32BitRateValueMinus1[i];
            pstVui->stNalHrd.s32NalCpbSizeValueMinus1[i] = pstH264Vui->stVuiNalHrd.u32CpbSizeValueMinus1[i];
            pstVui->stNalHrd.s32NalVbrCbrFlag[i]         = pstH264Vui->stVuiNalHrd.u8CbrFlag[i];
        }
        pstVui->stNalHrd.s32NalInitialCpbRemovalDelayLengthMinus1 =
            pstH264Vui->stVuiNalHrd.u32InitialCpbRemovalDelayLengthMinus1 & 0x1f;
        pstVui->stNalHrd.s32NalCpbRemovalDelayLengthMinus1 =
            pstH264Vui->stVuiNalHrd.u32CpbRemovalDelayLengthMinus1 & 0x1f;
        pstVui->stNalHrd.s32NalDpbOutputDelayLengthMinus1 =
            pstH264Vui->stVuiNalHrd.u32DpbOutputDelayLengthMinus1 & 0x1f;
        pstVui->s32LowDelayHrdFlag = pstH264Vui->u8LowDelayHrdFlag;

        pstVui->stBitRestric.s32BitstreamRestrictionFlag = pstH264Vui->stBitStreamRestriction.u8BitSreamRstrictionFlag;
        pstVui->stBitRestric.s32MotionVectorsOverPicBoundariesFlag =
            pstH264Vui->stBitStreamRestriction.u8MotionVectorsOverPicBoundariesFlag;
        pstVui->stBitRestric.s32MaxBitsPerMbDenom   = pstH264Vui->stBitStreamRestriction.u32MaxBitsPerMbDenom;
        pstVui->stBitRestric.s32MaxBytesPerPicDenom = pstH264Vui->stBitStreamRestriction.u32MaxBytesPerPicDenom;

        if (pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag
            && (pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick == 0 || pstH264Vui->stVuiTimeInfo.u32TimeScale == 0))
        {
            pstVui->stTimingInfo.u32NumUnitsInTick = 1001;
            pstVui->stTimingInfo.u32TimeScale =
                (uint32)(pstOpenPara->frameRateInfoV2.frameRateInfoNum * 1001)
                / (uint32)(pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 2;
        }
    }
    else
    {
        MHAL_VENC_ParamH265Vui_t *pstH265Vui = (MHAL_VENC_ParamH265Vui_t *)pstParam;
        h265_vui_t               *pstVui     = &pstCtx->stHevcVuiInfo;

        pstVui->stAspectRatioInfo.bAspectRatioInfoPresentFlag = pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
        pstVui->stAspectRatioInfo.s32AspectRatioIdc           = pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc;
        pstVui->stAspectRatioInfo.s32SarW                     = pstH265Vui->stVuiAspectRatio.u16SarWidth;
        pstVui->stAspectRatioInfo.s32SarH                     = pstH265Vui->stVuiAspectRatio.u16SarHeight;
        pstVui->stOverscanInfo.bOverscanInfoPresentFlag       = pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
        pstVui->stOverscanInfo.bOverscanAppropriateFlag       = pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag;

        pstVui->stTimingInfo.bTimingInfoPres               = pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag;
        pstVui->stTimingInfo.u32NumUnitsInTick             = pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick;
        pstVui->stTimingInfo.u32TimeScale                  = pstH265Vui->stVuiTimeInfo.u32TimeScale;
        pstVui->stTimingInfo.u8PocProportionalToTimingFlag = pstH265Vui->stVuiTimeInfo.u8PocProportionalToTimingFlag;
        pstVui->stTimingInfo.s32NumTicksPocDiffOneMinus1   = pstH265Vui->stVuiTimeInfo.u32NumTicksPocDiffOneMinus1;
        pstVui->stTimingInfo.bHrdParametersPres            = pstH265Vui->stVuiTimeInfo.u8HrdParametersPresentFlag;

        pstVui->stVideoSignal.bVideoSignalPres   = pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
        pstVui->stVideoSignal.s32VideoFormat     = pstH265Vui->stVuiVideoSignal.u8VideoFormat;
        pstVui->stVideoSignal.bVideoFullRange    = pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag;
        pstVui->stVideoSignal.bColourDescPres    = pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
        pstVui->stVideoSignal.s32ColourPrimaries = pstH265Vui->stVuiVideoSignal.u8ColourPrimaries;
        pstVui->stVideoSignal.s32TransfCharacter = pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics;
        pstVui->stVideoSignal.s32MatrixCoeffs    = pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients;

        pstVui->stHrd.u8NalHrdParametersPresentFlag = pstH265Vui->stVuiHrd.u8NalHrdParametersPresentFlag;
        pstVui->stHrd.u8VclHrdParametersPresentFlag = pstH265Vui->stVuiHrd.u8VclHrdParametersPresentFlag;
        if (pstH265Vui->stVuiHrd.u8NalHrdParametersPresentFlag || pstH265Vui->stVuiHrd.u8VclHrdParametersPresentFlag)
        {
            pstVui->stHrd.u8SubPicHrdParamsPresentFlag = pstH265Vui->stVuiHrd.u8SubPicHrdParamsPresentFlag;
            pstVui->stHrd.u32TickDivisorMinus2         = pstH265Vui->stVuiHrd.u32TickDivisorMinus2;
            pstVui->stHrd.u32DuCpbRemovalDelayIncrementLengthMinus1 =
                pstH265Vui->stVuiHrd.u32DuCpbRemovalDelayIncrementLengthMinus1 & 0x1f;
            pstVui->stHrd.u8SubPicCpbParamsInPicTimingSeiFlag =
                pstH265Vui->stVuiHrd.u8SubPicCpbParamsInPicTimingSeiFlag;
            pstVui->stHrd.u32DpbOutputDelayDuLengthMinus1 =
                pstH265Vui->stVuiHrd.u32DpbOutputDelayDuLengthMinus1 & 0x1f;
            pstVui->stHrd.u32BitRateScale   = pstH265Vui->stVuiHrd.u32BitRateScale;
            pstVui->stHrd.u32CpbSizeScale   = pstH265Vui->stVuiHrd.u32CpbSizeScale;
            pstVui->stHrd.u32CpbSizeDuScale = pstH265Vui->stVuiHrd.u32cpbSizeDuScale;
            pstVui->stHrd.u32InitialCpbRemovalDelayLengthMinus1 =
                pstH265Vui->stVuiHrd.u32InitialCpbRemovalDelayLengthMinus1 & 0x1f;
            pstVui->stHrd.u32AuCpbRemovalDelayLengthMinus1 =
                pstH265Vui->stVuiHrd.u32AuCpbRemovalDelayLengthMinus1 & 0x1f;
            pstVui->stHrd.u32DpbOutputDelayLengthMinus1 = pstH265Vui->stVuiHrd.u32DpbOutputDelayLengthMinus1 & 0x1f;
            for (i = 0; i < 4; i++)
            {
                h265_sublayer_hrd_t               *pstNal   = &pstVui->stHrd.stSublayerNalHrd;
                h265_sublayer_hrd_t               *pstVcl   = &pstVui->stHrd.stSublayerVclHrd;
                MHAL_VENC_ParamH265SubLayerHrd_t *pstInNal = &pstH265Vui->stVuiHrd.stSubLayerNalHrd;
                MHAL_VENC_ParamH265SubLayerHrd_t *pstInVcl = &pstH265Vui->stVuiHrd.stSubLayerVclHrd;

                pstVui->stHrd.u8FixedPicRateGeneralFlag[i]   = pstH265Vui->stVuiHrd.u8FixedPicRateGeneralFlag[i];
                pstVui->stHrd.u8FixedPicRateWithinCvsFlag[i] = pstH265Vui->stVuiHrd.u8FixedPicRateWithinCvsFlag[i];
                pstVui->stHrd.u32ElementalDurationInTcMinus1[i] =
                    pstH265Vui->stVuiHrd.u32ElementalDurationInTcMinus1[i];
                pstVui->stHrd.u8LowDelayHrdFlag[i] = pstH265Vui->stVuiHrd.u8LowDelayHrdFlag[i];
                pstVui->stHrd.u32CpbCntMinus1[i]   = pstH265Vui->stVuiHrd.u32CpbCntMinus1[i];
                pstNal->u32BitRateValueMinus1[i]   = pstInNal->u32BitRateValueMinus1[i];
                pstNal->u32CpbSizeValueMinus1[i]   = pstInNal->u32CpbSizeValueMinus1[i];
                pstNal->u32CpbSizeDuValueMinus1[i] = pstInNal->u32CpbSizeDuValuMinus1[i];
                pstNal->u32BitRateDuValueMinus1[i] = pstInNal->u32BitRateDuValueMinus1[i];
                pstNal->u8CbrFlag[i]               = pstInNal->u8CbrFlag[i];
                pstVcl->u32BitRateValueMinus1[i]   = pstInVcl->u32BitRateValueMinus1[i];
                pstVcl->u32CpbSizeValueMinus1[i]   = pstInVcl->u32CpbSizeValueMinus1[i];
                pstVcl->u32CpbSizeDuValueMinus1[i] = pstInVcl->u32CpbSizeDuValuMinus1[i];
                pstVcl->u32BitRateDuValueMinus1[i] = pstInVcl->u32BitRateDuValueMinus1[i];
                pstVcl->u8CbrFlag[i]               = pstInVcl->u8CbrFlag[i];
            }
        }

        if (pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag
            && (pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick == 0 || pstH265Vui->stVuiTimeInfo.u32TimeScale == 0))
        {
            pstVui->stTimingInfo.u32NumUnitsInTick = 1001;
            pstVui->stTimingInfo.u32TimeScale = (uint32)(pstOpenPara->frameRateInfoV2.frameRateInfoNum * 1001)
                                                / (uint32)(pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1);
        }

        pstVui->stBitRestric.u8BitstreamRestrictionFlag = pstH265Vui->stBitStreamRestriction.u8BitSreamRstrictionFlag;
        pstVui->stBitRestric.u8TilesFixedStructureFlag  = pstH265Vui->stBitStreamRestriction.u8TilesFixedStructureFlag;
        pstVui->stBitRestric.u8MotionVectorsOverPicBoundariesFlag =
            pstH265Vui->stBitStreamRestriction.u8MotionVectorsOverPicBoundariesFlag;
        pstVui->stBitRestric.u8RestrictedRefPicListsFlag =
            pstH265Vui->stBitStreamRestriction.u8RestrictedRefPicListsFlag;
        pstVui->stBitRestric.u32MinSpatialSegmentationIdc =
            pstH265Vui->stBitStreamRestriction.u32MinSpatialSegmentationIdc;
        pstVui->stBitRestric.s32MaxBytesPerPicDenom = pstH265Vui->stBitStreamRestriction.u32MaxBytesPerPicDenom;
        pstVui->stBitRestric.s32MaxBitsPerMbDenom   = pstH265Vui->stBitStreamRestriction.u32MaxBitsPerCuDenom;
    }

    if (_VencWrapperCopyVuiInfo(pstCtx))
        pstOpenPara->encodeVuiRbsp = 0;

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamBindInst(MhalVencCtx *pstCtx, MHAL_VENC_BindChnInfo_t *pstBind)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    MhalVencCtx   *pstNextCtx;

    if (VEN_CHECK_VERSION(pstBind, MHAL_VENC_BindChnInfo_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    pstNextCtx = pstBind->phNextInst;
    if (pstNextCtx == NULL)
    {
        VEN_ERR("can't bind or unbind NULL channel. bind=%d, id=%d\n", pstBind->bBind, pstCtx->u8CtxId);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    if (pstCtx->pOpenInfo->picWidth < pstNextCtx->pOpenInfo->picWidth
        || pstCtx->pOpenInfo->picHeight < pstNextCtx->pOpenInfo->picHeight)
    {
        VEN_ERR("bind %d and %d resolution invalid. prev res(%d, %d), next res(%d, %d)\n", pstCtx->u8CtxId,
                pstNextCtx->u8CtxId, pstCtx->pOpenInfo->picWidth, pstNextCtx->pOpenInfo->picWidth,
                pstCtx->pOpenInfo->picHeight, pstNextCtx->pOpenInfo->picHeight);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    if (pstBind->bBind)
    {
        pstCtx->pstNextCtx     = pstNextCtx;
        pstNextCtx->pstPrevCtx = pstCtx;
        if (pstHostEncConfig->resolutionW != pstCtx->pOpenInfo->picWidth
            || pstHostEncConfig->resolutionH != pstCtx->pOpenInfo->picHeight)
            _VencWrapperSetCropInfo(pstCtx, pstCtx->pOpenInfo->bitstreamFormat == STD_AVC, 0, 0,
                                    pstHostEncConfig->resolutionW, pstHostEncConfig->resolutionH);
    }
    else
    {
        pstCtx->pstNextCtx     = NULL;
        pstNextCtx->pstPrevCtx = NULL;
    }

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamRoi(MhalVencCtx *pstCtx, MHAL_VENC_RoiCfg_t *pstRoiCfg)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncOpenInfo   *pstOpenPara      = pstCtx->pOpenInfo;
    MHAL_ErrCode_e eRet             = 0;
    int32          s32AlignBits;
    uint32         u32Align;
    int32          i;

    if (pstOpenPara->bitstreamFormat == STD_AVC)
    {
        s32AlignBits = 4;
        u32Align     = 16;
    }
    else
    {
        s32AlignBits = 5;
        u32Align     = 32;
    }

    if (VEN_CHECK_VERSION(pstRoiCfg, MHAL_VENC_RoiCfg_t, 2))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_ROIAREA)
    {
        MHAL_VENC_RoiArea_t *pstArea = &pstRoiCfg->stAttrRoiArea;

        if (pstArea->u32Index >= VENC_MAX_ROI_NUM)
        {
            VEN_ERR("Roi u32Index invalid:%d [0, %d]\n", pstArea->u32Index, VENC_MAX_ROI_NUM - 1);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }

        if (pstArea->bEnable)
        {
            uint32 u32X = pstArea->stRect.u32X;
            uint32 u32Y = pstArea->stRect.u32Y;
            uint32 u32W = pstArea->stRect.u32W;
            uint32 u32H = pstArea->stRect.u32H;
            uint32 u32AlignW, u32AlignH;

            if (pstArea->bAbsQp)
            {
                VEN_ERR("Not Support Abs Roi\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            if (pstArea->s32Qp < -32 || pstArea->s32Qp > 31)
            {
                VEN_ERR("Roi qp invalid qp:%d [%d,%d]\n", pstArea->s32Qp, -32, 31);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            if (u32X % u32Align || u32Y % u32Align || u32W % u32Align || u32H % u32Align)
            {
                VEN_ERR("Roi Must %d Align(%d %d %d %d)\n", u32Align, u32X, u32Y, u32W, u32H);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            u32AlignW = VEN_ALIGN_BITS(pstOpenPara->picWidth, s32AlignBits);
            u32AlignH = VEN_ALIGN_BITS(pstOpenPara->picHeight, s32AlignBits);
            if (u32X > u32AlignW || u32W > u32AlignW || u32Y > u32AlignH || u32H > u32AlignH || u32X + u32W > u32AlignW
                || u32Y + u32H > u32AlignH)
            {
                VEN_ERR("Roi Rec Over Size (%d %d %d %d) W:%d H:%d\n", u32X, u32Y, u32W, u32H, u32AlignW, u32AlignH);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (pstHostEncConfig->qpmapEnable || pstHostEncConfig->u8ForceModeEnable
                || pstHostEncConfig->bSmartVideoCoding)
            {
                pstHostEncConfig->qpmapEnable       = 0;
                pstHostEncConfig->u8ForceModeEnable = 0;
                pstHostEncConfig->bSmartVideoCoding = 0;
            }
        }

        if (pstArea->bEnable)
        {
            pstHostEncConfig->roiEnable |= 1 << pstArea->u32Index;
            pstHostEncConfig->roiIndex[pstArea->u32Index].enable = 1;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16RoiQp     = pstArea->s32Qp + 32;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16PosX    = pstArea->stRect.u32X >> s32AlignBits;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16PosY    = pstArea->stRect.u32Y >> s32AlignBits;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16RecW    = pstArea->stRect.u32W >> s32AlignBits;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16RecH    = pstArea->stRect.u32H >> s32AlignBits;
        }
        else
        {
            pstHostEncConfig->roiEnable &= ~(1 << pstArea->u32Index);
            pstHostEncConfig->roiIndex[pstArea->u32Index].enable = 0;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16RoiQp     = 0;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16PosX    = 0;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16PosY    = 0;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16RecW    = 0;
            pstHostEncConfig->roiIndex[pstArea->u32Index].u16RecH    = 0;
        }
        pstHostEncConfig->hostBufReset = 1;
    }
    else if (pstRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_QPMAP)
    {
        if (pstRoiCfg->stAttrQpMap.bEnable && (pstHostEncConfig->roiEnable || pstHostEncConfig->bSmartVideoCoding))
        {
            VEN_ERR("roi is already on, plz off it before set qpmap\n");
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        pstHostEncConfig->qpmapEnable       = pstRoiCfg->stAttrQpMap.bEnable;
        pstHostEncConfig->u8AbsQpmap        = pstRoiCfg->stAttrQpMap.bAbsQp;
        pstHostEncConfig->u8ForceModeEnable = pstRoiCfg->stAttrQpMap.bEnableMode;
        pstHostEncConfig->hostBufReset      = 1;
    }
    else if (pstRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_BGFPS)
    {
        if (pstRoiCfg->RoiBgCtl.u32SrcFrmRate < pstRoiCfg->RoiBgCtl.u32DstFrmRate)
        {
            VEN_ERR("Frame rate Invalid Src:%d Dest:%d\n", pstRoiCfg->RoiBgCtl.u32SrcFrmRate,
                    pstRoiCfg->RoiBgCtl.u32DstFrmRate);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        if (pstHostEncConfig->qpmapEnable || pstHostEncConfig->bSmartVideoCoding)
        {
            VEN_ERR("qpmap is already on, plz off it before set bgfps\n");
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        pstHostEncConfig->bgFps.s32SrcFrameRate = pstRoiCfg->RoiBgCtl.u32SrcFrmRate;
        pstHostEncConfig->bgFps.s32DstFrameRate = pstRoiCfg->RoiBgCtl.u32DstFrmRate;
        pstHostEncConfig->hostBufReset          = 1;
    }
    else if (pstRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_SMARTVC)
    {
        MHAL_VENC_SmartVideoCoding_t *pstSmart = &pstRoiCfg->stSmartVideoCoding;

        if (pstSmart->bEnable)
        {
            int32 s32CtuBits = (pstOpenPara->bitstreamFormat == STD_AVC) ? 4 : 6;

            if (!pstHostEncConfig->bSmartVideoCoding)
            {
                pstCtx->pOpenInfo->bSmartVideoCodingEnable   = 1;
                pstCtx->pOpenInfo->u32SmartVideoCodingBitRate = (uint32)(pstCtx->pOpenInfo->bitRate * 50) / 100;
                pstCtx->pOpenInfo->u32EnableOption |= 0x100;
            }
            memcpy(pstHostEncConfig->roiIndexBackup[1], pstHostEncConfig->roiIndexBackup[0],
                   sizeof(pstHostEncConfig->roiIndexBackup[1]));
            memcpy(pstHostEncConfig->roiIndexBackup[0], pstHostEncConfig->roiIndex,
                   sizeof(pstHostEncConfig->roiIndexBackup[0]));
            pstHostEncConfig->u8StrengthI = pstSmart->u8StrengthI;
            pstHostEncConfig->u8StrengthP = pstSmart->u8StrengthP;
            for (i = 0; i < pstSmart->u8RectCount; i++)
            {
                pstHostEncConfig->roiIndex[i].enable = 1;
                pstHostEncConfig->roiIndex[i].u16RoiQp     = 0;
                pstHostEncConfig->roiIndex[i].u16PosX    = pstSmart->stRect[i].u32X >> s32CtuBits;
                pstHostEncConfig->roiIndex[i].u16PosY    = pstSmart->stRect[i].u32Y >> s32CtuBits;
                pstHostEncConfig->roiIndex[i].u16RecW    = pstSmart->stRect[i].u32W >> s32CtuBits;
                pstHostEncConfig->roiIndex[i].u16RecH    = pstSmart->stRect[i].u32H >> s32CtuBits;

                pstHostEncConfig->hostBufReset              = 1;
                pstHostEncConfig->bSmartVideoCoding         = 1;
                pstHostEncConfig->qpmapEnable               = 1;
                pstHostEncConfig->u8AbsQpmap                = 0;
                pstHostEncConfig->u8ForceModeEnable         = 1;
                pstHostEncConfig->bChangeRcModelForceIBackup = pstCtx->bChangeRcModelForceI;
                pstCtx->bChangeRcModelForceI                = 0;
            }
        }
        else
        {
            pstHostEncConfig->bSmartVideoCoding              = 0;
            pstHostEncConfig->qpmapEnable                    = 0;
            pstHostEncConfig->u8AbsQpmap                     = 0;
            pstHostEncConfig->u8ForceModeEnable              = 0;
            pstCtx->encParam.customMapOpt.customRoiMapEnable = 0;
            pstCtx->bChangeRcModelForceI                     = pstHostEncConfig->bChangeRcModelForceIBackup;
            pstCtx->pOpenInfo->bSmartVideoCodingEnable       = 0;
            pstCtx->pOpenInfo->u32EnableOption |= 0x100;
            memset(pstHostEncConfig->roiIndexBackup, 0, sizeof(pstHostEncConfig->roiIndexBackup));
        }
    }
    else
    {
        eRet = E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pstHostEncConfig->hostBufReset)
    {
        pstCtx->encParam.customMapOpt.roiAvgQp      = 0;
        pstCtx->encParam.customMapOpt.addrCustomMap = 0;
    }

    return eRet;
}

static inline MHAL_ErrCode_e _VencWrapperSetParameRc(MhalVencCtx *pstCtx, MHAL_VENC_RcInfo_t *pstRcInfo)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncOpenInfo   *pstOpenPara;
    EncWaveParam  *pstParam;
    int32          s32RcMode;
    uint32         u32RcEnable;
    uint32         u32Gop, u32FrmRateNum, u32FrmRateDen, u32BitRate;
    uint32         u32MaxQp, u32MinQp;
    uint32         u32IQp, u32PQp;
    uint32         u32FrameRateInfo;
    int32          s32VbvSize, s32MinVbvSize;

    if (VEN_CHECK_VERSION(pstRcInfo, MHAL_VENC_RcInfo_t, 3))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264CBR)
    {
        s32RcMode     = RC_MODE_CBR;
        u32RcEnable   = 1;
        u32Gop        = pstRcInfo->stAttrH264Cbr.u32Gop;
        u32FrmRateNum = pstRcInfo->stAttrH264Cbr.u32SrcFrmRateNum;
        u32FrmRateDen = pstRcInfo->stAttrH264Cbr.u32SrcFrmRateDen;
        u32BitRate    = pstRcInfo->stAttrH264Cbr.u32BitRate;
        u32MaxQp      = 0;
        u32MinQp      = 0;
        u32IQp        = 0;
        u32PQp        = 0;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265CBR)
    {
        s32RcMode     = RC_MODE_CBR;
        u32RcEnable   = 1;
        u32Gop        = pstRcInfo->stAttrH265Cbr.u32Gop;
        u32FrmRateNum = pstRcInfo->stAttrH265Cbr.u32SrcFrmRateNum;
        u32FrmRateDen = pstRcInfo->stAttrH265Cbr.u32SrcFrmRateDen;
        u32BitRate    = pstRcInfo->stAttrH265Cbr.u32BitRate;
        u32MaxQp      = 0;
        u32MinQp      = 0;
        u32IQp        = 0;
        u32PQp        = 0;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264VBR || pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265VBR)
    {
        s32RcMode     = RC_MODE_VBR;
        u32RcEnable   = 1;
        u32Gop        = pstRcInfo->stAttrH264Vbr.u32Gop;
        u32FrmRateNum = pstRcInfo->stAttrH264Vbr.u32SrcFrmRateNum;
        u32FrmRateDen = pstRcInfo->stAttrH264Vbr.u32SrcFrmRateDen;
        u32BitRate    = pstRcInfo->stAttrH264Vbr.u32MaxBitRate;
        u32MaxQp      = pstRcInfo->stAttrH264Vbr.u32MaxQp;
        u32MinQp      = pstRcInfo->stAttrH264Vbr.u32MinQp;
        u32IQp        = 0;
        u32PQp        = 0;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264AVBR || pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265AVBR)
    {
        s32RcMode     = RC_MODE_AVBR;
        u32RcEnable   = 1;
        u32Gop        = pstRcInfo->stAttrH264Avbr.u32Gop;
        u32FrmRateNum = pstRcInfo->stAttrH264Avbr.u32SrcFrmRateNum;
        u32FrmRateDen = pstRcInfo->stAttrH264Avbr.u32SrcFrmRateDen;
        u32BitRate    = pstRcInfo->stAttrH264Avbr.u32MaxBitRate;
        u32MaxQp      = pstRcInfo->stAttrH264Avbr.u32MaxQp;
        u32MinQp      = pstRcInfo->stAttrH264Avbr.u32MinQp;
        u32IQp        = 0;
        u32PQp        = 0;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264UBR)
    {
        s32RcMode     = RC_MODE_UBR;
        u32RcEnable   = 1;
        u32Gop        = pstRcInfo->stAttrH264Ubr.u32Gop;
        u32FrmRateNum = pstRcInfo->stAttrH264Ubr.u32SrcFrmRateNum;
        u32FrmRateDen = pstRcInfo->stAttrH264Ubr.u32SrcFrmRateDen;
        u32BitRate    = pstRcInfo->stAttrH264Ubr.u32MaxBitRate;
        u32MaxQp      = pstRcInfo->stAttrH264Ubr.u32MaxQp;
        u32MinQp      = pstRcInfo->stAttrH264Ubr.u32MinQp;
        u32IQp        = 0;
        u32PQp        = 0;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265UBR)
    {
        s32RcMode     = RC_MODE_UBR;
        u32RcEnable   = 1;
        u32Gop        = pstRcInfo->stAttrH265Ubr.u32Gop;
        u32FrmRateNum = pstRcInfo->stAttrH265Ubr.u32SrcFrmRateNum;
        u32FrmRateDen = pstRcInfo->stAttrH265Ubr.u32SrcFrmRateDen;
        u32BitRate    = pstRcInfo->stAttrH265Ubr.u32MaxBitRate;
        u32MaxQp      = pstRcInfo->stAttrH265Ubr.u32MaxQp;
        u32MinQp      = pstRcInfo->stAttrH265Ubr.u32MinQp;
        u32IQp        = 0;
        u32PQp        = 0;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H264FIXQP
             || pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_H265FIXQP)
    {
        s32RcMode     = RC_MODE_INVALID;
        u32RcEnable   = 0;
        u32Gop        = pstRcInfo->stAttrH264FixQp.u32Gop;
        u32FrmRateNum = pstRcInfo->stAttrH264FixQp.u32SrcFrmRateNum;
        u32FrmRateDen = pstRcInfo->stAttrH264FixQp.u32SrcFrmRateDen;
        u32BitRate    = 0;
        u32MaxQp      = 0;
        u32MinQp      = 0;
        u32IQp        = pstRcInfo->stAttrH264FixQp.u32IQp;
        u32PQp        = pstRcInfo->stAttrH264FixQp.u32PQp;
    }
    else
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (u32Gop < 1 || u32Gop > 0xffff || u32FrmRateDen == 0 || u32FrmRateNum == 0)
    {
        VEN_ERR("rc mode:%d invalid parameter, gop:%d, u32SrcFrmRateDen=%d u32SrcFrmRateNum=%d\n", pstRcInfo->eRcMode,
                u32Gop, u32FrmRateDen, u32FrmRateNum);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (s32RcMode == RC_MODE_INVALID)
    {
        if (u32IQp < 8 || u32IQp > 48 || u32PQp < 8 || u32PQp > 48)
        {
            VEN_ERR("fix qp: IQp %d PQp %d\n", u32IQp, u32PQp);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }
    else if (s32RcMode != RC_MODE_UBR && u32BitRate == 0)
    {
        VEN_ERR("rc mode:%d invalid parameter, bit rate:%d\n", pstRcInfo->eRcMode, u32BitRate);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstOpenPara = pstCtx->pOpenInfo;
    pstParam    = &pstOpenPara->EncStdParam.waveParam;

    if (s32RcMode == RC_MODE_VBR || s32RcMode == RC_MODE_AVBR || s32RcMode == RC_MODE_UBR)
    {
        if (u32MinQp < VENC_MIN_QP || u32MinQp > VENC_MAX_QP || u32MaxQp < VENC_MIN_QP || u32MaxQp > VENC_MAX_QP
            || u32MaxQp < u32MinQp)
        {
            u32MaxQp = HalVcodecMathUintClip3(VENC_MIN_QP, VENC_MAX_QP, u32MaxQp);
            u32MinQp = HalVcodecMathUintClip3(VENC_MIN_QP, u32MaxQp, u32MinQp);
        }
    }

    if (pstOpenPara->rcEnable != u32RcEnable || pstOpenPara->rcMode != s32RcMode)
    {
        pstOpenPara->rcEnable = u32RcEnable;
        pstOpenPara->rcMode   = s32RcMode;
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x716);
        pstCtx->frameIdx = (pstCtx->bChangeRcModelForceI || s32RcMode == RC_MODE_UBR) ? 0 : pstCtx->frameIdx;
    }

    if (pstParam->intraPeriod != u32Gop)
    {
        VEN_SET_OPTION(pstCtx, pstOpenPara, 2);
        pstParam->intraPeriod = u32Gop;
        if (s32RcMode != RC_MODE_INVALID)
            pstCtx->frameIdx = 0;
        if (pstParam->useLongTerm && !pstHostEncConfig->s32LongtermPredEnable)
            pstHostEncConfig->useAsLongtermPeriod = pstParam->intraPeriod;
    }

    if (s32RcMode == RC_MODE_INVALID)
    {
        if (pstParam->intraQP != u32IQp || pstParam->pframeQP != u32PQp)
        {
            pstParam->intraQP  = u32IQp;
            pstParam->pframeQP = u32PQp;
            VEN_SET_OPTION(pstCtx, pstOpenPara, 2);
        }
    }
    else
    {
        if (pstOpenPara->bitRate != u32BitRate)
        {
            VEN_SET_OPTION(pstCtx, pstOpenPara, 0x100);
            pstOpenPara->bitRate = u32BitRate;
            pstCtx->frameIdx     = (pstCtx->bChangeRcModelForceI || s32RcMode == RC_MODE_UBR) ? 0 : pstCtx->frameIdx;
        }
    }

    while ((u32FrmRateNum & 0xffff0000) || (u32FrmRateDen & 0xffff0000))
    {
        u32FrmRateNum >>= 1;
        u32FrmRateDen >>= 1;
    }
    u32FrameRateInfo = u32FrmRateNum | ((u32FrmRateDen ? u32FrmRateDen - 1 : 0) << 16);
    if (pstOpenPara->frameRateInfo != u32FrameRateInfo)
    {
        pstOpenPara->frameRateInfo = u32FrameRateInfo;
        VEN_SET_OPTION(pstCtx, pstOpenPara, 4);
        pstParam->timeScale = u32FrmRateNum * 1000 / u32FrmRateDen;
        pstCtx->frameIdx    = (pstCtx->bChangeRcModelForceI || s32RcMode == RC_MODE_UBR) ? 0 : pstCtx->frameIdx;
    }

    if (s32RcMode == RC_MODE_VBR || s32RcMode == RC_MODE_AVBR || s32RcMode == RC_MODE_UBR)
    {
        if (pstParam->maxQpP != u32MaxQp)
        {
            pstParam->maxQpI = u32MaxQp;
            pstParam->maxQpP = u32MaxQp;
            pstParam->maxQpB = u32MaxQp;
            VEN_SET_OPTION(pstCtx, pstOpenPara, 0x400);
        }
        if (pstParam->minQpP != u32MinQp)
        {
            pstParam->minQpI = u32MinQp;
            pstParam->minQpP = u32MinQp;
            pstParam->minQpB = u32MinQp;
            VEN_SET_OPTION(pstCtx, pstOpenPara, 0x400);
        }
    }

    if (s32RcMode == RC_MODE_UBR)
    {
        pstParam->cuLevelRCEnable = 0;
        pstParam->mbLevelRcEnable = 0;
    }
    else
    {
        if (s32RcMode == RC_MODE_INVALID)
        {
            if (pstHostEncConfig->bgFps.s32SrcFrameRate)
            {
                VEN_ERR("CQP not support BGFps\n");
                pstHostEncConfig->bgFps.s32SrcFrameRate = 0;
                pstHostEncConfig->bgFps.s32DstFrameRate = 0;
            }
        }
        else
        {
            s32VbvSize = pstParam->intraPeriod * (pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 1000
                         / (int32)pstOpenPara->frameRateInfoV2.frameRateInfoNum;
            s32MinVbvSize = (pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1) * 5000
                            / pstOpenPara->frameRateInfoV2.frameRateInfoNum;
            s32VbvSize = HalVcodecMathIntClip3(s32MinVbvSize, 25000, s32VbvSize);
            if (pstOpenPara->vbvBufferSize != s32VbvSize)
            {
                pstOpenPara->vbvBufferSize = s32VbvSize;
                VEN_SET_OPTION(pstCtx, pstOpenPara, 0x200);
                pstCtx->frameIdx = pstCtx->bChangeRcModelForceI ? 0 : pstCtx->frameIdx;
            }
        }
        pstParam->cuLevelRCEnable = 1;
        pstParam->mbLevelRcEnable = 1;
    }

    pstCtx->eRcMode = pstOpenPara->rcMode;
    if (_VencWrapperCalculateVuiTimingInfo(pstCtx))
    {
        if (pstCtx->state > ENCODER_STATE_INIT_SEQ && (pstOpenPara->u32EnableOption & 4))
            _VencWrapperCopyVuiInfo(pstCtx);
    }

    if (_VencWrapperSpecForceDisable(pstCtx))
        return E_MHAL_ERR_NOT_SUPPORT;

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParameRcAdvance(MhalVencCtx *pstCtx, MHAL_VENC_ParamRcInfo_t *pstRcInfo)
{
    EncOpenInfo  *pstOpenPara;
    EncWaveParam *pstParam;
    int32         s32RcMode;
    uint32        u32MaxQp, u32MinQp, u32MaxIQp, u32MinIQp;
    uint32        u32MaxIPProp, u32MaxISize, u32MaxPSize;
    uint32        u32ChangePos;
    uint32        u32MinStillPercent, u32MotionSensitivity;
    int8          s8IQpDelta;

    if (VEN_CHECK_VERSION(pstRcInfo, MHAL_VENC_ParamRcInfo_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    pstOpenPara = pstCtx->pOpenInfo;
    pstParam    = &pstOpenPara->EncStdParam.waveParam;
    if (pstOpenPara->rcEnable == 0)
    {
        VEN_ERR("bit rate control is closed now when set rc_advance for cbr, please open it first\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264CBR || pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265CBR)
    {
        s32RcMode            = RC_MODE_CBR;
        u32MaxQp             = pstRcInfo->stParamH264Cbr.u32MaxQp;
        u32MinQp             = pstRcInfo->stParamH264Cbr.u32MinQp;
        s8IQpDelta           = pstRcInfo->stParamH264Cbr.s32IPQPDelta;
        u32MaxIQp            = pstRcInfo->stParamH264Cbr.u32MaxIQp;
        u32MinIQp            = pstRcInfo->stParamH264Cbr.u32MinIQp;
        u32MaxIPProp         = pstRcInfo->stParamH264Cbr.u32MaxIPProp;
        u32MaxISize          = pstRcInfo->stParamH264Cbr.u32MaxISize;
        u32MaxPSize          = pstRcInfo->stParamH264Cbr.u32MaxPSize;
        u32ChangePos         = 0;
        u32MinStillPercent   = 0;
        u32MotionSensitivity = 0;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264VBR || pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265VBR)
    {
        s32RcMode            = RC_MODE_VBR;
        u32MaxQp             = 0;
        u32MinQp             = 0;
        s8IQpDelta           = pstRcInfo->stParamH264Vbr.s32IPQPDelta;
        u32ChangePos         = pstRcInfo->stParamH264Vbr.s32ChangePos;
        u32MinIQp            = pstRcInfo->stParamH264Vbr.u32MinIQP;
        u32MaxIPProp         = pstRcInfo->stParamH264Vbr.u32MaxIPProp;
        u32MaxIQp            = pstRcInfo->stParamH264Vbr.u32MaxIQP;
        u32MaxISize          = pstRcInfo->stParamH264Vbr.u32MaxISize;
        u32MaxPSize          = pstRcInfo->stParamH264Vbr.u32MaxPSize;
        u32MinStillPercent   = 0;
        u32MotionSensitivity = 0;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264AVBR || pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265AVBR)
    {
        s32RcMode            = RC_MODE_AVBR;
        u32MaxQp             = 0;
        u32MinQp             = 0;
        s8IQpDelta           = pstRcInfo->stParamH264Avbr.s32IPQPDelta;
        u32ChangePos         = pstRcInfo->stParamH264Avbr.s32ChangePos;
        u32MinIQp            = pstRcInfo->stParamH264Avbr.u32MinIQP;
        u32MaxIPProp         = pstRcInfo->stParamH264Avbr.u32MaxIPProp;
        u32MaxIQp            = pstRcInfo->stParamH264Avbr.u32MaxIQP;
        u32MaxISize          = pstRcInfo->stParamH264Avbr.u32MaxISize;
        u32MaxPSize          = pstRcInfo->stParamH264Avbr.u32MaxPSize;
        u32MinStillPercent   = pstRcInfo->stParamH264Avbr.u32MinStillPercent;
        u32MotionSensitivity = pstRcInfo->stParamH264Avbr.u32MotionSensitivity;
    }
    else
    {
        s32RcMode            = RC_MODE_INVALID;
        u32MaxQp             = 0;
        u32MinQp             = 0;
        s8IQpDelta           = 0;
        u32ChangePos         = 0;
        u32MinIQp            = 0;
        u32MaxIPProp         = 0;
        u32MaxIQp            = 0;
        u32MaxISize          = 0;
        u32MaxPSize          = 0;
        u32MinStillPercent   = 0;
        u32MotionSensitivity = 0;
    }

    if (s32RcMode == RC_MODE_VBR || s32RcMode == RC_MODE_AVBR)
    {
        if (u32ChangePos < 5 || u32ChangePos > 100)
        {
            VEN_ERR("Invalid parameters:s32ChangePos=%d must in range [5,100]\n", u32ChangePos);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    if (u32MinIQp < VENC_MIN_QP || u32MinIQp > VENC_MAX_QP || u32MaxIQp < VENC_MIN_QP || u32MaxIQp > VENC_MAX_QP
        || u32MaxIQp < u32MinIQp)
    {
        u32MaxIQp = HalVcodecMathUintClip3(VENC_MIN_QP, VENC_MAX_QP, u32MaxIQp);
        u32MinIQp = HalVcodecMathUintClip3(VENC_MIN_QP, u32MaxIQp, u32MinIQp);
    }

    if (s32RcMode == RC_MODE_CBR)
    {
        if (u32MinQp < VENC_MIN_QP || u32MinQp > VENC_MAX_QP || u32MaxQp < VENC_MIN_QP || u32MaxQp > VENC_MAX_QP
            || u32MaxQp < u32MinQp)
        {
            u32MaxQp = HalVcodecMathUintClip3(VENC_MIN_QP, VENC_MAX_QP, u32MaxQp);
            u32MinQp = HalVcodecMathUintClip3(VENC_MIN_QP, u32MaxQp, u32MinQp);
        }
    }

    if (u32MaxISize > 0xfffffff || u32MaxPSize > 0xfffffff)
    {
        u32MaxISize = (u32MaxISize > 0xfffffff) ? 0xfffffff : u32MaxISize;
        u32MaxPSize = (u32MaxPSize > 0xfffffff) ? 0xfffffff : u32MaxPSize;
    }
    u32MaxIPProp = (u32MaxIPProp > 256) ? 256 : u32MaxIPProp;

    if (s32RcMode == RC_MODE_AVBR)
    {
        if (u32MinStillPercent < 5 || u32MinStillPercent > 100)
        {
            VEN_ERR("Avbr invalid parameters:u32MinStillPercent=%d\n", u32MinStillPercent);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        if (u32MotionSensitivity > 100)
        {
            VEN_ERR("Avbr invalid parameters:u32MotionSensitivity=%d\n", u32MotionSensitivity);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    if (pstOpenPara->u32MaxIFrmSize != u32MaxISize)
    {
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
        pstOpenPara->u32MaxIFrmSize = u32MaxISize;
    }
    if (pstOpenPara->u32MaxPFrmSize != u32MaxPSize)
    {
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
        pstOpenPara->u32MaxPFrmSize = u32MaxPSize;
    }
    if (pstOpenPara->u32MaxIPProp != u32MaxIPProp)
    {
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
        pstOpenPara->u32MaxIPProp = u32MaxIPProp;
    }
    if ((s32RcMode == RC_MODE_VBR || s32RcMode == RC_MODE_AVBR) && pstOpenPara->bitrateChangePosition != u32ChangePos)
    {
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
        pstOpenPara->bitrateChangePosition = u32ChangePos;
        pstCtx->frameIdx                   = pstCtx->bChangeRcModelForceI ? 0 : pstCtx->frameIdx;
    }

    if (s32RcMode == RC_MODE_AVBR)
    {
        if (pstOpenPara->u32MinStillPercent != u32MinStillPercent || pstOpenPara->u8MaxStillQp != g_u32AvbrMaxStillQp)
        {
            VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
            pstOpenPara->u32MinStillPercent = u32MinStillPercent;
            pstOpenPara->u8MaxStillQp       = HalVcodecMathIntClip3(35, VENC_MAX_QP, g_u32AvbrMaxStillQp);
        }
        if (pstOpenPara->u32MotionSensitivity != u32MotionSensitivity)
        {
            VEN_SET_OPTION(pstCtx, pstOpenPara, 0x400);
            pstOpenPara->u32MotionSensitivity = u32MotionSensitivity;
        }
        if (pstOpenPara->u8MotionResponseLevel != g_u32AvbrMotionResponseLevel
            || pstOpenPara->u8MdDownSpeedRatio != g_u32AvbrMdDownSpeedRatio
            || pstOpenPara->u8StillBitrateCompensate != g_u32AvbrStillBitrateCompensate)
        {
            VEN_SET_OPTION(pstCtx, pstOpenPara, 0x400);
            pstOpenPara->u8MotionResponseLevel    = HalVcodecMathIntClip3(1, 5, g_u32AvbrMotionResponseLevel);
            pstOpenPara->u8MdDownSpeedRatio       = HalVcodecMathIntClip3(0, 7, g_u32AvbrMdDownSpeedRatio);
            pstOpenPara->u8StillBitrateCompensate = HalVcodecMathIntClip3(0, 4, g_u32AvbrStillBitrateCompensate);
        }
    }

    if (pstParam->maxQpI != u32MaxIQp || pstParam->minQpI != u32MinIQp)
    {
        pstParam->maxQpI = u32MaxIQp;
        pstParam->minQpI = u32MinIQp;
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x400);
    }
    if (s32RcMode == RC_MODE_CBR && (pstParam->maxQpP != u32MaxQp || pstParam->minQpP != u32MinQp))
    {
        pstParam->maxQpP = u32MaxQp;
        pstParam->minQpP = u32MinQp;
        pstParam->maxQpB = u32MaxQp;
        pstParam->minQpB = u32MinQp;
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x400);
    }
    if (pstOpenPara->s8IQpDelta != s8IQpDelta)
    {
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
        pstOpenPara->s8IQpDelta = s8IQpDelta;
    }
    if (pstOpenPara->u8GradientLevel != g_u32GradientModelLevel)
    {
        VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10);
        pstOpenPara->u8GradientLevel = HalVcodecMathIntClip3(0, 3, g_u32GradientModelLevel);
    }

    if (s32RcMode != RC_MODE_VBR && s32RcMode != RC_MODE_AVBR)
        pstOpenPara->bitrateChangePosition = 80;

    return 0;
}

static inline int32 _VencWrapperPutUserData(MhalVencCtx *pstCtx, uint8 *pu8UserData, uint32 u32Len,
                                            MHAL_VENC_Idx_e eType)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    codec3_info_t *pstCodec3Device;
    int32          s32NalSize;

    if (pstHostEncConfig->iUsrTotalSize - pstHostEncConfig->iUsrSize < (int32)(u32Len / 2 * 3 + 32))
    {
        if (pstHostEncConfig->iUsrTotalSize)
        {
            VEN_ERR("user data no buffer\n");
            return -1;
        }
        pstHostEncConfig->pUsrData      = pstHostEncConfig->vbUserDataBuf.pVirtAddr;
        pstHostEncConfig->iUsrTotalSize = pstHostEncConfig->vbUserDataBuf.size;
    }

    s32NalSize = _VencWrapperGenSeiNalu(pu8UserData, u32Len, pstHostEncConfig->iUsrCnt,
                                        pstHostEncConfig->pUsrData + pstHostEncConfig->iUsrSize, eType);
    pstHostEncConfig->iUsrSize += s32NalSize;
    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
    pstCodec3Device->stVencMmaCb.Flush(pstHostEncConfig->vbUserDataBuf.pVirtAddr, pstHostEncConfig->iUsrSize);
    pstHostEncConfig->iUsrCnt++;

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperSetParamUserData(MhalVencCtx *pstCtx, MHAL_VENC_UserData_t *pstUserData,
                                                          MHAL_VENC_Idx_e eType)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;

    _VencWrapperAllocInstCommonInfo(pstCtx, pstCtx->pOpenInfo->bitstreamFormat);

    if (VEN_CHECK_VERSION(pstUserData, MHAL_VENC_UserData_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstHostEncConfig->iUsrCnt >= 1)
    {
        VEN_ERR("Cnt:%d  overflow max %d\n", pstHostEncConfig->iUsrCnt, 1);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pstUserData->u32Len == 0 || pstUserData->u32Len > 1024 || pstUserData->pu8Data == NULL)
    {
        VEN_ERR("invalid input buffer:%p len:%d Range[1, 1024]\n", pstUserData->pu8Data, pstUserData->u32Len);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (_VencWrapperPutUserData(pstCtx, pstUserData->pu8Data, pstUserData->u32Len, eType) < 0)
        VEN_ERR("_PutUserData error.\n");

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MhalVencCtx   *pstCtx   = pstInstHandle;
    uint32         u32DevId = pstCtx->pDevHandle->pstVencDev->u32DevId;
    EncOpenInfo   *pstOpenPara;
    EncWaveParam  *pstWaveParam;
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    codec3_info_t *pstCodec3Device;
    unsigned long  u64CoreIdx;
    MHAL_ErrCode_e eRet = 0;

    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 7190, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    if (pstCtx == NULL || pstCtx->pOpenInfo == NULL)
    {
        VEN_ERR("In %s parameter mctx is null! pstCtx=%p, err = %x\n", __FUNCTION__, pstCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCtx->state == ENCODER_STATE_NULL)
        return E_MHAL_ERR_ILLEGAL_PARAM;

    pstOpenPara     = pstCtx->pOpenInfo;
    pstWaveParam    = &pstOpenPara->EncStdParam.waveParam;
    u64CoreIdx      = pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId;
    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u64CoreIdx);

    switch (eType)
    {
        case E_MHAL_VENC_IDX_STREAM_ON:
            return _VencWrapperSetParamStreamOn(pstInstHandle, u64CoreIdx);
        case E_MHAL_VENC_IDX_STREAM_OFF:
            return _VencWrapperSetParamStreamOff(pstInstHandle);
        case E_MHAL_VENC_264_RESOLUTION:
        case E_MHAL_VENC_265_RESOLUTION:
            return _VencWrapperSetParamResolution(pstCtx, pstOpenPara, (MHAL_VENC_Resoluton_t *)pstParam, eType,
                                                  pstCodec3Device);
        case E_MHAL_VENC_264_CROP:
        case E_MHAL_VENC_265_CROP:
            return _VencWrapperSetParamCrop(pstCtx, (MHAL_VENC_CropCfg_t *)pstParam, eType);
        case E_MHAL_VENC_264_REF:
        case E_MHAL_VENC_265_REF:
            return _VencWrapperSetParamRef(pstCtx, (MHAL_VENC_ParamRef_t *)pstParam);
        case E_MHAL_VENC_264_VUI:
        case E_MHAL_VENC_265_VUI:
            return _VencWrapperSetParamVui(pstCtx, pstParam, eType);
        case E_MHAL_VENC_264_DBLK:
        case E_MHAL_VENC_265_DBLK:
        {
            if (eType == E_MHAL_VENC_264_DBLK)
            {
                MHAL_VENC_ParamH264Dblk_t *pstDblk = (MHAL_VENC_ParamH264Dblk_t *)pstParam;

                if (VEN_CHECK_VERSION(pstDblk, MHAL_VENC_ParamH264Dblk_t, 1))
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                if (pstDblk->disable_deblocking_filter_idc > 2)
                    return 0;
                if (pstDblk->slice_alpha_c0_offset_div2 < -6 || pstDblk->slice_alpha_c0_offset_div2 > 6)
                    return 0;
                if (pstDblk->slice_beta_offset_div2 < -6 || pstDblk->slice_beta_offset_div2 > 6)
                    return 0;
                if (pstDblk->disable_deblocking_filter_idc == pstWaveParam->disableDeblk
                    && pstDblk->slice_beta_offset_div2 == pstWaveParam->betaOffsetDiv2
                    && pstDblk->slice_alpha_c0_offset_div2 == pstWaveParam->tcOffsetDiv2)
                    return 0;
                pstWaveParam->disableDeblk              = (pstDblk->disable_deblocking_filter_idc == 1) ? 1 : 0;
                pstWaveParam->betaOffsetDiv2            = pstDblk->slice_beta_offset_div2;
                pstWaveParam->tcOffsetDiv2              = pstDblk->slice_alpha_c0_offset_div2;
                pstWaveParam->lfCrossSliceBoundaryEnable = 1;
            }
            else
            {
                MHAL_VENC_ParamH265Dblk_t *pstDblk = (MHAL_VENC_ParamH265Dblk_t *)pstParam;
                int32                      s32Idc  = -1;

                if (VEN_CHECK_VERSION(pstDblk, MHAL_VENC_ParamH265Dblk_t, 1))
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                if (pstDblk->disable_deblocking_filter_idc > 2)
                    return 0;
                if (pstDblk->slice_tc_offset_div2 < -6 || pstDblk->slice_tc_offset_div2 > 6)
                    return 0;
                if (pstDblk->slice_beta_offset_div2 < -6 || pstDblk->slice_beta_offset_div2 > 6)
                    return 0;

                if (pstWaveParam->disableDeblk == 0 && pstWaveParam->lfCrossSliceBoundaryEnable == 1)
                    s32Idc = 0;
                else if (pstWaveParam->disableDeblk == 0 && pstWaveParam->lfCrossSliceBoundaryEnable == 0)
                    s32Idc = 2;
                else if (pstWaveParam->disableDeblk == 1 && pstWaveParam->lfCrossSliceBoundaryEnable == 0)
                    s32Idc = 1;

                if (pstDblk->disable_deblocking_filter_idc == s32Idc
                    && pstDblk->slice_tc_offset_div2 == pstWaveParam->tcOffsetDiv2
                    && pstDblk->slice_beta_offset_div2 == pstWaveParam->betaOffsetDiv2)
                    return 0;

                if (pstDblk->disable_deblocking_filter_idc == 0)
                {
                    pstWaveParam->disableDeblk              = 0;
                    pstWaveParam->lfCrossSliceBoundaryEnable = 1;
                }
                else if (pstDblk->disable_deblocking_filter_idc == 1)
                {
                    pstWaveParam->disableDeblk              = 1;
                    pstWaveParam->lfCrossSliceBoundaryEnable = 0;
                }
                else
                {
                    pstWaveParam->disableDeblk              = 0;
                    pstWaveParam->lfCrossSliceBoundaryEnable = 0;
                }
                pstWaveParam->betaOffsetDiv2 = pstDblk->slice_beta_offset_div2;
                pstWaveParam->tcOffsetDiv2   = pstDblk->slice_tc_offset_div2;
            }
            VEN_SET_OPTION(pstCtx, pstOpenPara, 1);
            pstCtx->frameIdx = 0;
            break;
        }
        case E_MHAL_VENC_264_ENTROPY:
        {
            MHAL_VENC_ParamH264Entropy_t *pstEntropy = (MHAL_VENC_ParamH264Entropy_t *)pstParam;

            if (VEN_CHECK_VERSION(pstEntropy, MHAL_VENC_ParamH264Entropy_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstEntropy->u32EntropyEncModeI != pstEntropy->u32EntropyEncModeP)
                return 0;
            if (pstWaveParam->profile == 0)
            {
                if (pstEntropy->u32EntropyEncModeI != 0)
                    return 0;
                pstWaveParam->entropyCodingMode = 0;
            }
            else
            {
                if (pstEntropy->u32EntropyEncModeI == pstWaveParam->entropyCodingMode)
                    return 0;
                pstWaveParam->entropyCodingMode = pstEntropy->u32EntropyEncModeI;
                VEN_SET_OPTION(pstCtx, pstOpenPara, 1);
            }
            pstCtx->frameIdx = 0;
            break;
        }
        case E_MHAL_VENC_264_TRANS:
        {
            MHAL_VENC_ParamH264Trans_t *pstTrans = (MHAL_VENC_ParamH264Trans_t *)pstParam;

            if (VEN_CHECK_VERSION(pstTrans, MHAL_VENC_ParamH264Trans_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstTrans->s32ChromaQpIndexOffset < -12 || pstTrans->s32ChromaQpIndexOffset > 12)
            {
                VEN_ERR("s32ChromaQpIndexOffset:%d Range [-12, 12]\n", pstTrans->s32ChromaQpIndexOffset);
                return 0;
            }
            pstWaveParam->chromaCbQpOffset = pstTrans->s32ChromaQpIndexOffset;
            pstWaveParam->chromaCrQpOffset = pstTrans->s32ChromaQpIndexOffset;
            VEN_SET_OPTION(pstCtx, pstOpenPara, 1);
            pstCtx->frameIdx = 0;
            break;
        }
        case E_MHAL_VENC_265_TRANS:
        {
            MHAL_VENC_ParamH265Trans_t *pstTrans = (MHAL_VENC_ParamH265Trans_t *)pstParam;

            if (VEN_CHECK_VERSION(pstTrans, MHAL_VENC_ParamH265Trans_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstTrans->s32CbQpOffset < -12 || pstTrans->s32CbQpOffset > 12 || pstTrans->s32CrQpOffset < -12
                || pstTrans->s32CrQpOffset > 12)
            {
                VEN_ERR("s32CrQpOffset:%d and  s32CrQpOffset:%d Range [-12, 12]\n", pstTrans->s32CbQpOffset,
                        pstTrans->s32CrQpOffset);
                return 0;
            }
            pstWaveParam->chromaCbQpOffset = pstTrans->s32CbQpOffset;
            pstWaveParam->chromaCrQpOffset = pstTrans->s32CrQpOffset;
            VEN_SET_OPTION(pstCtx, pstOpenPara, 1);
            pstCtx->frameIdx = 0;
            break;
        }
        case E_MHAL_VENC_264_INTRA_PRED:
        case E_MHAL_VENC_264_INTER_PRED:
        case E_MHAL_VENC_264_SEI:
        case E_MHAL_VENC_265_INTRA_PRED:
        case E_MHAL_VENC_265_INTER_PRED:
        case E_MHAL_VENC_265_SEI:
            break;
        case E_MHAL_VENC_264_I_SPLIT_CTL:
        case E_MHAL_VENC_265_I_SPLIT_CTL:
        {
            MHAL_VENC_ParamSplit_t *pstSplit         = (MHAL_VENC_ParamSplit_t *)pstParam;
            uint32                  u32SliceRowCount = pstSplit->u32SliceRowCount;
            uint32                  u32SliceEnable   = pstSplit->bSplitEnable;
            uint32                  u32SliceArg;

            if (eType != E_MHAL_VENC_264_I_SPLIT_CTL)
                u32SliceRowCount = (u32SliceRowCount + 1) >> 1;
            if (pstSplit->bSplitEnable && u32SliceRowCount > pstCtx->u32MbsH)
            {
                VEN_ERR("error muti slice param: slice row from user:0x%x, height in mb 0x%x\n", pstSplit->u32SliceRowCount,
                        pstCtx->u32MbsH);
                pstOpenPara->u32SliceRowCount = 0;
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            u32SliceArg                   = u32SliceRowCount * pstCtx->u32MbsW;
            pstOpenPara->u32SliceRowCount = pstSplit->u32SliceRowCount;
            if (u32SliceArg == 0)
                u32SliceEnable = 0;

            if (VEN_CHECK_VERSION(pstSplit, MHAL_VENC_ParamSplit_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (eType == E_MHAL_VENC_264_I_SPLIT_CTL)
            {
                if (pstWaveParam->avcSliceMode != u32SliceEnable || pstWaveParam->avcSliceArg != u32SliceArg)
                {
                    pstWaveParam->avcSliceMode            = u32SliceEnable;
                    pstWaveParam->avcSliceArg             = u32SliceEnable ? u32SliceArg : 0;
                    pstCtx->encParam.vcpuHostLowLatencyEn = u32SliceEnable ? pstSplit->bSliceIrqEnable : 0;
                    VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10000);
                }
            }
            else if (eType == E_MHAL_VENC_265_I_SPLIT_CTL)
            {
                if (pstWaveParam->independSliceMode != u32SliceEnable
                    || pstWaveParam->independSliceModeArg != u32SliceArg)
                {
                    pstWaveParam->independSliceMode       = u32SliceEnable;
                    pstWaveParam->independSliceModeArg    = u32SliceEnable ? u32SliceArg : 0;
                    pstCtx->encParam.vcpuHostLowLatencyEn = u32SliceEnable ? pstSplit->bSliceIrqEnable : 0;
                    VEN_SET_OPTION(pstCtx, pstOpenPara, 0x10000);
                }
            }
            _VencWrapperFrameCfgParamsCheck(pstCtx, pstOpenPara, eType);
            break;
        }
        case E_MHAL_VENC_264_PROFILE:
        {
            MHAL_VENC_ParamH264Profile_t *pstProfile = (MHAL_VENC_ParamH264Profile_t *)pstParam;
            int32                         s32Profile;

            if (VEN_CHECK_VERSION(pstProfile, MHAL_VENC_ParamH264Profile_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstProfile->eProfile == E_MHAL_VENC_264_PROFILE_BP)
                s32Profile = 0;
            else if (pstProfile->eProfile == E_MHAL_VENC_264_PROFILE_MP)
                s32Profile = 1;
            else
                s32Profile = 2;
            if (pstWaveParam->profile == s32Profile)
                return 0;
            pstWaveParam->profile = s32Profile;
            if (s32Profile == 0)
            {
                if (pstWaveParam->entropyCodingMode != 0 || pstWaveParam->transform8x8Enable != 0)
                {
                    pstWaveParam->entropyCodingMode  = 0;
                    pstWaveParam->transform8x8Enable = 0;
                    VEN_SET_OPTION(pstCtx, pstOpenPara, 1);
                }
            }
            else if (s32Profile == 1)
            {
                if (pstWaveParam->entropyCodingMode != 1 || pstWaveParam->transform8x8Enable != 0)
                {
                    pstWaveParam->entropyCodingMode  = 1;
                    pstWaveParam->transform8x8Enable = 0;
                    VEN_SET_OPTION(pstCtx, pstOpenPara, 1);
                }
            }
            else
            {
                if (pstWaveParam->entropyCodingMode != 1 || pstWaveParam->transform8x8Enable != 1)
                {
                    pstWaveParam->entropyCodingMode  = 1;
                    pstWaveParam->transform8x8Enable = 1;
                    VEN_SET_OPTION(pstCtx, pstOpenPara, 1);
                }
            }
            VEN_SET_OPTION(pstCtx, pstOpenPara, 8);
            pstCtx->frameIdx = 0;
            break;
        }
        case E_MHAL_VENC_264_ROI:
        case E_MHAL_VENC_265_ROI:
            return _VencWrapperSetParamRoi(pstCtx, (MHAL_VENC_RoiCfg_t *)pstParam);
        case E_MHAL_VENC_264_RC:
        case E_MHAL_VENC_265_RC:
            return _VencWrapperSetParameRc(pstCtx, (MHAL_VENC_RcInfo_t *)pstParam);
        case E_MHAL_VENC_264_RC_ADVANCE:
        case E_MHAL_VENC_265_RC_ADVANCE:
            return _VencWrapperSetParameRcAdvance(pstCtx, (MHAL_VENC_ParamRcInfo_t *)pstParam);
        case E_MHAL_VENC_264_USER_DATA:
        case E_MHAL_VENC_265_USER_DATA:
            return _VencWrapperSetParamUserData(pstCtx, (MHAL_VENC_UserData_t *)pstParam, eType);
        case E_MHAL_VENC_ENABLE_IDR:
        case E_MHAL_VENC_RESTORE:
        case E_MHAL_VENC_FLUSH_FUNC:
        case E_MHAL_VENC_INFO_DUMP:
            break;
        case E_MHAL_VENC_FRAME_CFG:
            return _VencWrapperSetParamFrameCfg(pstCtx, (MHAL_VENC_FrameCfg_t *)pstParam);
        case E_MHAL_VENC_REC_REF_RING_ENABLE:
            return _VencWrapperSetParamRingEnable(pstCtx, (MHAL_VENC_RecRefRing_t *)pstParam);
        case E_MHAL_VENC_INTRA_REFRESH:
        {
            MHAL_VENC_IntraRefresh_t *pstRefresh = (MHAL_VENC_IntraRefresh_t *)pstParam;
            uint32                    u32LineNum;
            uint32                    u32Mode;

            if (VEN_CHECK_VERSION(pstRefresh, MHAL_VENC_IntraRefresh_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            u32LineNum = pstRefresh->u32RefreshLineNum;
            if (pstOpenPara->bitstreamFormat != STD_AVC)
                u32LineNum = (u32LineNum + 1) >> 1;
            if (pstRefresh->bEnable
                && (u32LineNum * pstWaveParam->intraPeriod < pstCtx->u32MbsH || u32LineNum > pstCtx->u32MbsH))
            {
                VEN_ERR("intraforce line:%d * gop:%d must >= Mb Height:%d\n", u32LineNum, pstWaveParam->intraPeriod,
                        pstCtx->u32MbsH);
                return 0;
            }
            if (pstCtx->eRefLayerMode == GOP_TWO_LAYER || pstCtx->eRefLayerMode == GOP_THREE_LAYER)
                return 0;
            u32Mode = pstRefresh->bEnable ? 1 : 0;
            if (pstWaveParam->intraRefreshMode != u32Mode || pstWaveParam->intraRefreshArg != u32LineNum)
            {
                u32LineNum                       = pstRefresh->bEnable ? u32LineNum : 0;
                pstWaveParam->intraRefreshMode   = u32Mode;
                pstWaveParam->intraRefreshArg    = u32LineNum;
                pstWaveParam->intraMbRefreshMode = u32Mode;
                pstWaveParam->intraMbRefreshArg  = u32LineNum;
                VEN_SET_OPTION(pstCtx, pstOpenPara, 0x40);
            }
            break;
        }
        case E_MHAL_VENC_INPUT_MODE:
        {
            MHAL_VENC_InPutMode_t *pstInputMode = (MHAL_VENC_InPutMode_t *)pstParam;

            if (VEN_CHECK_VERSION(pstInputMode, MHAL_VENC_InPutMode_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstCtx->pOpenInfo->subFrameSyncEnable = 0;
            pstCtx->pOpenInfo->subFrameSyncMode   = 0;
            pstCtx->stEncOpsPara.u8UdmaRingEn     = 0;
            if (pstInputMode->eInputMode == E_MHAL_VENC_INPUT_RING)
            {
                pstCtx->pOpenInfo->subFrameSyncEnable = 1;
                pstCtx->pOpenInfo->subFrameSyncMode   = _VencWrapperRingBufModeApi2Drv(pstInputMode->eBufMode);
                pstCtx->stEncOpsPara.u8UdmaRingEn     = (pstCtx->pOpenInfo->subFrameSyncMode == 4) ? 1 : 0;
            }
            _VencWrapperFrameCfgParamsCheck(pstCtx, pstOpenPara, eType);
            break;
        }
        case E_MHAL_VENC_CUSTOMER_MAP_BUF:
            return _VencWrapperSetParamMapBuf(pstCtx, (MHAL_VENC_CustomerMapBuf_t *)pstParam);
        case E_MHAL_VENC_MD_INFO:
        {
            MHAL_VENC_MD_INFO_t *pstMdInfo = (MHAL_VENC_MD_INFO_t *)pstParam;

            if (VEN_CHECK_VERSION(pstMdInfo, MHAL_VENC_MD_INFO_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (!pstCtx->stEncOpsPara.stSadInfo.u8SADEnable)
                return _VencWrapperCalculateSadInfo(pstHostEncConfig, pstMdInfo->u16SadRangeRatio, 256);
            break;
        }
        case E_MHAL_VENC_SAD_CFG:
        {
            MHAL_VENC_SAD_CFG_t *pstSadCfg  = (MHAL_VENC_SAD_CFG_t *)pstParam;
            EncSADInfo          *pstSadInfo = &pstCtx->stEncOpsPara.stSadInfo;
            E_VENC_SAD_ScaleDown eHScaleDown;
            E_VENC_SAD_ScaleDown eVScaleDown;

            if (VEN_CHECK_VERSION(pstSadCfg, MHAL_VENC_SAD_CFG_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstCtx->eStatus == CODEC_STATE_BUSY)
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstSadCfg->bEnable)
            {
                eHScaleDown = _VencWrapperTransScaleRation(pstSadCfg->eHScaleDownRatio);
                eVScaleDown = _VencWrapperTransScaleRation(pstSadCfg->eVScaleDownRatio);
                if (eHScaleDown == E_VENC_SCALE_DOWN_INVALID || eVScaleDown == E_VENC_SCALE_DOWN_INVALID)
                {
                    VEN_ERR("set sad scale down ratio faied\n");
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                }
                if (eHScaleDown == E_VENC_SCALE_DOWN_1)
                    eHScaleDown = E_VENC_SCALE_DOWN_2;
                if (pstSadInfo->eHScaleDownRatio != eHScaleDown || pstSadInfo->eVScaleDownRatio != eVScaleDown)
                {
                    _VencWrapperSetSADConfig(pstCtx, 0);
                    pstSadInfo->eHScaleDownRatio = eHScaleDown;
                    pstSadInfo->eVScaleDownRatio = eVScaleDown;
                }
                pstSadInfo->u8SADEnable = pstSadCfg->bEnable;
                eRet                    = _VencWrapperSetSADConfig(pstCtx, 1);
                if (eRet)
                    VEN_ERR("%s %d. enable sad fail\n", __FUNCTION__, 7819);
            }
            else
            {
                _VencWrapperSetSADConfig(pstCtx, 0);
                memset(pstSadInfo, 0, sizeof(EncSADInfo));
            }
            break;
        }
        case E_MHAL_VENC_REALTIME_FPS:
        {
            MHAL_VENC_ParamInt_t *pstInt = (MHAL_VENC_ParamInt_t *)pstParam;

            if (VEN_CHECK_VERSION(pstInt, MHAL_VENC_ParamInt_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstOpenPara->u32RealtimeFps != pstInt->u32Val || pstInt->u32Val == 0)
            {
                pstOpenPara->u32RealtimeFps = pstInt->u32Val;
                VEN_SET_OPTION(pstCtx, pstOpenPara, 0x80);
            }
            break;
        }
        case E_MHAL_VENC_INPUT_COMPRESS:
        {
            MHAL_VENC_CompressMode_t *pstCompress = (MHAL_VENC_CompressMode_t *)pstParam;

            if (VEN_CHECK_VERSION(pstCompress, MHAL_VENC_CompressMode_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstCtx->state > ENCODER_STATE_INIT_SEQ)
                return 0;
            if (pstCompress->eCompressMode == E_MHAL_COMPRESS_MODE_NONE)
            {
                pstCtx->eInputCompressMode                  = 0;
                pstCtx->stEncOpsPara.stFbcdInfo.u8FbcdEnable = 0;
            }
            else if (pstCompress->eCompressMode == E_MHAL_COMPRESS_MODE_TO_6BIT)
            {
                pstCtx->eInputCompressMode                  = 1;
                pstCtx->stEncOpsPara.stFbcdInfo.u8FbcdEnable = 0;
                if ((pstHostEncConfig->resolutionW != pstCtx->pOpenInfo->picWidth
                     || pstHostEncConfig->resolutionH != pstCtx->pOpenInfo->picHeight)
                    && ((pstHostEncConfig->cropX & 63) || (pstHostEncConfig->cropY & 63)))
                    _VencWrapperSetCropInfo(pstCtx, pstOpenPara->bitstreamFormat == STD_AVC, 0, 0,
                                            pstHostEncConfig->resolutionW, pstHostEncConfig->resolutionH);
            }
            else if (pstCompress->eCompressMode == E_MHAL_COMPRESS_MODE_IFC)
            {
                pstCtx->eInputCompressMode                  = 2;
                pstCtx->stEncOpsPara.stFbcdInfo.u8FbcdEnable = 1;
                if (pstHostEncConfig->resolutionW != pstCtx->pOpenInfo->picWidth
                    || pstHostEncConfig->resolutionH != pstCtx->pOpenInfo->picHeight)
                    _VencWrapperSetCropInfo(pstCtx, pstOpenPara->bitstreamFormat == STD_AVC, 0, 0,
                                            pstHostEncConfig->resolutionW, pstHostEncConfig->resolutionH);
            }
            else
            {
                eRet = E_MHAL_ERR_NOT_SUPPORT;
            }
            pstWaveParam->eDeCompressMode = pstCtx->eInputCompressMode;
            break;
        }
        case E_MHAL_VENC_BIND_INSTANCE:
            return _VencWrapperSetParamBindInst(pstCtx, (MHAL_VENC_BindChnInfo_t *)pstParam);
        default:
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
                return 0;
            return E_MHAL_ERR_NOT_SUPPORT;
    }

    return eRet;
}

static MHAL_VENC_REF_TYPE_e _VencWrapperCalcRefType(MhalVencCtx *pstCtx, int32 s32PicType, uint8 u8EncDone)
{
    EncWaveParam        *pstWaveParam      = &pstCtx->pOpenInfo->EncStdParam.waveParam;
    int32                s32IntraPeriodIdx = pstCtx->frameIdx % (uint32)pstWaveParam->intraPeriod;
    HostEncConfig       *pstHostEncConfig  = &pstCtx->hostEncConfig;
    MHAL_VENC_REF_TYPE_e eRefType;

    if (u8EncDone)
        s32IntraPeriodIdx = (s32IntraPeriodIdx > 0) ? (s32IntraPeriodIdx - 1) : (pstWaveParam->intraPeriod - 1);

    if ((u8EncDone && s32PicType == 0) || (!u8EncDone && s32IntraPeriodIdx == 0))
    {
        eRefType = E_MHAL_VENC_REF_TYPE_BASE_IDR;
        if (u8EncDone)
            pstCtx->frameIdx = 1;
    }
    else if (pstCtx->eRefLayerMode == GOP_TWO_LAYER || pstCtx->eRefLayerMode == GOP_THREE_LAYER)
    {
        if (s32IntraPeriodIdx % 2 == 1)
            eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
        else if (pstCtx->eRefLayerMode == GOP_TWO_LAYER)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
        else if (s32IntraPeriodIdx % 4 == 0)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
        else
            eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;
    }
    else if (pstHostEncConfig->useAsLongtermPeriod > 0 || pstHostEncConfig->refLongtermPeriod > 0)
    {
        if (s32IntraPeriodIdx % pstHostEncConfig->refLongtermPeriod == 0)
        {
            if (pstHostEncConfig->s32LongtermPredEnable
                && s32IntraPeriodIdx % pstWaveParam->intraPeriod != pstHostEncConfig->refLongtermPeriod)
                eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
            else
                eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFTOIDR;
        }
        else if ((s32IntraPeriodIdx + 1) % pstHostEncConfig->refLongtermPeriod == 0)
            eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
        else
            eRefType = E_MHAL_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;
    }
    else
    {
        if (s32IntraPeriodIdx == 1)
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFTOIDR;
        else
            eRefType = E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE;
    }

    return eRefType;
}

static inline MHAL_ErrCode_e _VencWrapperGetParamVui(MhalVencCtx *pstCtx, MHAL_VENC_Param_t *pstParam,
                                                     MHAL_VENC_Idx_e eType)
{
    int32 i;

    if (eType == E_MHAL_VENC_264_VUI)
    {
        MHAL_VENC_ParamH264Vui_t *pstH264Vui = (MHAL_VENC_ParamH264Vui_t *)pstParam;
        h264_vui_t               *pstVui     = &pstCtx->stAvcVuiInfo;

        if (VEN_CHECK_VERSION(pstH264Vui, MHAL_VENC_ParamH264Vui_t, 2))
            return E_MHAL_ERR_ILLEGAL_PARAM;
        pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = pstVui->stAspectRatioInfo.bAspectRatioInfoPresentFlag;
        pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc = pstVui->stAspectRatioInfo.s32AspectRatioIdc;
        pstH264Vui->stVuiAspectRatio.u16SarWidth = pstVui->stAspectRatioInfo.s32SarW;
        pstH264Vui->stVuiAspectRatio.u16SarHeight = pstVui->stAspectRatioInfo.s32SarH;
        pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = pstVui->stOverscanInfo.bOverscanInfoPresentFlag;
        pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = pstVui->stOverscanInfo.bOverscanAppropriateFlag;
        pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = pstVui->stTimingInfo.bTimingInfoPres;
        pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick = pstVui->stTimingInfo.u32NumUnitsInTick;
        pstH264Vui->stVuiTimeInfo.u32TimeScale = pstVui->stTimingInfo.u32TimeScale;
        pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag = pstVui->stTimingInfo.bFixedFrameRate;
        pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = pstVui->stVideoSignal.bVideoSignalPres;
        pstH264Vui->stVuiVideoSignal.u8VideoFormat = pstVui->stVideoSignal.s32VideoFormat;
        pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag = pstVui->stVideoSignal.bVideoFullRange;
        pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag = pstVui->stVideoSignal.bColourDescPres;
        pstH264Vui->stVuiVideoSignal.u8ColourPrimaries = pstVui->stVideoSignal.s32ColourPrimaries;
        pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics = pstVui->stVideoSignal.s32TransfCharacter;
        pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients = pstVui->stVideoSignal.s32MatrixCoeffs;
        pstH264Vui->stVuiNalHrd.u8HrdParametersPresentFlag = pstVui->stNalHrd.s32NalHrdParametersPresentFlag;
        pstH264Vui->stVuiNalHrd.u8CpbCntMinus1 = pstVui->stNalHrd.s32NalCpbCntMinus1;
        pstH264Vui->stVuiNalHrd.u32BitRateScale = pstVui->stNalHrd.s32NalBitRateScale;
        pstH264Vui->stVuiNalHrd.u32CpbSizeScale = pstVui->stNalHrd.s32NalCpbSizeScale;
        for (i = 0; i < 4; i++)
        {
            pstH264Vui->stVuiNalHrd.u32BitRateValueMinus1[i] = pstVui->stNalHrd.s32NalBitRateValueMinus1[i];
            pstH264Vui->stVuiNalHrd.u32CpbSizeValueMinus1[i] = pstVui->stNalHrd.s32NalCpbSizeValueMinus1[i];
            pstH264Vui->stVuiNalHrd.u8CbrFlag[i] = pstVui->stNalHrd.s32NalVbrCbrFlag[i];
        }
        pstH264Vui->stVuiNalHrd.u32InitialCpbRemovalDelayLengthMinus1 = pstVui->stNalHrd.s32NalInitialCpbRemovalDelayLengthMinus1;
        pstH264Vui->stVuiNalHrd.u32CpbRemovalDelayLengthMinus1 = pstVui->stNalHrd.s32NalCpbRemovalDelayLengthMinus1;
        pstH264Vui->stVuiNalHrd.u32DpbOutputDelayLengthMinus1 = pstVui->stNalHrd.s32NalDpbOutputDelayLengthMinus1;
        pstH264Vui->u8LowDelayHrdFlag = pstVui->s32LowDelayHrdFlag;
        pstH264Vui->stBitStreamRestriction.u8BitSreamRstrictionFlag = pstVui->stBitRestric.s32BitstreamRestrictionFlag;
        pstH264Vui->stBitStreamRestriction.u8MotionVectorsOverPicBoundariesFlag = pstVui->stBitRestric.s32MotionVectorsOverPicBoundariesFlag;
        pstH264Vui->stBitStreamRestriction.u32MaxBitsPerMbDenom = pstVui->stBitRestric.s32MaxBitsPerMbDenom;
        pstH264Vui->stBitStreamRestriction.u32MaxBytesPerPicDenom = pstVui->stBitRestric.s32MaxBytesPerPicDenom;
    }
    else
    {
        MHAL_VENC_ParamH265Vui_t *pstH265Vui = (MHAL_VENC_ParamH265Vui_t *)pstParam;
        h265_vui_t               *pstVui     = &pstCtx->stHevcVuiInfo;

        if (VEN_CHECK_VERSION(pstH265Vui, MHAL_VENC_ParamH265Vui_t, 1))
            return E_MHAL_ERR_ILLEGAL_PARAM;
        pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = pstVui->stAspectRatioInfo.bAspectRatioInfoPresentFlag;
        pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc = pstVui->stAspectRatioInfo.s32AspectRatioIdc;
        pstH265Vui->stVuiAspectRatio.u16SarWidth = pstVui->stAspectRatioInfo.s32SarW;
        pstH265Vui->stVuiAspectRatio.u16SarHeight = pstVui->stAspectRatioInfo.s32SarH;
        pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = pstVui->stOverscanInfo.bOverscanInfoPresentFlag;
        pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = pstVui->stOverscanInfo.bOverscanAppropriateFlag;
        pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = pstVui->stTimingInfo.bTimingInfoPres;
        pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick = pstVui->stTimingInfo.u32NumUnitsInTick;
        pstH265Vui->stVuiTimeInfo.u32TimeScale = pstVui->stTimingInfo.u32TimeScale;
        pstH265Vui->stVuiTimeInfo.u8PocProportionalToTimingFlag = pstVui->stTimingInfo.u8PocProportionalToTimingFlag;
        pstH265Vui->stVuiTimeInfo.u32NumTicksPocDiffOneMinus1 = pstVui->stTimingInfo.s32NumTicksPocDiffOneMinus1;
        pstH265Vui->stVuiTimeInfo.u8HrdParametersPresentFlag = pstVui->stTimingInfo.bHrdParametersPres;
        pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = pstVui->stVideoSignal.bVideoSignalPres;
        pstH265Vui->stVuiVideoSignal.u8VideoFormat = pstVui->stVideoSignal.s32VideoFormat;
        pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag = pstVui->stVideoSignal.bVideoFullRange;
        pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag = pstVui->stVideoSignal.bColourDescPres;
        pstH265Vui->stVuiVideoSignal.u8ColourPrimaries = pstVui->stVideoSignal.s32ColourPrimaries;
        pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics = pstVui->stVideoSignal.s32TransfCharacter;
        pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients = pstVui->stVideoSignal.s32MatrixCoeffs;
        pstH265Vui->stVuiHrd.u8NalHrdParametersPresentFlag = pstVui->stHrd.u8NalHrdParametersPresentFlag;
        pstH265Vui->stVuiHrd.u8VclHrdParametersPresentFlag = pstVui->stHrd.u8VclHrdParametersPresentFlag;
        pstH265Vui->stVuiHrd.u8SubPicHrdParamsPresentFlag = pstVui->stHrd.u8SubPicHrdParamsPresentFlag;
        pstH265Vui->stVuiHrd.u32TickDivisorMinus2 = pstVui->stHrd.u32TickDivisorMinus2;
        pstH265Vui->stVuiHrd.u32DuCpbRemovalDelayIncrementLengthMinus1 = pstVui->stHrd.u32DuCpbRemovalDelayIncrementLengthMinus1;
        pstH265Vui->stVuiHrd.u8SubPicCpbParamsInPicTimingSeiFlag = pstVui->stHrd.u8SubPicCpbParamsInPicTimingSeiFlag;
        pstH265Vui->stVuiHrd.u32DpbOutputDelayDuLengthMinus1 = pstVui->stHrd.u32DpbOutputDelayDuLengthMinus1;
        pstH265Vui->stVuiHrd.u32BitRateScale = pstVui->stHrd.u32BitRateScale;
        pstH265Vui->stVuiHrd.u32CpbSizeScale = pstVui->stHrd.u32CpbSizeScale;
        pstH265Vui->stVuiHrd.u32cpbSizeDuScale = pstVui->stHrd.u32CpbSizeDuScale;
        pstH265Vui->stVuiHrd.u32InitialCpbRemovalDelayLengthMinus1 = pstVui->stHrd.u32InitialCpbRemovalDelayLengthMinus1;
        pstH265Vui->stVuiHrd.u32AuCpbRemovalDelayLengthMinus1 = pstVui->stHrd.u32AuCpbRemovalDelayLengthMinus1;
        pstH265Vui->stVuiHrd.u32DpbOutputDelayLengthMinus1 = pstVui->stHrd.u32DpbOutputDelayLengthMinus1;
        for (i = 0; i < 4; i++)
        {
            h265_sublayer_hrd_t              *pstNal   = &pstVui->stHrd.stSublayerNalHrd;
            h265_sublayer_hrd_t              *pstVcl   = &pstVui->stHrd.stSublayerVclHrd;
            MHAL_VENC_ParamH265SubLayerHrd_t *pstInNal = &pstH265Vui->stVuiHrd.stSubLayerNalHrd;
            MHAL_VENC_ParamH265SubLayerHrd_t *pstInVcl = &pstH265Vui->stVuiHrd.stSubLayerVclHrd;

            pstH265Vui->stVuiHrd.u8FixedPicRateGeneralFlag[i] = pstVui->stHrd.u8FixedPicRateGeneralFlag[i];
            pstH265Vui->stVuiHrd.u8FixedPicRateWithinCvsFlag[i] = pstVui->stHrd.u8FixedPicRateWithinCvsFlag[i];
            pstH265Vui->stVuiHrd.u32ElementalDurationInTcMinus1[i] = pstVui->stHrd.u32ElementalDurationInTcMinus1[i];
            pstH265Vui->stVuiHrd.u8LowDelayHrdFlag[i] = pstVui->stHrd.u8LowDelayHrdFlag[i];
            pstH265Vui->stVuiHrd.u32CpbCntMinus1[i] = pstVui->stHrd.u32CpbCntMinus1[i];
            pstInNal->u32BitRateValueMinus1[i] = pstNal->u32BitRateValueMinus1[i];
            pstInNal->u32CpbSizeValueMinus1[i] = pstNal->u32CpbSizeValueMinus1[i];
            pstInNal->u32CpbSizeDuValuMinus1[i] = pstNal->u32CpbSizeDuValueMinus1[i];
            pstInNal->u32BitRateDuValueMinus1[i] = pstNal->u32BitRateDuValueMinus1[i];
            pstInNal->u8CbrFlag[i] = pstNal->u8CbrFlag[i];
            pstInVcl->u32BitRateValueMinus1[i] = pstVcl->u32BitRateValueMinus1[i];
            pstInVcl->u32CpbSizeValueMinus1[i] = pstVcl->u32CpbSizeValueMinus1[i];
            pstInVcl->u32CpbSizeDuValuMinus1[i] = pstVcl->u32CpbSizeDuValueMinus1[i];
            pstInVcl->u32BitRateDuValueMinus1[i] = pstVcl->u32BitRateDuValueMinus1[i];
            pstInVcl->u8CbrFlag[i] = pstVcl->u8CbrFlag[i];
        }
        pstH265Vui->stBitStreamRestriction.u8BitSreamRstrictionFlag = pstVui->stBitRestric.u8BitstreamRestrictionFlag;
        pstH265Vui->stBitStreamRestriction.u8TilesFixedStructureFlag = pstVui->stBitRestric.u8TilesFixedStructureFlag;
        pstH265Vui->stBitStreamRestriction.u8MotionVectorsOverPicBoundariesFlag = pstVui->stBitRestric.u8MotionVectorsOverPicBoundariesFlag;
        pstH265Vui->stBitStreamRestriction.u8RestrictedRefPicListsFlag = pstVui->stBitRestric.u8RestrictedRefPicListsFlag;
        pstH265Vui->stBitStreamRestriction.u32MinSpatialSegmentationIdc = pstVui->stBitRestric.u32MinSpatialSegmentationIdc;
        pstH265Vui->stBitStreamRestriction.u32MaxBytesPerPicDenom = pstVui->stBitRestric.s32MaxBytesPerPicDenom;
        pstH265Vui->stBitStreamRestriction.u32MaxBitsPerCuDenom = pstVui->stBitRestric.s32MaxBitsPerMbDenom;
    }

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperGetParamRoi(MhalVencCtx *pstCtx, MHAL_VENC_RoiCfg_t *pstRoiCfg)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncOpenInfo   *pstOpenPara      = pstCtx->pOpenInfo;
    int32          s32AlignBits     = (pstOpenPara->bitstreamFormat == STD_AVC) ? 4 : 5;
    int32          i;

    if (VEN_CHECK_VERSION(pstRoiCfg, MHAL_VENC_RoiCfg_t, 2))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_ROIAREA)
    {
        RoiIdx *pstRoiIdx = &pstHostEncConfig->roiIndex[pstRoiCfg->stAttrRoiArea.u32Index];

        pstRoiCfg->stAttrRoiArea.bEnable       = pstRoiIdx->enable;
        pstRoiCfg->stAttrRoiArea.s32Qp         = pstRoiIdx->u16RoiQp - 32;
        pstRoiCfg->stAttrRoiArea.stRect.u32X = pstRoiIdx->u16PosX << s32AlignBits;
        pstRoiCfg->stAttrRoiArea.stRect.u32Y = pstRoiIdx->u16PosY << s32AlignBits;
        pstRoiCfg->stAttrRoiArea.stRect.u32W = pstRoiIdx->u16RecW << s32AlignBits;
        pstRoiCfg->stAttrRoiArea.stRect.u32H = pstRoiIdx->u16RecH << s32AlignBits;
    }
    else if (pstRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_QPMAP)
    {
        pstRoiCfg->stAttrQpMap.bEnable     = pstHostEncConfig->qpmapEnable;
        pstRoiCfg->stAttrQpMap.bAbsQp      = pstHostEncConfig->u8AbsQpmap;
        pstRoiCfg->stAttrQpMap.bEnableMode = pstHostEncConfig->u8ForceModeEnable;
    }
    else if (pstRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_BGFPS)
    {
        pstRoiCfg->RoiBgCtl.u32SrcFrmRate = pstHostEncConfig->bgFps.s32SrcFrameRate;
        pstRoiCfg->RoiBgCtl.u32DstFrmRate = pstHostEncConfig->bgFps.s32DstFrameRate;
    }
    else if (pstRoiCfg->eRoiMode == E_MHAL_VENC_ROI_MODE_SMARTVC)
    {
        MHAL_VENC_SmartVideoCoding_t *pstSmart   = &pstRoiCfg->stSmartVideoCoding;
        int32                         s32CtuBits = (pstOpenPara->bitstreamFormat == STD_AVC) ? 4 : 6;

        pstSmart->bEnable     = pstHostEncConfig->bSmartVideoCoding;
        pstSmart->u8StrengthI = pstHostEncConfig->u8StrengthI;
        pstSmart->u8StrengthP = pstHostEncConfig->u8StrengthP;
        pstSmart->u8RectCount = 0;
        for (i = 0; i < VENC_MAX_ROI_NUM; i++)
        {
            if (pstHostEncConfig->bSmartVideoCoding && pstHostEncConfig->roiIndex[i].enable)
            {
                pstSmart->u8RectCount++;
                pstSmart->stRect[i].u32X = pstHostEncConfig->roiIndex[i].u16PosX << s32CtuBits;
                pstSmart->stRect[i].u32Y = pstHostEncConfig->roiIndex[i].u16PosY << s32CtuBits;
                pstSmart->stRect[i].u32W = pstHostEncConfig->roiIndex[i].u16RecW << s32CtuBits;
                pstSmart->stRect[i].u32H = pstHostEncConfig->roiIndex[i].u16RecH << s32CtuBits;
            }
        }
    }
    else
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperGetParameRc(MhalVencCtx *pstCtx, MHAL_VENC_RcInfo_t *pstRcInfo,
                                                     MHAL_VENC_Idx_e eType)
{
    EncOpenInfo  *pstOpenPara  = pstCtx->pOpenInfo;
    EncWaveParam *pstWaveParam = &pstOpenPara->EncStdParam.waveParam;

    if (VEN_CHECK_VERSION(pstRcInfo, MHAL_VENC_RcInfo_t, 3))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstOpenPara->rcEnable == 1)
    {
        if (pstCtx->eRcMode == RC_MODE_CBR)
        {
            pstRcInfo->eRcMode = (eType == E_MHAL_VENC_264_RC) ? E_MHAL_VENC_RC_MODE_H264CBR : E_MHAL_VENC_RC_MODE_H265CBR;
            pstRcInfo->stAttrH264Cbr.u32Gop            = pstWaveParam->intraPeriod;
            pstRcInfo->stAttrH264Cbr.u32StatTime       = 0;
            pstRcInfo->stAttrH264Cbr.u32SrcFrmRateNum  = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
            pstRcInfo->stAttrH264Cbr.u32SrcFrmRateDen  = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
            pstRcInfo->stAttrH264Cbr.u32BitRate        = pstOpenPara->bitRate;
            pstRcInfo->stAttrH264Cbr.u32FluctuateLevel = 0;
        }
        else if (pstCtx->eRcMode == RC_MODE_VBR || pstCtx->eRcMode == RC_MODE_AVBR || pstCtx->eRcMode == RC_MODE_UBR)
        {
            if (pstCtx->eRcMode == RC_MODE_VBR)
                pstRcInfo->eRcMode =
                    (eType == E_MHAL_VENC_264_RC) ? E_MHAL_VENC_RC_MODE_H264VBR : E_MHAL_VENC_RC_MODE_H265VBR;
            else if (pstCtx->eRcMode == RC_MODE_AVBR)
                pstRcInfo->eRcMode =
                    (eType == E_MHAL_VENC_264_RC) ? E_MHAL_VENC_RC_MODE_H264AVBR : E_MHAL_VENC_RC_MODE_H265AVBR;
            else
                pstRcInfo->eRcMode =
                    (eType == E_MHAL_VENC_264_RC) ? E_MHAL_VENC_RC_MODE_H264UBR : E_MHAL_VENC_RC_MODE_H265UBR;
            pstRcInfo->stAttrH264Vbr.u32Gop           = pstWaveParam->intraPeriod;
            pstRcInfo->stAttrH264Vbr.u32StatTime      = 0;
            pstRcInfo->stAttrH264Vbr.u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
            pstRcInfo->stAttrH264Vbr.u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
            pstRcInfo->stAttrH264Vbr.u32MaxBitRate    = pstOpenPara->bitRate;
            pstRcInfo->stAttrH264Vbr.u32MaxQp         = pstWaveParam->maxQpP;
            pstRcInfo->stAttrH264Vbr.u32MinQp         = pstWaveParam->minQpP;
        }
    }
    else if (pstOpenPara->rcEnable == 0)
    {
        pstRcInfo->eRcMode = (eType == E_MHAL_VENC_264_RC) ? E_MHAL_VENC_RC_MODE_H264FIXQP : E_MHAL_VENC_RC_MODE_H265FIXQP;
        pstRcInfo->stAttrH264FixQp.u32Gop           = pstWaveParam->intraPeriod;
        pstRcInfo->stAttrH264FixQp.u32IQp           = pstWaveParam->intraQP;
        pstRcInfo->stAttrH264FixQp.u32PQp           = pstWaveParam->pframeQP;
        pstRcInfo->stAttrH264FixQp.u32SrcFrmRateDen = pstOpenPara->frameRateInfoV2.frameRateInfoDen + 1;
        pstRcInfo->stAttrH264FixQp.u32SrcFrmRateNum = pstOpenPara->frameRateInfoV2.frameRateInfoNum;
    }

    return 0;
}

static inline MHAL_ErrCode_e _VencWrapperGetParameRcAdvance(MhalVencCtx *pstCtx, MHAL_VENC_ParamRcInfo_t *pstRcInfo)
{
    EncOpenInfo  *pstOpenPara  = pstCtx->pOpenInfo;
    EncWaveParam *pstWaveParam = &pstOpenPara->EncStdParam.waveParam;

    if (VEN_CHECK_VERSION(pstRcInfo, MHAL_VENC_ParamRcInfo_t, 1))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264CBR || pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265CBR)
    {
        pstRcInfo->stParamH264Cbr.u32MaxQp     = pstWaveParam->maxQpP;
        pstRcInfo->stParamH264Cbr.u32MinQp     = pstWaveParam->minQpP;
        pstRcInfo->stParamH264Cbr.s32IPQPDelta = pstOpenPara->s8IQpDelta;
        pstRcInfo->stParamH264Cbr.u32MaxIQp    = pstWaveParam->maxQpI;
        pstRcInfo->stParamH264Cbr.u32MinIQp    = pstWaveParam->minQpI;
        pstRcInfo->stParamH264Cbr.u32MaxIPProp = pstOpenPara->u32MaxIPProp;
        pstRcInfo->stParamH264Cbr.u32MaxISize  = pstOpenPara->u32MaxIFrmSize;
        pstRcInfo->stParamH264Cbr.u32MaxPSize  = pstOpenPara->u32MaxPFrmSize;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264VBR || pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265VBR)
    {
        pstRcInfo->stParamH264Vbr.s32IPQPDelta = pstOpenPara->s8IQpDelta;
        pstRcInfo->stParamH264Vbr.s32ChangePos = pstOpenPara->bitrateChangePosition;
        pstRcInfo->stParamH264Vbr.u32MinIQP    = pstWaveParam->minQpI;
        pstRcInfo->stParamH264Vbr.u32MaxIPProp = pstOpenPara->u32MaxIPProp;
        pstRcInfo->stParamH264Vbr.u32MaxIQP    = pstWaveParam->maxQpI;
        pstRcInfo->stParamH264Vbr.u32MaxISize  = pstOpenPara->u32MaxIFrmSize;
        pstRcInfo->stParamH264Vbr.u32MaxPSize  = pstOpenPara->u32MaxPFrmSize;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H264AVBR || pstRcInfo->eRcMode == E_MHAL_VENC_RC_PARAM_H265AVBR)
    {
        pstRcInfo->stParamH264Avbr.s32IPQPDelta         = pstOpenPara->s8IQpDelta;
        pstRcInfo->stParamH264Avbr.s32ChangePos         = pstOpenPara->bitrateChangePosition;
        pstRcInfo->stParamH264Avbr.u32MinIQP            = pstWaveParam->minQpI;
        pstRcInfo->stParamH264Avbr.u32MaxIPProp         = pstOpenPara->u32MaxIPProp;
        pstRcInfo->stParamH264Avbr.u32MaxIQP            = pstWaveParam->maxQpI;
        pstRcInfo->stParamH264Avbr.u32MaxISize          = pstOpenPara->u32MaxIFrmSize;
        pstRcInfo->stParamH264Avbr.u32MaxPSize          = pstOpenPara->u32MaxPFrmSize;
        pstRcInfo->stParamH264Avbr.u32MinStillPercent   = pstOpenPara->u32MinStillPercent;
        pstRcInfo->stParamH264Avbr.u32MaxStillQp        = 0;
        pstRcInfo->stParamH264Avbr.u32MotionSensitivity = pstOpenPara->u32MotionSensitivity;
    }
    else
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MhalVencCtx  *pstCtx = pstInstHandle;
    EncOpenInfo  *pstOpenPara;
    EncWaveParam *pstWaveParam;

    if (pstCtx == NULL || pstCtx->pOpenInfo == NULL)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 7972);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCtx->state == ENCODER_STATE_NULL)
        return E_MHAL_ERR_ILLEGAL_PARAM;

    pstOpenPara  = pstCtx->pOpenInfo;
    pstWaveParam = &pstOpenPara->EncStdParam.waveParam;

    switch (eType)
    {
        case E_MHAL_VENC_264_RESOLUTION:
        case E_MHAL_VENC_265_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pstVencRes = (MHAL_VENC_Resoluton_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencRes, MHAL_VENC_Resoluton_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstVencRes->u32Width  = pstOpenPara->picWidth;
            pstVencRes->u32Height = pstCtx->pOpenInfo->picHeight;
            if (pstCtx->pOpenInfo->srcFormat == FORMAT_420 && pstCtx->pOpenInfo->nv21 == 0)
            {
                pstVencRes->eFmt = E_MHAL_VENC_FMT_NV12;
            }
            else if (pstCtx->pOpenInfo->srcFormat == FORMAT_420 && pstCtx->pOpenInfo->nv21 == 1)
            {
                pstVencRes->eFmt = E_MHAL_VENC_FMT_NV21;
            }
            else
            {
                VEN_ERR("[%s %d] unknow format type\n", __FUNCTION__, 8016);
                pstVencRes->eFmt = E_MHAL_VENC_FMT_NV12;
            }
            break;
        }
        case E_MHAL_VENC_264_CROP:
        case E_MHAL_VENC_265_CROP:
        {
            MHAL_VENC_CropCfg_t *pstCrop = (MHAL_VENC_CropCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pstCrop, MHAL_VENC_CropCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstCrop->stRect.u32X = pstWaveParam->confWinLeft;
            pstCrop->stRect.u32Y = pstWaveParam->confWinTop;
            pstCrop->stRect.u32W = pstCtx->pOpenInfo->picWidth - (pstWaveParam->confWinRight + pstWaveParam->confWinLeft);
            pstCrop->stRect.u32H = pstCtx->pOpenInfo->picHeight - (pstWaveParam->confWinBot + pstWaveParam->confWinTop);
            break;
        }
        case E_MHAL_VENC_264_VUI:
        case E_MHAL_VENC_265_VUI:
            return _VencWrapperGetParamVui(pstCtx, pstParam, eType);
        case E_MHAL_VENC_264_DBLK:
        case E_MHAL_VENC_265_DBLK:
        {
            if (eType == E_MHAL_VENC_264_DBLK)
            {
                MHAL_VENC_ParamH264Dblk_t *pstDblk = (MHAL_VENC_ParamH264Dblk_t *)pstParam;

                if (VEN_CHECK_VERSION(pstDblk, MHAL_VENC_ParamH264Dblk_t, 1))
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                pstDblk->disable_deblocking_filter_idc = pstWaveParam->disableDeblk;
                pstDblk->slice_alpha_c0_offset_div2    = pstWaveParam->tcOffsetDiv2;
                pstDblk->slice_beta_offset_div2        = pstWaveParam->betaOffsetDiv2;
            }
            else
            {
                MHAL_VENC_ParamH265Dblk_t *pstDblk = (MHAL_VENC_ParamH265Dblk_t *)pstParam;

                if (VEN_CHECK_VERSION(pstDblk, MHAL_VENC_ParamH265Dblk_t, 1))
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                if (pstWaveParam->disableDeblk == 0 && pstWaveParam->lfCrossSliceBoundaryEnable == 1)
                    pstDblk->disable_deblocking_filter_idc = 0;
                else if (pstWaveParam->disableDeblk == 0 && pstWaveParam->lfCrossSliceBoundaryEnable == 0)
                    pstDblk->disable_deblocking_filter_idc = 2;
                else if (pstWaveParam->disableDeblk == 1 && pstWaveParam->lfCrossSliceBoundaryEnable == 0)
                    pstDblk->disable_deblocking_filter_idc = 1;
                else
                    return -1;
                pstDblk->slice_tc_offset_div2   = pstWaveParam->tcOffsetDiv2;
                pstDblk->slice_beta_offset_div2 = pstWaveParam->betaOffsetDiv2;
            }
            break;
        }
        case E_MHAL_VENC_264_ENTROPY:
        {
            MHAL_VENC_ParamH264Entropy_t *pstEntropy = (MHAL_VENC_ParamH264Entropy_t *)pstParam;

            if (VEN_CHECK_VERSION(pstEntropy, MHAL_VENC_ParamH264Entropy_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstEntropy->u32EntropyEncModeP = pstWaveParam->entropyCodingMode;
            pstEntropy->u32EntropyEncModeI = pstEntropy->u32EntropyEncModeP;
            break;
        }
        case E_MHAL_VENC_264_TRANS:
        {
            MHAL_VENC_ParamH264Trans_t *pstTrans = (MHAL_VENC_ParamH264Trans_t *)pstParam;

            if (VEN_CHECK_VERSION(pstTrans, MHAL_VENC_ParamH264Trans_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstTrans->s32ChromaQpIndexOffset = pstWaveParam->chromaCbQpOffset;
            pstTrans->u32IntraTransMode      = 0;
            pstTrans->u32InterTransMode      = 0;
            break;
        }
        case E_MHAL_VENC_265_TRANS:
        {
            MHAL_VENC_ParamH265Trans_t *pstTrans = (MHAL_VENC_ParamH265Trans_t *)pstParam;

            if (VEN_CHECK_VERSION(pstTrans, MHAL_VENC_ParamH265Trans_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstTrans->s32CbQpOffset     = pstWaveParam->chromaCbQpOffset;
            pstTrans->s32CrQpOffset     = pstWaveParam->chromaCrQpOffset;
            pstTrans->u32IntraTransMode = 0;
            pstTrans->u32InterTransMode = 0;
            pstTrans->s32ChromaQpIndexOffset = 0;
            break;
        }
        case E_MHAL_VENC_264_INTRA_PRED:
        case E_MHAL_VENC_264_INTER_PRED:
        case E_MHAL_VENC_264_SEI:
        case E_MHAL_VENC_265_INTRA_PRED:
        case E_MHAL_VENC_265_INTER_PRED:
        case E_MHAL_VENC_265_SEI:
            break;
        case E_MHAL_VENC_264_I_SPLIT_CTL:
        case E_MHAL_VENC_265_I_SPLIT_CTL:
        {
            MHAL_VENC_ParamSplit_t *pstSplit = (MHAL_VENC_ParamSplit_t *)pstParam;

            if (VEN_CHECK_VERSION(pstSplit, MHAL_VENC_ParamSplit_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (eType == E_MHAL_VENC_264_I_SPLIT_CTL)
            {
                pstSplit->bSplitEnable     = pstWaveParam->avcSliceMode;
                pstSplit->u32SliceRowCount = pstWaveParam->avcSliceArg / pstCtx->u32MbsW;
                pstSplit->bSliceIrqEnable  = pstCtx->encParam.vcpuHostLowLatencyEn;
            }
            else if (eType == E_MHAL_VENC_265_I_SPLIT_CTL)
            {
                pstSplit->bSplitEnable     = pstWaveParam->independSliceMode;
                pstSplit->u32SliceRowCount = (pstWaveParam->independSliceModeArg << 1) / pstCtx->u32MbsW;
                pstSplit->bSliceIrqEnable  = pstCtx->encParam.vcpuHostLowLatencyEn;
            }
            break;
        }
        case E_MHAL_VENC_264_PROFILE:
        {
            MHAL_VENC_ParamH264Profile_t *pstProfile = (MHAL_VENC_ParamH264Profile_t *)pstParam;

            if (VEN_CHECK_VERSION(pstProfile, MHAL_VENC_ParamH264Profile_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstProfile->eProfile = pstWaveParam->profile;
            break;
        }
        case E_MHAL_VENC_264_ROI:
        case E_MHAL_VENC_265_ROI:
            return _VencWrapperGetParamRoi(pstCtx, (MHAL_VENC_RoiCfg_t *)pstParam);
        case E_MHAL_VENC_264_RC:
        case E_MHAL_VENC_265_RC:
            return _VencWrapperGetParameRc(pstCtx, (MHAL_VENC_RcInfo_t *)pstParam, eType);
        case E_MHAL_VENC_264_RC_ADVANCE:
        case E_MHAL_VENC_265_RC_ADVANCE:
            return _VencWrapperGetParameRcAdvance(pstCtx, (MHAL_VENC_ParamRcInfo_t *)pstParam);
        case E_MHAL_VENC_ENABLE_IDR:
        case E_MHAL_VENC_RESTORE:
        case E_MHAL_VENC_INFO_DUMP:
            break;
        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pstFrameCfg = (MHAL_VENC_FrameCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pstFrameCfg, MHAL_VENC_FrameCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstFrameCfg->s8QpOffset    = pstCtx->s8QpOffset;
            pstFrameCfg->u32IFrmSizeThr = pstOpenPara->u32IFrmSizeThr;
            pstFrameCfg->u32PFrmSizeThr = pstOpenPara->u32PFrmSizeThr;
            break;
        }
        case E_MHAL_VENC_REC_REF_RING_ENABLE:
        {
            MHAL_VENC_RecRefRing_t *pstRing = (MHAL_VENC_RecRefRing_t *)pstParam;

            if (VEN_CHECK_VERSION(pstRing, MHAL_VENC_RecRefRing_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstRing->bEnable = pstCtx->recRefRingEnable;
            break;
        }
        case E_MHAL_VENC_INTRA_REFRESH:
        {
            MHAL_VENC_IntraRefresh_t *pstRefresh = (MHAL_VENC_IntraRefresh_t *)pstParam;
            uint32                    u32LineNum = pstWaveParam->intraRefreshArg;

            if (pstOpenPara->bitstreamFormat != STD_AVC)
                u32LineNum <<= 1;
            if (VEN_CHECK_VERSION(pstRefresh, MHAL_VENC_IntraRefresh_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstRefresh->bEnable           = pstWaveParam->intraRefreshMode ? 1 : 0;
            pstRefresh->u32RefreshLineNum = u32LineNum;
            pstRefresh->u32ReqIQp         = 0;
            break;
        }
        case E_MHAL_VENC_CUSTOMER_MAP_BUF:
        {
            MHAL_VENC_CustomerMapBuf_t *pstMapBuf = (MHAL_VENC_CustomerMapBuf_t *)pstParam;

            if (VEN_CHECK_VERSION(pstMapBuf, MHAL_VENC_CustomerMapBuf_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstMapBuf->tCustomerMap.u64phyAddress   = pstCtx->hostEncConfig.vbHostMapBuf.u64PhysAddr;
            pstMapBuf->tCustomerMap.pVirtualAddress = pstCtx->hostEncConfig.vbHostMapBuf.pVirtAddr;
            pstMapBuf->tCustomerMap.u32Size         = pstCtx->hostEncConfig.vbHostMapBuf.size;
            break;
        }
        case E_MHAL_VENC_NEXT_FRAME_ATTR:
        {
            MHAL_VENC_NextFrameAttr_t *pstAttr = (MHAL_VENC_NextFrameAttr_t *)pstParam;

            if (VEN_CHECK_VERSION(pstAttr, MHAL_VENC_NextFrameAttr_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstAttr->eFrameType  = _VencWrapperCalcRefType(pstCtx, -1, 0);
            pstAttr->u32FrameIdx = pstCtx->frameIdx % (uint32)pstWaveParam->intraPeriod;
            if ((pstCtx->hostEncConfig.useAsLongtermPeriod > 0 || pstCtx->hostEncConfig.refLongtermPeriod > 0)
                && pstAttr->eFrameType <= E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE)
                pstAttr->bLTRFrame = 1;
            else
                pstAttr->bLTRFrame = 0;
            break;
        }
        case E_MHAL_VENC_INPUT_COMPRESS:
        {
            MHAL_VENC_CompressMode_t *pstCompress = (MHAL_VENC_CompressMode_t *)pstParam;

            if (VEN_CHECK_VERSION(pstCompress, MHAL_VENC_CompressMode_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstCtx->eInputCompressMode == 1)
                pstCompress->eCompressMode = E_MHAL_COMPRESS_MODE_TO_6BIT;
            else if (pstCtx->eInputCompressMode == 2)
                pstCompress->eCompressMode = E_MHAL_COMPRESS_MODE_IFC;
            else
                pstCompress->eCompressMode = E_MHAL_COMPRESS_MODE_NONE;
            break;
        }
        default:
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
                return 0;
            VEN_ERR("In %s command 0x%x is not support!\n", __FUNCTION__, eType);
            return E_MHAL_ERR_NOT_SUPPORT;
    }

    return 0;
}

static inline void _VencWrapperCheckBackGroundSkip(MhalVencCtx *pstCtx, EncParam *pstEncParam, int32 s32FrameIdx)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    uint8          u8BgSkip;

    if (pstHostEncConfig->bgFps.s32SrcFrameRate > 0 && pstHostEncConfig->bgFps.s32DstFrameRate >= 0
        && pstHostEncConfig->bgFps.s32SrcFrameRate > pstHostEncConfig->bgFps.s32DstFrameRate
        && pstEncParam->customMapOpt.customRoiMapEnable)
    {
        int32 s32SrcFrameRate = pstHostEncConfig->bgFps.s32SrcFrameRate * 2;
        int32 s32DstFrameRate = pstHostEncConfig->bgFps.s32DstFrameRate * 2;

        if (s32FrameIdx <= 0 || s32SrcFrameRate == s32DstFrameRate)
            return;

        if (s32DstFrameRate == 0)
        {
            u8BgSkip = 1;
        }
        else
        {
            int32 s32Data0 = (s32FrameIdx - 1) % s32SrcFrameRate * s32DstFrameRate / s32SrcFrameRate;
            int32 s32Data1 = s32FrameIdx % s32SrcFrameRate * s32DstFrameRate / s32SrcFrameRate;

            u8BgSkip = (s32Data0 == s32Data1);
        }

        if (pstHostEncConfig->bgSkip != u8BgSkip)
        {
            pstHostEncConfig->bgSkip       = u8BgSkip;
            pstHostEncConfig->hostBufReset = 1;
        }
    }
    else
    {
        pstHostEncConfig->bgSkip = 0;
    }
}

static void _VencWrapperHevcFillMap(int32 s32SubCtuStartX, int32 s32SubCtuEndX, int32 s32SubCtuStartY,
                                    int32 s32SubCtuEndY, int32 s32MbWidth, int32 s32Roiqp, int32 *pstCtuAddr,
                                    int32 *pstCtuAddrHor, EncCustomMap *pstCustomMapBuf)
{
    int32 x, y, s32SubIdx;

    for (y = s32SubCtuStartY; y < s32SubCtuEndY; y++)
    {
        for (x = s32SubCtuStartX; x < s32SubCtuEndX; x++)
        {
            s32SubIdx = (x & 1) | ((y & 1) << 1);

            switch (s32SubIdx)
            {
                case 0:
                    pstCustomMapBuf[*pstCtuAddr].field.subCtuQp0    = s32Roiqp;
                    pstCustomMapBuf[*pstCtuAddr].field.ctuForceMode = 0;
                    break;
                case 1:
                    pstCustomMapBuf[*pstCtuAddr].field.subCtuQp1    = s32Roiqp;
                    pstCustomMapBuf[*pstCtuAddr].field.ctuForceMode = 0;
                    (*pstCtuAddr)++;
                    break;
                case 2:
                    pstCustomMapBuf[*pstCtuAddr].field.subCtuQp2    = s32Roiqp;
                    pstCustomMapBuf[*pstCtuAddr].field.ctuForceMode = 0;
                    break;
                case 3:
                    pstCustomMapBuf[*pstCtuAddr].field.subCtuQp3    = s32Roiqp;
                    pstCustomMapBuf[*pstCtuAddr].field.ctuForceMode = 0;
                    (*pstCtuAddr)++;
                    break;
            }
        }

        if (y & 1)
            *pstCtuAddrHor += s32MbWidth;
        *pstCtuAddr = *pstCtuAddrHor;
    }
}

static inline int32 _VencWrapperCheckAddrReasonable(int32 s32Addr, int32 s32Size)
{
    return (s32Addr >= s32Size) ? 0 : 1;
}

static inline void _VencWrapperSetMapData(MhalVencCtx *pstCtx, EncParam *pstEncParam, uint32 u32FrameIdx)
{
    EncOpenInfo   *pstOpenPara      = pstCtx->pOpenInfo;
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    int32          s32SumQp         = 0;
    int32          s32MbWidth       = pstCtx->u32MbsW;
    int32          s32MbHeight      = pstCtx->u32MbsH;
    int32          s32MbCnt         = s32MbWidth * s32MbHeight;
    int32          s32CurBufSize;
    int32          s32Idx, x, y, i;

    if (pstOpenPara->bitstreamFormat == STD_AVC)
        s32CurBufSize = s32MbCnt * sizeof(AvcEncCustomMap);
    else
        s32CurBufSize = s32MbCnt * sizeof(EncCustomMap);

    if (pstHostEncConfig->vbHostMapBuf.size < s32CurBufSize)
    {
        VEN_ERR("customer map buf not enough, need(%d) given(%d)\n", s32CurBufSize, pstHostEncConfig->vbHostMapBuf.size);
        pstEncParam->customMapOpt.customRoiMapEnable    = 0;
        pstEncParam->customMapOpt.customLambdaMapEnable = 0;
        pstEncParam->customMapOpt.customModeMapEnable   = 0;
        pstEncParam->customMapOpt.customCoefDropEnable  = 0;
        return;
    }

    if (pstHostEncConfig->bSmartVideoCoding)
    {
        uint8 u8Strength;

        if (u32FrameIdx == 0)
            u8Strength = (pstHostEncConfig->u8StrengthI >= 0x10) ? 0x3f : pstHostEncConfig->u8StrengthI;
        else
            u8Strength = (pstHostEncConfig->u8StrengthP >= 0x10) ? 0x40 : pstHostEncConfig->u8StrengthP;
        if (u8Strength == 0)
            u8Strength = 5;
        memset(pstHostEncConfig->vbHostMapBuf.pVirtAddr, u8Strength, s32CurBufSize);
    }
    else if (!pstHostEncConfig->qpmapEnable && !pstHostEncConfig->u8ForceModeEnable)
    {
        if (pstHostEncConfig->bgSkip)
            memset(pstHostEncConfig->vbHostMapBuf.pVirtAddr, 0x60, s32CurBufSize);
        else if (pstHostEncConfig->roiEnable)
            memset(pstHostEncConfig->vbHostMapBuf.pVirtAddr, 0x20, s32CurBufSize);
    }

    if (pstHostEncConfig->bSmartVideoCoding)
    {
        for (i = 0; i < 3; i++)
        {
            RoiIdx *pstRoiIdx;

            if (i == 0)
                pstRoiIdx = pstHostEncConfig->roiIndex;
            else if (pstHostEncConfig->bSmartVideoCoding)
                pstRoiIdx = pstHostEncConfig->roiIndexBackup[i - 1];
            else
                continue;

            if (pstEncParam->customMapOpt.customRoiMapEnable == 1)
            {
                uint8 *pu8MapBuf = pstHostEncConfig->vbHostMapBuf.pVirtAddr;

                for (s32Idx = 0; s32Idx < VENC_MAX_ROI_NUM; s32Idx++)
                {
                    if (pstRoiIdx[s32Idx].enable)
                    {
                        int32 s32BlkSize = (pstOpenPara->bitstreamFormat == STD_AVC) ? 1 : 4;

                        for (y = pstRoiIdx[s32Idx].u16PosY; y < pstRoiIdx[s32Idx].u16PosY + pstRoiIdx[s32Idx].u16RecH; y++)
                            memset(pu8MapBuf + s32BlkSize * (pstRoiIdx[s32Idx].u16PosX + y * s32MbWidth), 0,
                                   s32BlkSize * pstRoiIdx[s32Idx].u16RecW);
                    }
                }
            }
        }
    }
    else if (pstHostEncConfig->roiEnable)
    {
        if (pstOpenPara->bitstreamFormat == STD_AVC)
        {
            AvcEncCustomMap *pstCustomMapBuf = pstHostEncConfig->vbHostMapBuf.pVirtAddr;

            if (pstEncParam->customMapOpt.customRoiMapEnable == 1)
            {
                for (s32Idx = 0; s32Idx < VENC_MAX_ROI_NUM; s32Idx++)
                {
                    RoiIdx *pstRoiIdx = &pstHostEncConfig->roiIndex[s32Idx];

                    if (pstRoiIdx->enable)
                    {
                        int32 s32StartX = HalVcodecMathIntClip3(0, s32MbWidth, pstRoiIdx->u16PosX);
                        int32 s32StartY = HalVcodecMathIntClip3(0, s32MbHeight, pstRoiIdx->u16PosY);
                        int32 s32Width  = HalVcodecMathIntClip3(0, s32MbWidth, pstRoiIdx->u16RecW);
                        int32 s32Height = HalVcodecMathIntClip3(0, s32MbHeight, pstRoiIdx->u16RecH);
                        int32 s32MbAddr, s32MbAddrHor;

                        s32MbAddr = s32MbAddrHor = s32StartX + s32StartY * s32MbWidth;
                        for (x = s32StartX; x < s32StartX + s32Width; x++)
                        {
                            if (_VencWrapperCheckAddrReasonable(s32MbAddr, s32MbCnt))
                            {
                                pstCustomMapBuf[s32MbAddr].field.mbQp        = pstRoiIdx->u16RoiQp;
                                pstCustomMapBuf[s32MbAddr].field.mbForceMode = 0;
                            }
                            s32MbAddr++;
                        }

                        for (y = s32StartY + 1; y < s32StartY + s32Height; y++)
                        {
                            s32MbAddrHor += s32MbWidth;
                            if (_VencWrapperCheckAddrReasonable(s32MbAddrHor, s32MbCnt))
                                memcpy(&pstCustomMapBuf[s32MbAddrHor],
                                       &pstCustomMapBuf[s32StartX + s32StartY * s32MbWidth], s32Width);
                        }
                    }
                }
            }
        }
        else
        {
            EncCustomMap *pstCustomMapBuf = pstHostEncConfig->vbHostMapBuf.pVirtAddr;
            int32         s32CtuAddr      = 0;
            int32         s32CtuAddrHor   = 0;

            if (pstEncParam->customMapOpt.customRoiMapEnable == 1)
            {
                for (s32Idx = 0; s32Idx < VENC_MAX_ROI_NUM; s32Idx++)
                {
                    RoiIdx *pstRoiIdx = &pstHostEncConfig->roiIndex[s32Idx];

                    if (pstRoiIdx->enable)
                    {
                        int32 s32StartX = HalVcodecMathIntClip3(0, s32MbWidth * 2, pstRoiIdx->u16PosX);
                        int32 s32StartY = HalVcodecMathIntClip3(0, s32MbHeight * 2, pstRoiIdx->u16PosY);
                        int32 s32Width  = HalVcodecMathIntClip3(0, s32MbWidth * 2, pstRoiIdx->u16RecW);
                        int32 s32Height = HalVcodecMathIntClip3(0, s32MbHeight * 2, pstRoiIdx->u16RecH);
                        int32 s32CtuStartY, s32CtuEndY, s32CopySize;

                        s32CtuAddr = s32CtuAddrHor = (s32StartY >> 1) * s32MbWidth + (s32StartX >> 1);
                        if (s32StartY % 2 == 0)
                        {
                            if (_VencWrapperCheckAddrReasonable(s32CtuAddr, s32MbCnt))
                                _VencWrapperHevcFillMap(s32StartX, s32StartX + s32Width, s32StartY, s32StartY + 2,
                                                        s32MbWidth, pstRoiIdx->u16RoiQp, &s32CtuAddr, &s32CtuAddrHor,
                                                        pstCustomMapBuf);
                            s32CtuStartY  = s32StartY / 2 + 1;
                            s32CtuAddrHor = (s32StartY >> 1) * s32MbWidth + (s32StartX >> 1);
                        }
                        else
                        {
                            if (_VencWrapperCheckAddrReasonable(s32CtuAddr, s32MbCnt))
                                _VencWrapperHevcFillMap(s32StartX, s32StartX + s32Width, s32StartY, s32StartY + 3,
                                                        s32MbWidth, pstRoiIdx->u16RoiQp, &s32CtuAddr, &s32CtuAddrHor,
                                                        pstCustomMapBuf);
                            s32CtuStartY  = s32StartY / 2 + 2;
                            s32CtuAddrHor = (s32StartY >> 1) * s32MbWidth + (s32StartX >> 1) + s32MbWidth;
                        }

                        s32CtuEndY  = (s32StartY + s32Height) >> 1;
                        s32CtuAddr  = s32CtuAddrHor;
                        s32CopySize = ((s32StartX & 1) + s32Width + ((s32StartX + s32Width) & 1)) * 2;
                        for (y = s32CtuStartY; y < s32CtuEndY; y++)
                        {
                            s32CtuAddr += s32MbWidth;
                            if (_VencWrapperCheckAddrReasonable(s32CtuAddr, s32MbCnt))
                                memcpy(&pstCustomMapBuf[s32CtuAddr], &pstCustomMapBuf[s32CtuAddrHor], s32CopySize);
                        }

                        if (((s32StartY + s32Height) & 1) && s32Height != 1)
                        {
                            s32CtuAddr += s32MbWidth;
                            if (_VencWrapperCheckAddrReasonable(s32CtuAddr, s32MbCnt))
                                _VencWrapperHevcFillMap(s32StartX, s32StartX + s32Width, s32StartY + s32Height - 1,
                                                        s32StartY + s32Height, s32MbWidth, pstRoiIdx->u16RoiQp,
                                                        &s32CtuAddr, &s32CtuAddrHor, pstCustomMapBuf);
                        }
                    }
                }
            }
        }
    }

    if (pstHostEncConfig->bSmartVideoCoding)
    {
        pstHostEncConfig->preCusQpmapSumQp = 0;
        pstEncParam->customMapOpt.roiAvgQp = 0;
    }
    else
    {
        kernel_neon_begin();
        MHAL_NEON_AccQpMap(pstHostEncConfig->vbHostMapBuf.pVirtAddr, s32CurBufSize, &s32SumQp);
        kernel_neon_end();
        pstHostEncConfig->preCusQpmapSumQp = s32SumQp;
        pstEncParam->customMapOpt.roiAvgQp = (s32SumQp + (s32CurBufSize >> 1)) / s32CurBufSize;
    }
    pstEncParam->customMapOpt.addrCustomMap = pstHostEncConfig->vbHostMapBuf.u64PhysAddr;
    if (pstCtx->pFlushCacheCb)
        pstCtx->pFlushCacheCb(pstHostEncConfig->vbHostMapBuf.pVirtAddr, s32CurBufSize);
    else
        CamOsMemFlush(pstHostEncConfig->vbHostMapBuf.pVirtAddr, s32CurBufSize);
}

static inline void _VencWrapperSetCustomerMap(MhalVencCtx *pstCtx, EncParam *pstEncParam, uint32 u32FrameIdx)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;

    pstEncParam->customMapOpt.customLambdaMapEnable = 0;
    pstEncParam->customMapOpt.customCoefDropEnable  = 0;
    if (pstHostEncConfig->qpmapEnable)
    {
        if (pstHostEncConfig->u8AbsQpmap && pstCtx->pOpenInfo->rcMode != RC_MODE_INVALID)
            pstHostEncConfig->qpmapEnable = 0;
        else if (!pstHostEncConfig->u8AbsQpmap && pstCtx->pOpenInfo->rcMode == RC_MODE_INVALID)
            pstHostEncConfig->qpmapEnable = 0;
    }

    if ((pstHostEncConfig->roiEnable || pstHostEncConfig->bSmartVideoCoding)
        && pstCtx->pOpenInfo->rcMode == RC_MODE_INVALID)
    {
        pstHostEncConfig->roiEnable         = 0;
        pstHostEncConfig->bSmartVideoCoding = 0;
        memset(pstHostEncConfig->roiIndex, 0, sizeof(pstHostEncConfig->roiIndex));
        pstEncParam->customMapOpt.roiAvgQp                      = 0;
        pstEncParam->customMapOpt.addrCustomMap                 = 0;
        pstEncParam->customMapOpt.bCustomSmartVideoCodingEnable = 0;
        memset(&pstHostEncConfig->bgFps, 0, sizeof(Bgfps));
    }

    if (pstHostEncConfig->roiEnable || pstHostEncConfig->qpmapEnable || pstHostEncConfig->bSmartVideoCoding)
    {
        if (pstHostEncConfig->vbHostMapBuf.pVirtAddr && pstHostEncConfig->vbHostMapBuf.size)
            pstEncParam->customMapOpt.customRoiMapEnable = 1;
        else
            pstEncParam->customMapOpt.customRoiMapEnable = 0;
    }
    else
    {
        pstEncParam->customMapOpt.customRoiMapEnable = 0;
    }

    _VencWrapperCheckBackGroundSkip(pstCtx, pstEncParam, u32FrameIdx);

    pstEncParam->enSkipCtu = 0;
    if (pstHostEncConfig->bgSkip || pstHostEncConfig->u8ForceModeEnable)
    {
        pstEncParam->enSkipCtu                        = 1;
        pstEncParam->customMapOpt.customModeMapEnable = 1;
    }
    else
    {
        pstEncParam->customMapOpt.customModeMapEnable = 0;
    }

    pstCtx->pOpenInfo->bSmartVideoCodingEnable = pstHostEncConfig->bSmartVideoCoding;
    if (pstCtx->pOpenInfo->bSmartVideoCodingEnable
        && pstCtx->pOpenInfo->u32SmartVideoCodingBitRate != (uint32)(pstCtx->pOpenInfo->bitRate * 50) / 100)
    {
        pstCtx->pOpenInfo->u32SmartVideoCodingBitRate = (uint32)(pstCtx->pOpenInfo->bitRate * 50) / 100;
        pstCtx->pOpenInfo->u32EnableOption |= 0x100;
    }

    if (u32FrameIdx < 2 && pstHostEncConfig->bSmartVideoCoding)
        pstHostEncConfig->hostBufReset = 1;
    pstEncParam->customMapOpt.bCustomSmartVideoCodingEnable = pstHostEncConfig->bSmartVideoCoding;

    if (pstHostEncConfig->hostBufReset
        && (pstEncParam->customMapOpt.customRoiMapEnable || pstEncParam->customMapOpt.customLambdaMapEnable
            || pstEncParam->customMapOpt.customModeMapEnable || pstEncParam->customMapOpt.customCoefDropEnable
            || pstHostEncConfig->bSmartVideoCoding))
    {
        _VencWrapperSetMapData(pstCtx, pstEncParam, u32FrameIdx);
        pstHostEncConfig->hostBufReset = 0;
    }

    if (pstHostEncConfig->vbHostMapBuf.size)
        pstHostEncConfig->cusMapAddrStayeFraNum++;
}

static inline int32 _VencWrapperSetEncAddrParam(MhalVencCtx *pstCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf,
                                                EncParam *pstEncParam)
{
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncFcbdInfo   *pstFbcdInfo      = &pstCtx->stEncOpsPara.stFbcdInfo;
    FrameBuffer_t *pstSourceFrame   = pstEncParam->sourceFrame;
    uint32         u32CropX         = pstHostEncConfig->cropX;
    uint32         u32CropY         = pstHostEncConfig->cropY;
    int32          i;

    if (pstCtx->eInputCompressMode == 1)
    {
        u32CropX = u32CropX * 3 / 4;
        u32CropY = u32CropY * 3 / 4;
    }
    pstSourceFrame->bufY = pstInOutBuf->phyInputYUVBuf1 + pstSourceFrame->stride * pstInOutBuf->u16RingBufStartline
                           + u32CropX + u32CropY * pstSourceFrame->stride;
    if (pstCtx->pOpenInfo->subFrameSyncMode == 4)
    {
        if (pstFbcdInfo->stPayloadBuf[0].u64phyAddress
            && pstFbcdInfo->stPayloadBuf[0].u64phyAddress != pstEncParam->sourceFrame->bufY)
        {
            VEN_ERR("udma ring mode can't change y payload buff phy %llx to phy %llx. dev %d, ctx %d\n",
                    pstFbcdInfo->stPayloadBuf[0].u64phyAddress, pstEncParam->sourceFrame->bufY,
                    pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
            return -1;
        }
        if (pstFbcdInfo->stPayloadBuf[0].u32Size
            && pstFbcdInfo->stPayloadBuf[0].u32Size != pstInOutBuf->u32InputYUVBuf1Size)
        {
            VEN_ERR("udma ring mode can't change y payload buff size %x to %x. dev %d, ctx %d\n",
                    pstFbcdInfo->stPayloadBuf[0].u32Size, pstInOutBuf->u32InputYUVBuf1Size,
                    pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
            return -1;
        }
        if (pstCtx->eInputCompressMode == 2)
            HalVencOpsGetIfcSize(pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight, E_VENC_IFC_FILE_Y);
    }
    if (pstCtx->eInputCompressMode == 2 && (pstEncParam->sourceFrame->bufY & 0xf))
    {
        VEN_ERR("ifc input y payload buff phy %llx need be %d align. dev %d, ctx %d\n", pstEncParam->sourceFrame->bufY,
                16, pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
        return -1;
    }
    pstFbcdInfo->stPayloadBuf[0].u64phyAddress = pstEncParam->sourceFrame->bufY;
    pstFbcdInfo->stPayloadBuf[0].u32Size       = pstInOutBuf->u32InputYUVBuf1Size;
    pstFbcdInfo->u32MaxOffsetY =
        ((pstCtx->pOpenInfo->picHeight + 31) / 32) * ((pstCtx->pOpenInfo->picWidth + 31) / 32) * 1024;

    pstSourceFrame = pstEncParam->sourceFrame;
    u32CropX       = pstHostEncConfig->cropX;
    u32CropY       = pstHostEncConfig->cropY;
    if (pstCtx->eInputCompressMode == 1)
    {
        u32CropX = u32CropX * 3 / 4;
        u32CropY = u32CropY * 3 / 4;
    }
    pstSourceFrame->bufCb = pstInOutBuf->phyInputYUVBuf2
                            + pstSourceFrame->stride * pstInOutBuf->u16RingBufStartline / 2 + u32CropX
                            + u32CropY * pstSourceFrame->stride / 2;
    if (pstCtx->pOpenInfo->subFrameSyncMode == 4)
    {
        if (pstFbcdInfo->stPayloadBuf[1].u64phyAddress
            && pstFbcdInfo->stPayloadBuf[1].u64phyAddress != pstEncParam->sourceFrame->bufCb)
        {
            VEN_ERR("udma ring mode can't change c payload buff phy %llx to phy %llx. dev %d, ctx %d\n",
                    pstFbcdInfo->stPayloadBuf[1].u64phyAddress, pstEncParam->sourceFrame->bufCb,
                    pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
            return -1;
        }
        if (pstFbcdInfo->stPayloadBuf[1].u32Size
            && pstFbcdInfo->stPayloadBuf[1].u32Size != pstInOutBuf->u32InputYUVBuf2Size)
        {
            VEN_ERR("udma ring mode can't change c payload buff size %x to %x. dev %d, ctx %d\n",
                    pstFbcdInfo->stPayloadBuf[1].u32Size, pstInOutBuf->u32InputYUVBuf2Size,
                    pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
            return -1;
        }
        if (pstCtx->eInputCompressMode == 2)
            HalVencOpsGetIfcSize(pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight, E_VENC_IFC_FILE_UV);
    }
    if (pstCtx->eInputCompressMode == 2 && (pstEncParam->sourceFrame->bufCb & 0xf))
    {
        VEN_ERR("ifc input c payload buff phy %llx need be %d align. dev %d, ctx %d\n", pstEncParam->sourceFrame->bufCb,
                16, pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
        return -1;
    }
    pstFbcdInfo->stPayloadBuf[1].u64phyAddress = pstEncParam->sourceFrame->bufCb;
    pstFbcdInfo->stPayloadBuf[1].u32Size       = pstInOutBuf->u32InputYUVBuf2Size;
    pstFbcdInfo->u32MaxOffsetC =
        ((pstCtx->pOpenInfo->picHeight + 31) / 32) * ((pstCtx->pOpenInfo->picWidth + 31) / 32) * 1024 / 2;

    pstEncParam->sourceFrame->bufCr          = 0;
    pstEncParam->sourceFrame->cbcrInterleave = 1;

    if (pstInOutBuf->stOutputYuvBuf[0].u64phyAddress && pstInOutBuf->stOutputYuvBuf[1].u64phyAddress)
    {
        pstEncParam->u8OutputYuv = 1;
        for (i = 0; i < 2; i++)
        {
            pstEncParam->stOutputYuvBuf[i].pVirtualAddress = pstInOutBuf->stOutputYuvBuf[i].pVirtualAddress;
            pstEncParam->stOutputYuvBuf[i].u64phyAddress   = pstInOutBuf->stOutputYuvBuf[i].u64phyAddress;
            pstEncParam->stOutputYuvBuf[i].u32Size         = pstInOutBuf->stOutputYuvBuf[i].u32Size;
            pstEncParam->stOutputYuvBuf[i].u32Stride       = pstInOutBuf->stOutputYuvBuf[i].u32Srtide;
        }
    }
    else
    {
        pstEncParam->u8OutputYuv = 0;
        memset(pstEncParam->stOutputYuvBuf, 0, sizeof(pstEncParam->stOutputYuvBuf));
        memset(&pstCtx->stEncOpsPara.stScdnInfo, 0, sizeof(EncScdnInfo));
    }

    if (pstCtx->eInputCompressMode == 2)
    {
        for (i = 0; i < 2; i++)
        {
            if (pstCtx->pOpenInfo->subFrameSyncMode == 4)
            {
                HalVencOpsGetIfcSize(pstCtx->pOpenInfo->picWidth, pstCtx->pOpenInfo->picHeight,
                                     E_VENC_IFC_FILE_Y_HEADER + i);
                if ((pstFbcdInfo->stHeaderBuf[i].u64phyAddress
                     && pstFbcdInfo->stHeaderBuf[i].u64phyAddress
                            != pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress)
                    || (pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress & 0xf))
                {
                    VEN_ERR("udma ring mode can't change %s header buff phy %llx to phy %llx. dev %d, ctx %d\n",
                            (i == 0) ? "y" : "c", pstFbcdInfo->stHeaderBuf[i].u64phyAddress,
                            pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress,
                            pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
                    return -1;
                }
                if (pstFbcdInfo->stHeaderBuf[i].u32Size
                    && pstFbcdInfo->stHeaderBuf[i].u32Size != pstInOutBuf->stInputCompressHeaderBuf[i].u32Size)
                {
                    VEN_ERR("udma ring mode can't change %s header buff size %x to %x. dev %d, ctx %d\n",
                            (i == 0) ? "y" : "c", pstFbcdInfo->stHeaderBuf[i].u32Size,
                            pstInOutBuf->stInputCompressHeaderBuf[i].u32Size,
                            pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
                    return -1;
                }
            }
            pstEncParam->stInputCompressHeaderBuf[i].pVirtualAddress =
                pstInOutBuf->stInputCompressHeaderBuf[i].pVirtualAddress;
            pstEncParam->stInputCompressHeaderBuf[i].u64phyAddress =
                pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress;
            pstEncParam->stInputCompressHeaderBuf[i].u32Size = pstInOutBuf->stInputCompressHeaderBuf[i].u32Size;
            pstFbcdInfo->stHeaderBuf[i]                      = pstEncParam->stInputCompressHeaderBuf[i];
        }
    }

    return 0;
}

static inline int32 _VencWrapperSetEncPicParam(MhalVencCtx *pstCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf,
                                               EncParam *pstEncParam)
{
    EncOpenInfo   *pstOpenPara      = pstCtx->pOpenInfo;
    HostEncConfig *pstHostEncConfig = &pstCtx->hostEncConfig;
    EncWaveParam  *pstWaveParam     = &pstOpenPara->EncStdParam.waveParam;
    uint32         u32FrameIdx;
    uint32         u32AlignW;
    uint32         u32AlignH;

    if (pstOpenPara->subFrameSyncEnable)
    {
        uint32 u32Height = VPU_ALIGN2(pstHostEncConfig->resolutionH);

        if (((pstOpenPara->subFrameSyncMode == 0 || pstOpenPara->subFrameSyncMode == 3)
             && pstInOutBuf->u16RingBufHeight < u32Height)
            || (pstOpenPara->subFrameSyncMode == 1
                && pstInOutBuf->u16RingBufHeight != VPU_ALIGN2(pstHostEncConfig->resolutionH / 2))
            || (pstOpenPara->subFrameSyncMode == 2
                && (pstInOutBuf->u16RingBufHeight >= u32Height
                    || pstInOutBuf->u16RingBufHeight != VPU_ALIGN2(pstInOutBuf->u16RingBufHeight))))
        {
            VEN_ERR("u16RingBufHeight %d is value err (resolutionH%d subFrameSyncMode %d)\n",
                    pstInOutBuf->u16RingBufHeight, pstHostEncConfig->resolutionH, pstOpenPara->subFrameSyncMode);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    u32AlignW = VPU_ALIGN32(pstHostEncConfig->resolutionW);
    if (pstCtx->eInputCompressMode != 2)
    {
        uint32 u32MinStride = (pstCtx->eInputCompressMode == 1) ? u32AlignW * 3 / 4 : u32AlignW;

        if ((pstInOutBuf->u32InputYUVBuf1Stride & 31) || pstInOutBuf->u32InputYUVBuf1Stride < u32MinStride)
        {
            VEN_ERR("InputYUVBuf1Stride %d is value err (VPU_ALIGN32(resolutionW:%d): %d)\n",
                    pstInOutBuf->u32InputYUVBuf1Stride, pstHostEncConfig->resolutionW, u32AlignW);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    if (pstOpenPara->subFrameSyncEnable)
        u32AlignH = VPU_ALIGN2(pstInOutBuf->u16RingBufHeight);
    else
        u32AlignH = VPU_ALIGN32(pstHostEncConfig->resolutionH);

    if (pstCtx->eInputCompressMode != 2)
    {
        if (pstOpenPara->subFrameSyncMode == 4)
        {
            u32AlignH = VPU_ALIGN2(pstHostEncConfig->resolutionH);
            if (pstInOutBuf->u32InputYUVBuf1Size < u32AlignW * u32AlignH / 2)
            {
                VEN_ERR("Non IFC mode InputYUVBufSize %d is smaller than 1/2 of resolution size (%d * %d / 2)\n",
                        pstInOutBuf->u32InputYUVBuf1Size, u32AlignW, u32AlignH);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
        }
        else if (pstInOutBuf->u32InputYUVBuf1Size < pstInOutBuf->u32InputYUVBuf1Stride * u32AlignH)
        {
            VEN_ERR("InputYUVBufSize %d is smaller than min buf size (%d * %d)\n", pstInOutBuf->u32InputYUVBuf1Size,
                    u32AlignW, u32AlignH);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    u32FrameIdx                      = pstCtx->frameIdx % (uint32)pstWaveParam->intraPeriod;
    pstEncParam->u8OutputEs          = pstInOutBuf->phyOutputBuf ? 1 : 0;
    pstEncParam->picStreamBufferAddr = pstInOutBuf->phyOutputBuf;
    pstEncParam->picStreamBufferSize = pstInOutBuf->u32OutputBufSize;
    pstEncParam->srcIdx              = pstInOutBuf->u16FrameIdx;
    pstEncParam->u8PrevCtxId         = pstCtx->pstPrevCtx ? ((MhalVencCtx *)pstCtx->pstPrevCtx)->u8CtxId : 0xff;
    pstEncParam->u8NextCtxId         = pstCtx->pstNextCtx ? ((MhalVencCtx *)pstCtx->pstNextCtx)->u8CtxId : 0xff;
    pstEncParam->srcEndFlag          = 0;
    if (pstCtx->eInputCompressMode == 1)
    {
        pstEncParam->sourceFrame->stride              = u32AlignW;
        pstEncParam->sourceFrame->u32DeCompressStride = pstInOutBuf->u32InputYUVBuf1Stride >> 4;
    }
    else
    {
        pstEncParam->sourceFrame->stride              = pstInOutBuf->u32InputYUVBuf1Stride;
        pstEncParam->sourceFrame->u32DeCompressStride = 0;
    }

    if (_VencWrapperSetEncAddrParam(pstCtx, pstInOutBuf, pstEncParam))
    {
        VEN_ERR("%s %d. set enc addr error for dev %d, ctx %d\n", __FUNCTION__, 2734,
                pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId, pstCtx->u8CtxId);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstEncParam->sourceFrame->sourceLBurstEn = 0;
    pstEncParam->skipPicture                 = 0;
    pstEncParam->forceAllCtuCoefDropEnable   = 0;
    pstEncParam->forcePicQpEnable            = (pstCtx->pOpenInfo->rcMode == RC_MODE_UBR);

    pstWaveParam             = &pstCtx->pOpenInfo->EncStdParam.waveParam;
    pstEncParam->forcePicQpI =
        HalVcodecMathIntClip3(pstWaveParam->minQpI, pstWaveParam->maxQpI, pstInOutBuf->stUserRcFrame.u8FrameQP);
    pstWaveParam             = &pstCtx->pOpenInfo->EncStdParam.waveParam;
    pstEncParam->forcePicQpP =
        HalVcodecMathIntClip3(pstWaveParam->minQpP, pstWaveParam->maxQpP, pstInOutBuf->stUserRcFrame.u8FrameQP);
    pstWaveParam             = &pstCtx->pOpenInfo->EncStdParam.waveParam;
    pstEncParam->forcePicQpB =
        HalVcodecMathIntClip3(pstWaveParam->minQpB, pstWaveParam->maxQpB, pstInOutBuf->stUserRcFrame.u8FrameQP);
    pstEncParam->u32PicTargetBits = pstInOutBuf->stUserRcFrame.u32PicTargetBits;

    if (pstInOutBuf->bRequestI || pstCtx->frameIdx == 0)
    {
        pstInOutBuf->bRequestI          = 0;
        pstEncParam->forcePicTypeEnable = 1;
        pstEncParam->forcePicType       = 3;
        pstCtx->frameIdx                = 0;
        u32FrameIdx                     = 0;
    }
    else
    {
        pstEncParam->forcePicTypeEnable = 0;
        pstEncParam->forcePicType       = 0;
    }

    if (pstHostEncConfig->useAsLongtermPeriod > 0 || pstHostEncConfig->refLongtermPeriod > 0)
    {
        pstEncParam->useCurSrcAsLongtermPic = (pstHostEncConfig->useAsLongtermPeriod
                                                   ? u32FrameIdx % (uint32)pstHostEncConfig->useAsLongtermPeriod
                                                   : u32FrameIdx)
                                                      == 0
                                                  ? 1
                                                  : 0;
        pstEncParam->useLongtermRef = (u32FrameIdx % (uint32)pstHostEncConfig->refLongtermPeriod) == 0 ? 1 : 0;
    }
    else
    {
        pstEncParam->useCurSrcAsLongtermPic = 0;
        pstEncParam->useLongtermRef         = 0;
    }

    pstEncParam->codeOption.implicitHeaderEncode = 1;
    pstEncParam->codeOption.encodeAUD            = 0;
    pstEncParam->codeOption.encodeEOS            = 0;
    pstEncParam->codeOption.encodeEOB            = 0;

    _VencWrapperSetCustomerMap(pstCtx, pstEncParam, u32FrameIdx);

    if (pstHostEncConfig->pUsrData && pstHostEncConfig->iUsrSize)
    {
        pstEncParam->prefix_sei_in.u64SeiDataAddr              = pstHostEncConfig->vbUserDataBuf.u64PhysAddr;
        pstEncParam->prefix_sei_in.seiDataInfo.field.nalEnable = 1;
        pstEncParam->prefix_sei_in.seiDataInfo.field.nalSize   = pstHostEncConfig->iUsrSize;
    }
    else
    {
        memset(&pstEncParam->prefix_sei_in, 0, sizeof(pstEncParam->prefix_sei_in));
    }

    if (pstHostEncConfig->vbSeiMessageBuf.size && pstHostEncConfig->vbSeiMessageBuf.u64PhysAddr && pstCtx->u8SeiEnable)
    {
        pstEncParam->prefix_sei_message.u64SeiDataAddr              = pstHostEncConfig->vbSeiMessageBuf.u64PhysAddr;
        pstEncParam->prefix_sei_message.seiDataInfo.field.nalEnable = 1;
        pstEncParam->prefix_sei_message.seiDataInfo.field.nalSize   = pstHostEncConfig->vbSeiMessageBuf.size;
    }
    else
    {
        memset(&pstEncParam->prefix_sei_message, 0, sizeof(pstEncParam->prefix_sei_message));
    }

    pstEncParam->u8MdPercentage = pstHostEncConfig->mdInfoPeriod ? pstHostEncConfig->u8MdPercentage : 0xff;
    if (pstInOutBuf->u32Gradient)
        pstEncParam->u16Gradient = (pstInOutBuf->u32Gradient > 0xffff) ? 0x7fff : pstInOutBuf->u32Gradient;
    else
        pstEncParam->u16Gradient = 0xffff;
    pstEncParam->s8QpOffset          = pstCtx->s8QpOffset;
    pstCtx->s8QpOffset               = 0;
    pstEncParam->u16RingBufHeight    = pstInOutBuf->u16RingBufHeight;
    pstEncParam->u16RingBufStartLine = pstInOutBuf->u16RingBufStartline;
    pstEncParam->u32FrmSeqNum        = pstInOutBuf->u32SourceSeqNum;
    if (pstCtx->stEncOpsPara.stSadInfo.u8SADEnable)
        pstEncParam->u64SadInfoAddr = pstHostEncConfig->vbSadResultBuf.u64PhysAddr;
    else
        pstEncParam->u64SadInfoAddr = 0;
    pstOpenPara->EncStdParam.waveParam.eDeCompressMode = pstCtx->eInputCompressMode;
    pstEncParam->u32FireIdx                            = pstCtx->u32FireCnt;
    pstEncParam->u32DumpRegIdx                         = 0;
    pstEncParam->u8ChangeRcModelForceI                 = pstCtx->bChangeRcModelForceI;

    return 0;
}

static inline int32 _VencWrapperUpdateVencDynamicSramInfo(MhalVencCtx *pstCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    codec3_info_t *pstCodec3Device;
    EncInfo       *pstEncInfo;

    if (pstInOutBuf->stImiInfo.eImiMode == E_MHAL_VENC_IMI_MODE_DYNAMIC)
    {
        pstEncInfo      = &pstCtx->pHandle->CodecInfo->encInfo;
        pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstCtx->pDevHandle->pstVencDev->u32InternalCodec3DevId);
        if (pstInOutBuf->stImiInfo.stImiBuffer.u32Size
            < DrvVcodecVdiCalculateMaxVencSramSize(pstCtx->pOpenInfo->picWidth,
                                                   pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn))
        {
            VEN_ERR("%s:%d error sram addr=0x%llx, size=0x%x less than chn sram size=0x%x, dev sram size=0x%x.\n",
                    __FUNCTION__, 2939, pstInOutBuf->stImiInfo.stImiBuffer.u64phyAddress,
                    pstInOutBuf->stImiInfo.stImiBuffer.u32Size,
                    DrvVcodecVdiCalculateMaxVencSramSize(pstCtx->pOpenInfo->picWidth,
                                                         pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn),
                    pstCodec3Device->u32VencMaxSramSize);
            return E_MHAL_ERR_NOMEM;
        }
        pstCtx->hostEncConfig.secAxiUse.u.wave.useEncRdoEnable = 1;
        pstCtx->hostEncConfig.secAxiUse.u.wave.useEncLfEnable  = 1;
        DrvVcodecVpuApiEncGiveCommand(pstCtx->pHandle, SET_SEC_AXI, &pstCtx->hostEncConfig.secAxiUse);
        pstEncInfo->stImiBufferInfo.eImiMode = E_CODEC3_IMI_MODE_DYNAMIC;
        pstEncInfo->stImiBufferInfo.bufBase  = pstInOutBuf->stImiInfo.stImiBuffer.u64phyAddress;
        pstEncInfo->stImiBufferInfo.bufSize  = pstInOutBuf->stImiInfo.stImiBuffer.u32Size;
        return 0;
    }

    VEN_ERR("%s:%d not support eImiMode=%d.\n", __FUNCTION__, 2953, pstInOutBuf->stImiInfo.eImiMode);
    return E_MHAL_ERR_NOT_SUPPORT;
}

static inline void _VencWrapperEncodeOneFrameDebug(MhalVencCtx *pstCtx, uint8 u8FireDone)
{
    CamOsTimespec_t stTimer;
    int32           i;

    if (!u8FireDone)
    {
        CamOsGetMonotonicTime(&pstCtx->stVencStat.stStartTime);
        if (pstCtx->u32DoneoutCnt)
        {
            for (i = 0; i < 2; i++)
                pstCtx->stVencStat.stDoneStart.u64TotalTime[i] +=
                    DrvVcodecTimespecDiffNs(&pstCtx->stVencStat.stUtilizationEnd, &pstCtx->stVencStat.stStartTime);
        }
    }
    else
    {
        CamOsGetMonotonicTime(&stTimer);
        for (i = 0; i < 2; i++)
            pstCtx->stRcStat[i].u64TotalFireTime +=
                DrvVcodecTimespecDiffNs(&pstCtx->stVencStat.stStartTime, &stTimer);
    }
}

MS_S32 MHAL_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    MhalVencCtx    *pstCtx        = pstInstHandle;
    QueueStatusInfo stQStatus     = {0};
    int32           s32RetryCount = 10;
    EncParam       *pstEncParam   = &pstCtx->encParam;
    codec3_info_t  *pstCodec3Device;
    uint32          u32DevId;
    int32           s32Ret;
    RetType         eRet;

    if (VEN_CHECK_VERSION(pstInOutBuf, MHAL_VENC_InOutBuf_t, 10))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    u32DevId = pstCtx->pDevHandle->pstVencDev->u32DevId;
    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 8766, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    if (pstCtx == NULL || pstCtx->pHandle == NULL)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 8771);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCtx->state < 6)
    {
        VEN_ERR("[%s %d] Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__, 8776, pstCtx->state);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    if (_VencWrapperSpecForceDisable(pstCtx))
        return E_MHAL_ERR_NOT_SUPPORT;

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstCtx->pHandle->coreIdx);
    if (pstInOutBuf->phyOutputBuf)
    {
        if (!VENC_CHECK_MIU_ADDR(pstCodec3Device, pstInOutBuf->phyOutputBuf, pstInOutBuf->u32OutputBufSize))
        {
            VEN_ERR("addr offset over limit %s %d Name:Output Buf, base 0x%px, addr 0x%px\n", __FUNCTION__, 8788,
                    pstCodec3Device->u64RegAddrBase, pstInOutBuf->phyOutputBuf);
            return E_MHAL_ERR_BADADDR;
        }
    }

    if (pstCtx->eStatus > 0)
    {
        VEN_ERR("%s:%d Error eStatus=%d,%d ctx=%d,dev=%d.\n", __FUNCTION__, 8794, pstCtx->eStatus, pstCtx->state,
                pstCtx->u8CtxId, u32DevId);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    pstCtx->u32FireinCnt++;
    _VencWrapperEncodeOneFrameDebug(pstCtx, 0);

    s32Ret = _VencWrapperUpdateVencDynamicSramInfo(pstCtx, pstInOutBuf);
    if (s32Ret)
    {
        VEN_ERR("_UpdateVencDynamicSramInfo return error=%d\n", s32Ret);
        return s32Ret;
    }

    s32Ret = _VencWrapperSetEncPicParam(pstCtx, pstInOutBuf, pstEncParam);
    if (s32Ret)
    {
        VEN_ERR("SetEncPicParam return error=%d\n", s32Ret);
        return s32Ret;
    }

    if (pstInOutBuf->pCmdQ)
        HalVencOpsCmdqConfig(&pstCtx->stVencReg);

    _VencWrapperSetScdnConfig(pstCtx, pstInOutBuf);

    if (!pstEncParam->u8OutputYuv && !pstEncParam->u8OutputEs)
    {
        VEN_ERR("venc need encode with output, addr: 0x%llx, 0x%llx, 0x%llx\n", pstInOutBuf->phyOutputBuf,
                pstInOutBuf->stOutputYuvBuf[0].u64phyAddress, pstInOutBuf->stOutputYuvBuf[1].u64phyAddress);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pstCtx->stEncOpsPara.stSadInfo.u8SADEnable)
        pstCtx->stEncOpsPara.stSadInfo.u8CurFrmSADEn = pstEncParam->u8OutputEs ? 1 : 0;

    HalVencOpsEncRegConfig(&pstCtx->stEncOpsPara, &pstCtx->stVencReg);
    if (pstCtx->stEncOpsPara.stScdnInfo.stHvsdInfo.stHsdInfo.eFilterSource == 1)
        HalVencIosScdnUpdateSramTable(&pstCtx->stVencReg, 0);
    if (pstCtx->stEncOpsPara.stScdnInfo.stHvsdInfo.stVsdInfo.eFilterSource == 1)
        HalVencIosScdnUpdateSramTable(&pstCtx->stVencReg, 1);
    HalVencIosEncRegFire(&pstCtx->stVencReg);
    if (pstCtx->stEncOpsPara.stSadInfo.u8CurFrmSADEn == 1 && pstCtx->stEncOpsPara.stSadInfo.u8FrmCalcSADEn == 0)
        pstCtx->stEncOpsPara.stSadInfo.u8FrmCalcSADEn = 1;

    _VencWrapperPrepareMemCmdqBuffAddress(pstCtx, pstInOutBuf);

    memset(&stQStatus, 0, sizeof(stQStatus));
    while (1)
    {
        DrvVcodecVpuApiEncGiveCommand(pstCtx->pHandle, ENC_GET_QUEUE_STATUS, &stQStatus);
        if (stQStatus.instanceQueueCount != 3)
            break;
        s32RetryCount--;
        if (s32RetryCount == 0)
        {
            VEN_ERR("[%s %d] retry timeout, s32RetryCount=%d, id=%d\n", __FUNCTION__, 8897, s32RetryCount,
                    pstCtx->u8CtxId);
            return E_MHAL_ERR_BUSY;
        }
        CamOsUsSleep(5000);
    }
    pstCtx->u32FiremidCnt++;

    if (pstCtx->pOpenInfo->u32EnableOption)
    {
        eRet = DrvVcodecVpuApiEncGiveCommand(pstCtx->pHandle, ENC_SET_PARA_CHANGE, pstCtx->pOpenInfo);
        if (eRet == RETCODE_SUCCESS)
        {
            pstCtx->pOpenInfo->u32EnableOption = 0;
        }
        else if (eRet != RETCODE_QUEUEING_FAILURE)
        {
            VEN_ERR("[%s %d]ailed Error code is 0x%x\n", __FUNCTION__, 8918, eRet);
            return E_MHAL_ERR_EXIST;
        }
    }

    pstCtx->eStatus      = 1;
    pstCtx->uEncodedSize = 0;
    pstCtx->u32FireCnt++;
    eRet = DrvVcodecVpuApiEncStartOneFrame(pstCtx->pHandle, pstEncParam);
    if (eRet == RETCODE_SUCCESS)
    {
        if (pstEncParam->u8OutputEs)
        {
            pstCtx->frameIdx++;
            if (pstCtx->hostEncConfig.mdInfoPeriod)
                pstCtx->hostEncConfig.mdInfoPeriod--;
        }
    }
    else if (eRet == RETCODE_QUEUEING_FAILURE)
    {
        DrvVcodecVpuApiEncGiveCommand(pstCtx->pHandle, ENC_GET_QUEUE_STATUS, &stQStatus);
        if (stQStatus.instanceQueueCount == 0)
        {
            VEN_ERR("[%s %d] The queue[%d] is empty but it can't add a command\n", __FUNCTION__, 8944, pstCtx->u8CtxId);
            return E_MHAL_ERR_BUSY;
        }
    }
    else
    {
        VEN_ERR("[%s %d] failed Error code is 0x%x\n", __FUNCTION__, 8950, eRet);
        return E_MHAL_ERR_EXIST;
    }
    pstCtx->u32FireoutCnt++;
    _VencWrapperEncodeOneFrameDebug(pstCtx, 1);

    return 0;
}

static inline void _VencWrapperEncodeFrameDoneDebug(MhalVencCtx *pstCtx, MHAL_VENC_EncResult_t *pstEncRet,
                                                    EncOutputInfo *pstEncOutputInfo, CamOsTimespec_t *pstTimerStart)
{
    ST_CtxStartEndTime   *pstVencStat  = &pstCtx->stVencStat;
    ST_PerformanceStatic *pstDoneStart = &pstVencStat->stDoneStart;
    VcodecFWPerformance_t stFwPerformace;
    CamOsTimespec_t       stTimer;
    uint64                u64DiffNs[4] = {1000000000ULL, 3000000000ULL, 5000000000ULL, 10000000000ULL};
    uint64                u64TimerDiff;
    uint64                u64IsrDiff;
    uint32                u32ClkRate   = pstCtx->pDevHandle->pstVencDev->clkRate[1];
    uint32                u32Cycle     = pstCtx->cyclePerTick;
    int32                 s32IfcCnt;
    int32                 i, j;

    memset(&stFwPerformace, 0, sizeof(VcodecFWPerformance_t));
    stFwPerformace.uSeekTime = VENC_TICK_TO_US(
        pstEncOutputInfo->encPrepareEndTick - pstEncOutputInfo->encPrepareStartTick, u32Cycle, u32ClkRate);
    stFwPerformace.uEncodingTime = VENC_TICK_TO_US(
        pstEncOutputInfo->encProcessingEndTick - pstEncOutputInfo->encProcessingStartTick, u32Cycle, u32ClkRate);
    stFwPerformace.uPackagingTime = VENC_TICK_TO_US(
        pstEncOutputInfo->encEncodeEndTick - pstEncOutputInfo->encEncodeStartTick, u32Cycle, u32ClkRate);
    stFwPerformace.uEncodingHwTime =
        VENC_TICK_TO_US(pstEncOutputInfo->encVceSppHwTickLow & 0xfffff, u32Cycle, u32ClkRate);
    stFwPerformace.uPackagingHwTime = VENC_TICK_TO_US(((pstEncOutputInfo->encVceSppHwTickHigh >> 24) << 12)
                                                          | (pstEncOutputInfo->encVceSppHwTickLow >> 20),
                                                      u32Cycle, u32ClkRate);
    stFwPerformace.uEncPacketTotalTime =
        VENC_TICK_TO_US(pstEncOutputInfo->encVceSppHwTickHigh & 0xffffff, u32Cycle, u32ClkRate);
    stFwPerformace.uTotalTime = VENC_TICK_TO_US(
        pstEncOutputInfo->encEncodeEndTick - pstEncOutputInfo->encHostCmdTick, u32Cycle, u32ClkRate);
    stFwPerformace.uTimeEncStartToPackStart = VENC_TICK_TO_US(
        pstEncOutputInfo->encEncodeStartTick - pstEncOutputInfo->encProcessingStartTick, u32Cycle, u32ClkRate);

    if (pstEncRet->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        pstCtx->stFwPfStat[0] = stFwPerformace;
    else
        pstCtx->stFwPfStat[1] = stFwPerformace;
    if (stFwPerformace.uEncodingTime >= pstCtx->stFwPfStat[2].uEncodingTime)
        pstCtx->stFwPfStat[2] = stFwPerformace;
    if (stFwPerformace.uPackagingTime >= pstCtx->stFwPfStat[3].uPackagingTime)
        pstCtx->stFwPfStat[3] = stFwPerformace;
    if (stFwPerformace.uTotalTime >= pstCtx->stFwPfStat[4].uTotalTime)
        pstCtx->stFwPfStat[4] = stFwPerformace;

    if (pstCtx->eInputCompressMode == 2)
    {
        s32IfcCnt = (pstEncOutputInfo->dropCnt >= 3) ? 3 : pstEncOutputInfo->dropCnt;
        for (i = 0; i < 2; i++)
        {
            for (j = 0; j <= s32IfcCnt; j++)
            {
                pstCtx->u32IfcSize[2][i] += pstCtx->pShmInstInfo->u32PayloadSize[j][i];
                if (pstCtx->pShmInstInfo->u32PayloadSize[j][i] > pstCtx->u32IfcSize[3][i])
                    pstCtx->u32IfcSize[3][i] = pstCtx->pShmInstInfo->u32PayloadSize[j][i];
            }
            if (pstCtx->u32IfcSize[3][i] > pstCtx->u32IfcSize[0][i])
                pstCtx->u32IfcSize[0][i] = pstCtx->u32IfcSize[3][i];
        }
    }

    CamOsGetMonotonicTime(&stTimer);
    u64IsrDiff = DrvVcodecTimespecDiffNs(&pstVencStat->stStartTime, &pstVencStat->stIsrEndTime);
    for (i = 0; i < 5; i++)
    {
        pstCtx->stRcStat[i].u64TotalByte += pstCtx->u32EncSize;
        pstCtx->stRcStat[i].u32TotalFrame++;
        pstCtx->stRcStat[i].u32TotalDropFrame += pstEncOutputInfo->dropCnt;
    }

    for (i = 0; i < 2; i++)
    {
        VcodecCtxStatic_t     *pstRcStat = &pstCtx->stRcStat[i];
        VcodecFWPerformance_t *pstFwSum  = &pstCtx->stFwPfStat[6 + i * 2];

        pstRcStat->u64TotalTime += DrvVcodecTimespecDiffNs(&pstVencStat->stStartTime, &stTimer);
        pstRcStat->u64TotalIsrTime += u64IsrDiff;
        pstRcStat->u64TotalIsrDoneTime += DrvVcodecTimespecDiffNs(&pstVencStat->stIsrEndTime, &stTimer);
        pstRcStat->u64TotalDoneTime += DrvVcodecTimespecDiffNs(pstTimerStart, &stTimer);
        if (pstEncRet->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
        {
            pstRcStat->u64TotalIFrame++;
            pstRcStat->u64TotalIIsrDoneTime += u64IsrDiff;
        }
        else
        {
            pstRcStat->u64TotalPFrame++;
            pstRcStat->u64TotalPIsrDoneTime += u64IsrDiff;
        }

        pstFwSum->uSeekTime += stFwPerformace.uSeekTime;
        pstFwSum->uEncodingTime += stFwPerformace.uEncodingTime;
        pstFwSum->uPackagingTime += stFwPerformace.uPackagingTime;
        pstFwSum->uEncodingHwTime += stFwPerformace.uEncodingHwTime;
        pstFwSum->uPackagingHwTime += stFwPerformace.uPackagingHwTime;
        pstFwSum->uEncPacketTotalTime += stFwPerformace.uEncPacketTotalTime;
        pstFwSum->uTotalTime += stFwPerformace.uTotalTime;
        pstFwSum->uTimeEncStartToPackStart += stFwPerformace.uTimeEncStartToPackStart;
    }

    CamOsGetMonotonicTime(&stTimer);
    for (i = 0; i < 2; i++)
    {
        pstDoneStart->u32TotalFrame[i]++;
        u64TimerDiff = DrvVcodecTimespecDiffNs(&pstDoneStart->start[i], &stTimer);
        if (u64TimerDiff > u64DiffNs[i] && pstDoneStart->u32TotalFrame[i])
        {
            pstDoneStart->start[i]     = stTimer;
            pstDoneStart->u32AvTime[i] = CamOsMathDivU64(pstDoneStart->u64TotalTime[i],
                                                         pstDoneStart->u32TotalFrame[i] * 10000, &g_u64Remainder);
            pstDoneStart->u64TotalTime[i]  = 0;
            pstDoneStart->u32TotalFrame[i] = 0;
        }
    }

    CamOsGetMonotonicTime(&stTimer);
    for (i = 0; i < 2; i++)
    {
        VcodecCtxStatic_t     *pstRcStat = &pstCtx->stRcStat[i];
        VcodecFWPerformance_t *pstFwAvg  = &pstCtx->stFwPfStat[5 + i * 2];
        VcodecFWPerformance_t *pstFwSum  = &pstCtx->stFwPfStat[6 + i * 2];

        u64TimerDiff = DrvVcodecTimespecDiffNs(&pstRcStat->stRcCalcStart, &stTimer);
        if (u64TimerDiff > u64DiffNs[i] && pstRcStat->u32TotalFrame)
        {
            pstRcStat->stRcCalcStart = stTimer;
            pstRcStat->u32Kbps =
                CamOsMathDivU64(pstRcStat->u64TotalByte * 8000000000ULL, u64TimerDiff << 10, &g_u64Remainder);
            pstRcStat->u64TotalByte = 0;
            pstRcStat->u32DropFps =
                CamOsMathDivU64(pstRcStat->u32TotalDropFrame * 100000000000ULL, u64TimerDiff, &g_u64Remainder);
            pstRcStat->u32FpsX100 =
                CamOsMathDivU64(pstRcStat->u32TotalFrame * 100000000000ULL, u64TimerDiff, &g_u64Remainder);
            pstRcStat->u32AvTimeMs =
                CamOsMathDivU64(pstRcStat->u64TotalTime, pstRcStat->u32TotalFrame * 10000, &g_u64Remainder);
            pstRcStat->u32AvFireTimeMs =
                CamOsMathDivU64(pstRcStat->u64TotalFireTime, pstRcStat->u32TotalFrame * 10000, &g_u64Remainder);
            pstRcStat->u32AvIsrTimeMs =
                CamOsMathDivU64(pstRcStat->u64TotalIsrTime, pstRcStat->u32TotalFrame * 10000, &g_u64Remainder);
            pstRcStat->u32AvDoneTime =
                CamOsMathDivU64(pstRcStat->u64TotalDoneTime, pstRcStat->u32TotalFrame * 10000, &g_u64Remainder);
            pstRcStat->u64AvIsrDoneTime =
                CamOsMathDivU64(pstRcStat->u64TotalIsrDoneTime, pstRcStat->u32TotalFrame * 10000, &g_u64Remainder);
            pstRcStat->u64AvDoneStartTime = pstDoneStart->u32AvTime[i];

            if (pstRcStat->u64TotalIFrame)
            {
                pstRcStat->u32AvIIsrTimeMs = CamOsMathDivU64(pstRcStat->u64TotalIIsrDoneTime,
                                                             pstRcStat->u64TotalIFrame * 10000, &g_u64Remainder);
                pstRcStat->u64TotalIFrame       = 0;
                pstRcStat->u64TotalIIsrDoneTime = 0;
            }
            if (pstRcStat->u64TotalPFrame)
                pstRcStat->u32AvPIsrTimeMs = CamOsMathDivU64(pstRcStat->u64TotalPIsrDoneTime,
                                                             pstRcStat->u64TotalPFrame * 10000, &g_u64Remainder);

            if (i == 0 && pstCtx->eInputCompressMode == 2)
            {
                uint64 u64IfcCnt = pstCtx->stRcStat[0].u32TotalFrame + pstCtx->stRcStat[0].u32TotalDropFrame;

                for (j = 0; j < 2; j++)
                {
                    pstCtx->u32IfcSize[1][j] = pstCtx->u32IfcSize[2][j] / u64IfcCnt;
                    pstCtx->u32IfcSize[2][j] = 0;
                }
            }

            pstFwAvg->uSeekTime                = pstFwSum->uSeekTime / pstRcStat->u32TotalFrame;
            pstFwAvg->uEncodingTime            = pstFwSum->uEncodingTime / pstRcStat->u32TotalFrame;
            pstFwAvg->uPackagingTime           = pstFwSum->uPackagingTime / pstRcStat->u32TotalFrame;
            pstFwAvg->uEncodingHwTime          = pstFwSum->uEncodingHwTime / pstRcStat->u32TotalFrame;
            pstFwAvg->uPackagingHwTime         = pstFwSum->uPackagingHwTime / pstRcStat->u32TotalFrame;
            pstFwAvg->uEncPacketTotalTime      = pstFwSum->uEncPacketTotalTime / pstRcStat->u32TotalFrame;
            pstFwAvg->uTotalTime               = pstFwSum->uTotalTime / pstRcStat->u32TotalFrame;
            pstFwAvg->uTimeEncStartToPackStart = pstFwSum->uTimeEncStartToPackStart / pstRcStat->u32TotalFrame;
            pstFwSum->uSeekTime                = 0;
            pstFwSum->uEncodingTime            = 0;
            pstFwSum->uPackagingTime           = 0;
            pstFwSum->uEncodingHwTime          = 0;
            pstFwSum->uPackagingHwTime         = 0;
            pstFwSum->uEncPacketTotalTime      = 0;
            pstFwSum->uTotalTime               = 0;
            pstFwSum->uTimeEncStartToPackStart = 0;

            pstRcStat->u32TotalFrame       = 0;
            pstRcStat->u64TotalTime        = 0;
            pstRcStat->u64TotalFireTime    = 0;
            pstRcStat->u64TotalIsrTime     = 0;
            pstRcStat->u64TotalDoneTime    = 0;
            pstRcStat->u64TotalIsrDoneTime = 0;
            pstRcStat->u64TotalPFrame      = 0;
            pstRcStat->u64TotalPIsrDoneTime = 0;
            pstRcStat->u32TotalDropFrame   = 0;
        }
    }

    CamOsGetMonotonicTime(&stTimer);
    for (i = 2; i < 4; i++)
    {
        VcodecCtxStatic_t *pstRcStat = &pstCtx->stRcStat[i];

        u64TimerDiff = DrvVcodecTimespecDiffNs(&pstRcStat->stRcCalcStart, &stTimer);
        if (u64TimerDiff > u64DiffNs[i])
        {
            pstRcStat->stRcCalcStart = stTimer;
            pstRcStat->u32Kbps =
                CamOsMathDivU64(pstRcStat->u64TotalByte * 8000000000ULL, u64TimerDiff << 10, &g_u64Remainder);
            pstRcStat->u64TotalByte = 0;
            pstRcStat->u32DropFps =
                CamOsMathDivU64(pstRcStat->u32TotalDropFrame * 100000000000ULL, u64TimerDiff, &g_u64Remainder);
            pstRcStat->u32FpsX100 =
                CamOsMathDivU64(pstRcStat->u32TotalFrame * 100000000000ULL, u64TimerDiff, &g_u64Remainder);
            pstRcStat->u32TotalFrame     = 0;
            pstRcStat->u32TotalDropFrame = 0;
        }
    }

    if (pstEncRet->stFrameInfo.eRefType == E_MHAL_VENC_REF_TYPE_BASE_IDR)
    {
        pstCtx->stRcStat[4].u64GoByte    = pstCtx->stRcStat[4].u64TotalByte - pstCtx->u32EncSize;
        pstCtx->stRcStat[4].u64TotalByte = pstCtx->u32EncSize;
    }

    CamOsGetMonotonicTime(&pstVencStat->stUtilizationEnd);
}

MS_S32 MHAL_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet)
{
    MhalVencCtx        *pstCtx       = pstInstHandle;
    uint32              u32DevId     = pstCtx->pDevHandle->pstVencDev->u32DevId;
    ENC_QUERY_WRPTR_SEL eEncWrPtrSel = GET_ENC_PIC_DONE_WRPTR;
    EncOutputInfo       stEncOutputInfo;
    CamOsTimespec_t     stTimerStart;
    EncSADInfo         *pstSadInfo;
    MHAL_ErrCode_e      eError = 0;
    int32               s32Area;
    int32               s32Cnt;
    int32               i;

    if (u32DevId != 0)
    {
        VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 8973, u32DevId);
        return E_MHAL_ERR_INVALID_DEVID;
    }

    CamOsGetMonotonicTime(&stTimerStart);

    if (pstCtx == NULL)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 8981);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCtx->pHandle == NULL || pstCtx->pDevHandle == NULL || pstCtx->pDevHandle->pstVencDev == NULL)
    {
        VEN_ERR("[%s %d] ERR handle\n", __FUNCTION__, 8987);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCtx->state < 6)
    {
        VEN_ERR("[%s %d] Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__, 8992, pstCtx->state);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    if (pstCtx->eStatus <= 0)
    {
        VEN_ERR("%s:%d Error eStatus=%d,%d ctx=%d,dev=%d.\n", __FUNCTION__, 8997, pstCtx->eStatus, pstCtx->state,
                pstCtx->u8CtxId, u32DevId);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    pstCtx->u32DoneinCnt++;
    DrvVcodecVpuApiEncGiveCommand(pstCtx->pHandle, ENC_WRPTR_SEL, &eEncWrPtrSel);
    pstCtx->u32DonemidCnt++;
    memset(&stEncOutputInfo, 0, sizeof(EncOutputInfo));
    stEncOutputInfo.result = DrvVcodecVpuApiEncGetOutputInfo(pstCtx->pHandle, &stEncOutputInfo);
    pstCtx->u32DoneCnt++;

    if (stEncOutputInfo.result == RETCODE_REPORT_NOT_READY)
    {
        VEN_ERR("[%s %d] RETCODE_REPORT_NOT_READY\n", __FUNCTION__, 9013);
        eError = E_MHAL_ERR_EXIST;
    }
    else if (stEncOutputInfo.result == RETCODE_VLC_BUF_FULL)
    {
        VEN_ERR("[%s %d] VLC BUFFER FULL!!!\n", __FUNCTION__, 9018);
        eError = E_MHAL_ERR_EXIST;
    }
    else if (stEncOutputInfo.result != RETCODE_SUCCESS)
    {
        VEN_ERR("[%s %d] Failed to encode error[%d] = %d, %x. VPU_SW Reset\n", __FUNCTION__, 9024, pstCtx->u8CtxId,
                stEncOutputInfo.result, stEncOutputInfo.errorReason);
        if (stEncOutputInfo.errorReason == 0x700)
            pstEncRet->eStatus = E_MHAL_VENC_Result_Requset_I;
        else
            eError = E_MHAL_ERR_EXIST;
    }
    else
    {
        pstCtx->hostEncConfig.iUsrCnt  = 0;
        pstCtx->hostEncConfig.iUsrSize = 0;
    }

    if (stEncOutputInfo.result != RETCODE_SUCCESS)
    {
        pstCtx->eStatus = 0;
        return eError;
    }

    if ((stEncOutputInfo.warnInfo & 0x800000) || (stEncOutputInfo.warnInfo >= 1 && stEncOutputInfo.warnInfo <= 4))
    {
        pstEncRet->eStatus = E_MHAL_VENC_Result_INPUT_RING_OVERFLOW;
        VEN_MSG("In-RingOF %x id:%d sts:%d enc:%dms\n", stEncOutputInfo.warnInfo, pstCtx->u8CtxId,
                stEncOutputInfo.eOverflowStatus,
                VENC_TICK_TO_US(stEncOutputInfo.encProcessingEndTick - stEncOutputInfo.encProcessingStartTick,
                                pstCtx->cyclePerTick, pstCtx->pDevHandle->pstVencDev->clkRate[1])
                    / 1000);
        if ((stEncOutputInfo.warnInfo & 0x800000) && pstCtx->eInputCompressMode == 2)
        {
            s32Area = pstCtx->pOpenInfo->picWidth * pstCtx->pOpenInfo->picHeight / 100;
            VEN_MSG("SZ:%d-%d CR:%d-%d\n", pstCtx->pShmInstInfo->u32PayloadSize[0][0],
                    pstCtx->pShmInstInfo->u32PayloadSize[0][1], pstCtx->pShmInstInfo->u32PayloadSize[0][0] / s32Area,
                    pstCtx->pShmInstInfo->u32PayloadSize[0][1] / s32Area / 2);
        }
    }
    else
    {
        if (stEncOutputInfo.warnInfo == 5)
            VEN_MSG("vpe may not start but venc start\n");
        if (stEncOutputInfo.warnInfo & 0x200000)
            VEN_MSG("venc wait cmdq done timeout\n");
        pstEncRet->eStatus = E_MHAL_VENC_Result_DEFAULT;
    }

    if (stEncOutputInfo.dropCnt)
    {
        VEN_MSG("%d:drop:%d enc:%dms\n", pstCtx->u8CtxId, stEncOutputInfo.dropCnt,
                VENC_TICK_TO_US(stEncOutputInfo.encProcessingEndTick - stEncOutputInfo.encProcessingStartTick,
                                pstCtx->cyclePerTick, pstCtx->pDevHandle->pstVencDev->clkRate[1])
                    / 1000);
        if (pstCtx->eInputCompressMode == 2)
        {
            s32Cnt  = (stEncOutputInfo.dropCnt >= 3) ? 3 : stEncOutputInfo.dropCnt;
            s32Area = pstCtx->pOpenInfo->picWidth * pstCtx->pOpenInfo->picHeight / 100;
            for (i = 0; i <= s32Cnt; i++)
                VEN_MSG("sz:%d-%d cr:%d-%d\n", pstCtx->pShmInstInfo->u32PayloadSize[i][0],
                        pstCtx->pShmInstInfo->u32PayloadSize[i][1],
                        pstCtx->pShmInstInfo->u32PayloadSize[i][0] / s32Area,
                        pstCtx->pShmInstInfo->u32PayloadSize[i][1] / s32Area / 2);
        }
    }

    memset(pstEncRet->stFrameInfo.u16SadResult, 0, sizeof(pstEncRet->stFrameInfo.u16SadResult));
    pstSadInfo = &pstCtx->stEncOpsPara.stSadInfo;
    if (pstCtx->enCtxErrState == CODEC_ERR_ENC)
    {
        pstEncRet->phyOutputBuf         = 0;
        pstEncRet->u32OutputBufUsed     = 0;
        pstEncRet->stFrameInfo.eRefType = E_MHAL_VENC_REF_TYPE_MAX;
        pstEncRet->eStatus              = E_MHAL_VENC_Result_Requset_I;
        pstCtx->enCtxErrState           = CODEC_ERR_NONE;
    }
    else
    {
        pstEncRet->stFrameInfo.u64Sse =
            ((uint64)stEncOutputInfo.picDistortionHigh << 32) + stEncOutputInfo.picDistortionLow;
        pstEncRet->stFrameInfo.pDumpInfo     = NULL;
        pstEncRet->stFrameInfo.u32IntraCount = stEncOutputInfo.numOfIntra;
        pstEncRet->stFrameInfo.u32InterCount = stEncOutputInfo.numOfMerge + stEncOutputInfo.numOfSkipBlock;
        pstEncRet->stFrameInfo.u32SkipCount  = stEncOutputInfo.numOfSkipBlock;
        pstEncRet->stFrameInfo.u32MergeCount = stEncOutputInfo.numOfMerge;
        pstEncRet->stFrameInfo.u8PicQp       = stEncOutputInfo.avgCtuQp;
        pstEncRet->stFrameInfo.s32Poc        = stEncOutputInfo.encPicPoc;
        pstEncRet->stFrameInfo.u32DropCnt    = stEncOutputInfo.dropCnt;
        pstEncRet->stFrameInfo.u8SclFrmIdx   = stEncOutputInfo.u8SclFrmIdx;
        if (pstCtx->encParam.u8OutputEs)
        {
            pstEncRet->phyOutputBuf         = stEncOutputInfo.rdPtr;
            pstEncRet->u32OutputBufUsed     = stEncOutputInfo.bitstreamSize;
            pstEncRet->stFrameInfo.eRefType = _VencWrapperCalcRefType(pstCtx, stEncOutputInfo.picType, 1);
        }
        else
        {
            pstEncRet->phyOutputBuf         = 0;
            pstEncRet->u32OutputBufUsed     = 0;
            pstEncRet->stFrameInfo.eRefType = E_MHAL_VENC_REF_TYPE_MAX;
        }
        if (pstSadInfo->u8SADEnable)
        {
            uint16 *pu16SadResult = pstSadInfo->stSadResultBuf.pVirtualAddress;

            if (pstCtx->pFlushCacheCb)
                pstCtx->pFlushCacheCb(pu16SadResult, pstSadInfo->stSadResultBuf.u32Size);
            else
                CamOsMemFlush(pu16SadResult, pstSadInfo->stSadResultBuf.u32Size);
            for (i = 0; i < 16; i++)
                pstEncRet->stFrameInfo.u16SadResult[i] = pu16SadResult[i] * 100 / pstSadInfo->u32MaxSadBlockCnt;
        }
    }

    pstCtx->eStatus = 0;
    pstCtx->u32DoneoutCnt++;
    pstCtx->u32EncCnt++;
    pstCtx->eRefType   = stEncOutputInfo.picType;
    pstCtx->u32EncSize = stEncOutputInfo.bitstreamSize;
    pstCtx->u8Qp       = stEncOutputInfo.avgCtuQp;
    if (pstSadInfo->u8SADEnable)
        _VencWrapperCalculateSadInfo(&pstCtx->hostEncConfig, pstSadInfo->stSadResultBuf.pVirtualAddress,
                                     pstSadInfo->u32MaxSadBlockCnt);
    _VencWrapperEncodeFrameDoneDebug(pstCtx, pstEncRet, &stEncOutputInfo, &stTimerStart);

    return eError;
}

MS_S32 MHAL_VENC_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InternalBuf_t *pstParam)
{
    pstParam->u32IntrAlBufSize  = 0;
    pstParam->u32IntrRefBufSize = 0;
    pstParam->stMfcodec.u32Size = 0;
    pstParam->u32RefBufNum      = 0;

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam)
{
    return 0;
}

MS_S32 MHAL_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    MhalCodecDev  *pstMhalCodecDev = pstDevHandle;
    MhalVencCtx   *pstCtx          = NULL;
    codec3_info_t *pstCodec3Device;
    codec_status_e eStatus;
    int32          i;

    if (pstMhalCodecDev == NULL)
    {
        VEN_ERR("[%s %d] ERR dev\n", __FUNCTION__, 9200);
        return E_MHAL_ERR_NULL_PTR;
    }

    for (i = 0; i < 64; i++)
    {
        pstCtx = pstMhalCodecDev->pCtx[i];
        if (pstCtx && (pstCtx->eStatus == 4 || pstCtx->eStatus == 6))
            break;
    }
    if (i == 64)
    {
        VEN_ERR("[%s %d] no chn buf full\n", __FUNCTION__, 9215);
        return E_MHAL_ERR_NOT_PERM;
    }

    if (pstCtx->state < 6)
    {
        VEN_ERR("%s:%d Error eStatus=%d,%d ctx=%d,dev=%d.\n", __FUNCTION__, 9220, pstCtx->eStatus, pstCtx->state,
                pstCtx->u8CtxId, pstCtx->pHandle->coreIdx);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstCtx->pHandle->coreIdx);
    if (!VENC_CHECK_MIU_ADDR(pstCodec3Device, pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize))
    {
        VEN_ERR("addr offset over limit %s %d Name:AddOutput Buf, base 0x%px, addr 0x%px\n", __FUNCTION__, 9227,
                pstCodec3Device->u64RegAddrBase, pstAddOutBuf->phyOutBuff);
        return E_MHAL_ERR_BADADDR;
    }

    eStatus         = pstCtx->eStatus;
    pstCtx->eStatus = 1;
    if (DrvVcodecVpuApiEncUpdateNewBitstreamBuffer(pstCtx->pHandle, pstAddOutBuf->phyOutBuff,
                                                   pstAddOutBuf->u32OutBuffSize)
        != RETCODE_SUCCESS)
    {
        VEN_ERR("[%s %d] update bitstream buffer fail\n", __FUNCTION__, 9236);
        pstCtx->eStatus = eStatus;
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pstCtx->encParam.picStreamBufferAddr = pstAddOutBuf->phyOutBuff;
    pstCtx->encParam.picStreamBufferSize = pstAddOutBuf->u32OutBuffSize;

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    MhalVencCtx *pstCtx = pstInstHandle;

    if (pstCtx == NULL || pstCtx->pHandle == NULL)
        return E_MHAL_ERR_NULL_PTR;

    pstCtx->u32CancelCnt++;

    return 0;
}

MS_S32 MHAL_VENC_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *penStatus)
{
    MhalVencCtx *pstCtx = pstInstHandle;

    if (pstCtx == NULL)
    {
        VEN_ERR("[%s %d] ERR inst\n", __FUNCTION__, 9283);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pstCtx->pHandle == NULL)
    {
        VEN_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 9289);
        return E_MHAL_ERR_NULL_PTR;
    }

    switch (pstCtx->eStatus)
    {
        case 1:
        case 4:
            *penStatus = E_MHAL_VENC_TASK_BUSY;
            break;
        case 2:
            *penStatus = E_MHAL_VENC_TASK_DONE;
            break;
        case 3:
            *penStatus = E_MHAL_VENC_TASK_HW_TIMEOUT;
            break;
        default:
            *penStatus = E_MHAL_VENC_TASK_IDLE;
            break;
    }

    return 0;
}
