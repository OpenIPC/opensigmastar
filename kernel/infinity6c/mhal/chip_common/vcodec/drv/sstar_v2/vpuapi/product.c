#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "wave/wave5.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_RETURN_ERR(line, err)                              \
    do                                                         \
    {                                                          \
        VEN_ERR("[%s:%u] RETURN ERR\n", __func__, line);       \
        return err;                                            \
    } while (0)

#define MAX_NUM_VPU_CORE    1
#define W_HEVC_ENC          0x01
#define W_AVC_ENC           0x03
#define VPU_128BIT_LE       16
#define ENC_MAX_BITRATE     700000000
#define ENC_MIN_PIC_WIDTH   256
#define ENC_MIN_PIC_HEIGHT  128
#define ENC_MAX_PIC_WIDTH   8192
#define ENC_MAX_PIC_HEIGHT  8192

VpuAttr g_stVpuCoreAttributes[MAX_NUM_VPU_CORE];

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_PRODUCT;

RetType DrvVcodecProductVpuEncGetRdWrPtr(CodecInst *pstInst, PhyAddr *pu64RdPtr, PhyAddr *pu64WrPtr, uint8 bGetFromDumpreg)
{
    EncInfo *pstEncInfo = &pstInst->CodecInfo->encInfo;
    RetType eRet;

    eRet = DrvVcodecWave5VpuEncGetRdWrPtr(pstInst, pu64RdPtr, pu64WrPtr, bGetFromDumpreg);
    if (eRet != RETCODE_SUCCESS)
    {
        *pu64RdPtr = pstEncInfo->streamReadAddr;
        *pu64WrPtr = pstEncInfo->streamWriteAddr;
    }
    else
    {
        pstEncInfo->streamReadAddr = *pu64RdPtr;
        pstEncInfo->streamWriteAddr = *pu64WrPtr;
    }

    return eRet;
}

RetType DrvVcodecProductVpuAllocateFramebuffer(CodecInst *pstInst, FrameBuffer_t *parrstFrameBuff,
                                               vpuBuffer_t *pstVpuBuff, int32 s32GdiIndex,
                                               FrameBufferAllocInfo *pstFbAllocInfo, FramebufferAllocType eFbType)
{
    int32 i;
    EncInfo *pstEncInfo = &pstInst->CodecInfo->encInfo;
    uint32 u32CbCrInterleave = pstFbAllocInfo->cbcrInterleave;
    uint32 u32Nv21 = pstFbAllocInfo->nv21;
    int32 s32Endian = pstFbAllocInfo->endian;
    int32 s32Stride = pstFbAllocInfo->stride;
    int32 s32Num = pstFbAllocInfo->num;
    TiledMapType eMapType = pstFbAllocInfo->mapType;
    FormatFrmBuffer eFormat = pstFbAllocInfo->format;
    RetType eRet = RETCODE_SUCCESS;

    for (i = 0; i < s32Num; i++)
    {
        if (parrstFrameBuff[i].updateFbInfo == 1)
        {
            parrstFrameBuff[i].updateFbInfo = 0;
            parrstFrameBuff[i].myIndex = i + s32GdiIndex;
            parrstFrameBuff[i].stride = s32Stride;
            if (pstInst->codecMode != W_HEVC_ENC && pstInst->codecMode != W_AVC_ENC)
                parrstFrameBuff[i].height = pstFbAllocInfo->height;
            parrstFrameBuff[i].mapType = eMapType;
            parrstFrameBuff[i].format = eFormat;
            parrstFrameBuff[i].cbcrInterleave = (eMapType >= COMPRESSED_FRAME_MAP) ? 1 : u32CbCrInterleave;
            parrstFrameBuff[i].nv21 = u32Nv21;
            parrstFrameBuff[i].endian = (eMapType >= COMPRESSED_FRAME_MAP) ? VPU_128BIT_LE : s32Endian;
            parrstFrameBuff[i].sourceLBurstEn = 0;
            if (pstInst->codecMode == W_HEVC_ENC || pstInst->codecMode == W_AVC_ENC)
            {
                parrstFrameBuff[i].lumaBitDepth = pstEncInfo->openInfo->EncStdParam.waveParam.internalBitDepth;
                parrstFrameBuff[i].chromaBitDepth = pstEncInfo->openInfo->EncStdParam.waveParam.internalBitDepth;
            }
        }
    }

    switch (eMapType)
    {
        case LINEAR_FRAME_MAP:
        case LINEAR_FIELD_MAP:
        case COMPRESSED_FRAME_MAP:
            if (pstInst->codecMode == W_HEVC_ENC || pstInst->codecMode == W_AVC_ENC)
                eRet = DrvVcodecVpuFuncUpdateFrameBufferAddr(eMapType, parrstFrameBuff, s32Num,
                                                             pstEncInfo->openInfo->reservedBufSize);
            else
                eRet = DrvVcodecVpuFuncUpdateFrameBufferAddr(eMapType, parrstFrameBuff, s32Num, 0);
            break;
        default:
            break;
    }

    return eRet;
}

RetType DrvVcodecProductVpuRegisterFramebuffer(CodecInst *pstInst)
{
    RetType eRet;
    FrameBuffer_t *parrstFrameBuff;
    int32 s32GdiIndex;
    EncInfo *pstEncInfo = &pstInst->CodecInfo->encInfo;

    if (pstEncInfo->mapType < COMPRESSED_FRAME_MAP)
        return RETCODE_NOT_SUPPORTED_FEATURE;

    parrstFrameBuff = pstEncInfo->frameBufPool;
    s32GdiIndex = pstEncInfo->frmBuffersNum;
    eRet = DrvVcodecWave5VpuEncRegisterFramebuffer(pstInst, parrstFrameBuff, COMPRESSED_FRAME_MAP, s32GdiIndex);

    return eRet;
}

RetType DrvVcodecProductCheckEncOpenParam(EncOpenInfo *pstEncOpenInfo)
{
    int32 s32PicWidth;
    int32 s32PicHeight;

    if (pstEncOpenInfo == NULL)
        VEN_RETURN_ERR(1111, RETCODE_UNKNOW_PARAM);

    if (pstEncOpenInfo->coreIdx >= MAX_NUM_VPU_CORE)
        VEN_RETURN_ERR(1116, RETCODE_UNKNOW_PARAM);

    s32PicWidth = pstEncOpenInfo->picWidth;
    s32PicHeight = pstEncOpenInfo->picHeight;

    if (pstEncOpenInfo->frameRateInfo == 0)
        VEN_RETURN_ERR(1127, RETCODE_UNKNOW_PARAM);

    if (pstEncOpenInfo->bitRate > ENC_MAX_BITRATE)
        VEN_RETURN_ERR(1132, RETCODE_UNKNOW_PARAM);

    if (s32PicWidth < ENC_MIN_PIC_WIDTH || s32PicWidth > ENC_MAX_PIC_WIDTH)
        VEN_RETURN_ERR(1168, RETCODE_UNKNOW_PARAM);

    if (s32PicHeight < ENC_MIN_PIC_HEIGHT || s32PicHeight > ENC_MAX_PIC_HEIGHT)
        VEN_RETURN_ERR(1173, RETCODE_UNKNOW_PARAM);

    return RETCODE_SUCCESS;
}
