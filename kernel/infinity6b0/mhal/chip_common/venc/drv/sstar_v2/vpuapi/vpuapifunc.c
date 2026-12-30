#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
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

RetType GetInstOfCodec(uint32 coreIdx, CodecInst **ppInst)
{
    vpu_instance_pool_t *pvVar1;
    int32 iVar2;

    __typeof__(*((CodecInst *)0)->CodecInfo) *p0;
    u32 uVar3;
    int iVar4;
    CodecInst *pCVar5;
    pvVar1 = codec3_get_instance_pool(coreIdx);
    if (pvVar1 != NULL)
    {
        iVar4 = 0;
        while( true )
        {
            pCVar5 = (CodecInst *)(pvVar1->codecInstPool[0] + iVar4);
            if (*(int *)(pvVar1->codecInstPool[0] + iVar4) == 0) break;
            iVar4 = iVar4 + 0x30;
            if (iVar4 == 0x300)
            {
                *ppInst = NULL;
                return RETCODE_FAILURE;
            }
        }
        pCVar5->codecMode = -1;
        pCVar5->codecModeAux = -1;
        pCVar5->logEnFlag = 0;
        pCVar5->inUse = 1;
        pCVar5->coreIdx = coreIdx;
        pCVar5->isDecoder = 1;
        iVar2 = ProductVpuGetId(coreIdx);
        pCVar5->productId = iVar2;
        __memzero(&pCVar5->CodecInfo,4);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
        p0 = CamOsMemCalloc(1,0x7ad0);
        pCVar5->CodecInfo = p0;
        if (p0 != NULL)
        {
            __memzero(p0,4);
            *ppInst = pCVar5;
            uVar3 = codec3_open_instance(pCVar5->coreIdx,pCVar5->instIndex);
            return uVar3 >> 0x1f;
        }
    }
    return RETCODE_INSUFFICIENT_RESOURCE;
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
    u8 tempBuf[8];

    tempBuf[7] = (u8)paraBuffer;
    tempBuf[0] = 0;
    tempBuf[1] = 0;
    tempBuf[2] = 0;
    tempBuf[3] = 0;
    tempBuf[4] = (u8)(paraBuffer >> 0x18);
    tempBuf[5] = (u8)(paraBuffer >> 0x10);
    tempBuf[6] = (u8)(paraBuffer >> 8);
    codec3_write_memory(coreIdx,baseAddr,tempBuf,8,1);
    if (0)
    {
    }
}

RetType CheckCodecInstanceEffective(EncHandle handle)
{
    RetType RVar1;
    u32 uVar2;

    if ((((handle != (EncHandle)0x0) && (RVar1 = CheckInstanceValidity(handle), RVar1 == RETCODE_SUCCESS)) && (handle->inUse != 0)) && (((uVar2 = handle->codecMode, uVar2 == 0xb || ((uVar2 & 0xfffffffd) == 1)) || ((uVar2 == 0x21 || (uVar2 == 8))))))
    {
        return RETCODE_SUCCESS;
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
    u8 tempBuf[8];

    tempBuf[7] = (u8)paraAddr;
    tempBuf[0] = 0;
    tempBuf[1] = 0;
    tempBuf[2] = 0;
    tempBuf[3] = 0;
    tempBuf[4] = (u8)(paraAddr >> 0x18);
    tempBuf[5] = (u8)(paraAddr >> 0x10);
    tempBuf[6] = (u8)(paraAddr >> 8);
    codec3_write_memory(coreIdx,baseAddr,tempBuf,8,1);
    if (0)
    {
    }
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
        yuv422Interleave = (fbArr[0].format >= FORMAT_YUYV && fbArr[0].format <= FORMAT_VYUY_P10_32BIT_LSB);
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
    uVar3 = ((width & 0xffff) + 0xf) >> 4;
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
            if (0x80 < uVar3)
                goto LAB_000723ce;
            uVar4 = 0;
            goto LAB_000723d6;
        default:
        LAB_000723ce:
            uVar4 = uVar3 << 4;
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
        CamOsPrintf("[ven-e][%s] %s:%d NOT ENOUGH SRAM: required(%d), sram(%d)\n", ven_log_filters[0xd].tag_str, __FUNCTION__, 0x375, uVar4, vb.size);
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

    vb.size = coreIdx;
    vb.phys_addr = codecMode;
    vb.base = (unsigned long)sa;
    vb.virt_addr = width;
    iVar1 = codec3_get_sram_memory(coreIdx,&vb);
    if (iVar1 < 0)
    {
        return 0;
    }
    iVar2 = ProductVpuGetId(coreIdx);
    if (vb.size == 0)
    {
        sa->bufSize = 0;
        (sa->u).coda9.useBitEnable = 0;
        (sa->u).coda9.useIpEnable = 0;
        (sa->u).coda9.useDbkYEnable = 0;
        (sa->u).coda9.bufBitUse = 0;
        (sa->u).coda9.bufDbkYUse = 0;
        (sa->u).coda9.bufIpAcDcUse = 0;
        return 0;
    }
    iVar1 = (sa->u).coda9.useBitEnable;
    sa->bufBase = vb.phys_addr;
    if (iVar1 == 1)
    {
        (sa->u).wave.bufIp = vb.phys_addr;
        if (5 < iVar2 - 2U)
        {
            return 0;
        }
        uVar4 = 1 << (iVar2 - 2U & 0xff);
        if ((uVar4 & 0xd) == 0)
        {
            if ((uVar4 & 0x30) == 0)
            {
                return 0;
            }
            uVar4 = width + 0xf & 0xfffffff0;
            if (profile == 2)
            {
                uVar4 = (uVar4 * 10 + 0x7f & 0xffffff80) >> 2;
            }
            else
            {
                uVar4 = uVar4 << 1;
            }
            uVar7 = 0;
        }
        else if (codecMode == 0x16)
        {
            uVar4 = (width + 0x7f & 0xffffff80) * 10;
LAB_000691f8:
            uVar4 = uVar4 >> 3;
            uVar7 = uVar4;
        }
        else if (codecMode == 0)
        {
            if (profile != 1)
            {
LAB_000691e6:
                uVar4 = (width + 0xf & 0xfffffff0) * 10 + 0x7f & 0xffffff80;
                goto LAB_000691f8;
            }
LAB_000691d0:
            uVar4 = width + 0x1f & 0xffffffe0;
            uVar7 = uVar4;
        }
        else if (codecMode == 0x18)
        {
            if (profile == 0x22) goto LAB_000691e6;
            uVar4 = width + 0xf & 0xfffffff0;
            uVar7 = uVar4;
        }
        else if (codecMode == 0x20)
        {
            if (profile == 0x11)
            {
                iVar1 = 8;
            }
            else
            {
                iVar1 = 10;
            }
            uVar4 = (width + 0x7f & 0xffffff80) * iVar1 >> 3;
            uVar7 = iVar1 * ((width >> 1) + 0x7f & 0xffffff80) * 2 >> 3;
        }
        else
        {
            if (codecMode == 2)
            {
                if (profile != 0x6e) goto LAB_000691d0;
                goto LAB_000691e6;
            }
            uVar4 = 0;
            uVar7 = 0;
        }
        uVar6 = uVar7 + uVar4;
        if (vb.size < uVar6) goto LAB_0006925a;
    }
    else
    {
        uVar7 = 0;
        uVar4 = 0;
        uVar6 = 0;
    }
    if ((sa->u).coda9.useIpEnable == 1)
    {
        (sa->u).coda9.useOvlEnable = uVar6 + vb.phys_addr;
        if (codecMode == 0x16)
        {
            uVar4 = width + 0x3f & 0xffffffc0;
            if (profile == 2)
            {
                uVar4 = uVar4 * 0x50 >> 3;
                uVar7 = uVar4;
            }
            else
            {
                uVar4 = uVar4 << 3;
                uVar7 = uVar4;
            }
LAB_0006934c:
            uVar3 = 0;
        }
        else
        {
            if (codecMode != 0)
            {
                if (codecMode == 2)
                {
                    if (profile == 0x6e) goto LAB_000692be;
                    goto LAB_000692a6;
                }
                if (codecMode == 0x18)
                {
                    uVar4 = width + 0xf & 0xfffffff0;
                    if (profile == 0x22)
                    {
                        uVar4 = uVar4 * 10;
                        uVar7 = uVar4;
                    }
                    else
                    {
                        uVar4 = uVar4 * 5;
                        uVar7 = uVar4;
                    }
                }
                else if (codecMode == 0x20)
                {
                    if (profile == 0x11)
                    {
                        iVar1 = 8;
                    }
                    else
                    {
                        iVar1 = 10;
                    }
                    uVar4 = (iVar1 * (width + 0x7f & 0xffffff80) >> 3) * 5;
                    uVar7 = (iVar1 * ((width >> 1) + 0x7f & 0xffffff80) * 2 >> 3) * 5;
                }
                goto LAB_0006934c;
            }
            if (profile == 1)
            {
LAB_000692a6:
                uVar3 = (width + 0x1f & 0xffffffe0) << 3;
            }
            else
            {
LAB_000692be:
                if (levelIdc < 0x96)
                {
                    uVar3 = (width + 0x3f & 0xffffffc0) * 0xd;
                }
                else
                {
                    uVar3 = ((width + 0x1f & 0xffffffe0) >> 1) * 0xd + (width + 0x3f & 0xffffffc0) * 4;
                }
            }
            uVar7 = 0;
            uVar4 = uVar3;
        }
        if (iVar2 - 6U < 2)
        {
            if (codecMode == 0)
            {
                if (profile == 2)
                {
                    iVar1 = 4;
                    iVar5 = 7;
                }
                else
                {
                    iVar1 = 3;
                    iVar5 = 5;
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
                {
                    iVar5 = 4;
                }
            }
            else
            {
                iVar1 = 0;
                iVar5 = 0;
            }
            uVar7 = width + 0x1f & 0xffffffe0;
            uVar4 = uVar7 * iVar5;
            uVar7 = uVar7 * iVar1;
        }
        uVar6 = uVar6 + uVar4 + uVar7;
        if (vb.size < uVar6) goto LAB_0006925a;
    }
    else
    {
        uVar3 = 0;
    }
    if ((sa->u).coda9.useDbkYEnable == 1)
    {
        (sa->u).coda9.useBtpEnable = uVar6 + vb.phys_addr;
        if (codecMode == 0x16)
        {
            uVar3 = width + 0x3f >> 6;
            iVar1 = 0x230;
LAB_000693ea:
            uVar3 = uVar3 * iVar1;
        }
        else if (codecMode == 0)
        {
            uVar3 = (width + 0x1f >> 5) * 0x48 + 0x7f & 0xffffff80;
        }
        else
        {
            if (codecMode == 0x18)
            {
                uVar3 = (width >> 4) + 0xf & 0xfffffff0;
                iVar1 = 0x28;
                goto LAB_000693ea;
            }
            if (codecMode == 0x20)
            {
                uVar3 = 0;
            }
        }
        if (iVar2 - 6U < 2)
        {
            uVar3 = (width + 0x3f & 0xffffffc0) << 2;
        }
        uVar6 = uVar6 + uVar3;
        if (vb.size < uVar6) goto LAB_0006925a;
    }
    if ((sa->u).coda9.bufBitUse == 1)
    {
        (sa->u).coda9.bufDbkCUse = uVar6 + vb.phys_addr;
        uVar6 = uVar6 + (width + 0x1f & 0xffffffe0);
        if (vb.size < uVar6) goto LAB_0006925a;
    }
    if ((sa->u).coda9.bufDbkYUse == 1)
    {
        (sa->u).coda9.bufBtpUse = uVar6 + vb.phys_addr;
        if (codecMode == 3)
        {
            uVar4 = width + 0xf & 0xfffffff0;
            if (profile == 2)
            {
                iVar1 = 5;
            }
            else
            {
                iVar1 = 4;
            }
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
                {
                    iVar5 = 5;
                }
            }
            else
            {
                iVar1 = 5;
                iVar5 = 3;
            }
            uVar4 = width + 0x3f & 0xffffffc0;
            iVar1 = uVar4 * iVar1;
            iVar5 = uVar4 * iVar5;
        }
        uVar6 = uVar6 + iVar5 + iVar1;
        if (vb.size < uVar6) goto LAB_0006925a;
    }
    if ((sa->u).coda9.bufIpAcDcUse == 1)
    {
        (sa->u).coda9.bufOvlUse = vb.phys_addr + uVar6;
        if (iVar2 == 6)
        {
            if (codecMode == 3)
            {
                iVar1 = 0x180;
            }
            else
            {
                iVar1 = 0x120;
            }
        }
        else
        {
            iVar1 = 0x150;
        }
        uVar6 = iVar1 * (width + 0x3f >> 6) + uVar6;
        if (vb.size < uVar6)
        {
LAB_0006925a:
            sa->bufSize = 0;
            return 0;
        }
    }
    sa->bufSize = uVar6;
    return 1;
}

int TiledMapTypeSet(uint32 coreIdx, TiledMapConfig *pMapCfg, int mapType, int stride, int interleave, DramCfg *pDramCfg)
{
    switch(pMapCfg->productId)
    {
        case 0:
        case 1:
        break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        return 1;
        default:
        return 0;
    }
    if (-1 < ven_log_filters[0xd].log_level)
    {
        CamOsPrintf("[ven-e][%s] invalid product id: %d\n",ven_log_filters[0xd].tag_str, pMapCfg->productId);
    }
    return 0x13;
}

int32 CalcStride(uint32 width, uint32 height, FormatFrmBuffer format, uint32 cbcrInterleave, TiledMapType mapType, uint32 isVP9)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;

    uVar3 = width + 0x1f & 0xffffffe0;
    if ((width < height) && ((mapType - TILED_FRAME_V_MAP < 4 || (mapType - TILED_FRAME_NO_BANK_MAP < 2))))
    {
        width = height + 0xf & 0xfffffff0;
    }
    if ((mapType == LINEAR_FRAME_MAP) || (mapType == LINEAR_FIELD_MAP))
    {
        if (cbcrInterleave == 1)
        {
            iVar1 = 2;
        }
        else
        {
            iVar1 = 1;
        }
        switch(format)
        {
            case FORMAT_420_P10_32BIT_MSB:
            case FORMAT_420_P10_32BIT_LSB:
            case FORMAT_422_P10_32BIT_MSB:
            case FORMAT_422_P10_32BIT_LSB:
            goto code_r0x0006956e;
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
            return uVar3;
        }
    }
    if (mapType == COMPRESSED_FRAME_MAP)
    {
        switch(format)
        {
            case FORMAT_420:
            case FORMAT_422:
            case FORMAT_YUYV:
            case FORMAT_YVYU:
            case FORMAT_UYVY:
            case FORMAT_VYUY:
            goto LAB_000696a2;
            default:
            return -1;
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
            width = ((width + 0xf & 0xfffffff0) * 5 + 0x1f & 0xffffffe0) >> 2;
        }
    }
    else if (2 < mapType - COMPRESSED_FRAME_MAP_V50_LOSSLESS_8BIT)
    {
        if (mapType - COMPRESSED_FRAME_MAP_DUAL_CORE_8BIT < 2)
        {
            return (width + 0xf & 0xfffffff0) + 0x10;
        }
        if (mapType - TILED_FRAME_NO_BANK_MAP < 2)
        {
LAB_00069670:
            if (0x1000 < width)
            {
                return 0x2000;
            }
            if (0x800 < width)
            {
                return 0x1000;
            }
            if (0x400 < width)
            {
                return 0x800;
            }
            if (0x200 < width)
            {
                return 0x400;
            }
            return 0x200;
        }
        if (1 < mapType - TILED_FRAME_MB_RASTER_MAP)
        {
            if (width < height)
            {
                width = height;
            }
            goto LAB_00069670;
        }
    }
    uVar3 = width + 0x1f & 0xffffffe0;
LAB_000696a2:
    return uVar3;
    code_r0x0006956e: if (isVP9 == 1)
    {
        uVar2 = (iVar1 * ((width >> 1) + 0xb)) / 0xc << 4;
        uVar3 = ((width + 0xb) / 0xc) * 0x10 + 0x1f & 0xffffffe0;
    }
    else
    {
        uVar2 = width + 0x1f & 0xffffffe0;
        uVar5 = (uVar2 + 0xb) / 0xc;
        uVar3 = uVar5 * 0x10;
        uVar2 = (iVar1 * ((uVar2 >> 1) + 0xb)) / 0xc;
        uVar4 = uVar2 * 0x20;
        uVar2 = uVar2 << 4;
        if ((uVar3 <= uVar4 && uVar4 + uVar5 * -0x10 != 0) && (uVar3 = uVar4, 2 < ven_log_filters[0xd].log_level))
        {
            CamOsPrintf("[ven-i][%s] double chromaStride size is bigger than lumaStride\n", ven_log_filters[0xd].tag_str,ven_log_filters[0xd].log_level,ven_log_filters, cbcrInterleave);
        }
    }
    if (cbcrInterleave != 1)
    {
        return uVar3;
    }
    if (uVar2 <= uVar3)
    {
        return uVar3;
    }
    return uVar2;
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

int32 CalcChromaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg)
{
    int iVar1;
    int a;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;

    switch(format)
    {
        case FORMAT_420:
        case FORMAT_420_P10_16BIT_MSB:
        case FORMAT_420_P10_16BIT_LSB:
        case FORMAT_420_P10_32BIT_MSB:
        case FORMAT_420_P10_32BIT_LSB:
        iVar7 = 2;
        iVar1 = iVar7;
        break;
        case FORMAT_422:
        case FORMAT_422_P10_16BIT_MSB:
        case FORMAT_422_P10_16BIT_LSB:
        case FORMAT_422_P10_32BIT_MSB:
        case FORMAT_422_P10_32BIT_LSB:
        iVar7 = 1;
        iVar1 = 2;
        break;
        case FORMAT_224:
        iVar7 = 2;
        iVar1 = 1;
        break;
        case FORMAT_444:
        case FORMAT_400:
        case FORMAT_YUYV:
        case FORMAT_YUYV_P10_16BIT_MSB:
        case FORMAT_YUYV_P10_16BIT_LSB:
        case FORMAT_YUYV_P10_32BIT_MSB:
        case FORMAT_YUYV_P10_32BIT_LSB:
        case FORMAT_YVYU:
        case FORMAT_YVYU_P10_16BIT_MSB:
        case FORMAT_YVYU_P10_16BIT_LSB:
        case FORMAT_YVYU_P10_32BIT_MSB:
        case FORMAT_YVYU_P10_32BIT_LSB:
        case FORMAT_UYVY:
        case FORMAT_UYVY_P10_16BIT_MSB:
        case FORMAT_UYVY_P10_16BIT_LSB:
        case FORMAT_UYVY_P10_32BIT_MSB:
        case FORMAT_UYVY_P10_32BIT_LSB:
        case FORMAT_VYUY:
        case FORMAT_VYUY_P10_16BIT_MSB:
        case FORMAT_VYUY_P10_16BIT_LSB:
        case FORMAT_VYUY_P10_32BIT_MSB:
        case FORMAT_VYUY_P10_32BIT_LSB:
        iVar7 = 1;
        iVar1 = iVar7;
        break;
        default:
        goto LAB_00069c62;
    }
    if ((mapType == TILED_FIELD_V_MAP) || (mapType == TILED_FIELD_NO_BANK_MAP))
    {
        iVar6 = 1;
LAB_00069b42:
        a = height >> iVar6;
        if (1 < mapType - TILED_FRAME_NO_BANK_MAP)
        {
            if (mapType - TILED_FRAME_MB_RASTER_MAP < 2)
            {
                if (format == FORMAT_400)
                {
                    iVar1 = 0;
                }
                else
                {
                    iVar1 = ((int)(stride * a) / (int)(iVar7 * iVar1));
                }
                uVar3 = iVar1 + 0x3fff;
                if ((int)uVar3 < 0)
                {
                    uVar3 = iVar1 + 0x7ffe;
                }
                return (uVar3 & 0xffffc000) << iVar6;
            }
            if (cbcrIntl != 1)
            {
                stride = ((int)(stride) / (int)(iVar7));
            }
            if (stride < 0x1001)
            {
                if (stride < 0x801)
                {
                    if (stride < 0x401)
                    {
                        if (stride < 0x201)
                        {
                            iVar7 = 0x200;
                        }
                        else
                        {
                            iVar7 = 0x400;
                        }
                    }
                    else
                    {
                        iVar7 = 0x800;
                    }
                }
                else
                {
                    iVar7 = 0x1000;
                }
            }
            else
            {
                iVar7 = 0x2000;
            }
            if (format == FORMAT_400)
            {
                iVar7 = 0;
            }
            else
            {
                iVar1 = ((int)(a) / (int)(iVar1));
                uVar3 = iVar1 + 0x3f;
                if ((int)uVar3 < 0)
                {
                    uVar3 = iVar1 + 0x7e;
                }
                iVar7 = ((uVar3 & 0xffffffc0) << iVar6) * iVar7;
            }
            if (cbcrIntl == 1)
            {
                iVar1 = 2;
            }
            else
            {
                iVar1 = 1;
            }
            iVar1 = ((int)(iVar7) / (int)(iVar1));
            return iVar1;
        }
        iVar7 = ((int)(stride) / (int)(iVar7));
        if (iVar7 < 0x1001)
        {
            if (iVar7 < 0x801)
            {
                if (iVar7 < 0x401)
                {
                    if (iVar7 < 0x201)
                    {
                        iVar7 = 0x200;
                    }
                    else
                    {
                        iVar7 = 0x400;
                    }
                }
                else
                {
                    iVar7 = 0x800;
                }
            }
            else
            {
                iVar7 = 0x1000;
            }
        }
        else
        {
            iVar7 = 0x2000;
        }
        if (format == FORMAT_400)
        {
            return 0;
        }
        iVar1 = ((int)(a) / (int)(iVar1));
        uVar3 = iVar1 + 0x7f;
        if ((int)uVar3 < 0)
        {
            uVar3 = iVar1 + 0xfe;
        }
        return ((uVar3 & 0xffffff80) << iVar6) * iVar7;
    }
    if ((mapType != LINEAR_FRAME_MAP) && (mapType != LINEAR_FIELD_MAP))
    {
        iVar6 = 0;
        if (mapType == COMPRESSED_FRAME_MAP)
        {
            if (((u32)format < 0x1d) && ((1 << (format & 0xff) & 0x10842001U) != 0))
            {
                return height * (stride / 2 + 0xfU & 0xfffffff0);
            }
            uVar4 = (stride / 2 + 0x3fU & 0xffffffc0) + 0x20;
            uVar3 = height + 3U & 0xfffffffc;
LAB_000699e6:
            return uVar4 * uVar3;
        }
        if (mapType == COMPRESSED_FRAME_MAP_V50_LOSSLESS_10BIT)
        {
            iVar7 = (int)(stride + 0x1fU & 0xffffffe0) >> 1;
            iVar1 = iVar7 + 0x7f;
            if (iVar1 < 0)
            {
                iVar1 = iVar7 + 0xfe;
            }
            uVar4 = 0xa0;
            uVar3 = (int)((iVar1 >> 7) * (height + 3U & 0xfffffffc)) >> 1;
            goto LAB_000699e6;
        }
        if (mapType == COMPRESSED_FRAME_MAP_V50_LOSSLESS_8BIT)
        {
            iVar7 = (int)(stride + 0x1fU & 0xffffffe0) >> 1;
            iVar1 = iVar7 + 0x7f;
            if (iVar1 < 0)
            {
                iVar1 = iVar7 + 0xfe;
            }
            return (iVar1 >> 7) * (height + 3U & 0xfffffffc) * 0x40;
        }
        if (mapType == COMPRESSED_FRAME_MAP_V50_LOSSY)
        {
            if (pDramCfg == NULL)
            {
                return 0;
            }
            iVar1 = (int)(stride + 0x1fU & 0xffffffe0) >> 1;
            iVar7 = iVar1 + 0x7f;
            if (iVar7 < 0)
            {
                iVar7 = iVar1 + 0xfe;
            }
            uVar4 = pDramCfg->tx16c + 0x1fU & 0xffffffe0;
            uVar3 = (int)((iVar7 >> 7) * (height + 3U & 0xfffffffc)) >> 1;
            goto LAB_000699e6;
        }
        if (mapType == COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_10BIT)
        {
            iVar1 = (int)(stride + 0x1fU & 0xffffffe0) >> 1;
            iVar7 = iVar1 + 0x7f;
            if (iVar7 < 0)
            {
                iVar7 = iVar1 + 0xfe;
            }
            iVar1 = (iVar7 >> 7) * (height + 3U & 0xfffffffc);
            uVar3 = 0xa0;
LAB_00069ab6:
            return uVar3 * iVar1;
        }
        if (mapType == COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_8BIT)
        {
            iVar7 = (int)(stride + 0x1fU & 0xffffffe0) >> 1;
            iVar1 = iVar7 + 0x7f;
            if (iVar1 < 0)
            {
                iVar1 = iVar7 + 0xfe;
            }
            return (iVar1 >> 7) * (height + 3U & 0xfffffffc) * 0x80;
        }
        if (mapType == COMPRESSED_FRAME_MAP_V50_LOSSY_422)
        {
            if (pDramCfg == NULL)
            {
                return 0;
            }
            iVar7 = (int)(stride + 0x1fU & 0xffffffe0) >> 1;
            iVar1 = iVar7 + 0x7f;
            if (iVar1 < 0)
            {
                iVar1 = iVar7 + 0xfe;
            }
            uVar3 = pDramCfg->tx16c + 0x1fU & 0xffffffe0;
            iVar1 = (iVar1 >> 7) * (height + 3U & 0xfffffffc);
            goto LAB_00069ab6;
        }
        if (mapType != COMPRESSED_FRAME_MAP_DUAL_CORE_8BIT)
        {
            if (mapType != COMPRESSED_FRAME_MAP_DUAL_CORE_10BIT) goto LAB_00069b42;
            uVar3 = inst->codecMode;
            if (uVar3 - 2 < 2)
            {
                uVar4 = 0x200;
LAB_00069b2c:
                if ((uVar3 == 2) || ((uVar3 == 0x16 || (uVar3 == 0x18)))) goto LAB_00069cbc;
                uVar5 = ((inst->CodecInfo->encInfo).openInfo)->picWidth;
            }
            else
            {
                if (1 < uVar3) goto LAB_00069ace;
                uVar4 = 0x100;
                if ((uVar3 != 0) && (uVar3 != 0x20)) goto LAB_00069b2c;
LAB_00069cbc:
                uVar5 = (inst->CodecInfo->encInfo).frameBufPool[0].bufYBot;
            }
            uVar2 = ((u32)(0x2000) / (u32)(uVar4));
            iVar1 = ((uVar5 >> 1) + 0xf & 0xfffffff0) + 0x10;
            uVar5 = height + 3U & 0xfffffffc;
            uVar4 = ((u32)(-uVar2 & uVar5 + 3 + uVar2) / (u32)(uVar2));
            uVar4 = ((iVar1 * uVar2 * 10 >> 3) + 0x1ff & 0xfffffe00) * uVar4;
            if (uVar3 != 0)
            {
                return uVar4;
            }
            uVar3 = iVar1 * 0xa0;
            goto LAB_00069d06;
        }
        uVar3 = inst->codecMode;
        if (uVar3 - 2 < 2)
        {
            uVar4 = 0x400;
LAB_00069af6:
            if ((uVar3 == 2) || ((uVar3 == 0x16 || (uVar3 == 0x18)))) goto LAB_00069c68;
            uVar5 = ((inst->CodecInfo->encInfo).openInfo)->picWidth;
        }
        else
        {
            if (1 < uVar3)
            {
LAB_00069ace:
                if (ven_log_filters[0xd].log_level < 0)
                {
                    return 0;
                }
                CamOsPrintf("[ven-e][%s] Not support CodecMode for COMPRESSED_FRAME_MAP_DUAL_CORE\n", ven_log_filters[0xd].tag_str);
                return 0;
            }
            uVar4 = 0x200;
            if ((uVar3 != 0) && (uVar3 != 0x20)) goto LAB_00069af6;
LAB_00069c68:
            uVar5 = (inst->CodecInfo->encInfo).frameBufPool[0].bufYBot;
        }
        uVar2 = ((u32)(0x4000) / (u32)(uVar4));
        iVar1 = ((uVar5 >> 1) + 0xf & 0xfffffff0) + 0x10;
        uVar5 = height + 3U & 0xfffffffc;
        uVar4 = ((u32)(-uVar2 & uVar5 + 3 + uVar2) / (u32)(uVar2));
        uVar4 = ((iVar1 * uVar2 * 8 >> 3) + 0x1ff & 0xfffffe00) * uVar4;
        if (uVar3 != 0)
        {
            return uVar4;
        }
        uVar3 = iVar1 * 0x80;
LAB_00069d06:
        uVar3 = ((uVar3 >> 3) + 0x1ff & 0xfffffe00) * (uVar5 + 0x13 >> 4);
        if (uVar4 < uVar3)
        {
            uVar4 = uVar3;
        }
        return uVar4;
    }
    switch(format)
    {
        case FORMAT_420:
        case FORMAT_420_P10_16BIT_MSB:
        case FORMAT_420_P10_16BIT_LSB:
        uVar3 = stride / 2;
        break;
        case FORMAT_422:
        case FORMAT_422_P10_16BIT_MSB:
        case FORMAT_422_P10_16BIT_LSB:
        case FORMAT_422_P10_32BIT_MSB:
        case FORMAT_422_P10_32BIT_LSB:
        uVar3 = stride / 2 + 0x1fU & 0xffffffe0;
        goto LAB_0006997c;
        default:
        height = 0;
        uVar3 = 0;
LAB_0006997c:
        if (format == FORMAT_400)
        {
LAB_00069c62:
            return 0;
        }
        goto LAB_00069982;
        case FORMAT_420_P10_32BIT_MSB:
        case FORMAT_420_P10_32BIT_LSB:
        uVar3 = stride / 2 + 0xfU & 0xfffffff0;
    }
    height = height / 2;
LAB_00069982:
    return uVar3 * height;
}
