#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "../misc/mhal_venc_debug.h"

#define MAX_NUM_INSTANCE            16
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
RetType CheckDecOpenParam(DecOpenInfo *pOpenInfo);
uint64 GetTimestamp(EncHandle handle);
RetType CalcEncCropInfo(CodecInst *instance, EncWaveParam *param, int rotMode, int srcWidth, int srcHeight);
int DecBitstreamBufEmpty(DecInfo *pDecoderInfomation);
void DecSetHostParaAddr(uint32 coreIdx, PhyAddr baseAddr, PhyAddr paraBuffer);
RetType CheckCodecInstanceEffective(EncHandle handle);
RetType CheckEncParam(EncHandle handle, EncParam *param);
void EncSetHostParaAddr(uint32 coreIdx, PhyAddr baseAddr, PhyAddr paraAddr);
RetType LockDispFlag(uint32 coreIdx);
RetType UnlockDispFlag(uint32 coreIdx);
RetType LockCore(uint32 coreIdx);
RetType UnlockCore(uint32 coreIdx);
RetType ClockGateEnable(uint32 coreIdx, uint32 on);
void PendInstance(uint32 coreIdx, CodecInst *inst);
void UnpendInstance(uint32 coreIdx);
CodecInst *GetPendedInstance(uint32 coreIdx);
int GetPendedInstanceIndex(uint32 coreIdx);
int32 Cache2Cfg(CacheInfo *pCache, uint32 decoder, uint32 interleave, uint32 bypass, uint32 burst, uint32 merge, TiledMapType mapType, uint32 wayshape);
RetType UpdateFrameBufferAddr(TiledMapType mapType, FrameBuffer_t *fbArr, uint32 numOfFrameBuffers, uint32 sizeLuma, uint32 sizeChroma, int32 reserveBuf);
int32 ConfigSecAXICoda9(uint32 coreIdx, int32 codecMode, IMIBufferInfo *sa, uint32 width, uint32 height, uint32 profile);
int32 ConfigSecAXIWave(uint32 coreIdx, int32 codecMode, IMIBufferInfo *sa, uint32 width, uint32 height, uint32 profile, uint32 levelIdc);
int TiledMapTypeSet(uint32 coreIdx, TiledMapConfig *pMapCfg, int mapType, int stride, int interleave, DramCfg *pDramCfg);
int32 CalcStride(uint32 width, uint32 height, FormatFrmBuffer format, uint32 cbcrInterleave, TiledMapType mapType, uint32 isVP9);
int32 CalcLumaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg);
int32 CalcChromaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VPUFUN;

RetType InitInstPoolForCodec(uint32 coreIdx)
{
    int i;
    vpu_instance_pool_t *vpu_inst_pool;

    vpu_inst_pool = codec3_get_instance_pool(coreIdx);
    if (vpu_inst_pool)
    {
        if (vpu_inst_pool->instance_pool_inited != 0)
            return RETCODE_SUCCESS;
        for (i = 0; i < MAX_NUM_INSTANCE; i++)
        {
            ((CodecInst *)vpu_inst_pool->codecInstPool[i])->instIndex = i;
            ((CodecInst *)vpu_inst_pool->codecInstPool[i])->inUse = 0;
        }
        vpu_inst_pool->instance_pool_inited = 1;
        return RETCODE_SUCCESS;
    }
    return RETCODE_INSUFFICIENT_RESOURCE;
}

RetType AllocateCodecInfo(CodecInst *pInst)
{
    __typeof__(*((CodecInst *)0)->CodecInfo) *__s;
    RetType RVar1;
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    __s = (__typeof__(*((CodecInst *)0)->CodecInfo) *) CamOsMemCalloc(1,0x7ad0);
    pInst->CodecInfo = __s;
    if (__s == NULL)
    {
        if (-1 < ven_log_filters[0xd].log_level)
            CamOsPrintf("[ven-e][%s] %s:%d handleSize=%u pInst->CodecInfo is null.\n", ven_log_filters[0xd].tag_str, __FUNCTION__, 0x33, 0x7ad0);
        RVar1 = RETCODE_INSUFFICIENT_RESOURCE;
    }
    else
    {
        memset(__s,0,0x7ad0);
        RVar1 = RETCODE_SUCCESS;
    }
    return RVar1;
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

RetType CheckDecOpenParam(DecOpenInfo *pOpenInfo)
{
    RetType RVar1;

    if ((pOpenInfo != NULL) && ((pOpenInfo->bitstreamBuffer & 7) == 0))
    {
        if (((((pOpenInfo->bitstreamBufferSize & 0x3ffU) == 0) && (pOpenInfo->bitstreamBufferSize - 0x400U < 0xffffc00)) && ((pOpenInfo->bitstreamFormat < 8 || (pOpenInfo->bitstreamFormat - STD_THO < 6)))) && ((pOpenInfo->wtlEnFlag == 0 || ((pOpenInfo->tiled2LineEnFlag == 0 && (pOpenInfo->wtlMode - 1U < 2))))))
        {
            RVar1 = RETCODE_SUCCESS;
            if (1 < pOpenInfo->coreIdx)
            {
                RVar1 = RETCODE_UNKNOW_PARAM;
            }
            return RVar1;
        }
    }
    return RETCODE_UNKNOW_PARAM;
}

uint64 GetTimestamp(EncHandle handle)
{
    CodecInst *pInstance = (CodecInst *)handle;

    EncInfo *  pEncInfo  = NULL;
    uint64     pts;
    u32        fps;
    u32        den;
    u16 *      pu16Rate = *(u16 *volatile *)0;
    fps = pu16Rate[16];
    if (pInstance == NULL)
        return 0;
    pEncInfo = &pInstance->CodecInfo->encInfo;
    pts      = pEncInfo->curPTS;
    den      = pu16Rate[17];
    if (fps == 0)
    {
        fps = 30;
        den = 0;
    }
    pEncInfo->curPTS += (den + 1) * 90000 / fps;
    return pts;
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

void DecSetHostParaAddr(uint32 coreIdx, PhyAddr baseAddr, PhyAddr paraBuffer)
{
}

RetType CheckCodecInstanceEffective(EncHandle handle)
{
    u32 uVar2;

    if (handle != (EncHandle)0x0 && CheckInstanceValidity(handle) == RETCODE_SUCCESS && handle->inUse != 0)
    {
        uVar2 = handle->codecMode;
        if (uVar2 >= 0xc)
        {
            if (uVar2 == 0x21)
                return RETCODE_SUCCESS;
        }
        else if ((int)((0x90aU >> (uVar2 & 0xff)) << 0x1f) < 0)
            return RETCODE_SUCCESS;
        return RETCODE_INVALID_HANDLE;
    }
    return RETCODE_INVALID_HANDLE;
}

RetType CheckEncParam(EncHandle handle, EncParam *param)
{
    RetType RVar1;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar2;
    u32 uVar3;
    bool bVar4;
    bool bVar5;
    if (param == NULL)
        return RETCODE_UNKNOW_PARAM;
    if (1 < (u32)param->skipPicture)
        return RETCODE_UNKNOW_PARAM;
    if (param->skipPicture == 0)
    {
        if (param->sourceFrame == NULL)
            return RETCODE_INVALID_FRAME_BUFFER;
        if (1 < (u32)param->forceIPicture)
            return RETCODE_UNKNOW_PARAM;
    }
    paVar2 = handle->CodecInfo;
    if (((paVar2->encInfo).openInfo)->bitRate == 0)
    {
        if (handle->codecMode == 0xb)
        {
            uVar3 = param->quantParam - 1;
            bVar5 = 0x1d < uVar3;
            bVar4 = uVar3 == 0x1e;
        }
        else
        {
            if ((handle->codecMode & 0xffffffdfU) == 1)
            {
                if (param->forcePicQpEnable == 1)
                {
                    if (0x3f < (u32)param->forcePicQpI)
                        return RETCODE_UNKNOW_PARAM;
                    if (0x3f < (u32)param->forcePicQpP)
                        return RETCODE_UNKNOW_PARAM;
                    if (0x3f < (u32)param->forcePicQpB)
                        return RETCODE_UNKNOW_PARAM;
                }
                if ((paVar2->encInfo).ringBufEnFlag != 0)
                    return RETCODE_SUCCESS;
                if (param->picStreamBufferAddr & 0xf)
                    return RETCODE_UNKNOW_PARAM;
                if (param->picStreamBufferSize == 0)
                    return RETCODE_UNKNOW_PARAM;
                goto LAB_00072116;
            }
            bVar5 = 0x32 < (u32)param->quantParam;
            bVar4 = param->quantParam == 0x33;
        }
        if (bVar5 && !bVar4)
            return RETCODE_UNKNOW_PARAM;
    }
    if ((paVar2->encInfo).ringBufEnFlag != 0)
        return RETCODE_SUCCESS;
LAB_00072116:
    if ((param->picStreamBufferAddr & 7) != 0)
        return RETCODE_UNKNOW_PARAM;
    RVar1 = RETCODE_SUCCESS;
    if (param->picStreamBufferSize == 0)
        RVar1 = RETCODE_UNKNOW_PARAM;
    return RVar1;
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
    if (codec3_lock(coreIdx) == 0)
    {
        ClockGateEnable(coreIdx, 1);
        return RETCODE_SUCCESS;
    }
    return RETCODE_FAILURE;
}

RetType UnlockCore(uint32 coreIdx)
{
    ClockGateEnable(coreIdx,0);
    codec3_unlock(coreIdx);
    return RETCODE_SUCCESS;
}

RetType ClockGateEnable(uint32 coreIdx, uint32 on)
{
    vpu_instance_pool_t *pvVar1;
    RetType RVar2;

    pvVar1 = codec3_get_instance_pool(coreIdx);
    if (pvVar1 == NULL)
    {
        if (-1 < ven_log_filters[0xd].log_level)
        {
            CamOsPrintf("[ven-e][%s] ClockGateEnable: RETCODE_INSUFFICIENT_RESOURCE\n", ven_log_filters[0xd].tag_str);
        }
        RVar2 = RETCODE_INSUFFICIENT_RESOURCE;
    }
    else
    {
        codec3_set_clock_gate(coreIdx,on);
        RVar2 = RETCODE_SUCCESS;
    }
    return RVar2;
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

int32 Cache2Cfg(CacheInfo *pCache, uint32 decoder, uint32 interleave, uint32 bypass, uint32 burst, uint32 merge, TiledMapType mapType, uint32 wayshape)
{
    u32 uVar1;

    if (decoder == 1)
    {
        if (mapType == LINEAR_FRAME_MAP)
        {
            wayshape = 0xf;
            if (interleave == 0)
                burst = 0;
            if (merge == 1)
                merge = 3;
            goto LAB_00072280;
        }
    }
    else if (mapType == LINEAR_FRAME_MAP)
    {
        wayshape = 0xf;
        if (merge == 1)
            burst = 0;
        goto LAB_00072280;
    }
    if (merge == 1)
        merge = 3;
LAB_00072280:
    uVar1 = (burst & 1) << 3 | bypass & 3 | (wayshape & 0xf) << 5 | (merge & 3) << 9;
    if (mapType != LINEAR_FRAME_MAP)
        uVar1 = uVar1 | 4;
    (pCache->type2).CacheMode = uVar1;
    return 1;
}

RetType UpdateFrameBufferAddr(TiledMapType mapType, FrameBuffer_t *fbArr, uint32 numOfFrameBuffers, uint32 sizeLuma, uint32 sizeChroma, int32 reserveBuf)
{
    uint32 i;
    uint32 yuv422Interleave = 0;
    uint32 fieldFrame = (uint32)(mapType == LINEAR_FIELD_MAP);
    uint32 cbcrInterleave = (uint32)(mapType >= COMPRESSED_FRAME_MAP || fbArr[0].cbcrInterleave == 1);

    if (mapType < COMPRESSED_FRAME_MAP)
    {
        yuv422Interleave = fbArr[0].format >= FORMAT_YUYV && fbArr[0].format <= FORMAT_VYUY_P10_32BIT_LSB;
    }
    for (i = 0; i < numOfFrameBuffers; i++)
    {
        if (((fbArr[i].bufY != (uint32)-1 && fbArr[i].bufCb != (uint32)-1 && fbArr[i].bufCr != (uint32)-1)) == 0)
        {
            if (yuv422Interleave == 1)
            {
                fbArr[i].bufCb = (PhyAddr)-1;
                fbArr[i].bufCr = (PhyAddr)-1;
            }
            else
            {
                if (fbArr[i].bufCb == (PhyAddr)-1)
                    fbArr[i].bufCb = fbArr[i].bufY + (sizeLuma >> fieldFrame) + reserveBuf;
                if (fbArr[i].bufCr == (PhyAddr)-1)
                {
                    if (cbcrInterleave == 1)
                    {
                        fbArr[i].bufCr = (PhyAddr)-1;
                    }
                    else
                        fbArr[i].bufCr = fbArr[i].bufCb + (sizeChroma >> fieldFrame);
                }
            }
        }
    }
    return RETCODE_SUCCESS;
}

int32 ConfigSecAXICoda9(uint32 coreIdx, int32 codecMode, IMIBufferInfo *sa, uint32 width, uint32 height, uint32 profile)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    PhyAddr PVar5;
    vpuBuffer_t vb;

    iVar1 = codec3_get_sram_memory(coreIdx,&vb);
    if (iVar1 < 0)
        return 0;
    if (vb.size == 0)
    {
        sa->bufSize = 0;
        (sa->u).coda9.useBitEnable = 0;
        (sa->u).coda9.useIpEnable = 0;
        (sa->u).coda9.useDbkYEnable = 0;
        (sa->u).coda9.useDbkCEnable = 0;
        (sa->u).coda9.useOvlEnable = 0;
        (sa->u).coda9.useBtpEnable = 0;
        return 0;
    }
    iVar1 = (sa->u).coda9.useBitEnable;
    uVar2 = (width & 0xffff) + 0xf;
    uVar3 = uVar2 >> 4;
    sa->bufBase = vb.phys_addr;
    uVar4 = 0;
    if (iVar1 == 0)
        goto LAB_000723d6;
    (sa->u).coda9.bufBitUse = vb.phys_addr;
    (sa->u).coda9.useBitEnable = 1;
    switch (codecMode)
    {
        case 0:
            uVar4 = uVar3 * 0x90;
            break;
        case 1:
            uVar4 = uVar3 << 6;
            break;
        case 2:
        case 7:
            uVar4 = 0;
            goto LAB_000723d6;
        case 4:
            uVar4 = uVar3 << 7;
            break;
        case 5:
            uVar4 = (uVar3 + 3 & 0xfffffffc) << 5;
            break;
        case 8:
            if (0x80f < uVar2)
                goto LAB_000723ce;
            uVar4 = 0;
            goto LAB_000723d6;
        default:
        LAB_000723ce:
            uVar4 = uVar2 & 0xfffffff0;
            break;
    }
    if (vb.size < uVar4)
    {
        sa->bufSize = 0;
        return 0;
    }
LAB_000723d6:
    if ((sa->u).coda9.useIpEnable != 0)
    {
        (sa->u).coda9.bufIpAcDcUse = vb.phys_addr + uVar4;
        (sa->u).coda9.useIpEnable = 1;
        switch (codecMode)
        {
            case 0:
            case 4:
            case 5:
            case 7:
            case 8:
                uVar4 = uVar4 + uVar3 * 0x40;
                break;
            case 2:
                break;
            default:
                uVar4 = uVar4 + uVar3 * 0x80;
                break;
        }
        if (vb.size < uVar4)
        {
            sa->bufSize = 0;
            return 0;
        }
    }
    if ((sa->u).coda9.useDbkCEnable == 0)
        goto LAB_00072438;
    (sa->u).coda9.bufDbkCUse = vb.phys_addr + uVar4;
    (sa->u).coda9.useDbkCEnable = 1;
    switch (codecMode)
    {
        case 0:
            if (profile != 0x42)
                goto LAB_00072458;
        default:
            uVar4 = uVar4 + uVar3 * 0x40;
            break;
        case 1:
            if (profile != 2)
                goto LAB_00072458;
            uVar4 = uVar4 + uVar3 * 0x100;
            break;
        case 4:
        case 7:
        LAB_00072458:
            uVar4 = uVar4 + uVar3 * 0x80;
    }
    if (vb.size < uVar4)
    {
        sa->bufSize = 0;
        return 0;
    }
LAB_00072438:
    if ((sa->u).coda9.useDbkYEnable == 0)
        goto LAB_00072478;
    (sa->u).coda9.bufDbkYUse = vb.phys_addr + uVar4;
    (sa->u).coda9.useDbkYEnable = 1;
    switch (codecMode)
    {
        case 0:
            if (profile != 0x42)
                goto LAB_000724a4;
        case 3:
        case 5:
        case 8:
        case 0xb:
            uVar4 = uVar4 + uVar3 * 0x40;
            break;
        case 1:
            if (profile != 2)
                goto LAB_000724a4;
            uVar4 = uVar4 + uVar3 * 0x100;
            break;
        default:
        LAB_000724a4:
            uVar4 = uVar4 + uVar3 * 0x80;
    }
    if (uVar4 > vb.size)
    {
        sa->bufSize = 0;
        return 0;
    }
LAB_00072478:
    uVar2 = uVar4 + 0xff & 0xffffff00;
    if (uVar2 > vb.size)
    {
        if (-1 >= ven_log_filters[0xd].log_level)
        {
            sa->bufSize = 0;
            return 0;
        }
        CamOsPrintf("[ven-e][%s] %s:%d NOT ENOUGH SRAM: required(%d), sram(%d)\n", ven_log_filters[0xd].tag_str, __FUNCTION__, 0x360, uVar4, vb.size);
        sa->bufSize = 0;
        return 0;
    }
    if ((sa->u).coda9.useBtpEnable != 0)
    {
        if (codecMode != 1)
        {
            (sa->u).coda9.useBtpEnable = 0;
        }
        else
        {
            (sa->u).coda9.bufBtpUse = uVar2 + vb.phys_addr;
            (sa->u).coda9.useBtpEnable = 1;
            uVar4 = (((height & 0xffff) + 0xf >> 4) * (uVar3 + 0xf >> 4) + 1) * 2;
            if (uVar4 & 0xfe)
                uVar4 = (uVar4 & 0xffffff00) + 0x100;
            uVar4 = uVar4 * 3 + uVar2;
            if (vb.size < uVar4)
            {
                sa->bufSize = 0;
                return 0;
            }
        }
    }
    if ((sa->u).coda9.useOvlEnable == 0)
    {
        sa->bufSize = uVar4;
        return 1;
    }
    if (codecMode == 1)
    {
        PVar5 = vb.phys_addr + uVar4;
        uVar4 = uVar3 * 0x50 + uVar4;
        (sa->u).coda9.bufOvlUse = PVar5;
        (sa->u).coda9.useOvlEnable = 1;
        if (vb.size < uVar4)
        {
            sa->bufSize = 0;
            return 0;
        }
    }
    else
        (sa->u).coda9.useOvlEnable = 0;
    sa->bufSize = uVar4;
    return 1;
}

int32 ConfigSecAXIWave(uint32 coreIdx, int32 codecMode, IMIBufferInfo *sa, uint32 width, uint32 height, uint32 profile, uint32 levelIdc)
{
    int iVar1;
    int32 iVar2;
    u32 uVar3;
    u32 uVar4;
    int iVar5;
    u32 uVar6;
    u32 uVar7;
    vpuBuffer_t vb;

    iVar1 = codec3_get_sram_memory(coreIdx,&vb);
    if (iVar1 >= 0)
    {
        iVar2 = ProductVpuGetId(coreIdx);
        if (vb.size == 0)
        {
            sa->bufSize = 0;
            (sa->u).coda9.useBitEnable = 0;
            (sa->u).coda9.useIpEnable = 0;
            (sa->u).coda9.useDbkYEnable = 0;
            (sa->u).coda9.bufBitUse = 0;
            (sa->u).coda9.bufIpAcDcUse = 0;
            (sa->u).coda9.bufDbkYUse = 0;
            return 0;
        }
        iVar1 = (sa->u).coda9.useBitEnable;
        sa->bufBase = vb.phys_addr;
        if (iVar1 == 1)
        {
            (sa->u).wave.bufIp = vb.phys_addr;
            if (iVar2 >= 6)
            {
                if (1 < iVar2 - 6U)
                    return 0;
                uVar4 = width + 0xf & 0xfffffff0;
                uVar4 = (profile == 2) ? uVar4 * 10 : uVar4 << 1;
                uVar3 = 0;
                if (profile == 2)
                    uVar4 = uVar4 + 0x7f >> 2 & 0xffffffe0;
            }
            else
            {
                if ((iVar2 < 4) && (iVar2 != 2))
                    return 0;
                if (codecMode == 0x16)
                {
                    uVar4 = (width + 0x7f & 0xffffff80) * 10 >> 3;
                    uVar3 = uVar4;
                }
                else if (codecMode == 0)
                {
                    if (profile == 1)
                    {
                    LAB_000725d4:
                        uVar4 = width + 0x1f & 0xffffffe0;
                        uVar3 = uVar4;
                    }
                    else
                    {
                    LAB_00072640:
                        uVar4 = (width + 0xf & 0xfffffff0) * 10 + 0x7f >> 3 & 0x1ffffff0;
                        uVar3 = uVar4;
                    }
                }
                else if (codecMode == 0x18)
                {
                    uVar4 = width + 0xf & 0xfffffff0;
                    uVar3 = uVar4;
                    if (profile == 0x22)
                    {
                        uVar4 = uVar4 * 10 + 0x7f >> 3 & 0x1ffffff0;
                        uVar3 = uVar4;
                    }
                }
                else if (codecMode == 0x20)
                {
                    iVar1 = (profile == 0x11) ? 8 : 10;
                    uVar4 = iVar1 * (width + 0x7f & 0xffffff80) >> 3;
                    uVar3 = (iVar1 * ((width >> 1) + 0x7f & 0xffffff80) & 0x7fffffff) >> 2;
                }
                else
                {
                    if (codecMode == 2)
                    {
                        if (profile != 0x6e)
                            goto LAB_000725d4;
                        goto LAB_00072640;
                    }
                    uVar4 = 0;
                    uVar3 = uVar4;
                }
            }
            uVar7 = uVar4 + uVar3;
            if (uVar7 <= vb.size)
                goto LAB_00072668;
        LAB_000725c6:
            iVar2 = 0;
            sa->bufSize = 0;
        }
        else
        {
            uVar3 = 0;
            uVar4 = 0;
            uVar7 = 0;
        LAB_00072668:
            if ((sa->u).coda9.useIpEnable == 1)
            {
                (sa->u).coda9.useOvlEnable = vb.phys_addr + uVar7;
                if (codecMode == 0x16)
                {
                    uVar4 = width + 0x3f & 0xffffffc0;
                    if (profile == 2)
                    {
                        uVar4 = uVar4 * 0x50 >> 3;
                        uVar3 = uVar4;
                    }
                    else
                    {
                        uVar4 = uVar4 << 3;
                        uVar3 = uVar4;
                    }
                LAB_00072692:
                    uVar6 = 0;
                }
                else
                {
                    if (codecMode != 0)
                    {
                        if (codecMode == 2)
                        {
                            if (profile == 0x6e)
                                goto LAB_00072712;
                            goto LAB_000726a0;
                        }
                        if (codecMode == 0x18)
                        {
                            uVar4 = width + 0xf & 0xfffffff0;
                            if (profile == 0x22)
                            {
                                uVar4 = uVar4 * 10;
                                uVar3 = uVar4;
                            }
                            else
                            {
                                uVar4 = uVar4 * 5;
                                uVar3 = uVar4;
                            }
                        }
                        else if (codecMode == 0x20)
                        {
                            iVar1 = (profile == 0x11) ? 8 : 10;
                            uVar4 = iVar1 * (width + 0x7f & 0xffffff80);
                            uVar3 = iVar1 * ((width >> 1) + 0x7f & 0xffffff80);
                            uVar4 = (uVar4 >> 1) + (uVar4 >> 3);
                            uVar3 = (uVar3 & 0x7fffffff) + ((uVar3 & 0x7fffffff) >> 2);
                        }
                        goto LAB_00072692;
                    }
                    if (profile == 1)
                    {
                    LAB_000726a0:
                        uVar4 = (width + 0x1f & 0xffffffe0) << 3;
                    }
                    else
                    {
                    LAB_00072712:
                        uVar4 = width + 0x3f & 0xffffffc0;
                        uVar4 = (levelIdc < 0x96) ? uVar4 * 0xd : (width + 0x1f >> 1 & 0x7ffffff0) * 0xd + uVar4 * 4;
                    }
                    uVar3 = 0;
                    uVar6 = uVar4;
                }
                if (iVar2 - 6U < 2)
                {
                    if (codecMode == 0)
                    {
                        if (profile == 2)
                        {
                            iVar5 = 7;
                            iVar1 = 4;
                        }
                        else
                        {
                            iVar5 = 5;
                            iVar1 = 3;
                        }
                    }
                    else if (codecMode == 2)
                    {
                        iVar1 = 3;
                        if (profile == 2)
                        {
                            iVar5 = 5;
                        }
                        else
                            iVar5 = 4;
                    }
                    else
                    {
                        iVar5 = 0;
                        iVar1 = iVar5;
                    }
                    uVar3 = width + 0x1f & 0xffffffe0;
                    uVar4 = uVar3 * iVar5;
                    uVar3 = iVar1 * uVar3;
                }
                uVar7 = uVar4 + uVar3 + uVar7;
                if (vb.size < uVar7)
                    goto LAB_000725c6;
            }
            else
                uVar6 = 0;
            if ((sa->u).coda9.useDbkYEnable == 1)
            {
                (sa->u).coda9.useBtpEnable = vb.phys_addr + uVar7;
                if (codecMode == 0x16)
                {
                    iVar1 = 0x230;
                    uVar6 = width + 0x3f >> 6;
                LAB_00072702:
                    uVar6 = iVar1 * uVar6;
                }
                else if (codecMode == 0)
                {
                    uVar6 = (width + 0x1f >> 5) * 0x48 + 0x7f & 0xffffff80;
                }
                else
                {
                    if (codecMode == 0x18)
                    {
                        iVar1 = 0x28;
                        uVar6 = (width >> 4) + 0xf & 0xfffffff0;
                        goto LAB_00072702;
                    }
                    if (codecMode == 0x20)
                        uVar6 = 0;
                }
                if (iVar2 - 6U < 2)
                    uVar6 = (width + 0x3f & 0xffffffc0) << 2;
                uVar7 = uVar7 + uVar6;
                if (vb.size < uVar7)
                    goto LAB_000725c6;
            }
            if ((sa->u).coda9.bufBitUse == 1)
            {
                (sa->u).coda9.bufDbkCUse = vb.phys_addr + uVar7;
                uVar7 = (width + 0x1f & 0xffffffe0) + uVar7;
                if (vb.size < uVar7)
                    goto LAB_000725c6;
            }
            if ((sa->u).coda9.bufDbkYUse == 1)
            {
                (sa->u).coda9.bufBtpUse = vb.phys_addr + uVar7;
                if (codecMode == 3)
                {
                    uVar4 = width + 0xf & 0xfffffff0;
                    if (profile == 2)
                    {
                        iVar1 = 5;
                    }
                    else
                        iVar1 = 4;
                    iVar1 = uVar4 * iVar1;
                    iVar5 = uVar4 * 3;
                }
                else
                {
                    if (profile == 2)
                    {
                        iVar1 = 7;
                        if (iVar2 == 6)
                        {
                            iVar5 = 4;
                        }
                        else
                            iVar5 = 5;
                    }
                    else
                    {
                        iVar1 = 5;
                        iVar5 = 3;
                    }
                    uVar4 = width + 0x3f & 0xffffffc0;
                    iVar1 = iVar1 * uVar4;
                    iVar5 = iVar5 * uVar4;
                }
                uVar7 = iVar1 + iVar5 + uVar7;
                if (vb.size < uVar7)
                    goto LAB_000725c6;
            }
            if ((sa->u).coda9.bufIpAcDcUse == 1)
            {
                (sa->u).coda9.bufOvlUse = vb.phys_addr + uVar7;
                if (iVar2 == 6)
                {
                    if (codecMode == 3)
                    {
                        iVar1 = 0x180;
                    }
                    else
                        iVar1 = 0x120;
                }
                else
                    iVar1 = 0x150;
                uVar7 = iVar1 * (width + 0x3f >> 6) + uVar7;
                if (vb.size < uVar7)
                    goto LAB_000725c6;
            }
            iVar2 = 1;
            sa->bufSize = uVar7;
        }
        return iVar2;
    }
    return 0;
}

int TiledMapTypeSet(uint32 coreIdx, TiledMapConfig *pMapCfg, int mapType, int stride, int interleave, DramCfg *pDramCfg)
{
    if (pMapCfg->productId >= 2)
        return (pMapCfg->productId - 2U < 6);
    if (pMapCfg->productId >= 0)
    {
        if (-1 < ven_log_filters[0xd].log_level)
        {
            CamOsPrintf("[ven-e][%s] invalid product id: %d\n", ven_log_filters[0xd].tag_str, pMapCfg->productId);
            return 0x13;
        }
        return 0x13;
    }
    return 0;
}

int32 CalcStride(uint32 width, uint32 height, FormatFrmBuffer format, uint32 cbcrInterleave, TiledMapType mapType, uint32 isVP9)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;

    uVar4 = width + 0x1f & 0xffffffe0;
    if ((width < height) && ((mapType - TILED_FRAME_V_MAP < 4 || (mapType - TILED_FRAME_NO_BANK_MAP < 2))))
        width = height + 0xf & 0xfffffff0;
    if ((mapType == LINEAR_FRAME_MAP) || (mapType == LINEAR_FIELD_MAP))
    {
        iVar2 = (cbcrInterleave == 1) ? 2 : 1;
        switch (format)
        {
            case FORMAT_420_P10_32BIT_MSB:
            case FORMAT_420_P10_32BIT_LSB:
            case FORMAT_422_P10_32BIT_MSB:
            case FORMAT_422_P10_32BIT_LSB:
                goto code_r0x00072968;
            case FORMAT_YUYV_P10_16BIT_MSB:
            case FORMAT_YUYV_P10_16BIT_LSB:
            case FORMAT_YVYU_P10_16BIT_MSB:
            case FORMAT_YVYU_P10_16BIT_LSB:
            case FORMAT_UYVY_P10_16BIT_MSB:
            case FORMAT_UYVY_P10_16BIT_LSB:
            case FORMAT_VYUY_P10_16BIT_MSB:
            case FORMAT_VYUY_P10_16BIT_LSB:
                return (width + 0x1f & 0xffffffe0) << 2;
            case FORMAT_YUYV_P10_32BIT_MSB:
            case FORMAT_YUYV_P10_32BIT_LSB:
            case FORMAT_YVYU_P10_32BIT_MSB:
            case FORMAT_YVYU_P10_32BIT_LSB:
            case FORMAT_UYVY_P10_32BIT_MSB:
            case FORMAT_UYVY_P10_32BIT_LSB:
            case FORMAT_VYUY_P10_32BIT_MSB:
            case FORMAT_VYUY_P10_32BIT_LSB:
                width = width << 1;
            case FORMAT_420_P10_16BIT_MSB:
            case FORMAT_420_P10_16BIT_LSB:
            case FORMAT_422_P10_16BIT_MSB:
            case FORMAT_422_P10_16BIT_LSB:
            case FORMAT_YUYV:
            case FORMAT_YVYU:
            case FORMAT_UYVY:
            case FORMAT_VYUY:
                return (width + 0x1f & 0xffffffe0) << 1;
            default:
                return uVar4;
        }
    }
    if (mapType == COMPRESSED_FRAME_MAP)
    {
        switch (format)
        {
            case FORMAT_420:
            case FORMAT_422:
            case FORMAT_YUYV:
            case FORMAT_YVYU:
            case FORMAT_UYVY:
            case FORMAT_VYUY:
                return uVar4;
            case FORMAT_420_P10_16BIT_MSB:
            case FORMAT_420_P10_16BIT_LSB:
            case FORMAT_420_P10_32BIT_MSB:
            case FORMAT_420_P10_32BIT_LSB:
            case FORMAT_422_P10_16BIT_MSB:
            case FORMAT_422_P10_16BIT_LSB:
            case FORMAT_422_P10_32BIT_MSB:
            case FORMAT_422_P10_32BIT_LSB:
            case FORMAT_YUYV_P10_16BIT_MSB:
            case FORMAT_YUYV_P10_16BIT_LSB:
            case FORMAT_YUYV_P10_32BIT_MSB:
            case FORMAT_YUYV_P10_32BIT_LSB:
            case FORMAT_YVYU_P10_16BIT_MSB:
            case FORMAT_YVYU_P10_16BIT_LSB:
            case FORMAT_YVYU_P10_32BIT_MSB:
            case FORMAT_YVYU_P10_32BIT_LSB:
            case FORMAT_UYVY_P10_16BIT_MSB:
            case FORMAT_UYVY_P10_16BIT_LSB:
            case FORMAT_UYVY_P10_32BIT_MSB:
            case FORMAT_UYVY_P10_32BIT_LSB:
            case FORMAT_VYUY_P10_16BIT_MSB:
            case FORMAT_VYUY_P10_16BIT_LSB:
            case FORMAT_VYUY_P10_32BIT_MSB:
            case FORMAT_VYUY_P10_32BIT_LSB:
                width = (width + 0xf & 0xfffffff0) * 5 + 0x1f >> 2 & 0x3ffffff8;
                break;
            default:
                return -1;
        }
    }
    else if (2 < mapType - COMPRESSED_FRAME_MAP_V50_LOSSLESS_8BIT)
    {
        if (mapType - COMPRESSED_FRAME_MAP_DUAL_CORE_8BIT < 2)
            return (width + 0xf & 0xfffffff0) + 0x10;
        if (mapType - TILED_FRAME_NO_BANK_MAP < 2)
        {
        LAB_00072ac8:
            if (0x1000 < width)
                return 0x2000;
            if (0x800 < width)
                return 0x1000;
            if (0x400 < width)
                return 0x800;
            if (0x200 >= width)
                return 0x200;
            return 0x400;
        }
        if (1 < mapType - TILED_FRAME_MB_RASTER_MAP)
        {
            if (width < height)
                width = height;
            goto LAB_00072ac8;
        }
    }
    return width + 0x1f & 0xffffffe0;
code_r0x00072968:
    if (isVP9 != 1)
    {
        uVar3 = width + 0x1f & 0xffffffe0;
        uVar1 = (uVar3 + 0xb) / 0xc;
        uVar4 = uVar1 << 4;
        uVar3 = (iVar2 * ((uVar3 >> 1) + 0xb)) / 0xc;
        uVar5 = uVar3 * 0x20;
        uVar3 = uVar3 << 4;
        if ((uVar1 * 0x10 <= uVar5 && uVar5 + uVar1 * -0x10 != 0) && (uVar4 = uVar5, 2 < ven_log_filters[0xd].log_level))
            CamOsPrintf("[ven-i][%s] double chromaStride size is bigger than lumaStride\n", ven_log_filters[0xd].tag_str);
    }
    else
    {
        uVar3 = (iVar2 * ((width >> 1) + 0xb)) / 0xc << 4;
        uVar4 = ((width + 0xb) / 0xc) * 0x10 + 0x1f & 0xffffffe0;
    }
    if (cbcrInterleave == 1)
    {
        if (uVar3 <= uVar4)
            return uVar4;
        return uVar3;
    }
    return uVar4;
}

int32 CalcLumaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    int iVar4;
    int iVar5;

    if (mapType != TILED_FIELD_V_MAP && mapType != TILED_FIELD_NO_BANK_MAP)
    {
        if (((mapType == LINEAR_FRAME_MAP) || (mapType == LINEAR_FIELD_MAP)) || (iVar4 = 0, mapType == COMPRESSED_FRAME_MAP))
            return height * stride;
        if ((mapType == COMPRESSED_FRAME_MAP_V50_LOSSLESS_10BIT) || (mapType == COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_10BIT))
        {
            uVar1 = stride + 0x1fU & 0xffffffe0;
            iVar4 = uVar1 + 0x7f;
            if (iVar4 < 0)
                iVar4 = uVar1 + 0xfe;
            iVar5 = (height + 3U & 0xfffffffc) * (iVar4 >> 7);
            iVar4 = 0xa0;
        }
        else
        {
            if ((mapType == COMPRESSED_FRAME_MAP_V50_LOSSLESS_8BIT) || (mapType == COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_8BIT))
            {
                uVar1 = stride + 0x1fU & 0xffffffe0;
                iVar4 = uVar1 + 0x7f;
                if (iVar4 < 0)
                    iVar4 = uVar1 + 0xfe;
                return (iVar4 >> 7) * (height + 3U & 0xfffffffc) * 0x80;
            }
            if ((mapType != COMPRESSED_FRAME_MAP_V50_LOSSY) && (mapType != COMPRESSED_FRAME_MAP_V50_LOSSY_422))
            {
                if (mapType != COMPRESSED_FRAME_MAP_DUAL_CORE_8BIT)
                {
                    if (mapType != COMPRESSED_FRAME_MAP_DUAL_CORE_10BIT)
                        goto LAB_00072cd6;
                    uVar1 = inst->codecMode;
                    if (uVar1 - 2 >= 2)
                    {
                        if (1 < uVar1)
                        {
                            if (-1 >= ven_log_filters[0xd].log_level)
                                return 0;
                            CamOsPrintf("[ven-e][%s] Not support CodecMode for COMPRESSED_FRAME_MAP_DUAL_CORE\n", ven_log_filters[0xd].tag_str);
                            return 0;
                        }
                        uVar3 = 0x100;
                    }
                    else
                        uVar3 = 0x200;
                    uVar2 = ((u32)(0x2000) / (u32)(uVar3));
                    uVar3 = ((u32)(-uVar2 & (height + 3U | 3) + uVar2) / (u32)(uVar2));
                    uVar3 = uVar3 * ((uVar2 * stride * 10 >> 3) + 0x1ff & 0xfffffe00);
                    if (uVar1 != 0)
                        return uVar3;
                    uVar1 = ((height + 3U & 0xfffffffc) + 0x13 >> 4) * (((u32)(stride * 0xa0) >> 3) + 0x1ff & 0xfffffe00);
                }
                else
                {
                    uVar1 = inst->codecMode;
                    if (uVar1 - 2 >= 2)
                    {
                        if (1 < uVar1)
                        {
                            if (-1 < ven_log_filters[0xd].log_level)
                            {
                                CamOsPrintf("[ven-e][%s] Not support CodecMode for COMPRESSED_FRAME_MAP_DUAL_CORE\n", ven_log_filters[0xd].tag_str);
                                return 0;
                            }
                            return 0;
                        }
                        uVar3 = 0x200;
                    }
                    else
                        uVar3 = 0x400;
                    uVar2 = ((u32)(0x4000) / (u32)(uVar3));
                    uVar3 = ((u32)((height + 3U | 3) + uVar2 & -uVar2) / (u32)(uVar2));
                    uVar3 = uVar3 * ((uVar2 * stride & 0x1fffffff) + 0x1ff & 0xfffffe00);
                    if (uVar1 != 0)
                        return uVar3;
                    uVar1 = ((height + 3U & 0xfffffffc) + 0x13 >> 4) * ((stride & 0x1ffffffU) * 0x10 + 0x1ff & 0xfffffe00);
                }
                if (uVar3 <= uVar1)
                    return uVar1;
                return uVar3;
            }
            if (pDramCfg == NULL)
                return 0;
            iVar5 = (height + 3U & 0xfffffffc) * (pDramCfg->tx16y + 0x1fU & 0xffffffe0);
            uVar1 = stride + 0x1fU & 0xffffffe0;
            iVar4 = uVar1 + 0x7f;
            if (iVar4 < 0)
                iVar4 = uVar1 + 0xfe;
            iVar4 = iVar4 >> 7;
        }
        return iVar5 * iVar4;
    }
    iVar4 = 1;
LAB_00072cd6:
    iVar5 = height >> iVar4;
    if (mapType - TILED_FRAME_NO_BANK_MAP < 2)
    {
        uVar1 = iVar5 + 0x7f;
        if ((int)uVar1 < 0)
            uVar1 = iVar5 + 0xfe;
        uVar1 = uVar1 & 0xffffff80;
    }
    else
    {
        if (mapType - TILED_FRAME_MB_RASTER_MAP < 2)
        {
            uVar1 = iVar5 * stride + 0x3fff;
            if ((int)uVar1 < 0)
                uVar1 = iVar5 * stride + 0x7ffe;
            return (uVar1 & 0xffffc000) << iVar4;
        }
        uVar1 = iVar5 + 0x3f;
        if ((int)uVar1 < 0)
            uVar1 = iVar5 + 0x7e;
        uVar1 = uVar1 & 0xffffffc0;
    }
    return stride * (uVar1 << iVar4);
}

#define VPU_ALIGN512(_x) (((_x) + 0x1ff) & ~0x1ff)

static const char ChromaScaleHor[] = {2, 1, 2, 1, 1, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1,
                                      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
static const char ChromaScaleVer[] = {2, 2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1,
                                      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

static uint32 CalcDualCoreChromaSize(CodecInst *inst, int32 height, uint32 tableSize, uint32 ctuSize, uint32 bits)
{
    uint32 mode = inst->codecMode;
    uint32 width;
    uint32 lines;
    uint32 size;
    uint32 sizeVlc;

    if (mode == 2 || mode == 3)
    {
        ctuSize *= 2;
    }
    else if (mode > 1)
    {
        VEN_LOG_ERR("Not support CodecMode for COMPRESSED_FRAME_MAP_DUAL_CORE\n");
        return 0;
    }

    if (mode == 0 || mode == 2 || mode == 22 || mode == 24 || mode == 32)
    {
        width = inst->CodecInfo->decInfo.InitParam.picWidth;
    }
    else
    {
        width = inst->CodecInfo->encInfo.openInfo->picWidth;
    }

    lines = tableSize / ctuSize;
    width = VPU_ALIGN16(width >> 1) + 16;
    size = ((((height + 3) | 3) + lines) & -lines) / lines * VPU_ALIGN512((width * lines * bits) >> 3);
    if (mode == 0)
    {
        sizeVlc = ((uint32)(VPU_ALIGN4(height) + 19) >> 4) * VPU_ALIGN512((width * 16 * bits) >> 3);
        if (size <= sizeVlc)
        {
            size = sizeVlc;
        }
    }

    return size;
}

int32 CalcChromaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg)
{
    int32 divY;
    int32 sizeX = 0;
    int32 sizeY = 0;
    int32 size;
    int32 fieldMap;

    if ((uint32)format > FORMAT_VYUY_P10_32BIT_LSB)
        return 0;
    divY = ChromaScaleVer[format];
    fieldMap = (mapType == TILED_FIELD_V_MAP || mapType == TILED_FIELD_NO_BANK_MAP) ? 1 : 0;
    switch (mapType)
    {
        case LINEAR_FRAME_MAP:
        case LINEAR_FIELD_MAP:
            switch (format)
            {
                case FORMAT_420:
                case FORMAT_420_P10_16BIT_MSB:
                case FORMAT_420_P10_16BIT_LSB:
                    sizeX = stride / 2;
                    sizeY = height / 2;
                    break;
                case FORMAT_420_P10_32BIT_MSB:
                case FORMAT_420_P10_32BIT_LSB:
                    sizeX = VPU_ALIGN16(stride / 2);
                    sizeY = height / 2;
                    break;
                case FORMAT_422:
                case FORMAT_422_P10_16BIT_MSB:
                case FORMAT_422_P10_16BIT_LSB:
                case FORMAT_422_P10_32BIT_MSB:
                case FORMAT_422_P10_32BIT_LSB:
                    sizeX = VPU_ALIGN32(stride / 2);
                    sizeY = height;
                    break;
                default:
                    break;
            }
            return (format == FORMAT_400) ? 0 : sizeX * sizeY;
        case COMPRESSED_FRAME_MAP:
            switch (format)
            {
                case FORMAT_420:
                case FORMAT_YUYV:
                case FORMAT_YVYU:
                case FORMAT_UYVY:
                case FORMAT_VYUY:
                    return VPU_ALIGN16(stride / 2) * height;
                default:
                    return (VPU_ALIGN64(stride / 2) + 32) * VPU_ALIGN4(height);
            }
        case COMPRESSED_FRAME_MAP_V50_LOSSLESS_10BIT:
            return (((VPU_ALIGN32(stride) >> 1) + 127) / 128 * VPU_ALIGN4(height) >> 1) * 160;
        case COMPRESSED_FRAME_MAP_V50_LOSSLESS_8BIT:
            return ((VPU_ALIGN32(stride) >> 1) + 127) / 128 * VPU_ALIGN4(height) * 64;
        case COMPRESSED_FRAME_MAP_V50_LOSSY:
            if (pDramCfg == NULL)
                return 0;
            return (((VPU_ALIGN32(stride) >> 1) + 127) / 128 * VPU_ALIGN4(height) >> 1) * VPU_ALIGN32(pDramCfg->tx16c);
        case COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_10BIT:
            return ((VPU_ALIGN32(stride) >> 1) + 127) / 128 * VPU_ALIGN4(height) * 160;
        case COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_8BIT:
            return ((VPU_ALIGN32(stride) >> 1) + 127) / 128 * VPU_ALIGN4(height) * 128;
        case COMPRESSED_FRAME_MAP_V50_LOSSY_422:
            if (pDramCfg == NULL)
                return 0;
            return ((VPU_ALIGN32(stride) >> 1) + 127) / 128 * VPU_ALIGN4(height) * VPU_ALIGN32(pDramCfg->tx16c);
        case COMPRESSED_FRAME_MAP_DUAL_CORE_8BIT:
            return CalcDualCoreChromaSize(inst, height, 0x4000, 512, 8);
        case COMPRESSED_FRAME_MAP_DUAL_CORE_10BIT:
            return CalcDualCoreChromaSize(inst, height, 0x2000, 256, 10);
        default:
            break;
    }
    sizeY = height >> fieldMap;
    if (mapType == TILED_FRAME_NO_BANK_MAP || mapType == TILED_FIELD_NO_BANK_MAP)
    {
        sizeX = stride / ChromaScaleHor[format];
        sizeX = (sizeX > 4096) ? 8192 : (sizeX > 2048) ? 4096 : (sizeX > 1024) ? 2048 : (sizeX > 512) ? 1024 : 512;
        if (format == FORMAT_400)
            return 0;
        return sizeX * (((sizeY / divY + 127) / 128 * 128) << fieldMap);
    }
    if (mapType == TILED_FRAME_MB_RASTER_MAP || mapType == TILED_FIELD_MB_RASTER_MAP)
    {
        size = (format == FORMAT_400) ? 0 : stride * sizeY / (ChromaScaleHor[format] * divY);
        return ((size + 16383) / 16384 * 16384) << fieldMap;
    }
    sizeX = (cbcrIntl == 1) ? stride : stride / ChromaScaleHor[format];
    sizeX = (sizeX > 4096) ? 8192 : (sizeX > 2048) ? 4096 : (sizeX > 1024) ? 2048 : (sizeX > 512) ? 1024 : 512;
    size = (format == FORMAT_400) ? 0 : sizeX * (((sizeY / divY + 63) / 64 * 64) << fieldMap);
    return size / ((cbcrIntl == 1) ? 2 : 1);
}
