#include "../../../hal/i6e/fwVPU_if.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "../misc/mhal_venc_debug.h"
#include "../../pub/mhal_venc.h"
#include "../../../hal/i6e/mhve_ios.h"
#include "../../common/inc/drv_codec_module.h"
#include "../../common/inc/drv_venc_module.h"
#include "../inc/drv_venc_wrapper.h"
#include "wave/wave5.h"
#include "wave/wave5_regdefine.h"

extern uint8 u8VencDevReset;

static RetType DecCheckInstanceEffective(CodecInst *pInstance);
int32 VPU_IsInit(uint32 coreIdx);
int32 VPU_WaitInterrupt(uint32 coreIdx, int timeout);
int32 VPU_WaitInterruptEx(VpuHandle handle, int timeout);
void VPU_ClearInterrupt(uint32 coreIdx);
void VPU_ClearInterruptEx(VpuHandle handle, int32 intrFlag);
int VPU_GetFrameBufSize(VpuHandle handle, int coreIdx, int stride, int height, int mapType, int format, int interleave, DramCfg *pDramCfg);
int VPU_GetProductId(int coreIdx);
int VPU_GetOpenInstanceNum(uint32 coreIdx);
static RetType InitializeVPU(uint32 coreIdx, const ushort *code, uint32 size);
RetType VPU_Init(uint32 coreIdx);
RetType VPU_InitWithBitcode(uint32 coreIdx, const ushort *code, uint32 size);
RetType VPU_DeInit(uint32 coreIdx);
RetType VPU_GetVersionInfo(uint32 coreIdx, uint32 *versionInfo, uint32 *revision, uint32 *productId);
RetType VPU_GetProductInfo(uint32 coreIdx, VpuAttr *productInfo);
RetType VPU_DecOpen(DecHandle *pHandle, DecOpenInfo *pOpenInfo);
RetType VPU_DecClose(DecHandle handle);
RetType VPU_DecSetEscSeqInit(DecHandle handle, int escape);
RetType VPU_DecGetInitialInfo(DecHandle handle, DecInitParam *info);
RetType VPU_DecIssueSeqInit(DecHandle handle);
RetType VPU_DecCompleteSeqInit(DecHandle handle, DecInitParam *info);
static RetType DecRegisterFrameBuffer(DecHandle handle, FrameBuffer_t *bufArray, int fbsForDecNum, int fbsForWtlNum, int stride, int height, int mapType);
RetType VPU_DecRegisterFrameBuffer(DecHandle handle, FrameBuffer_t *bufArray, int num, int stride, int height, int mapType);
RetType VPU_DecRegisterFrameBufferEx(DecHandle handle, FrameBuffer_t *bufArray, int numOfDecFbs, int numOfDisplayFbs, int stride, int height, int mapType);
RetType VPU_DecGetFrameBuffer(DecHandle handle, int frameIdx, FrameBuffer_t *frameBuf);
RetType VPU_DecUpdateFrameBuffer(DecHandle handle, FrameBuffer_t *fbcFb, FrameBuffer_t *linearFb, int32 mvColIndex, int32 picWidth, int32 picHeight);
RetType VPU_DecGetBitstreamBuffer(DecHandle handle, PhyAddr *prdPtr, PhyAddr *pwrPtr, uint32 *size);
RetType VPU_DecUpdateBitstreamBuffer(DecHandle handle, int size);
RetType VPU_HWReset(uint32 core);
RetType VPU_SWReset(uint32 core, ModeOfSWReset resetMode, void *Inst);
RetType VPU_SleepWake(uint32 coreIdx, int iSleepWake);
RetType VPU_DecStartOneFrame(DecHandle handle, DecParam *param);
RetType VPU_GetOutputInfoDec(DecHandle handle, DecOutputInfo *info);
RetType VPU_DecFrameBufferFlush(DecHandle handle, DecOutputInfo *pRemainings, uint32 *retNum);
RetType VPU_DecSetRdPtr(DecHandle handle, PhyAddr addr, int updateWrPtr);
RetType VPU_EncSetWrPtr(EncHandle handle, PhyAddr addr, int updateRdPtr);
RetType VPU_DecClrDispFlag(DecHandle handle, int idx);
RetType VPU_GiveCmdDec(DecHandle handle, CodecCommand cmd, void *args);
RetType VPU_DecAllocateFrameBuffer(DecHandle handle, FrameBufferAllocInfo info, FrameBuffer_t *frameBuffer);
RetType Vpu_GetCodecInstance(void *pWrapperCtx);
RetType Vpu_ReleaseCodecInstance(void *pWrapperCtx);
RetType VPU_EncOpen(void *pWrapperCtx);
RetType VPU_EncClose(void *pmhalHandle, EncHandle handle);
RetType VPU_EncInitInfoGet(EncHandle handle, EncInitInfo *info);
RetType VPU_EncRegisterFrameBuffer(void *pMhalHanle, EncHandle handle, FrameBuffer_t *bufArray, int num, int stride, int height, TiledMapType mapType);
RetType VPU_BitstreamBufGet(EncHandle handle, PhyAddr *pReadPrt, PhyAddr *pWritePtr, int *pSize);
RetType VPU_EncStartOneFrame(EncHandle handle, EncParam *param);
RetType VPU_EncGetOutputInfo(EncHandle handle, EncOutputInfo *info);
RetType VPU_EncGiveCommand(EncHandle handle, CodecCommand cmd, void *args);
RetType VPU_EncAllocateFrameBuffer(EncHandle handle, FrameBufferAllocInfo info, FrameBuffer_t *frameBuffer);
RetType VPU_EncIssueSeqInit(EncHandle handle);
RetType VPU_EncCompleteSeqInit(EncHandle handle, EncInitInfo *info);
RetType VPU_EncUpdateNewBitstreamBuffer(EncHandle handle, PhyAddr startAddr, int size);

#define MAX_NUM_VPU_CORE            1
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
        return RETCODE_UNKNOW_PARAM;                            \
    } while (0)

void Wave5BitIssueCommand(CodecInst *instance, uint32 cmd);

static const ushort *s_pusBitCode[MAX_NUM_VPU_CORE] = {NULL};

static int s_bitCodeSize[MAX_NUM_VPU_CORE] = {0};

uint32 __VPU_BUSY_TIMEOUT = VPU_BUSY_CHECK_TIMEOUT;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VPUAPI;

static RetType DecCheckInstanceEffective(CodecInst *pInstance)
{
    RetType RVar1;

    if (((pInstance != NULL) && (RVar1 = CheckInstanceValidity(pInstance), RVar1 == RETCODE_SUCCESS)) && (pInstance->inUse != 0))
    {
        RVar1 = ProductVpuDecCheckCapability(pInstance);
        return RVar1;
    }
    return RETCODE_INVALID_HANDLE;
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
    int iVar1;

    if (coreIdx < 1)
    {
        ProductVpuGetId(coreIdx);
        iVar1 = 6;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

int VPU_GetOpenInstanceNum(uint32 coreIdx)
{
    INVALID_CORE_INDEX_RETURN_ERROR(coreIdx);

    return codec3_get_instance_num(coreIdx);
}

static RetType InitializeVPU(uint32 coreIdx, const ushort *code, uint32 size)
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
    uint32 uVar1;
    RetType RVar3;

    if (coreIdx != 0)
        return RETCODE_UNKNOW_PARAM;
    LockCore(0);
    uVar1 = ProductVpuIsInit(0);
    if (uVar1 == 0)
    {
        RVar3 = RETCODE_NOT_INITIALIZED;
        UnlockCore(0);
    }
    else if (GetPendedInstance(0) != NULL)
    {
        RVar3 = RETCODE_FRAME_NOT_COMPLETE;
        UnlockCore(0);
    }
    else
    {
        if (productId != NULL)
        {
            uVar1 = ProductVpuGetId(0);
            *productId = uVar1;
        }
        RVar3 = ProductVpuGetVersion(0,versionInfo,revision);
        UnlockCore(0);
    }
    return RVar3;
}

RetType VPU_GetProductInfo(uint32 coreIdx, VpuAttr *productInfo)
{
    uint32 uVar1;
    RetType RVar3;

    if (coreIdx != 0)
        return RETCODE_UNKNOW_PARAM;
    LockCore(0);
    uVar1 = ProductVpuIsInit(0);
    if (uVar1 == 0)
    {
        RVar3 = RETCODE_NOT_INITIALIZED;
        UnlockCore(0);
    }
    else if (GetPendedInstance(0) != NULL)
    {
        RVar3 = RETCODE_FRAME_NOT_COMPLETE;
        UnlockCore(0);
    }
    else
    {
        uVar1 = ProductVpuGetId(0);
        productInfo->productId = uVar1;
        RVar3 = ProductVpuGetProductInfo(0,productInfo);
        UnlockCore(0);
    }
    return RVar3;
}

RetType VPU_DecOpen(DecHandle *pHandle, DecOpenInfo *pOpenInfo)
{
    RetType RVar1;
    uint32 coreIdx;
    int iVar3;

    __typeof__(*((CodecInst *)0)->CodecInfo) *__s;
    DecOpenInfo *local_1c;
    local_1c = pOpenInfo;
    RVar1 = ProductCheckDecOpenParam(pOpenInfo);
    if (RVar1 != RETCODE_SUCCESS)
        return RVar1;
    LockCore(pOpenInfo->coreIdx);
    if (VPU_IsInit(pOpenInfo->coreIdx) == 0)
    {
        UnlockCore(pOpenInfo->coreIdx);
        return RETCODE_NOT_INITIALIZED;
    }
    RVar1 = GetInstOfCodec(pOpenInfo->coreIdx,(CodecInst **)&local_1c);
    if (RVar1 != RETCODE_SUCCESS)
    {
        *pHandle = (DecHandle)0x0;
        coreIdx = pOpenInfo->coreIdx;
        UnlockCore(coreIdx);
        return RVar1;
    }
    local_1c->tiled2LineMode = 1;
    *pHandle = (DecHandle)local_1c;
    __s = (__typeof__(*((CodecInst *)0)->CodecInfo) *)local_1c->wtlEnFlag;
    memset(__s,0,0x7ad0);
    memcpy(__s,pOpenInfo,100);
    if (pOpenInfo->bitstreamFormat == STD_AVC)
    {
        iVar3 = 2;
    LAB_0006f5f6:
        local_1c->mp4DeblkEnable = iVar3;
    }
    else
    {
        if (pOpenInfo->bitstreamFormat != STD_HEVC)
        {
            if (pOpenInfo->bitstreamFormat == STD_VP9)
            {
                iVar3 = 0x16;
            }
            else if (pOpenInfo->bitstreamFormat != STD_AVS2)
            {
                if (pOpenInfo->bitstreamFormat != STD_SVAC)
                {
                    UnlockCore(pOpenInfo->coreIdx);
                    return RETCODE_UNKNOW_PARAM;
                }
                iVar3 = 0x20;
            }
            else
                iVar3 = 0x18;
            goto LAB_0006f5f6;
        }
        local_1c->mp4DeblkEnable = 0;
    }
    (__s->decInfo).wtlEnFlag = pOpenInfo->wtlEnFlag;
    iVar3 = 0;
    if (pOpenInfo->wtlEnFlag != 0)
        iVar3 = pOpenInfo->wtlMode;
    (__s->decInfo).wtlMode = iVar3;
    (__s->encInfo).frameBufPool[7].mapType = pOpenInfo->bitstreamBuffer;
    (__s->encInfo).frameBufPool[7].stride = pOpenInfo->bitstreamBuffer;
    (__s->decInfo).frameDelay = -1;
    (__s->encInfo).frameBufPool[7].sequenceNo = pOpenInfo->bitstreamBuffer;
    iVar3 = pOpenInfo->bitstreamBufferSize;
    (__s->encInfo).mapCfg.xy2axiChrMap[0x1f] = iVar3;
    (__s->encInfo).frameBufPool[7].updateFbInfo = pOpenInfo->bitstreamBuffer + iVar3;
    (__s->decInfo).reorderEnable = 1;
    (__s->decInfo).mirrorDirectInfo = MIRDIR_NONE;
    (__s->decInfo).prevFrameEndPos = pOpenInfo->bitstreamBuffer;
    (__s->decInfo).tempIdSelectMode = pOpenInfo->tempIdSelectMode;
    (__s->decInfo).targetSubLayerId = -1;
    (__s->decInfo).relTargetLayerId = 0;
    RVar1 = ProductVpuDecBuildUpOpenParam((CodecInst *)local_1c,pOpenInfo);
    if (RVar1 != RETCODE_SUCCESS)
    {
        *pHandle = (DecHandle)0x0;
    }
    else
    {
        iVar3 = pOpenInfo->tiled2LineEnFlag;
        (__s->decInfo).tiled2LineEnFlag = iVar3;
        if (iVar3 == 0)
        {
            (__s->decInfo).tiled2LineMode = 0;
        }
        else
            (__s->decInfo).tiled2LineMode = pOpenInfo->tiled2LineMode;
        if ((__s->decInfo).wtlEnFlag == 0)
            (__s->decInfo).wtlMode = 0;
        memset(&(__s->decInfo).cacheInfo,0,0x10);
    }
    coreIdx = local_1c->bitstreamBufferSize;
    UnlockCore(coreIdx);
    return RVar1;
}

RetType VPU_DecClose(DecHandle handle)
{
    RetType RVar1;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    vpuBuffer_t *vb;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
        return RVar1;
    if (handle == (DecHandle)0x0)
        return RETCODE_INVALID_HANDLE;
    paVar3 = handle->CodecInfo;
    LockCore(handle->coreIdx);
    RVar1 = ProductVpuDecFiniSeq(handle);
    if (RVar1 != RETCODE_SUCCESS)
    {
        if (handle->logEnFlag == 0)
        {
            if (RVar1 != RETCODE_VPU_STILL_RUNNING)
                goto LAB_0006f736;
        }
        else
        {
            codec3_log(handle->coreIdx,2,2);
            if (RVar1 != RETCODE_VPU_STILL_RUNNING)
                goto LAB_0006f728;
        }
        RVar1 = RETCODE_VPU_STILL_RUNNING;
        UnlockCore(handle->coreIdx);
    }
    else
    {
    LAB_0006f728:
        if (handle->logEnFlag != 0)
            codec3_log(handle->coreIdx,2,0);
    LAB_0006f736:
        if ((paVar3->decInfo).vbSlice.size != 0)
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar3->decInfo).vbSlice);
        if ((paVar3->decInfo).vbWork.size != 0)
        {
            if ((paVar3->decInfo).workBufferAllocExt == 0)
            {
                codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar3->decInfo).vbWork);
            }
            else
                codec3_dettach_dma_memory(handle->coreIdx,&(paVar3->decInfo).vbWork);
        }
        if (((paVar3->decInfo).vpuBufFrame.size != 0) && ((paVar3->decInfo).frmAllocateExt == 0))
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar3->decInfo).vpuBufFrame);
        vb = (vpuBuffer_t *)((paVar3->encInfo).mapCfg.xy2caMap + 0xb);
        do
        {
            if (vb->size != 0)
                codec3_free_dma_memory(NULL,handle->coreIdx,vb);
            if (vb[0x3e].size != 0)
                codec3_free_dma_memory(NULL,handle->coreIdx,vb + 0x3e);
            if (vb[0x7c].size != 0)
                codec3_free_dma_memory(NULL,handle->coreIdx,vb + 0x7c);
            vb = vb + 1;
        } while ((paVar3->decInfo).vpuBufFbcYTbl != vb);
        if ((paVar3->decInfo).vbTemp.size != 0)
            codec3_dettach_dma_memory(handle->coreIdx,&(paVar3->decInfo).vbTemp);
        if (((paVar3->decInfo).vpuBufPPU.size != 0) && ((paVar3->decInfo).ppuAllocateExt == 0))
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar3->decInfo).vpuBufPPU);
        if ((paVar3->encInfo).mapCfg.xy2caMap[3] != 0)
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar3->decInfo).vpuBufWTL);
        if ((paVar3->decInfo).vpuBufferUserData.size != 0)
            codec3_dettach_dma_memory(handle->coreIdx,&(paVar3->decInfo).vpuBufferUserData);
        if ((paVar3->decInfo).vbReport.size != 0)
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar3->decInfo).vbReport);
        if (handle == GetPendedInstance(handle->coreIdx))
            UnpendInstance(handle->coreIdx);
        UnlockCore(handle->coreIdx);
        FreeCodecInstance(handle);
    }
    return RVar1;
}

RetType VPU_DecSetEscSeqInit(DecHandle handle, int escape)
{
    RetType RVar1;

    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        if ((handle->CodecInfo->encInfo).inBusyFlagAddr == 0)
        {
            (handle->CodecInfo->decInfo).seqInitEscFlag = escape;
            RVar1 = RETCODE_SUCCESS;
        }
        else
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
    }
    return RVar1;
}

RetType VPU_DecGetInitialInfo(DecHandle handle, DecInitParam *info)
{
    RetType RVar1;
    uint32 uVar4;
    u32 uVar5;

    __typeof__(*((CodecInst *)0)->CodecInfo) *pDecoderInfomation;
    int iVar6;
    uint32 coreIdx;
    uVar5 = handle->productId;
    if (uVar5 - 2 >= 2)
    {
        if (uVar5 != 4)
        {
            if (uVar5 == 5)
                return RETCODE_UNKNOW_PARAM;
            iVar6 = (uVar5 - 6 < 2) ? 6 : 1;
            goto LAB_0006f89a;
        }
    }
    else
    {
        if (7 < uVar5)
            return RETCODE_UNKNOW_PARAM;
        if (-1 < (int)((0xd4U >> (uVar5 & 0xff)) << 0x1f))
            return RETCODE_UNKNOW_PARAM;
    }
    iVar6 = 6;
LAB_0006f89a:
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
        return RVar1;
    if (info != NULL)
    {
        pDecoderInfomation = handle->CodecInfo;
        RVar1 = ProductVpuDecCheckCapability(handle);
        if (RVar1 != RETCODE_SUCCESS)
            return RVar1;
        LockCore(handle->coreIdx);
        coreIdx = handle->coreIdx;
        if (GetPendedInstance(coreIdx) != NULL)
        {
            UnlockCore(handle->coreIdx);
            return RETCODE_FRAME_NOT_COMPLETE;
        }
        if (DecBitstreamBufEmpty(&pDecoderInfomation->decInfo) != 0)
        {
            UnlockCore(handle->coreIdx);
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
        RVar1 = ProductVpuDecInitSeq(handle);
        if (RVar1 != RETCODE_SUCCESS)
        {
            UnlockCore(handle->coreIdx);
            return RVar1;
        }
        if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
            UnlockCore(handle->coreIdx);
        uVar4 = ProductVpuWaitInterrupt(handle,__VPU_BUSY_TIMEOUT);
        if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
            LockCore(handle->coreIdx);
        if (uVar4 == 0xffffffff)
        {
            RVar1 = RETCODE_VPU_RESPONSE_TIMEOUT;
            uVar5 = codec3_read_register (handle->coreIdx, (pDecoderInfomation->encInfo).frameBufPool[7].sourceLBurstEn);
            info->rdPtr = uVar5;
            uVar5 = codec3_read_register (handle->coreIdx,(pDecoderInfomation->encInfo).frameBufPool[7].format);
            info->wrPtr = uVar5;
        }
        else
        {
            if (((int)uVar4 >> iVar6 & 1U) != 0)
                ProductVpuClearInterrupt(handle->coreIdx,1 << iVar6);
            if (uVar4 == 1 << iVar6)
            {
                RVar1 = ProductVpuDecGetSeqInfo(handle,info);
            }
            else
                RVar1 = RETCODE_FAILURE;
        }
        uVar5 = codec3_read_register (handle->coreIdx, (pDecoderInfomation->encInfo).frameBufPool[7].sourceLBurstEn);
        info->rdPtr = uVar5;
        uVar5 = codec3_read_register (handle->coreIdx,(pDecoderInfomation->encInfo).frameBufPool[7].format);
        info->wrPtr = uVar5;
        memcpy(&(pDecoderInfomation->encInfo).frameBufPool[0].bufYBot,info,0x134);
        if (RVar1 == RETCODE_SUCCESS)
            (pDecoderInfomation->decInfo).InitObtainedInfo = 1;
        PendInstance(handle->coreIdx,NULL);
        UnlockCore(handle->coreIdx);
        return RVar1;
    }
    return RETCODE_UNKNOW_PARAM;
}

RetType VPU_DecIssueSeqInit(DecHandle handle)
{
    CodecInst *pInstance;
    RetType    ret;
    VpuAttr *  pAttr;

    ret = DecCheckInstanceEffective(handle);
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
    RetType RVar1;
    uint32 coreIdx;
    PhyAddr PVar2;
    CodecInst *pCVar3;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        if (info == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            coreIdx = handle->coreIdx;
            paVar4 = handle->CodecInfo;
            if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
            {
                LockCore(coreIdx);
            }
            else
            {
                pCVar3 = GetPendedInstance(coreIdx);
                if (handle != pCVar3)
                {
                    PendInstance(handle->coreIdx,NULL);
                    UnlockCore(handle->coreIdx);
                    return RETCODE_WRONG_CALL_SEQUENCE;
                }
            }
            RVar1 = ProductVpuDecGetSeqInfo(handle,info);
            if (RVar1 == RETCODE_SUCCESS)
            {
                (paVar4->decInfo).InitObtainedInfo = 1;
            }
            PVar2 = ProductVpuDecGetRdPtr(handle);
            info->rdPtr = PVar2;
            info->wrPtr = (paVar4->encInfo).frameBufPool[7].mapType;
            (paVar4->decInfo).prevFrameEndPos = PVar2;
            memcpy(&(paVar4->encInfo).frameBufPool[0].bufYBot,info,0x134);
            PendInstance(handle->coreIdx,NULL);
            UnlockCore(handle->coreIdx);
        }
    }
    return RVar1;
}

static RetType DecRegisterFrameBuffer(DecHandle handle, FrameBuffer_t *bufArray, int fbsForDecNum, int fbsForWtlNum, int stride, int height, int mapType)
{
    CodecInst *     pInstance;
    DecInfo *       pDecoderInfomation;
    int32           i;
    RetType         ret;
    FrameBuffer_t * fb, nullFb;
    vpuBuffer_t *   vb;
    FormatFrmBuffer format = FORMAT_420;
    int32           totalNumOfFbs;

    ret = DecCheckInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    if (fbsForDecNum >= 32 || fbsForWtlNum >= 32)
        return RETCODE_UNKNOW_PARAM;

    memset(&nullFb, 0x00, sizeof(FrameBuffer_t));
    pInstance                         = handle;
    pDecoderInfomation                = &pInstance->CodecInfo->decInfo;
    pDecoderInfomation->fbsForDecNum  = fbsForDecNum;
    pDecoderInfomation->fbsForWtlNum  = fbsForWtlNum;
    pDecoderInfomation->FrmBuffersNum = fbsForDecNum + fbsForWtlNum;
    pDecoderInfomation->stride        = stride;
    if (pInstance->codecMode == 7 || pInstance->codecMode == 0x16)
        pDecoderInfomation->frameBufH = (height + 63) & ~63;
    else
        pDecoderInfomation->frameBufH = height;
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

    if (pInstance->codecMode == 0x20 && pDecoderInfomation->InitParam.spatialSvcEnable == TRUE)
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
        ret = ProductVpuAllocateFramebuffer(pInstance, fb, (TiledMapType)mapType, fbsForDecNum, stride, height, format,
                                            pDecoderInfomation->openInfo.cbcrInterleave,
                                            pDecoderInfomation->openInfo.nv21,
                                            pDecoderInfomation->openInfo.frameEndian, vb, 0, FB_TYPE_CODEC);
        if (ret != RETCODE_SUCCESS)
        {
            UnlockCore(pInstance->coreIdx);
            return ret;
        }
    }

    if (pInstance->productId != 1)
        pDecoderInfomation->mapCfg.tiledBaseAddr = pDecoderInfomation->frameBufPool[0].bufY;

    if (pDecoderInfomation->wtlEnFlag == TRUE || fbsForWtlNum != 0)
    {
        pDecoderInfomation->stride = stride;

        if (bufArray == NULL)
        {
            TiledMapType map;

            map = pDecoderInfomation->wtlMode == 1 ? LINEAR_FRAME_MAP : LINEAR_FIELD_MAP;
            vb  = &pDecoderInfomation->vpuBufWTL;
            fb  = &pDecoderInfomation->frameBufPool[fbsForDecNum];
            ret = ProductVpuAllocateFramebuffer(pInstance, fb, map, fbsForWtlNum, stride, height,
                                                pDecoderInfomation->wtlFormat,
                                                pDecoderInfomation->openInfo.cbcrInterleave,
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
    RetType RVar1;

    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        if (frameBuf == NULL || frameIdx < 0 || (handle->CodecInfo->decInfo).FrmBuffersNum <= frameIdx)
            return RETCODE_UNKNOW_PARAM;
        memcpy(frameBuf,(void *)((int)handle->CodecInfo + frameIdx * 0x54 + 0x304),0x54);
        return RVar1;
    }
    return RVar1;
}

RetType VPU_DecUpdateFrameBuffer(DecHandle handle, FrameBuffer_t *fbcFb, FrameBuffer_t *linearFb, int32 mvColIndex, int32 picWidth, int32 picHeight)
{
    if (handle == NULL)
        return RETCODE_INVALID_HANDLE;

    return ProductVpuDecUpdateFrameBuffer(handle, fbcFb, linearFb, mvColIndex, picWidth, picHeight);
}

RetType VPU_DecGetBitstreamBuffer(DecHandle handle, PhyAddr *prdPtr, PhyAddr *pwrPtr, uint32 *size)
{
    FrameBuffer_t *pFVar1;
    CodecInst *pCVar2;
    PhyAddr *pPVar3;
    TiledMapType TVar4;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar5;
    int iVar6;
    TiledMapType TVar7;
    uint32 uVar8;
    uVar8 = handle->coreIdx;
    paVar5 = handle->CodecInfo;
    if (g_VpuCoreAttributes[uVar8].supportCommandQueue == 1)
    {
        pPVar3 = prdPtr;
        if ((paVar5->decInfo).rdPtrValidFlag != 1)
        {
            LockCore(uVar8);
            TVar7 = ProductVpuDecGetRdPtr(handle);
            UnlockCore(handle->coreIdx);
            goto LAB_0006fbe6;
        }
    }
    else
    {
        pCVar2 = GetPendedInstance(uVar8);
        if ((pCVar2 == handle) && ((pCVar2->codecMode != 0 || (pCVar2->codecModeAux != 1))))
        {
            TVar7 = codec3_read_register(uVar8,(paVar5->encInfo).frameBufPool[7].sourceLBurstEn);
            goto LAB_0006fbe6;
        }
    }
    TVar7 = (paVar5->encInfo).frameBufPool[7].stride;
LAB_0006fbe6:
    TVar4 = (paVar5->encInfo).frameBufPool[7].mapType;
    if ((paVar5->encInfo).inBusyFlagAddr != 2)
    {
        if (TVar7 <= TVar4)
        {
            pFVar1 = (paVar5->encInfo).frameBufPool;
            paVar5 = (__typeof__(*((CodecInst *)0)->CodecInfo) *)(paVar5->encInfo).frameBufPool[7].updateFbInfo;
            pPVar3 = (PhyAddr *)(pFVar1[7].sequenceNo + TVar4);
        }
        if (TVar7 <= TVar4)
            paVar5 = (__typeof__(*((CodecInst *)0)->CodecInfo) *)((int)paVar5 - (int)pPVar3);
        iVar6 = (TVar4 < TVar7) ? -(TVar4 + g_VpuCoreAttributes[uVar8].bitstreamBufferMargin * 2) : (int)paVar5 + g_VpuCoreAttributes[uVar8].bitstreamBufferMargin * -2;
        uVar8 = (TVar7 + iVar6) - 1;
    }
    else
        uVar8 = (paVar5->encInfo).frameBufPool[7].updateFbInfo - TVar4;
    if (prdPtr != NULL)
        *prdPtr = TVar7;
    if (pwrPtr != NULL)
        *pwrPtr = TVar4;
    if (size != NULL)
        *size = uVar8;
    return RETCODE_SUCCESS;
}

RetType VPU_DecUpdateBitstreamBuffer(DecHandle handle, int size)
{
    RetType RVar1;
    CodecInst *pCVar2;
    TiledMapType TVar3;
    TiledMapType data;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    uint32 running;
    TiledMapType TVar5;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
        return RVar1;
    if (handle != (DecHandle)0x0)
    {
        paVar4 = handle->CodecInfo;
        TVar5 = (paVar4->encInfo).frameBufPool[7].mapType;
        if (g_VpuCoreAttributes[handle->coreIdx].supportCommandQueue != 1)
        {
            pCVar2 = GetPendedInstance(handle->coreIdx);
            if (size < 1)
            {
                if (pCVar2 == handle)
                {
                    running = 1;
                    RVar1 = ProductVpuDecSetBitstreamFlag(handle,running,size);
                    if (running == 0)
                        UnlockCore(handle->coreIdx);
                    return RVar1;
                }
            }
            else
            {
                if (pCVar2 != handle)
                {
                    TVar3 = (paVar4->encInfo).frameBufPool[7].stride;
                    running = 0;
                    goto LAB_0006fcb6;
                }
                running = 1;
                TVar3 = codec3_read_register(handle->coreIdx,(paVar4->encInfo).frameBufPool[7].sourceLBurstEn) ;
            LAB_0006fcb6:
                data = size + TVar5;
                if ((TVar5 < TVar3) && (TVar3 <= data))
                    return RETCODE_UNKNOW_PARAM;
                if ((paVar4->encInfo).inBusyFlagAddr != 2)
                {
                    TVar5 = (paVar4->encInfo).frameBufPool[7].updateFbInfo;
                    if (TVar5 < data)
                    {
                        data = (data - TVar5) + (paVar4->encInfo).frameBufPool[7].sequenceNo;
                    }
                    else if (TVar5 == data)
                        data = (paVar4->encInfo).frameBufPool[7].sequenceNo;
                }
                (paVar4->encInfo).frameBufPool[7].mapType = data;
                (paVar4->encInfo).frameBufPool[7].stride = TVar3;
                if (running != 0)
                {
                    codec3_write_register(handle->coreIdx,(paVar4->encInfo).frameBufPool[7].format,data);
                    RVar1 = ProductVpuDecSetBitstreamFlag(handle,running,size);
                    if (running == 0)
                        UnlockCore(handle->coreIdx);
                    return RVar1;
                }
            }
        }
        else if (0 < size)
        {
            TVar3 = (paVar4->encInfo).frameBufPool[7].stride;
            running = 0;
            goto LAB_0006fcb6;
        }
        running = 0;
        LockCore(handle->coreIdx);
        RVar1 = ProductVpuDecSetBitstreamFlag(handle,running,size);
        if (running == 0)
            UnlockCore(handle->coreIdx);
        return RVar1;
    }
    return RETCODE_INVALID_HANDLE;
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
    RetType RVar1;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    uint32 coreIdx;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        paVar3 = handle->CodecInfo;
        if ((paVar3->decInfo).stride != 0)
        {
            coreIdx = handle->coreIdx;
            LockCore(coreIdx);
            if (GetPendedInstance(handle->coreIdx) != NULL)
            {
                RVar1 = RETCODE_FRAME_NOT_COMPLETE;
                UnlockCore(handle->coreIdx);
            }
            else
            {
                if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 0)
                {
                    LockDispFlag(handle->coreIdx);
                    codec3_write_register (handle->coreIdx,(paVar3->encInfo).frameBufPool[8].bufY, ((paVar3->encInfo).frameBufPool[7].size | (paVar3->encInfo).frameBufPool[7].chromaBitDepth) & ~(paVar3->encInfo).frameBufPool[7].lumaBitDepth);
                    (paVar3->encInfo).frameBufPool[7].lumaBitDepth = 0;
                    (paVar3->encInfo).frameBufPool[7].chromaBitDepth = 0;
                    UnlockDispFlag(handle->coreIdx);
                }
                (paVar3->decInfo).posFrameStart = (paVar3->encInfo).frameBufPool[7].stride;
                RVar1 = ProductVpuDecode(handle,param);
                if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
                {
                    PendInstance(handle->coreIdx,NULL);
                    UnlockCore(handle->coreIdx);
                }
                else
                    PendInstance(handle->coreIdx,handle);
            }
            return RVar1;
        }
        return RETCODE_WRONG_CALL_SEQUENCE;
    }
    return RVar1;
}

RetType VPU_GetOutputInfoDec(DecHandle handle, DecOutputInfo *info)
{
    RetType RVar1;
    uint32 uVar2;
    uint32 uVar4;
    PhyAddr PVar5;
    u32 uVar6;
    TiledMapType TVar7;
    int iVar8;
    int iVar9;
    int iVar10;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar11;
    uint32 uVar12;
    u32 uVar13;
    u32 uVar14;
    bool bVar15;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
        return RVar1;
    if (info != NULL)
    {
        uVar2 = handle->coreIdx;
        paVar11 = handle->CodecInfo;
        if (g_VpuCoreAttributes[uVar2].supportCommandQueue == 1)
        {
            LockCore(uVar2);
        }
        else if (handle != GetPendedInstance(uVar2))
        {
            PendInstance(handle->coreIdx,NULL);
            UnlockCore(handle->coreIdx);
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
        memset(info,0,0x2b0);
        RVar1 = ProductVpuDecGetResult(handle,info);
        if (RVar1 != RETCODE_SUCCESS)
        {
            info->rdPtr = (paVar11->encInfo).frameBufPool[7].stride;
            info->wrPtr = (paVar11->encInfo).frameBufPool[7].mapType;
            PendInstance(handle->coreIdx,NULL);
            UnlockCore(handle->coreIdx);
            return RVar1;
        }
        uVar14 = info->indexFrameDecoded;
        uVar2 = info->decPicWidth;
        TVar7 = info->decPicHeight;
        if (uVar14 < 0x1f)
        {
            iVar9 = handle->codecMode;
            if ((iVar9 == 0) || (iVar9 == 5))
            {
                uVar12 = (paVar11->encInfo).frameBufPool[0].nv21;
                uVar4 = (paVar11->encInfo).frameBufPool[0].endian;
                uVar2 = (paVar11->encInfo).frameBufPool[0].myIndex;
                TVar7 = (paVar11->encInfo).frameBufPool[0].mapType;
                if (iVar9 == 0)
                    *(int *)((int)paVar11 + uVar14 * 0x2b0 + 0x25f4) = info->decodedPOC;
            }
            else
            {
                uVar4 = 0;
                uVar12 = 0;
            }
            if (handle->codecMode == 0x18)
                *(int *)((int)paVar11 + uVar14 * 0x2b0 + 0x25ec) = (info->avs2Info).decodedPOI;
            *(uint32 *)((int)paVar11 + uVar14 * 0x2b0 + 0x2520) = uVar12;
            (info->rcDecoded).left = uVar12;
            *(uint32 *)((int)paVar11 + uVar14 * 0x2b0 + 0x2528) = uVar2;
            (info->rcDecoded).right = uVar2;
            *(uint32 *)((int)paVar11 + uVar14 * 0x2b0 + 0x2524) = uVar4;
            (info->rcDecoded).top = uVar4;
            *(TiledMapType *)((int)paVar11 + uVar14 * 0x2b0 + 0x252c) = TVar7;
        }
        else
        {
            (info->rcDecoded).left = 0;
            (info->rcDecoded).top = 0;
            (info->rcDecoded).right = uVar2;
        }
        uVar13 = info->indexFrameDisplay;
        (info->rcDecoded).bottom = TVar7;
        if (uVar13 < 0x1f)
        {
            if (handle->codecMode != 1)
            {
                if ((paVar11->decInfo).rotatEnFlag != 0)
                {
                    iVar10 = (paVar11->decInfo).rotatAngle;
                    if (iVar10 != 0xb4)
                    {
                        if (iVar10 == 0x10e)
                        {
                            iVar9 = uVar13 * 0x2b0 + (int)paVar11;
                            iVar10 = info->decPicHeight;
                            (info->rcDisplay).left = iVar10 - *(int *)(iVar9 + 0x252c);
                            (info->rcDisplay).right = iVar10 - *(int *)(iVar9 + 0x2524);
                            (info->rcDisplay).top = *(uint32 *)(iVar9 + 0x2520);
                            iVar10 = 0x2528;
                            goto LAB_0007010c;
                        }
                        iVar9 = uVar13 * 0x2b0 + (int)paVar11;
                        if (iVar10 != 0x5a)
                            goto LAB_00070140;
                        (info->rcDisplay).left = *(uint32 *)(iVar9 + 0x2524);
                        (info->rcDisplay).right = *(uint32 *)(iVar9 + 0x252c);
                        iVar8 = info->decPicWidth;
                        (info->rcDisplay).top = iVar8 - *(int *)(iVar9 + 0x2528);
                        iVar10 = 0x2520;
                    }
                    else
                    {
                        iVar9 = uVar13 * 0x2b0 + (int)paVar11;
                        (info->rcDisplay).left = *(uint32 *)(iVar9 + 0x2520);
                        (info->rcDisplay).right = *(uint32 *)(iVar9 + 0x2528);
                        iVar8 = info->decPicHeight;
                        (info->rcDisplay).top = iVar8 - *(int *)(iVar9 + 0x252c);
                        iVar10 = 0x2524;
                    }
                    (info->rcDisplay).bottom = iVar8 - *(int *)(iVar9 + iVar10);
                }
                else
                {
                    iVar9 = uVar13 * 0x2b0 + (int)paVar11;
                LAB_00070140:
                    (info->rcDisplay).left = *(uint32 *)(iVar9 + 0x2520);
                    (info->rcDisplay).right = *(uint32 *)(iVar9 + 0x2528);
                    (info->rcDisplay).top = *(uint32 *)(iVar9 + 0x2524);
                    iVar10 = 0x252c;
                LAB_0007010c:
                    (info->rcDisplay).bottom = *(uint32 *)(iVar9 + iVar10);
                }
                if ((paVar11->decInfo).mirrorEnFlag != 0)
                {
                    iVar10 = (paVar11->decInfo).rotatAngle;
                    iVar9 = info->decPicHeight;
                    if ((iVar10 == 0x5a) || (iVar10 == 0x10e))
                    {
                        iVar8 = iVar9;
                        if ((iVar10 == 0x5a) || (iVar10 == 0x10e))
                            iVar9 = info->decPicWidth;
                    }
                    else
                        iVar8 = info->decPicWidth;
                    if (((paVar11->decInfo).mirrorDirectInfo & 0x1) != 0)
                    {
                        uVar2 = (info->rcDisplay).top;
                        (info->rcDisplay).top = iVar9 - (info->rcDisplay).bottom;
                        (info->rcDisplay).bottom = iVar9 - uVar2;
                    }
                    if (((paVar11->decInfo).mirrorDirectInfo & 0x2) != 0)
                    {
                        uVar2 = (info->rcDisplay).left;
                        (info->rcDisplay).left = iVar8 - (info->rcDisplay).right;
                        (info->rcDisplay).right = iVar8 - uVar2;
                    }
                }
                iVar9 = handle->codecMode;
                if (iVar9 != 2)
                {
                    if (iVar9 != 0x18)
                    {
                        if (iVar9 == 0)
                            goto LAB_0007019c;
                    }
                    else
                        (info->avs2Info).displayPOI = *(int *)((int)paVar11 + uVar13 * 0x2b0 + 0x25ec);
                }
                else if ((handle->productId - 2U < 2) || (handle->productId - 4U < 4))
                {
                LAB_0007019c:
                    info->displayPOC = *(int *)((int)paVar11 + uVar13 * 0x2b0 + 0x25f4);
                }
            }
            else
            {
                if (((paVar11->decInfo).rotatEnFlag == 0) || (((paVar11->decInfo).rotatAngle != 0x5a && ((paVar11->decInfo).rotatAngle != 0x10e))))
                {
                    iVar10 = uVar13 * 0x2b0 + (int)paVar11;
                    (info->rcDisplay).left = *(uint32 *)(iVar10 + 0x2520);
                    (info->rcDisplay).right = *(uint32 *)(iVar10 + 0x2528);
                    (info->rcDisplay).top = *(uint32 *)(iVar10 + 0x2524);
                    iVar9 = 0x252c;
                }
                else
                {
                    iVar10 = uVar13 * 0x2b0 + (int)paVar11;
                    (info->rcDisplay).left = *(uint32 *)(iVar10 + 0x2524);
                    (info->rcDisplay).right = *(uint32 *)(iVar10 + 0x252c);
                    (info->rcDisplay).top = *(uint32 *)(iVar10 + 0x2520);
                    iVar9 = 0x2528;
                }
                (info->rcDisplay).bottom = *(uint32 *)(iVar10 + iVar9);
            }
            if (uVar13 != info->indexFrameDecoded)
            {
                info->dispPicWidth = *(int *)((int)paVar11 + uVar13 * 0x2b0 + 0x2530);
                iVar9 = *(int *)((int)paVar11 + uVar13 * 0x2b0 + 0x2534);
            }
            else
            {
            LAB_0007003a:
                info->dispPicWidth = info->decPicWidth;
                iVar9 = info->decPicHeight;
            }
        }
        else
        {
            (info->rcDisplay).left = 0;
            (info->rcDisplay).top = 0;
            (info->rcDisplay).right = 0;
            (info->rcDisplay).bottom = 0;
            if (((((paVar11->decInfo).rotatEnFlag != 0) || ((paVar11->decInfo).mirrorEnFlag != 0)) || ((paVar11->decInfo).tiled2LineEnFlag != 0)) || ((paVar11->decInfo).deringEnFlag != 0))
                goto LAB_0007003a;
            info->dispPicWidth = 0;
            iVar9 = 0;
        }
        info->dispPicHeight = iVar9;
        if (((handle->codecMode == 1) && (uVar13 != 0xfffffffd)) && (iVar9 = 0x23cc, (paVar11->decInfo).DisplayValofVc1Bframe == 0))
        {
            bVar15 = info->picType == 2;
            if (bVar15)
                iVar9 = -3;
            if (bVar15)
            {
                info->indexFrameDisplay = iVar9;
            }
            else
                *(u32 *)((int)paVar11 + iVar9) = 1;
        }
        PVar5 = ProductVpuDecGetRdPtr(handle);
        uVar6 = (paVar11->encInfo).frameBufPool[8].bufY;
        (paVar11->encInfo).frameBufPool[7].stride = PVar5;
        uVar6 = codec3_read_register(handle->coreIdx,uVar6);
        (paVar11->encInfo).frameBufPool[7].size = uVar6;
        iVar9 = (paVar11->encInfo).frameBufPool[7].stride;
        if (handle->codecMode == 0x16)
            (paVar11->encInfo).frameBufPool[7].size = uVar6 & 0xffff;
        (paVar11->decInfo).posFrameEnd = iVar9;
        iVar10 = iVar9 - (paVar11->decInfo).posFrameStart;
        if (iVar9 < (paVar11->decInfo).posFrameStart)
            iVar10 = iVar10 + (paVar11->encInfo).mapCfg.xy2axiChrMap[0x1f];
        info->consumedByte = iVar10;
        if ((paVar11->decInfo).deringEnFlag != 0 || (paVar11->decInfo).mirrorEnFlag != 0 || (paVar11->decInfo).rotatEnFlag != 0 || (paVar11->decInfo).tiled2LineEnFlag != 0)
        {
            memcpy(&info->dispFrame,&(paVar11->decInfo).rotatorOutBuffer,0x54);
            (info->dispFrame).stride = (paVar11->decInfo).StrideForRotat;
        }
        else
        {
            bVar15 = false;
            if (handle->codecMode == 0x20)
                bVar15 = (paVar11->encInfo).frameBufPool[3].width == 1;
            iVar9 = (paVar11->decInfo).fbsForDecNum;
            if ((paVar11->encInfo).streamReadAddr == 1)
            {
                iVar10 = iVar9;
                if (bVar15)
                    iVar10 = iVar9 << 1;
            }
            else
                iVar10 = 0;
            iVar8 = (paVar11->decInfo).fbsForWtlNum;
            if (((paVar11->decInfo).fbsForWtlNum < iVar9) && (iVar8 = iVar9, bVar15))
                iVar8 = iVar9 << 1;
            iVar9 = info->indexFrameDisplay;
            if ((-1 < iVar9) && (iVar9 < iVar8))
                memcpy(&info->dispFrame,(void *)((int)paVar11 + (iVar9 + iVar10) * 0x54 + 0x304),0x54);
        }
        info->rdPtr = (paVar11->encInfo).frameBufPool[7].stride;
        info->wrPtr = (paVar11->encInfo).frameBufPool[7].mapType;
        info->frmDisplay = (paVar11->encInfo).frameBufPool[7].size;
        info->sequenceNo = (paVar11->encInfo).frameBufPool[3].stride;
        if (uVar14 < 0x1f)
            memcpy((void *)((int)paVar11 + uVar14 * 0x2b0 + 0x24c0),info,0x2b0);
        if (uVar13 < 0x1f)
        {
            info->numOfTotMBsInDisplay = *(int *)((int)paVar11 + uVar13 * 0x2b0 + 0x24e4);
            info->numOfErrMBsInDisplay = *(int *)((int)paVar11 + uVar13 * 0x2b0 + 0x24e0);
            (info->dispFrame).sequenceNo = info->sequenceNo;
        }
        else
        {
            info->numOfErrMBsInDisplay = 0;
            info->numOfTotMBsInDisplay = 0;
        }
        if (info->sequenceChanged != 0)
        {
            if (1 < (u32)handle->productId)
                memcpy(&(paVar11->encInfo).frameBufPool[0].bufYBot,&(paVar11->encInfo).frameBufPool[3].format, 0x134);
            if (-1 < info->sequenceChanged << 0xe)
                (paVar11->encInfo).frameBufPool[3].stride = (paVar11->encInfo).frameBufPool[3].stride + 1;
        }
        PendInstance(handle->coreIdx,NULL);
        UnlockCore(handle->coreIdx);
        return RVar1;
    }
    return RETCODE_UNKNOW_PARAM;
}

RetType VPU_DecFrameBufferFlush(DecHandle handle, DecOutputInfo *pRemainings, uint32 *retNum)
{
    RetType RVar2;
    u32 uVar4;
    int iVar5;
    int iVar6;
    uint32 uVar7;
    int iVar8;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar9;
    uint32 uVar10;
    FramebufferIndex *local_b0;
    FramebufferIndex retIndex [31];
    RVar2 = DecCheckInstanceEffective(handle);
    if (RVar2 == RETCODE_SUCCESS)
    {
        paVar9 = handle->CodecInfo;
        LockCore(handle->coreIdx);
        if (GetPendedInstance(handle->coreIdx) != NULL)
        {
            RVar2 = RETCODE_FRAME_NOT_COMPLETE;
            UnlockCore(handle->coreIdx);
        }
        else
        {
            memset(retIndex,0xff,0x7c);
            if (g_VpuCoreAttributes[handle->coreIdx].supportCommandQueue == 0)
            {
                LockDispFlag(handle->coreIdx);
                codec3_write_register (handle->coreIdx,(paVar9->encInfo).frameBufPool[8].bufY, ((paVar9->encInfo).frameBufPool[7].size | (paVar9->encInfo).frameBufPool[7].chromaBitDepth) & ~(paVar9->encInfo).frameBufPool[7].lumaBitDepth);
                (paVar9->encInfo).frameBufPool[7].lumaBitDepth = 0;
                (paVar9->encInfo).frameBufPool[7].chromaBitDepth = 0;
                UnlockDispFlag(handle->coreIdx);
            }
            RVar2 = ProductVpuDecFlush(handle,retIndex,0x1f);
            if (RVar2 == RETCODE_SUCCESS)
            {
                uVar10 = 0;
                if (pRemainings != NULL)
                {
                    local_b0 = retIndex;
                    do
                    {
                        iVar8 = (int)(((paVar9->decInfo).wtlEnFlag == 1) ? local_b0->tiledIndex : local_b0->linearIndex);
                        if (iVar8 < 0)
                            break;
                        memcpy(pRemainings,(void *)((int)paVar9 + iVar8 * 0x2b0 + 0x24c0),0x2b0);
                        pRemainings->indexFrameDisplay = pRemainings->indexFrameDecoded;
                        pRemainings->indexFrameDisplayForTiled = pRemainings->indexFrameDecodedForTiled;
                        iVar5 = iVar8;
                        if ((paVar9->decInfo).wtlEnFlag == 1)
                            iVar5 = (int)local_b0->linearIndex + (paVar9->decInfo).fbsForDecNum;
                        memcpy(&pRemainings->dispFrame,(void *)((int)paVar9 + iVar5 * 0x54 + 0x304),0x54);
                        (pRemainings->dispFrame).sequenceNo = pRemainings->sequenceNo;
                        if ((handle->codecMode == 0x16) || (handle->codecMode == 0x18))
                        {
                            uVar4 = codec3_read_register(handle->coreIdx,0x1d8);
                            pRemainings->dispPicWidth = uVar4 >> 0x10;
                            pRemainings->dispPicHeight = uVar4 & 0xffff;
                        }
                        else
                        {
                            pRemainings->dispPicWidth = pRemainings->decPicWidth;
                            pRemainings->dispPicHeight = pRemainings->decPicHeight;
                        }
                        if ((paVar9->decInfo).rotatEnFlag != 0)
                        {
                            iVar5 = (paVar9->decInfo).rotatAngle;
                            if (iVar5 == 0xb4)
                            {
                                iVar8 = iVar8 * 0x2b0 + (int)paVar9;
                                (pRemainings->rcDisplay).left = *(uint32 *)(iVar8 + 0x2520);
                                (pRemainings->rcDisplay).right = *(uint32 *)(iVar8 + 0x2528);
                                iVar6 = pRemainings->decPicHeight;
                                (pRemainings->rcDisplay).top = iVar6 - *(int *)(iVar8 + 0x252c);
                                iVar5 = 0x2524;
                            }
                            else
                            {
                                if (iVar5 == 0x10e)
                                {
                                    iVar8 = iVar8 * 0x2b0 + (int)paVar9;
                                    iVar5 = pRemainings->decPicHeight;
                                    (pRemainings->rcDisplay).left = iVar5 - *(int *)(iVar8 + 0x252c);
                                    (pRemainings->rcDisplay).right = iVar5 - *(int *)(iVar8 + 0x2524);
                                    (pRemainings->rcDisplay).top = *(uint32 *)(iVar8 + 0x2520);
                                    iVar5 = 0x2528;
                                    goto LAB_000705ac;
                                }
                                iVar8 = iVar8 * 0x2b0 + (int)paVar9;
                                if (iVar5 != 0x5a)
                                    goto LAB_000705da;
                                (pRemainings->rcDisplay).left = *(uint32 *)(iVar8 + 0x2524);
                                (pRemainings->rcDisplay).right = *(uint32 *)(iVar8 + 0x252c);
                                iVar6 = pRemainings->decPicWidth;
                                (pRemainings->rcDisplay).top = iVar6 - *(int *)(iVar8 + 0x2528);
                                iVar5 = 0x2520;
                            }
                            uVar7 = iVar6 - *(int *)(iVar8 + iVar5);
                        }
                        else
                        {
                            iVar8 = iVar8 * 0x2b0 + (int)paVar9;
                        LAB_000705da:
                            (pRemainings->rcDisplay).left = *(uint32 *)(iVar8 + 0x2520);
                            (pRemainings->rcDisplay).right = *(uint32 *)(iVar8 + 0x2528);
                            (pRemainings->rcDisplay).top = *(uint32 *)(iVar8 + 0x2524);
                            iVar5 = 0x252c;
                        LAB_000705ac:
                            uVar7 = *(uint32 *)(iVar8 + iVar5);
                        }
                        uVar10 = uVar10 + 1;
                        (pRemainings->rcDisplay).bottom = uVar7;
                        pRemainings = pRemainings + 1;
                        local_b0 = local_b0 + 1;
                    } while (uVar10 != 0x1f);
                }
                if (retNum != NULL)
                    *retNum = uVar10;
                if (handle->logEnFlag != 0)
                    codec3_log(handle->coreIdx,8,0);
            }
            UnlockCore(handle->coreIdx);
        }
        return RVar2;
    }
    return RVar2;
}

RetType VPU_DecSetRdPtr(DecHandle handle, PhyAddr addr, int updateWrPtr)
{
    RetType RVar1;
    CodecInst *pCVar2;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    RVar1 = DecCheckInstanceEffective(handle);
    if ((RVar1 == RETCODE_SUCCESS) && (RVar1 = ProductVpuDecCheckCapability(handle), RVar1 == RETCODE_SUCCESS))
    {
        paVar3 = handle->CodecInfo;
        pCVar2 = GetPendedInstance(handle->coreIdx);
        if (handle == pCVar2)
        {
            codec3_write_register(handle->coreIdx,(paVar3->encInfo).frameBufPool[7].sourceLBurstEn,addr);
        }
        else
        {
            LockCore(handle->coreIdx);
            codec3_write_register(handle->coreIdx,(paVar3->encInfo).frameBufPool[7].sourceLBurstEn,addr);
            UnlockCore(handle->coreIdx);
        }
        (paVar3->encInfo).frameBufPool[7].stride = addr;
        (paVar3->decInfo).prevFrameEndPos = addr;
        if (updateWrPtr == 1)
        {
            (paVar3->encInfo).frameBufPool[7].mapType = addr;
        }
        (paVar3->decInfo).rdPtrValidFlag = 1;
    }
    return RVar1;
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
    RetType RVar1;
    int iVar2;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    bool bVar4;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
        return RVar1;
    paVar3 = handle->CodecInfo;
    bVar4 = (handle->codecMode == 0x20) ? (paVar3->encInfo).frameBufPool[3].width == 1 : false;
    if ((paVar3->encInfo).streamReadAddr == 1)
    {
        iVar2 = (paVar3->decInfo).fbsForWtlNum;
    }
    else
    {
        iVar2 = (paVar3->decInfo).fbsForDecNum;
        if (bVar4)
            iVar2 = iVar2 << 1;
    }
    if (idx >= 0 && iVar2 + -1 >= idx)
    {
        if (g_VpuCoreAttributes[handle->coreIdx].supportCommandQueue == 1)
        {
            LockCore(handle->coreIdx);
            RVar1 = ProductClrDispFlag(handle,idx);
            UnlockCore(handle->coreIdx);
        }
        else
        {
            LockDispFlag(handle->coreIdx);
            (paVar3->encInfo).frameBufPool[7].lumaBitDepth = (paVar3->encInfo).frameBufPool[7].lumaBitDepth | 1 << (idx & 0xffU);
            UnlockDispFlag(handle->coreIdx);
        }
        return RVar1;
    }
    return RETCODE_UNKNOW_PARAM;
}

RetType VPU_GiveCmdDec(DecHandle handle, CodecCommand cmd, void *args)
{
    RetType RVar1;
    uint32 uVar2;
    u32 uVar4;
    unsigned long uVar5;
    u32 uVar6;
    unsigned long uVar7;
    int *piVar8;
    int *piVar9;
    int iVar10;
    int iVar11;
    u32 uVar12;
    int iVar13;
    unsigned long uVar14;
    PhyAddr PVar15;
    PhyAddr PVar16;
    char *bufname;
    int iVar17;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar18;
    vpuBuffer_t *vb;
    u32 uVar19;
    int iVar20;
    int iVar21;
    void *pvVar22;
    void *pvVar23;
    DecHandle pCVar24;
    CodecCommand CVar25;
    pCVar24 = handle;
    CVar25 = cmd;
    pvVar22 = args;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
    {
        return RVar1;
    }
    paVar18 = handle->CodecInfo;
    RVar1 = RETCODE_SUCCESS;
    switch(cmd)
    {
        case ROTATION_ENABLE:
        if ((paVar18->decInfo).StrideForRotat == 0)
        {
            RVar1 = RETCODE_ROTATOR_NO_STRIDE;
        }
        else
        {
            (paVar18->decInfo).rotatEnFlag = 1;
            RVar1 = cmd;
        }
        break;
        case ROTATION_DISABLE:
        (paVar18->decInfo).rotatEnFlag = 0;
        break;
        case MIRRORING_ENABLE:
        if ((paVar18->decInfo).StrideForRotat == 0)
        {
            RVar1 = RETCODE_ROTATOR_NO_STRIDE;
        }
        else
        {
            (paVar18->decInfo).mirrorEnFlag = 1;
        }
        break;
        case MIRRORING_DISABLE:
        (paVar18->decInfo).mirrorEnFlag = 0;
        break;
        case SET_MIRROR_DIRECTION:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else if (*(MirrorDirectType *)args < 4)
        {
            (paVar18->decInfo).mirrorDirectInfo = *(MirrorDirectType *)args;
        }
        else
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        break;
        case SET_ROTATION_ANGLE:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            iVar10 = *(int *)args;
            if ((((iVar10 == 0) || (iVar10 == 0x5a)) || (iVar10 == 0xb4)) || (iVar10 == 0x10e))
            {
                iVar11 = (paVar18->decInfo).StrideForRotat;
                if (iVar11 != 0)
                {
                    if ((iVar10 == 0x10e) || (iVar10 == 0x5a))
                    {
                        if (iVar11 < (paVar18->decInfo).InitParam.picHeight)
                        {
                            return RETCODE_UNKNOW_PARAM;
                        }
                    }
                    else if (iVar11 < (paVar18->decInfo).InitParam.picWidth)
                    {
                        return RETCODE_UNKNOW_PARAM;
                    }
                }
                (paVar18->decInfo).rotatAngle = iVar10;
            }
            else
            {
                RVar1 = RETCODE_UNKNOW_PARAM;
            }
        }
        break;
        case SET_ROTATOR_OUTPUT:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            memcpy(&(paVar18->decInfo).rotatorOutBuffer,args,0x54);
            (paVar18->decInfo).OutValForRotat = 1;
        }
        break;
        case SET_ROTATOR_STRIDE:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            uVar19 = *(u32 *)args;
            if ((uVar19 & 7) == 0)
            {
                if (uVar19 == 0)
                {
                    RVar1 = RETCODE_USELESS_STRIDE;
                }
                else
                {
                    if (((paVar18->decInfo).rotatAngle == 0x5a) || ((paVar18->decInfo).rotatAngle == 0x10e))
                    {
                        if ((int)uVar19 < (paVar18->decInfo).InitParam.picHeight)
                        {
                            return RETCODE_USELESS_STRIDE;
                        }
                    }
                    else if ((int)uVar19 < (paVar18->decInfo).InitParam.picWidth)
                    {
                        return RETCODE_USELESS_STRIDE;
                    }
                    (paVar18->decInfo).StrideForRotat = uVar19;
                    RVar1 = RETCODE_SUCCESS;
                }
            }
            else
            {
                RVar1 = RETCODE_USELESS_STRIDE;
            }
        }
        break;
        case DEC_GET_SEQ_INFO:
        memcpy(args,&(paVar18->encInfo).frameBufPool[0].bufYBot,0x134);
        break;
        default:
        RVar1 = RETCODE_UNKNOW_COMMAND;
        break;
        case DEC_SET_SEQ_CHANGE_MASK:
        if ((handle->productId - 2U < 2) || (handle->productId - 4U < 4))
        {
            (paVar18->decInfo).seqChangeMask = *(int *)args;
        }
        else
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        break;
        case DERING_ENABLE:
        if ((paVar18->decInfo).StrideForRotat == 0)
        {
            RVar1 = RETCODE_ROTATOR_NO_STRIDE;
        }
        else
        {
            (paVar18->decInfo).deringEnFlag = 1;
        }
        break;
        case DERING_DISABLE:
        (paVar18->decInfo).deringEnFlag = 0;
        break;
        case SET_SEC_AXI:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            iVar17 = *(int *)args;
            iVar10 = *(int *)((int)args + 4);
            iVar11 = *(int *)((int)args + 8);
            if (((u32)handle->productId < 8) && ((int)((0xd4U >> (handle->productId & 0xffU)) << 0x1f) < 0))
            {
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useBitEnable = iVar10;
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useIpEnable = iVar11;
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useDbkYEnable = iVar17;
            }
            else
            {
                iVar21 = *(int *)((int)args + 0xc);
                iVar20 = *(int *)((int)args + 0x10);
                iVar13 = *(int *)((int)args + 0x14);
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useBitEnable = iVar17;
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useIpEnable = iVar10;
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useDbkYEnable = iVar11;
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useDbkCEnable = iVar21;
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useOvlEnable = iVar20;
                (paVar18->decInfo).IMIBufferInfo.u.coda9.useBtpEnable = iVar13;
            }
        }
        break;
        case SET_DRAM_CONFIG:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            iVar10 = *(int *)((int)args + 4);
            iVar11 = *(int *)((int)args + 8);
            iVar17 = *(int *)((int)args + 0xc);
            (paVar18->decInfo).dramCfg.rasBit = *(int *)args;
            (paVar18->decInfo).dramCfg.casBit = iVar10;
            (paVar18->decInfo).dramCfg.bankBit = iVar11;
            (paVar18->decInfo).dramCfg.busBit = iVar17;
            iVar10 = *(int *)((int)args + 0x14);
            (paVar18->decInfo).dramCfg.tx16y = *(int *)((int)args + 0x10);
            (paVar18->decInfo).dramCfg.tx16c = iVar10;
        }
        break;
        case GET_DRAM_CONFIG:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            iVar10 = (paVar18->decInfo).dramCfg.casBit;
            iVar11 = (paVar18->decInfo).dramCfg.bankBit;
            iVar17 = (paVar18->decInfo).dramCfg.busBit;
            *(int *)args = (paVar18->decInfo).dramCfg.rasBit;
            *(int *)((int)args + 4) = iVar10;
            *(int *)((int)args + 8) = iVar11;
            *(int *)((int)args + 0xc) = iVar17;
            iVar10 = (paVar18->decInfo).dramCfg.tx16c;
            *(int *)((int)args + 0x10) = (paVar18->decInfo).dramCfg.tx16y;
            *(int *)((int)args + 0x14) = iVar10;
        }
        break;
        case REP_USERDATA_ENABLE:
        if ((paVar18->decInfo).userDataBufAddr == 0)
        {
            RVar1 = RETCODE_NO_USERDATA_BUF;
        }
        else if ((paVar18->decInfo).userDataBufferSize == 0)
        {
            RVar1 = RETCODE_NO_USERDATA_BUF;
        }
        else
        {
            iVar10 = handle->productId;
            if ((iVar10 == 2) || (iVar10 - 4U < 4))
            {
                if (args == NULL)
                {
                    RVar1 = RETCODE_UNKNOW_PARAM;
                }
                else
                {
                    (paVar18->decInfo).userDataEnFlag = *(uint32 *)args;
                }
            }
            else if (ven_log_filters[0xc].log_level < 3)
            {
                RVar1 = RETCODE_UNKNOW_PARAM;
            }
            else
            {
                CamOsPrintf("[ven-i][%s] %s(ENABLE_REP_DATA) invalid productId(%d)\n", ven_log_filters[0xc].tag_str,"VPU_GiveCmdDec",iVar10);
                RVar1 = RETCODE_UNKNOW_PARAM;
            }
        }
        break;
        case REP_USERDATA_DISABLE:
        (paVar18->decInfo).userDataEnFlag = 0;
        break;
        case SET_ADDR_REP_USERDATA:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            uVar19 = *(u32 *)args;
            if ((uVar19 & 7) == 0)
            {
                if (uVar19 == 0)
                {
                    RVar1 = RETCODE_UNKNOW_PARAM;
                }
                else
                {
                    (paVar18->decInfo).userDataBufAddr = uVar19;
                    RVar1 = RETCODE_SUCCESS;
                }
            }
            else
            {
                RVar1 = RETCODE_UNKNOW_PARAM;
            }
        }
        break;
        case SET_VIRT_ADDR_REP_USERDATA:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else if ((paVar18->decInfo).userDataBufAddr == 0)
        {
            RVar1 = RETCODE_NO_USERDATA_BUF;
        }
        else
        {
            uVar2 = (paVar18->decInfo).userDataBufferSize;
            if (uVar2 == 0)
            {
                RVar1 = RETCODE_NO_USERDATA_BUF;
            }
            else
            {
                uVar5 = *(unsigned long *)args;
                if (uVar5 == 0)
                {
                    RVar1 = RETCODE_UNKNOW_PARAM;
                }
                else
                {
                    (paVar18->decInfo).vpuBufferUserData.phys_addr = (paVar18->decInfo).userDataBufAddr;
                    (paVar18->decInfo).vpuBufferUserData.size = uVar2;
                    (paVar18->decInfo).vpuBufferUserData.virt_addr = uVar5;
                    iVar10 = codec3_attach_dma_memory(handle->coreIdx,&(paVar18->decInfo).vpuBufferUserData);
                    if (iVar10 != 0)
                    {
                        RVar1 = RETCODE_INSUFFICIENT_RESOURCE;
                    }
                }
            }
        }
        break;
        case SET_SIZE_REP_USERDATA:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            (paVar18->decInfo).userDataBufferSize = *(int *)args;
        }
        break;
        case SET_USERDATA_REPORT_MODE:
        if (*(u32 *)args < 2)
        {
            (paVar18->decInfo).userDataOutMode = *(u32 *)args;
        }
        else
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        break;
        case SET_CACHE_CONFIG:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            (paVar18->decInfo).cacheInfo = *(CacheInfo *)args;
        }
        break;
        case GET_TILEDMAP_CONFIG:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else if ((paVar18->decInfo).stride == 0)
        {
            RVar1 = RETCODE_WRONG_CALL_SEQUENCE;
        }
        else
        {
            memcpy(args,&(paVar18->decInfo).mapCfg,0x264);
        }
        break;
        case SET_LOW_DELAY_CONFIG:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else if (handle->productId == 0)
        {
            if (*(int *)args != 0)
            {
                if (handle->codecMode != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if ((paVar18->decInfo).rotatEnFlag != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if ((paVar18->decInfo).mirrorEnFlag != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if ((paVar18->decInfo).tiled2LineEnFlag != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
                if ((paVar18->decInfo).deringEnFlag != 0)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
            }
            (paVar18->decInfo).lowDelayParam.lowDelayEn = *(int *)args;
            (paVar18->decInfo).lowDelayParam.numRows = *(int *)((int)args + 4);
        }
        else
        {
            RVar1 = RETCODE_NOT_SUPPORTED_FEATURE;
        }
        break;
        case DEC_FRAME_DELAY_SET:
        (paVar18->decInfo).frameDelay = *(int *)args;
        break;
        case DEC_SET_WTL_FRAME_FORMAT:
        (paVar18->decInfo).wtlFormat = *(FormatFrmBuffer *)args;
        break;
        case DEC_GET_FIELD_PIC_TYPE:
        RVar1 = RETCODE_FAILURE;
        break;
        case DEC_GET_DISPLAY_OUTPUT_INFO:
        memcpy(args,(void *)((int)paVar18 + *(int *)args * 0x2b0 + 0x24c0),0x2b0);
        break;
        case DEC_ENABLE_REORDER:
        (paVar18->decInfo).reorderEnable = 1;
        break;
        case DEC_DISABLE_REORDER:
        (paVar18->decInfo).reorderEnable = 0;
        break;
        case DEC_SET_AVC_ERROR_CONCEAL_MODE:
        if (handle->codecMode == 0)
        {
            (paVar18->decInfo).avcErrorConcealMode = *(uint32 *)args;
        }
        else
        {
            RVar1 = RETCODE_UNKNOW_COMMAND;
        }
        break;
        case DEC_FREE_FRAME_BUFFER:
        if ((paVar18->decInfo).vbSlice.size != 0)
        {
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar18->decInfo).vbSlice);
        }
        if (((paVar18->decInfo).vpuBufFrame.size != 0) && ((paVar18->decInfo).frmAllocateExt == 0))
        {
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar18->decInfo).vpuBufFrame);
        }
        vb = (vpuBuffer_t *)((paVar18->encInfo).mapCfg.xy2caMap + 0xb);
        do
        {
            if (vb[0x3e].size != 0)
            {
                codec3_free_dma_memory(NULL,handle->coreIdx,vb + 0x3e);
            }
            if (vb[0x7c].size != 0)
            {
                codec3_free_dma_memory(NULL,handle->coreIdx,vb + 0x7c);
            }
            if (vb->size != 0)
            {
                codec3_free_dma_memory(NULL,handle->coreIdx,vb);
            }
            vb = vb + 1;
        } while (vb != (paVar18->decInfo).vpuBufFbcYTbl);
        if (((paVar18->decInfo).vpuBufPPU.size != 0) && ((paVar18->decInfo).ppuAllocateExt == 0))
        {
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar18->decInfo).vpuBufPPU);
        }
        if (((paVar18->decInfo).wtlEnFlag != 0) && ((paVar18->encInfo).mapCfg.xy2caMap[3] != 0))
        {
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar18->decInfo).vpuBufWTL);
        }
        break;
        case DEC_GET_FRAMEBUF_INFO:
        iVar10 = (paVar18->encInfo).mapCfg.xy2caMap[0];
        iVar11 = (paVar18->encInfo).mapCfg.xy2caMap[1];
        iVar17 = (paVar18->encInfo).mapCfg.xy2caMap[2];
        *(int *)args = (paVar18->encInfo).mapCfg.xy2axiConfig;
        *(int *)((int)args + 4) = iVar10;
        *(int *)((int)args + 8) = iVar11;
        *(int *)((int)args + 0xc) = iVar17;
        iVar10 = (paVar18->encInfo).mapCfg.xy2caMap[4];
        iVar11 = (paVar18->encInfo).mapCfg.xy2caMap[5];
        iVar17 = (paVar18->encInfo).mapCfg.xy2caMap[6];
        *(int *)((int)args + 0x10) = (paVar18->encInfo).mapCfg.xy2caMap[3];
        *(int *)((int)args + 0x14) = iVar10;
        *(int *)((int)args + 0x18) = iVar11;
        *(int *)((int)args + 0x1c) = iVar17;
        piVar8 = (paVar18->encInfo).mapCfg.xy2caMap + 0xb;
        pvVar22 = args;
        do
        {
            uVar4 = piVar8[0xf9];
            uVar6 = piVar8[0xfa];
            uVar12 = piVar8[0xfb];
            *(int *)((int)pvVar22 + 0x20) = piVar8[0xf8];
            *(u32 *)((int)pvVar22 + 0x24) = uVar4;
            *(u32 *)((int)pvVar22 + 0x28) = uVar6;
            *(u32 *)((int)pvVar22 + 0x2c) = uVar12;
            uVar4 = piVar8[0x1f1];
            uVar6 = piVar8[0x1f2];
            uVar12 = piVar8[499];
            *(int *)((int)pvVar22 + 0x400) = piVar8[0x1f0];
            *(u32 *)((int)pvVar22 + 0x404) = uVar4;
            *(u32 *)((int)pvVar22 + 0x408) = uVar6;
            *(u32 *)((int)pvVar22 + 0x40c) = uVar12;
            pvVar23 = (void *)((int)pvVar22 + 0x10);
            iVar10 = *piVar8;
            iVar11 = piVar8[1];
            iVar17 = piVar8[2];
            iVar13 = piVar8[3];
            piVar8 = piVar8 + 4;
            *(int *)((int)pvVar22 + 0x7e0) = iVar10;
            *(int *)((int)pvVar22 + 0x7e4) = iVar11;
            *(int *)((int)pvVar22 + 0x7e8) = iVar17;
            *(int *)((int)pvVar22 + 0x7ec) = iVar13;
            pvVar22 = pvVar23;
        } while ((void *)((int)args + 0x3e0) != pvVar23);
        iVar10 = 0;
        do
        {
            iVar17 = iVar10 + 0x304;
            iVar11 = iVar10 + 0xbd0;
            iVar10 = iVar10 + 0x54;
            memcpy((void *)((int)args + iVar11),(void *)((int)paVar18 + iVar17),0x54);
        } while (iVar10 != 0x1458);
        uVar5 = (paVar18->decInfo).vbTask.phys_addr;
        uVar7 = (paVar18->decInfo).vbTask.base;
        uVar14 = (paVar18->decInfo).vbTask.virt_addr;
        *(uint32 *)((int)args + 0xbc0) = (paVar18->decInfo).vbTask.size;
        *(unsigned long *)((int)args + 0xbc4) = uVar5;
        *(unsigned long *)((int)args + 0xbc8) = uVar7;
        *(unsigned long *)((int)args + 0xbcc) = uVar14;
        break;
        case DEC_RESET_FRAMEBUF_INFO:
        (paVar18->encInfo).mapCfg.xy2caMap[1] = 0;
        (paVar18->encInfo).mapCfg.xy2caMap[0] = 0;
        (paVar18->encInfo).mapCfg.xy2caMap[2] = 0;
        (paVar18->encInfo).mapCfg.xy2axiConfig = 0;
        (paVar18->encInfo).mapCfg.xy2caMap[5] = 0;
        (paVar18->encInfo).mapCfg.xy2caMap[4] = 0;
        (paVar18->encInfo).mapCfg.xy2caMap[6] = 0;
        (paVar18->encInfo).mapCfg.xy2caMap[3] = 0;
        piVar8 = (paVar18->encInfo).mapCfg.xy2caMap + 0xb;
        do
        {
            piVar8[0xf9] = 0;
            piVar8[0xfa] = 0;
            piVar8[0xfb] = 0;
            piVar8[0xf8] = 0;
            piVar8[0x1f2] = 0;
            piVar8[0x1f1] = 0;
            piVar8[499] = 0;
            piVar8[0x1f0] = 0;
            piVar8[1] = 0;
            piVar8[2] = 0;
            piVar8[3] = 0;
            piVar9 = piVar8 + 4;
            *piVar8 = 0;
            piVar8 = piVar9;
        } while ((vpuBuffer_t *)piVar9 != (paVar18->decInfo).vpuBufFbcYTbl);
        (paVar18->encInfo).frameBufPool[7].size = 0;
        (paVar18->encInfo).frameBufPool[7].lumaBitDepth = 0;
        (paVar18->encInfo).frameBufPool[7].chromaBitDepth = 0;
        break;
        case ENABLE_DEC_THUMBNAIL_MODE:
        (paVar18->decInfo).thumbnailMode = 1;
        break;
        case DEC_SET_DISPLAY_FLAG:
        uVar2 = handle->coreIdx;
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            uVar19 = *(u32 *)args;
            if (g_VpuCoreAttributes[uVar2].supportCommandQueue == 1)
            {
                LockCore(uVar2);
                ProductSetDispFlag(handle,uVar19);
                UnlockCore(handle->coreIdx);
            }
            else
            {
                LockDispFlag(uVar2);
                (paVar18->encInfo).frameBufPool[7].chromaBitDepth = (paVar18->encInfo).frameBufPool[7].chromaBitDepth | 1 << (uVar19 & 0xff);
                UnlockDispFlag(handle->coreIdx);
            }
        }
        break;
        case DEC_SET_TARGET_TEMPORAL_ID:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else if ((paVar18->decInfo).tempIdSelectMode == 0)
        {
            (paVar18->decInfo).targetSubLayerId = *(int32 *)args;
        }
        else
        {
            (paVar18->decInfo).relTargetLayerId = *(int32 *)args;
        }
        break;
        case DEC_SET_BWB_CUR_FRAME_IDX:
        (paVar18->decInfo).chBwbFrmIndex = *(int *)args;
        break;
        case DEC_SET_FBC_CUR_FRAME_IDX:
        (paVar18->decInfo).chFbcFrmIndex = *(int *)args;
        break;
        case DEC_SET_INTER_RES_INFO_ON:
        (paVar18->decInfo).resChangeForInter = 1;
        break;
        case DEC_SET_INTER_RES_INFO_OFF:
        (paVar18->decInfo).resChangeForInter = 0;
        break;
        case DEC_FREE_FBC_TABLE_BUFFER:
        iVar10 = *(int *)args;
        if (*(int *)((int)paVar18 + iVar10 * 0x10 + 0x1b70) != 0)
        {
            codec3_free_dma_memory (NULL,handle->coreIdx,(vpuBuffer_t *)((int)paVar18 + (iVar10 + 0x1b7) * 0x10) );
            *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1b70) = 0;
        }
        if (*(int *)((int)paVar18 + iVar10 * 0x10 + 0x1f50) != 0)
        {
            codec3_free_dma_memory (NULL,handle->coreIdx,(vpuBuffer_t *)((int)paVar18 + (iVar10 + 0x1f5) * 0x10) );
            *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1f50) = 0;
        }
        break;
        case DEC_FREE_MV_BUFFER:
        iVar10 = *(int *)args;
        if (*(int *)((int)paVar18 + iVar10 * 0x10 + 0x1790) != 0)
        {
            codec3_free_dma_memory (NULL,handle->coreIdx,(vpuBuffer_t *)((int)paVar18 + (iVar10 + 0x179) * 0x10) );
            *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1790) = 0;
        }
        break;
        case DEC_ALLOC_FBC_Y_TABLE_BUFFER:
        iVar10 = *(int *)args;
        iVar17 = ((paVar18->encInfo).frameBufPool[0].bufCbBot + 0x3f & 0xffffffc0) * (((paVar18->encInfo).frameBufPool[0].bufYBot + 0x3f & 0xffffffc0) + 0xff & 0xffffff00);
        if (iVar17 < 0)
        {
            iVar17 = iVar17 + 0x1f;
        }
        *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1b74) = 0;
        iVar11 = iVar10 + 0x1b7;
        *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1b70) = ((iVar17 >> 5) + 0xfffU & 0xfffff000) + 0x1000;
        bufname = "venc_fbcty";
        goto LAB_00070eea;
        case DEC_ALLOC_FBC_C_TABLE_BUFFER:
        iVar10 = *(int *)args;
        iVar17 = (((int)((paVar18->encInfo).frameBufPool[0].bufYBot + 0x3f & 0xffffffc0) >> 1) + 0xffU & 0xffffff00) * ((paVar18->encInfo).frameBufPool[0].bufCbBot + 0x3f & 0xffffffc0);
        if (iVar17 < 0)
        {
            iVar17 = iVar17 + 0x1f;
        }
        *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1f54) = 0;
        iVar11 = iVar10 + 0x1f5;
        *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1f50) = ((iVar17 >> 5) + 0xfffU & 0xfffff000) + 0x1000;
        bufname = "venc_fbctc";
        goto LAB_00070eea;
        case DEC_ALLOC_MV_BUFFER:
        PVar15 = (paVar18->encInfo).frameBufPool[0].bufYBot;
        iVar10 = *(int *)args;
        PVar16 = (paVar18->encInfo).frameBufPool[0].bufCbBot;
        iVar11 = iVar10 + 0x179;
        *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1794) = 0;
        *(u32 *)((int)paVar18 + iVar10 * 0x10 + 0x1790) = (((int)((PVar15 + 0x3f & 0xffffffc0) * (PVar16 + 0x3f & 0xffffffc0)) >> 2) + 0xfffU & 0xfffff000) + 0x1000;
        bufname = "venc_mv";
LAB_00070eea:
        iVar10 = codec3_allocate_dma_memory (NULL,handle->coreIdx,(vpuBuffer_t *)((int)paVar18 + iVar11 * 0x10), bufname,0);
        if (iVar10 < 0)
        {
            RVar1 = RETCODE_INSUFFICIENT_RESOURCE;
        }
        break;
        case DEC_SET_TEMPORAL_ID_MODE:
        if (args == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else
        {
            (paVar18->decInfo).tempIdSelectMode = *(int32 *)args;
        }
        break;
        case ENABLE_LOGGING:
        handle->logEnFlag = 1;
        break;
        case DISABLE_LOGGING:
        handle->logEnFlag = 0;
        break;
        case DEC_GET_QUEUE_STATUS:
        *(int32 *)args = (paVar18->decInfo).instanceQueueCount;
        *(int32 *)((int)args + 4) = (paVar18->decInfo).reportQueueCount;
        break;
        case GET_BANDWIDTH_REPORT:
        RVar1 = ProductVpuGetBandwidth(handle,args);
        return RVar1;
        case SET_CYCLE_PER_TICK:
        (paVar18->decInfo).cyclePerTick = *(uint32 *)args;
        break;
        case GET_DEBUG_INFORM:
        RVar1 = ProductVpuGetDebugInfo(handle,args);
        return RVar1;
    }
    return RVar1;
}

RetType VPU_DecAllocateFrameBuffer(DecHandle handle, FrameBufferAllocInfo info, FrameBuffer_t *frameBuffer)
{
    RetType RVar1;
    int iVar2;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    bool bVar4;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        paVar3 = handle->CodecInfo;
        if (frameBuffer == NULL)
        {
            RVar1 = RETCODE_UNKNOW_PARAM;
        }
        else if (info.type == 1)
        {
            if ((paVar3->decInfo).FrmBuffersNum != 0)
            {
                if (frameBuffer->updateFbInfo == 1)
                    (paVar3->decInfo).ppuAllocateExt = 1;
                (paVar3->decInfo).ppuAllocateExt = frameBuffer->updateFbInfo;
                return ProductVpuAllocateFramebuffer (handle,frameBuffer,info.mapType,info.num,info.stride,info.height, info.format,info.cbcrInterleave,info.nv21,info.endian, &(paVar3->decInfo).vpuBufPPU,(paVar3->decInfo).fbsForDecNum,FB_TYPE_PPU);
            }
            RVar1 = RETCODE_WRONG_CALL_SEQUENCE;
        }
        else if (info.type == 0)
        {
            bVar4 = frameBuffer->updateFbInfo == 1;
            iVar2 = 0;
            if (bVar4)
                iVar2 = 0x233c;
            if (bVar4)
                *(u32 *)((int)paVar3 + iVar2) = 1;
            RVar1 = ProductVpuAllocateFramebuffer (handle,frameBuffer,info.mapType,info.num,info.stride,info.height, info.format,info.cbcrInterleave,info.nv21,info.endian, &(paVar3->decInfo).vpuBufFrame,0,FB_TYPE_CODEC);
            (paVar3->decInfo).mapCfg.tiledBaseAddr = (paVar3->encInfo).mapCfg.xy2caMap[0];
        }
        return RVar1;
    }
    return RVar1;
}

RetType Vpu_GetCodecInstance(void *pWrapperCtx)
{
    CodecInst * local_14;

    local_14 = NULL;
    LockCore(0);
    if (GetInstOfCodec(0,&local_14) != RETCODE_SUCCESS || local_14->instIndex >= 0x10)
    {
        UnlockCore(0);
        return RETCODE_FAILURE;
    }
    *(s8 *)((int)pWrapperCtx + 0x4fd) = (s8)local_14->instIndex;
    *(CodecInst **)pWrapperCtx = local_14;
    UnlockCore(0);
    return AllocateCodecInfo(local_14);
}

RetType Vpu_ReleaseCodecInstance(void *pWrapperCtx)
{
    FreeCodecInstance(*(CodecInst **)pWrapperCtx);
    return RETCODE_SUCCESS;
}

RetType VPU_EncOpen(void *pWrapperCtx)
{
    int iVar1;
    RetType RVar2;
    int iVar4;
    u32 uVar5;
    int iVar6;
    EncOpenInfo *pOpenInfo;
    CodecInst *pCodec;
    vpuBuffer_t secAxiBuf;

    pOpenInfo = *(EncOpenInfo **)((int)pWrapperCtx + 8);
    secAxiBuf.size = (uint32)pWrapperCtx;
    RVar2 = ProductCheckEncOpenParam(pOpenInfo);
    if (RVar2 != RETCODE_SUCCESS)
        return RVar2;
    LockCore(pOpenInfo->coreIdx);
    if (VPU_IsInit(pOpenInfo->coreIdx) == 0)
    {
        RVar2 = RETCODE_NOT_INITIALIZED;
        UnlockCore(pOpenInfo->coreIdx);
    }
    else
    {
        pCodec = *(CodecInst **)pWrapperCtx;
        if (pCodec == NULL)
        {
            RVar2 = RETCODE_FAILURE;
            UnlockCore(pOpenInfo->coreIdx);
        }
        else
        {
            pCodec->isDecoder = 0;
            iVar6 = *(int *)(*(int *)((int)pWrapperCtx + 8) + 0x10);
            *(u32 *)((int)pWrapperCtx + 0x144) = 1;
            *(u32 *)((int)pWrapperCtx + 0x148) = 1;
            secAxiBuf.size = 0x10000;
            secAxiBuf.phys_addr = 0x1e000;
            secAxiBuf.base = RVar2;
            secAxiBuf.virt_addr = RVar2;
            iVar4 = CamOsChipRevision();
            iVar1 = ven_log_filters[0xc].log_level;
            if (iVar4 == 1)
            {
                uVar5 = iVar6 + 0x1fU & 0xffffffe0;
                if (0x9d8 < uVar5)
                {
                    if (uVar5 < 0xa81)
                    {
                        if ((imi_commom_addr_priority == 2) || ((int)imi_commom_addr_used < 0))
                        {
                            *(u32 *)((int)pWrapperCtx + 0x144) = 1;
                            *(u32 *)((int)pWrapperCtx + 0x148) = 0;
                            if (0 < iVar1)
                                CamOsPrintf("[ven-w][%s] IMI commom buf is uesd by jpe, w:%d, priority:%d\n", ven_log_filters[0xc].tag_str, *(u32 *)(*(int *)((int)pWrapperCtx + 8) + 0x10), imi_commom_addr_priority);
                        }
                        else
                        {
                            imi_commom_addr_used = 1 << (*(u32 *)(*(int *)pWrapperCtx + 4) & 0xff) | imi_commom_addr_used;
                            if (0 < ven_log_filters[0xc].log_level)
                                CamOsPrintf("[ven-w][%s] venc use IMI commom buf first\n", ven_log_filters[0xc].tag_str);
                        }
                    }
                    else
                    {
                        *(u32 *)((int)pWrapperCtx + 0x148) = 0;
                        if (uVar5 < 0x1001)
                        {
                            *(u32 *)((int)pWrapperCtx + 0x144) = 1;
                        }
                        else
                            *(u32 *)((int)pWrapperCtx + 0x144) = 0;
                    }
                }
                if (imi_commom_addr_used & 0x7fffffff)
                {
                    secAxiBuf.phys_addr = 0xcb00;
                    secAxiBuf.size = 0x14a00;
                }
                else
                {
                    secAxiBuf.phys_addr = 0xf000;
                    secAxiBuf.size = 0x10000;
                }
            }
            codec3_set_sram_memory(0,&secAxiBuf);
            RVar2 = ProductVpuEncBuildUpOpenParam(pWrapperCtx,pCodec,pOpenInfo);
            if ((RVar2 != RETCODE_SUCCESS) && (-1 < ven_log_filters[0xc].log_level))
                CamOsPrintf("[ven-e][%s] ProductVpuEncBuildUpOpenParam error ret:%d\n", ven_log_filters[0xc].tag_str, RVar2);
            UnlockCore(pCodec->coreIdx);
        }
    }
    return RVar2;
}

RetType VPU_EncClose(void *pmhalHandle, EncHandle handle)
{
    MhalVencCtx *pCtx = (MhalVencCtx *)pmhalHandle;
    EncInfo *    pEncInfo;
    RetType      ret;
    CodecInst *  pInstance;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;

    pInstance = handle;
    pEncInfo  = &pInstance->CodecInfo->encInfo;

    LockCore(pInstance->coreIdx);

    if (pEncInfo->InitObtainedInfo && !u8VencDevReset)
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

    if (pEncInfo->vbScratch.size)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vbScratch);

    if (!pCtx->bMiuProtectBufFlag && pEncInfo->vbWork.size)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vbWork);
    if (pCtx->bMiuProtectBufFlag)
        _codec3_allocate_MMA_free(pmhalHandle, &pCtx->stMiuProtectBuf);

    if (pEncInfo->vpuBufFrame.size && pEncInfo->frmAllocateExt == 0)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vpuBufFrame);

    if (pInstance->codecMode == W_HEVC_ENC || pInstance->codecMode == W_SVAC_ENC || pInstance->codecMode == W_AVC_ENC)
    {
        if (pEncInfo->vbSubSamBuf.size)
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vbSubSamBuf);
        if (pEncInfo->vpuBufMV.size)
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vpuBufMV);
        if (pEncInfo->vpuBufFbcYTbl.size)
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vpuBufFbcYTbl);
        if (pEncInfo->vpuBufFbcCTbl.size)
            codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vpuBufFbcCTbl);
        if (pEncInfo->vbTemp.size)
            codec3_dettach_dma_memory(pInstance->coreIdx, &pEncInfo->vbTemp);
    }

    if (pEncInfo->vpuBufPPU.size && pEncInfo->ppuAllocateExt == 0)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vpuBufPPU);
    if (pEncInfo->vbSubSampFrame.size)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vbSubSampFrame);
    if (pEncInfo->vbMvcSubSampFrame.size)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vbMvcSubSampFrame);
    if ((!pCtx->bMiuProtectBufFlag || !pCtx->bMiuProtectTaskBufFlag) && pEncInfo->vbTask.size)
        codec3_free_dma_memory(pmhalHandle, pInstance->coreIdx, &pEncInfo->vbTask);

    return ret;
}

RetType VPU_EncInitInfoGet(EncHandle handle, EncInitInfo *info)
{
    RetType RVar1;
    uint32 uVar3;
    int iVar4;
    int iVar7;
    int iVar8;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar9;
    RVar1 = CheckCodecInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
        return RVar1;
    if (info == NULL)
        return RETCODE_UNKNOW_PARAM;
    paVar9 = handle->CodecInfo;
    LockCore(handle->coreIdx);
    if (GetPendedInstance(handle->coreIdx) != NULL)
    {
        UnlockCore(handle->coreIdx);
        return RETCODE_FRAME_NOT_COMPLETE;
    }
    RVar1 = ProductVpuEncSetup(handle);
    if (RVar1 != RETCODE_SUCCESS)
    {
        UnlockCore(handle->coreIdx);
        return RVar1;
    }
    if (handle->codecMode == 8)
    {
        if (handle->codecModeAux != 1)
        {
        LAB_0007159c:
            iVar7 = 2;
        }
        else
            iVar7 = 3;
        info->minFrameBufferCount = iVar7;
    }
    else
    {
        if (((handle->codecMode & 0xfffffffd) != 1) && (handle->codecMode != 0x21))
            goto LAB_0007159c;
        info->minFrameBufferCount = (paVar9->encInfo).InitParam.minFrameBufferCount;
        info->minSrcFrameCount = (paVar9->encInfo).InitParam.minSrcFrameCount;
    }
    iVar7 = info->minSrcFrameCount;
    iVar4 = info->maxLatencyPictures;
    iVar8 = info->seqInitErrReason;
    (paVar9->encInfo).InitParam.minFrameBufferCount = info->minFrameBufferCount;
    (paVar9->encInfo).InitParam.minSrcFrameCount = iVar7;
    (paVar9->encInfo).InitParam.maxLatencyPictures = iVar4;
    (paVar9->encInfo).InitParam.seqInitErrReason = iVar8;
    uVar3 = info->vlcBufSize;
    (paVar9->encInfo).InitParam.warnInfo = info->warnInfo;
    (paVar9->encInfo).InitParam.vlcBufSize = uVar3;
    (paVar9->encInfo).InitParam.paramBufSize = info->paramBufSize;
    (paVar9->encInfo).InitObtainedInfo = 1;
    UnlockCore(handle->coreIdx);
    return RVar1;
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
    RetType RVar1;
    CodecInst *pCVar2;
    int iVar3;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    EncHandle local_28;
    EncHandle local_24;
    PhyAddr *pPStack_20;
    local_28 = handle;
    local_24 = (EncHandle)pReadPrt;
    pPStack_20 = pWritePtr;
    RVar1 = CheckCodecInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        if (pReadPrt == NULL || pWritePtr == NULL || pSize == NULL)
            return RETCODE_UNKNOW_PARAM;
        paVar4 = handle->CodecInfo;
        local_28 = (EncHandle)(paVar4->encInfo).streamReadAddr;
        pCVar2 = GetPendedInstance(handle->coreIdx);
        if (pCVar2 == handle)
        {
            local_24 = (EncHandle) codec3_read_register(pCVar2->coreIdx,(paVar4->encInfo).streamWriteAddrReg);
        }
        else if (handle->productId == 6)
        {
            LockCore(handle->coreIdx);
            ProductVpuEncGetRdWrPtr(handle,(PhyAddr *)&local_28,(PhyAddr *)&local_24);
            UnlockCore(handle->coreIdx);
        }
        else
            local_24 = (EncHandle)(paVar4->encInfo).streamWriteAddr;
        if (((paVar4->encInfo).lineBufIntEnFlag == 1) || ((paVar4->encInfo).ringBufEnFlag == 1))
        {
            iVar3 = (int)local_24 - (int)local_28;
            if (local_24 < local_28)
                iVar3 = (iVar3 + (paVar4->encInfo).endOfStreamBufAddr) - (paVar4->encInfo).startOfStreamBufAddr;
        }
        else
        {
            if (local_24 < local_28)
                return RETCODE_UNKNOW_PARAM;
            iVar3 = (int)local_24 - (int)local_28;
        }
        *pReadPrt = (PhyAddr)local_28;
        *pWritePtr = (PhyAddr)local_24;
        *pSize = iVar3;
        return RETCODE_SUCCESS;
    }
    return RVar1;
}

RetType VPU_EncStartOneFrame(EncHandle handle, EncParam *param)
{
    RetType RVar1;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    uint32 coreIdx;
    uint64 uVar5;
    RVar1 = CheckCodecInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        paVar4 = handle->CodecInfo;
        if (codec3_get_instance_pool(handle->coreIdx) == NULL)
            return RETCODE_INVALID_HANDLE;
        if ((paVar4->encInfo).stride == 0)
            return RETCODE_WRONG_CALL_SEQUENCE;
        RVar1 = CheckEncParam(handle,param);
        if (RVar1 != RETCODE_SUCCESS)
            return RVar1;
        coreIdx = handle->coreIdx;
        LockCore(coreIdx);
        uVar5 = (((paVar4->encInfo).openInfo)->enablePTS == 1) ? GetTimestamp(handle) : param->pts;
        *(uint64 *)((int)paVar4 + (param->srcIdx + 0x31d) * 8) = uVar5;
        if (GetPendedInstance(handle->coreIdx) != NULL)
        {
            RVar1 = RETCODE_FRAME_NOT_COMPLETE;
            UnlockCore(handle->coreIdx);
        }
        else
        {
            RVar1 = ProductVpuEncode(handle,param);
            if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
            {
                PendInstance(handle->coreIdx,NULL);
                UnlockCore(handle->coreIdx);
            }
            else
                PendInstance(handle->coreIdx,handle);
        }
        return RVar1;
    }
    return RVar1;
}

RetType VPU_EncGetOutputInfo(EncHandle handle, EncOutputInfo *info)
{
    RetType    ret;
    VpuAttr *  pAttr;

    ret = CheckCodecInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;
    if (info == 0)
        VPUAPI_RETURN_ERR(2850);
    pAttr     = &g_VpuCoreAttributes[handle->coreIdx];
    if (pAttr->supportCommandQueue == TRUE)
    {
        LockCore(handle->coreIdx);
    }
    else if (handle != GetPendedInstance(handle->coreIdx))
    {
        PendInstance(handle->coreIdx, NULL);
        UnlockCore(handle->coreIdx);
        return RETCODE_WRONG_CALL_SEQUENCE;
    }
    ret = ProductVpuEncGetResult(handle, info);
    if (ret == RETCODE_SUCCESS)
    {
        if (info->encSrcIdx >= 0 && info->reconFrameIndex >= 0)
            info->pts = handle->CodecInfo->encInfo.ptsMap[info->encSrcIdx];
    }
    else
        info->pts = 0;
    PendInstance(handle->coreIdx, NULL);
    UnlockCore(handle->coreIdx);
    return ret;
}

RetType VPU_EncGiveCommand(EncHandle handle, CodecCommand cmd, void *args)
{
    CodecInst *pInstance;
    EncInfo *  pEncInfo;
    RetType    ret;

    ret = CheckCodecInstanceEffective(handle);
    if (ret == RETCODE_SUCCESS)
    {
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
                        VPUAPI_RETURN_ERR(2918);
                    mirDir = *(MirrorDirectType *)args;
                    if (!(mirDir == MIRDIR_NONE) && !(mirDir == MIRDIR_HOR) && !(mirDir == MIRDIR_VER) && !(mirDir == MIRDIR_HOR_VER))
                        VPUAPI_RETURN_ERR(2922);
                    pEncInfo->mirrorDirectInfo = mirDir;
                }
                break;
            case SET_ROTATION_ANGLE:
                {
                    int angle;
                    if (args == 0)
                        VPUAPI_RETURN_ERR(2932);
                    angle = *(int *)args;
                    if (angle != 0 && angle != 90 && angle != 180 && angle != 270)
                        VPUAPI_RETURN_ERR(2937);
                    if (pEncInfo->InitObtainedInfo && (angle == 90 || angle == 270))
                        VPUAPI_RETURN_ERR(2940);
                    pEncInfo->rotatAngle = angle;
                }
                break;
            case SET_CACHE_CONFIG:
                {
                    CacheInfo *mcCacheConfig;
                    if (args == 0)
                        VPUAPI_RETURN_ERR(2949);
                    mcCacheConfig       = (CacheInfo *)args;
                    pEncInfo->cacheInfo = *mcCacheConfig;
                }
                break;
            case ENC_PUT_VIDEO_HEADER:
                {
                    EncHeaderParam *encHeaderParam;
                    if (args == 0)
                        VPUAPI_RETURN_ERR(2960);
                    encHeaderParam = (EncHeaderParam *)args;
                    if (pInstance->codecMode == AVC_ENC)
                    {
                        if (!(SPS_RBSP <= encHeaderParam->headerType && encHeaderParam->headerType <= PPS_RBSP_MVC))
                            VPUAPI_RETURN_ERR(2965);
                    }
                    else if (pInstance->codecMode == W_HEVC_ENC || pInstance->codecMode == W_AVC_ENC || pInstance->codecMode == W_SVAC_ENC)
                    {
                        if (!(CODEOPT_ENC_VPS <= encHeaderParam->headerType && encHeaderParam->headerType <= (CODEOPT_ENC_VPS | CODEOPT_ENC_SPS | CODEOPT_ENC_PPS)))
                            VPUAPI_RETURN_ERR(2970);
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
                            VPUAPI_RETURN_ERR(2985);
                    }
                    if (pInstance->codecMode == W_HEVC_ENC || pInstance->codecMode == W_AVC_ENC || pInstance->codecMode == W_SVAC_ENC)
                    {
                        if (pInstance->productId == PRODUCT_ID_521)
                            return Wave5VpuEncGetHeader(handle, encHeaderParam);
                        VPUAPI_RETURN_ERR(2992);
                    }
                    else
                        VPUAPI_RETURN_ERR(2995);
                }
            case SET_SEC_AXI:
                {
                    SecAxiUse secAxiUse;
                    if (args == 0)
                        VPUAPI_RETURN_ERR(3003);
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
                        VPUAPI_RETURN_ERR(3029);
                    *pMapCfg = pEncInfo->mapCfg;
                    break;
                }
            case SET_DRAM_CONFIG:
                {
                    DramCfg *cfg = (DramCfg *)args;
                    if (!cfg)
                        VPUAPI_RETURN_ERR(3039);
                    pEncInfo->dramCfg = *cfg;
                    break;
                }
            case GET_DRAM_CONFIG:
                {
                    DramCfg *cfg = (DramCfg *)args;
                    if (!cfg)
                        VPUAPI_RETURN_ERR(3050);
                    *cfg = pEncInfo->dramCfg;
                    break;
                }
            case ENC_CONFIG_SUB_FRAME_SYNC:
                {
                    EncSubFrameSyncConfig *syncCfg = (EncSubFrameSyncConfig *)args;
                    if (syncCfg == 0)
                        VPUAPI_RETURN_ERR(3060);
                    pEncInfo->subFrameSyncConfig.subFrameSyncMode   = syncCfg->subFrameSyncMode;
                    pEncInfo->subFrameSyncConfig.subFrameSyncOn     = syncCfg->subFrameSyncOn;
                    pEncInfo->subFrameSyncConfig.sourceBufNumber    = syncCfg->sourceBufNumber;
                    pEncInfo->subFrameSyncConfig.sourceBufIndexBase = syncCfg->sourceBufIndexBase;
                    pEncInfo->subFrameSyncConfig.curEncSourceIdx    = syncCfg->curEncSourceIdx;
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
                    queueInfo->reportQueueCount   = pEncInfo->reportQueueCount;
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
    RetType RVar1;
    CodecInst *pCVar2;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    RVar1 = CheckCodecInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        if (size < 1)
            return RETCODE_UNKNOW_PARAM;
        paVar3 = handle->CodecInfo;
        (paVar3->encInfo).startOfStreamBufAddr = startAddr;
        (paVar3->encInfo).streamReadAddr = startAddr;
        (paVar3->encInfo).streamBufSize = size;
        (paVar3->encInfo).streamBufTobeReadStartAddr = startAddr;
        (paVar3->encInfo).streamBufTobeReadSize = size;
        (paVar3->encInfo).streamBufTobeReadEndAddr = startAddr + size;
        LockCore(handle->coreIdx);
        ProductVpuEncUpdateBitstreamBuffer(handle,size);
        UnlockCore(handle->coreIdx);
        pCVar2 = GetPendedInstance(handle->coreIdx);
        if (pCVar2 == handle)
        {
            codec3_write_register (pCVar2->coreIdx,(paVar3->encInfo).streamReadAddrReg, (paVar3->encInfo).streamReadAddr);
            return RVar1;
        }
        return RVar1;
    }
    return RVar1;
}
