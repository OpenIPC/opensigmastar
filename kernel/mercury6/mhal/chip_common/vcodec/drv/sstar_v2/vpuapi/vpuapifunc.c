#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "../misc/mhal_venc_debug.h"

#define MAX_NUM_INSTANCE            32
#define MAX_NUM_VPU_CORE            1

#define PRODUCT_ID_512              2
#define PRODUCT_ID_515              4
#define PRODUCT_ID_525              5
#define PRODUCT_ID_521              6
#define PRODUCT_ID_511              7

#define W_HEVC_DEC                  0x00
#define W_HEVC_ENC                  0x01
#define W_AVC_DEC                   0x02
#define W_AVC_ENC                   0x03
#define AVC_ENC                     0x08
#define MP4_ENC                     0x0B
#define W_VP9_DEC                   0x16
#define W_AVS2_DEC                  0x18
#define W_SVAC_DEC                  0x20
#define W_SVAC_ENC                  0x21

#define HEVC_PROFILE_MAIN           1
#define HEVC_PROFILE_MAIN10         2
#define VP9_PROFILE_2               2
#define AVS2_PROFILE_MAIN10         0x22
#define SVAC_PROFILE_BASE           0x11

#define FF_FRAME                    1
#define FF_FIELD                    2

#define VPU_ALIGN4(_x)              (((_x)+0x03)&~0x03)
#define VPU_ALIGN16(_x)             (((_x)+0x0f)&~0x0f)
#define VPU_ALIGN32(_x)             (((_x)+0x1f)&~0x1f)
#define VPU_ALIGN64(_x)             (((_x)+0x3f)&~0x3f)
#define VPU_ALIGN128(_x)            (((_x)+0x7f)&~0x7f)

#define VEN_LOG_ERR(fmt, args...) \
    do { \
        if (ven_log_filters[ven_log_tag].log_level >= 0) \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_RETURN_ERR(line, err) \
    do { \
        VEN_LOG_ERR("[%s:%u] RETURN ERR\n", __FUNCTION__, line); \
        return err; \
    } while (0)

#define VEN_MEM_CALLOC(ptr, size) \
    do { \
        ven_mem_allc_release_cnt++; \
        ptr = CamOsMemCalloc(1, size); \
        if (ptr) \
            memset(ptr, 0, size); \
    } while (0)

#define VEN_MEM_FREE(ptr) \
    do { \
        CamOsMemRelease(ptr); \
        ven_mem_allc_release_cnt--; \
        ptr = NULL; \
    } while (0)

RetType InitInstPoolForCodec(uint32 coreIdx);
RetType AllocateCodecInfo(CodecInst *pInst);
RetType GetInstOfCodec(uint32 coreIdx, CodecInst **ppInst);
void FreeCodecInstance(CodecInst *pInst);
RetType CheckInstanceValidity(CodecInst *pInst);
RetType CheckDecOpenInfo(DecOpenInfo *pOpenInfo);
RetType CalcEncCropInfo(CodecInst *instance, EncWaveParam *param, int rotMode, int srcWidth, int srcHeight);
int DecBitstreamBufEmpty(DecInfo *pDecoderInfomation);
inline void DecSetHostParaAddr(uint32 coreIdx, PhyAddr baseAddr, PhyAddr paraBuffer);
RetType CheckCodecInstanceEffective(EncHandle handle);
RetType CheckEncParam(EncHandle handle, EncParam *param);
void EncSetHostParaAddr(uint32 coreIdx, PhyAddr baseAddr, PhyAddr paraAddr);
RetType LockDispFlag(uint32 coreIdx);
RetType UnlockDispFlag(uint32 coreIdx);
RetType LockCore(uint32 coreIdx);
RetType UnlockCore(uint32 coreIdx);
void PendInstance(uint32 coreIdx, CodecInst *inst);
void UnpendInstance(uint32 coreIdx);
CodecInst *GetPendedInstance(uint32 coreIdx);
int GetPendedInstanceIndex(uint32 coreIdx);
RetType UpdateFrameBufferAddr(TiledMapType mapType, FrameBuffer_t *fbArr, uint32 numOfFrameBuffers, uint32 sizeLuma, uint32 sizeChroma, int32 reserveBuf);
int32 ConfigSecAXIWave(uint32 coreIdx, int32 codecMode, IMIBufferInfo *sa, uint32 width, uint32 height, uint32 profile, uint32 levelIdc, uint8 bCheck);
int TiledMapTypeSet(uint32 coreIdx, TiledMapConfig *pMapCfg, int mapType, int stride, int interleave, DramCfg *pDramCfg);
int32 CalcStride(uint32 width, uint32 height, FormatFrmBuffer format, uint32 cbcrInterleave, TiledMapType mapType, uint32 isVP9);
int32 CalcLumaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg);
int32 CalcChromaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VPUFUN;

RetType InitInstPoolForCodec(uint32 coreIdx)
{
    int i;
    CodecInst *pInst;
    vpu_instance_pool_t *vpu_inst_pool;

    vpu_inst_pool = codec3_get_instance_pool(coreIdx);
    if (!vpu_inst_pool)
        return RETCODE_INSUFFICIENT_RESOURCE;

    if (vpu_inst_pool->instance_pool_inited == 0)
    {
        for (i = 0; i < MAX_NUM_INSTANCE; i++)
        {
            pInst = (CodecInst *)vpu_inst_pool->codecInstPool[i];
            pInst->instIndex = i;
            pInst->inUse = 0;
        }
        vpu_inst_pool->instance_pool_inited = 1;
    }
    return RETCODE_SUCCESS;
}

RetType AllocateCodecInfo(CodecInst *pInst)
{
    uint32 u32HandleSize;

    u32HandleSize = sizeof(DecInfo);
    VEN_MEM_CALLOC(pInst->CodecInfo, u32HandleSize);
    if (pInst->CodecInfo == NULL)
    {
        VEN_LOG_ERR("%s:%d handleSize=%u pInst->CodecInfo is null.\n", __FUNCTION__, 51, u32HandleSize);
        return RETCODE_INSUFFICIENT_RESOURCE;
    }
    memset(pInst->CodecInfo, 0x00, u32HandleSize);

    return RETCODE_SUCCESS;
}

RetType GetInstOfCodec(uint32 coreIdx, CodecInst **ppInst)
{
    int i;
    CodecInst *pInst = 0;
    vpu_instance_pool_t *vpu_inst_pool;

    vpu_inst_pool = codec3_get_instance_pool(coreIdx);
    if (!vpu_inst_pool)
        return RETCODE_INSUFFICIENT_RESOURCE;

    for (i = 0; i < MAX_NUM_INSTANCE; i++)
    {
        pInst = (CodecInst *)vpu_inst_pool->codecInstPool[i];

        if (!pInst)
        {
            return RETCODE_FAILURE;
        }

        if (!pInst->inUse)
        {
            break;
        }
    }

    if (i == MAX_NUM_INSTANCE)
    {
        *ppInst = 0;
        return RETCODE_FAILURE;
    }

    pInst->inUse = 1;
    pInst->coreIdx = coreIdx;
    pInst->codecMode = -1;
    pInst->codecModeAux = -1;
    pInst->logEnFlag = 0;
    pInst->isDecoder = 1;
    pInst->productId = ProductVpuGetId(coreIdx);
    memset((void *)&pInst->CodecInfo, 0x00, sizeof(pInst->CodecInfo));

    *ppInst = pInst;

    if (codec3_open_instance(pInst->coreIdx, pInst->instIndex) < 0)
    {
        return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

void FreeCodecInstance(CodecInst *pInst)
{
    pInst->codecMode = -1;
    pInst->codecModeAux = -1;

    codec3_close_instance(pInst->coreIdx, pInst->instIndex);

    VEN_MEM_FREE(pInst->CodecInfo);
    pInst->inUse = 0;
}

RetType CheckInstanceValidity(CodecInst *pInst)
{
    int i;
    vpu_instance_pool_t *vpu_inst_pool;

    vpu_inst_pool = codec3_get_instance_pool(pInst->coreIdx);
    if (!vpu_inst_pool)
        return RETCODE_INSUFFICIENT_RESOURCE;

    for (i = 0; i < MAX_NUM_INSTANCE; i++)
    {
        if ((CodecInst *)vpu_inst_pool->codecInstPool[i] == pInst)
            return RETCODE_SUCCESS;
    }

    return RETCODE_INVALID_HANDLE;
}

RetType CheckDecOpenInfo(DecOpenInfo *pOpenInfo)
{
    if (pOpenInfo == 0)
    {
        VEN_RETURN_ERR(140, RETCODE_UNKNOW_PARAM);
    }
    if (pOpenInfo->bitstreamBuffer % 8)
    {
        VEN_RETURN_ERR(143, RETCODE_UNKNOW_PARAM);
    }

    if (pOpenInfo->bitstreamBufferSize % 1024 ||
        pOpenInfo->bitstreamBufferSize < 1024 ||
        pOpenInfo->bitstreamBufferSize > (256 * 1024 * 1024 - 1))
    {
        VEN_RETURN_ERR(149, RETCODE_UNKNOW_PARAM);
    }

    if (pOpenInfo->bitstreamFormat != STD_AVC
        && pOpenInfo->bitstreamFormat != STD_MPEG4
        && pOpenInfo->bitstreamFormat != STD_AVS
        && pOpenInfo->bitstreamFormat != STD_HEVC
        && pOpenInfo->bitstreamFormat != STD_VP9
        && pOpenInfo->bitstreamFormat != STD_AVS2)
    {
        VEN_RETURN_ERR(159, RETCODE_UNKNOW_PARAM);
    }

    if (pOpenInfo->mp4DeblkEnable == 1 && !(pOpenInfo->bitstreamFormat == STD_MPEG4 || pOpenInfo->bitstreamFormat == STD_MPEG2 || pOpenInfo->bitstreamFormat == STD_DIV3))
    {
        VEN_RETURN_ERR(163, RETCODE_UNKNOW_PARAM);
    }
    if (pOpenInfo->wtlEnFlag && pOpenInfo->tiled2LineEnFlag)
    {
        VEN_RETURN_ERR(166, RETCODE_UNKNOW_PARAM);
    }
    if (pOpenInfo->wtlEnFlag)
    {
        if (pOpenInfo->wtlMode != FF_FRAME && pOpenInfo->wtlMode != FF_FIELD)
        {
            VEN_RETURN_ERR(170, RETCODE_UNKNOW_PARAM);
        }
    }

    if (pOpenInfo->coreIdx > MAX_NUM_VPU_CORE)
    {
        VEN_RETURN_ERR(175, RETCODE_UNKNOW_PARAM);
    }

    return RETCODE_SUCCESS;
}

RetType CalcEncCropInfo(CodecInst *instance, EncWaveParam *param, int rotMode, int srcWidth, int srcHeight)
{
    int alignedWidth, alignedHeight, pad_right, pad_bot;
    int crop_right, crop_left, crop_top, crop_bot;
    int prp_mode = rotMode >> 1;

    if (instance->codecMode == W_AVC_ENC)
    {
        alignedWidth = (srcWidth + 15) & ~15;
        alignedHeight = (srcHeight + 15) & ~15;
    }
    else
    {
        alignedWidth = (srcWidth + 31) & ~31;
        alignedHeight = (srcHeight + 31) & ~31;
    }

    pad_right = alignedWidth - srcWidth;
    pad_bot = alignedHeight - srcHeight;

    if (param->confWinRight > 0)
        crop_right = param->confWinRight + pad_right;
    else
        crop_right = pad_right;

    if (param->confWinBot > 0)
        crop_bot = param->confWinBot + pad_bot;
    else
        crop_bot = pad_bot;

    crop_top = param->confWinTop;
    crop_left = param->confWinLeft;

    param->confWinTop = crop_top;
    param->confWinLeft = crop_left;
    param->confWinBot = crop_bot;
    param->confWinRight = crop_right;

    if (prp_mode == 1 || prp_mode == 15)
    {
        param->confWinTop = crop_right;
        param->confWinLeft = crop_top;
        param->confWinBot = crop_left;
        param->confWinRight = crop_bot;
    }
    else if (prp_mode == 2 || prp_mode == 12)
    {
        param->confWinTop = crop_bot;
        param->confWinLeft = crop_right;
        param->confWinBot = crop_top;
        param->confWinRight = crop_left;
    }
    else if (prp_mode == 3 || prp_mode == 13)
    {
        param->confWinTop = crop_left;
        param->confWinLeft = crop_bot;
        param->confWinBot = crop_right;
        param->confWinRight = crop_top;
    }
    else if (prp_mode == 4 || prp_mode == 10)
    {
        param->confWinTop = crop_bot;
        param->confWinBot = crop_top;
    }
    else if (prp_mode == 8 || prp_mode == 6)
    {
        param->confWinLeft = crop_right;
        param->confWinRight = crop_left;
    }
    else if (prp_mode == 5 || prp_mode == 11)
    {
        param->confWinTop = crop_left;
        param->confWinLeft = crop_top;
        param->confWinBot = crop_right;
        param->confWinRight = crop_bot;
    }
    else if (prp_mode == 7 || prp_mode == 9)
    {
        param->confWinTop = crop_right;
        param->confWinLeft = crop_bot;
        param->confWinBot = crop_left;
        param->confWinRight = crop_top;
    }

    return RETCODE_SUCCESS;
}

int DecBitstreamBufEmpty(DecInfo *pDecoderInfomation)
{
    return (pDecoderInfomation->streamReadAddr == pDecoderInfomation->streamWriteAddr);
}

inline void DecSetHostParaAddr(uint32 coreIdx, PhyAddr baseAddr, PhyAddr paraBuffer)
{
}

RetType CheckCodecInstanceEffective(EncHandle handle)
{
    CodecInst *pInst;
    RetType ret;

    pInst = handle;
    if (handle == NULL)
        return RETCODE_INVALID_HANDLE;

    ret = CheckInstanceValidity(pInst);
    if (ret != RETCODE_SUCCESS)
        return RETCODE_INVALID_HANDLE;

    if (!pInst->inUse)
        return RETCODE_INVALID_HANDLE;

    if (pInst->codecMode != MP4_ENC &&
        pInst->codecMode != AVC_ENC &&
        pInst->codecMode != W_HEVC_ENC &&
        pInst->codecMode != W_SVAC_ENC &&
        pInst->codecMode != W_AVC_ENC &&
        pInst->codecMode != W_HEVC_DEC &&
        pInst->codecMode != W_AVC_DEC)
    {
        VEN_LOG_ERR("%s:%d pInst->codecMode=0x%x not support.\n", __FUNCTION__, 306, pInst->codecMode);
        return RETCODE_INVALID_HANDLE;
    }

    return RETCODE_SUCCESS;
}

RetType CheckEncParam(EncHandle handle, EncParam *param)
{
    CodecInst *pInst;
    EncInfo *pEncInfo;

    pInst = handle;
    pEncInfo = &pInst->CodecInfo->encInfo;

    if (param == 0)
    {
        VEN_RETURN_ERR(321, RETCODE_UNKNOW_PARAM);
    }

    if (param->skipPicture != 0 && param->skipPicture != 1)
    {
        VEN_RETURN_ERR(325, RETCODE_UNKNOW_PARAM);
    }

    if (param->skipPicture == 0)
    {
        if (param->sourceFrame == 0)
        {
            return RETCODE_INVALID_FRAME_BUFFER;
        }
        if (param->forceIPicture != 0 && param->forceIPicture != 1)
        {
            VEN_RETURN_ERR(332, RETCODE_UNKNOW_PARAM);
        }
    }

    if (pEncInfo->openInfo->bitRate == 0)
    {
        if (pInst->codecMode == MP4_ENC)
        {
            if (param->quantParam < 1 || param->quantParam > 31)
            {
                VEN_RETURN_ERR(338, RETCODE_UNKNOW_PARAM);
            }
        }
        else if (pInst->codecMode == W_HEVC_ENC || pInst->codecMode == W_SVAC_ENC)
        {
            if (param->forcePicQpEnable == 1)
            {
                if (param->forcePicQpI < 0 || param->forcePicQpI > 63)
                {
                    VEN_RETURN_ERR(344, RETCODE_UNKNOW_PARAM);
                }

                if (param->forcePicQpP < 0 || param->forcePicQpP > 63)
                {
                    VEN_RETURN_ERR(347, RETCODE_UNKNOW_PARAM);
                }

                if (param->forcePicQpB < 0 || param->forcePicQpB > 63)
                {
                    VEN_RETURN_ERR(350, RETCODE_UNKNOW_PARAM);
                }
            }
        }
        else
        {
            if (param->quantParam < 0 || param->quantParam > 51)
            {
                VEN_RETURN_ERR(355, RETCODE_UNKNOW_PARAM);
            }
        }
    }

    if (param->picStreamBufferAddr % 16 || param->picStreamBufferSize % 16 || param->picStreamBufferSize == 0)
    {
        VEN_RETURN_ERR(360, RETCODE_UNKNOW_PARAM);
    }

    return RETCODE_SUCCESS;
}

void EncSetHostParaAddr(uint32 coreIdx, PhyAddr baseAddr, PhyAddr paraAddr)
{
}

RetType LockDispFlag(uint32 coreIdx)
{
    if (codec3_disp_lock(coreIdx) != 0)
        return RETCODE_FAILURE;
    return RETCODE_SUCCESS;
}

RetType UnlockDispFlag(uint32 coreIdx)
{
    codec3_disp_unlock(coreIdx);
    return RETCODE_SUCCESS;
}

RetType LockCore(uint32 coreIdx)
{
    if (codec3_lock(coreIdx) != 0)
        return RETCODE_FAILURE;
    return RETCODE_SUCCESS;
}

RetType UnlockCore(uint32 coreIdx)
{
    codec3_unlock(coreIdx);
    return RETCODE_SUCCESS;
}

void PendInstance(uint32 coreIdx, CodecInst *inst)
{
    vpu_instance_pool_t *vpu_inst_pool;

    vpu_inst_pool = codec3_get_instance_pool(coreIdx);
    if (!vpu_inst_pool)
        return;

    vpu_inst_pool->pendingInst = inst;
    if (inst)
        vpu_inst_pool->pendingInstIdxPlus1 = (inst->instIndex + 1);
    else
        vpu_inst_pool->pendingInstIdxPlus1 = 0;
}

void UnpendInstance(uint32 coreIdx)
{
    vpu_instance_pool_t *vpu_inst_pool;

    vpu_inst_pool = codec3_get_instance_pool(coreIdx);
    if (!vpu_inst_pool)
        return;

    if (vpu_inst_pool->pendingInst)
    {
        vpu_inst_pool->pendingInst = 0;
        vpu_inst_pool->pendingInstIdxPlus1 = 0;
    }
}

CodecInst *GetPendedInstance(uint32 coreIdx)
{
    vpu_instance_pool_t *vpu_inst_pool;
    int pendingInstIdx;

    vpu_inst_pool = codec3_get_instance_pool(coreIdx);
    if (!vpu_inst_pool)
        return NULL;

    if (!vpu_inst_pool->pendingInst)
        return NULL;

    pendingInstIdx = vpu_inst_pool->pendingInstIdxPlus1 - 1;
    if (pendingInstIdx < 0 || pendingInstIdx >= MAX_NUM_INSTANCE)
        return NULL;

    return (CodecInst *)vpu_inst_pool->codecInstPool[pendingInstIdx];
}

int GetPendedInstanceIndex(uint32 coreIdx)
{
    vpu_instance_pool_t *vpu_inst_pool;

    vpu_inst_pool = codec3_get_instance_pool(coreIdx);
    if (!vpu_inst_pool)
        return -1;

    return (vpu_inst_pool->pendingInstIdxPlus1 - 1);
}

RetType UpdateFrameBufferAddr(TiledMapType mapType, FrameBuffer_t *fbArr, uint32 numOfFrameBuffers, uint32 sizeLuma, uint32 sizeChroma, int32 reserveBuf)
{
    uint32 i;
    uint32 yuv422Interleave = 0;
    uint32 fieldFrame = (uint32)(mapType == LINEAR_FIELD_MAP);
    uint32 cbcrInterleave = (uint32)(mapType >= COMPRESSED_FRAME_MAP || fbArr[0].cbcrInterleave == 1);
    uint32 reuseFb = 0;

    if (mapType < COMPRESSED_FRAME_MAP)
    {
        switch (fbArr[0].format)
        {
        case FORMAT_YUYV:
        case FORMAT_YVYU:
        case FORMAT_UYVY:
        case FORMAT_VYUY:
            yuv422Interleave = 1;
            break;
        default:
            yuv422Interleave = 0;
            break;
        }
    }

    for (i = 0; i < numOfFrameBuffers; i++)
    {
        reuseFb = (fbArr[i].bufY != (uint32)-1 && fbArr[i].bufCb != (uint32)-1 && fbArr[i].bufCr != (uint32)-1);
        if (reuseFb == 0)
        {
            if (yuv422Interleave == 1)
            {
                fbArr[i].bufCb = (PhyAddr)-1;
                fbArr[i].bufCr = (PhyAddr)-1;
            }
            else
            {
                if (fbArr[i].bufCb == (PhyAddr)-1)
                {
                    fbArr[i].bufCb = fbArr[i].bufY + (sizeLuma >> fieldFrame) + reserveBuf;
                }
                if (fbArr[i].bufCr == (PhyAddr)-1)
                {
                    if (cbcrInterleave == 1)
                    {
                        fbArr[i].bufCr = (PhyAddr)-1;
                    }
                    else
                    {
                        fbArr[i].bufCr = fbArr[i].bufCb + (sizeChroma >> fieldFrame);
                    }
                }
            }
        }
    }

    return RETCODE_SUCCESS;
}

int32 ConfigSecAXIWave(uint32 coreIdx, int32 codecMode, IMIBufferInfo *sa, uint32 width, uint32 height, uint32 profile, uint32 levelIdc, uint8 bCheck)
{
    vpuBuffer_t vb;
    int offset;
    uint32 size = 0;
    uint32 lumaSize = 0;
    uint32 chromaSize = 0;
    uint32 productId;

    if (sa->eImiMode != E_CODEC3_IMI_MODE_STATIC)
        return 1;

    if (codec3_get_sram_memory(coreIdx, &vb) < 0)
        return 0;

    productId = ProductVpuGetId(coreIdx);

    if (!vb.size)
    {
        sa->bufSize = 0;
        sa->u.wave.useIpEnable = 0;
        sa->u.wave.useLfRowEnable = 0;
        sa->u.wave.useBitEnable = 0;
        sa->u.wave.useSclEnable = 0;
        sa->u.wave.useEncImdEnable = 0;
        sa->u.wave.useEncRdoEnable = 0;
        sa->u.wave.useEncLfEnable = 0;
        return 0;
    }

    if (bCheck)
    {
        sa->u.wave.useIpEnable = 0;
        sa->u.wave.useLfRowEnable = 0;
        sa->u.wave.useBitEnable = 0;
        sa->u.wave.useSclEnable = 0;
    }

    sa->bufBase = vb.phys_addr;
    offset = 0;

    if (bCheck || sa->u.wave.useSclEnable == 1)
    {
        sa->u.wave.bufScaler = sa->bufBase + offset;
        if (codecMode == W_VP9_DEC)
        {
            size = VPU_ALIGN16(VPU_ALIGN32(width) * 10 / 8) * (3 + 1);
        }
        else if (codecMode == W_SVAC_DEC)
        {
            size = 0;
        }
        else
        {
            size = VPU_ALIGN128(width * 10) / 8 * 4;
        }
        if (offset + size > vb.size)
        {
            if (bCheck)
                goto SECAXI_END;
            sa->bufSize = 0;
            return 0;
        }
        offset += size;
        sa->u.wave.useSclEnable = 1;
    }

    if (bCheck || sa->u.wave.useIpEnable == 1)
    {
        sa->u.wave.bufIp = sa->bufBase + offset;

        switch (productId)
        {
        case PRODUCT_ID_512:
        case PRODUCT_ID_515:
        case PRODUCT_ID_525:
            if (codecMode == W_VP9_DEC)
            {
                lumaSize = VPU_ALIGN128(width) * 10 / 8;
                chromaSize = VPU_ALIGN128(width) * 10 / 8;
            }
            else if (codecMode == W_HEVC_DEC)
            {
                if (profile == HEVC_PROFILE_MAIN)
                {
                    lumaSize = VPU_ALIGN32(width);
                    chromaSize = VPU_ALIGN32(width);
                }
                else
                {
                    lumaSize = VPU_ALIGN128(VPU_ALIGN16(width) * 10) / 8;
                    chromaSize = VPU_ALIGN128(VPU_ALIGN16(width) * 10) / 8;
                }
            }
            else if (codecMode == W_AVS2_DEC)
            {
                if (profile == AVS2_PROFILE_MAIN10)
                {
                    lumaSize = VPU_ALIGN128(VPU_ALIGN16(width) * 10) / 8;
                    chromaSize = VPU_ALIGN128(VPU_ALIGN16(width) * 10) / 8;
                }
                else
                {
                    lumaSize = VPU_ALIGN16(width);
                    chromaSize = VPU_ALIGN16(width);
                }
            }
            else if (codecMode == W_SVAC_DEC)
            {
                int bitDepth = (profile == SVAC_PROFILE_BASE ? 8 : 10);
                lumaSize = VPU_ALIGN128(width) * bitDepth / 8;
                chromaSize = VPU_ALIGN128(width / 2) * 2 * bitDepth / 8;
            }
            else if (codecMode == W_AVC_DEC)
            {
                if (profile == 110)
                {
                    lumaSize = VPU_ALIGN128(VPU_ALIGN16(width) * 10) / 8;
                    chromaSize = VPU_ALIGN128(VPU_ALIGN16(width) * 10) / 8;
                }
                else
                {
                    lumaSize = VPU_ALIGN32(width);
                    chromaSize = VPU_ALIGN32(width);
                }
            }
            break;
        case PRODUCT_ID_521:
        case PRODUCT_ID_511:
            if (profile == HEVC_PROFILE_MAIN10)
            {
                lumaSize = VPU_ALIGN128(VPU_ALIGN16(width) * 10) / 8 * 2;
                chromaSize = 0;
            }
            else
            {
                lumaSize = VPU_ALIGN16(width) * 2;
                chromaSize = 0;
            }
            break;
        default:
            return 0;
        }

        if (offset + lumaSize + chromaSize > vb.size)
        {
            if (bCheck)
                goto SECAXI_END;
            sa->bufSize = 0;
            return 0;
        }
        offset += (lumaSize + chromaSize);
        sa->u.wave.useIpEnable = 1;
    }

    if (bCheck || sa->u.wave.useLfRowEnable == 1)
    {
        sa->u.wave.bufLfRow = sa->bufBase + offset;
        if (codecMode == W_VP9_DEC)
        {
            if (profile == VP9_PROFILE_2)
            {
                lumaSize = VPU_ALIGN64(width) * 8 * 10 / 8;
                chromaSize = VPU_ALIGN64(width) * 8 * 10 / 8;
            }
            else
            {
                lumaSize = VPU_ALIGN64(width) * 8;
                chromaSize = VPU_ALIGN64(width) * 8;
            }
        }
        else if (codecMode == W_HEVC_DEC)
        {
            if (profile == HEVC_PROFILE_MAIN)
            {
                size = VPU_ALIGN32(width) * 8;
            }
            else
            {
                uint32 level = levelIdc / 30;
                if (level >= 5)
                {
                    size = VPU_ALIGN32(width) / 2 * 13 + VPU_ALIGN64(width) * 4;
                }
                else
                {
                    size = VPU_ALIGN64(width) * 13;
                }
            }
            lumaSize = size;
            chromaSize = 0;
        }
        else if (codecMode == W_AVC_DEC)
        {
            if (profile == 110)
            {
                uint32 level = levelIdc / 30;
                if (level >= 5)
                {
                    size = VPU_ALIGN32(width) / 2 * 13 + VPU_ALIGN64(width) * 4;
                }
                else
                {
                    size = VPU_ALIGN64(width) * 13;
                }
            }
            else
            {
                size = VPU_ALIGN32(width) * 8;
            }
            lumaSize = size;
            chromaSize = 0;
        }
        else if (codecMode == W_AVS2_DEC)
        {
            if (profile == AVS2_PROFILE_MAIN10)
            {
                lumaSize = VPU_ALIGN16(width) * 5 * 2;
                chromaSize = VPU_ALIGN16(width) * 5 * 2;
            }
            else
            {
                lumaSize = VPU_ALIGN16(width) * 5;
                chromaSize = VPU_ALIGN16(width) * 5;
            }
        }
        else if (codecMode == W_SVAC_DEC)
        {
            int bitDepth = (profile == SVAC_PROFILE_BASE ? 8 : 10);
            lumaSize = VPU_ALIGN128(width) * bitDepth / 8 * 5;
            chromaSize = VPU_ALIGN128(width / 2) * 2 * bitDepth / 8 * 5;
        }

        if (productId == PRODUCT_ID_511 || productId == PRODUCT_ID_521)
        {
            uint32 luma = 0, chroma = 0;
            if (codecMode == W_HEVC_DEC)
            {
                luma = (profile == HEVC_PROFILE_MAIN10) ? 7 : 5;
                chroma = (profile == HEVC_PROFILE_MAIN10) ? 4 : 3;
            }
            else if (codecMode == W_AVC_DEC)
            {
                luma = (profile == HEVC_PROFILE_MAIN10) ? 5 : 4;
                chroma = (profile == HEVC_PROFILE_MAIN10) ? 3 : 3;
            }
            lumaSize = VPU_ALIGN32(width) * luma;
            chromaSize = VPU_ALIGN32(width) * chroma;
        }
        if (offset + lumaSize + chromaSize > vb.size)
        {
            if (bCheck)
                goto SECAXI_END;
            sa->bufSize = 0;
            return 0;
        }
        offset += (lumaSize + chromaSize);
        sa->u.wave.useLfRowEnable = 1;
    }

    if (bCheck || sa->u.wave.useBitEnable == 1)
    {
        sa->u.wave.bufBit = sa->bufBase + offset;
        if (codecMode == W_VP9_DEC)
        {
            size = VPU_ALIGN64(width) / 64 * (70 * 8);
        }
        else if (codecMode == W_HEVC_DEC)
        {
            size = VPU_ALIGN128(VPU_ALIGN32(width) / 32 * 9 * 8);
        }
        else if (codecMode == W_AVS2_DEC)
        {
            size = VPU_ALIGN16(width / 16) * 40;
        }
        else if (codecMode == W_SVAC_DEC)
        {
            size = 0;
        }
        if (productId == PRODUCT_ID_511 || productId == PRODUCT_ID_521)
            size = VPU_ALIGN64(width) * 4;

        if (offset + size > vb.size)
        {
            if (bCheck)
                goto SECAXI_END;
            sa->bufSize = 0;
            return 0;
        }
        offset += size;
        sa->u.wave.useBitEnable = 1;
    }

    if (sa->u.wave.useEncImdEnable == 1)
    {
        sa->u.wave.bufImd = sa->bufBase + offset;
        offset += VPU_ALIGN32(width);
        if (offset > vb.size)
        {
            sa->bufSize = 0;
            return 0;
        }
    }

    if (sa->u.wave.useEncLfEnable == 1)
    {
        uint32 luma, chroma;

        sa->u.wave.bufLf = sa->bufBase + offset;
        if (codecMode == W_AVC_ENC)
        {
            luma = (profile == HEVC_PROFILE_MAIN10 ? 5 : 4);
            chroma = 3;
            lumaSize = VPU_ALIGN16(width) * luma;
            chromaSize = VPU_ALIGN16(width) * chroma;
        }
        else
        {
            luma = (profile == HEVC_PROFILE_MAIN10 ? 7 : 5);
            chroma = (profile == HEVC_PROFILE_MAIN10 ? (productId == PRODUCT_ID_521 ? 4 : 5) : 3);
            lumaSize = VPU_ALIGN64(width) * luma;
            chromaSize = VPU_ALIGN64(width) * chroma;
        }
        offset += lumaSize + chromaSize;
        if (offset > vb.size)
        {
            sa->bufSize = 0;
            return 0;
        }
    }

    if (sa->u.wave.useEncRdoEnable == 1)
    {
        sa->u.wave.bufRdo = sa->bufBase + offset;
        if (productId == PRODUCT_ID_521)
        {
            if (codecMode == W_AVC_ENC)
                size = (VPU_ALIGN64(width) / 64) * 384;
            else
                size = (VPU_ALIGN64(width) / 64) * 288;
        }
        else
        {
            size = (VPU_ALIGN64(width) / 64) * 336;
        }
        offset += size;
        if (offset > vb.size)
        {
            sa->bufSize = 0;
            return 0;
        }
    }

SECAXI_END:
    sa->bufSize = offset;

    return 1;
}

int TiledMapTypeSet(uint32 coreIdx, TiledMapConfig *pMapCfg, int mapType, int stride, int interleave, DramCfg *pDramCfg)
{
    int ret;

    switch (pMapCfg->productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = 1;
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

int32 CalcStride(uint32 width, uint32 height, FormatFrmBuffer format, uint32 cbcrInterleave, TiledMapType mapType, uint32 isVP9)
{
    uint32 lumaStride = 0;

    if (mapType == LINEAR_FRAME_MAP || mapType == LINEAR_FIELD_MAP)
    {
        lumaStride = VPU_ALIGN32(width);

        switch (format)
        {
        case FORMAT_YUYV:
        case FORMAT_YVYU:
        case FORMAT_UYVY:
        case FORMAT_VYUY:
            lumaStride = VPU_ALIGN32(width) * 2;
            break;
        default:
            break;
        }
    }
    else if (mapType == COMPRESSED_FRAME_MAP)
    {
        lumaStride = VPU_ALIGN16(width);
        switch (format)
        {
        case FORMAT_420:
        case FORMAT_422:
        case FORMAT_YUYV:
        case FORMAT_YVYU:
        case FORMAT_UYVY:
        case FORMAT_VYUY:
            break;
        default:
            return -1;
        }
    }
    else
    {
        width = (width < height) ? height : width;

        lumaStride = (width > 4096) ? 8192 :
                     (width > 2048) ? 4096 :
                     (width > 1024) ? 2048 :
                     (width > 512) ? 1024 : 512;
    }

    return lumaStride;
}

int32 CalcLumaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg)
{
    int32 unit_size_hor_lum, unit_size_ver_lum, size_dpb_lum, field_map;

    if (mapType == LINEAR_FIELD_MAP)
    {
        field_map = 1;
    }
    else
    {
        field_map = 0;
    }

    if (mapType == LINEAR_FRAME_MAP || mapType == LINEAR_FIELD_MAP)
    {
        size_dpb_lum = stride * height;
    }
    else if (mapType == COMPRESSED_FRAME_MAP)
    {
        size_dpb_lum = stride * height;
    }
    else
    {
        unit_size_hor_lum = stride;
        unit_size_ver_lum = (((height >> field_map) + 63) / 64) * 64;
        size_dpb_lum = unit_size_hor_lum * (unit_size_ver_lum << field_map);
    }

    return size_dpb_lum;
}

int32 CalcChromaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg)
{
    int32 chr_size_y, chr_size_x;
    int32 chr_vscale, chr_hscale;
    int32 unit_size_hor_chr, unit_size_ver_chr;
    int32 size_dpb_chr;
    int32 field_map;

    unit_size_hor_chr = 0;
    unit_size_ver_chr = 0;

    chr_hscale = 1;
    chr_vscale = 1;

    switch (format)
    {
    case FORMAT_420:
        chr_hscale = 2;
        chr_vscale = 2;
        break;
    case FORMAT_422:
        chr_hscale = 2;
        break;
    case FORMAT_444:
    case FORMAT_400:
    case FORMAT_YUYV:
    case FORMAT_YVYU:
    case FORMAT_UYVY:
    case FORMAT_VYUY:
        break;
    default:
        return 0;
    }

    if (mapType == LINEAR_FIELD_MAP)
    {
        field_map = 1;
    }
    else
    {
        field_map = 0;
    }

    if (mapType == LINEAR_FRAME_MAP || mapType == LINEAR_FIELD_MAP)
    {
        switch (format)
        {
        case FORMAT_420:
            unit_size_hor_chr = stride / 2;
            unit_size_ver_chr = height / 2;
            break;
        case FORMAT_422:
            unit_size_hor_chr = VPU_ALIGN32(stride / 2);
            unit_size_ver_chr = height;
            break;
        case FORMAT_YUYV:
        case FORMAT_YVYU:
        case FORMAT_UYVY:
        case FORMAT_VYUY:
            unit_size_hor_chr = 0;
            unit_size_ver_chr = 0;
            break;
        default:
            break;
        }
        size_dpb_chr = (format == FORMAT_400) ? 0 : unit_size_ver_chr * unit_size_hor_chr;
    }
    else if (mapType == COMPRESSED_FRAME_MAP)
    {
        switch (format)
        {
        case FORMAT_420:
        case FORMAT_YUYV:
        case FORMAT_YVYU:
        case FORMAT_UYVY:
        case FORMAT_VYUY:
            size_dpb_chr = VPU_ALIGN16(stride / 2) * height;
            break;
        default:
            stride = VPU_ALIGN64(stride / 2) + 12;
            size_dpb_chr = VPU_ALIGN32(stride) * VPU_ALIGN4(height);
            break;
        }
    }
    else
    {
        chr_size_y = (height >> field_map) / chr_hscale;
        chr_size_x = cbcrIntl == 1 ? stride : stride / chr_vscale;

        unit_size_hor_chr = (chr_size_x > 4096) ? 8192 :
                            (chr_size_x > 2048) ? 4096 :
                            (chr_size_x > 1024) ? 2048 :
                            (chr_size_x > 512) ? 1024 : 512;
        unit_size_ver_chr = ((chr_size_y + 63) / 64) * 64;

        size_dpb_chr = (format == FORMAT_400) ? 0 : unit_size_hor_chr * (unit_size_ver_chr << field_map);
        size_dpb_chr /= (cbcrIntl == 1 ? 2 : 1);
    }

    return size_dpb_chr;
}
