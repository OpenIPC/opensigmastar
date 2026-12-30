#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "wave/wave5.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"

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
RetType ProductVpuSleepWake(uint32 coreIdx, int iSleepWake, const short unsigned int *code, uint32 size);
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

VpuAttr g_VpuCoreAttributes[1];

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_PRODUCT;

static int32 s_ProductIds[1] = {6};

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
    uint32 uVar1;
    int a2;

    a2 = s_ProductIds[coreIdx];
    if (a2 == 8)
    {
        ProductVpuScan(coreIdx);
        a2 = s_ProductIds[coreIdx];
    }
    switch(a2)
    {
        case 0:
        case 1:
        if (-1 < ven_log_filters[0xf].log_level)
        {
            CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str,a2);
        }
        break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        uVar1 = Wave5VpuIsInit(coreIdx);
        return uVar1;
    }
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

RetType ProductVpuSleepWake(uint32 coreIdx, int iSleepWake, const short unsigned int *code, uint32 size)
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
    switch (s_ProductIds[instance->coreIdx])
    {
        case 2:
        case 4:
        case 5:
        case 6:
        case 7:
            if (Wave5VpuDecGetRdPtr(instance,&local_c) != RETCODE_SUCCESS)
                local_c = (paVar2->encInfo).frameBufPool[7].stride;
            else
                (paVar2->encInfo).frameBufPool[7].stride = local_c;
            break;
        default:
            local_c = codec3_read_register (instance->coreIdx,(paVar2->encInfo).frameBufPool[7].sourceLBurstEn);
            break;
    }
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

    if ((((((param != NULL) && (param->coreIdx == 0)) && ((param->bitstreamBuffer & 7) == 0)) && ((param->bitstreamMode != BS_MODE_INTERRUPT || (((param->bitstreamBufferSize & 0x3ffU) == 0 && (0x3ff < param->bitstreamBufferSize)))))) && ((5 < s_ProductIds[0] - 2U || (param->virtAxiID < 0x11)))) && (((1 << (param->bitstreamMode & 0xff) & g_VpuCoreAttributes[0].supportBitstreamMode) != 0 && ((1 << (param->bitstreamFormat & 0xff) & g_VpuCoreAttributes[0].supportDecoders) != 0))))
    {
        EVar3 = param->frameEndian;
        if ((1 << (EVar3 & 0xff) & g_VpuCoreAttributes[0].supportEndianMask) == 0)
        {
            if (ven_log_filters[0xf].log_level < 4)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            pcVar1 = "[ven-d][%s] %s:%d Invalid frame endian(%d)\n";
            uVar2 = 0x205;
        }
        else
        {
            EVar3 = param->streamEndian;
            if ((1 << (EVar3 & 0xff) & g_VpuCoreAttributes[0].supportEndianMask) != 0)
            {
                if (param->wtlEnFlag != 0)
                {
                    if (g_VpuCoreAttributes[0].supportWTL == 0)
                    {
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    }
                    if ((u32)s_ProductIds[0] < 2)
                    {
                        if (ven_log_filters[0xf].log_level < 0)
                        {
                            return RETCODE_NOT_SUPPORTED_FEATURE;
                        }
                        CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str, s_ProductIds[0],ven_log_filters,param);
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    }
                }
                if ((param->tiled2LineEnFlag != 0) && (g_VpuCoreAttributes[0].supportTiled2Linear == 0))
                {
                    return RETCODE_NOT_SUPPORTED_FEATURE;
                }
                if (param->mp4DeblkEnable != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (param->mp4Class != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (param->avcExtension != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (param->tiled2LineMode != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                return RETCODE_SUCCESS;
            }
            if (ven_log_filters[0xf].log_level < 4)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            pcVar1 = "[ven-d][%s] %s:%d Invalid stream endian(%d)\n";
            uVar2 = 0x20b;
        }
        CamOsPrintf(pcVar1,ven_log_filters[0xf].tag_str,__FUNCTION__,uVar2,EVar3);
    }
    return RETCODE_UNKNOW_PARAM;
}

RetType ProductVpuDecInitSeq(CodecInst *instance)
{
    RetType RVar1;
    u32 a2;
    u32 uVar2;

    a2 = instance->productId;
    if (a2 < 8)
    {
        uVar2 = 1 << (a2 & 0xff);
        if ((uVar2 & 0xf4) != 0)
        {
            RVar1 = Wave5VpuDecInitSeq(instance);
            return RVar1;
        }
        if ((uVar2 & 3) != 0)
        {
            if (-1 < ven_log_filters[0xf].log_level)
            {
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str,a2);
            }
            return RETCODE_NOT_SUPPORTED_FEATURE;
        }
    }
    return RETCODE_NOT_FOUND_VPU_DEVICE;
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
    RetType RVar1;
    u32 a2;
    u32 uVar2;

    a2 = instance->productId;
    if (a2 < 8)
    {
        uVar2 = 1 << (a2 & 0xff);
        if ((uVar2 & 0xf4) != 0)
        {
            RVar1 = Wave5VpuDecGetSeqInfo(instance,info);
            return RVar1;
        }
        if ((uVar2 & 3) != 0)
        {
            if (-1 < ven_log_filters[0xf].log_level)
            {
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str,a2);
            }
            return RETCODE_NOT_SUPPORTED_FEATURE;
        }
    }
    return RETCODE_NOT_FOUND_VPU_DEVICE;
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
    RetType RVar1;
    u32 a2;
    u32 uVar2;

    a2 = instance->productId;
    if (a2 < 8)
    {
        uVar2 = 1 << (a2 & 0xff);
        if ((uVar2 & 0xf4) != 0)
        {
            RVar1 = Wave5VpuDecode(instance,option);
            return RVar1;
        }
        if ((uVar2 & 3) != 0)
        {
            if (-1 < ven_log_filters[0xf].log_level)
            {
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str,a2);
            }
            return RETCODE_NOT_SUPPORTED_FEATURE;
        }
    }
    return RETCODE_NOT_FOUND_VPU_DEVICE;
}

RetType ProductVpuDecGetResult(CodecInst *instance, DecOutputInfo *result)
{
    RetType RVar1;
    u32 a2;
    u32 uVar2;

    a2 = instance->productId;
    if (a2 < 8)
    {
        uVar2 = 1 << (a2 & 0xff);
        if ((uVar2 & 0xf4) != 0)
        {
            RVar1 = Wave5VpuDecGetResult(instance,result);
            return RVar1;
        }
        if ((uVar2 & 3) != 0)
        {
            if (-1 < ven_log_filters[0xf].log_level)
            {
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str,a2);
            }
            return RETCODE_NOT_SUPPORTED_FEATURE;
        }
    }
    return RETCODE_NOT_FOUND_VPU_DEVICE;
}

RetType ProductVpuDecFlush(CodecInst *instance, FramebufferIndex *retIndexes, uint32 size)
{
    RetType RVar1;
    u32 uVar2;

    uVar2 = instance->productId - 2;
    if ((uVar2 < 6) && ((1 << (uVar2 & 0xff) & 0x3dU) != 0))
    {
        RVar1 = Wave5VpuDecFlush(instance,retIndexes,size);
        return RVar1;
    }
    if (-1 < ven_log_filters[0xf].log_level)
    {
        CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str, instance->productId);
    }
    return RETCODE_NOT_SUPPORTED_FEATURE;
}

RetType ProductVpuDecSetBitstreamFlag(CodecInst *instance, uint32 running, int32 size)
{
    int32 eos;
    int32 checkEos = size > 0;
    int32 explicitEnd = size == -2;
    switch (instance->productId)
    {
        case 0:
        case 1:
            if (ven_log_filters[0xf].log_level >= 0)
                CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xf].tag_str, instance->productId);
            return 0x13;
        case 2:
        case 4:
        case 5:
        case 6:
        case 7:
            if (checkEos || explicitEnd)
                eos = (instance->CodecInfo->encInfo).frameBufPool[7].height;
            else
                eos = (size == 0);
            return Wave5VpuDecSetBitstreamFlag(instance, running, eos, explicitEnd);
    }
    return 0x14;
}

RetType ProductVpuAllocateFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, int32 num, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrInterleave, uint32 nv21, int32 endian, vpuBuffer_t *vb, int32 gdiIndex, FramebufferAllocType fbType)
{
    uint32 uVar1;
    int iVar2;
    RetType RVar3;
    uint32 uVar4;
    int32 iVar5;
    int iVar6;
    FrameBuffer_t *pFVar7;
    EncOpenInfo *pEVar8;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar9;
    u32 uVar10;
    uint32 local_50;
    vpuBuffer_t vpuBufFrame;
    FrameBufInfo fbInfo;
    paVar9 = inst->CodecInfo;
    __memzero(&vpuBufFrame,0x10);
    __memzero(&fbInfo,0x10);
    if (inst->codecMode == 0x16)
    {
        uVar10 = height + 0x3fU & 0xffffffc0;
        local_50 = CalcLumaSize(inst,inst->productId,stride,uVar10,format,cbcrInterleave,mapType, NULL);
        iVar5 = inst->productId;
    }
    else
    {
        local_50 = CalcLumaSize(inst,inst->productId,stride,height,format,cbcrInterleave,mapType, NULL);
        iVar5 = inst->productId;
        uVar10 = height;
    }
    uVar1 = CalcChromaSize(inst,iVar5,stride,uVar10,format,cbcrInterleave,mapType,NULL);
    iVar6 = 0;
    pFVar7 = fbArr;
    uVar4 = cbcrInterleave;
    if (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType)
    {
        uVar4 = 1;
    }
    for (; iVar6 < num; iVar6 = iVar6 + 1)
    {
        if (pFVar7->updateFbInfo == 1)
        {
            pFVar7->updateFbInfo = 0;
            pFVar7->myIndex = gdiIndex + iVar6;
            pFVar7->stride = stride;
            pFVar7->mapType = mapType;
            pFVar7->height = height;
            pFVar7->cbcrInterleave = uVar4;
            pFVar7->format = format;
            pFVar7->nv21 = nv21;
            iVar5 = endian;
            if (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType)
            {
                iVar5 = 0x10;
            }
            pFVar7->endian = iVar5;
            pFVar7->lumaBitDepth = (paVar9->encInfo).frameBufPool[2].endian;
            iVar2 = (paVar9->encInfo).frameBufPool[2].myIndex;
            pFVar7->sourceLBurstEn = 0;
            pFVar7->chromaBitDepth = iVar2;
            if (((inst->codecMode & 0xfffffffdU) == 1) || (inst->codecMode == 0x21))
            {
                iVar5 = endian;
                if (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType)
                {
                    iVar5 = 0x10;
                }
                pFVar7->endian = iVar5;
                pFVar7->lumaBitDepth = (((paVar9->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                pFVar7->chromaBitDepth = (((paVar9->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
            }
        }
        pFVar7 = pFVar7 + 1;
    }
    if (((inst->codecMode == 0x20) && ((paVar9->encInfo).frameBufPool[3].width == 1)) && (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType))
    {
        uVar10 = ((paVar9->decInfo).InitParam.picWidth >> 1) + 0x7fU & 0xffffff80;
        if (8 < (paVar9->decInfo).InitParam.lumaBitdepth)
        {
            iVar6 = uVar10 * 5;
            if (iVar6 < 0)
            {
                iVar6 = iVar6 + 3;
            }
            uVar10 = iVar6 >> 2;
        }
        pFVar7 = fbArr + num;
        for (iVar5 = num; iVar5 < num * 2; iVar5 = iVar5 + 1)
        {
            if (pFVar7->updateFbInfo == 1)
            {
                pFVar7->updateFbInfo = 0;
                pFVar7->stride = uVar10;
                pFVar7->myIndex = iVar5 + gdiIndex;
                iVar6 = (paVar9->decInfo).InitParam.picHeight;
                pFVar7->mapType = COMPRESSED_FRAME_MAP_SVAC_SVC_BL;
                pFVar7->cbcrInterleave = 1;
                pFVar7->height = (iVar6 >> 1) + 0x7fU & 0xffffff80;
                pFVar7->format = format;
                pFVar7->nv21 = nv21;
                pFVar7->endian = endian;
                pFVar7->lumaBitDepth = (paVar9->encInfo).frameBufPool[2].endian;
                iVar6 = (paVar9->encInfo).frameBufPool[2].myIndex;
                pFVar7->sourceLBurstEn = 0;
                pFVar7->chromaBitDepth = iVar6;
            }
            pFVar7 = pFVar7 + 1;
        }
    }
    if ((inst->codecMode == 0x21) && (pEVar8 = (paVar9->encInfo).openInfo, (pEVar8->EncStdParam).waveParam.svcEnable == 1))
    {
        if (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType)
        {
            iVar6 = pEVar8->picWidthBL;
            if (8 < (pEVar8->EncStdParam).mp4Param.mp4Verid)
            {
                uVar10 = (iVar6 + 0xfU & 0xfffffff0) * 5 + 0x1f & 0xffffffe0;
                if ((int)uVar10 < 0)
                {
                    uVar10 = uVar10 + 3;
                }
                iVar6 = (int)uVar10 >> 2;
            }
            pFVar7 = fbArr + num;
            for (iVar5 = num; iVar5 < num * 2; iVar5 = iVar5 + 1)
            {
                if (pFVar7->updateFbInfo == 1)
                {
                    pFVar7->updateFbInfo = 0;
                    pFVar7->stride = iVar6 + 0x1fU & 0xffffffe0;
                    pFVar7->myIndex = iVar5 + gdiIndex;
                    iVar2 = ((paVar9->encInfo).openInfo)->picHeightBL;
                    pFVar7->cbcrInterleave = 1;
                    pFVar7->height = iVar2;
                    pFVar7->nv21 = nv21;
                    pFVar7->mapType = COMPRESSED_FRAME_MAP_SVAC_SVC_BL;
                    pFVar7->format = format;
                    pFVar7->endian = endian;
                    pFVar7->lumaBitDepth = (((paVar9->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                    pFVar7->chromaBitDepth = (((paVar9->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                    pFVar7->sourceLBurstEn = 0;
                    if (inst->codecMode == 0x21)
                    {
                        pFVar7->endian = 0x10;
                        pFVar7->lumaBitDepth = (((paVar9->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                        pFVar7->chromaBitDepth = (((paVar9->encInfo).openInfo)->EncStdParam).mp4Param.mp4Verid;
                    }
                }
                pFVar7 = pFVar7 + 1;
            }
            goto LAB_0006505e;
        }
LAB_00065068:
        if ((1 << (mapType & 0xff) & 0x1a0201U) != 0)
        {
            RVar3 = UpdateFrameBufferAddr (mapType,fbArr,num,local_50,uVar1, ((paVar9->encInfo).openInfo)->reservedBufSize);
            if (RVar3 == RETCODE_SUCCESS)
            {
                if (((inst->codecMode == 0x20) && ((paVar9->encInfo).frameBufPool[3].width == 1)) && (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType))
                {
                    uVar10 = ((paVar9->decInfo).InitParam.picWidth >> 1) + 0x7fU & 0xffffff80;
                    if (8 < (paVar9->decInfo).InitParam.lumaBitdepth)
                    {
                        iVar6 = uVar10 * 5;
                        if (iVar6 < 0)
                        {
                            iVar6 = iVar6 + 3;
                        }
                        uVar10 = iVar6 >> 2;
                    }
                    uVar4 = CalcLumaSize(inst,inst->productId,uVar10, ((paVar9->decInfo).InitParam.picHeight >> 1) + 0x7fU & 0xffffff80, format,cbcrInterleave,mapType,NULL);
                    uVar1 = CalcChromaSize(inst,inst->productId,uVar10, ((paVar9->decInfo).InitParam.picHeight >> 1) + 0x7fU & 0xffffff80, format,cbcrInterleave,mapType,NULL);
                    RVar3 = UpdateFrameBufferAddr (COMPRESSED_FRAME_MAP_SVAC_SVC_BL,fbArr + num,num,uVar4,uVar1,0);
                }
                if (((inst->codecMode == 0x21) && (pEVar8 = (paVar9->encInfo).openInfo, (pEVar8->EncStdParam).waveParam.svcEnable == 1)) && (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType))
                {
                    iVar6 = pEVar8->picWidthBL;
                    if (8 < (pEVar8->EncStdParam).mp4Param.mp4Verid)
                    {
                        uVar10 = (iVar6 + 0xfU & 0xfffffff0) * 5 + 0x1f & 0xffffffe0;
                        if ((int)uVar10 < 0)
                        {
                            uVar10 = uVar10 + 3;
                        }
                        iVar6 = (int)uVar10 >> 2;
                    }
                    uVar10 = iVar6 + 0x1fU & 0xffffffe0;
                    uVar4 = CalcLumaSize(inst,inst->productId,uVar10,pEVar8->picHeightBL,format,cbcrInterleave ,mapType,NULL);
                    uVar1 = CalcChromaSize(inst,inst->productId,uVar10, ((paVar9->encInfo).openInfo)->picHeightBL,format,cbcrInterleave, mapType,NULL);
                    RVar3 = UpdateFrameBufferAddr (COMPRESSED_FRAME_MAP_SVAC_SVC_BL,fbArr + num,num,uVar4,uVar1,0);
                }
            }
            goto LAB_0006526c;
        }
    }
    else
    {
LAB_0006505e:
        if (mapType < TILED_MAP_TYPE_MAX) goto LAB_00065068;
    }
    RVar3 = RETCODE_SUCCESS;
LAB_0006526c:
    for (iVar6 = 0; iVar6 < num; iVar6 = iVar6 + 1)
    {
        if ((((inst->codecMode & 0xfffffffdU) == 1) || (inst->codecMode == 0x21)) && ((gdiIndex != 0 && (3 < ven_log_filters[0xf].log_level))))
        {
            CamOsPrintf("[ven-d][%s] SOURCE FB[%02d] Y(0x%08x), Cb(0x%08x), Cr(0x%08x)\n", ven_log_filters[0xf].tag_str,iVar6,fbArr->bufY,fbArr->bufCb,fbArr->bufCr);
        }
        fbArr = fbArr + 1;
    }
    return RVar3;
}

RetType ProductVpuRegisterFramebuffer(void *pMhalHanle, CodecInst *instance)
{
    RetType RVar1;
    int iVar2;
    u32 uVar3;
    uint32 count;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    paVar4 = instance->CodecInfo;
    if ((u32)instance->productId < 2)
    {
        if (-1 < ven_log_filters[0xf].log_level)
        {
            CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xf].tag_str, instance->productId);
        }
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    uVar3 = instance->codecMode;
    if (((((uVar3 & 0xfffffffd) != 0) && (uVar3 != 0x20)) && (uVar3 != 0x16)) && (uVar3 != 0x18))
    {
        if ((paVar4->encInfo).mapType < COMPRESSED_FRAME_MAP)
        {
            return RETCODE_NOT_SUPPORTED_FEATURE;
        }
        if ((uVar3 == 0x21) && ((((paVar4->encInfo).openInfo)->EncStdParam).waveParam.svcEnable == 1))
        {
            count = (paVar4->decInfo).frameBufPool[0x36].lumaBitDepth;
            Wave5VpuEncRegisterFramebuffer (pMhalHanle,instance,(paVar4->encInfo).frameBufPool + count, COMPRESSED_FRAME_MAP_SVAC_SVC_BL,count);
        }
        RVar1 = Wave5VpuEncRegisterFramebuffer (pMhalHanle,instance,(paVar4->encInfo).frameBufPool,COMPRESSED_FRAME_MAP, (paVar4->decInfo).frameBufPool[0x36].lumaBitDepth);
        return RVar1;
    }
    if ((paVar4->decInfo).mapType < 0x11)
    {
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    if ((paVar4->decInfo).wtlEnFlag == 1)
    {
        if ((u32)(paVar4->encInfo).frameBufPool[8].height < 0x11)
        {
            iVar2 = 0;
        }
        else
        {
            iVar2 = (paVar4->decInfo).fbsForDecNum;
        }
        if ((uVar3 == 0x20) && ((paVar4->encInfo).frameBufPool[3].width == 1))
        {
            iVar2 = (paVar4->decInfo).fbsForDecNum << 1;
        }
        RVar1 = Wave5VpuDecRegisterFramebuffer (instance,(FrameBuffer_t *)((int)paVar4 + iVar2 * 0x54 + 0x304), LINEAR_FRAME_MAP,(paVar4->decInfo).fbsForWtlNum);
        if (RVar1 != RETCODE_SUCCESS)
        {
            return RVar1;
        }
        if (iVar2 == 0)
        {
            iVar2 = (paVar4->decInfo).fbsForDecNum;
            goto LAB_00065364;
        }
    }
    iVar2 = 0;
LAB_00065364:
    RVar1 = Wave5VpuDecRegisterFramebuffer (instance,(FrameBuffer_t *)((int)paVar4 + iVar2 * 0x54 + 0x304), COMPRESSED_FRAME_MAP,(paVar4->decInfo).fbsForDecNum);
    if (RVar1 != RETCODE_SUCCESS)
    {
        return RVar1;
    }
    if (instance->codecMode == 0x20)
    {
        if ((paVar4->encInfo).frameBufPool[3].width == 1)
        {
            RVar1 = Wave5VpuDecRegisterFramebuffer (instance,(FrameBuffer_t *) ((int)paVar4 + (paVar4->decInfo).fbsForDecNum * 0x54 + 0x304), COMPRESSED_FRAME_MAP_SVAC_SVC_BL,(paVar4->decInfo).fbsForDecNum);
            return RVar1;
        }
        return RETCODE_SUCCESS;
    }
    return RETCODE_SUCCESS;
}

RetType ProductVpuDecUpdateFrameBuffer(CodecInst *instance, FrameBuffer_t *fbcFb, FrameBuffer_t *linearFb, uint32 mvColIndex, uint32 picWidth, uint32 picHeight)
{
    RetType RVar1;

    if (instance->productId - 2U < 6)
    {
        LockCore(instance->coreIdx);
        RVar1 = Wave5VpuDecUpdateFramebuffer(instance,fbcFb,linearFb,mvColIndex,picWidth,picHeight);
        UnlockCore(instance->coreIdx);
    }
    else
    {
        RVar1 = RETCODE_NOT_SUPPORTED_FEATURE;
    }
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
    RetType RVar3;
    u32 uVar4;
    int iVar5;
    u32 uVar6;
    CodStd CVar7;
    int iVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    bool bVar12;
    bool bVar13;

    if (pOpenInfo == NULL)
    {
        return RETCODE_UNKNOW_PARAM;
    }
    if (pOpenInfo->coreIdx != 0)
    {
        return RETCODE_UNKNOW_PARAM;
    }
    CVar7 = pOpenInfo->bitstreamFormat;
    if (CVar7 == STD_AVC)
    {
        iVar8 = pOpenInfo->srcBitDepth;
        uVar1 = g_VpuCoreAttributes[0].supportAVC10bitEnc;
        joined_r0x000655b4: if ((iVar8 == 10) && (uVar1 != 1))
        {
            return RETCODE_NOT_SUPPORTED_FEATURE;
        }
    }
    else if (CVar7 == STD_HEVC)
    {
        iVar8 = pOpenInfo->srcBitDepth;
        uVar1 = g_VpuCoreAttributes[0].supportHEVC10bitEnc;
        goto joined_r0x000655b4;
    }
    if ((1 << (CVar7 & 0xff) & g_VpuCoreAttributes[0].supportEncoders) == 0)
    {
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    if (pOpenInfo->ringBufEnFlag == 1)
    {
        if ((pOpenInfo->bitstreamBuffer & 7) != 0)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        if (s_ProductIds[0] == 6)
        {
            if ((pOpenInfo->bitstreamBuffer & 0xf) != 0)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            if (pOpenInfo->bitstreamBufferSize < 0x10000)
            {
                return RETCODE_UNKNOW_PARAM;
            }
        }
        if ((pOpenInfo->bitstreamBufferSize & 0x3ff) != 0)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        if (pOpenInfo->bitstreamBufferSize < 0x400)
        {
            return RETCODE_UNKNOW_PARAM;
        }
    }
    if (pOpenInfo->frameRateInfo == 0)
    {
        return RETCODE_UNKNOW_PARAM;
    }
    if (CVar7 == STD_AVC)
    {
        if (s_ProductIds[0] != 0) goto LAB_0006562c;
        bVar13 = 0x7ffff < (u32)pOpenInfo->bitRate;
        bVar12 = pOpenInfo->bitRate == 0x80000;
    }
    else
    {
        if ((CVar7 != STD_HEVC) && (CVar7 != STD_SVAC))
        {
            if (0x7fff < (u32)pOpenInfo->bitRate)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            goto LAB_0006562c;
        }
        if (s_ProductIds[0] != 6) goto LAB_0006562c;
        bVar13 = 699999999 < (u32)pOpenInfo->bitRate;
        bVar12 = pOpenInfo->bitRate == 700000000;
    }
    if (bVar13 && !bVar12)
    {
        return RETCODE_UNKNOW_PARAM;
    }
LAB_0006562c:
    if ((((((u32)pOpenInfo->frameSkipDisable < 2) && (uVar9 = (pOpenInfo->sliceMode).sliceMode, uVar9 < 2)) && ((uVar9 != 1 || ((uVar9 = (pOpenInfo->sliceMode).sliceSizeMode, uVar9 < 2 && ((uVar9 != 1 || ((pOpenInfo->sliceMode).sliceSize != 0)))))))) && (-1 < pOpenInfo->intraRefreshNum)) && (((u32)pOpenInfo->MEUseZeroPmv < 2 && ((u32)pOpenInfo->intraCostWeight < 0xffff))))
    {
        if (s_ProductIds[0] == 0)
        {
            if (4 < (u32)pOpenInfo->MESearchRangeX)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            uVar9 = pOpenInfo->MESearchRangeY;
        }
        else
        {
            uVar9 = pOpenInfo->MESearchRange;
        }
        if (uVar9 < 4)
        {
            if (((CVar7 == STD_HEVC) || (CVar7 == STD_SVAC)) || ((CVar7 == STD_AVC && (s_ProductIds[0] == 6))))
            {
                iVar8 = (pOpenInfo->EncStdParam).waveParam.svcEnable;
                if ((iVar8 == 1) && (CVar7 != STD_SVAC))
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (0x1f00 < pOpenInfo->picWidth - 0x100U)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (0x1f80 < pOpenInfo->picHeight - 0x80U)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (CVar7 == STD_HEVC)
                {
                    iVar5 = (pOpenInfo->EncStdParam).mp4Param.mp4DataPartitionEnable;
                    if (2 < iVar5 - 1U)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if ((8 < (pOpenInfo->EncStdParam).mp4Param.mp4Verid) && (iVar5 == 1))
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
                iVar5 = (pOpenInfo->EncStdParam).mp4Param.mp4Verid;
                if (iVar5 != 8)
                {
                    if (iVar5 != 10)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if ((pOpenInfo->EncStdParam).mp4Param.mp4DataPartitionEnable == 1)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
                if (((CVar7 == STD_SVAC) && (iVar8 == 1)) && ((pOpenInfo->EncStdParam).waveParam.svcMode == 1))
                {
                    iVar8 = (pOpenInfo->EncStdParam).avcParam.frameCropLeft;
                    if (iVar8 - 4U < 2)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (iVar8 == 8)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
                if (2 < (u32)(pOpenInfo->EncStdParam).avcParam.frameCropRight)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (((pOpenInfo->EncStdParam).avcParam.frameCropLeft == 0) && (7 < (pOpenInfo->EncStdParam).waveParam.gopParam.customGopSize - 1U))
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if ((CVar7 == STD_AVC) && ((pOpenInfo->EncStdParam).waveParam.customLambdaEnable == 1))
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (1 < (u32)(pOpenInfo->EncStdParam).avcParam.frameCroppingFlag)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (4 < (u32)(pOpenInfo->EncStdParam).waveParam.intraRefreshMode)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (CVar7 == STD_HEVC)
                {
                    uVar9 = (pOpenInfo->EncStdParam).waveParam.independSliceMode;
                    if (1 < uVar9)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if ((uVar9 != 0) && (2 < (u32)(pOpenInfo->EncStdParam).waveParam.dependSliceMode))
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
                iVar8 = (pOpenInfo->EncStdParam).waveParam.useRecommendEncParam;
                if ((iVar8 == 0) || (iVar8 - 2U < 2))
                {
                    if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.intraNxNEnable)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.skipIntraTrans)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.scalingListEnable)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.tmvpEnable)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.wppEnable)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if ((iVar8 != 3) && (3 < (u32)(pOpenInfo->EncStdParam).waveParam.maxNumMerge))
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar9 = (pOpenInfo->EncStdParam).waveParam.disableDeblk;
                    if (1 < uVar9)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if ((uVar9 == 0) || ((pOpenInfo->EncStdParam).waveParam.saoEnable != 0))
                    {
                        if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.lfCrossSliceBoundaryEnable)
                        {
                            return RETCODE_UNKNOW_PARAM;
                        }
                        if (uVar9 == 0)
                        {
                            if (0xc < (pOpenInfo->EncStdParam).waveParam.betaOffsetDiv2 + 6U)
                            {
                                return RETCODE_UNKNOW_PARAM;
                            }
                            if (0xc < (pOpenInfo->EncStdParam).waveParam.tcOffsetDiv2 + 6U)
                            {
                                return RETCODE_UNKNOW_PARAM;
                            }
                        }
                    }
                }
                if (1 < (u32)(pOpenInfo->EncStdParam).avcParam.audEnable)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                uVar9 = (pOpenInfo->EncStdParam).avcParam.frameCropTop;
                if (0x3f < uVar9)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (((CVar7 == STD_SVAC) && (iVar5 != 8)) && (0x3e < uVar9 - 1))
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (1 < (u32)pOpenInfo->rcEnable)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (pOpenInfo->rcEnable == 1)
                {
                    uVar9 = (pOpenInfo->EncStdParam).waveParam.minQpI;
                    if (0x3f < uVar9)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar11 = (pOpenInfo->EncStdParam).waveParam.maxQpI;
                    if (0x3f < uVar11)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar10 = (pOpenInfo->EncStdParam).waveParam.minQpP;
                    if (0x3f < uVar10)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar2 = (pOpenInfo->EncStdParam).waveParam.maxQpP;
                    if (0x3f < uVar2)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar4 = (pOpenInfo->EncStdParam).waveParam.minQpB;
                    if (0x3f < uVar4)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar6 = (pOpenInfo->EncStdParam).waveParam.maxQpB;
                    if (0x3f < uVar6)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if ((CVar7 == STD_SVAC) && (iVar5 != 8))
                    {
                        if (0x3e < uVar9 - 1)
                        {
                            return RETCODE_UNKNOW_PARAM;
                        }
                        if (0x3e < uVar11 - 1)
                        {
                            return RETCODE_UNKNOW_PARAM;
                        }
                        if (0x3e < uVar10 - 1)
                        {
                            return RETCODE_UNKNOW_PARAM;
                        }
                        if (0x3e < uVar2 - 1)
                        {
                            return RETCODE_UNKNOW_PARAM;
                        }
                        if (0x3e < uVar4 - 1)
                        {
                            return RETCODE_UNKNOW_PARAM;
                        }
                        if (0x3e < uVar6 - 1)
                        {
                            return RETCODE_UNKNOW_PARAM;
                        }
                    }
                    if (1 < (u32)(pOpenInfo->EncStdParam).waveParam.cuLevelRCEnable)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar9 = (pOpenInfo->EncStdParam).waveParam.hvsQPEnable;
                    if (1 < uVar9)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if ((uVar9 != 0) && (0x33 < (u32)(pOpenInfo->EncStdParam).waveParam.maxDeltaQp))
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0x619e < pOpenInfo->vbvBufferSize - 10U)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
                if (pOpenInfo->packedFormat == 1)
                {
                    if (pOpenInfo->cbcrInterleave == 1)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (pOpenInfo->nv21 == 1)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
                RVar3 = CheckEncCommonParamValid(pOpenInfo);
                if (RVar3 == RETCODE_FAILURE)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                RVar3 = CheckEncRcParamValid(pOpenInfo);
                if (RVar3 == RETCODE_FAILURE)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (((pOpenInfo->EncStdParam).avcParam.frameCropLeft == 0) && (RVar3 = CheckEncCustomGopParamValid(pOpenInfo), RVar3 == RETCODE_FAILURE))
                {
                    return RETCODE_UNKNOW_COMMAND;
                }
                if (0x18 < (pOpenInfo->EncStdParam).waveParam.chromaCbQpOffset + 0xcU)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (0x18 < (pOpenInfo->EncStdParam).waveParam.chromaCrQpOffset + 0xcU)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (((pOpenInfo->EncStdParam).waveParam.intraRefreshMode == 3) && ((pOpenInfo->EncStdParam).waveParam.intraRefreshArg == 0))
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if (pOpenInfo->bitstreamFormat == STD_HEVC)
                {
                    uVar9 = (pOpenInfo->EncStdParam).waveParam.nrYEnable;
                    if (1 < uVar9)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar11 = (pOpenInfo->EncStdParam).waveParam.nrCbEnable;
                    if (1 < uVar11)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    uVar10 = (pOpenInfo->EncStdParam).waveParam.nrCrEnable;
                    if (1 < uVar10)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (1 < (pOpenInfo->EncStdParam).waveParam.nrNoiseEstEnable)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0xff < (pOpenInfo->EncStdParam).waveParam.nrNoiseSigmaY)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0xff < (pOpenInfo->EncStdParam).waveParam.nrNoiseSigmaCb)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0xff < (pOpenInfo->EncStdParam).waveParam.nrNoiseSigmaCr)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrIntraWeightY)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrIntraWeightCb)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrIntraWeightCr)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrInterWeightY)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrInterWeightCb)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (0x1f < (pOpenInfo->EncStdParam).waveParam.nrInterWeightCr)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if ((((uVar9 == 1) || (uVar11 == 1)) || (uVar10 == 1)) && ((pOpenInfo->EncStdParam).avcParam.audEnable == 1))
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
                else if (pOpenInfo->bitstreamFormat == STD_SVAC)
                {
                    (pOpenInfo->EncStdParam).avcParam.frameCropRight = 0;
                    (pOpenInfo->EncStdParam).waveParam.customMDEnable = 0;
                    (pOpenInfo->EncStdParam).waveParam.customLambdaEnable = 0;
                    (pOpenInfo->EncStdParam).waveParam.maxNumMerge = 0;
                    if (6 < (pOpenInfo->EncStdParam).waveParam.chromaAcQpOffset + 3U)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (6 < (pOpenInfo->EncStdParam).waveParam.chromaDcQpOffset + 3U)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                    if (6 < (pOpenInfo->EncStdParam).waveParam.lumaDcQpOffset + 3U)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
            }
            if ((pOpenInfo->linear2TiledEnable != 1) || (pOpenInfo->linear2TiledMode - 1U < 2))
            {
                return RETCODE_SUCCESS;
            }
        }
    }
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
