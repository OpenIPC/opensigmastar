#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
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

#define VPU_INVALID_PRODUCT(id) \
    do \
    { \
        if (ven_log_filters[0xf].log_level >= 0) \
            CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, id); \
    } while (0)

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
RetType ProductVpuDecUpdateFrameBuffer(CodecInst *instance, FrameBuffer_t *fbcFb, FrameBuffer_t *linearFb, uint32 mvColIndex, uint32 picWidth, uint32 picHeight);
int32 ProductCalculateFrameBufSize(CodecInst *inst, int32 productId, int32 stride, int32 height, TiledMapType mapType, FormatFrmBuffer format, uint32 interleave, DramCfg *pDramCfg);
int32 ProductCalculateAuxBufferSize(AUX_BUF_TYPE type, CodStd codStd, int32 width, int32 height);
RetType ProductClrDispFlag(CodecInst *instance, uint32 index);
RetType ProductSetDispFlag(CodecInst *instance, uint32 index);
RetType ProductVpuGetBandwidth(CodecInst *instance, VPUBWData *data);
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
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(productId);
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 2 ... 7:
            ret = Wave5VpuGetVersion(coreIdx, versionInfo, revision);
            break;
        default:
            ret = RETCODE_NOT_FOUND_VPU_DEVICE;
    }
    return ret;
}

RetType ProductVpuGetProductInfo(uint32 coreIdx, VpuAttr *attr)
{
    RetType RVar1;

    if (coreIdx == 0)
    {
        if (s_ProductIds[0] - 2U < 6)
        {
            memcpy(attr,g_VpuCoreAttributes,0x94);
            RVar1 = RETCODE_SUCCESS;
        }
        else
        {
            RVar1 = RETCODE_NOT_FOUND_VPU_DEVICE;
        }
    }
    else
    {
        RVar1 = RETCODE_UNKNOW_PARAM;
    }
    return RVar1;
}

RetType ProductVpuInit(uint32 coreIdx, void *firmware, uint32 size)
{
    RetType ret = RETCODE_SUCCESS;

    switch (s_ProductIds[coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[coreIdx]);
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 2 ... 7:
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

    switch (s_ProductIds[coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[coreIdx]);
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 2 ... 7:
            ret = Wave5VpuReInit(coreIdx, firmware, size);
            break;
        default:
            ret = RETCODE_NOT_FOUND_VPU_DEVICE;
    }
    return ret;
}

uint32 ProductVpuIsInit(uint32 coreIdx)
{
    int iVar2;

    iVar2 = s_ProductIds[coreIdx];
    if (iVar2 == 8)
    {
        ProductVpuScan(coreIdx);
        iVar2 = s_ProductIds[coreIdx];
    }
    if (iVar2 < 2)
    {
        if ((-1 < iVar2) && (-1 < ven_log_filters[0xf].log_level))
            CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, iVar2);
    }
    else if (iVar2 - 2U < 6)
        return Wave5VpuIsInit(coreIdx);
    return 0;
}

int32 ProductVpuIsBusy(uint32 coreIdx)
{
    int32 busy;

    switch (s_ProductIds[coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[coreIdx]);
            busy = 0;
            break;
        case 2 ... 7:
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
    int flag = -1;

    switch (s_ProductIds[instance->coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[instance->coreIdx]);
            break;
        case 2 ... 7:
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
    RetType ret = RETCODE_SUCCESS;

    switch (s_ProductIds[coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[coreIdx]);
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 2 ... 7:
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
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    switch (s_ProductIds[coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[coreIdx]);
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 2 ... 7:
            ret = Wave5VpuSleepWake(coreIdx, iSleepWake, (void *)code, size, 0);
            break;
    }
    return ret;
}

RetType ProductVpuClearInterrupt(uint32 coreIdx, uint32 flags)
{
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    switch (s_ProductIds[coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[coreIdx]);
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 2 ... 7:
            ret = Wave5VpuClearInterrupt(coreIdx, flags);
            break;
    }
    return ret;
}

RetType ProductVpuDecBuildUpOpenParam(CodecInst *pCodec, DecOpenInfo *param)
{
    RetType ret = RETCODE_NOT_FOUND_VPU_DEVICE;

    switch (s_ProductIds[pCodec->coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[pCodec->coreIdx]);
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 2:
        case 4 ... 7:
            ret = Wave5VpuBuildUpDecParam(pCodec, param);
            break;
    }
    return ret;
}

PhyAddr ProductVpuDecGetRdPtr(CodecInst *instance)
{
    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar2;
    PhyAddr local_c;
    paVar2 = instance->CodecInfo;
    if (s_ProductIds[instance->coreIdx] != 2 && s_ProductIds[instance->coreIdx] - 4U >= 4)
    {
        local_c = codec3_read_register (instance->coreIdx,(paVar2->encInfo).frameBufPool[7].sourceLBurstEn);
    }
    else if (Wave5VpuDecGetRdPtr(instance,&local_c) != RETCODE_SUCCESS)
    {
        local_c = (paVar2->encInfo).frameBufPool[7].stride;
    }
    else
        (paVar2->encInfo).frameBufPool[7].stride = local_c;
    return local_c;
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
    RetType ret = RETCODE_NOT_SUPPORTED_FEATURE;

    switch (s_ProductIds[pCodec->coreIdx])
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(s_ProductIds[pCodec->coreIdx]);
            break;
        case PRODUCT_ID_521:
            ret = Wave5VpuBuildUpEncParam(pmhalHandle, pCodec, param);
            break;
        default:
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
    }
    return ret;
}

RetType ProductCheckDecOpenParam(DecOpenInfo *param)
{
    char *pcVar1;
    u32 uVar2;
    EndianMode EVar3;

    if (param == NULL || param->coreIdx != 0 || (param->bitstreamBuffer & 7) != 0 || param->bitstreamMode == BS_MODE_INTERRUPT && ((param->bitstreamBufferSize & 0x3ffU) != 0 || 0x3ff >= param->bitstreamBufferSize) || (1 >= s_ProductIds[0] - 2U || 3 >= s_ProductIds[0] - 4U) && param->virtAxiID >= 0x11 || (1 << (param->bitstreamMode & 0xff) & g_VpuCoreAttributes[0].supportBitstreamMode) == 0 || (1 << (param->bitstreamFormat & 0xff) & g_VpuCoreAttributes[0].supportDecoders) == 0)
        return RETCODE_UNKNOW_PARAM;
    EVar3 = param->frameEndian;
    if ((1 << (EVar3 & 0xff) & g_VpuCoreAttributes[0].supportEndianMask) == 0)
    {
        if (ven_log_filters[0xf].log_level < 4)
            return RETCODE_UNKNOW_PARAM;
        uVar2 = 0x205;
        pcVar1 = "[ven-d][%s] %s:%d Invalid frame endian(%d)\n";
    }
    else
    {
        EVar3 = param->streamEndian;
        if ((1 << (EVar3 & 0xff) & g_VpuCoreAttributes[0].supportEndianMask) != 0)
        {
            if (param->wtlEnFlag != 0)
            {
                if (g_VpuCoreAttributes[0].supportWTL == 0)
                    return RETCODE_NOT_SUPPORTED_FEATURE;
                if ((u32)s_ProductIds[0] < 2)
                {
                    if (ven_log_filters[0xf].log_level < 0)
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, s_ProductIds[0]);
                    return RETCODE_NOT_SUPPORTED_FEATURE;
                }
            }
            if (param->tiled2LineEnFlag != 0 && g_VpuCoreAttributes[0].supportTiled2Linear == 0)
                return RETCODE_NOT_SUPPORTED_FEATURE;
            if (param->mp4DeblkEnable != 0)
                return RETCODE_UNKNOW_PARAM;
            if (param->mp4Class != 0)
                return RETCODE_UNKNOW_PARAM;
            if (param->avcExtension != 0)
                return RETCODE_UNKNOW_PARAM;
            if (param->tiled2LineMode != 0)
                return RETCODE_UNKNOW_PARAM;
            return RETCODE_SUCCESS;
        }
        if (ven_log_filters[0xf].log_level < 4)
            return RETCODE_UNKNOW_PARAM;
        uVar2 = 0x20b;
        pcVar1 = "[ven-d][%s] %s:%d Invalid stream endian(%d)\n";
    }
    CamOsPrintf(pcVar1,ven_log_filters[0xf].tag_str,__FUNCTION__,uVar2,EVar3);
    return RETCODE_UNKNOW_PARAM;
}

RetType ProductVpuDecInitSeq(CodecInst *instance)
{
    switch (instance->productId)
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(instance->productId);
            return RETCODE_NOT_SUPPORTED_FEATURE;
        case 2:
        case 4 ... 7:
            return Wave5VpuDecInitSeq(instance);
        default:
            return RETCODE_NOT_FOUND_VPU_DEVICE;
    }
}

RetType ProductVpuDecFiniSeq(CodecInst *instance)
{
    RetType RVar1;

    switch (instance->productId)
    {
        case 0:
        case 1:
            if (-1 < ven_log_filters[0xf].log_level)
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, instance->productId);
            RVar1 = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 2:
        case 4:
        case 6:
        case 7:
            return Wave5VpuDecFiniSeq(instance);
        default:
            RVar1 = RETCODE_NOT_FOUND_VPU_DEVICE;
    }
    return RVar1;
}

RetType ProductVpuDecGetSeqInfo(CodecInst *instance, DecInitParam *info)
{
    switch (instance->productId)
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(instance->productId);
            return RETCODE_NOT_SUPPORTED_FEATURE;
        case 2:
        case 4 ... 7:
            return Wave5VpuDecGetSeqInfo(instance,info);
        default:
            return RETCODE_NOT_FOUND_VPU_DEVICE;
    }
}

RetType ProductVpuDecCheckCapability(CodecInst *instance)
{
    VpuAttr *pAttr = &g_VpuCoreAttributes[instance->coreIdx];

    if ((pAttr->supportDecoders & (1 << (&instance->CodecInfo->decInfo)->openInfo.bitstreamFormat)) == 0)
        return RETCODE_NOT_SUPPORTED_FEATURE;
    switch (instance->productId)
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(instance->productId);
            return RETCODE_NOT_SUPPORTED_FEATURE;
        case 2:
        case 4 ... 7:
            if ((&instance->CodecInfo->decInfo)->mapType == LINEAR_FRAME_MAP || (&instance->CodecInfo->decInfo)->mapType == COMPRESSED_FRAME_MAP || (&instance->CodecInfo->decInfo)->mapType == COMPRESSED_FRAME_MAP_DUAL_CORE_8BIT || (&instance->CodecInfo->decInfo)->mapType == COMPRESSED_FRAME_MAP_DUAL_CORE_10BIT)
                break;
            return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    return RETCODE_SUCCESS;
}

RetType ProductVpuDecode(CodecInst *instance, DecParam *option)
{
    switch (instance->productId)
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(instance->productId);
            return RETCODE_NOT_SUPPORTED_FEATURE;
        case 2:
        case 4 ... 7:
            return Wave5VpuDecode(instance,option);
        default:
            return RETCODE_NOT_FOUND_VPU_DEVICE;
    }
}

RetType ProductVpuDecGetResult(CodecInst *instance, DecOutputInfo *result)
{
    switch (instance->productId)
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(instance->productId);
            return RETCODE_NOT_SUPPORTED_FEATURE;
        case 2:
        case 4 ... 7:
            return Wave5VpuDecGetResult(instance,result);
        default:
            return RETCODE_NOT_FOUND_VPU_DEVICE;
    }
}

RetType ProductVpuDecFlush(CodecInst *instance, FramebufferIndex *retIndexes, uint32 size)
{
    int iVar2;

    iVar2 = instance->productId;
    if (iVar2 == 2 || 3 >= iVar2 - 4U)
        return Wave5VpuDecFlush(instance,retIndexes,size);
    if (-1 < ven_log_filters[0xf].log_level)
        CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, iVar2);
    return RETCODE_NOT_SUPPORTED_FEATURE;
}

RetType ProductVpuDecSetBitstreamFlag(CodecInst *instance, uint32 running, int32 size)
{
    uint32 eos;

    switch (instance->productId)
    {
        case 0:
        case 1:
            VPU_INVALID_PRODUCT(instance->productId);
            return RETCODE_NOT_SUPPORTED_FEATURE;
        case 2:
        case 4 ... 7:
            eos = ((size < 1) && ((size == -2) == 0)) ? (uint32)(size == 0) : (instance->CodecInfo->encInfo).frameBufPool[7].height;
            return Wave5VpuDecSetBitstreamFlag(instance,running,eos,(size == -2));
        default:
            return RETCODE_NOT_FOUND_VPU_DEVICE;
    }
}

RetType ProductVpuAllocateFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, int32 num, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrInterleave, uint32 nv21, int32 endian, vpuBuffer_t *vb, int32 gdiIndex, FramebufferAllocType fbType)
{
    uint32 uVar1;
    int iVar2;
    RetType RVar3;
    int32 iVar4;
    int iVar5;
    EncOpenInfo *pEVar6;
    FrameBuffer_t *pFVar7;
    u32 uVar8;
    uint32 uVar9;
    int iVar10;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar11;
    uint32 local_54;
    vpuBuffer_t vpuBufFrame;
    FrameBufInfo fbInfo;
    paVar11 = inst->CodecInfo;
    memset(&vpuBufFrame,0,0x10);
    memset(&fbInfo,0,0x10);
    if (inst->codecMode == 0x16)
    {
        uVar8 = height + 0x3fU & 0xffffffc0;
        local_54 = CalcLumaSize(inst,inst->productId,stride,uVar8,format,cbcrInterleave,mapType, NULL);
    }
    else
    {
        local_54 = CalcLumaSize(inst,inst->productId,stride,height,format,cbcrInterleave,mapType, NULL);
        uVar8 = height;
    }
    uVar1 = CalcChromaSize(inst,inst->productId,stride,uVar8,format,cbcrInterleave,mapType, NULL);
    uVar9 = cbcrInterleave;
    if (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType)
        uVar9 = 1;
    iVar5 = 0;
    pFVar7 = fbArr;
    iVar10 = endian;
    if (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType)
        iVar10 = 0x10;
    for (; iVar5 < num; iVar5 = iVar5 + 1)
    {
        if (pFVar7->updateFbInfo == 1)
        {
            pFVar7->updateFbInfo = 0;
            pFVar7->stride = stride;
            pFVar7->height = height;
            pFVar7->myIndex = gdiIndex + iVar5;
            pFVar7->mapType = mapType;
            pFVar7->format = format;
            pFVar7->cbcrInterleave = uVar9;
            pFVar7->nv21 = nv21;
            pFVar7->endian = iVar10;
            pFVar7->lumaBitDepth = (paVar11->encInfo).frameBufPool[2].endian;
            iVar2 = (paVar11->encInfo).frameBufPool[2].myIndex;
            pFVar7->sourceLBurstEn = 0;
            pFVar7->chromaBitDepth = iVar2;
            if (((inst->codecMode & 0xfffffffdU) == 1) || (inst->codecMode == 0x21))
            {
                pFVar7->lumaBitDepth = (((paVar11->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                pFVar7->chromaBitDepth = (((paVar11->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
            }
        }
        pFVar7 = pFVar7 + 1;
    }
    if (inst->codecMode == 0x20)
    {
        if ((paVar11->encInfo).frameBufPool[3].width != 1)
            goto LAB_0006e65c;
        if (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType)
        {
            uVar8 = ((paVar11->decInfo).InitParam.picWidth >> 1) + 0x7fU & 0xffffff80;
            if (8 < (paVar11->decInfo).InitParam.lumaBitdepth)
            {
                iVar10 = uVar8 * 5;
                if (iVar10 < 0)
                    iVar10 = iVar10 + 3;
                uVar8 = iVar10 >> 2;
            }
            pFVar7 = fbArr + num;
            for (iVar4 = num; iVar4 < num * 2; iVar4 = iVar4 + 1)
            {
                if (pFVar7->updateFbInfo == 1)
                {
                    pFVar7->updateFbInfo = 0;
                    pFVar7->stride = uVar8;
                    pFVar7->myIndex = gdiIndex + iVar4;
                    iVar10 = (paVar11->decInfo).InitParam.picHeight;
                    pFVar7->mapType = COMPRESSED_FRAME_MAP_SVAC_SVC_BL;
                    pFVar7->cbcrInterleave = 1;
                    pFVar7->height = (iVar10 >> 1) + 0x7fU & 0xffffff80;
                    pFVar7->format = format;
                    pFVar7->nv21 = nv21;
                    pFVar7->endian = endian;
                    pFVar7->lumaBitDepth = (paVar11->encInfo).frameBufPool[2].endian;
                    iVar10 = (paVar11->encInfo).frameBufPool[2].myIndex;
                    pFVar7->sourceLBurstEn = 0;
                    pFVar7->chromaBitDepth = iVar10;
                }
                pFVar7 = pFVar7 + 1;
            }
            goto LAB_0006e50c;
        }
    }
    else
    {
    LAB_0006e50c:
        if ((inst->codecMode == 0x21) && (pEVar6 = (paVar11->encInfo).openInfo, (pEVar6->EncStdParam).waveParam.svcEnable == 1))
        {
            if (mapType < COMPRESSED_FRAME_MAP)
                goto LAB_0006e662;
            iVar10 = pEVar6->picWidthBL;
            if (8 < (pEVar6->EncStdParam).mp4Param.mp4Verid)
            {
                uVar8 = (iVar10 + 0xfU & 0xfffffff0) * 5 + 0x1f & 0xffffffe0;
                if ((int)uVar8 < 0)
                    uVar8 = uVar8 + 3;
                iVar10 = (int)uVar8 >> 2;
            }
            pFVar7 = fbArr + num;
            for (iVar4 = num; iVar4 < num * 2; iVar4 = iVar4 + 1)
            {
                if (pFVar7->updateFbInfo == 1)
                {
                    pFVar7->updateFbInfo = 0;
                    pFVar7->myIndex = gdiIndex + iVar4;
                    pFVar7->stride = iVar10 + 0x1fU & 0xffffffe0;
                    iVar5 = ((paVar11->encInfo).openInfo)->picHeightBL;
                    pFVar7->mapType = COMPRESSED_FRAME_MAP_SVAC_SVC_BL;
                    pFVar7->cbcrInterleave = 1;
                    pFVar7->height = iVar5;
                    pFVar7->format = format;
                    pFVar7->nv21 = nv21;
                    pFVar7->endian = endian;
                    pFVar7->lumaBitDepth = (((paVar11->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                    iVar5 = (((paVar11->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                    pFVar7->sourceLBurstEn = 0;
                    pFVar7->chromaBitDepth = iVar5;
                    if (inst->codecMode == 0x21)
                    {
                        pFVar7->endian = 0x10;
                        pFVar7->lumaBitDepth = (((paVar11->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                        pFVar7->chromaBitDepth = (((paVar11->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                    }
                }
                pFVar7 = pFVar7 + 1;
            }
        }
    LAB_0006e65c:
        if (COMPRESSED_FRAME_MAP_DUAL_CORE_10BIT < mapType)
        {
            RVar3 = RETCODE_SUCCESS;
            goto LAB_0006e7b4;
        }
    }
LAB_0006e662:
    RVar3 = RETCODE_SUCCESS;
    if (((1 << (mapType & 0xff) & 0x1a0201U) != 0) && (RVar3 = UpdateFrameBufferAddr (mapType,fbArr,num,local_54,uVar1, ((paVar11->encInfo).openInfo)->reservedBufSize), RVar3 == RETCODE_SUCCESS))
    {
        if ((inst->codecMode == 0x20) && (((paVar11->encInfo).frameBufPool[3].width == 1 && (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType))))
        {
            uVar8 = ((paVar11->decInfo).InitParam.picWidth >> 1) + 0x7fU & 0xffffff80;
            if (8 < (paVar11->decInfo).InitParam.lumaBitdepth)
            {
                iVar10 = uVar8 * 5;
                if (iVar10 < 0)
                    iVar10 = iVar10 + 3;
                uVar8 = iVar10 >> 2;
            }
            uVar9 = CalcLumaSize(inst,inst->productId,uVar8, ((paVar11->decInfo).InitParam.picHeight >> 1) + 0x7fU & 0xffffff80,format ,cbcrInterleave,mapType,NULL);
            uVar1 = CalcChromaSize(inst,inst->productId,uVar8, ((paVar11->decInfo).InitParam.picHeight >> 1) + 0x7fU & 0xffffff80, format,cbcrInterleave,mapType,NULL);
            RVar3 = UpdateFrameBufferAddr(COMPRESSED_FRAME_MAP_SVAC_SVC_BL,fbArr + num,num,uVar9,uVar1,0);
        }
        if (((inst->codecMode == 0x21) && (pEVar6 = (paVar11->encInfo).openInfo, (pEVar6->EncStdParam).waveParam.svcEnable == 1)) && (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType))
        {
            iVar10 = pEVar6->picWidthBL;
            if (8 < (pEVar6->EncStdParam).mp4Param.mp4Verid)
            {
                uVar8 = (iVar10 + 0xfU & 0xfffffff0) * 5 + 0x1f & 0xffffffe0;
                if ((int)uVar8 < 0)
                    uVar8 = uVar8 + 3;
                iVar10 = (int)uVar8 >> 2;
            }
            uVar8 = iVar10 + 0x1fU & 0xffffffe0;
            uVar9 = CalcLumaSize(inst,inst->productId,uVar8,pEVar6->picHeightBL,format,cbcrInterleave, mapType,NULL);
            uVar1 = CalcChromaSize(inst,inst->productId,uVar8,((paVar11->encInfo).openInfo)->picHeightBL, format,cbcrInterleave,mapType,NULL);
            RVar3 = UpdateFrameBufferAddr(COMPRESSED_FRAME_MAP_SVAC_SVC_BL,fbArr + num,num,uVar9,uVar1,0);
        }
    }
LAB_0006e7b4:
    for (iVar10 = 0; iVar10 < num; iVar10 = iVar10 + 1)
    {
        if ((((inst->codecMode & 0xfffffffdU) == 1) || (inst->codecMode == 0x21)) && ((gdiIndex != 0 && (3 < ven_log_filters[0xf].log_level))))
            CamOsPrintf("[ven-d][%s] SOURCE FB[%02d] Y(0x%08x), Cb(0x%08x), Cr(0x%08x)\n", ven_log_filters[0xf].tag_str, iVar10, fbArr->bufY, fbArr->bufCb, fbArr->bufCr);
        fbArr = fbArr + 1;
    }
    return RVar3;
}

RetType ProductVpuRegisterFramebuffer(void *pMhalHanle, CodecInst *instance)
{
    RetType RVar1;
    uint32 count;
    u32 uVar2;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    int iVar4;
    if ((u32)instance->productId < 2)
    {
        if (ven_log_filters[0xf].log_level < 0)
            return RETCODE_NOT_SUPPORTED_FEATURE;
        CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, instance->productId);
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    uVar2 = instance->codecMode;
    paVar3 = instance->CodecInfo;
    if (uVar2 < 0x19)
    {
        if (-1 < (int)((0x1400005U >> (uVar2 & 0xff)) << 0x1f))
            goto LAB_0006e980;
    }
    else if (uVar2 != 0x20)
    {
    LAB_0006e980:
        if ((paVar3->encInfo).mapType >= COMPRESSED_FRAME_MAP)
        {
            if ((uVar2 == 0x21) && ((((paVar3->encInfo).openInfo)->EncStdParam).waveParam.svcEnable == 1))
            {
                count = (paVar3->decInfo).frameBufPool[0x36].lumaBitDepth;
                Wave5VpuEncRegisterFramebuffer (pMhalHanle,instance,(paVar3->encInfo).frameBufPool + count, COMPRESSED_FRAME_MAP_SVAC_SVC_BL,count);
            }
            return Wave5VpuEncRegisterFramebuffer (pMhalHanle,instance,(paVar3->encInfo).frameBufPool,COMPRESSED_FRAME_MAP, (paVar3->decInfo).frameBufPool[0x36].lumaBitDepth);
        }
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    if ((paVar3->decInfo).mapType < 0x11)
        return RETCODE_NOT_SUPPORTED_FEATURE;
    if ((paVar3->decInfo).wtlEnFlag == 1)
    {
        iVar4 = ((u32)(paVar3->encInfo).frameBufPool[8].height < 0x11) ? 0 : (paVar3->decInfo).fbsForDecNum;
        if ((uVar2 == 0x20) && ((paVar3->encInfo).frameBufPool[3].width == 1))
            iVar4 = (paVar3->decInfo).fbsForDecNum << 1;
        RVar1 = Wave5VpuDecRegisterFramebuffer (instance,(FrameBuffer_t *)((int)paVar3 + iVar4 * 0x54 + 0x304), LINEAR_FRAME_MAP,(paVar3->decInfo).fbsForWtlNum);
        if (RVar1 != RETCODE_SUCCESS)
            return RVar1;
        if (iVar4 == 0)
        {
            iVar4 = (paVar3->decInfo).fbsForDecNum;
            goto LAB_0006e938;
        }
    }
    iVar4 = 0;
LAB_0006e938:
    RVar1 = Wave5VpuDecRegisterFramebuffer (instance,(FrameBuffer_t *)((int)paVar3 + iVar4 * 0x54 + 0x304), COMPRESSED_FRAME_MAP,(paVar3->decInfo).fbsForDecNum);
    if (RVar1 != RETCODE_SUCCESS)
        return RVar1;
    if (instance->codecMode == 0x20)
    {
        if ((paVar3->encInfo).frameBufPool[3].width == 1)
            return Wave5VpuDecRegisterFramebuffer (instance,(FrameBuffer_t *) ((int)paVar3 + (paVar3->decInfo).fbsForDecNum * 0x54 + 0x304), COMPRESSED_FRAME_MAP_SVAC_SVC_BL,(paVar3->decInfo).fbsForDecNum);
        return RETCODE_SUCCESS;
    }
    return RETCODE_SUCCESS;
}

RetType ProductVpuDecUpdateFrameBuffer(CodecInst *instance, FrameBuffer_t *fbcFb, FrameBuffer_t *linearFb, uint32 mvColIndex, uint32 picWidth, uint32 picHeight)
{
    RetType RVar1;

    if (instance->productId - 2U >= 2 && instance->productId - 4U >= 4)
        return RETCODE_NOT_SUPPORTED_FEATURE;
    LockCore(instance->coreIdx);
    RVar1 = Wave5VpuDecUpdateFramebuffer(instance,fbcFb,linearFb,mvColIndex,picWidth,picHeight);
    UnlockCore(instance->coreIdx);
    return RVar1;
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
            else
                size = (codStd == STD_HEVC) ? WAVE5_DEC_HEVC_MVCOL_BUF_SIZE(width, height) : (codStd == STD_VP9) ? WAVE5_DEC_VP9_MVCOL_BUF_SIZE(width, height) : (codStd == STD_AVS2) ? WAVE5_DEC_AVS2_MVCOL_BUF_SIZE(width, height) : 0;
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
    RetType RVar1;

    if (data == NULL)
    {
        return RETCODE_UNKNOW_PARAM;
    }
    if (1 < instance->productId)
    {
        RVar1 = Wave5VpuGetBwReport(instance,data);
        return RVar1;
    }
    return RETCODE_UNKNOW_COMMAND;
}

RetType ProductVpuGetDebugInfo(CodecInst *instance, VPUDebugInfo *info)
{
    RetType RVar1;

    if (info == NULL)
    {
        return RETCODE_UNKNOW_PARAM;
    }
    if (1 < instance->productId)
    {
        RVar1 = Wave5VpuGetDebugInfo(instance,info);
        return RVar1;
    }
    return RETCODE_UNKNOW_COMMAND;
}

RetType ProductVpuGetSrcBufFlag(CodecInst *instance, uint32 *flag)
{
    if (instance->productId < PRODUCT_ID_521)
        return RETCODE_UNKNOW_COMMAND;

    return Wave5VpuGetSrcBufFlag(instance, flag);
}

RetType ProductCheckEncOpenParam(EncOpenInfo *pOpenInfo)
{
    uint32 uVar1;
    u32 uVar2;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;
    u32 uVar8;
    u32 uVar10;
    u32 uVar11;
    bool bVar12;
    bool bVar13;

    if (pOpenInfo == NULL)
        return RETCODE_UNKNOW_PARAM;
    if (pOpenInfo->coreIdx != 0)
        return RETCODE_UNKNOW_PARAM;
    if (pOpenInfo->bitstreamFormat != STD_AVC)
    {
        if (pOpenInfo->bitstreamFormat == STD_HEVC)
        {
            iVar6 = pOpenInfo->srcBitDepth;
            uVar1 = g_VpuCoreAttributes[0].supportHEVC10bitEnc;
            goto joined_r0x0006ec04;
        }
    }
    else
    {
        iVar6 = pOpenInfo->srcBitDepth;
        uVar1 = g_VpuCoreAttributes[0].supportAVC10bitEnc;
    joined_r0x0006ec04:
        if ((iVar6 == 10) && (uVar1 != 1))
            return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    if ((1 << (pOpenInfo->bitstreamFormat & 0xff) & g_VpuCoreAttributes[0].supportEncoders) == 0)
        return RETCODE_NOT_SUPPORTED_FEATURE;
    if (pOpenInfo->ringBufEnFlag == 1)
    {
        if ((pOpenInfo->bitstreamBuffer & 7) != 0)
            return RETCODE_UNKNOW_PARAM;
        if (s_ProductIds[0] == 6)
        {
            if (pOpenInfo->bitstreamBuffer & 0xf)
                return RETCODE_UNKNOW_PARAM;
            if (pOpenInfo->bitstreamBufferSize < 0x10000)
                return RETCODE_UNKNOW_PARAM;
        }
        if (pOpenInfo->bitstreamBufferSize & 0x3ff)
            return RETCODE_UNKNOW_PARAM;
        if (pOpenInfo->bitstreamBufferSize < 0x400)
            return RETCODE_UNKNOW_PARAM;
    }
    if (pOpenInfo->frameRateInfo == 0)
        return RETCODE_UNKNOW_PARAM;
    if (pOpenInfo->bitstreamFormat == STD_AVC)
    {
        if (s_ProductIds[0] != 0)
            goto LAB_0006ec2a;
        bVar13 = 0x7ffff < pOpenInfo->bitRate;
        bVar12 = pOpenInfo->bitRate == 0x80000;
    }
    else
    {
        if ((pOpenInfo->bitstreamFormat != STD_HEVC) && (pOpenInfo->bitstreamFormat != STD_SVAC))
        {
            if (0x7fff >= pOpenInfo->bitRate)
                goto LAB_0006ec2a;
            return RETCODE_UNKNOW_PARAM;
        }
        if (s_ProductIds[0] != 6)
            goto LAB_0006ec2a;
        bVar13 = 699999999 < pOpenInfo->bitRate;
        bVar12 = pOpenInfo->bitRate == 700000000;
    }
    if (bVar13 && !bVar12)
        return RETCODE_UNKNOW_PARAM;
LAB_0006ec2a:
    if ((u32)pOpenInfo->frameSkipDisable >= 2 || (uVar4 = (pOpenInfo->sliceMode).sliceMode, uVar4 >= 2) || uVar4 == 1 && ((uVar4 = (pOpenInfo->sliceMode).sliceSizeMode, uVar4 >= 2) || uVar4 == 1 && (pOpenInfo->sliceMode).sliceSize == 0) || -1 >= pOpenInfo->intraRefreshNum || (u32)pOpenInfo->MEUseZeroPmv >= 2 || (u32)pOpenInfo->intraCostWeight >= 0xffff)
        return RETCODE_UNKNOW_PARAM;
    if (s_ProductIds[0] == 0)
    {
        if (4 < (u32)pOpenInfo->MESearchRangeX)
            return RETCODE_UNKNOW_PARAM;
        uVar4 = pOpenInfo->MESearchRangeY;
    }
    else
        uVar4 = pOpenInfo->MESearchRange;
    if (uVar4 >= 4)
        return RETCODE_UNKNOW_PARAM;
    if (((pOpenInfo->bitstreamFormat == STD_HEVC) || (pOpenInfo->bitstreamFormat == STD_SVAC)) || ((pOpenInfo->bitstreamFormat == STD_AVC && (s_ProductIds[0] == 6))))
    {
        iVar6 = (pOpenInfo->EncStdParam).waveParam.svcEnable;
        if ((iVar6 == 1) && (pOpenInfo->bitstreamFormat != STD_SVAC))
            return RETCODE_UNKNOW_PARAM;
        if (0x1f00 < pOpenInfo->picWidth - 0x100U)
            return RETCODE_UNKNOW_PARAM;
        if (0x1f80 < pOpenInfo->picHeight - 0x80U)
            return RETCODE_UNKNOW_PARAM;
        if (pOpenInfo->bitstreamFormat == STD_HEVC)
        {
            iVar7 = (pOpenInfo->EncStdParam).mp4Param.mp4DataPartitionEnable;
            if ((1 < iVar7 - 1U) && (iVar7 != 3))
                return RETCODE_UNKNOW_PARAM;
            if ((8 < (pOpenInfo->EncStdParam).mp4Param.mp4Verid) && (iVar7 == 1))
                return RETCODE_UNKNOW_PARAM;
        }
        iVar7 = (pOpenInfo->EncStdParam).mp4Param.mp4Verid;
        if (iVar7 != 8)
        {
            if (iVar7 != 10)
                return RETCODE_UNKNOW_PARAM;
            if ((pOpenInfo->EncStdParam).mp4Param.mp4DataPartitionEnable == 1)
                return RETCODE_UNKNOW_PARAM;
        }
        if (((pOpenInfo->bitstreamFormat == STD_SVAC) && (iVar6 == 1)) && ((pOpenInfo->EncStdParam).waveParam.svcMode == 1))
        {
            iVar6 = (pOpenInfo->EncStdParam).waveParam.gopPresetIdx;
            if (iVar6 - 4U < 2)
                return RETCODE_UNKNOW_PARAM;
            if (iVar6 == 8)
                return RETCODE_UNKNOW_PARAM;
        }
        if (2 < (u32)(pOpenInfo->EncStdParam).waveParam.decodingRefreshType)
            return RETCODE_UNKNOW_PARAM;
        if (((pOpenInfo->EncStdParam).waveParam.gopPresetIdx == 0) && (7 < (pOpenInfo->EncStdParam).waveParam.gopParam.customGopSize - 1U))
            return RETCODE_UNKNOW_PARAM;
        if ((pOpenInfo->bitstreamFormat == STD_AVC) && ((pOpenInfo->EncStdParam).waveParam.customLambdaEnable == 1))
            return RETCODE_UNKNOW_PARAM;
        if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.constIntraPredFlag)
            return RETCODE_UNKNOW_PARAM;
        if (4 < (u32)(pOpenInfo->EncStdParam).waveParam.intraRefreshMode)
            return RETCODE_UNKNOW_PARAM;
        if (pOpenInfo->bitstreamFormat == STD_HEVC)
        {
            uVar4 = (pOpenInfo->EncStdParam).waveParam.independSliceMode;
            if (1 < uVar4)
                return RETCODE_UNKNOW_PARAM;
            if ((uVar4 != 0) && (2 < (u32)(pOpenInfo->EncStdParam).waveParam.dependSliceMode))
                return RETCODE_UNKNOW_PARAM;
        }
        iVar6 = (pOpenInfo->EncStdParam).waveParam.useRecommendEncParam;
        if ((iVar6 == 0) || (iVar6 - 2U < 2))
        {
            if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.intraNxNEnable)
                return RETCODE_UNKNOW_PARAM;
            if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.skipIntraTrans)
                return RETCODE_UNKNOW_PARAM;
            if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.scalingListEnable)
                return RETCODE_UNKNOW_PARAM;
            if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.tmvpEnable)
                return RETCODE_UNKNOW_PARAM;
            if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.wppEnable)
                return RETCODE_UNKNOW_PARAM;
            if ((iVar6 != 3) && (3 < (u32)(pOpenInfo->EncStdParam).waveParam.maxNumMerge))
                return RETCODE_UNKNOW_PARAM;
            uVar4 = (pOpenInfo->EncStdParam).waveParam.disableDeblk;
            if (1 < uVar4)
                return RETCODE_UNKNOW_PARAM;
            if ((uVar4 == 0) || ((pOpenInfo->EncStdParam).waveParam.saoEnable != 0))
            {
                if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.lfCrossSliceBoundaryEnable)
                    return RETCODE_UNKNOW_PARAM;
                if (uVar4 == 0)
                {
                    if (0xc < (pOpenInfo->EncStdParam).waveParam.betaOffsetDiv2 + 6U)
                        return RETCODE_UNKNOW_PARAM;
                    if (0xc < (pOpenInfo->EncStdParam).waveParam.tcOffsetDiv2 + 6U)
                        return RETCODE_UNKNOW_PARAM;
                }
            }
        }
        if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.losslessEnable)
            return RETCODE_UNKNOW_PARAM;
        uVar4 = (pOpenInfo->EncStdParam).waveParam.intraQP;
        if (0x3f < uVar4)
            return RETCODE_UNKNOW_PARAM;
        if (((pOpenInfo->bitstreamFormat == STD_SVAC) && (iVar7 != 8)) && (0x3e < uVar4 - 1))
            return RETCODE_UNKNOW_PARAM;
        if (1 < (u32)pOpenInfo->rcEnable)
            return RETCODE_UNKNOW_PARAM;
        if (pOpenInfo->rcEnable == 1)
        {
            uVar4 = (pOpenInfo->EncStdParam).waveParam.minQpI;
            if (0x3f < uVar4)
                return RETCODE_UNKNOW_PARAM;
            uVar11 = (pOpenInfo->EncStdParam).waveParam.maxQpI;
            if (0x3f < uVar11)
                return RETCODE_UNKNOW_PARAM;
            uVar10 = (pOpenInfo->EncStdParam).waveParam.minQpP;
            if (0x3f < uVar10)
                return RETCODE_UNKNOW_PARAM;
            uVar2 = (pOpenInfo->EncStdParam).waveParam.maxQpP;
            if (0x3f < uVar2)
                return RETCODE_UNKNOW_PARAM;
            uVar5 = (pOpenInfo->EncStdParam).waveParam.minQpB;
            if (0x3f < uVar5)
                return RETCODE_UNKNOW_PARAM;
            uVar8 = (pOpenInfo->EncStdParam).waveParam.maxQpB;
            if (0x3f < uVar8)
                return RETCODE_UNKNOW_PARAM;
            if ((pOpenInfo->bitstreamFormat == STD_SVAC) && (iVar7 != 8))
            {
                if (0x3e < uVar4 - 1)
                    return RETCODE_UNKNOW_PARAM;
                if (0x3e < uVar11 - 1)
                    return RETCODE_UNKNOW_PARAM;
                if (0x3e < uVar10 - 1)
                    return RETCODE_UNKNOW_PARAM;
                if (0x3e < uVar2 - 1)
                    return RETCODE_UNKNOW_PARAM;
                if (0x3e < uVar5 - 1)
                    return RETCODE_UNKNOW_PARAM;
                if (0x3e < uVar8 - 1)
                    return RETCODE_UNKNOW_PARAM;
            }
            if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.cuLevelRCEnable)
                return RETCODE_UNKNOW_PARAM;
            uVar4 = (pOpenInfo->EncStdParam).waveParam.hvsQPEnable;
            if (1 < uVar4)
                return RETCODE_UNKNOW_PARAM;
            if ((uVar4 != 0) && (0x33 < (u32)(pOpenInfo->EncStdParam).waveParam.maxDeltaQp))
                return RETCODE_UNKNOW_PARAM;
            if (0x619e < pOpenInfo->vbvBufferSize - 10U)
                return RETCODE_UNKNOW_PARAM;
        }
        if (pOpenInfo->packedFormat == 1)
        {
            if (pOpenInfo->cbcrInterleave == 1)
                return RETCODE_UNKNOW_PARAM;
            if (pOpenInfo->nv21 == 1)
                return RETCODE_UNKNOW_PARAM;
        }
        if (CheckEncCommonParamValid(pOpenInfo) == RETCODE_FAILURE)
            return RETCODE_UNKNOW_PARAM;
        if (CheckEncRcParamValid(pOpenInfo) == RETCODE_FAILURE)
            return RETCODE_UNKNOW_PARAM;
        if (((pOpenInfo->EncStdParam).waveParam.gopPresetIdx == 0) && CheckEncCustomGopParamValid(pOpenInfo) == RETCODE_FAILURE)
            return RETCODE_UNKNOW_COMMAND;
        if (0x18 < (pOpenInfo->EncStdParam).waveParam.chromaCbQpOffset + 0xcU)
            return RETCODE_UNKNOW_PARAM;
        if (0x18 < (pOpenInfo->EncStdParam).waveParam.chromaCrQpOffset + 0xcU)
            return RETCODE_UNKNOW_PARAM;
        if (((pOpenInfo->EncStdParam).waveParam.intraRefreshMode == 3) && ((pOpenInfo->EncStdParam).waveParam.intraRefreshArg == 0))
            return RETCODE_UNKNOW_PARAM;
        if (pOpenInfo->bitstreamFormat == STD_HEVC)
        {
            uVar4 = (pOpenInfo->EncStdParam).waveParam.nrYEnable;
            if (1 < uVar4)
                return RETCODE_UNKNOW_PARAM;
            uVar11 = (pOpenInfo->EncStdParam).waveParam.nrCbEnable;
            if (1 < uVar11)
                return RETCODE_UNKNOW_PARAM;
            uVar10 = (pOpenInfo->EncStdParam).waveParam.nrCrEnable;
            if (1 < uVar10)
                return RETCODE_UNKNOW_PARAM;
            if (1 < (pOpenInfo->EncStdParam).waveParam.nrNoiseEstEnable)
                return RETCODE_UNKNOW_PARAM;
            if (0xff < (pOpenInfo->EncStdParam).waveParam.nrNoiseSigmaY)
                return RETCODE_UNKNOW_PARAM;
            if (0xff < (pOpenInfo->EncStdParam).waveParam.nrNoiseSigmaCb)
                return RETCODE_UNKNOW_PARAM;
            if (0xff < (pOpenInfo->EncStdParam).waveParam.nrNoiseSigmaCr)
                return RETCODE_UNKNOW_PARAM;
            if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrIntraWeightY)
                return RETCODE_UNKNOW_PARAM;
            if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrIntraWeightCb)
                return RETCODE_UNKNOW_PARAM;
            if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrIntraWeightCr)
                return RETCODE_UNKNOW_PARAM;
            if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrInterWeightY)
                return RETCODE_UNKNOW_PARAM;
            if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrInterWeightCb)
                return RETCODE_UNKNOW_PARAM;
            if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrInterWeightCr)
                return RETCODE_UNKNOW_PARAM;
            if ((((uVar4 == 1) || (uVar11 == 1)) || (uVar10 == 1)) && ((pOpenInfo->EncStdParam).waveParam.losslessEnable == 1))
                return RETCODE_UNKNOW_PARAM;
        }
        else if (pOpenInfo->bitstreamFormat == STD_SVAC)
        {
            (pOpenInfo->EncStdParam).waveParam.decodingRefreshType = 0;
            (pOpenInfo->EncStdParam).waveParam.customLambdaEnable = 0;
            (pOpenInfo->EncStdParam).waveParam.customMDEnable = 0;
            (pOpenInfo->EncStdParam).waveParam.maxNumMerge = 0;
            if (6 < (pOpenInfo->EncStdParam).waveParam.chromaAcQpOffset + 3U)
                return RETCODE_UNKNOW_PARAM;
            if (6 < (pOpenInfo->EncStdParam).waveParam.chromaDcQpOffset + 3U)
                return RETCODE_UNKNOW_PARAM;
            if (6 < (pOpenInfo->EncStdParam).waveParam.lumaDcQpOffset + 3U)
                return RETCODE_UNKNOW_PARAM;
        }
    }
    if (pOpenInfo->linear2TiledEnable != 1)
        return RETCODE_SUCCESS;
    if (pOpenInfo->linear2TiledMode - 1U < 2)
        return RETCODE_SUCCESS;
    return RETCODE_UNKNOW_PARAM;
}

RetType ProductVpuEncFiniSeq(CodecInst *instance)
{
    RetType RVar1;

    switch (instance->productId)
    {
        case 0:
        case 1:
            if (-1 < ven_log_filters[0xf].log_level)
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, instance->productId);
        case 2:
        case 4:
        case 7:
            RVar1 = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 6:
            return Wave5VpuEncFiniSeq(instance);
        default:
            RVar1 = RETCODE_NOT_FOUND_VPU_DEVICE;
            break;
    }
    return RVar1;
}

RetType ProductVpuEncSetup(CodecInst *instance)
{
    RetType RVar1;

    switch (instance->productId)
    {
        case 0:
        case 1:
            if (-1 < ven_log_filters[0xf].log_level)
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, instance->productId);
        case 2:
        case 4:
        case 6:
        case 7:
            RVar1 = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        default:
            RVar1 = RETCODE_NOT_FOUND_VPU_DEVICE;
    }
    return RVar1;
}

RetType ProductVpuEncode(CodecInst *instance, EncParam *param)
{
    RetType RVar1;

    switch (instance->productId)
    {
        case 0:
        case 1:
            if (-1 < ven_log_filters[0xf].log_level)
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, instance->productId);
        case 2:
        case 4:
        case 7:
            RVar1 = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 6:
            return Wave5VpuEncode(instance,param);
        default:
            RVar1 = RETCODE_NOT_FOUND_VPU_DEVICE;
            break;
    }
    return RVar1;
}

RetType ProductVpuEncGetResult(CodecInst *instance, EncOutputInfo *result)
{
    RetType RVar1;

    switch (instance->productId)
    {
        case 0:
        case 1:
            if (-1 < ven_log_filters[0xf].log_level)
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, instance->productId);
        case 2:
        case 4:
        case 7:
            RVar1 = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
        case 6:
            return Wave5VpuEncGetResult(instance,result);
        default:
            RVar1 = RETCODE_NOT_FOUND_VPU_DEVICE;
            break;
    }
    return RVar1;
}

RetType ProductVpuEncGiveCommand(CodecInst *instance, CodecCommand cmd, void *param)
{
    RetType RVar1;

    if ((u32)instance->productId < 2)
    {
        if (-1 < ven_log_filters[0xf].log_level)
        {
            CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str, instance->productId);
        }
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    RVar1 = Wave5VpuEncGiveCommand(instance,cmd,param);
    return RVar1;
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
