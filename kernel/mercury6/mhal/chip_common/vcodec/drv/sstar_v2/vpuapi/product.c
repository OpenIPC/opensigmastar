#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "wave/wave5.h"

#define MAX_NUM_VPU_CORE            1

#define PRODUCT_ID_980              0
#define PRODUCT_ID_960              1
#define PRODUCT_ID_512              2
#define PRODUCT_ID_520              3
#define PRODUCT_ID_515              4
#define PRODUCT_ID_525              5
#define PRODUCT_ID_521              6
#define PRODUCT_ID_511              7
#define PRODUCT_ID_NONE             8

#define PRODUCT_ID_W_SERIES(x)      (x == PRODUCT_ID_512 || x == PRODUCT_ID_520 || x == PRODUCT_ID_515 || x == PRODUCT_ID_525 || x == PRODUCT_ID_521 || x == PRODUCT_ID_511)

#define W_HEVC_DEC                  0x00
#define W_HEVC_ENC                  0x01
#define W_AVC_DEC                   0x02
#define W_AVC_ENC                   0x03
#define W_VP9_DEC                   0x16
#define W_AVS2_DEC                  0x18
#define W_SVAC_DEC                  0x20
#define W_SVAC_ENC                  0x21

#define IS_WAVE_DECODER_HANDLE(_inst) (_inst->codecMode == W_HEVC_DEC || _inst->codecMode == W_SVAC_DEC || _inst->codecMode == W_AVC_DEC || _inst->codecMode == W_VP9_DEC || _inst->codecMode == W_AVS2_DEC)

#define VDI_128BIT_LITTLE_ENDIAN    16

#define FF_NONE                     0
#define FF_FRAME                    1
#define FF_FIELD                    2

#define HEVC_PROFILE_MAIN           1
#define HEVC_PROFILE_MAIN10         2
#define HEVC_PROFILE_STILLPICTURE   3

#define PRESET_IDX_CUSTOM_GOP       0
#define PRESET_IDX_IBPBP            4
#define PRESET_IDX_IBBBP            5
#define PRESET_IDX_RA_IB            8

#define W5_MIN_ENC_PIC_WIDTH        256
#define W5_MAX_ENC_PIC_WIDTH        8192
#define W5_MIN_ENC_PIC_HEIGHT       128
#define W5_MAX_ENC_PIC_HEIGHT       8192

#define MAX_GOP_NUM                 8

#define VPU_ALIGN16(_x)             (((_x)+0x0f)&~0x0f)
#define VPU_ALIGN32(_x)             (((_x)+0x1f)&~0x1f)
#define VPU_ALIGN64(_x)             (((_x)+0x3f)&~0x3f)
#define VPU_ALIGN256(_x)            (((_x)+0xff)&~0xff)

#define WAVE5_DEC_HEVC_MVCOL_BUF_SIZE(_w, _h)       (((_w+63)/64)*((_h+63)/64)*256+ 64)
#define WAVE5_DEC_VP9_MVCOL_BUF_SIZE(_w, _h)        (((VPU_ALIGN64(_w)*VPU_ALIGN64(_h))>>2))
#define WAVE5_DEC_AVS2_MVCOL_BUF_SIZE(_w, _h)       (((VPU_ALIGN64(_w)*VPU_ALIGN64(_h))>>5))
#define WAVE5_FBC_LUMA_TABLE_SIZE(_w, _h)           (VPU_ALIGN16(_h)*VPU_ALIGN256(_w)/32)
#define WAVE5_FBC_CHROMA_TABLE_SIZE(_w, _h)         (VPU_ALIGN16(_h)*VPU_ALIGN256(_w/2)/32)

#define VEN_LOG_ERR(fmt, args...) \
    do { \
        if (ven_log_filters[ven_log_tag].log_level >= 0) \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_LOG_DBG(fmt, args...) \
    do { \
        if (ven_log_filters[ven_log_tag].log_level >= 4) \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_RETURN_ERR(line, err) \
    do { \
        VEN_LOG_ERR("[%s:%u] RETURN ERR\n", __FUNCTION__, line); \
        return err; \
    } while (0)

struct FrameBufInfoStruct
{
    uint32 unitSizeHorLuma;
    uint32 sizeLuma;
    uint32 sizeChroma;
    uint32 fieldMap;
};

typedef struct FrameBufInfoStruct FrameBufInfo;

uint32 ProductVpuScan(uint32 coreIdx);
int32 ProductVpuGetId(uint32 coreIdx);
RetType ProductVpuGetVersion(uint32 coreIdx, uint32 *versionInfo, uint32 *revision);
RetType ProductVpuGetProductInfo(uint32 coreIdx, VpuAttr *attr);
RetType ProductVpuInit(uint32 coreIdx, void *firmware, uint32 size);
RetType ProductVpuReInit(uint32 coreIdx, void *firmware, uint32 size);
uint32 ProductVpuIsInit(uint32 coreIdx);
int32 ProductVpuIsBusy(uint32 coreIdx);
int32 ProductVpuWaitInterrupt(CodecInst *instance, int32 timeout);
RetType ProductVpuReset(uint32 coreIdx, ModeOfSWReset resetMode);
RetType ProductVpuSleepWake(uint32 coreIdx, int iSleepWake, const ushort *code, uint32 size);
RetType ProductVpuClearInterrupt(uint32 coreIdx, uint32 flags);
RetType ProductVpuDecBuildUpOpenParam(CodecInst *pCodec, DecOpenInfo *param);
PhyAddr ProductVpuDecGetRdPtr(CodecInst *instance);
RetType ProductVpuEncUpdateBitstreamBuffer(CodecInst *instance, int32 size);
RetType ProductVpuEncGetRdWrPtr(CodecInst *instance, PhyAddr *rdPtr, PhyAddr *wrPtr);
RetType ProductVpuEncBuildUpOpenParam(void *pmhalHandle, CodecInst *pCodec, EncOpenInfo *param);
RetType ProductCheckDecOpenParam(DecOpenInfo *param);
RetType ProductVpuDecInitSeq(CodecInst *instance);
RetType ProductVpuDecFiniSeq(CodecInst *instance);
RetType ProductVpuDecGetSeqInfo(CodecInst *instance, DecInitParam *info);
RetType ProductVpuDecCheckCapability(CodecInst *instance);
RetType ProductVpuDecode(CodecInst *instance, DecParam *option);
RetType ProductVpuDecGetResult(CodecInst *instance, DecOutputInfo *result);
RetType ProductVpuDecFlush(CodecInst *instance, FramebufferIndex *retIndexes, uint32 size);
RetType ProductVpuDecSetBitstreamFlag(CodecInst *instance, uint32 running, int32 size);
RetType ProductVpuAllocateFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, int32 num, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrInterleave, uint32 nv21, int32 endian, vpuBuffer_t *vb, int32 gdiIndex, FramebufferAllocType fbType);
RetType ProductVpuRegisterFramebuffer(void *pMhalHanle, CodecInst *instance);
int32 ProductCalculateFrameBufSize(CodecInst *inst, int32 productId, int32 stride, int32 height, TiledMapType mapType, FormatFrmBuffer format, uint32 interleave, DramCfg *pDramCfg);
int32 ProductCalculateAuxBufferSize(AUX_BUF_TYPE type, CodStd codStd, int32 width, int32 height);
RetType ProductClrDispFlag(CodecInst *instance, uint32 index);
RetType ProductSetDispFlag(CodecInst *instance, uint32 index);
RetType ProductVpuGetBandwidth(CodecInst *instance, VPUBWData *data);
RetType ProductVpuDecGetVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo);
RetType ProductVpuDecUpdateVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo);
RetType ProductVpuGetDebugInfo(CodecInst *instance, VPUDebugInfo *info);
RetType ProductVpuGetSrcBufFlag(CodecInst *instance, uint32 *flag);
RetType ProductCheckEncOpenParam(EncOpenInfo *pOpenInfo);
RetType ProductVpuEncFiniSeq(CodecInst *instance);
RetType ProductVpuEncSetup(CodecInst *instance);
RetType ProductVpuEncode(CodecInst *instance, EncParam *param);
RetType ProductVpuEncGetResult(CodecInst *instance, EncOutputInfo *result);
RetType ProductVpuEncGiveCommand(CodecInst *instance, CodecCommand cmd, void *param);
RetType ProductVpuEncInitSeq(CodecInst *instance);
RetType ProductVpuEncGetSeqInfo(CodecInst *instance, EncInitInfo *info);

VpuAttr g_VpuCoreAttributes[MAX_NUM_VPU_CORE];

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_PRODUCT;

static int32 s_ProductIds[MAX_NUM_VPU_CORE] =
{
    PRODUCT_ID_521,
};

uint32 ProductVpuScan(uint32 coreIdx)
{
    uint32 i;

    for (i = 0; i < MAX_NUM_VPU_CORE; i++)
    {
        s_ProductIds[i] = PRODUCT_ID_521;
    }

    return PRODUCT_ID_521;
}

int32 ProductVpuGetId(uint32 coreIdx)
{
    return s_ProductIds[coreIdx];
}

RetType ProductVpuGetVersion(uint32 coreIdx, uint32 *versionInfo, uint32 *revision)
{
    int32 productId = s_ProductIds[coreIdx];
    RetType ret = RETCODE_SUCCESS;

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuGetVersion(coreIdx, versionInfo, revision);
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
    }

    return ret;
}

RetType ProductVpuGetProductInfo(uint32 coreIdx, VpuAttr *attr)
{
    int32 productId;
    RetType ret = RETCODE_SUCCESS;

    if (coreIdx >= MAX_NUM_VPU_CORE)
    {
        VEN_RETURN_ERR(80, RETCODE_UNKNOW_PARAM);
    }

    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        memcpy(attr, &g_VpuCoreAttributes[coreIdx], sizeof(VpuAttr));
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
    }

    return ret;
}

RetType ProductVpuInit(uint32 coreIdx, void *firmware, uint32 size)
{
    RetType ret = RETCODE_SUCCESS;
    int productId;

    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuInit(coreIdx, firmware, size);
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
    }

    return ret;
}

RetType ProductVpuReInit(uint32 coreIdx, void *firmware, uint32 size)
{
    RetType ret = RETCODE_SUCCESS;
    int productId;

    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuReInit(coreIdx, firmware, size);
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
    }

    return ret;
}

uint32 ProductVpuIsInit(uint32 coreIdx)
{
    uint32 pc = 0;
    int productId;

    productId = s_ProductIds[coreIdx];

    if (productId == PRODUCT_ID_NONE)
    {
        ProductVpuScan(coreIdx);
        productId = s_ProductIds[coreIdx];
    }

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        pc = Wave5VpuIsInit(coreIdx);
        break;
    }

    return pc;
}

int32 ProductVpuIsBusy(uint32 coreIdx)
{
    int32 busy;
    int productId;

    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        busy = Wave5VpuIsBusy(coreIdx);
        break;
    default:
        busy = 0;
        break;
    }

    return busy;
}

int32 ProductVpuWaitInterrupt(CodecInst *instance, int32 timeout)
{
    int productId;
    int flag = -1;

    productId = s_ProductIds[instance->coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        flag = Wave5VpuWaitInterrupt(instance, timeout, 0);
        break;
    default:
        flag = -1;
        break;
    }

    return flag;
}

RetType ProductVpuReset(uint32 coreIdx, ModeOfSWReset resetMode)
{
    int productId;
    RetType ret = RETCODE_SUCCESS;

    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuReset(coreIdx, resetMode);
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
        break;
    }

    return ret;
}

RetType ProductVpuSleepWake(uint32 coreIdx, int iSleepWake, const ushort *code, uint32 size)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuSleepWake(coreIdx, iSleepWake, (void *)code, size, 0);
        break;
    }

    return ret;
}

RetType ProductVpuClearInterrupt(uint32 coreIdx, uint32 flags)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuClearInterrupt(coreIdx, flags);
        break;
    }

    return ret;
}

RetType ProductVpuDecBuildUpOpenParam(CodecInst *pCodec, DecOpenInfo *param)
{
    int32 productId;
    uint32 coreIdx;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    coreIdx = pCodec->coreIdx;
    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuBuildUpDecParam(pCodec, param);
        break;
    }

    return ret;
}

PhyAddr ProductVpuDecGetRdPtr(CodecInst *instance)
{
    int32 productId;
    uint32 coreIdx;
    PhyAddr retRdPtr;
    DecInfo *pDecoderInfomation;
    RetType ret = RETCODE_SUCCESS;

    pDecoderInfomation = &instance->CodecInfo->decInfo;

    coreIdx = instance->coreIdx;
    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuDecGetRdPtr(instance, &retRdPtr);
        if (ret != RETCODE_SUCCESS)
            retRdPtr = pDecoderInfomation->streamReadAddr;
        else
        {
            if (pDecoderInfomation->openInfo.bitstreamMode == BS_MODE_INTERRUPT)
            {
                pDecoderInfomation->streamReadAddr = retRdPtr;
            }
        }
        break;
    default:
        retRdPtr = codec3_read_register(coreIdx, pDecoderInfomation->streamReadAddrRegAddr);
        break;
    }

    return retRdPtr;
}

RetType ProductVpuEncUpdateBitstreamBuffer(CodecInst *instance, int32 size)
{
    int32 productId;
    uint32 coreIdx;
    RetType ret = RETCODE_SUCCESS;
    uint32 updateNewbsBuf;

    coreIdx = instance->coreIdx;
    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
        updateNewbsBuf = (size == 0) ? 1 : 0;
        ret = Wave5VpuEncUpdateBS(instance, updateNewbsBuf);
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
        break;
    }

    return ret;
}

RetType ProductVpuEncGetRdWrPtr(CodecInst *instance, PhyAddr *rdPtr, PhyAddr *wrPtr)
{
    int32 productId;
    uint32 coreIdx;
    EncInfo *pEncInfo;
    RetType ret = RETCODE_SUCCESS;

    pEncInfo = &instance->CodecInfo->encInfo;

    coreIdx = instance->coreIdx;
    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
        ret = Wave5VpuEncGetRdWrPtr(instance, rdPtr, wrPtr);
        if (ret != RETCODE_SUCCESS)
        {
            *rdPtr = pEncInfo->streamReadAddr;
            *wrPtr = pEncInfo->streamWriteAddr;
        }
        else
        {
            pEncInfo->streamReadAddr = *rdPtr;
            pEncInfo->streamWriteAddr = *wrPtr;
        }
        break;
    default:
        *wrPtr = pEncInfo->streamWriteAddr;
        *rdPtr = pEncInfo->streamReadAddr;
        break;
    }

    return ret;
}

RetType ProductVpuEncBuildUpOpenParam(void *pmhalHandle, CodecInst *pCodec, EncOpenInfo *param)
{
    int32 productId;
    uint32 coreIdx;
    RetType ret = RETCODE_NOT_SUPPORTED_FEATURE;

    coreIdx = pCodec->coreIdx;
    productId = s_ProductIds[coreIdx];

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuBuildUpEncParam(pmhalHandle, pCodec, param);
        break;
    default:
        ret = RETCODE_NOT_SUPPORTED_FEATURE;
    }

    return ret;
}

RetType ProductCheckDecOpenParam(DecOpenInfo *param)
{
    int32 productId;
    uint32 coreIdx;
    VpuAttr *pAttr;

    if (param == 0)
    {
        VEN_RETURN_ERR(386, RETCODE_UNKNOW_PARAM);
    }

    if (param->coreIdx >= MAX_NUM_VPU_CORE)
    {
        VEN_RETURN_ERR(389, RETCODE_UNKNOW_PARAM);
    }

    coreIdx = param->coreIdx;
    productId = s_ProductIds[coreIdx];
    pAttr = &g_VpuCoreAttributes[coreIdx];

    if (param->bitstreamBuffer % 8)
    {
        VEN_RETURN_ERR(396, RETCODE_UNKNOW_PARAM);
    }

    if (param->bitstreamMode == BS_MODE_INTERRUPT)
    {
        if (param->bitstreamBufferSize % 1024 || param->bitstreamBufferSize < 1024)
        {
            VEN_RETURN_ERR(400, RETCODE_UNKNOW_PARAM);
        }
    }

    if (PRODUCT_ID_W_SERIES(productId))
    {
        if (param->virtAxiID > 16)
        {
            VEN_RETURN_ERR(406, RETCODE_UNKNOW_PARAM);
        }
    }

    if ((pAttr->supportBitstreamMode & (1 << param->bitstreamMode)) == 0)
    {
        VEN_RETURN_ERR(412, RETCODE_UNKNOW_PARAM);
    }

    if ((pAttr->supportDecoders & (1 << param->bitstreamFormat)) == 0)
    {
        VEN_RETURN_ERR(415, RETCODE_UNKNOW_PARAM);
    }

    if ((pAttr->supportEndianMask & (1 << param->frameEndian)) == 0)
    {
        VEN_LOG_DBG("%s:%d Invalid frame endian(%d)\n", __PRETTY_FUNCTION__, 419, (int32)param->frameEndian);
        VEN_RETURN_ERR(420, RETCODE_UNKNOW_PARAM);
    }

    if ((pAttr->supportEndianMask & (1 << param->streamEndian)) == 0)
    {
        VEN_LOG_DBG("%s:%d Invalid stream endian(%d)\n", __PRETTY_FUNCTION__, 425, (int32)param->streamEndian);
        VEN_RETURN_ERR(426, RETCODE_UNKNOW_PARAM);
    }

    if (param->wtlEnFlag)
    {
        if (pAttr->supportWTL == 0)
            return RETCODE_NOT_SUPPORTED_FEATURE;
    }

    if (param->tiled2LineEnFlag)
    {
        if (pAttr->supportTiled2Linear == 0)
            return RETCODE_NOT_SUPPORTED_FEATURE;
    }

    if (param->mp4DeblkEnable || param->mp4Class)
    {
        VEN_RETURN_ERR(446, RETCODE_UNKNOW_PARAM);
    }
    if (param->avcExtension)
    {
        VEN_RETURN_ERR(448, RETCODE_UNKNOW_PARAM);
    }
    if (param->tiled2LineMode != FF_NONE)
    {
        VEN_RETURN_ERR(450, RETCODE_UNKNOW_PARAM);
    }

    return RETCODE_SUCCESS;
}

RetType ProductVpuDecInitSeq(CodecInst *instance)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = instance->productId;

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuDecInitSeq(instance);
        break;
    }

    return ret;
}

RetType ProductVpuDecFiniSeq(CodecInst *instance)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = instance->productId;

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuDecFiniSeq(instance);
        break;
    }

    return ret;
}

RetType ProductVpuDecGetSeqInfo(CodecInst *instance, DecInitParam *info)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = instance->productId;

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuDecGetSeqInfo(instance, info);
        break;
    }

    return ret;
}

RetType ProductVpuDecCheckCapability(CodecInst *instance)
{
    DecInfo *pDecoderInfomation;
    VpuAttr *pAttr = &g_VpuCoreAttributes[instance->coreIdx];

    pDecoderInfomation = &instance->CodecInfo->decInfo;

    if ((pAttr->supportDecoders & (1 << pDecoderInfomation->openInfo.bitstreamFormat)) == 0)
        return RETCODE_NOT_SUPPORTED_FEATURE;

    switch (instance->productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        if (pDecoderInfomation->mapType != LINEAR_FRAME_MAP && pDecoderInfomation->mapType != COMPRESSED_FRAME_MAP
            && pDecoderInfomation->mapType != COMPRESSED_FRAME_MAP_DUAL_CORE_8BIT && pDecoderInfomation->mapType != COMPRESSED_FRAME_MAP_DUAL_CORE_10BIT)
            return RETCODE_NOT_SUPPORTED_FEATURE;
        break;
    }

    return RETCODE_SUCCESS;
}

RetType ProductVpuDecode(CodecInst *instance, DecParam *option)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = instance->productId;

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuDecode(instance, option);
        break;
    }

    return ret;
}

RetType ProductVpuDecGetResult(CodecInst *instance, DecOutputInfo *result)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = instance->productId;

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuDecGetResult(instance, result);
        break;
    }

    return ret;
}

RetType ProductVpuDecFlush(CodecInst *instance, FramebufferIndex *retIndexes, uint32 size)
{
    RetType ret = RETCODE_SUCCESS;

    switch (instance->productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = Wave5VpuDecFlush(instance, retIndexes, size);
        break;
    default:
        VEN_LOG_ERR("invalid product id: %d\n", instance->productId);
        ret = RETCODE_NOT_SUPPORTED_FEATURE;
        break;
    }

    return ret;
}

RetType ProductVpuDecSetBitstreamFlag(CodecInst *instance, uint32 running, int32 size)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;
    uint32 eos;
    uint32 checkEos;
    uint32 explicitEnd;
    DecInfo *pDecoderInfomation = &instance->CodecInfo->decInfo;

    productId = instance->productId;

    eos = (uint32)(size == 0);
    checkEos = (uint32)(size > 0);
    explicitEnd = (uint32)(size == -2);

    switch (productId)
    {
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        if (checkEos || explicitEnd)
            eos = (uint32)pDecoderInfomation->endOfStream;
        ret = Wave5VpuDecSetBitstreamFlag(instance, running, eos, explicitEnd);
        break;
    }

    return ret;
}

RetType ProductVpuAllocateFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, int32 num, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrInterleave, uint32 nv21, int32 endian, vpuBuffer_t *vb, int32 gdiIndex, FramebufferAllocType fbType)
{
    int32 i;
    vpuBuffer_t vpuBufFrame;
    FrameBufInfo fbInfo;
    DecInfo *pDecoderInfomation = &inst->CodecInfo->decInfo;
    EncInfo *pEncInfo = &inst->CodecInfo->encInfo;
    uint32 sizeLuma;
    uint32 sizeChroma;
    RetType ret = RETCODE_SUCCESS;
    DramCfg *bufferConfig = NULL;

    memset((void *)&vpuBufFrame, 0x00, sizeof(vpuBuffer_t));
    memset((void *)&fbInfo, 0x00, sizeof(FrameBufInfo));

    sizeLuma = CalcLumaSize(inst, inst->productId, stride, height, format, cbcrInterleave, mapType, bufferConfig);
    sizeChroma = CalcChromaSize(inst, inst->productId, stride, height, format, cbcrInterleave, mapType, bufferConfig);

    if (mapType >= COMPRESSED_FRAME_MAP)
    {
        cbcrInterleave = 1;
        endian = VDI_128BIT_LITTLE_ENDIAN;
    }

    for (i = 0; i < num; i++)
    {
        if (fbArr[i].updateFbInfo == 1)
        {
            fbArr[i].updateFbInfo = 0;
            fbArr[i].myIndex = i + gdiIndex;
            fbArr[i].mapType = mapType;
            fbArr[i].stride = stride;
            fbArr[i].height = height;
            fbArr[i].format = format;
            fbArr[i].cbcrInterleave = cbcrInterleave;
            fbArr[i].nv21 = nv21;
            fbArr[i].endian = endian;
            fbArr[i].lumaBitDepth = pDecoderInfomation->InitParam.lumaBitdepth;
            fbArr[i].sourceLBurstEn = 0;
            fbArr[i].chromaBitDepth = pDecoderInfomation->InitParam.chromaBitdepth;
            if (inst->codecMode == W_HEVC_ENC || inst->codecMode == W_AVC_ENC || inst->codecMode == W_SVAC_ENC)
            {
                fbArr[i].lumaBitDepth = pEncInfo->openInfo->EncStdParam.waveParam.internalBitDepth;
                fbArr[i].chromaBitDepth = pEncInfo->openInfo->EncStdParam.waveParam.internalBitDepth;
            }
        }
    }

    switch (mapType)
    {
    case LINEAR_FRAME_MAP:
    case LINEAR_FIELD_MAP:
    case COMPRESSED_FRAME_MAP:
        ret = UpdateFrameBufferAddr(mapType, fbArr, num, sizeLuma, sizeChroma,
                                    (inst->codecMode == W_HEVC_ENC || inst->codecMode == W_AVC_ENC) ? pEncInfo->openInfo->reservedBufSize : 0);
        break;
    default:
        break;
    }

    for (i = 0; i < num; i++)
    {
        if ((inst->codecMode == W_HEVC_ENC || inst->codecMode == W_AVC_ENC || inst->codecMode == W_SVAC_ENC) && gdiIndex != 0)
        {
            VEN_LOG_DBG("SOURCE FB[%02d] Y(0x%08x), Cb(0x%08x), Cr(0x%08x)\n", i, fbArr[i].bufY, fbArr[i].bufCb, fbArr[i].bufCr);
        }
    }

    return ret;
}

RetType ProductVpuRegisterFramebuffer(void *pMhalHanle, CodecInst *instance)
{
    RetType ret = RETCODE_FAILURE;
    FrameBuffer_t *fb;
    DecInfo *pDecoderInfomation = &instance->CodecInfo->decInfo;
    int32 gdiIndex = 0;
    EncInfo *pEncInfo = &instance->CodecInfo->encInfo;

    if (IS_WAVE_DECODER_HANDLE(instance))
    {
        if (pDecoderInfomation->mapType < COMPRESSED_FRAME_MAP)
            return RETCODE_NOT_SUPPORTED_FEATURE;

        fb = pDecoderInfomation->frameBufPool;

        gdiIndex = 0;
        if (pDecoderInfomation->wtlEnFlag == 1)
        {
            if (fb[0].mapType >= COMPRESSED_FRAME_MAP)
                gdiIndex = pDecoderInfomation->fbsForDecNum;

            if (instance->codecMode == W_SVAC_DEC && pDecoderInfomation->InitParam.spatialSvcEnable == 1)
                gdiIndex = pDecoderInfomation->fbsForDecNum * 2;

            ret = Wave5VpuDecRegisterFramebuffer(instance, &fb[gdiIndex], LINEAR_FRAME_MAP, pDecoderInfomation->numFbsForWTL);
            if (ret != RETCODE_SUCCESS)
                return ret;
            gdiIndex = gdiIndex == 0 ? pDecoderInfomation->fbsForDecNum : 0;
        }

        ret = Wave5VpuDecRegisterFramebuffer(instance, &fb[gdiIndex], COMPRESSED_FRAME_MAP, pDecoderInfomation->fbsForDecNum);
        if (ret != RETCODE_SUCCESS)
            return ret;

        if (instance->codecMode == W_SVAC_DEC && pDecoderInfomation->InitParam.spatialSvcEnable == 1)
        {
            gdiIndex = pDecoderInfomation->fbsForDecNum;
            ret = Wave5VpuDecRegisterFramebuffer(instance, &fb[gdiIndex], COMPRESSED_FRAME_MAP_SVAC_SVC_BL, pDecoderInfomation->fbsForDecNum);
            if (ret != RETCODE_SUCCESS)
                return ret;
        }
    }
    else
    {
        if (pEncInfo->mapType < COMPRESSED_FRAME_MAP)
            return RETCODE_NOT_SUPPORTED_FEATURE;

        fb = pEncInfo->frameBufPool;

        if (instance->codecMode == W_SVAC_ENC && pEncInfo->openInfo->EncStdParam.waveParam.svcEnable == 1)
        {
            ret = Wave5VpuEncRegisterFramebuffer(pMhalHanle, instance, &fb[pEncInfo->FrmBuffersNum], COMPRESSED_FRAME_MAP_SVAC_SVC_BL, pEncInfo->FrmBuffersNum);
        }
        ret = Wave5VpuEncRegisterFramebuffer(pMhalHanle, instance, &fb[0], COMPRESSED_FRAME_MAP, pEncInfo->FrmBuffersNum);
    }

    return ret;
}

int32 ProductCalculateFrameBufSize(CodecInst *inst, int32 productId, int32 stride, int32 height, TiledMapType mapType, FormatFrmBuffer format, uint32 interleave, DramCfg *pDramCfg)
{
    int32 size_dpb_lum, size_dpb_chr, size_dpb_all;

    size_dpb_lum = CalcLumaSize(inst, productId, stride, height, format, interleave, mapType, pDramCfg);
    size_dpb_chr = CalcChromaSize(inst, productId, stride, height, format, interleave, mapType, pDramCfg);
    if (mapType >= COMPRESSED_FRAME_MAP)
        size_dpb_all = size_dpb_lum + size_dpb_chr;
    else
        size_dpb_all = size_dpb_lum + size_dpb_chr * 2;

    return size_dpb_all;
}

int32 ProductCalculateAuxBufferSize(AUX_BUF_TYPE type, CodStd codStd, int32 width, int32 height)
{
    int32 size = 0;

    switch (type)
    {
    case AUX_BUF_TYPE_MVCOL:
        if (codStd == STD_AVC || codStd == STD_VC1 || codStd == STD_MPEG4 || codStd == STD_H263 || codStd == STD_RV || codStd == STD_AVS)
        {
            size = VPU_ALIGN32(width) * VPU_ALIGN32(height);
            size = (size * 3) / 2;
            size = (size + 4) / 5;
            size = ((size + 7) / 8) * 8;
        }
        else if (codStd == STD_HEVC)
        {
            size = WAVE5_DEC_HEVC_MVCOL_BUF_SIZE(width, height);
        }
        else if (codStd == STD_VP9)
        {
            size = WAVE5_DEC_VP9_MVCOL_BUF_SIZE(width, height);
        }
        else if (codStd == STD_AVS2)
        {
            size = WAVE5_DEC_AVS2_MVCOL_BUF_SIZE(width, height);
        }
        else
        {
            size = 0;
        }
        break;
    case AUX_BUF_TYPE_FBC_Y_OFFSET:
        size = WAVE5_FBC_LUMA_TABLE_SIZE(width, height);
        break;
    case AUX_BUF_TYPE_FBC_C_OFFSET:
        size = WAVE5_FBC_CHROMA_TABLE_SIZE(width, height);
        break;
    }

    return size;
}

RetType ProductClrDispFlag(CodecInst *instance, uint32 index)
{
    RetType ret = RETCODE_SUCCESS;
    ret = Wave5DecClrDispFlag(instance, index);
    return ret;
}

RetType ProductSetDispFlag(CodecInst *instance, uint32 index)
{
    RetType ret = RETCODE_SUCCESS;
    ret = Wave5DecSetDispFlag(instance, index);
    return ret;
}

RetType ProductVpuGetBandwidth(CodecInst *instance, VPUBWData *data)
{
    if (data == 0)
    {
        VEN_RETURN_ERR(823, RETCODE_UNKNOW_PARAM);
    }

    if (instance->productId < PRODUCT_ID_512)
        return RETCODE_UNKNOW_COMMAND;

    return Wave5VpuGetBwReport(instance, data);
}

RetType ProductVpuDecGetVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo)
{
    if (instance->productId != PRODUCT_ID_521 && instance->productId != PRODUCT_ID_511)
        return RETCODE_UNKNOW_COMMAND;

    return Wave5VpuDecGetVlcInfo(instance, vlcInfo);
}

RetType ProductVpuDecUpdateVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo)
{
    if (instance->productId != PRODUCT_ID_521 && instance->productId != PRODUCT_ID_511)
        return RETCODE_UNKNOW_COMMAND;

    return Wave5VpuDecUpdateVlcInfo(instance, vlcInfo);
}

RetType ProductVpuGetDebugInfo(CodecInst *instance, VPUDebugInfo *info)
{
    if (info == 0)
    {
        VEN_RETURN_ERR(851, RETCODE_UNKNOW_PARAM);
    }

    if (instance->productId < PRODUCT_ID_512)
        return RETCODE_UNKNOW_COMMAND;

    return Wave5VpuGetDebugInfo(instance, info);
}

RetType ProductVpuGetSrcBufFlag(CodecInst *instance, uint32 *flag)
{
    if (instance->productId < PRODUCT_ID_521)
        return RETCODE_UNKNOW_COMMAND;

    return Wave5VpuGetSrcBufFlag(instance, flag);
}

RetType ProductCheckEncOpenParam(EncOpenInfo *pOpenInfo)
{
    int32 coreIdx;
    int32 picWidth;
    int32 picHeight;
    int32 productId;
    VpuAttr *pAttr;

    if (pOpenInfo == 0)
    {
        VEN_RETURN_ERR(881, RETCODE_UNKNOW_PARAM);
    }

    if (pOpenInfo->coreIdx >= MAX_NUM_VPU_CORE)
    {
        VEN_RETURN_ERR(884, RETCODE_UNKNOW_PARAM);
    }

    coreIdx = pOpenInfo->coreIdx;
    picWidth = pOpenInfo->picWidth;
    picHeight = pOpenInfo->picHeight;
    productId = s_ProductIds[coreIdx];
    pAttr = &g_VpuCoreAttributes[coreIdx];

    if (pOpenInfo->bitstreamFormat == STD_AVC)
    {
        if (pOpenInfo->srcBitDepth == 10 && pAttr->supportAVC10bitEnc != 1)
            return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    else if (pOpenInfo->bitstreamFormat == STD_HEVC)
    {
        if (pOpenInfo->srcBitDepth == 10 && pAttr->supportHEVC10bitEnc != 1)
            return RETCODE_NOT_SUPPORTED_FEATURE;
    }

    if ((pAttr->supportEncoders & (1 << pOpenInfo->bitstreamFormat)) == 0)
        return RETCODE_NOT_SUPPORTED_FEATURE;

    if (pOpenInfo->ringBufEnFlag == 1)
    {
        if (pOpenInfo->bitstreamBuffer % 8)
        {
            VEN_RETURN_ERR(903, RETCODE_UNKNOW_PARAM);
        }

        if (productId == PRODUCT_ID_521)
        {
            if (pOpenInfo->bitstreamBuffer % 16)
            {
                VEN_RETURN_ERR(908, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->bitstreamBufferSize < (1024 * 64))
            {
                VEN_RETURN_ERR(913, RETCODE_UNKNOW_PARAM);
            }
        }

        if (pOpenInfo->bitstreamBufferSize % 1024 || pOpenInfo->bitstreamBufferSize < 1024)
        {
            VEN_RETURN_ERR(918, RETCODE_UNKNOW_PARAM);
        }
    }

    if (pOpenInfo->frameRateInfo == 0)
    {
        VEN_RETURN_ERR(922, RETCODE_UNKNOW_PARAM);
    }
    else if (pOpenInfo->bitRate > 700000000)
    {
        VEN_RETURN_ERR(925, RETCODE_UNKNOW_PARAM);
    }
    if (pOpenInfo->frameSkipDisable != 0 && pOpenInfo->frameSkipDisable != 1)
    {
        VEN_RETURN_ERR(928, RETCODE_UNKNOW_PARAM);
    }
    if (pOpenInfo->sliceMode.sliceMode != 0 && pOpenInfo->sliceMode.sliceMode != 1)
    {
        VEN_RETURN_ERR(931, RETCODE_UNKNOW_PARAM);
    }
    if (pOpenInfo->sliceMode.sliceMode == 1)
    {
        if (pOpenInfo->sliceMode.sliceSizeMode != 0 && pOpenInfo->sliceMode.sliceSizeMode != 1)
        {
            VEN_RETURN_ERR(935, RETCODE_UNKNOW_PARAM);
        }
        if (pOpenInfo->sliceMode.sliceSizeMode == 1 && pOpenInfo->sliceMode.sliceSize == 0)
        {
            VEN_RETURN_ERR(938, RETCODE_UNKNOW_PARAM);
        }
    }

    if (pOpenInfo->intraRefreshNum < 0)
    {
        VEN_RETURN_ERR(943, RETCODE_UNKNOW_PARAM);
    }
    if (pOpenInfo->MEUseZeroPmv != 0 && pOpenInfo->MEUseZeroPmv != 1)
    {
        VEN_RETURN_ERR(946, RETCODE_UNKNOW_PARAM);
    }
    if (pOpenInfo->intraCostWeight < 0 || pOpenInfo->intraCostWeight >= 65535)
    {
        VEN_RETURN_ERR(949, RETCODE_UNKNOW_PARAM);
    }

    if (productId == PRODUCT_ID_980)
    {
        if (pOpenInfo->MESearchRangeX < 0 || pOpenInfo->MESearchRangeX > 4)
        {
            VEN_RETURN_ERR(953, RETCODE_UNKNOW_PARAM);
        }
        if (pOpenInfo->MESearchRangeY < 0 || pOpenInfo->MESearchRangeY > 3)
        {
            VEN_RETURN_ERR(956, RETCODE_UNKNOW_PARAM);
        }
    }
    else
    {
        if (pOpenInfo->MESearchRange < 0 || pOpenInfo->MESearchRange > 3)
        {
            VEN_RETURN_ERR(961, RETCODE_UNKNOW_PARAM);
        }
    }

    if (pOpenInfo->bitstreamFormat == STD_HEVC || pOpenInfo->bitstreamFormat == STD_SVAC || (pOpenInfo->bitstreamFormat == STD_AVC && productId == PRODUCT_ID_521))
    {
        if (pOpenInfo->EncStdParam.waveParam.svcEnable == 1 && pOpenInfo->bitstreamFormat != STD_SVAC)
        {
            VEN_RETURN_ERR(968, RETCODE_UNKNOW_PARAM);
        }
        if (picWidth < W5_MIN_ENC_PIC_WIDTH || picWidth > W5_MAX_ENC_PIC_WIDTH)
        {
            VEN_RETURN_ERR(971, RETCODE_UNKNOW_PARAM);
        }
        if (picHeight < W5_MIN_ENC_PIC_HEIGHT || picHeight > W5_MAX_ENC_PIC_HEIGHT)
        {
            VEN_RETURN_ERR(974, RETCODE_UNKNOW_PARAM);
        }

        if (pOpenInfo->bitstreamFormat == STD_HEVC)
        {
            if (pOpenInfo->EncStdParam.waveParam.profile != HEVC_PROFILE_MAIN && pOpenInfo->EncStdParam.waveParam.profile != HEVC_PROFILE_MAIN10 && pOpenInfo->EncStdParam.waveParam.profile != HEVC_PROFILE_STILLPICTURE)
            {
                VEN_RETURN_ERR(978, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.internalBitDepth > 8 && pOpenInfo->EncStdParam.waveParam.profile == HEVC_PROFILE_MAIN)
            {
                VEN_RETURN_ERR(980, RETCODE_UNKNOW_PARAM);
            }
        }

        if (pOpenInfo->EncStdParam.waveParam.internalBitDepth != 8 && pOpenInfo->EncStdParam.waveParam.internalBitDepth != 10)
        {
            VEN_RETURN_ERR(984, RETCODE_UNKNOW_PARAM);
        }
        if (pOpenInfo->EncStdParam.waveParam.internalBitDepth == 10 && pOpenInfo->EncStdParam.waveParam.profile == HEVC_PROFILE_MAIN)
        {
            VEN_RETURN_ERR(987, RETCODE_UNKNOW_PARAM);
        }

        if (pOpenInfo->bitstreamFormat == STD_SVAC && pOpenInfo->EncStdParam.waveParam.svcEnable == 1 && pOpenInfo->EncStdParam.waveParam.svcMode == 1)
        {
            if (pOpenInfo->EncStdParam.waveParam.gopPresetIdx == PRESET_IDX_IBPBP || pOpenInfo->EncStdParam.waveParam.gopPresetIdx == PRESET_IDX_IBBBP || pOpenInfo->EncStdParam.waveParam.gopPresetIdx == PRESET_IDX_RA_IB)
            {
                VEN_RETURN_ERR(992, RETCODE_UNKNOW_PARAM);
            }
        }

        if (pOpenInfo->EncStdParam.waveParam.decodingRefreshType < 0 || pOpenInfo->EncStdParam.waveParam.decodingRefreshType > 2)
        {
            VEN_RETURN_ERR(996, RETCODE_UNKNOW_PARAM);
        }

        if (pOpenInfo->EncStdParam.waveParam.gopPresetIdx == PRESET_IDX_CUSTOM_GOP)
        {
            if (pOpenInfo->EncStdParam.waveParam.gopParam.customGopSize < 1 || pOpenInfo->EncStdParam.waveParam.gopParam.customGopSize > MAX_GOP_NUM)
            {
                VEN_RETURN_ERR(1000, RETCODE_UNKNOW_PARAM);
            }
        }

        if (pOpenInfo->bitstreamFormat == STD_AVC)
        {
            if (pOpenInfo->EncStdParam.waveParam.customLambdaEnable == 1)
            {
                VEN_RETURN_ERR(1006, RETCODE_UNKNOW_PARAM);
            }
        }
        if (pOpenInfo->EncStdParam.waveParam.constIntraPredFlag != 1 && pOpenInfo->EncStdParam.waveParam.constIntraPredFlag != 0)
        {
            VEN_RETURN_ERR(1009, RETCODE_UNKNOW_PARAM);
        }
        if (pOpenInfo->EncStdParam.waveParam.intraRefreshMode < 0 || pOpenInfo->EncStdParam.waveParam.intraRefreshMode > 4)
        {
            VEN_RETURN_ERR(1012, RETCODE_UNKNOW_PARAM);
        }

        if (pOpenInfo->bitstreamFormat == STD_HEVC)
        {
            if (pOpenInfo->EncStdParam.waveParam.independSliceMode < 0 || pOpenInfo->EncStdParam.waveParam.independSliceMode > 1)
            {
                VEN_RETURN_ERR(1017, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.independSliceMode != 0)
            {
                if (pOpenInfo->EncStdParam.waveParam.dependSliceMode < 0 || pOpenInfo->EncStdParam.waveParam.dependSliceMode > 2)
                {
                    VEN_RETURN_ERR(1021, RETCODE_UNKNOW_PARAM);
                }
            }
        }

        if (pOpenInfo->EncStdParam.waveParam.useRecommendEncParam == 0 || pOpenInfo->EncStdParam.waveParam.useRecommendEncParam == 2 || pOpenInfo->EncStdParam.waveParam.useRecommendEncParam == 3)
        {
            if (pOpenInfo->EncStdParam.waveParam.intraNxNEnable != 0 && pOpenInfo->EncStdParam.waveParam.intraNxNEnable != 1)
            {
                VEN_RETURN_ERR(1031, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.skipIntraTrans != 0 && pOpenInfo->EncStdParam.waveParam.skipIntraTrans != 1)
            {
                VEN_RETURN_ERR(1034, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.scalingListEnable != 0 && pOpenInfo->EncStdParam.waveParam.scalingListEnable != 1)
            {
                VEN_RETURN_ERR(1037, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.tmvpEnable != 0 && pOpenInfo->EncStdParam.waveParam.tmvpEnable != 1)
            {
                VEN_RETURN_ERR(1040, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.wppEnable != 0 && pOpenInfo->EncStdParam.waveParam.wppEnable != 1)
            {
                VEN_RETURN_ERR(1043, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.useRecommendEncParam != 3)
            {
                if (pOpenInfo->EncStdParam.waveParam.maxNumMerge < 0 || pOpenInfo->EncStdParam.waveParam.maxNumMerge > 3)
                {
                    VEN_RETURN_ERR(1047, RETCODE_UNKNOW_PARAM);
                }
            }
            if (pOpenInfo->EncStdParam.waveParam.disableDeblk != 0 && pOpenInfo->EncStdParam.waveParam.disableDeblk != 1)
            {
                VEN_RETURN_ERR(1051, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.disableDeblk == 0 || pOpenInfo->EncStdParam.waveParam.saoEnable != 0)
            {
                if (pOpenInfo->EncStdParam.waveParam.lfCrossSliceBoundaryEnable != 0 && pOpenInfo->EncStdParam.waveParam.lfCrossSliceBoundaryEnable != 1)
                {
                    VEN_RETURN_ERR(1055, RETCODE_UNKNOW_PARAM);
                }
            }
            if (pOpenInfo->EncStdParam.waveParam.disableDeblk == 0)
            {
                if (pOpenInfo->EncStdParam.waveParam.betaOffsetDiv2 < -6 || pOpenInfo->EncStdParam.waveParam.betaOffsetDiv2 > 6)
                {
                    VEN_RETURN_ERR(1060, RETCODE_UNKNOW_PARAM);
                }
                if (pOpenInfo->EncStdParam.waveParam.tcOffsetDiv2 < -6 || pOpenInfo->EncStdParam.waveParam.tcOffsetDiv2 > 6)
                {
                    VEN_RETURN_ERR(1063, RETCODE_UNKNOW_PARAM);
                }
            }
        }

        if (pOpenInfo->EncStdParam.waveParam.losslessEnable != 0 && pOpenInfo->EncStdParam.waveParam.losslessEnable != 1)
        {
            VEN_RETURN_ERR(1068, RETCODE_UNKNOW_PARAM);
        }
        if (pOpenInfo->EncStdParam.waveParam.intraQP < 0 || pOpenInfo->EncStdParam.waveParam.intraQP > 63)
        {
            VEN_RETURN_ERR(1071, RETCODE_UNKNOW_PARAM);
        }
        if (pOpenInfo->bitstreamFormat == STD_SVAC && pOpenInfo->EncStdParam.waveParam.internalBitDepth != 8)
        {
            if (pOpenInfo->EncStdParam.waveParam.intraQP < 1 || pOpenInfo->EncStdParam.waveParam.intraQP > 63)
            {
                VEN_RETURN_ERR(1075, RETCODE_UNKNOW_PARAM);
            }
        }

        if (pOpenInfo->rcEnable != 1 && pOpenInfo->rcEnable != 0)
        {
            VEN_RETURN_ERR(1079, RETCODE_UNKNOW_PARAM);
        }

        if (pOpenInfo->rcEnable == 1)
        {
            if (pOpenInfo->EncStdParam.waveParam.minQpI < 0 || pOpenInfo->EncStdParam.waveParam.minQpI > 63)
            {
                VEN_RETURN_ERR(1084, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.maxQpI < 0 || pOpenInfo->EncStdParam.waveParam.maxQpI > 63)
            {
                VEN_RETURN_ERR(1086, RETCODE_UNKNOW_PARAM);
            }

            if (pOpenInfo->EncStdParam.waveParam.minQpP < 0 || pOpenInfo->EncStdParam.waveParam.minQpP > 63)
            {
                VEN_RETURN_ERR(1089, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.maxQpP < 0 || pOpenInfo->EncStdParam.waveParam.maxQpP > 63)
            {
                VEN_RETURN_ERR(1091, RETCODE_UNKNOW_PARAM);
            }

            if (pOpenInfo->EncStdParam.waveParam.minQpB < 0 || pOpenInfo->EncStdParam.waveParam.minQpB > 63)
            {
                VEN_RETURN_ERR(1094, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.maxQpB < 0 || pOpenInfo->EncStdParam.waveParam.maxQpB > 63)
            {
                VEN_RETURN_ERR(1096, RETCODE_UNKNOW_PARAM);
            }

            if (pOpenInfo->bitstreamFormat == STD_SVAC && pOpenInfo->EncStdParam.waveParam.internalBitDepth != 8)
            {
                if (pOpenInfo->EncStdParam.waveParam.minQpI < 1 || pOpenInfo->EncStdParam.waveParam.minQpI > 63)
                {
                    VEN_RETURN_ERR(1100, RETCODE_UNKNOW_PARAM);
                }
                if (pOpenInfo->EncStdParam.waveParam.maxQpI < 1 || pOpenInfo->EncStdParam.waveParam.maxQpI > 63)
                {
                    VEN_RETURN_ERR(1102, RETCODE_UNKNOW_PARAM);
                }

                if (pOpenInfo->EncStdParam.waveParam.minQpP < 1 || pOpenInfo->EncStdParam.waveParam.minQpP > 63)
                {
                    VEN_RETURN_ERR(1105, RETCODE_UNKNOW_PARAM);
                }
                if (pOpenInfo->EncStdParam.waveParam.maxQpP < 1 || pOpenInfo->EncStdParam.waveParam.maxQpP > 63)
                {
                    VEN_RETURN_ERR(1107, RETCODE_UNKNOW_PARAM);
                }

                if (pOpenInfo->EncStdParam.waveParam.minQpB < 1 || pOpenInfo->EncStdParam.waveParam.minQpB > 63)
                {
                    VEN_RETURN_ERR(1110, RETCODE_UNKNOW_PARAM);
                }
                if (pOpenInfo->EncStdParam.waveParam.maxQpB < 1 || pOpenInfo->EncStdParam.waveParam.maxQpB > 63)
                {
                    VEN_RETURN_ERR(1112, RETCODE_UNKNOW_PARAM);
                }
            }

            if (pOpenInfo->EncStdParam.waveParam.cuLevelRCEnable != 1 && pOpenInfo->EncStdParam.waveParam.cuLevelRCEnable != 0)
            {
                VEN_RETURN_ERR(1116, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.hvsQPEnable != 1 && pOpenInfo->EncStdParam.waveParam.hvsQPEnable != 0)
            {
                VEN_RETURN_ERR(1119, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.hvsQPEnable)
            {
                if (pOpenInfo->EncStdParam.waveParam.maxDeltaQp < 0 || pOpenInfo->EncStdParam.waveParam.maxDeltaQp > 51)
                {
                    VEN_RETURN_ERR(1123, RETCODE_UNKNOW_PARAM);
                }
            }

            if (pOpenInfo->vbvBufferSize < 10 || pOpenInfo->vbvBufferSize > 25000)
            {
                VEN_RETURN_ERR(1130, RETCODE_UNKNOW_PARAM);
            }
        }

        if (pOpenInfo->packedFormat == 1)
        {
            if (pOpenInfo->cbcrInterleave == 1)
            {
                VEN_RETURN_ERR(1135, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->nv21 == 1)
            {
                VEN_RETURN_ERR(1138, RETCODE_UNKNOW_PARAM);
            }
        }

        if (CheckEncCommonParamValid(pOpenInfo) == RETCODE_FAILURE)
        {
            VEN_RETURN_ERR(1142, RETCODE_UNKNOW_PARAM);
        }

        if (CheckEncRcParamValid(pOpenInfo) == RETCODE_FAILURE)
        {
            VEN_RETURN_ERR(1146, RETCODE_UNKNOW_PARAM);
        }

        if (pOpenInfo->EncStdParam.waveParam.gopPresetIdx == PRESET_IDX_CUSTOM_GOP)
        {
            if (CheckEncCustomGopParamValid(pOpenInfo) == RETCODE_FAILURE)
                return RETCODE_UNKNOW_COMMAND;
        }

        if (pOpenInfo->EncStdParam.waveParam.chromaCbQpOffset < -12 || pOpenInfo->EncStdParam.waveParam.chromaCbQpOffset > 12)
        {
            VEN_RETURN_ERR(1155, RETCODE_UNKNOW_PARAM);
        }
        if (pOpenInfo->EncStdParam.waveParam.chromaCrQpOffset < -12 || pOpenInfo->EncStdParam.waveParam.chromaCrQpOffset > 12)
        {
            VEN_RETURN_ERR(1158, RETCODE_UNKNOW_PARAM);
        }
        if (pOpenInfo->EncStdParam.waveParam.intraRefreshMode == 3 && pOpenInfo->EncStdParam.waveParam.intraRefreshArg == 0)
        {
            VEN_RETURN_ERR(1161, RETCODE_UNKNOW_PARAM);
        }

        if (pOpenInfo->bitstreamFormat == STD_HEVC)
        {
            if (pOpenInfo->EncStdParam.waveParam.nrYEnable != 1 && pOpenInfo->EncStdParam.waveParam.nrYEnable != 0)
            {
                VEN_RETURN_ERR(1165, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrCbEnable != 1 && pOpenInfo->EncStdParam.waveParam.nrCbEnable != 0)
            {
                VEN_RETURN_ERR(1168, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrCrEnable != 1 && pOpenInfo->EncStdParam.waveParam.nrCrEnable != 0)
            {
                VEN_RETURN_ERR(1171, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrNoiseEstEnable != 1 && pOpenInfo->EncStdParam.waveParam.nrNoiseEstEnable != 0)
            {
                VEN_RETURN_ERR(1174, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrNoiseSigmaY > 255)
            {
                VEN_RETURN_ERR(1177, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrNoiseSigmaCb > 255)
            {
                VEN_RETURN_ERR(1180, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrNoiseSigmaCr > 255)
            {
                VEN_RETURN_ERR(1183, RETCODE_UNKNOW_PARAM);
            }

            if (pOpenInfo->EncStdParam.waveParam.nrIntraWeightY > 31)
            {
                VEN_RETURN_ERR(1186, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrIntraWeightCb > 31)
            {
                VEN_RETURN_ERR(1189, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrIntraWeightCr > 31)
            {
                VEN_RETURN_ERR(1192, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrInterWeightY > 31)
            {
                VEN_RETURN_ERR(1195, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrInterWeightCb > 31)
            {
                VEN_RETURN_ERR(1198, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.nrInterWeightCr > 31)
            {
                VEN_RETURN_ERR(1201, RETCODE_UNKNOW_PARAM);
            }
            if ((pOpenInfo->EncStdParam.waveParam.nrYEnable == 1 || pOpenInfo->EncStdParam.waveParam.nrCbEnable == 1 || pOpenInfo->EncStdParam.waveParam.nrCrEnable == 1) && (pOpenInfo->EncStdParam.waveParam.losslessEnable == 1))
            {
                VEN_RETURN_ERR(1204, RETCODE_UNKNOW_PARAM);
            }
        }
        else if (pOpenInfo->bitstreamFormat == STD_SVAC)
        {
            pOpenInfo->EncStdParam.waveParam.decodingRefreshType = 0;
            pOpenInfo->EncStdParam.waveParam.customLambdaEnable = 0;
            pOpenInfo->EncStdParam.waveParam.customMDEnable = 0;
            pOpenInfo->EncStdParam.waveParam.maxNumMerge = 0;

            if (pOpenInfo->EncStdParam.waveParam.chromaAcQpOffset < -3 || pOpenInfo->EncStdParam.waveParam.chromaAcQpOffset > 3)
            {
                VEN_RETURN_ERR(1216, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.chromaDcQpOffset < -3 || pOpenInfo->EncStdParam.waveParam.chromaDcQpOffset > 3)
            {
                VEN_RETURN_ERR(1219, RETCODE_UNKNOW_PARAM);
            }
            if (pOpenInfo->EncStdParam.waveParam.lumaDcQpOffset < -3 || pOpenInfo->EncStdParam.waveParam.lumaDcQpOffset > 3)
            {
                VEN_RETURN_ERR(1222, RETCODE_UNKNOW_PARAM);
            }
        }
    }

    if (pOpenInfo->linear2TiledEnable == 1)
    {
        if (pOpenInfo->linear2TiledMode != FF_FRAME && pOpenInfo->linear2TiledMode != FF_FIELD)
        {
            VEN_RETURN_ERR(1228, RETCODE_UNKNOW_PARAM);
        }
    }

    return RETCODE_SUCCESS;
}

RetType ProductVpuEncFiniSeq(CodecInst *instance)
{
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    switch (instance->productId)
    {
    case PRODUCT_ID_521:
        ret = Wave5VpuEncFiniSeq(instance);
        break;
    case PRODUCT_ID_512:
    case PRODUCT_ID_515:
    case PRODUCT_ID_511:
        ret = RETCODE_NOT_SUPPORTED_FEATURE;
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
        break;
    }
    return ret;
}

RetType ProductVpuEncSetup(CodecInst *instance)
{
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    switch (instance->productId)
    {
    case PRODUCT_ID_512:
    case PRODUCT_ID_515:
    case PRODUCT_ID_521:
    case PRODUCT_ID_511:
        ret = RETCODE_NOT_SUPPORTED_FEATURE;
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
        break;
    }
    return ret;
}

RetType ProductVpuEncode(CodecInst *instance, EncParam *param)
{
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    switch (instance->productId)
    {
    case PRODUCT_ID_521:
        ret = Wave5VpuEncode(instance, param);
        break;
    case PRODUCT_ID_512:
    case PRODUCT_ID_515:
    case PRODUCT_ID_511:
        ret = RETCODE_NOT_SUPPORTED_FEATURE;
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
        break;
    }
    return ret;
}

RetType ProductVpuEncGetResult(CodecInst *instance, EncOutputInfo *result)
{
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    switch (instance->productId)
    {
    case PRODUCT_ID_521:
        ret = Wave5VpuEncGetResult(instance, result);
        break;
    case PRODUCT_ID_512:
    case PRODUCT_ID_515:
    case PRODUCT_ID_511:
        ret = RETCODE_NOT_SUPPORTED_FEATURE;
        break;
    default:
        ret = RETCODE_NOT_FOUND_VPU_DEVICE;
        break;
    }
    return ret;
}

RetType ProductVpuEncGiveCommand(CodecInst *instance, CodecCommand cmd, void *param)
{
    RetType ret = RETCODE_NOT_SUPPORTED_FEATURE;

    ret = Wave5VpuEncGiveCommand(instance, cmd, param);

    return ret;
}

RetType ProductVpuEncInitSeq(CodecInst *instance)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = instance->productId;

    switch (productId)
    {
    case PRODUCT_ID_521:
        ret = Wave5VpuEncInitSeq(instance);
        break;
    }

    return ret;
}

RetType ProductVpuEncGetSeqInfo(CodecInst *instance, EncInitInfo *info)
{
    int productId;
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    productId = instance->productId;

    switch (productId)
    {
    case PRODUCT_ID_521:
        ret = Wave5VpuEncGetSeqInfo(instance, info);
        break;
    }

    return ret;
}
