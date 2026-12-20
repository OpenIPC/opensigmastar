#include "../../../hal/m6/fwVPU_if.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "../misc/mhal_venc_debug.h"
#include "../inc/drv_codec40_common.h"
#include "wave/wave5.h"

#define MAX_NUM_VPU_CORE            1
#define MAX_NUM_INSTANCE            32
#define MAX_GDI_IDX                 31
#define MAX_REG_FRAME               (MAX_GDI_IDX * 2)
#define MAX_FRAMEBUFFER_COUNT       31
#define VPU_BUSY_CHECK_TIMEOUT      10000

#ifndef TRUE
#define TRUE                        1
#endif
#ifndef FALSE
#define FALSE                       0
#endif

#define PRODUCT_ID_980              0
#define PRODUCT_ID_960              1
#define PRODUCT_ID_512              2
#define PRODUCT_ID_520              3
#define PRODUCT_ID_515              4
#define PRODUCT_ID_525              5
#define PRODUCT_ID_521              6
#define PRODUCT_ID_511              7

#define PRODUCT_ID_W_SERIES(x)      (x == PRODUCT_ID_512 || x == PRODUCT_ID_520 || x == PRODUCT_ID_515 || x == PRODUCT_ID_525 || x == PRODUCT_ID_521 || x == PRODUCT_ID_511)
#define PRODUCT_ID_NOT_W_SERIES(x)  !PRODUCT_ID_W_SERIES(x)

#define WAVE521C_DUAL_CODE          0x521D

#define AVC_DEC                     0
#define VC1_DEC                     1
#define AVS_DEC                     5
#define VPX_DEC                     7
#define AVC_ENC                     8
#define W_HEVC_DEC                  0x00
#define W_HEVC_ENC                  0x01
#define W_AVC_DEC                   0x02
#define W_AVC_ENC                   0x03
#define W_VP9_DEC                   0x16
#define W_AVS2_DEC                  0x18
#define W_SVAC_DEC                  0x20
#define W_SVAC_ENC                  0x21

#define AVC_AUX_MVC                 1

#define DEC_SEQ_END                 2
#define DEC_BUF_FLUSH               8
#define ENC_SEQ_END                 2

#define INT_BIT_SEQ_INIT            1
#define INT_WAVE5_INIT_SEQ          6

#define VPU_REORDER_ENABLE          1
#define FF_FRAME                    1

#define SPS_RBSP                    0
#define PPS_RBSP_MVC                3
#define CODEOPT_ENC_VCL             (1 << 1)
#define CODEOPT_ENC_VPS             (1 << 2)
#define CODEOPT_ENC_SPS             (1 << 3)
#define CODEOPT_ENC_PPS             (1 << 4)

#define HEVC_MAX_SUB_LAYER_ID       6
#define SVAC_MAX_SUB_LAYER_ID       3
#define SCALER_STEP                 2

#define SEQ_CHANGE_INTER_RES_CHANGE (1 << 17)

#define W5_RET_DEC_DISPLAY_SIZE     (0x01D8)

#define VPU_ALIGN8(_x)              (((_x) + 0x07) & ~0x07)
#define VPU_ALIGN16(_x)             (((_x) + 0x0f) & ~0x0f)
#define VPU_ALIGN64(_x)             (((_x) + 0x3f) & ~0x3f)
#define VPU_ALIGN256(_x)            (((_x) + 0xff) & ~0xff)

#define WAVE5_DEC_VP9_MVCOL_BUF_SIZE(_w, _h)    (((VPU_ALIGN64(_w) * VPU_ALIGN64(_h)) >> 2))
#define WAVE5_FBC_LUMA_TABLE_SIZE(_w, _h)       (VPU_ALIGN16(_h) * VPU_ALIGN256(_w) / 32)
#define WAVE5_FBC_CHROMA_TABLE_SIZE(_w, _h)     (VPU_ALIGN16(_h) * VPU_ALIGN256(_w / 2) / 32)

#define INVALID_CORE_INDEX_RETURN_ERROR(_coreIdx) \
    if (_coreIdx >= MAX_NUM_VPU_CORE)             \
        return -1;

#define VPUAPI_ERR(fmt, args...)                                                                          \
    do                                                                                                    \
    {                                                                                                     \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                                  \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);                \
    } while (0)

#define VPUAPI_WRN(fmt, args...)                                                                          \
    do                                                                                                    \
    {                                                                                                     \
        if (ven_log_filters[ven_log_tag].log_level >= 1)                                                  \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);                \
    } while (0)

#define VPUAPI_INFO(fmt, args...)                                                                         \
    do                                                                                                    \
    {                                                                                                     \
        if (ven_log_filters[ven_log_tag].log_level >= 3)                                                  \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);                \
    } while (0)

#define VPUAPI_RETURN_ERR(line)                                 \
    do                                                          \
    {                                                           \
        VPUAPI_ERR("[%s:%u] RETURN ERR\n", __func__, line);     \
        return RETCODE_UNKNOW_PARAM;                            \
    } while (0)

static const ushort *s_pusBitCode[MAX_NUM_VPU_CORE] = {NULL};

static int s_bitCodeSize[MAX_NUM_VPU_CORE] = {0};

uint32 __VPU_BUSY_TIMEOUT = VPU_BUSY_CHECK_TIMEOUT;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VPUAPI;

static inline RetType CheckDecInstanceValidity(CodecInst *pInstance)
{
    RetType ret;

    if (pInstance == NULL)
        return RETCODE_INVALID_HANDLE;

    ret = CheckInstanceValidity(pInstance);
    if (ret != RETCODE_SUCCESS)
    {
        return RETCODE_INVALID_HANDLE;
    }
    if (!pInstance->inUse)
    {
        return RETCODE_INVALID_HANDLE;
    }

    return ProductVpuDecCheckCapability(pInstance);
}

int32 VPU_IsInit(uint32 coreIdx)
{
    int32 pc;

    INVALID_CORE_INDEX_RETURN_ERROR(coreIdx);

    pc = ProductVpuIsInit(coreIdx);

    return pc;
}

int32 VPU_WaitInterrupt(uint32 coreIdx, int timeout)
{
    int32      ret;
    CodecInst *instance;

    INVALID_CORE_INDEX_RETURN_ERROR(coreIdx);

    if ((instance = GetPendedInstance(coreIdx)) != NULL)
    {
        ret = ProductVpuWaitInterrupt(instance, timeout);
    }
    else
    {
        ret = -1;
    }

    return ret;
}

int32 VPU_WaitInterruptEx(VpuHandle handle, int timeout)
{
    int32      ret;
    CodecInst *pInstance;

    pInstance = handle;

    INVALID_CORE_INDEX_RETURN_ERROR(pInstance->coreIdx);

    ret = ProductVpuWaitInterrupt(pInstance, timeout);

    return ret;
}

void VPU_ClearInterrupt(uint32 coreIdx)
{
    ProductVpuClearInterrupt(coreIdx, 0xffff);
}

void VPU_ClearInterruptEx(VpuHandle handle, int32 intrFlag)
{
    CodecInst *pInstance;

    pInstance = handle;

    ProductVpuClearInterrupt(pInstance->coreIdx, intrFlag);
}

int VPU_GetFrameBufSize(VpuHandle handle, int coreIdx, int stride, int height, int mapType, int format, int interleave,
                        DramCfg *pDramCfg)
{
    int        productId;
    CodecInst *pInstance = handle;

    if (coreIdx < 0 || coreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    productId = ProductVpuGetId(coreIdx);

    return ProductCalculateFrameBufSize(pInstance, productId, stride, height, (TiledMapType)mapType,
                                        (FormatFrmBuffer)format, (uint32)interleave, pDramCfg);
}

int VPU_GetProductId(int coreIdx)
{
    return PRODUCT_ID_521;
}

int VPU_GetOpenInstanceNum(uint32 coreIdx)
{
    INVALID_CORE_INDEX_RETURN_ERROR(coreIdx);

    return codec3_get_instance_num(coreIdx);
}

static inline RetType InitializeVPU(uint32 coreIdx, const ushort *code, uint32 size)
{
    RetType ret;

    if (codec3_init(coreIdx) < 0)
        return RETCODE_FAILURE;

    if (codec3_get_instance_num(coreIdx) > 0)
    {
        if (ProductVpuScan(coreIdx) == 0)
        {
            return RETCODE_NOT_FOUND_VPU_DEVICE;
        }
    }

    InitInstPoolForCodec(coreIdx);

    ret = ProductVpuReset(coreIdx, SW_RESET_ON_BOOT);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    ret = ProductVpuInit(coreIdx, (void *)code, size);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    return RETCODE_SUCCESS;
}

RetType VPU_Init(uint32 coreIdx)
{
    if (coreIdx >= MAX_NUM_VPU_CORE)
        VPUAPI_RETURN_ERR(180);

    if (s_bitCodeSize[coreIdx] == 0)
        return RETCODE_NOT_FOUND_BITCODE_PATH;

    return InitializeVPU(coreIdx, s_pusBitCode[coreIdx], s_bitCodeSize[coreIdx]);
}

RetType VPU_InitWithBitcode(uint32 coreIdx, const ushort *code, uint32 size)
{
    if (coreIdx >= MAX_NUM_VPU_CORE)
        VPUAPI_RETURN_ERR(191);
    if (code == NULL || size == 0)
        VPUAPI_RETURN_ERR(193);

    s_pusBitCode[coreIdx]  = NULL;
    s_bitCodeSize[coreIdx] = 0;

    return InitializeVPU(coreIdx, code, size);
}

RetType VPU_DeInit(uint32 coreIdx)
{
    int ret;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        VPUAPI_RETURN_ERR(205);

    LockCore(coreIdx);
    if (s_pusBitCode[coreIdx])
    {
        CamOsMemRelease((void *)s_pusBitCode[coreIdx]);
        ven_mem_allc_release_cnt--;
    }

    s_pusBitCode[coreIdx]  = NULL;
    s_bitCodeSize[coreIdx] = 0;
    UnlockCore(coreIdx);

    ret = codec3_release(coreIdx);
    if (ret != 0)
        return RETCODE_FAILURE;

    return RETCODE_SUCCESS;
}

RetType VPU_GetVersionInfo(uint32 coreIdx, uint32 *versionInfo, uint32 *revision, uint32 *productId)
{
    RetType ret;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        VPUAPI_RETURN_ERR(232);

    LockCore(coreIdx);

    if (ProductVpuIsInit(coreIdx) == 0)
    {
        UnlockCore(coreIdx);
        return RETCODE_NOT_INITIALIZED;
    }

    if (GetPendedInstance(coreIdx))
    {
        UnlockCore(coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    if (productId != NULL)
    {
        *productId = ProductVpuGetId(coreIdx);
    }
    ret = ProductVpuGetVersion(coreIdx, versionInfo, revision);

    UnlockCore(coreIdx);

    return ret;
}

RetType VPU_GetProductInfo(uint32 coreIdx, VpuAttr *productInfo)
{
    RetType ret;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        VPUAPI_RETURN_ERR(261);

    LockCore(coreIdx);

    if (ProductVpuIsInit(coreIdx) == 0)
    {
        UnlockCore(coreIdx);
        return RETCODE_NOT_INITIALIZED;
    }

    if (GetPendedInstance(coreIdx))
    {
        UnlockCore(coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }
    productInfo->productId = ProductVpuGetId(coreIdx);
    ret                    = ProductVpuGetProductInfo(coreIdx, productInfo);

    UnlockCore(coreIdx);

    return ret;
}

RetType VPU_DecOpen(void *pWrapperCtx)
{
    CodecInst *  pInstance;
    DecInfo *    pDecoderInfomation;
    RetType      ret;
    MhalVdecCtx *pCtx      = (MhalVdecCtx *)pWrapperCtx;
    DecOpenInfo *pOpenInfo = pCtx->pDecOpenInfo;

    ret = ProductCheckDecOpenParam(pOpenInfo);
    if (ret != RETCODE_SUCCESS)
        return ret;

    LockCore(pOpenInfo->coreIdx);

    if (VPU_IsInit(pOpenInfo->coreIdx) == 0)
    {
        UnlockCore(pOpenInfo->coreIdx);
        return RETCODE_NOT_INITIALIZED;
    }

    pInstance            = pCtx->pHandle;
    pInstance->isDecoder = TRUE;
    pDecoderInfomation   = &pInstance->CodecInfo->decInfo;

    if (pOpenInfo->bitstreamFormat == STD_AVC)
    {
        pInstance->codecMode = W_AVC_DEC;
    }
    else if (pOpenInfo->bitstreamFormat == STD_HEVC)
    {
        pInstance->codecMode = W_HEVC_DEC;
    }
    else if (pOpenInfo->bitstreamFormat == STD_VP9)
    {
        pInstance->codecMode = W_VP9_DEC;
    }
    else if (pOpenInfo->bitstreamFormat == STD_AVS2)
    {
        pInstance->codecMode = W_AVS2_DEC;
    }
    else if (pOpenInfo->bitstreamFormat == STD_SVAC)
    {
        pInstance->codecMode = W_SVAC_DEC;
    }
    else
    {
        UnlockCore(pOpenInfo->coreIdx);
        VPUAPI_RETURN_ERR(330);
    }

    pDecoderInfomation->wtlEnFlag = pOpenInfo->wtlEnFlag;
    pDecoderInfomation->wtlMode   = pOpenInfo->wtlMode;
    if (!pDecoderInfomation->wtlEnFlag)
        pDecoderInfomation->wtlMode = 0;
    pDecoderInfomation->customDisableFlag    = pOpenInfo->customDisableFlag;
    pDecoderInfomation->streamWriteAddr      = pOpenInfo->bitstreamBuffer;
    pDecoderInfomation->streamReadAddr       = pOpenInfo->bitstreamBuffer;
    pDecoderInfomation->frameDelay           = -1;
    pDecoderInfomation->startOfStreamBufAddr = pOpenInfo->bitstreamBuffer;
    pDecoderInfomation->streamBufSize        = pOpenInfo->bitstreamBufferSize;
    pDecoderInfomation->endOfStreamBufAddr   = pOpenInfo->bitstreamBuffer + pOpenInfo->bitstreamBufferSize;
    pDecoderInfomation->reorderEnable        = VPU_REORDER_ENABLE;
    pDecoderInfomation->mirrorDirectInfo     = MIRDIR_NONE;
    pDecoderInfomation->targetSubLayerId     = -1;

    if ((ret = ProductVpuDecBuildUpOpenParam(pInstance, pOpenInfo)) != RETCODE_SUCCESS)
    {
        UnlockCore(pInstance->coreIdx);
        return ret;
    }

    pDecoderInfomation->tiled2LineEnFlag = pOpenInfo->tiled2LineEnFlag;
    pDecoderInfomation->tiled2LineMode   = pOpenInfo->tiled2LineMode;
    if (!pDecoderInfomation->tiled2LineEnFlag)
        pDecoderInfomation->tiled2LineMode = 0;

    if (!pDecoderInfomation->wtlEnFlag)
        pDecoderInfomation->wtlMode = 0;

    memset((void *)&pDecoderInfomation->cacheInfo, 0x00, sizeof(CacheInfo));

    UnlockCore(pInstance->coreIdx);

    return RETCODE_SUCCESS;
}

RetType VPU_DecClose(void *pmhalHandle, DecHandle handle)
{
    CodecInst *    pInstance;
    DecInfo *      pDecoderInfomation;
    RetType        ret;
    int            i;
    codec3_info_t *pcodec3_device;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    pInstance = handle;
    if (!pInstance)
    {
        return RETCODE_INVALID_HANDLE;
    }
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    pcodec3_device     = codec3_get_device_info(pInstance->coreIdx);

    LockCore(pInstance->coreIdx);

    if (!pcodec3_device->bVencDevReset)
    {
        if ((ret = ProductVpuDecFiniSeq(pInstance)) != RETCODE_SUCCESS)
        {
            if (pInstance->logEnFlag)
                codec3_log(pInstance->coreIdx, DEC_SEQ_END, 2);

            if (ret == RETCODE_VPU_STILL_RUNNING)
            {
                UnlockCore(pInstance->coreIdx);
                return ret;
            }
        }
    }
    if (pInstance->logEnFlag)
        codec3_log(pInstance->coreIdx, DEC_SEQ_END, 0);

    if (GetPendedInstance(pInstance->coreIdx) == pInstance)
        UnpendInstance(pInstance->coreIdx);

    UnlockCore(pInstance->coreIdx);

    if (pDecoderInfomation->vbSlice.size)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pDecoderInfomation->vbSlice, MMA_CODEC_TYPE_DECODE);

    if (pDecoderInfomation->vpuBufFrame.size)
    {
        if (pDecoderInfomation->frmAllocateExt == 0)
        {
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pDecoderInfomation->vpuBufFrame,
                                   MMA_CODEC_TYPE_DECODE);
        }
    }
    for (i = 0; i < MAX_REG_FRAME; i++)
    {
        if (pDecoderInfomation->vpuBufMV[i].size)
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pDecoderInfomation->vpuBufMV[i],
                                   MMA_CODEC_TYPE_DECODE);
        if (pDecoderInfomation->vpuBufFbcYTbl[i].size)
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcYTbl[i],
                                   MMA_CODEC_TYPE_DECODE);
        if (pDecoderInfomation->vpuBufFbcCTbl[i].size)
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcCTbl[i],
                                   MMA_CODEC_TYPE_DECODE);
    }

    if (pDecoderInfomation->vpuBufPPU.size)
    {
        if (pDecoderInfomation->ppuAllocateExt == 0)
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pDecoderInfomation->vpuBufPPU,
                                   MMA_CODEC_TYPE_DECODE);
    }

    if (pDecoderInfomation->vpuBufWTL.size)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pDecoderInfomation->vpuBufWTL, MMA_CODEC_TYPE_DECODE);

    if (pDecoderInfomation->vbReport.size)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pDecoderInfomation->vbReport, MMA_CODEC_TYPE_DECODE);

    return ret;
}

RetType VPU_DecSetEscSeqInit(DecHandle handle, int escape)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    RetType    ret;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;

    if (pDecoderInfomation->openInfo.bitstreamMode != BS_MODE_INTERRUPT)
        VPUAPI_RETURN_ERR(461);

    pDecoderInfomation->seqInitEscFlag = escape;

    return RETCODE_SUCCESS;
}

RetType VPU_DecGetInitialInfo(DecHandle handle, DecInitParam *info)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    RetType    ret;
    int32      flags;
    uint32     interruptBit;
    VpuAttr *  pAttr;

    if (PRODUCT_ID_W_SERIES(handle->productId))
    {
        if (handle->productId == PRODUCT_ID_512 || handle->productId == PRODUCT_ID_515
            || handle->productId == PRODUCT_ID_521 || handle->productId == PRODUCT_ID_511)
        {
            interruptBit = INT_WAVE5_INIT_SEQ;
        }
        else
            VPUAPI_RETURN_ERR(482);
    }
    else
    {
        interruptBit = INT_BIT_SEQ_INIT;
    }

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    if (info == NULL)
        VPUAPI_RETURN_ERR(494);

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    ret                = ProductVpuDecCheckCapability(pInstance);
    if (ret != RETCODE_SUCCESS)
        return ret;

    LockCore(pInstance->coreIdx);

    pAttr = &g_VpuCoreAttributes[pInstance->coreIdx];

    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    if (DecBitstreamBufEmpty(pDecoderInfomation))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_WRONG_CALL_SEQUENCE;
    }

    ret = ProductVpuDecInitSeq(handle);
    if (ret != RETCODE_SUCCESS)
    {
        UnlockCore(pInstance->coreIdx);
        return ret;
    }

    if (pAttr->supportCommandQueue == TRUE)
    {
        UnlockCore(pInstance->coreIdx);
    }

    flags = ProductVpuWaitInterrupt(pInstance, __VPU_BUSY_TIMEOUT);

    if (pAttr->supportCommandQueue == TRUE)
    {
        LockCore(pInstance->coreIdx);
    }

    if (flags == -1)
    {
        info->rdPtr = codec3_read_register(pInstance->coreIdx, pDecoderInfomation->streamReadAddrRegAddr);
        info->wrPtr = codec3_read_register(pInstance->coreIdx, pDecoderInfomation->streamWriteAddrRegAddr);
        ret         = RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    else
    {
        if (flags & (1 << interruptBit))
            ProductVpuClearInterrupt(pInstance->coreIdx, (1 << interruptBit));

        if (flags != (1 << interruptBit))
            ret = RETCODE_FAILURE;
        else
            ret = ProductVpuDecGetSeqInfo(handle, info);
    }

    info->rdPtr = codec3_read_register(pInstance->coreIdx, pDecoderInfomation->streamReadAddrRegAddr);
    info->wrPtr = codec3_read_register(pInstance->coreIdx, pDecoderInfomation->streamWriteAddrRegAddr);

    pDecoderInfomation->InitParam = *info;
    if (ret == RETCODE_SUCCESS)
    {
        pDecoderInfomation->InitObtainedInfo = 1;
    }

    PendInstance(pInstance->coreIdx, NULL);

    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_DecIssueSeqInit(DecHandle handle)
{
    CodecInst *pInstance;
    RetType    ret;
    VpuAttr *  pAttr;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance = handle;

    LockCore(pInstance->coreIdx);

    pAttr = &g_VpuCoreAttributes[pInstance->coreIdx];

    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    ret = ProductVpuDecInitSeq(handle);
    if (ret == RETCODE_SUCCESS)
    {
        PendInstance(pInstance->coreIdx, pInstance);
    }

    if (pAttr->supportCommandQueue == TRUE)
    {
        PendInstance(pInstance->coreIdx, NULL);
        UnlockCore(pInstance->coreIdx);
    }

    return ret;
}

RetType VPU_DecCompleteSeqInit(DecHandle handle, DecInitParam *info)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    RetType    ret;
    VpuAttr *  pAttr;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    if (info == 0)
    {
        VPUAPI_RETURN_ERR(610);
    }

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;

    pAttr = &g_VpuCoreAttributes[pInstance->coreIdx];

    if (pAttr->supportCommandQueue == TRUE)
    {
        LockCore(pInstance->coreIdx);
    }
    else
    {
        if (pInstance != GetPendedInstance(pInstance->coreIdx))
        {
            PendInstance(pInstance->coreIdx, 0);
            UnlockCore(pInstance->coreIdx);
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
    }

    ret = ProductVpuDecGetSeqInfo(handle, info);
    if (ret == RETCODE_SUCCESS)
    {
        pDecoderInfomation->InitObtainedInfo = 1;
    }

    info->rdPtr = ProductVpuDecGetRdPtr(pInstance);
    info->wrPtr = pDecoderInfomation->streamWriteAddr;

    pDecoderInfomation->InitParam = *info;

    PendInstance(pInstance->coreIdx, NULL);

    UnlockCore(pInstance->coreIdx);

    return ret;
}

static inline RetType DecRegisterFrameBuffer(DecHandle handle, FrameBuffer_t *bufArray, int fbsForDecNum,
                                             int fbsForWtlNum, int stride, int height, int mapType)
{
    CodecInst *     pInstance;
    DecInfo *       pDecoderInfomation;
    int32           i;
    RetType         ret;
    FrameBuffer_t * fb, nullFb;
    vpuBuffer_t *   vb;
    FormatFrmBuffer format = FORMAT_420;
    int32           totalNumOfFbs;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    if (fbsForDecNum > MAX_FRAMEBUFFER_COUNT || fbsForWtlNum > MAX_FRAMEBUFFER_COUNT)
    {
        VPUAPI_RETURN_ERR(667);
    }

    memset(&nullFb, 0x00, sizeof(FrameBuffer_t));
    pInstance                         = handle;
    pDecoderInfomation                = &pInstance->CodecInfo->decInfo;
    pDecoderInfomation->fbsForDecNum  = fbsForDecNum;
    pDecoderInfomation->numFbsForWTL  = (TRUE == pDecoderInfomation->customDisableFlag) ? fbsForWtlNum : 0;
    pDecoderInfomation->FrmBuffersNum = fbsForDecNum + fbsForWtlNum;
    pDecoderInfomation->stride        = stride;
    if (pInstance->codecMode == VPX_DEC)
        pDecoderInfomation->frameBufferHeight = VPU_ALIGN64(height);
    else if (pInstance->codecMode == W_VP9_DEC)
        pDecoderInfomation->frameBufferHeight = VPU_ALIGN64(height);
    else
        pDecoderInfomation->frameBufferHeight = height;
    pDecoderInfomation->mapType          = mapType;
    pDecoderInfomation->mapCfg.productId = pInstance->productId;

    ret = ProductVpuDecCheckCapability(pInstance);
    if (ret != RETCODE_SUCCESS)
        return ret;

    if (!pDecoderInfomation->InitObtainedInfo)
        return RETCODE_WRONG_CALL_SEQUENCE;

    if ((stride < pDecoderInfomation->InitParam.picWidth) || (stride % 8 != 0)
        || (height < pDecoderInfomation->InitParam.picHeight))
    {
        return RETCODE_USELESS_STRIDE;
    }

    LockCore(pInstance->coreIdx);
    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    for (i = 0; i < (int)(sizeof(pDecoderInfomation->frameBufPool) / sizeof(FrameBuffer_t)); i++)
    {
        pDecoderInfomation->frameBufPool[i] = nullFb;
    }

    if (pDecoderInfomation->InitParam.lumaBitdepth > 8 || pDecoderInfomation->InitParam.chromaBitdepth > 8)
        format = FORMAT_420_P10_16BIT_LSB;

    totalNumOfFbs = fbsForDecNum + fbsForWtlNum;

    if (pInstance->codecMode == W_SVAC_DEC && pDecoderInfomation->InitParam.spatialSvcEnable == TRUE)
        totalNumOfFbs = fbsForDecNum + fbsForDecNum + fbsForWtlNum;

    if (bufArray)
    {
        for (i = 0; i < totalNumOfFbs; i++)
            pDecoderInfomation->frameBufPool[i] = bufArray[i];
    }
    else
    {
        vb  = &pDecoderInfomation->vpuBufFrame;
        fb  = &pDecoderInfomation->frameBufPool[0];
        ret = ProductVpuAllocateFramebuffer((CodecInst *)handle, fb, (TiledMapType)mapType, fbsForDecNum, stride,
                                            height, format, pDecoderInfomation->openInfo.cbcrInterleave,
                                            pDecoderInfomation->openInfo.nv21, pDecoderInfomation->openInfo.frameEndian,
                                            vb, 0, FB_TYPE_CODEC);
        if (ret != RETCODE_SUCCESS)
        {
            UnlockCore(pInstance->coreIdx);
            return ret;
        }
    }
    if (pInstance->productId != PRODUCT_ID_960)
    {
        pDecoderInfomation->mapCfg.tiledBaseAddr = pDecoderInfomation->frameBufPool[0].bufY;
    }

    if (pDecoderInfomation->wtlEnFlag == TRUE || fbsForWtlNum != 0)
    {
        pDecoderInfomation->stride = stride;
        if (!bufArray)
        {
            TiledMapType map;
            map = pDecoderInfomation->wtlMode == FF_FRAME ? LINEAR_FRAME_MAP : LINEAR_FIELD_MAP;
            vb  = &pDecoderInfomation->vpuBufWTL;
            fb  = &pDecoderInfomation->frameBufPool[fbsForDecNum];

            ret = ProductVpuAllocateFramebuffer((CodecInst *)handle, fb, map, fbsForWtlNum, stride, height,
                                                pDecoderInfomation->wtlFormat, pDecoderInfomation->openInfo.cbcrInterleave,
                                                pDecoderInfomation->openInfo.nv21,
                                                pDecoderInfomation->openInfo.frameEndian, vb, 0, FB_TYPE_PPU);

            if (ret != RETCODE_SUCCESS)
            {
                UnlockCore(pInstance->coreIdx);
                return ret;
            }
        }
    }

    ret = ProductVpuRegisterFramebuffer(NULL, pInstance);

    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_DecRegisterFrameBuffer(DecHandle handle, FrameBuffer_t *bufArray, int num, int stride, int height,
                                   int mapType)
{
    DecInfo *pDecoderInfomation = &handle->CodecInfo->decInfo;
    uint32   numWTL             = 0;

    if (pDecoderInfomation->wtlEnFlag == TRUE)
        numWTL = num;
    return DecRegisterFrameBuffer(handle, bufArray, num, numWTL, stride, height, mapType);
}

RetType VPU_DecRegisterFrameBufferEx(DecHandle handle, FrameBuffer_t *bufArray, int numOfDecFbs, int numOfDisplayFbs,
                                     int stride, int height, int mapType)
{
    return DecRegisterFrameBuffer(handle, bufArray, numOfDecFbs, numOfDisplayFbs, stride, height, mapType);
}

RetType VPU_DecGetFrameBuffer(DecHandle handle, int frameIdx, FrameBuffer_t *frameBuf)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    RetType    ret;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    if (frameBuf == 0)
        VPUAPI_RETURN_ERR(795);

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;

    if (frameIdx < 0 || frameIdx >= pDecoderInfomation->FrmBuffersNum)
        VPUAPI_RETURN_ERR(801);

    *frameBuf = pDecoderInfomation->frameBufPool[frameIdx];

    return RETCODE_SUCCESS;
}

RetType VPU_DecGetBitstreamBuffer(DecHandle handle, PhyAddr *prdPtr, PhyAddr *pwrPtr, uint32 *size)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    PhyAddr    rdPtr;
    PhyAddr    wrPtr;
    PhyAddr    tempPtr;
    int        room;
    int32      coreIdx;
    VpuAttr *  pAttr;

    coreIdx            = handle->coreIdx;
    pAttr              = &g_VpuCoreAttributes[coreIdx];
    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;

    if (pAttr->supportCommandQueue == TRUE)
    {
        LockCore(pInstance->coreIdx);
        rdPtr = ProductVpuDecGetRdPtr(pInstance);
        UnlockCore(pInstance->coreIdx);
    }
    else
    {
        if (GetPendedInstance(coreIdx) == pInstance)
        {
            if (pInstance->codecMode == AVC_DEC && pInstance->codecModeAux == AVC_AUX_MVC)
            {
                rdPtr = pDecoderInfomation->streamReadAddr;
            }
            else
            {
                rdPtr = codec3_read_register(coreIdx, pDecoderInfomation->streamReadAddrRegAddr);
            }
        }
        else
        {
            rdPtr = pDecoderInfomation->streamReadAddr;
        }
    }

    wrPtr = pDecoderInfomation->streamWriteAddr;

    pAttr = &g_VpuCoreAttributes[coreIdx];

    tempPtr = rdPtr;

    if (pDecoderInfomation->openInfo.bitstreamMode != BS_MODE_PIC_END)
    {
        if (wrPtr < tempPtr)
        {
            room = tempPtr - wrPtr - pAttr->bitstreamBufferMargin * 2;
        }
        else
        {
            room = (pDecoderInfomation->endOfStreamBufAddr - wrPtr)
                   + (tempPtr - pDecoderInfomation->startOfStreamBufAddr) - pAttr->bitstreamBufferMargin * 2;
        }
        room--;
    }
    else
    {
        room = (pDecoderInfomation->endOfStreamBufAddr - wrPtr);
    }

    if (prdPtr)
    {
        if (pDecoderInfomation->rdPtrValidFlag && pDecoderInfomation->openInfo.bitstreamMode == BS_MODE_PIC_END)
        {
            VPUAPI_WRN("pDecoderInfomation->streamReadAddr:0x%x fw rdPtr:0x%x confused, return invalid rdPtr\n",
                       pDecoderInfomation->streamReadAddr, tempPtr);
            *prdPtr = 0;
        }
        else
        {
            *prdPtr = tempPtr;
        }
    }
    if (pwrPtr)
        *pwrPtr = wrPtr;
    if (size)
        *size = room;

    return RETCODE_SUCCESS;
}

RetType VPU_DecUpdateBitstreamBuffer(DecHandle handle, int size)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    PhyAddr    wrPtr;
    PhyAddr    rdPtr;
    RetType    ret;
    uint32     running;
    VpuAttr *  pAttr;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance = handle;
    if (!pInstance)
        return RETCODE_INVALID_HANDLE;
    pAttr              = &g_VpuCoreAttributes[pInstance->coreIdx];
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    wrPtr              = pDecoderInfomation->streamWriteAddr;

    if (pAttr->supportCommandQueue == TRUE)
    {
        running = FALSE;
    }
    else
    {
        running = (uint32)(GetPendedInstance(pInstance->coreIdx) == pInstance);
    }

    if (size > 0)
    {
        uint32 room = 0;

        if (running == TRUE)
            rdPtr = codec3_read_register(pInstance->coreIdx, pDecoderInfomation->streamReadAddrRegAddr);
        else
            rdPtr = pDecoderInfomation->streamReadAddr;

        if (wrPtr < rdPtr)
        {
            if (rdPtr <= wrPtr + size)
            {
                VPUAPI_RETURN_ERR(938);
            }
        }

        wrPtr += size;

        if (pDecoderInfomation->openInfo.bitstreamMode != BS_MODE_PIC_END)
        {
            if (wrPtr > pDecoderInfomation->endOfStreamBufAddr)
            {
                room  = wrPtr - pDecoderInfomation->endOfStreamBufAddr;
                wrPtr = pDecoderInfomation->startOfStreamBufAddr;
                wrPtr += room;
            }
            else if (wrPtr == pDecoderInfomation->endOfStreamBufAddr)
            {
                wrPtr = pDecoderInfomation->startOfStreamBufAddr;
            }
        }

        pDecoderInfomation->streamWriteAddr = wrPtr;
        pDecoderInfomation->streamReadAddr  = rdPtr;

        if (running == TRUE)
        {
            codec3_write_register(pInstance->coreIdx, pDecoderInfomation->streamWriteAddrRegAddr, wrPtr);
        }
    }

    if (running == FALSE)
    {
        LockCore(pInstance->coreIdx);
    }
    ret = ProductVpuDecSetBitstreamFlag(pInstance, running, size);
    if (running == FALSE)
    {
        UnlockCore(pInstance->coreIdx);
    }

    return ret;
}

RetType VPU_HWReset(uint32 core)
{
    if (codec3_hw_reset(core) < 0)
        return RETCODE_FAILURE;

    if (GetPendedInstance(core))
    {
        PendInstance(core, 0);
        UnlockCore(core);
    }
    return RETCODE_SUCCESS;
}

RetType VPU_SWReset(uint32 core, ModeOfSWReset resetMode, void *Inst)
{
    CodecInst *pInstance = (CodecInst *)Inst;
    VpuAttr *  attr      = &g_VpuCoreAttributes[core];
    RetType    ret       = RETCODE_SUCCESS;

    if (attr->supportCommandQueue == TRUE)
    {
        if (pInstance)
        {
            if (pInstance->logEnFlag)
            {
                codec3_log(pInstance->coreIdx, 0x10000, 1);
            }
        }

        LockCore(core);
        ret = ProductVpuReset(core, resetMode);
        UnlockCore(core);

        if (pInstance)
        {
            if (pInstance->logEnFlag)
            {
                codec3_log(pInstance->coreIdx, 0x10000, 0);
            }
        }
    }
    else
    {
        if (pInstance)
        {
            if (pInstance->logEnFlag)
            {
                codec3_log(pInstance->coreIdx,
                           (pInstance->productId == PRODUCT_ID_960 || pInstance->productId == PRODUCT_ID_980) ? 0x10
                                                                                                             : 0x10000,
                           1);
            }
        }
        else
        {
            LockCore(core);
        }

        ret = ProductVpuReset(core, resetMode);

        if (pInstance)
        {
            if (pInstance->logEnFlag)
            {
                codec3_log(pInstance->coreIdx,
                           (pInstance->productId == PRODUCT_ID_960 || pInstance->productId == PRODUCT_ID_980) ? 0x10
                                                                                                             : 0x10000,
                           0);
            }
            PendInstance(pInstance->coreIdx, 0);
            UnlockCore(core);
        }
        else
        {
            UnlockCore(core);
        }
    }

    return ret;
}

RetType VPU_SleepWake(uint32 coreIdx, int iSleepWake)
{
    RetType ret;

    LockCore(coreIdx);
    ret = ProductVpuSleepWake(coreIdx, iSleepWake, s_pusBitCode[coreIdx], s_bitCodeSize[coreIdx]);
    UnlockCore(coreIdx);

    return ret;
}

RetType VPU_DecStartOneFrame(DecHandle handle, DecParam *param)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    uint32     val   = 0;
    RetType    ret   = RETCODE_SUCCESS;
    VpuAttr *  pAttr = NULL;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    pInstance          = (CodecInst *)handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;

    if (pDecoderInfomation->stride == 0)
    {
        return RETCODE_WRONG_CALL_SEQUENCE;
    }

    pAttr = &g_VpuCoreAttributes[pInstance->coreIdx];

    LockCore(pInstance->coreIdx);
    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    if (pAttr->supportCommandQueue == FALSE)
    {
        LockDispFlag(pInstance->coreIdx);
        val = pDecoderInfomation->frmDisplay;
        val |= pDecoderInfomation->assignDisplayIdx;
        val &= ~(uint32)(pDecoderInfomation->DisplayIdxToClean);
        codec3_write_register(pInstance->coreIdx, pDecoderInfomation->frmDisplayRegAddr, val);
        pDecoderInfomation->DisplayIdxToClean = 0;
        pDecoderInfomation->assignDisplayIdx  = 0;
        UnlockDispFlag(pInstance->coreIdx);
    }

    pDecoderInfomation->posFrameStart = pDecoderInfomation->streamReadAddr;

    ret = ProductVpuDecode(pInstance, param);

    if (pAttr->supportCommandQueue == TRUE)
    {
        PendInstance(pInstance->coreIdx, NULL);
        UnlockCore(pInstance->coreIdx);
    }
    else
    {
        PendInstance(pInstance->coreIdx, pInstance);
    }

    return ret;
}

RetType VPU_DecGetOutputInfo(DecHandle handle, DecOutputInfo *info)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    RetType    ret;
    VpuRect    rectInfo;
    uint32     val = 0;
    int32      decodedIndex;
    int32      displayIndex;
    uint32     maxDecIndex = 0;
    VpuAttr *  pAttr;
    PhyAddr    streamReadAddr;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    if (info == 0)
    {
        VPUAPI_RETURN_ERR(1123);
    }

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    pAttr              = &g_VpuCoreAttributes[pInstance->coreIdx];

    if (pAttr->supportCommandQueue == TRUE)
    {
        LockCore(pInstance->coreIdx);
    }
    else
    {
        if (pInstance != GetPendedInstance(pInstance->coreIdx))
        {
            PendInstance(pInstance->coreIdx, 0);
            UnlockCore(pInstance->coreIdx);
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
    }

    memset((void *)info, 0x00, sizeof(DecOutputInfo));

    ret = ProductVpuDecGetResult(pInstance, info);
    if (ret != RETCODE_SUCCESS)
    {
        info->rdPtr = pDecoderInfomation->streamReadAddr;
        info->wrPtr = pDecoderInfomation->streamWriteAddr;
        PendInstance(pInstance->coreIdx, 0);
        UnlockCore(pInstance->coreIdx);
        return ret;
    }

    decodedIndex = info->indexFrameDecoded;

    val = 0;
    if (decodedIndex >= 0 && decodedIndex < MAX_GDI_IDX)
    {
        rectInfo.left   = 0;
        rectInfo.right  = info->decPicWidth;
        rectInfo.top    = 0;
        rectInfo.bottom = info->decPicHeight;

        if (pInstance->codecMode == W_HEVC_DEC || pInstance->codecMode == W_AVC_DEC || pInstance->codecMode == AVS_DEC)
            rectInfo = pDecoderInfomation->InitParam.picCropRect;

        if (pInstance->codecMode == W_HEVC_DEC || pInstance->codecMode == W_AVC_DEC)
            pDecoderInfomation->decOutInfo[decodedIndex].decodedPOC = info->decodedPOC;

        if (pInstance->codecMode == W_AVS2_DEC)
            pDecoderInfomation->decOutInfo[decodedIndex].avs2Info.decodedPOI = info->avs2Info.decodedPOI;

        info->rcDecoded.left   = pDecoderInfomation->decOutInfo[decodedIndex].rcDecoded.left   = rectInfo.left;
        info->rcDecoded.right  = pDecoderInfomation->decOutInfo[decodedIndex].rcDecoded.right  = rectInfo.right;
        info->rcDecoded.top    = pDecoderInfomation->decOutInfo[decodedIndex].rcDecoded.top    = rectInfo.top;
        info->rcDecoded.bottom = pDecoderInfomation->decOutInfo[decodedIndex].rcDecoded.bottom = rectInfo.bottom;
    }
    else
    {
        info->rcDecoded.left   = 0;
        info->rcDecoded.right  = info->decPicWidth;
        info->rcDecoded.top    = 0;
        info->rcDecoded.bottom = info->decPicHeight;
    }

    displayIndex = info->indexFrameDisplay;
    if (info->indexFrameDisplay >= 0 && info->indexFrameDisplay < MAX_GDI_IDX)
    {
        if (pInstance->codecMode == VC1_DEC)
        {
            if (pDecoderInfomation->rotatEnFlag
                && (pDecoderInfomation->rotationAngle == 90 || pDecoderInfomation->rotationAngle == 270))
            {
                info->rcDisplay.left   = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.top;
                info->rcDisplay.right  = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.bottom;
                info->rcDisplay.top    = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.left;
                info->rcDisplay.bottom = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.right;
            }
            else
            {
                info->rcDisplay.left   = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.left;
                info->rcDisplay.right  = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.right;
                info->rcDisplay.top    = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.top;
                info->rcDisplay.bottom = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.bottom;
            }
        }
        else
        {
            if (pDecoderInfomation->rotatEnFlag)
            {
                switch (pDecoderInfomation->rotationAngle)
                {
                    case 90:
                        info->rcDisplay.left  = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.top;
                        info->rcDisplay.right = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.bottom;
                        info->rcDisplay.top =
                            info->decPicWidth - pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.right;
                        info->rcDisplay.bottom =
                            info->decPicWidth - pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.left;
                        break;
                    case 270:
                        info->rcDisplay.left =
                            info->decPicHeight - pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.bottom;
                        info->rcDisplay.right =
                            info->decPicHeight - pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.top;
                        info->rcDisplay.top    = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.left;
                        info->rcDisplay.bottom = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.right;
                        break;
                    case 180:
                        info->rcDisplay.left  = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.left;
                        info->rcDisplay.right = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.right;
                        info->rcDisplay.top =
                            info->decPicHeight - pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.bottom;
                        info->rcDisplay.bottom =
                            info->decPicHeight - pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.top;
                        break;
                    default:
                        info->rcDisplay.left   = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.left;
                        info->rcDisplay.right  = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.right;
                        info->rcDisplay.top    = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.top;
                        info->rcDisplay.bottom = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.bottom;
                        break;
                }
            }
            else
            {
                info->rcDisplay.left   = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.left;
                info->rcDisplay.right  = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.right;
                info->rcDisplay.top    = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.top;
                info->rcDisplay.bottom = pDecoderInfomation->decOutInfo[displayIndex].rcDecoded.bottom;
            }

            if (pDecoderInfomation->mirrorEnFlag)
            {
                uint32 temp;
                uint32 width  = (pDecoderInfomation->rotationAngle == 90 || pDecoderInfomation->rotationAngle == 270)
                                    ? info->decPicHeight
                                    : info->decPicWidth;
                uint32 height = (pDecoderInfomation->rotationAngle == 90 || pDecoderInfomation->rotationAngle == 270)
                                    ? info->decPicWidth
                                    : info->decPicHeight;
                if (pDecoderInfomation->mirrorDirectInfo & MIRDIR_VER)
                {
                    temp                   = info->rcDisplay.top;
                    info->rcDisplay.top    = height - info->rcDisplay.bottom;
                    info->rcDisplay.bottom = height - temp;
                }
                if (pDecoderInfomation->mirrorDirectInfo & MIRDIR_HOR)
                {
                    temp                  = info->rcDisplay.left;
                    info->rcDisplay.left  = width - info->rcDisplay.right;
                    info->rcDisplay.right = width - temp;
                }
            }

            switch (pInstance->codecMode)
            {
                case W_HEVC_DEC:
                    info->h265Info.displayPOC = pDecoderInfomation->decOutInfo[displayIndex].h265Info.decodedPOC;
                    break;
                case W_AVS2_DEC:
                    info->avs2Info.displayPOI = pDecoderInfomation->decOutInfo[displayIndex].avs2Info.decodedPOI;
                    break;
                case W_AVC_DEC:
                    if (PRODUCT_ID_W_SERIES(pInstance->productId))
                        info->displayPOC = pDecoderInfomation->decOutInfo[displayIndex].decodedPOC;
                    break;
                default:
                    break;
            }
        }

        if (info->indexFrameDisplay == info->indexFrameDecoded)
        {
            info->dispPicWidth  = info->decPicWidth;
            info->dispPicHeight = info->decPicHeight;
        }
        else
        {
            info->dispPicWidth  = pDecoderInfomation->decOutInfo[displayIndex].decPicWidth;
            info->dispPicHeight = pDecoderInfomation->decOutInfo[displayIndex].decPicHeight;
        }

        if (pDecoderInfomation->scalerEnable == TRUE)
        {
            if ((pDecoderInfomation->scaleWidth != 0) && (pDecoderInfomation->scaleHeight != 0))
            {
                info->dispPicWidth     = pDecoderInfomation->scaleWidth;
                info->dispPicHeight    = pDecoderInfomation->scaleHeight;
                info->rcDisplay.right  = pDecoderInfomation->scaleWidth;
                info->rcDisplay.bottom = pDecoderInfomation->scaleHeight;
            }
        }
    }
    else
    {
        info->rcDisplay.left   = 0;
        info->rcDisplay.right  = 0;
        info->rcDisplay.top    = 0;
        info->rcDisplay.bottom = 0;

        if (pDecoderInfomation->rotatEnFlag || pDecoderInfomation->mirrorEnFlag || pDecoderInfomation->tiled2LineEnFlag
            || pDecoderInfomation->deringEnFlag)
        {
            info->dispPicWidth  = info->decPicWidth;
            info->dispPicHeight = info->decPicHeight;
        }
        else
        {
            info->dispPicWidth  = 0;
            info->dispPicHeight = 0;
        }
    }

    if ((pInstance->codecMode == VC1_DEC) && info->indexFrameDisplay != -3)
    {
        if (pDecoderInfomation->vc1BframeDisplayValid == 0)
        {
            if (info->picType == 2)
                info->indexFrameDisplay = -3;
            else
                pDecoderInfomation->vc1BframeDisplayValid = 1;
        }
    }

    streamReadAddr = ProductVpuDecGetRdPtr(pInstance);
    if (pDecoderInfomation->openInfo.bitstreamMode == BS_MODE_INTERRUPT)
    {
        pDecoderInfomation->streamReadAddr = streamReadAddr;
    }
    pDecoderInfomation->frmDisplay = codec3_read_register(pInstance->coreIdx, pDecoderInfomation->frmDisplayRegAddr);
    if (pInstance->codecMode == W_VP9_DEC)
    {
        pDecoderInfomation->frmDisplay &= 0xFFFF;
    }
    pDecoderInfomation->posFrameEnd = streamReadAddr;

    if (pDecoderInfomation->posFrameEnd < pDecoderInfomation->posFrameStart)
        info->consumedByte = pDecoderInfomation->posFrameEnd + pDecoderInfomation->streamBufSize
                             - pDecoderInfomation->posFrameStart;
    else
        info->consumedByte = pDecoderInfomation->posFrameEnd - pDecoderInfomation->posFrameStart;

    if (pDecoderInfomation->deringEnFlag || pDecoderInfomation->mirrorEnFlag || pDecoderInfomation->rotatEnFlag
        || pDecoderInfomation->tiled2LineEnFlag)
    {
        info->dispFrame        = pDecoderInfomation->rotatorOutBuffer;
        info->dispFrame.stride = pDecoderInfomation->StrideForRotat;
    }
    else
    {
        int32 SvacSvcFlag =
            (pInstance->codecMode == W_SVAC_DEC && pDecoderInfomation->InitParam.spatialSvcEnable == TRUE);
        val = (pDecoderInfomation->openInfo.wtlEnFlag == TRUE ? pDecoderInfomation->fbsForDecNum : 0);
        if (SvacSvcFlag && pDecoderInfomation->openInfo.wtlEnFlag == TRUE)
            val = pDecoderInfomation->fbsForDecNum * 2;

        if (TRUE == pDecoderInfomation->customDisableFlag)
        {
            maxDecIndex = (pDecoderInfomation->fbsForDecNum > pDecoderInfomation->numFbsForWTL)
                              ? (SvacSvcFlag ? pDecoderInfomation->fbsForDecNum * 2 : pDecoderInfomation->fbsForDecNum)
                              : pDecoderInfomation->numFbsForWTL;

            if (0 <= info->indexFrameDisplay && info->indexFrameDisplay < (int)maxDecIndex)
                info->dispFrame = pDecoderInfomation->frameBufPool[val + info->indexFrameDisplay];
        }
        else
        {
            if (pDecoderInfomation->openInfo.wtlEnFlag == FALSE)
            {
                maxDecIndex =
                    (pDecoderInfomation->fbsForDecNum > pDecoderInfomation->numFbsForWTL)
                        ? (SvacSvcFlag ? pDecoderInfomation->fbsForDecNum * 2 : pDecoderInfomation->fbsForDecNum)
                        : pDecoderInfomation->numFbsForWTL;

                if (0 <= info->indexFrameDisplay && info->indexFrameDisplay < (int)maxDecIndex)
                    info->dispFrame = pDecoderInfomation->frameBufPool[val + info->indexFrameDisplay];
            }
        }
    }

    info->rdPtr      = streamReadAddr;
    info->wrPtr      = pDecoderInfomation->streamWriteAddr;
    info->frmDisplay = pDecoderInfomation->frmDisplay;

    info->sequenceNo = pDecoderInfomation->InitParam.sequenceNo;
    if (decodedIndex >= 0 && decodedIndex < MAX_GDI_IDX)
    {
        pDecoderInfomation->decOutInfo[decodedIndex] = *info;
    }

    if (displayIndex >= 0 && displayIndex < MAX_GDI_IDX)
    {
        info->numOfTotMBs          = info->numOfTotMBs;
        info->numOfErrMBs          = info->numOfErrMBs;
        info->numOfTotMBsInDisplay = pDecoderInfomation->decOutInfo[displayIndex].numOfTotMBs;
        info->numOfErrMBsInDisplay = pDecoderInfomation->decOutInfo[displayIndex].numOfErrMBs;
        info->dispFrame.sequenceNo = info->sequenceNo;
    }
    else
    {
        info->numOfTotMBsInDisplay = 0;
        info->numOfErrMBsInDisplay = 0;
    }

    if (info->sequenceChanged != 0)
    {
        if (!(pInstance->productId == PRODUCT_ID_960 || pInstance->productId == PRODUCT_ID_980))
        {
            memcpy((void *)&pDecoderInfomation->InitParam, (void *)&pDecoderInfomation->newInitParam,
                   sizeof(DecInitParam));
        }
        if ((info->sequenceChanged & SEQ_CHANGE_INTER_RES_CHANGE) != SEQ_CHANGE_INTER_RES_CHANGE)
        {
            pDecoderInfomation->InitParam.sequenceNo++;
        }
    }

    PendInstance(pInstance->coreIdx, 0);

    UnlockCore(pInstance->coreIdx);

    return RETCODE_SUCCESS;
}

RetType VPU_DecFrameBufferFlush(DecHandle handle, DecOutputInfo *pRemainings, uint32 *retNum)
{
    CodecInst *      pInstance;
    DecInfo *        pDecoderInfomation;
    DecOutputInfo *  pOut;
    RetType          ret;
    FramebufferIndex retIndex[MAX_GDI_IDX];
    uint32           retRemainings = 0;
    int32            i, index, val;
    VpuAttr *        pAttr = NULL;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;

    LockCore(pInstance->coreIdx);

    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    memset((void *)retIndex, 0xff, sizeof(retIndex));

    pAttr = &g_VpuCoreAttributes[pInstance->coreIdx];
    if (pAttr->supportCommandQueue == FALSE)
    {
        LockDispFlag(pInstance->coreIdx);
        val = pDecoderInfomation->frmDisplay;
        val |= pDecoderInfomation->assignDisplayIdx;
        val &= ~(uint32)(pDecoderInfomation->DisplayIdxToClean);
        codec3_write_register(pInstance->coreIdx, pDecoderInfomation->frmDisplayRegAddr, val);
        pDecoderInfomation->DisplayIdxToClean = 0;
        pDecoderInfomation->assignDisplayIdx  = 0;
        UnlockDispFlag(pInstance->coreIdx);
    }

    if ((ret = ProductVpuDecFlush(pInstance, retIndex, MAX_GDI_IDX)) != RETCODE_SUCCESS)
    {
        UnlockCore(pInstance->coreIdx);
        return ret;
    }

    if (pRemainings != NULL)
    {
        for (i = 0; i < MAX_GDI_IDX; i++)
        {
            index = (pDecoderInfomation->wtlEnFlag == TRUE) ? retIndex[i].tiledIndex : retIndex[i].linearIndex;
            if (index < 0)
                break;
            pRemainings[i]                  = pDecoderInfomation->decOutInfo[index];
            pOut                            = &pRemainings[i];
            pOut->indexFrameDisplay         = pOut->indexFrameDecoded;
            pOut->indexFrameDisplayForTiled = pOut->indexFrameDecodedForTiled;
            if (pDecoderInfomation->wtlEnFlag == TRUE)
                pOut->dispFrame =
                    pDecoderInfomation->frameBufPool[pDecoderInfomation->fbsForDecNum + retIndex[i].linearIndex];
            else
                pOut->dispFrame = pDecoderInfomation->frameBufPool[index];

            pOut->dispFrame.sequenceNo = pOut->sequenceNo;

            if (pInstance->codecMode == W_VP9_DEC || pInstance->codecMode == W_AVS2_DEC)
            {
                uint32 regVal;
                if ((pDecoderInfomation->scaleWidth == 0) || (pDecoderInfomation->scaleHeight == 0))
                {
                    regVal              = codec3_read_register(pInstance->coreIdx, W5_RET_DEC_DISPLAY_SIZE);
                    pOut->dispPicWidth  = regVal >> 16;
                    pOut->dispPicHeight = regVal & 0xffff;
                }
                else
                {
                    pOut->dispPicWidth  = pDecoderInfomation->scaleWidth;
                    pOut->dispPicHeight = pDecoderInfomation->scaleHeight;
                }
            }
            else
            {
                pOut->dispPicWidth  = pOut->decPicWidth;
                pOut->dispPicHeight = pOut->decPicHeight;
            }

            if (pDecoderInfomation->rotatEnFlag)
            {
                switch (pDecoderInfomation->rotationAngle)
                {
                    case 90:
                        pOut->rcDisplay.left  = pDecoderInfomation->decOutInfo[index].rcDecoded.top;
                        pOut->rcDisplay.right = pDecoderInfomation->decOutInfo[index].rcDecoded.bottom;
                        pOut->rcDisplay.top = pOut->decPicWidth - pDecoderInfomation->decOutInfo[index].rcDecoded.right;
                        pOut->rcDisplay.bottom =
                            pOut->decPicWidth - pDecoderInfomation->decOutInfo[index].rcDecoded.left;
                        break;
                    case 270:
                        pOut->rcDisplay.left =
                            pOut->decPicHeight - pDecoderInfomation->decOutInfo[index].rcDecoded.bottom;
                        pOut->rcDisplay.right =
                            pOut->decPicHeight - pDecoderInfomation->decOutInfo[index].rcDecoded.top;
                        pOut->rcDisplay.top    = pDecoderInfomation->decOutInfo[index].rcDecoded.left;
                        pOut->rcDisplay.bottom = pDecoderInfomation->decOutInfo[index].rcDecoded.right;
                        break;
                    case 180:
                        pOut->rcDisplay.left  = pDecoderInfomation->decOutInfo[index].rcDecoded.left;
                        pOut->rcDisplay.right = pDecoderInfomation->decOutInfo[index].rcDecoded.right;
                        pOut->rcDisplay.top =
                            pOut->decPicHeight - pDecoderInfomation->decOutInfo[index].rcDecoded.bottom;
                        pOut->rcDisplay.bottom =
                            pOut->decPicHeight - pDecoderInfomation->decOutInfo[index].rcDecoded.top;
                        break;
                    default:
                        pOut->rcDisplay.left   = pDecoderInfomation->decOutInfo[index].rcDecoded.left;
                        pOut->rcDisplay.right  = pDecoderInfomation->decOutInfo[index].rcDecoded.right;
                        pOut->rcDisplay.top    = pDecoderInfomation->decOutInfo[index].rcDecoded.top;
                        pOut->rcDisplay.bottom = pDecoderInfomation->decOutInfo[index].rcDecoded.bottom;
                        break;
                }
            }
            else
            {
                pOut->rcDisplay.left   = pDecoderInfomation->decOutInfo[index].rcDecoded.left;
                pOut->rcDisplay.right  = pDecoderInfomation->decOutInfo[index].rcDecoded.right;
                pOut->rcDisplay.top    = pDecoderInfomation->decOutInfo[index].rcDecoded.top;
                pOut->rcDisplay.bottom = pDecoderInfomation->decOutInfo[index].rcDecoded.bottom;
            }
            retRemainings++;
        }
    }

    if (retNum)
        *retNum = retRemainings;

    if (pInstance->logEnFlag)
        codec3_log(pInstance->coreIdx, DEC_BUF_FLUSH, 0);

    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_DecSetRdPtr(DecHandle handle, PhyAddr addr, int updateWrPtr)
{
    CodecInst *pInstance;
    CodecInst *pPendingInst;
    DecInfo *  pDecoderInfomation;
    RetType    ret;
    VpuAttr *  pAttr = NULL;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }
    pInstance = (CodecInst *)handle;
    ret       = ProductVpuDecCheckCapability(pInstance);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    pAttr              = &g_VpuCoreAttributes[pInstance->coreIdx];
    pPendingInst       = GetPendedInstance(pInstance->coreIdx);
    if (pInstance == pPendingInst)
    {
        codec3_write_register(pInstance->coreIdx, pDecoderInfomation->streamReadAddrRegAddr, addr);
    }
    else
    {
        LockCore(pInstance->coreIdx);
        if (pAttr->supportCommandQueue == TRUE)
        {
            if (pDecoderInfomation->openInfo.bitstreamMode == BS_MODE_INTERRUPT)
            {
                Wave5VpuDecSetRdPtr(pInstance, addr);
            }
        }
        else
        {
            codec3_write_register(pInstance->coreIdx, pDecoderInfomation->streamReadAddrRegAddr, addr);
        }
        UnlockCore(pInstance->coreIdx);
    }

    pDecoderInfomation->streamReadAddr = addr;
    if (updateWrPtr == TRUE)
    {
        pDecoderInfomation->streamWriteAddr = addr;
    }
    pDecoderInfomation->rdPtrValidFlag = 1;
    return RETCODE_SUCCESS;
}

RetType VPU_EncSetWrPtr(EncHandle handle, PhyAddr addr, int updateRdPtr)
{
    CodecInst *pInstance;
    CodecInst *pPendingInst;
    EncInfo *  pEncInfo;
    RetType    ret;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;
    pInstance = (CodecInst *)handle;

    if (pInstance->productId == PRODUCT_ID_960 || pInstance->productId == PRODUCT_ID_980)
    {
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }

    pEncInfo     = &handle->CodecInfo->encInfo;
    pPendingInst = GetPendedInstance(pInstance->coreIdx);
    if (pInstance == pPendingInst)
    {
        codec3_write_register(pInstance->coreIdx, pEncInfo->streamWriteAddrReg, addr);
    }
    else
    {
        LockCore(pInstance->coreIdx);
        codec3_write_register(pInstance->coreIdx, pEncInfo->streamWriteAddrReg, addr);
        UnlockCore(pInstance->coreIdx);
    }
    pEncInfo->streamWriteAddr = addr;
    if (updateRdPtr)
        pEncInfo->streamReadAddr = addr;

    return RETCODE_SUCCESS;
}

RetType VPU_DecClrDispFlag(DecHandle handle, int idx)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    RetType    ret = RETCODE_SUCCESS;
    int32      endIndex, SvacSvcFlag;
    VpuAttr *  pAttr = NULL;
    uint32     supportCommandQueue;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    pAttr              = &g_VpuCoreAttributes[pInstance->coreIdx];

    SvacSvcFlag = (pInstance->codecMode == W_SVAC_DEC && pDecoderInfomation->InitParam.spatialSvcEnable == TRUE);

    endIndex = (pDecoderInfomation->openInfo.wtlEnFlag == TRUE)
                   ? pDecoderInfomation->numFbsForWTL
                   : (SvacSvcFlag == TRUE ? pDecoderInfomation->fbsForDecNum * 2 : pDecoderInfomation->fbsForDecNum);

    if ((idx < 0) || (idx > (endIndex - 1)))
    {
        VPUAPI_RETURN_ERR(1667);
    }

    supportCommandQueue = (pAttr->supportCommandQueue == TRUE);
    if (supportCommandQueue == TRUE)
    {
        LockCore(pInstance->coreIdx);
        ret = ProductClrDispFlag(pInstance, idx);
        UnlockCore(pInstance->coreIdx);
    }
    else
    {
        LockDispFlag(pInstance->coreIdx);
        pDecoderInfomation->DisplayIdxToClean |= (1 << idx);
        UnlockDispFlag(pInstance->coreIdx);
    }

    return ret;
}

RetType VPU_GiveCmdDec(DecHandle handle, CodecCommand cmd, void *args)
{
    DecInfo *  pDecoderInfomation;
    CodecInst *pInstance;
    RetType    error;

    error = CheckDecInstanceValidity(handle);
    if (error != RETCODE_SUCCESS)
        return error;

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    switch (cmd)
    {
        case ROTATION_ENABLE:
        {
            if (pDecoderInfomation->StrideForRotat == 0)
            {
                return RETCODE_ROTATOR_NO_STRIDE;
            }
            pDecoderInfomation->rotatEnFlag = 1;
            break;
        }

        case ROTATION_DISABLE:
        {
            pDecoderInfomation->rotatEnFlag = 0;
            break;
        }

        case MIRRORING_ENABLE:
        {
            if (pDecoderInfomation->StrideForRotat == 0)
            {
                return RETCODE_ROTATOR_NO_STRIDE;
            }
            pDecoderInfomation->mirrorEnFlag = 1;
            break;
        }
        case MIRRORING_DISABLE:
        {
            pDecoderInfomation->mirrorEnFlag = 0;
            break;
        }
        case SET_MIRROR_DIRECTION:
        {
            MirrorDirectType mirDir;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1733);
            }
            mirDir = *(MirrorDirectType *)args;
            if (!(mirDir == MIRDIR_NONE) && !(mirDir == MIRDIR_HOR) && !(mirDir == MIRDIR_VER)
                && !(mirDir == MIRDIR_HOR_VER))
            {
                VPUAPI_RETURN_ERR(1737);
            }
            pDecoderInfomation->mirrorDirectInfo = mirDir;

            break;
        }
        case SET_ROTATION_ANGLE:
        {
            int angle;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1748);
            }
            angle = *(int *)args;
            if (angle != 0 && angle != 90 && angle != 180 && angle != 270)
            {
                VPUAPI_RETURN_ERR(1753);
            }
            if (pDecoderInfomation->StrideForRotat != 0)
            {
                if (angle == 90 || angle == 270)
                {
                    if (pDecoderInfomation->InitParam.picHeight > pDecoderInfomation->StrideForRotat)
                    {
                        VPUAPI_RETURN_ERR(1758);
                    }
                }
                else
                {
                    if (pDecoderInfomation->InitParam.picWidth > pDecoderInfomation->StrideForRotat)
                    {
                        VPUAPI_RETURN_ERR(1762);
                    }
                }
            }

            pDecoderInfomation->rotationAngle = angle;
            break;
        }
        case SET_ROTATOR_OUTPUT:
        {
            FrameBuffer_t *frame;
            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1774);
            }
            frame = (FrameBuffer_t *)args;

            pDecoderInfomation->rotatorOutBuffer      = *frame;
            pDecoderInfomation->rotatorOutBufferValid = 1;
            break;
        }

        case SET_ROTATOR_STRIDE:
        {
            int stride;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1788);
            }
            stride = *(int *)args;
            if (stride % 8 != 0 || stride == 0)
            {
                return RETCODE_USELESS_STRIDE;
            }

            if (pDecoderInfomation->rotationAngle == 90 || pDecoderInfomation->rotationAngle == 270)
            {
                if (pDecoderInfomation->InitParam.picHeight > stride)
                {
                    return RETCODE_USELESS_STRIDE;
                }
            }
            else
            {
                if (pDecoderInfomation->InitParam.picWidth > stride)
                {
                    return RETCODE_USELESS_STRIDE;
                }
            }

            pDecoderInfomation->StrideForRotat = stride;
            break;
        }
        case DERING_ENABLE:
        {
            if (pDecoderInfomation->StrideForRotat == 0)
            {
                return RETCODE_ROTATOR_NO_STRIDE;
            }
            pDecoderInfomation->deringEnFlag = 1;
            break;
        }

        case DERING_DISABLE:
        {
            pDecoderInfomation->deringEnFlag = 0;
            break;
        }
        case SET_SEC_AXI:
        {
            SecAxiUse secAxiUse;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1827);
            }
            secAxiUse = *(SecAxiUse *)args;
            if (handle->productId == PRODUCT_ID_512 || handle->productId == PRODUCT_ID_515
                || handle->productId == PRODUCT_ID_521 || handle->productId == PRODUCT_ID_511)
            {
                pDecoderInfomation->IMIBufferInfo.u.wave.useIpEnable    = secAxiUse.u.wave.useIpEnable;
                pDecoderInfomation->IMIBufferInfo.u.wave.useLfRowEnable = secAxiUse.u.wave.useLfRowEnable;
                pDecoderInfomation->IMIBufferInfo.u.wave.useBitEnable   = secAxiUse.u.wave.useBitEnable;
                pDecoderInfomation->IMIBufferInfo.u.wave.useSclEnable   = secAxiUse.u.wave.useSclEnable;
            }
            else
            {
                pDecoderInfomation->IMIBufferInfo.u.coda9.useBitEnable  = secAxiUse.u.coda9.useBitEnable;
                pDecoderInfomation->IMIBufferInfo.u.coda9.useIpEnable   = secAxiUse.u.coda9.useIpEnable;
                pDecoderInfomation->IMIBufferInfo.u.coda9.useDbkYEnable = secAxiUse.u.coda9.useDbkYEnable;
                pDecoderInfomation->IMIBufferInfo.u.coda9.useDbkCEnable = secAxiUse.u.coda9.useDbkCEnable;
                pDecoderInfomation->IMIBufferInfo.u.coda9.useOvlEnable  = secAxiUse.u.coda9.useOvlEnable;
                pDecoderInfomation->IMIBufferInfo.u.coda9.useBtpEnable  = secAxiUse.u.coda9.useBtpEnable;
            }

            break;
        }
        case REP_USERDATA_ENABLE:
        {
            if (!pDecoderInfomation->userDataBufAddr)
            {
                return RETCODE_NO_USERDATA_BUF;
            }
            if (pDecoderInfomation->userDataBufferSize == 0)
            {
                return RETCODE_NO_USERDATA_BUF;
            }
            switch (pInstance->productId)
            {
                case PRODUCT_ID_512:
                case PRODUCT_ID_515:
                case PRODUCT_ID_525:
                case PRODUCT_ID_521:
                case PRODUCT_ID_511:
                    if (!args)
                        VPUAPI_RETURN_ERR(1863);
                    pDecoderInfomation->userDataEnFlag = *(uint32 *)args;
                    break;
                default:
                    VPUAPI_INFO("%s(ENABLE_REP_DATA) invalid productId(%d)\n", __FUNCTION__, pInstance->productId);
                    VPUAPI_RETURN_ERR(1870);
            }
            break;
        }
        case REP_USERDATA_DISABLE:
        {
            pDecoderInfomation->userDataEnFlag = 0;
            break;
        }
        case SET_ADDR_REP_USERDATA:
        {
            PhyAddr userDataBufAddr;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1884);
            }
            userDataBufAddr = *(PhyAddr *)args;
            if (userDataBufAddr % 8 != 0 || userDataBufAddr == 0)
            {
                VPUAPI_RETURN_ERR(1888);
            }

            pDecoderInfomation->userDataBufAddr = userDataBufAddr;
            break;
        }
        case SET_VIRT_ADDR_REP_USERDATA:
        {
            unsigned long userDataVirtAddr;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1899);
            }

            if (!pDecoderInfomation->userDataBufAddr)
            {
                return RETCODE_NO_USERDATA_BUF;
            }
            if (pDecoderInfomation->userDataBufferSize == 0)
            {
                return RETCODE_NO_USERDATA_BUF;
            }

            userDataVirtAddr = *(unsigned long *)args;
            if (!userDataVirtAddr)
            {
                VPUAPI_RETURN_ERR(1911);
            }

            pDecoderInfomation->vpuBufferUserData.phys_addr = pDecoderInfomation->userDataBufAddr;
            pDecoderInfomation->vpuBufferUserData.size      = pDecoderInfomation->userDataBufferSize;
            pDecoderInfomation->vpuBufferUserData.virt_addr = (unsigned long)userDataVirtAddr;
            break;
        }
        case SET_SIZE_REP_USERDATA:
        {
            PhyAddr userDataBufferSize;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1924);
            }
            userDataBufferSize = *(PhyAddr *)args;

            pDecoderInfomation->userDataBufferSize = userDataBufferSize;
            break;
        }

        case SET_USERDATA_REPORT_MODE:
        {
            int userDataMode;

            userDataMode = *(int *)args;
            if (userDataMode != 1 && userDataMode != 0)
            {
                VPUAPI_RETURN_ERR(1938);
            }
            pDecoderInfomation->userDataOutMode = userDataMode;
            break;
        }
        case SET_CACHE_CONFIG:
        {
            CacheInfo *mcCacheConfig;
            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1947);
            }
            mcCacheConfig                 = (CacheInfo *)args;
            pDecoderInfomation->cacheInfo = *mcCacheConfig;
        }
        break;
        case SET_LOW_DELAY_CONFIG:
        {
            LowDelayParam *lowDelayParam;
            if (args == 0)
            {
                VPUAPI_RETURN_ERR(1957);
            }
            if (pInstance->productId != PRODUCT_ID_980)
            {
                return RETCODE_NOT_SUPPORTED_FEATURE;
            }
            lowDelayParam = (LowDelayParam *)args;

            if (lowDelayParam->lowDelayEn)
            {
                if ((pInstance->codecMode != AVC_DEC) || pDecoderInfomation->rotatEnFlag
                    || pDecoderInfomation->mirrorEnFlag || pDecoderInfomation->tiled2LineEnFlag
                    || pDecoderInfomation->deringEnFlag)
                {
                    VPUAPI_RETURN_ERR(1970);
                }
            }

            pDecoderInfomation->lowDelayParam.lowDelayEn = lowDelayParam->lowDelayEn;
            pDecoderInfomation->lowDelayParam.numRows    = lowDelayParam->numRows;
        }
        break;

        case DEC_FRAME_DELAY_SET:
        {
            pDecoderInfomation->frameDelay = *(int *)args;
            break;
        }
        case DEC_ENABLE_REORDER:
        {
            pDecoderInfomation->reorderEnable = 1;
            break;
        }
        case DEC_DISABLE_REORDER:
        {
            pDecoderInfomation->reorderEnable = 0;
            break;
        }
        case DEC_SET_AVC_ERROR_CONCEAL_MODE:
        {
            if (pInstance->codecMode != AVC_DEC)
            {
                return RETCODE_UNKNOW_COMMAND;
            }

            pDecoderInfomation->avcErrorConcealMode = *(int *)args;
            break;
        }
        case DEC_FREE_FRAME_BUFFER:
        {
            int i;
            if (pDecoderInfomation->vbSlice.size)
                codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vbSlice, MMA_CODEC_TYPE_DECODE);

            if (pDecoderInfomation->vpuBufFrame.size)
            {
                if (pDecoderInfomation->frmAllocateExt == 0)
                    codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufFrame,
                                           MMA_CODEC_TYPE_DECODE);
            }
            for (i = 0; i < MAX_REG_FRAME; i++)
            {
                if (pDecoderInfomation->vpuBufFbcYTbl[i].size)
                    codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcYTbl[i],
                                           MMA_CODEC_TYPE_DECODE);

                if (pDecoderInfomation->vpuBufFbcCTbl[i].size)
                    codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcCTbl[i],
                                           MMA_CODEC_TYPE_DECODE);

                if (pDecoderInfomation->vpuBufMV[i].size)
                    codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufMV[i],
                                           MMA_CODEC_TYPE_DECODE);
            }

            if (pDecoderInfomation->vpuBufPPU.size)
            {
                if (pDecoderInfomation->ppuAllocateExt == 0)
                    codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufPPU,
                                           MMA_CODEC_TYPE_DECODE);
            }

            if (pDecoderInfomation->wtlEnFlag)
            {
                if (pDecoderInfomation->vpuBufWTL.size)
                    codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufWTL,
                                           MMA_CODEC_TYPE_DECODE);
            }
            break;
        }
        case DEC_GET_FRAMEBUF_INFO:
        {
            DecGetFramebufInfo *fbInfo = (DecGetFramebufInfo *)args;
            uint32              i;
            fbInfo->vpuBufFrame = pDecoderInfomation->vpuBufFrame;
            fbInfo->vpuBufWTL   = pDecoderInfomation->vpuBufWTL;
            for (i = 0; i < MAX_REG_FRAME; i++)
            {
                fbInfo->vpuBufFbcYTbl[i] = pDecoderInfomation->vpuBufFbcYTbl[i];
                fbInfo->vpuBufFbcCTbl[i] = pDecoderInfomation->vpuBufFbcCTbl[i];
                fbInfo->vbMvCol[i]       = pDecoderInfomation->vpuBufMV[i];
            }

            for (i = 0; i < MAX_GDI_IDX * 2; i++)
            {
                fbInfo->framebufPool[i] = pDecoderInfomation->frameBufPool[i];
            }
            fbInfo->vbTask = pDecoderInfomation->vbTask;
        }
        break;
        case DEC_RESET_FRAMEBUF_INFO:
        {
            int i;

            pDecoderInfomation->vpuBufFrame.phys_addr = 0;
            pDecoderInfomation->vpuBufFrame.virt_addr = 0;
            pDecoderInfomation->vpuBufFrame.size      = 0;
            pDecoderInfomation->vpuBufWTL.phys_addr   = 0;
            pDecoderInfomation->vpuBufWTL.virt_addr   = 0;
            pDecoderInfomation->vpuBufWTL.size        = 0;
            for (i = 0; i < MAX_REG_FRAME; i++)
            {
                pDecoderInfomation->vpuBufFbcYTbl[i].phys_addr = 0;
                pDecoderInfomation->vpuBufFbcYTbl[i].virt_addr = 0;
                pDecoderInfomation->vpuBufFbcYTbl[i].size      = 0;
                pDecoderInfomation->vpuBufFbcCTbl[i].phys_addr = 0;
                pDecoderInfomation->vpuBufFbcCTbl[i].virt_addr = 0;
                pDecoderInfomation->vpuBufFbcCTbl[i].size      = 0;
                pDecoderInfomation->vpuBufMV[i].phys_addr      = 0;
                pDecoderInfomation->vpuBufMV[i].virt_addr      = 0;
                pDecoderInfomation->vpuBufMV[i].size           = 0;
            }

            pDecoderInfomation->frmDisplay        = 0;
            pDecoderInfomation->assignDisplayIdx  = 0;
            pDecoderInfomation->DisplayIdxToClean = 0;
            break;
        }
        case DEC_GET_QUEUE_STATUS:
        {
            QueueStatusInfo *queueInfo    = (QueueStatusInfo *)args;
            queueInfo->instanceQueueCount = pDecoderInfomation->instanceQueueCount;
            queueInfo->totalQueueCount    = pDecoderInfomation->totalQueueCount;
            break;
        }

        case ENABLE_DEC_THUMBNAIL_MODE:
        {
            pDecoderInfomation->thumbnailMode = 1;
            break;
        }
        case DEC_GET_SEQ_INFO:
        {
            DecInitParam *seqInfo = (DecInitParam *)args;
            *seqInfo              = pDecoderInfomation->InitParam;
            break;
        }
        case DEC_GET_FIELD_PIC_TYPE:
        {
            return RETCODE_FAILURE;
        }
        case DEC_GET_DISPLAY_OUTPUT_INFO:
        {
            DecOutputInfo *pDecOutInfo = (DecOutputInfo *)args;
            *pDecOutInfo               = pDecoderInfomation->decOutInfo[pDecOutInfo->indexFrameDisplay];
            break;
        }
        case GET_TILEDMAP_CONFIG:
        {
            TiledMapConfig *pMapCfg = (TiledMapConfig *)args;
            if (!pMapCfg)
            {
                VPUAPI_RETURN_ERR(2116);
            }
            if (!pDecoderInfomation->stride)
            {
                return RETCODE_WRONG_CALL_SEQUENCE;
            }
            *pMapCfg = pDecoderInfomation->mapCfg;
            break;
        }
        case SET_DRAM_CONFIG:
        {
            DramCfg *cfg = (DramCfg *)args;

            if (!cfg)
            {
                VPUAPI_RETURN_ERR(2130);
            }

            pDecoderInfomation->dramCfg = *cfg;
            break;
        }
        case GET_DRAM_CONFIG:
        {
            DramCfg *cfg = (DramCfg *)args;

            if (!cfg)
            {
                VPUAPI_RETURN_ERR(2141);
            }

            *cfg = pDecoderInfomation->dramCfg;

            break;
        }
        case ENABLE_LOGGING:
        {
            pInstance->logEnFlag = 1;
        }
        break;
        case DISABLE_LOGGING:
        {
            pInstance->logEnFlag = 0;
        }
        break;
        case DEC_SET_SEQ_CHANGE_MASK:
            if (PRODUCT_ID_NOT_W_SERIES(pInstance->productId))
                VPUAPI_RETURN_ERR(2160);
            pDecoderInfomation->seqChangeMask = *(int *)args;
            break;
        case DEC_SET_WTL_FRAME_FORMAT:
            pDecoderInfomation->wtlFormat = *(FormatFrmBuffer *)args;
            break;
        case DEC_SET_DISPLAY_FLAG:
        {
            int32    index;
            VpuAttr *pAttr               = &g_VpuCoreAttributes[pInstance->coreIdx];
            uint32   supportCommandQueue = FALSE;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(2173);
            }

            index = *(int32 *)args;

            supportCommandQueue = (pAttr->supportCommandQueue == TRUE);
            if (supportCommandQueue == TRUE)
            {
                LockCore(pInstance->coreIdx);
                ProductSetDispFlag(pInstance, index);
                UnlockCore(pInstance->coreIdx);
            }
            else
            {
                LockDispFlag(pInstance->coreIdx);
                pDecoderInfomation->assignDisplayIdx |= (1 << index);
                UnlockDispFlag(pInstance->coreIdx);
            }
        }
        break;
        case DEC_GET_SCALER_INFO:
        {
            ScalerInfo *scalerInfo = (ScalerInfo *)args;
            if (scalerInfo == NULL)
            {
                VPUAPI_RETURN_ERR(2196);
            }
            scalerInfo->enScaler    = pDecoderInfomation->scalerEnable;
            scalerInfo->scaleWidth  = pDecoderInfomation->scaleWidth;
            scalerInfo->scaleHeight = pDecoderInfomation->scaleHeight;
        }
        break;
        case DEC_SET_SCALER_INFO:
        {
            ScalerInfo *scalerInfo = (ScalerInfo *)args;

            if (!pDecoderInfomation->InitObtainedInfo)
            {
                return RETCODE_WRONG_CALL_SEQUENCE;
            }

            if (scalerInfo == NULL)
            {
                VPUAPI_RETURN_ERR(2212);
            }

            pDecoderInfomation->scalerEnable = scalerInfo->enScaler;
            if (scalerInfo->enScaler == TRUE)
            {
                uint32 minScaleWidth  = VPU_ALIGN8(pDecoderInfomation->InitParam.picWidth >> 3);
                uint32 minScaleHeight = VPU_ALIGN8(pDecoderInfomation->InitParam.picHeight >> 3);

                if (minScaleWidth == 0)
                    minScaleWidth = 8;
                if (minScaleHeight == 0)
                    minScaleHeight = 8;

                if (scalerInfo->scaleWidth < minScaleWidth || scalerInfo->scaleHeight < minScaleHeight)
                {
                    VPUAPI_RETURN_ERR(2225);
                }

                if (scalerInfo->scaleWidth > 0 || scalerInfo->scaleHeight > 0)
                {
                    if ((scalerInfo->scaleWidth % SCALER_STEP)
                        || scalerInfo->scaleWidth > (uint32)(VPU_ALIGN8(pDecoderInfomation->InitParam.picWidth)))
                    {
                        VPUAPI_RETURN_ERR(2230);
                    }

                    if ((scalerInfo->scaleHeight % SCALER_STEP)
                        || scalerInfo->scaleHeight > (uint32)(VPU_ALIGN8(pDecoderInfomation->InitParam.picHeight)))
                    {
                        VPUAPI_RETURN_ERR(2234);
                    }
                    pDecoderInfomation->scaleWidth   = scalerInfo->scaleWidth;
                    pDecoderInfomation->scaleHeight  = scalerInfo->scaleHeight;
                    pDecoderInfomation->scalerEnable = scalerInfo->enScaler;
                }
            }
            break;
        }
        case DEC_SET_TARGET_TEMPORAL_ID:
            if (args == NULL)
            {
                VPUAPI_RETURN_ERR(2245);
            }

            if (pInstance->codecMode == W_HEVC_DEC)
            {
                uint32 targetSublayerId = *(uint32 *)args;
                if (targetSublayerId > HEVC_MAX_SUB_LAYER_ID)
                    VPUAPI_RETURN_ERR(2250);

                pDecoderInfomation->targetSubLayerId = targetSublayerId;
            }
            else if (pInstance->codecMode == W_SVAC_DEC)
            {
                uint32 targetSublayerId = *(uint32 *)args;
                if (targetSublayerId > SVAC_MAX_SUB_LAYER_ID)
                    VPUAPI_RETURN_ERR(2257);

                pDecoderInfomation->targetSubLayerId = targetSublayerId;
            }
            else
            {
                return RETCODE_NOT_SUPPORTED_FEATURE;
            }
            break;
        case DEC_SET_TEMPORAL_ID_MODE:
            if (args == NULL)
            {
                VPUAPI_RETURN_ERR(2268);
            }
            break;
        case DEC_SET_BWB_CUR_FRAME_IDX:
            pDecoderInfomation->chBwbFrmIndex = *(uint32 *)args;
            break;
        case DEC_SET_FBC_CUR_FRAME_IDX:
            pDecoderInfomation->chFbcFrmIndex = *(uint32 *)args;
            break;
        case DEC_SET_INTER_RES_INFO_ON:
            pDecoderInfomation->resChangeForInter = 1;
            break;
        case DEC_SET_INTER_RES_INFO_OFF:
            pDecoderInfomation->resChangeForInter = 0;
            break;
        case DEC_FREE_FBC_TABLE_BUFFER:
        {
            uint32 fbcCurFrameIdx = *(uint32 *)args;
            if (pDecoderInfomation->vpuBufFbcYTbl[fbcCurFrameIdx].size > 0)
            {
                codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcYTbl[fbcCurFrameIdx],
                                       MMA_CODEC_TYPE_DECODE);
                pDecoderInfomation->vpuBufFbcYTbl[fbcCurFrameIdx].size = 0;
            }
            if (pDecoderInfomation->vpuBufFbcCTbl[fbcCurFrameIdx].size > 0)
            {
                codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcCTbl[fbcCurFrameIdx],
                                       MMA_CODEC_TYPE_DECODE);
                pDecoderInfomation->vpuBufFbcCTbl[fbcCurFrameIdx].size = 0;
            }
        }
        break;
        case DEC_FREE_MV_BUFFER:
        {
            uint32 fbcCurFrameIdx = *(uint32 *)args;
            if (pDecoderInfomation->vpuBufMV[fbcCurFrameIdx].size > 0)
            {
                codec3_free_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufMV[fbcCurFrameIdx],
                                       MMA_CODEC_TYPE_DECODE);
                pDecoderInfomation->vpuBufMV[fbcCurFrameIdx].size = 0;
            }
        }
        break;
        case DEC_ALLOC_MV_BUFFER:
        {
            uint32 fbcCurFrameIdx = *(uint32 *)args;
            uint32 size;
            size = WAVE5_DEC_VP9_MVCOL_BUF_SIZE(pDecoderInfomation->InitParam.picWidth,
                                                pDecoderInfomation->InitParam.picHeight);
            pDecoderInfomation->vpuBufMV[fbcCurFrameIdx].phys_addr = 0;
            pDecoderInfomation->vpuBufMV[fbcCurFrameIdx].size      = ((size + 4095) & ~4095) + 4096;
            if (codec3_allocate_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufMV[fbcCurFrameIdx],
                                           "vde_mv", MMA_CODEC_TYPE_DECODE, FALSE)
                < 0)
                return RETCODE_INSUFFICIENT_RESOURCE;
        }
        break;
        case DEC_ALLOC_FBC_Y_TABLE_BUFFER:
        {
            uint32 fbcCurFrameIdx = *(uint32 *)args;
            uint32 size;
            size = WAVE5_FBC_LUMA_TABLE_SIZE(VPU_ALIGN64(pDecoderInfomation->InitParam.picWidth),
                                             VPU_ALIGN64(pDecoderInfomation->InitParam.picHeight));
            size = VPU_ALIGN16(size);
            pDecoderInfomation->vpuBufFbcYTbl[fbcCurFrameIdx].phys_addr = 0;
            pDecoderInfomation->vpuBufFbcYTbl[fbcCurFrameIdx].size      = ((size + 4095) & ~4095) + 4096;
            if (codec3_allocate_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcYTbl[fbcCurFrameIdx],
                                           "vde_fcty", MMA_CODEC_TYPE_DECODE, FALSE)
                < 0)
                return RETCODE_INSUFFICIENT_RESOURCE;
        }
        break;
        case DEC_ALLOC_FBC_C_TABLE_BUFFER:
        {
            uint32 fbcCurFrameIdx = *(uint32 *)args;
            uint32 size;
            size = WAVE5_FBC_CHROMA_TABLE_SIZE(VPU_ALIGN64(pDecoderInfomation->InitParam.picWidth),
                                               VPU_ALIGN64(pDecoderInfomation->InitParam.picHeight));
            size = VPU_ALIGN16(size);
            pDecoderInfomation->vpuBufFbcCTbl[fbcCurFrameIdx].phys_addr = 0;
            pDecoderInfomation->vpuBufFbcCTbl[fbcCurFrameIdx].size      = ((size + 4095) & ~4095) + 4096;
            if (codec3_allocate_dma_memory(NULL, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcCTbl[fbcCurFrameIdx],
                                           "vde_fctc", MMA_CODEC_TYPE_DECODE, FALSE)
                < 0)
                return RETCODE_INSUFFICIENT_RESOURCE;
        }
        break;
        case GET_BANDWIDTH_REPORT:
            error = ProductVpuGetBandwidth(pInstance, (VPUBWData *)args);
            break;
        case DEC_GET_VLC_INFO:
            LockCore(pInstance->coreIdx);
            error = ProductVpuDecGetVlcInfo(pInstance, (VLCBufInfo *)args);
            UnlockCore(pInstance->coreIdx);
            break;

        case DEC_UPDATE_VLC_INFO:
            LockCore(pInstance->coreIdx);
            error = ProductVpuDecUpdateVlcInfo(pInstance, (VLCBufInfo *)args);
            UnlockCore(pInstance->coreIdx);
            break;
        case SET_CYCLE_PER_TICK:
            pDecoderInfomation->cyclePerTick = *(uint32 *)args;
            break;
        case GET_DEBUG_INFORM:
            error = ProductVpuGetDebugInfo(pInstance, (VPUDebugInfo *)args);
            break;
        case DEC_UPDATE_LINEAR_INFO:
            LockCore(pInstance->coreIdx);
            error = Wave5UpdateLinearInfo(pInstance, (DecParam *)args);
            UnlockCore(pInstance->coreIdx);
            break;
        default:
            return RETCODE_UNKNOW_COMMAND;
    }

    return error;
}

RetType VPU_DecAllocateFrameBuffer(DecHandle handle, FrameBufferAllocInfo info, FrameBuffer_t *frameBuffer)
{
    CodecInst *pInstance;
    DecInfo *  pDecoderInfomation;
    RetType    ret;
    uint32     gdiIndex;

    ret = CheckDecInstanceValidity(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance          = handle;
    pDecoderInfomation = &pInstance->CodecInfo->decInfo;

    if (!frameBuffer)
    {
        VPUAPI_RETURN_ERR(2390);
    }

    if (info.type == FB_TYPE_PPU)
    {
        if (pDecoderInfomation->FrmBuffersNum == 0)
            return RETCODE_WRONG_CALL_SEQUENCE;
        if (frameBuffer[0].updateFbInfo == TRUE)
        {
            pDecoderInfomation->ppuAllocateExt = TRUE;
        }
        pDecoderInfomation->ppuAllocateExt = frameBuffer[0].updateFbInfo;
        gdiIndex                           = pDecoderInfomation->fbsForDecNum;
        ret = ProductVpuAllocateFramebuffer(pInstance, frameBuffer, (TiledMapType)info.mapType, (int32)info.num,
                                            info.stride, info.height, info.format, info.cbcrInterleave, info.nv21,
                                            info.endian, &pDecoderInfomation->vpuBufPPU, gdiIndex, FB_TYPE_PPU);
    }
    else if (info.type == FB_TYPE_CODEC)
    {
        gdiIndex = 0;
        if (frameBuffer[0].updateFbInfo == TRUE)
        {
            pDecoderInfomation->frmAllocateExt = TRUE;
        }
        ret = ProductVpuAllocateFramebuffer(pInstance, frameBuffer, (TiledMapType)info.mapType, (int32)info.num,
                                            info.stride, info.height, info.format, info.cbcrInterleave, info.nv21,
                                            info.endian, &pDecoderInfomation->vpuBufFrame, gdiIndex,
                                            (FramebufferAllocType)info.type);

        pDecoderInfomation->mapCfg.tiledBaseAddr = pDecoderInfomation->vpuBufFrame.phys_addr;
    }

    return ret;
}

static inline int VPU_SetSecAxiUsage(MhalVencCtx *pCtx)
{
    SecAxiUse * pSecAxiUse = &pCtx->hostEncConfig.secAxiUse;
    vpuBuffer_t secAxiBuf;

    pSecAxiUse->u.wave.useEncRdoEnable = TRUE;
    pSecAxiUse->u.wave.useEncLfEnable  = TRUE;

    secAxiBuf.size      = 0x1d000;
    secAxiBuf.phys_addr = 0x26800;
    secAxiBuf.virt_addr = 0;
    codec3_set_sram_memory(0, &secAxiBuf);

    return 0;
}

RetType Vpu_GetCodecInstance(struct CodecInst **pInstance)
{
    RetType ret;
    int     coreIdx = 0;

    LockCore(coreIdx);
    ret = GetInstOfCodec(coreIdx, pInstance);
    if (ret != RETCODE_SUCCESS || (*pInstance)->instIndex >= MAX_NUM_INSTANCE)
    {
        UnlockCore(coreIdx);
        return RETCODE_FAILURE;
    }
    UnlockCore(coreIdx);

    return AllocateCodecInfo(*pInstance);
}

RetType Vpu_ReleaseCodecInstance(struct CodecInst *pInstance)
{
    FreeCodecInstance(pInstance);
    return RETCODE_SUCCESS;
}

RetType VPU_EncOpen(void *pWrapperCtx)
{
    MhalVencCtx *pCtx      = (MhalVencCtx *)pWrapperCtx;
    EncOpenInfo *pOpenInfo = pCtx->pOpenInfo;
    CodecInst *  pInstance;
    RetType      ret;

    ret = ProductCheckEncOpenParam(pOpenInfo);
    if (ret != RETCODE_SUCCESS)
        return ret;

    LockCore(pOpenInfo->coreIdx);

    if (VPU_IsInit(pOpenInfo->coreIdx) == 0)
    {
        UnlockCore(pOpenInfo->coreIdx);
        return RETCODE_NOT_INITIALIZED;
    }

    pInstance = pCtx->pHandle;
    if (pInstance == NULL)
    {
        UnlockCore(pOpenInfo->coreIdx);
        return RETCODE_FAILURE;
    }

    pInstance->isDecoder = FALSE;

    VPU_SetSecAxiUsage(pCtx);

    ret = ProductVpuEncBuildUpOpenParam(pCtx, pInstance, pOpenInfo);
    if (ret != RETCODE_SUCCESS)
    {
        VPUAPI_ERR("ProductVpuEncBuildUpOpenParam error ret:%d\n", ret);
    }

    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_EncClose(void *pmhalHandle, EncHandle handle)
{
    EncInfo *      pEncInfo;
    RetType        ret;
    CodecInst *    pInstance;
    codec3_info_t *pcodec3_device;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance      = handle;
    pEncInfo       = &pInstance->CodecInfo->encInfo;
    pcodec3_device = codec3_get_device_info(pInstance->coreIdx);

    LockCore(pInstance->coreIdx);

    if (!pcodec3_device->bVencDevReset)
    {
        codec3_write_register(pInstance->coreIdx, pEncInfo->streamWriteAddrReg, pEncInfo->streamWriteAddr);
        codec3_write_register(pInstance->coreIdx, pEncInfo->streamReadAddrReg, pEncInfo->streamReadAddr);

        if ((ret = ProductVpuEncFiniSeq(pInstance)) != RETCODE_SUCCESS)
        {
            if (pInstance->logEnFlag)
                codec3_log(pInstance->coreIdx, ENC_SEQ_END, 2);

            if (ret == RETCODE_VPU_STILL_RUNNING)
            {
                UnlockCore(pInstance->coreIdx);
                return ret;
            }
        }

        if (pInstance->logEnFlag)
            codec3_log(pInstance->coreIdx, ENC_SEQ_END, 0);

        pEncInfo->streamWriteAddr = codec3_read_register(pInstance->coreIdx, pEncInfo->streamWriteAddrReg);
    }

    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_EncInitInfoGet(EncHandle handle, EncInitInfo *info)
{
    CodecInst *pInstance;
    EncInfo *  pEncInfo;
    RetType    ret;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    if (info == 0)
    {
        VPUAPI_RETURN_ERR(2584);
    }

    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;

    LockCore(pInstance->coreIdx);

    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    if ((ret = ProductVpuEncSetup(pInstance)) != RETCODE_SUCCESS)
    {
        UnlockCore(pInstance->coreIdx);
        return ret;
    }

    if (pInstance->codecMode == AVC_ENC)
    {
        if (pInstance->codecModeAux == AVC_AUX_MVC)
            info->minFrameBufferCount = 3;
        else
            info->minFrameBufferCount = 2;
    }
    else if (pInstance->codecMode == W_HEVC_ENC || pInstance->codecMode == W_AVC_ENC
             || pInstance->codecMode == W_SVAC_ENC)
    {
        info->minFrameBufferCount = pEncInfo->InitParam.minFrameBufferCount;
        info->minSrcFrameCount    = pEncInfo->InitParam.minSrcFrameCount;
    }
    else
    {
        info->minFrameBufferCount = 2;
    }

    pEncInfo->InitParam        = *info;
    pEncInfo->InitObtainedInfo = TRUE;

    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_EncRegisterFrameBuffer(void *pMhalHanle, EncHandle handle, FrameBuffer_t *bufArray, int num, int stride,
                                   int height, TiledMapType mapType)
{
    CodecInst *    pInstance;
    EncInfo *      pEncInfo;
    int32          i;
    RetType        ret;
    EncOpenInfo *  openInfo;
    FrameBuffer_t *fb;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;

    if (pEncInfo->stride)
        return RETCODE_CALLED_BEFORE;

    if (!pEncInfo->InitObtainedInfo)
        return RETCODE_WRONG_CALL_SEQUENCE;

    if (num < pEncInfo->InitParam.minFrameBufferCount)
        return RETCODE_INSUFFICIENT_FRAME_BUFFERS;

    if (stride == 0 || (stride % 8 != 0) || stride < 0)
        return RETCODE_USELESS_STRIDE;

    if (height == 0 || height < 0)
        VPUAPI_RETURN_ERR(2650);

    openInfo = pEncInfo->openInfo;

    if (pEncInfo->productCode == WAVE521C_DUAL_CODE)
    {
        if (openInfo->bitstreamFormat == STD_HEVC)
        {
            if (stride % 16 != 0)
                return RETCODE_USELESS_STRIDE;
        }
    }
    else
    {
        if (openInfo->bitstreamFormat == STD_HEVC)
        {
            if (stride % 32 != 0)
                return RETCODE_USELESS_STRIDE;
        }
    }

    LockCore(pInstance->coreIdx);
    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    pEncInfo->FrmBuffersNum    = num;
    pEncInfo->stride           = stride;
    pEncInfo->frameBufH        = height;
    pEncInfo->mapType          = mapType;
    pEncInfo->mapCfg.productId = pInstance->productId;

    if (bufArray)
    {
        for (i = 0; i < num; i++)
        {
            pEncInfo->frameBufPool[i] = bufArray[i];
        }
        if (openInfo->EncStdParam.waveParam.svcEnable == TRUE)
        {
            for (i = num; i < num * 2; i++)
            {
                pEncInfo->frameBufPool[i] = bufArray[i];
            }
        }
    }

    if (pEncInfo->frmAllocateExt == FALSE)
    {
        fb = pEncInfo->frameBufPool;
        if (bufArray)
        {
            if (bufArray[0].bufCb == (PhyAddr)-1 && bufArray[0].bufCr == (PhyAddr)-1)
            {
                uint32 size;
                pEncInfo->frmAllocateExt = TRUE;
                size = ProductCalculateFrameBufSize(pInstance, pInstance->productId, stride, height, mapType,
                                                    openInfo->srcFormat, openInfo->cbcrInterleave, NULL);
                if (mapType == LINEAR_FRAME_MAP)
                {
                    pEncInfo->vpuBufFrame.phys_addr = bufArray[0].bufY;
                    pEncInfo->vpuBufFrame.size      = size * num;
                }
            }
        }
        ret = ProductVpuAllocateFramebuffer(pInstance, fb, mapType, num, stride, height, openInfo->srcFormat,
                                            openInfo->cbcrInterleave, FALSE, openInfo->frameEndian,
                                            &pEncInfo->vpuBufFrame, 0, FB_TYPE_CODEC);
        if (ret != RETCODE_SUCCESS)
        {
            PendInstance(pInstance->coreIdx, NULL);
            UnlockCore(pInstance->coreIdx);
            return ret;
        }
    }

    ret = ProductVpuRegisterFramebuffer(pMhalHanle, pInstance);

    PendInstance(pInstance->coreIdx, NULL);
    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_BitstreamBufGet(EncHandle handle, PhyAddr *pReadPrt, PhyAddr *pWritePtr, int *pSize)
{
    CodecInst *pInstance;
    EncInfo *  pEncInfo;
    PhyAddr    readPtr;
    PhyAddr    writePtr;
    uint32     used;
    RetType    error;

    error = CheckCodecInstanceEffective(handle);
    if (error != RETCODE_SUCCESS)
        return error;

    if (pReadPrt == 0 || pWritePtr == 0 || pSize == 0)
        VPUAPI_RETURN_ERR(2742);

    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;

    readPtr = pEncInfo->streamReadAddr;
    if (GetPendedInstance(pInstance->coreIdx) == pInstance)
    {
        writePtr = codec3_read_register(pInstance->coreIdx, pEncInfo->streamWriteAddrReg);
    }
    else
    {
        if (pInstance->productId == PRODUCT_ID_521)
        {
            LockCore(pInstance->coreIdx);
            ProductVpuEncGetRdWrPtr(pInstance, &readPtr, &writePtr);
            UnlockCore(pInstance->coreIdx);
        }
        else
        {
            writePtr = pEncInfo->streamWriteAddr;
        }
    }

    if (pEncInfo->lineBufIntEnFlag == 1 || pEncInfo->ringBufEnFlag == 1)
    {
        if (writePtr >= readPtr)
        {
            used = writePtr - readPtr;
        }
        else
        {
            used = (pEncInfo->endOfStreamBufAddr - pEncInfo->startOfStreamBufAddr) + (writePtr - readPtr);
        }
    }
    else
    {
        if (writePtr >= readPtr)
            used = writePtr - readPtr;
        else
            VPUAPI_RETURN_ERR(2772);
    }

    *pReadPrt  = readPtr;
    *pWritePtr = writePtr;
    *pSize     = used;

    return RETCODE_SUCCESS;
}

RetType VPU_EncStartOneFrame(EncHandle handle, EncParam *param)
{
    CodecInst *          pInstance;
    EncInfo *            pEncInfo;
    RetType              ret;
    VpuAttr *            pAttr = NULL;
    vpu_instance_pool_t *vip;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;
    vip       = codec3_get_instance_pool(pInstance->coreIdx);
    if (!vip)
    {
        return RETCODE_INVALID_HANDLE;
    }

    if (pEncInfo->stride == 0)
    {
        return RETCODE_WRONG_CALL_SEQUENCE;
    }

    ret = CheckEncParam(handle, param);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    pAttr = &g_VpuCoreAttributes[pInstance->coreIdx];

    LockCore(pInstance->coreIdx);
    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    ret = ProductVpuEncode(pInstance, param);

    if (pAttr->supportCommandQueue == TRUE)
    {
        PendInstance(pInstance->coreIdx, NULL);
        UnlockCore(pInstance->coreIdx);
    }
    else
    {
        PendInstance(pInstance->coreIdx, pInstance);
    }

    return ret;
}

RetType VPU_EncGetOutputInfo(EncHandle handle, EncOutputInfo *info)
{
    CodecInst *pInstance;
    RetType    ret;
    VpuAttr *  pAttr;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    if (info == 0)
    {
        VPUAPI_RETURN_ERR(2850);
    }

    pInstance = handle;
    pAttr     = &g_VpuCoreAttributes[pInstance->coreIdx];

    if (pAttr->supportCommandQueue == TRUE)
    {
        LockCore(pInstance->coreIdx);
    }
    else
    {
        if (pInstance != GetPendedInstance(pInstance->coreIdx))
        {
            PendInstance(pInstance->coreIdx, NULL);
            UnlockCore(pInstance->coreIdx);
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
    }

    ret = ProductVpuEncGetResult(pInstance, info);

    PendInstance(pInstance->coreIdx, NULL);
    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_EncGiveCommand(EncHandle handle, CodecCommand cmd, void *args)
{
    CodecInst *pInstance;
    EncInfo *  pEncInfo;
    RetType    ret;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;
    switch (cmd)
    {
        case ROTATION_ENABLE:
        {
            pEncInfo->rotatEnFlag = 1;
        }
        break;
        case ROTATION_DISABLE:
        {
            pEncInfo->rotatEnFlag = 0;
        }
        break;
        case MIRRORING_ENABLE:
        {
            pEncInfo->mirrorEnFlag = 1;
        }
        break;
        case MIRRORING_DISABLE:
        {
            pEncInfo->mirrorEnFlag = 0;
        }
        break;
        case SET_MIRROR_DIRECTION:
        {
            MirrorDirectType mirDir;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(2918);
            }
            mirDir = *(MirrorDirectType *)args;
            if (!(mirDir == MIRDIR_NONE) && !(mirDir == MIRDIR_HOR) && !(mirDir == MIRDIR_VER)
                && !(mirDir == MIRDIR_HOR_VER))
            {
                VPUAPI_RETURN_ERR(2922);
            }
            pEncInfo->mirrorDirectInfo = mirDir;
        }
        break;
        case SET_ROTATION_ANGLE:
        {
            int angle;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(2932);
            }
            angle = *(int *)args;
            if (angle != 0 && angle != 90 && angle != 180 && angle != 270)
            {
                VPUAPI_RETURN_ERR(2937);
            }
            if (pEncInfo->InitObtainedInfo && (angle == 90 || angle == 270))
            {
                VPUAPI_RETURN_ERR(2940);
            }
            pEncInfo->rotatAngle = angle;
        }
        break;
        case SET_CACHE_CONFIG:
        {
            CacheInfo *mcCacheConfig;
            if (args == 0)
            {
                VPUAPI_RETURN_ERR(2949);
            }
            mcCacheConfig       = (CacheInfo *)args;
            pEncInfo->cacheInfo = *mcCacheConfig;
        }
        break;
        case ENC_PUT_VIDEO_HEADER:
        {
            EncHeaderParam *encHeaderParam;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(2960);
            }
            encHeaderParam = (EncHeaderParam *)args;
            if (pInstance->codecMode == AVC_ENC)
            {
                if (!(SPS_RBSP <= encHeaderParam->headerType && encHeaderParam->headerType <= PPS_RBSP_MVC))
                {
                    VPUAPI_RETURN_ERR(2965);
                }
            }
            else if (pInstance->codecMode == W_HEVC_ENC || pInstance->codecMode == W_AVC_ENC
                     || pInstance->codecMode == W_SVAC_ENC)
            {
                if (!(CODEOPT_ENC_VPS <= encHeaderParam->headerType
                      && encHeaderParam->headerType <= (CODEOPT_ENC_VPS | CODEOPT_ENC_SPS | CODEOPT_ENC_PPS)))
                {
                    VPUAPI_RETURN_ERR(2970);
                }
                if (pEncInfo->ringBufEnFlag == 0)
                {
                    if (encHeaderParam->buf % 16 || encHeaderParam->size == 0)
                        VPUAPI_RETURN_ERR(2974);
                }
                if (encHeaderParam->headerType & CODEOPT_ENC_VCL)
                    VPUAPI_RETURN_ERR(2977);
            }
            else
                VPUAPI_RETURN_ERR(2981);

            if (pEncInfo->ringBufEnFlag == 0)
            {
                if (encHeaderParam->buf % 8 || encHeaderParam->size == 0)
                {
                    VPUAPI_RETURN_ERR(2985);
                }
            }
            if (pInstance->codecMode == W_HEVC_ENC || pInstance->codecMode == W_AVC_ENC
                || pInstance->codecMode == W_SVAC_ENC)
            {
                if (pInstance->productId == PRODUCT_ID_521)
                    return Wave5VpuEncGetHeader(handle, encHeaderParam);
                else
                    VPUAPI_RETURN_ERR(2992);
            }
            else
                VPUAPI_RETURN_ERR(2995);
        }
        case SET_SEC_AXI:
        {
            SecAxiUse secAxiUse;

            if (args == 0)
            {
                VPUAPI_RETURN_ERR(3003);
            }
            secAxiUse = *(SecAxiUse *)args;

            if (pInstance->productId == PRODUCT_ID_521)
            {
                pEncInfo->IMIBufferInfo.u.wave.useEncRdoEnable = secAxiUse.u.wave.useEncRdoEnable;
                pEncInfo->IMIBufferInfo.u.wave.useEncLfEnable  = secAxiUse.u.wave.useEncLfEnable;
            }
            else
            {
                pEncInfo->IMIBufferInfo.u.coda9.useBitEnable  = secAxiUse.u.coda9.useBitEnable;
                pEncInfo->IMIBufferInfo.u.coda9.useIpEnable   = secAxiUse.u.coda9.useIpEnable;
                pEncInfo->IMIBufferInfo.u.coda9.useDbkYEnable = secAxiUse.u.coda9.useDbkYEnable;
                pEncInfo->IMIBufferInfo.u.coda9.useDbkCEnable = secAxiUse.u.coda9.useDbkCEnable;
                pEncInfo->IMIBufferInfo.u.coda9.useOvlEnable  = secAxiUse.u.coda9.useOvlEnable;
                pEncInfo->IMIBufferInfo.u.coda9.useBtpEnable  = secAxiUse.u.coda9.useBtpEnable;
            }
        }
        break;
        case GET_TILEDMAP_CONFIG:
        {
            TiledMapConfig *pMapCfg = (TiledMapConfig *)args;
            if (!pMapCfg)
            {
                VPUAPI_RETURN_ERR(3029);
            }
            *pMapCfg = pEncInfo->mapCfg;
            break;
        }
        case SET_DRAM_CONFIG:
        {
            DramCfg *cfg = (DramCfg *)args;

            if (!cfg)
            {
                VPUAPI_RETURN_ERR(3039);
            }

            pEncInfo->dramCfg = *cfg;
            break;
        }
        case GET_DRAM_CONFIG:
        {
            DramCfg *cfg = (DramCfg *)args;

            if (!cfg)
            {
                VPUAPI_RETURN_ERR(3050);
            }

            *cfg = pEncInfo->dramCfg;
            break;
        }
        case ENC_SET_SUB_FRAME_SYNC:
        {
            LockCore(pInstance->coreIdx);
            ProductVpuEncGiveCommand(pInstance, ENC_SET_SUB_FRAME_SYNC, args);
            UnlockCore(pInstance->coreIdx);
            break;
        }
        case ENC_SET_PARA_CHANGE:
        {
            EncOpenInfo *option = (EncOpenInfo *)args;

            if (pInstance->productId == PRODUCT_ID_521)
                return Wave5VpuEncParaChange(handle, option);
            else
                VPUAPI_RETURN_ERR(3073);
        }
        case ENABLE_LOGGING:
        {
            pInstance->logEnFlag = 1;
        }
        break;
        case DISABLE_LOGGING:
        {
            pInstance->logEnFlag = 0;
        }
        break;
        case ENC_GET_QUEUE_STATUS:
        {
            QueueStatusInfo *queueInfo    = (QueueStatusInfo *)args;
            queueInfo->instanceQueueCount = pEncInfo->instanceQueueCount;
            queueInfo->totalQueueCount    = pEncInfo->reportQueueCount;
            break;
        }
        case GET_BANDWIDTH_REPORT:
            ret = ProductVpuGetBandwidth(pInstance, (VPUBWData *)args);
            break;
        case ENC_WRPTR_SEL:
        {
            pEncInfo->encWrPtrSel = *(int *)args;
        }
        break;
        case SET_CYCLE_PER_TICK:
        {
            pEncInfo->cyclePerTick = *(uint32 *)args;
        }
        break;
        case ENC_GET_SRC_BUF_FLAG:
        {
            ret = ProductVpuGetSrcBufFlag(pInstance, (uint32 *)args);
        }
        break;
        case GET_DEBUG_INFORM:
        {
            ret = ProductVpuGetDebugInfo(pInstance, (VPUDebugInfo *)args);
        }
        break;
        default:
            return RETCODE_UNKNOW_COMMAND;
    }
    return ret;
}

RetType VPU_EncAllocateFrameBuffer(EncHandle handle, FrameBufferAllocInfo info, FrameBuffer_t *frameBuffer)
{
    CodecInst *pInstance;
    EncInfo *  pEncInfo;
    RetType    ret;
    int        gdiIndex;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;
    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;

    if (!frameBuffer)
    {
        VPUAPI_RETURN_ERR(3119);
    }
    if (info.num == 0 || info.num < 0)
    {
        VPUAPI_RETURN_ERR(3122);
    }
    if (info.stride == 0 || info.stride < 0)
    {
        VPUAPI_RETURN_ERR(3125);
    }
    if (info.height == 0 || info.height < 0)
    {
        VPUAPI_RETURN_ERR(3128);
    }

    if (info.type == FB_TYPE_PPU)
    {
        if (pEncInfo->FrmBuffersNum == 0)
            return RETCODE_WRONG_CALL_SEQUENCE;

        pEncInfo->ppuAllocateExt = frameBuffer[0].updateFbInfo;

        gdiIndex = pEncInfo->FrmBuffersNum;
        ret = ProductVpuAllocateFramebuffer(pInstance, frameBuffer, (TiledMapType)info.mapType, (int32)info.num,
                                            info.stride, info.height, info.format, info.cbcrInterleave, info.nv21,
                                            info.endian, &pEncInfo->vpuBufPPU, gdiIndex,
                                            (FramebufferAllocType)info.type);
    }
    else if (info.type == FB_TYPE_CODEC)
    {
        gdiIndex                 = 0;
        pEncInfo->frmAllocateExt = frameBuffer[0].updateFbInfo;
        ret = ProductVpuAllocateFramebuffer(pInstance, frameBuffer, (TiledMapType)info.mapType, (int32)info.num,
                                            info.stride, info.height, info.format, info.cbcrInterleave, FALSE,
                                            info.endian, &pEncInfo->vpuBufFrame, gdiIndex,
                                            (FramebufferAllocType)info.type);
    }
    else
    {
        ret = RETCODE_UNKNOW_PARAM;
    }

    return ret;
}

RetType VPU_EncIssueSeqInit(EncHandle handle)
{
    CodecInst *pInstance;
    RetType    ret;
    VpuAttr *  pAttr;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance = handle;

    LockCore(pInstance->coreIdx);

    pAttr = &g_VpuCoreAttributes[pInstance->coreIdx];

    if (GetPendedInstance(pInstance->coreIdx))
    {
        UnlockCore(pInstance->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }

    ret = ProductVpuEncInitSeq(handle);
    if (ret == RETCODE_SUCCESS)
    {
        PendInstance(pInstance->coreIdx, pInstance);
    }

    if (pAttr->supportCommandQueue == TRUE)
    {
        PendInstance(pInstance->coreIdx, NULL);
        UnlockCore(pInstance->coreIdx);
    }

    return ret;
}

RetType VPU_EncCompleteSeqInit(EncHandle handle, EncInitInfo *info)
{
    CodecInst *pInstance;
    EncInfo *  pEncInfo;
    RetType    ret;
    VpuAttr *  pAttr;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
    {
        return ret;
    }

    if (info == 0)
    {
        VPUAPI_RETURN_ERR(3202);
    }

    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;

    pAttr = &g_VpuCoreAttributes[pInstance->coreIdx];

    if (pAttr->supportCommandQueue == TRUE)
    {
        LockCore(pInstance->coreIdx);
    }
    else
    {
        if (pInstance != GetPendedInstance(pInstance->coreIdx))
        {
            PendInstance(pInstance->coreIdx, NULL);
            UnlockCore(pInstance->coreIdx);
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
    }

    ret = ProductVpuEncGetSeqInfo(handle, info);
    if (ret == RETCODE_SUCCESS)
    {
        pEncInfo->InitObtainedInfo = 1;
    }

    pEncInfo->InitParam = *info;

    PendInstance(pInstance->coreIdx, NULL);

    UnlockCore(pInstance->coreIdx);

    return ret;
}

RetType VPU_EncUpdateNewBitstreamBuffer(EncHandle handle, PhyAddr startAddr, int size)
{
    CodecInst *pInstance;
    EncInfo *  pEncInfo;
    RetType    ret;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    if (size <= 0)
        VPUAPI_RETURN_ERR(3255);

    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;

    pEncInfo->startOfStreamBufAddr       = startAddr;
    pEncInfo->streamReadAddr             = startAddr;
    pEncInfo->streamBufSize              = size;
    pEncInfo->streamBufTobeReadStartAddr = startAddr;
    pEncInfo->streamBufTobeReadSize      = size;
    pEncInfo->streamBufTobeReadEndAddr   = startAddr + size;

    LockCore(pInstance->coreIdx);
    ProductVpuEncUpdateBitstreamBuffer(pInstance, size);
    UnlockCore(pInstance->coreIdx);

    if (GetPendedInstance(pInstance->coreIdx) == pInstance)
        codec3_write_register(pInstance->coreIdx, pEncInfo->streamReadAddrReg, pEncInfo->streamReadAddr);

    return ret;
}
