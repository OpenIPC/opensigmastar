#include "../../../hal/i6b0/fwVPU_if.h"
#include "cam_os_wrapper.h"
#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "../../pub/mhal_venc.h"
#include "../../../hal/i6b0/mhve_ios.h"
#include "../../common/inc/drv_venc_module.h"
#include "../inc/drv_venc_wrapper.h"
#include "../misc/mhal_venc_debug.h"
#include "wave/wave5.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../common/inc/drv_codec_module.h"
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
static RetType InitializeVPU(uint32 coreIdx, const short unsigned int *code, uint32 size);
RetType VPU_Init(uint32 coreIdx);
RetType VPU_InitWithBitcode(uint32 coreIdx, const short unsigned int *code, uint32 size);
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

static RetType SendQuery(CodecInst *instance, QUERY_OPT queryOpt);
void Wave5BitIssueCommand(CodecInst *instance, uint32 cmd);

static const short unsigned int *s_pusBitCode[1];

static int s_bitCodeSize[1];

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

static RetType InitializeVPU(uint32 coreIdx, const short unsigned int *code, uint32 size)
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

RetType VPU_InitWithBitcode(uint32 coreIdx, const short unsigned int *code, uint32 size)
{
    RetType RVar1;

    if (((coreIdx == 0) && (code != NULL)) && (size != 0))
    {
        s_bitCodeSize[0] = coreIdx;
        s_pusBitCode[0] = (u16 *)coreIdx;
        RVar1 = InitializeVPU(0,code,size);
        return RVar1;
    }
    return RETCODE_UNKNOW_PARAM;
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
            return RETCODE_SUCCESS;
        }
        RVar1 = RETCODE_UNKNOW_PARAM;
    }
    return RVar1;
}

RetType VPU_DecGetInitialInfo(DecHandle handle, DecInitParam *info)
{
    RetType RVar1;
    CodecInst *pCVar2;
    int iVar3;
    int32 iVar4;
    u32 uVar5;
    int iVar6;

    __typeof__(*((CodecInst *)0)->CodecInfo) *pDecoderInfomation;
    uint32 coreIdx;
    iVar6 = handle->productId;
    if (iVar6 - 2U < 6)
    {
        if (((iVar6 != 2) && (iVar6 != 4)) && (1 < iVar6 - 6U))
        {
            return RETCODE_UNKNOW_PARAM;
        }
        iVar6 = 6;
    }
    else
    {
        iVar6 = 1;
    }
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        if (info == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        pDecoderInfomation = handle->CodecInfo;
        RVar1 = ProductVpuDecCheckCapability(handle);
        if (RVar1 == RETCODE_SUCCESS)
        {
            LockCore(handle->coreIdx);
            coreIdx = handle->coreIdx;
            pCVar2 = GetPendedInstance(coreIdx);
            if (pCVar2 != NULL)
            {
                UnlockCore(handle->coreIdx);
                return RETCODE_FRAME_NOT_COMPLETE;
            }
            iVar3 = DecBitstreamBufEmpty(&pDecoderInfomation->decInfo);
            if (iVar3 != 0)
            {
                UnlockCore(handle->coreIdx);
                return RETCODE_WRONG_CALL_SEQUENCE;
            }
            RVar1 = ProductVpuDecInitSeq(handle);
            if (RVar1 == RETCODE_SUCCESS)
            {
                if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
                {
                    UnlockCore(handle->coreIdx);
                }
                iVar4 = ProductVpuWaitInterrupt(handle,__VPU_BUSY_TIMEOUT);
                if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
                {
                    LockCore(handle->coreIdx);
                }
                if (iVar4 == -1)
                {
                    RVar1 = RETCODE_VPU_RESPONSE_TIMEOUT;
                    uVar5 = codec3_read_register (handle->coreIdx, (pDecoderInfomation->encInfo).frameBufPool[7].sourceLBurstEn);
                    info->rdPtr = uVar5;
                    uVar5 = codec3_read_register (handle->coreIdx,(pDecoderInfomation->encInfo).frameBufPool[7].format);
                    info->wrPtr = uVar5;
                }
                else
                {
                    if ((iVar4 >> iVar6) << 0x1f < 0)
                    {
                        ProductVpuClearInterrupt(handle->coreIdx,1 << iVar6);
                    }
                    RVar1 = RETCODE_FAILURE;
                    if (iVar4 == 1 << iVar6)
                    {
                        RVar1 = ProductVpuDecGetSeqInfo(handle,info);
                    }
                }
                uVar5 = codec3_read_register (handle->coreIdx, (pDecoderInfomation->encInfo).frameBufPool[7].sourceLBurstEn);
                info->rdPtr = uVar5;
                uVar5 = codec3_read_register (handle->coreIdx,(pDecoderInfomation->encInfo).frameBufPool[7].format);
                info->wrPtr = uVar5;
                memcpy(&(pDecoderInfomation->encInfo).frameBufPool[0].bufYBot,info,0x134);
                if (RVar1 == RETCODE_SUCCESS)
                {
                    (pDecoderInfomation->decInfo).InitObtainedInfo = 1;
                }
                PendInstance(handle->coreIdx,NULL);
            }
            UnlockCore(handle->coreIdx);
        }
    }
    return RVar1;
}

RetType VPU_DecIssueSeqInit(DecHandle handle)
{
    RetType RVar1;
    CodecInst *pCVar2;
    uint32 coreIdx;

    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        LockCore(handle->coreIdx);
        coreIdx = handle->coreIdx;
        pCVar2 = GetPendedInstance(coreIdx);
        if (pCVar2 != NULL)
        {
            UnlockCore(handle->coreIdx);
            return RETCODE_FRAME_NOT_COMPLETE;
        }
        RVar1 = ProductVpuDecInitSeq(handle);
        if (RVar1 == RETCODE_SUCCESS)
        {
            PendInstance(handle->coreIdx,handle);
        }
        if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
        {
            PendInstance(handle->coreIdx,NULL);
            UnlockCore(handle->coreIdx);
        }
    }
    return RVar1;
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
    int fbsForWtlNum = 0;

    if (handle->CodecInfo->decInfo.wtlEnFlag == 1)
        fbsForWtlNum = num;

    return DecRegisterFrameBuffer(handle, bufArray, num, fbsForWtlNum, stride, height, mapType);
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
    DecInfo *pDecInfo;
    PhyAddr wrPtr;
    PhyAddr rdPtr;
    PhyAddr newPtr;
    uint32 running;
    RetType ret;

    ret = DecCheckInstanceEffective(handle);
    if (ret != RETCODE_SUCCESS)
        return ret;
    if (handle == NULL)
        return RETCODE_INVALID_HANDLE;
    pDecInfo = &handle->CodecInfo->decInfo;
    wrPtr = pDecInfo->streamWriteAddr;
    if (g_VpuCoreAttributes[handle->coreIdx].supportCommandQueue == 1)
        running = 0;
    else
        running = (handle == GetPendedInstance(handle->coreIdx));
    if (size > 0)
    {
        if (running)
            rdPtr = codec3_read_register(handle->coreIdx, pDecInfo->streamReadAddrReg);
        else
            rdPtr = pDecInfo->streamReadAddr;
        newPtr = wrPtr + size;
        if (wrPtr < rdPtr && rdPtr <= newPtr)
            return 3;
        if (pDecInfo->openInfo.bitstreamMode != 2)
        {
            if (newPtr > pDecInfo->endOfStreamBufAddr)
                newPtr += pDecInfo->startOfStreamBufAddr - pDecInfo->endOfStreamBufAddr;
            else if (newPtr == pDecInfo->endOfStreamBufAddr)
                newPtr = pDecInfo->startOfStreamBufAddr;
        }
        pDecInfo->streamWriteAddr = newPtr;
        pDecInfo->streamReadAddr = rdPtr;
        if (running)
            codec3_write_register(handle->coreIdx, pDecInfo->streamWriteAddrReg, newPtr);
    }
    if (!running)
        LockCore(handle->coreIdx);
    ret = ProductVpuDecSetBitstreamFlag(handle, running, size);
    if (!running)
        UnlockCore(handle->coreIdx);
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
    CodecInst *pCVar3;
    PhyAddr PVar4;
    TiledMapType TVar5;
    u32 uVar6;
    int iVar7;
    int iVar8;
    int iVar9;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar10;
    uint32 uVar11;
    u32 uVar12;
    u32 uVar13;
    uint32 uVar14;
    bool bVar15;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
    {
        return RVar1;
    }
    if (info == NULL)
    {
        return RETCODE_UNKNOW_PARAM;
    }
    uVar2 = handle->coreIdx;
    paVar10 = handle->CodecInfo;
    if (g_VpuCoreAttributes[uVar2].supportCommandQueue == 1)
    {
        LockCore(uVar2);
    }
    else
    {
        pCVar3 = GetPendedInstance(uVar2);
        if (handle != pCVar3)
        {
            PendInstance(handle->coreIdx,NULL);
            UnlockCore(handle->coreIdx);
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
    }
    __memzero(info,0x2b0);
    RVar1 = ProductVpuDecGetResult(handle,info);
    if (RVar1 != RETCODE_SUCCESS)
    {
        info->rdPtr = (paVar10->encInfo).frameBufPool[7].stride;
        info->wrPtr = (paVar10->encInfo).frameBufPool[7].mapType;
        PendInstance(handle->coreIdx,NULL);
        UnlockCore(handle->coreIdx);
        return RVar1;
    }
    uVar13 = info->indexFrameDecoded;
    uVar2 = info->decPicWidth;
    TVar5 = info->decPicHeight;
    if (uVar13 < 0x1f)
    {
        iVar9 = handle->codecMode;
        iVar7 = 0;
        if ((iVar9 == 0) || (iVar9 == 5))
        {
            uVar11 = (paVar10->encInfo).frameBufPool[0].nv21;
            uVar14 = (paVar10->encInfo).frameBufPool[0].endian;
            uVar2 = (paVar10->encInfo).frameBufPool[0].myIndex;
            TVar5 = (paVar10->encInfo).frameBufPool[0].mapType;
            if (iVar9 == 0)
            {
                iVar7 = (int)paVar10 + uVar13 * 0x2b0 + 0x25c0;
                *(int *)((int)paVar10 + uVar13 * 0x2b0 + 0x25f4) = info->decodedPOC;
            }
        }
        else
        {
            uVar11 = 0;
            uVar14 = 0;
        }
        iVar9 = handle->codecMode;
        bVar15 = iVar9 == 0x18;
        if (bVar15)
        {
            iVar7 = (info->avs2Info).decodedPOI;
            iVar9 = (int)paVar10 + uVar13 * 0x2b0 + 0x25c0;
        }
        if (bVar15)
        {
            *(int *)(iVar9 + 0x2c) = iVar7;
        }
        *(uint32 *)((int)paVar10 + uVar13 * 0x2b0 + 0x2520) = uVar11;
        (info->rcDecoded).left = uVar11;
        *(uint32 *)((int)paVar10 + uVar13 * 0x2b0 + 0x2528) = uVar2;
        (info->rcDecoded).right = uVar2;
        *(uint32 *)((int)paVar10 + uVar13 * 0x2b0 + 0x2524) = uVar14;
        (info->rcDecoded).top = uVar14;
        *(TiledMapType *)((int)paVar10 + uVar13 * 0x2b0 + 0x252c) = TVar5;
    }
    else
    {
        (info->rcDecoded).left = 0;
        (info->rcDecoded).right = uVar2;
        (info->rcDecoded).top = 0;
    }
    uVar12 = info->indexFrameDisplay;
    (info->rcDecoded).bottom = TVar5;
    if (uVar12 < 0x1f)
    {
        if (handle->codecMode == 1)
        {
            if (((paVar10->decInfo).rotatEnFlag == 0) || (((paVar10->decInfo).rotatAngle != 0x5a && ((paVar10->decInfo).rotatAngle != 0x10e))))
            {
                (info->rcDisplay).left = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2520);
                (info->rcDisplay).right = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2528);
                (info->rcDisplay).top = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2524);
                uVar2 = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x252c);
            }
            else
            {
                (info->rcDisplay).left = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2524);
                (info->rcDisplay).right = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x252c);
                (info->rcDisplay).top = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2520);
                uVar2 = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2528);
            }
            (info->rcDisplay).bottom = uVar2;
        }
        else
        {
            if ((paVar10->decInfo).rotatEnFlag == 0)
            {
                iVar7 = uVar12 * 0x2b0 + (int)paVar10;
                uVar2 = *(uint32 *)(iVar7 + 0x2520);
LAB_00066bc0:
                (info->rcDisplay).left = uVar2;
                (info->rcDisplay).right = *(uint32 *)(iVar7 + 0x2528);
                (info->rcDisplay).top = *(uint32 *)(iVar7 + 0x2524);
                uVar2 = *(uint32 *)(iVar7 + 0x252c);
LAB_00066bd0:
                (info->rcDisplay).bottom = uVar2;
            }
            else
            {
                iVar9 = (paVar10->decInfo).rotatAngle;
                if (iVar9 == 0xb4)
                {
                    (info->rcDisplay).left = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2520);
                    (info->rcDisplay).right = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2528);
                    iVar7 = info->decPicHeight;
                    (info->rcDisplay).top = iVar7 - *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x252c);
                    uVar2 = iVar7 - *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x2524);
                    goto LAB_00066bd0;
                }
                if (iVar9 == 0x10e)
                {
                    iVar7 = info->decPicHeight;
                    (info->rcDisplay).left = iVar7 - *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x252c);
                    (info->rcDisplay).right = iVar7 - *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x2524);
                    (info->rcDisplay).top = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2520);
                    uVar2 = *(uint32 *)((int)paVar10 + uVar12 * 0x2b0 + 0x2528);
                    goto LAB_00066bd0;
                }
                iVar7 = uVar12 * 0x2b0 + (int)paVar10;
                if (iVar9 != 0x5a)
                {
                    uVar2 = *(uint32 *)(iVar7 + 0x2520);
                    goto LAB_00066bc0;
                }
                (info->rcDisplay).left = *(uint32 *)(iVar7 + 0x2524);
                (info->rcDisplay).right = *(uint32 *)(iVar7 + 0x252c);
                iVar9 = info->decPicWidth;
                (info->rcDisplay).top = iVar9 - *(int *)(iVar7 + 0x2528);
                (info->rcDisplay).bottom = iVar9 - *(int *)(iVar7 + 0x2520);
            }
            if ((paVar10->decInfo).mirrorEnFlag != 0)
            {
                iVar9 = (paVar10->decInfo).rotatAngle;
                iVar7 = info->decPicHeight;
                if ((iVar9 == 0x5a) || (iVar9 == 0x10e))
                {
                    iVar8 = iVar7;
                    if ((iVar9 == 0x5a) || (iVar9 == 0x10e))
                    {
                        iVar7 = info->decPicWidth;
                    }
                }
                else
                {
                    iVar8 = info->decPicWidth;
                }
                if ((int)((paVar10->decInfo).mirrorDirectInfo << 0x1f) < 0)
                {
                    uVar2 = (info->rcDisplay).bottom;
                    (info->rcDisplay).bottom = iVar7 - (info->rcDisplay).top;
                    (info->rcDisplay).top = iVar7 - uVar2;
                }
                if ((int)((paVar10->decInfo).mirrorDirectInfo << 0x1e) < 0)
                {
                    uVar2 = (info->rcDisplay).left;
                    (info->rcDisplay).left = iVar8 - (info->rcDisplay).right;
                    (info->rcDisplay).right = iVar8 - uVar2;
                }
            }
            iVar7 = handle->codecMode;
            if (iVar7 == 2)
            {
                if (handle->productId - 2U < 6)
                {
LAB_00066c66:
                    info->displayPOC = *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x25f4);
                }
            }
            else if (iVar7 == 0x18)
            {
                (info->avs2Info).displayPOI = *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x25ec);
            }
            else if (iVar7 == 0) goto LAB_00066c66;
        }
        if (uVar12 != info->indexFrameDecoded)
        {
            info->dispPicWidth = *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x2530);
            iVar7 = *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x2534);
            goto LAB_00066ccc;
        }
    }
    else
    {
        (info->rcDisplay).left = 0;
        (info->rcDisplay).right = 0;
        (info->rcDisplay).top = 0;
        (info->rcDisplay).bottom = 0;
        if (((((paVar10->decInfo).rotatEnFlag == 0) && ((paVar10->decInfo).mirrorEnFlag == 0)) && ((paVar10->decInfo).tiled2LineEnFlag == 0)) && ((paVar10->decInfo).deringEnFlag == 0))
        {
            info->dispPicWidth = 0;
            iVar7 = 0;
            goto LAB_00066ccc;
        }
    }
    info->dispPicWidth = info->decPicWidth;
    iVar7 = info->decPicHeight;
LAB_00066ccc:
    info->dispPicHeight = iVar7;
    if (((handle->codecMode == 1) && (uVar12 != 0xfffffffd)) && ((paVar10->decInfo).DisplayValofVc1Bframe == 0))
    {
        if (info->picType == 2)
        {
            info->indexFrameDisplay = -3;
        }
        else
        {
            (paVar10->decInfo).DisplayValofVc1Bframe = 1;
        }
    }
    PVar4 = ProductVpuDecGetRdPtr(handle);
    uVar6 = (paVar10->encInfo).frameBufPool[8].bufY;
    (paVar10->encInfo).frameBufPool[7].stride = PVar4;
    uVar6 = codec3_read_register(handle->coreIdx,uVar6);
    (paVar10->encInfo).frameBufPool[7].size = uVar6;
    iVar7 = (paVar10->encInfo).frameBufPool[7].stride;
    if (handle->codecMode == 0x16)
    {
        (paVar10->encInfo).frameBufPool[7].size = uVar6 & 0xffff;
    }
    (paVar10->decInfo).posFrameEnd = iVar7;
    iVar9 = (paVar10->decInfo).posFrameStart;
    if (iVar7 < iVar9)
    {
        iVar7 = ((paVar10->encInfo).mapCfg.xy2axiChrMap[0x1f] + iVar7) - iVar9;
    }
    else
    {
        iVar7 = iVar7 - iVar9;
    }
    info->consumedByte = iVar7;
    if ((((paVar10->decInfo).deringEnFlag == 0) && ((paVar10->decInfo).mirrorEnFlag == 0)) && (((paVar10->decInfo).rotatEnFlag == 0 && ((paVar10->decInfo).tiled2LineEnFlag == 0))))
    {
        bVar15 = false;
        if (handle->codecMode == 0x20)
        {
            bVar15 = (paVar10->encInfo).frameBufPool[3].width == 1;
        }
        if ((paVar10->encInfo).streamReadAddr == 1)
        {
            iVar7 = (paVar10->decInfo).fbsForDecNum;
            if (bVar15)
            {
                iVar7 = iVar7 << 1;
            }
        }
        else
        {
            iVar7 = 0;
        }
        iVar8 = (paVar10->decInfo).fbsForDecNum;
        iVar9 = (paVar10->decInfo).fbsForWtlNum;
        if ((iVar9 < iVar8) && (iVar9 = iVar8, bVar15))
        {
            iVar9 = iVar8 << 1;
        }
        iVar8 = info->indexFrameDisplay;
        if ((-1 < iVar8) && (iVar8 < iVar9))
        {
            memcpy(&info->dispFrame,(void *)((int)paVar10 + (iVar7 + iVar8) * 0x54 + 0x304),0x54);
        }
    }
    else
    {
        memcpy(&info->dispFrame,&(paVar10->decInfo).rotatorOutBuffer,0x54);
        (info->dispFrame).stride = (paVar10->decInfo).StrideForRotat;
    }
    info->rdPtr = (paVar10->encInfo).frameBufPool[7].stride;
    info->wrPtr = (paVar10->encInfo).frameBufPool[7].mapType;
    info->frmDisplay = (paVar10->encInfo).frameBufPool[7].size;
    info->sequenceNo = (paVar10->encInfo).frameBufPool[3].stride;
    if (uVar13 < 0x1f)
    {
        memcpy((void *)((int)paVar10 + uVar13 * 0x2b0 + 0x24c0),info,0x2b0);
    }
    if (uVar12 < 0x1f)
    {
        info->numOfTotMBsInDisplay = *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x24e4);
        info->numOfErrMBsInDisplay = *(int *)((int)paVar10 + uVar12 * 0x2b0 + 0x24e0);
        (info->dispFrame).sequenceNo = info->sequenceNo;
    }
    else
    {
        info->numOfTotMBsInDisplay = 0;
        info->numOfErrMBsInDisplay = 0;
    }
    if (info->sequenceChanged != 0)
    {
        if (1 < (u32)handle->productId)
        {
            memcpy(&(paVar10->encInfo).frameBufPool[0].bufYBot,&(paVar10->encInfo).frameBufPool[3].format, 0x134);
        }
        if (-1 < info->sequenceChanged << 0xe)
        {
            (paVar10->encInfo).frameBufPool[3].stride = (paVar10->encInfo).frameBufPool[3].stride + 1;
        }
    }
    PendInstance(handle->coreIdx,NULL);
    UnlockCore(handle->coreIdx);
    return RETCODE_SUCCESS;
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
    uint32 coreIdx;
    int iVar2;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    bool bVar4;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
    {
        return RVar1;
    }
    paVar3 = handle->CodecInfo;
    coreIdx = handle->coreIdx;
    bVar4 = false;
    if (handle->codecMode == 0x20)
    {
        bVar4 = (paVar3->encInfo).frameBufPool[3].width == 1;
    }
    if ((paVar3->encInfo).streamReadAddr == 1)
    {
        iVar2 = (paVar3->decInfo).fbsForWtlNum;
    }
    else
    {
        iVar2 = (paVar3->decInfo).fbsForDecNum;
        if (bVar4)
        {
            iVar2 = iVar2 << 1;
        }
    }
    if ((-1 < idx) && (idx <= iVar2 + -1))
    {
        if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
        {
            LockCore(coreIdx);
            RVar1 = ProductClrDispFlag(handle,idx);
            UnlockCore(handle->coreIdx);
            return RVar1;
        }
        LockDispFlag(coreIdx);
        (paVar3->encInfo).frameBufPool[7].lumaBitDepth = 1 << (idx & 0xffU) | (paVar3->encInfo).frameBufPool[7].lumaBitDepth;
        UnlockDispFlag(handle->coreIdx);
        return RETCODE_SUCCESS;
    }
    return RETCODE_UNKNOW_PARAM;
}

RetType VPU_GiveCmdDec(DecHandle handle, CodecCommand cmd, void *args)
{
    RetType RVar1;
    uint32 uVar2;

    __typeof__(((CacheInfo *)0)->type1.chroma) aVar3;
    u32 uVar4;
    PhyAddr PVar5;
    unsigned long uVar6;
    u32 uVar7;
    unsigned long uVar8;
    int *piVar9;
    int *piVar10;
    int iVar11;
    vpuBuffer_t *pvVar12;
    int iVar13;
    u32 uVar14;
    int iVar15;
    unsigned long uVar16;
    PhyAddr PVar17;
    char *bufname;
    int iVar18;
    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar19;
    int iVar20;
    u32 uVar21;
    int iVar22;
    void *pvVar23;
    int iVar24;
    RVar1 = DecCheckInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
    {
        return RVar1;
    }
    paVar19 = handle->CodecInfo;
    switch(cmd)
    {
        case ROTATION_ENABLE:
        if ((paVar19->decInfo).StrideForRotat == 0)
        {
            return RETCODE_ROTATOR_NO_STRIDE;
        }
        (paVar19->decInfo).rotatEnFlag = 1;
        return RETCODE_SUCCESS;
        case ROTATION_DISABLE:
        (paVar19->decInfo).rotatEnFlag = 0;
        return RETCODE_SUCCESS;
        case MIRRORING_ENABLE:
        if ((paVar19->decInfo).StrideForRotat == 0)
        {
            return RETCODE_ROTATOR_NO_STRIDE;
        }
        (paVar19->decInfo).mirrorEnFlag = 1;
        return RETCODE_SUCCESS;
        case MIRRORING_DISABLE:
        (paVar19->decInfo).mirrorEnFlag = 0;
        return RETCODE_SUCCESS;
        case SET_MIRROR_DIRECTION:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        if (MIRDIR_HOR_VER < *(MirrorDirectType *)args)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        (paVar19->decInfo).mirrorDirectInfo = *(MirrorDirectType *)args;
        return RETCODE_SUCCESS;
        case SET_ROTATION_ANGLE:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        iVar11 = *(int *)args;
        if (((iVar11 != 0) && (iVar11 != 0x5a)) && ((iVar11 != 0xb4 && (iVar11 != 0x10e))))
        {
            return RETCODE_UNKNOW_PARAM;
        }
        iVar18 = (paVar19->decInfo).StrideForRotat;
        if (iVar18 != 0)
        {
            if ((iVar11 == 0x10e) || (iVar11 == 0x5a))
            {
                if (iVar18 < (paVar19->decInfo).InitParam.picHeight)
                {
                    return RETCODE_UNKNOW_PARAM;
                }
            }
            else if (iVar18 < (paVar19->decInfo).InitParam.picWidth)
            {
                return RETCODE_UNKNOW_PARAM;
            }
        }
        (paVar19->decInfo).rotatAngle = iVar11;
        return RETCODE_SUCCESS;
        case SET_ROTATOR_OUTPUT:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        memcpy(&(paVar19->decInfo).rotatorOutBuffer,args,0x54);
        (paVar19->decInfo).OutValForRotat = 1;
        return RETCODE_SUCCESS;
        case SET_ROTATOR_STRIDE:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        uVar21 = *(u32 *)args;
        if ((uVar21 & 7) != 0)
        {
            return RETCODE_USELESS_STRIDE;
        }
        if (uVar21 == 0)
        {
            return RETCODE_USELESS_STRIDE;
        }
        if (((paVar19->decInfo).rotatAngle == 0x5a) || ((paVar19->decInfo).rotatAngle == 0x10e))
        {
            if ((int)uVar21 < (paVar19->decInfo).InitParam.picHeight)
            {
                return RETCODE_USELESS_STRIDE;
            }
        }
        else if ((int)uVar21 < (paVar19->decInfo).InitParam.picWidth)
        {
            return RETCODE_USELESS_STRIDE;
        }
        (paVar19->decInfo).StrideForRotat = uVar21;
        return RETCODE_SUCCESS;
        case DEC_GET_SEQ_INFO:
        memcpy(args,&(paVar19->encInfo).frameBufPool[0].bufYBot,0x134);
        return RETCODE_SUCCESS;
        default:
        return RETCODE_UNKNOW_COMMAND;
        case DEC_SET_SEQ_CHANGE_MASK:
        if (5 < handle->productId - 2U)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        (paVar19->decInfo).seqChangeMask = *(int *)args;
        return RETCODE_SUCCESS;
        case DERING_ENABLE:
        if ((paVar19->decInfo).StrideForRotat == 0)
        {
            return RETCODE_ROTATOR_NO_STRIDE;
        }
        (paVar19->decInfo).deringEnFlag = 1;
        return RETCODE_SUCCESS;
        case DERING_DISABLE:
        (paVar19->decInfo).deringEnFlag = 0;
        return RETCODE_SUCCESS;
        case SET_SEC_AXI:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        iVar15 = handle->productId;
        iVar11 = *(int *)args;
        iVar18 = *(int *)((int)args + 4);
        iVar13 = *(int *)((int)args + 8);
        iVar24 = *(int *)((int)args + 0xc);
        iVar22 = *(int *)((int)args + 0x10);
        iVar20 = *(int *)((int)args + 0x14);
        if (((iVar15 != 2) && (iVar15 != 4)) && (1 < iVar15 - 6U))
        {
            (paVar19->decInfo).IMIBufferInfo.u.coda9.useBitEnable = iVar11;
            (paVar19->decInfo).IMIBufferInfo.u.coda9.useIpEnable = iVar18;
            (paVar19->decInfo).IMIBufferInfo.u.coda9.useDbkYEnable = iVar13;
            (paVar19->decInfo).IMIBufferInfo.u.coda9.useDbkCEnable = iVar24;
            (paVar19->decInfo).IMIBufferInfo.u.coda9.useOvlEnable = iVar22;
            (paVar19->decInfo).IMIBufferInfo.u.coda9.useBtpEnable = iVar20;
            return RETCODE_SUCCESS;
        }
        (paVar19->decInfo).IMIBufferInfo.u.coda9.useBitEnable = iVar18;
        (paVar19->decInfo).IMIBufferInfo.u.coda9.useIpEnable = iVar13;
        (paVar19->decInfo).IMIBufferInfo.u.coda9.useDbkYEnable = iVar11;
        return RETCODE_SUCCESS;
        case SET_DRAM_CONFIG:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        iVar11 = *(int *)((int)args + 4);
        iVar18 = *(int *)((int)args + 8);
        iVar13 = *(int *)((int)args + 0xc);
        (paVar19->decInfo).dramCfg.rasBit = *(int *)args;
        (paVar19->decInfo).dramCfg.casBit = iVar11;
        (paVar19->decInfo).dramCfg.bankBit = iVar18;
        (paVar19->decInfo).dramCfg.busBit = iVar13;
        iVar11 = *(int *)((int)args + 0x14);
        (paVar19->decInfo).dramCfg.tx16y = *(int *)((int)args + 0x10);
        (paVar19->decInfo).dramCfg.tx16c = iVar11;
        return RETCODE_SUCCESS;
        case GET_DRAM_CONFIG:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        iVar11 = (paVar19->decInfo).dramCfg.casBit;
        iVar18 = (paVar19->decInfo).dramCfg.bankBit;
        iVar13 = (paVar19->decInfo).dramCfg.busBit;
        *(int *)args = (paVar19->decInfo).dramCfg.rasBit;
        *(int *)((int)args + 4) = iVar11;
        *(int *)((int)args + 8) = iVar18;
        *(int *)((int)args + 0xc) = iVar13;
        iVar11 = (paVar19->decInfo).dramCfg.tx16c;
        *(int *)((int)args + 0x10) = (paVar19->decInfo).dramCfg.tx16y;
        *(int *)((int)args + 0x14) = iVar11;
        return RETCODE_SUCCESS;
        case REP_USERDATA_ENABLE:
        if ((paVar19->decInfo).userDataBufAddr == 0)
        {
            return RETCODE_NO_USERDATA_BUF;
        }
        if ((paVar19->decInfo).userDataBufferSize == 0)
        {
            return RETCODE_NO_USERDATA_BUF;
        }
        uVar21 = handle->productId - 2;
        if ((uVar21 < 6) && ((1 << (uVar21 & 0xff) & 0x3dU) != 0))
        {
            if (args == NULL)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            (paVar19->decInfo).userDataEnFlag = *(uint32 *)args;
            return RETCODE_SUCCESS;
        }
        if (ven_log_filters[0xc].log_level < 3)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        CamOsPrintf("[ven-i][%s] %s(ENABLE_REP_DATA) invalid productId(%d)\n", ven_log_filters[0xc].tag_str,__FUNCTION__,handle->productId);
        return RETCODE_UNKNOW_PARAM;
        case REP_USERDATA_DISABLE:
        (paVar19->decInfo).userDataEnFlag = 0;
        return RETCODE_SUCCESS;
        case SET_ADDR_REP_USERDATA:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        uVar21 = *(u32 *)args;
        if ((uVar21 & 7) != 0)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        if (uVar21 == 0)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        (paVar19->decInfo).userDataBufAddr = uVar21;
        return RETCODE_SUCCESS;
        case SET_VIRT_ADDR_REP_USERDATA:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        if ((paVar19->decInfo).userDataBufAddr == 0)
        {
            return RETCODE_NO_USERDATA_BUF;
        }
        uVar2 = (paVar19->decInfo).userDataBufferSize;
        if (uVar2 == 0)
        {
            return RETCODE_NO_USERDATA_BUF;
        }
        uVar6 = *(unsigned long *)args;
        if (uVar6 != 0)
        {
            (paVar19->decInfo).vpuBufferUserData.phys_addr = (paVar19->decInfo).userDataBufAddr;
            (paVar19->decInfo).vpuBufferUserData.size = uVar2;
            (paVar19->decInfo).vpuBufferUserData.virt_addr = uVar6;
            iVar11 = codec3_attach_dma_memory(handle->coreIdx,&(paVar19->decInfo).vpuBufferUserData);
            if (iVar11 == 0)
            {
                return RETCODE_SUCCESS;
            }
            return RETCODE_INSUFFICIENT_RESOURCE;
        }
        return RETCODE_UNKNOW_PARAM;
        case SET_SIZE_REP_USERDATA:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        (paVar19->decInfo).userDataBufferSize = *(int *)args;
        return RETCODE_SUCCESS;
        case SET_USERDATA_REPORT_MODE:
        if (1 < *(u32 *)args)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        (paVar19->decInfo).userDataOutMode = *(u32 *)args;
        return RETCODE_SUCCESS;
        case SET_CACHE_CONFIG:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        aVar3 = *(__typeof__(((CacheInfo *)0)->type1.chroma) *)((int)args + 4);
        uVar4 = *(u32 *)((int)args + 8);
        uVar21 = *(u32 *)((int)args + 0xc);
        (paVar19->decInfo).cacheInfo.type1.luma = *(__typeof__(((CacheInfo *)0)->type1.luma) *)args;
        (paVar19->decInfo).cacheInfo.type1.chroma = aVar3;
        *(u32 *)&(*((u8 *)&(paVar19->decInfo).cacheInfo.type1 + 0x8)) = uVar4;
        (paVar19->decInfo).cacheInfo.type2.CacheMode = uVar21;
        return RETCODE_SUCCESS;
        case GET_TILEDMAP_CONFIG:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        if ((paVar19->decInfo).stride == 0)
        {
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
        memcpy(args,&(paVar19->decInfo).mapCfg,0x264);
        return RETCODE_SUCCESS;
        case SET_LOW_DELAY_CONFIG:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        if (handle->productId != 0)
        {
            return RETCODE_NOT_SUPPORTED_FEATURE;
        }
        if (*(int *)args != 0)
        {
            if (handle->codecMode != 0)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            if ((paVar19->decInfo).rotatEnFlag != 0)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            if ((paVar19->decInfo).mirrorEnFlag != 0)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            if ((paVar19->decInfo).tiled2LineEnFlag != 0)
            {
                return RETCODE_UNKNOW_PARAM;
            }
            if ((paVar19->decInfo).deringEnFlag != 0)
            {
                return RETCODE_UNKNOW_PARAM;
            }
        }
        (paVar19->decInfo).lowDelayParam.lowDelayEn = *(int *)args;
        (paVar19->decInfo).lowDelayParam.numRows = *(int *)((int)args + 4);
        return RETCODE_SUCCESS;
        case DEC_FRAME_DELAY_SET:
        (paVar19->decInfo).frameDelay = *(int *)args;
        return RETCODE_SUCCESS;
        case DEC_SET_WTL_FRAME_FORMAT:
        (paVar19->decInfo).wtlFormat = *(FormatFrmBuffer *)args;
        return RETCODE_SUCCESS;
        case DEC_GET_FIELD_PIC_TYPE:
        return RETCODE_FAILURE;
        case DEC_GET_DISPLAY_OUTPUT_INFO:
        memcpy(args,(void *)((int)paVar19 + *(int *)args * 0x2b0 + 0x24c0),0x2b0);
        return RETCODE_SUCCESS;
        case DEC_ENABLE_REORDER:
        (paVar19->decInfo).reorderEnable = 1;
        return RETCODE_SUCCESS;
        case DEC_DISABLE_REORDER:
        (paVar19->decInfo).reorderEnable = 0;
        return RETCODE_SUCCESS;
        case DEC_SET_AVC_ERROR_CONCEAL_MODE:
        if (handle->codecMode != 0)
        {
            return RETCODE_UNKNOW_COMMAND;
        }
        (paVar19->decInfo).avcErrorConcealMode = *(uint32 *)args;
        return RETCODE_SUCCESS;
        case DEC_FREE_FRAME_BUFFER:
        if ((paVar19->decInfo).vbSlice.size != 0)
        {
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar19->decInfo).vbSlice);
        }
        if (((paVar19->decInfo).vpuBufFrame.size != 0) && ((paVar19->decInfo).frmAllocateExt == 0))
        {
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar19->decInfo).vpuBufFrame);
        }
        pvVar12 = (vpuBuffer_t *)((paVar19->encInfo).mapCfg.xy2caMap + 0xb);
        do
        {
            if (pvVar12[0x3e].size != 0)
            {
                codec3_free_dma_memory(NULL,handle->coreIdx,pvVar12 + 0x3e);
            }
            if (pvVar12[0x7c].size != 0)
            {
                codec3_free_dma_memory(NULL,handle->coreIdx,pvVar12 + 0x7c);
            }
            if (pvVar12->size != 0)
            {
                codec3_free_dma_memory(NULL,handle->coreIdx,pvVar12);
            }
            pvVar12 = pvVar12 + 1;
        } while (pvVar12 != (paVar19->decInfo).vpuBufFbcYTbl);
        if (((paVar19->decInfo).vpuBufPPU.size != 0) && ((paVar19->decInfo).ppuAllocateExt == 0))
        {
            codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar19->decInfo).vpuBufPPU);
        }
        if ((paVar19->decInfo).wtlEnFlag == 0)
        {
            return RETCODE_SUCCESS;
        }
        if ((paVar19->encInfo).mapCfg.xy2caMap[3] == 0)
        {
            return RETCODE_SUCCESS;
        }
        codec3_free_dma_memory(NULL,handle->coreIdx,&(paVar19->decInfo).vpuBufWTL);
        return RETCODE_SUCCESS;
        case DEC_GET_FRAMEBUF_INFO:
        iVar11 = (paVar19->encInfo).mapCfg.xy2caMap[0];
        iVar18 = (paVar19->encInfo).mapCfg.xy2caMap[1];
        iVar13 = (paVar19->encInfo).mapCfg.xy2caMap[2];
        *(int *)args = (paVar19->encInfo).mapCfg.xy2axiConfig;
        *(int *)((int)args + 4) = iVar11;
        *(int *)((int)args + 8) = iVar18;
        *(int *)((int)args + 0xc) = iVar13;
        iVar11 = (paVar19->encInfo).mapCfg.xy2caMap[4];
        iVar18 = (paVar19->encInfo).mapCfg.xy2caMap[5];
        iVar13 = (paVar19->encInfo).mapCfg.xy2caMap[6];
        *(int *)((int)args + 0x10) = (paVar19->encInfo).mapCfg.xy2caMap[3];
        *(int *)((int)args + 0x14) = iVar11;
        *(int *)((int)args + 0x18) = iVar18;
        *(int *)((int)args + 0x1c) = iVar13;
        piVar9 = (paVar19->encInfo).mapCfg.xy2caMap + 0xb;
        pvVar23 = args;
        do
        {
            uVar4 = piVar9[0xf9];
            uVar7 = piVar9[0xfa];
            uVar14 = piVar9[0xfb];
            *(int *)((int)pvVar23 + 0x20) = piVar9[0xf8];
            *(u32 *)((int)pvVar23 + 0x24) = uVar4;
            *(u32 *)((int)pvVar23 + 0x28) = uVar7;
            *(u32 *)((int)pvVar23 + 0x2c) = uVar14;
            uVar4 = piVar9[0x1f1];
            uVar7 = piVar9[0x1f2];
            uVar14 = piVar9[499];
            *(int *)((int)pvVar23 + 0x400) = piVar9[0x1f0];
            *(u32 *)((int)pvVar23 + 0x404) = uVar4;
            *(u32 *)((int)pvVar23 + 0x408) = uVar7;
            *(u32 *)((int)pvVar23 + 0x40c) = uVar14;
            iVar11 = *piVar9;
            iVar18 = piVar9[1];
            iVar13 = piVar9[2];
            iVar15 = piVar9[3];
            piVar9 = piVar9 + 4;
            *(int *)((int)pvVar23 + 0x7e0) = iVar11;
            *(int *)((int)pvVar23 + 0x7e4) = iVar18;
            *(int *)((int)pvVar23 + 0x7e8) = iVar13;
            *(int *)((int)pvVar23 + 0x7ec) = iVar15;
            pvVar23 = (void *)((int)pvVar23 + 0x10);
        } while ((vpuBuffer_t *)piVar9 != (paVar19->decInfo).vpuBufFbcYTbl);
        iVar11 = 0;
        do
        {
            iVar18 = iVar11 + 0xbd0;
            iVar13 = iVar11 + 0x304;
            iVar11 = iVar11 + 0x54;
            memcpy((void *)((int)args + iVar18),(void *)((int)paVar19 + iVar13),0x54);
        } while (iVar11 != 0x1458);
        uVar6 = (paVar19->decInfo).vbTask.phys_addr;
        uVar8 = (paVar19->decInfo).vbTask.base;
        uVar16 = (paVar19->decInfo).vbTask.virt_addr;
        *(uint32 *)((int)args + 0xbc0) = (paVar19->decInfo).vbTask.size;
        *(unsigned long *)((int)args + 0xbc4) = uVar6;
        *(unsigned long *)((int)args + 0xbc8) = uVar8;
        *(unsigned long *)((int)args + 0xbcc) = uVar16;
        return RETCODE_SUCCESS;
        case DEC_RESET_FRAMEBUF_INFO:
        (paVar19->encInfo).mapCfg.xy2caMap[1] = 0;
        (paVar19->encInfo).mapCfg.xy2caMap[0] = 0;
        (paVar19->encInfo).mapCfg.xy2caMap[2] = 0;
        (paVar19->encInfo).mapCfg.xy2axiConfig = 0;
        (paVar19->encInfo).mapCfg.xy2caMap[5] = 0;
        (paVar19->encInfo).mapCfg.xy2caMap[4] = 0;
        (paVar19->encInfo).mapCfg.xy2caMap[6] = 0;
        (paVar19->encInfo).mapCfg.xy2caMap[3] = 0;
        piVar9 = (paVar19->encInfo).mapCfg.xy2caMap + 0xd;
        do
        {
            piVar9[0xf8] = 0;
            piVar10 = piVar9 + 4;
            piVar9[0xf7] = 0;
            piVar9[0xf9] = 0;
            piVar9[0xf6] = 0;
            piVar9[0x1f0] = 0;
            piVar9[0x1ef] = 0;
            piVar9[0x1f1] = 0;
            piVar9[0x1ee] = 0;
            *piVar9 = 0;
            piVar9[-1] = 0;
            piVar9[1] = 0;
            piVar9[-2] = 0;
            piVar9 = piVar10;
        } while ((unsigned long *)piVar10 != &(paVar19->decInfo).vpuBufFbcYTbl[0].base);
        (paVar19->encInfo).frameBufPool[7].size = 0;
        (paVar19->encInfo).frameBufPool[7].chromaBitDepth = 0;
        (paVar19->encInfo).frameBufPool[7].lumaBitDepth = 0;
        return RETCODE_SUCCESS;
        case ENABLE_DEC_THUMBNAIL_MODE:
        (paVar19->decInfo).thumbnailMode = 1;
        return RETCODE_SUCCESS;
        case DEC_SET_DISPLAY_FLAG:
        uVar2 = handle->coreIdx;
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        uVar21 = *(u32 *)args;
        if (g_VpuCoreAttributes[uVar2].supportCommandQueue != 1)
        {
            LockDispFlag(uVar2);
            (paVar19->encInfo).frameBufPool[7].chromaBitDepth = 1 << (uVar21 & 0xff) | (paVar19->encInfo).frameBufPool[7].chromaBitDepth;
            UnlockDispFlag(handle->coreIdx);
            return RETCODE_SUCCESS;
        }
        LockCore(uVar2);
        ProductSetDispFlag(handle,uVar21);
        UnlockCore(handle->coreIdx);
        return RETCODE_SUCCESS;
        case DEC_SET_TARGET_TEMPORAL_ID:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        if ((paVar19->decInfo).tempIdSelectMode != 0)
        {
            (paVar19->decInfo).relTargetLayerId = *(int32 *)args;
            return RETCODE_SUCCESS;
        }
        (paVar19->decInfo).targetSubLayerId = *(int32 *)args;
        return RETCODE_SUCCESS;
        case DEC_SET_BWB_CUR_FRAME_IDX:
        (paVar19->decInfo).chBwbFrmIndex = *(int *)args;
        return RETCODE_SUCCESS;
        case DEC_SET_FBC_CUR_FRAME_IDX:
        (paVar19->decInfo).chFbcFrmIndex = *(int *)args;
        return RETCODE_SUCCESS;
        case DEC_SET_INTER_RES_INFO_ON:
        (paVar19->decInfo).resChangeForInter = 1;
        return RETCODE_SUCCESS;
        case DEC_SET_INTER_RES_INFO_OFF:
        (paVar19->decInfo).resChangeForInter = 0;
        return RETCODE_SUCCESS;
        case DEC_FREE_FBC_TABLE_BUFFER:
        iVar11 = *(int *)args;
        if (*(int *)((int)paVar19 + iVar11 * 0x10 + 0x1b70) != 0)
        {
            codec3_free_dma_memory (NULL,handle->coreIdx,(vpuBuffer_t *)((int)paVar19 + (iVar11 + 0x1b7) * 0x10) );
            *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1b70) = 0;
        }
        if (*(int *)((int)paVar19 + iVar11 * 0x10 + 0x1f50) == 0)
        {
            return RETCODE_SUCCESS;
        }
        codec3_free_dma_memory (NULL,handle->coreIdx,(vpuBuffer_t *)((int)paVar19 + (iVar11 + 0x1f5) * 0x10));
        *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1f50) = 0;
        return RETCODE_SUCCESS;
        case DEC_FREE_MV_BUFFER:
        iVar11 = *(int *)args;
        if (*(int *)((int)paVar19 + iVar11 * 0x10 + 0x1790) == 0)
        {
            return RETCODE_SUCCESS;
        }
        codec3_free_dma_memory (NULL,handle->coreIdx,(vpuBuffer_t *)((int)paVar19 + (iVar11 + 0x179) * 0x10));
        *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1790) = 0;
        return RETCODE_SUCCESS;
        case DEC_ALLOC_FBC_Y_TABLE_BUFFER:
        iVar11 = *(int *)args;
        iVar18 = ((paVar19->encInfo).frameBufPool[0].bufCbBot + 0x3f & 0xffffffc0) * (((paVar19->encInfo).frameBufPool[0].bufYBot + 0x3f & 0xffffffc0) + 0xff & 0xffffff00);
        if (iVar18 < 0)
        {
            iVar18 = iVar18 + 0x1f;
        }
        *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1b74) = 0;
        pvVar12 = (vpuBuffer_t *)((int)paVar19 + (iVar11 + 0x1b7) * 0x10);
        *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1b70) = ((iVar18 >> 5) + 0xfffU & 0xfffff000) + 0x1000;
        bufname = "venc_fbcty";
        uVar6 = handle->coreIdx;
        break;
        case DEC_ALLOC_FBC_C_TABLE_BUFFER:
        iVar11 = *(int *)args;
        iVar18 = ((paVar19->encInfo).frameBufPool[0].bufCbBot + 0x3f & 0xffffffc0) * (((int)((paVar19->encInfo).frameBufPool[0].bufYBot + 0x3f & 0xffffffc0) >> 1) + 0xffU & 0xffffff00);
        if (iVar18 < 0)
        {
            iVar18 = iVar18 + 0x1f;
        }
        *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1f54) = 0;
        pvVar12 = (vpuBuffer_t *)((int)paVar19 + (iVar11 + 0x1f5) * 0x10);
        *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1f50) = ((iVar18 >> 5) + 0xfffU & 0xfffff000) + 0x1000;
        bufname = "venc_fbctc";
        uVar6 = handle->coreIdx;
        break;
        case DEC_ALLOC_MV_BUFFER:
        PVar17 = (paVar19->encInfo).frameBufPool[0].bufYBot;
        PVar5 = (paVar19->encInfo).frameBufPool[0].bufCbBot;
        iVar11 = *(int *)args;
        *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1794) = 0;
        pvVar12 = (vpuBuffer_t *)((int)paVar19 + (iVar11 + 0x179) * 0x10);
        *(u32 *)((int)paVar19 + iVar11 * 0x10 + 0x1790) = (((int)((PVar5 + 0x3f & 0xffffffc0) * (PVar17 + 0x3f & 0xffffffc0)) >> 2) + 0xfffU & 0xfffff000) + 0x1000;
        bufname = "venc_mv";
        uVar6 = handle->coreIdx;
        break;
        case DEC_SET_TEMPORAL_ID_MODE:
        if (args == NULL)
        {
            return RETCODE_UNKNOW_PARAM;
        }
        (paVar19->decInfo).tempIdSelectMode = *(int32 *)args;
        return RETCODE_SUCCESS;
        case ENABLE_LOGGING:
        handle->logEnFlag = 1;
        return RETCODE_SUCCESS;
        case DISABLE_LOGGING:
        handle->logEnFlag = 0;
        return RETCODE_SUCCESS;
        case DEC_GET_QUEUE_STATUS:
        *(int32 *)args = (paVar19->decInfo).instanceQueueCount;
        *(int32 *)((int)args + 4) = (paVar19->decInfo).reportQueueCount;
        return RETCODE_SUCCESS;
        case GET_BANDWIDTH_REPORT:
        RVar1 = ProductVpuGetBandwidth(handle,args);
        return RVar1;
        case SET_CYCLE_PER_TICK:
        (paVar19->decInfo).cyclePerTick = *(uint32 *)args;
        return RETCODE_SUCCESS;
        case GET_DEBUG_INFORM:
        RVar1 = ProductVpuGetDebugInfo(handle,args);
        return RVar1;
    }
    iVar11 = codec3_allocate_dma_memory(NULL,uVar6,pvVar12,bufname);
    if (-1 < iVar11)
    {
        return RETCODE_SUCCESS;
    }
    return RETCODE_INSUFFICIENT_RESOURCE;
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
    RetType RVar1;
    CodecInst *local_14;

    local_14 = NULL;
    LockCore(0);
    RVar1 = GetInstOfCodec(0,&local_14);
    if ((RVar1 == RETCODE_SUCCESS) && (local_14->instIndex < 0x10))
    {
        *(char *)((int)pWrapperCtx + 0x4ad) = (char)local_14->instIndex;
        *(CodecInst **)pWrapperCtx = local_14;
        UnlockCore(0);
        return RETCODE_SUCCESS;
    }
    UnlockCore(0);
    return RETCODE_FAILURE;
}

RetType Vpu_ReleaseCodecInstance(void *pWrapperCtx)
{
    FreeCodecInstance(*(CodecInst **)pWrapperCtx);
    return RETCODE_SUCCESS;
}

RetType VPU_EncOpen(void *pWrapperCtx)
{
    RetType RVar1;
    int32 iVar2;
    EncOpenInfo *pOpenInfo;
    CodecInst *pCodec;
    vpuBuffer_t secAxiBuf;

    pOpenInfo = *(EncOpenInfo **)((int)pWrapperCtx + 8);
    RVar1 = ProductCheckEncOpenParam(pOpenInfo);
    if (RVar1 == RETCODE_SUCCESS)
    {
        LockCore(pOpenInfo->coreIdx);
        iVar2 = VPU_IsInit(pOpenInfo->coreIdx);
        if (iVar2 == 0)
        {
            UnlockCore(pOpenInfo->coreIdx);
            RVar1 = RETCODE_NOT_INITIALIZED;
        }
        else
        {
            pCodec = *(CodecInst **)pWrapperCtx;
            if (pCodec == NULL)
            {
                UnlockCore(pOpenInfo->coreIdx);
                RVar1 = RETCODE_FAILURE;
            }
            else
            {
                pCodec->isDecoder = 0;
                __memzero(&secAxiBuf,0x10);
                *(u32 *)((int)pWrapperCtx + 0x148) = 1;
                *(u32 *)((int)pWrapperCtx + 0x144) = 1;
                secAxiBuf.size = 0xb000;
                secAxiBuf.phys_addr = 0x15000;
                codec3_set_sram_memory(0,&secAxiBuf);
                RVar1 = ProductVpuEncBuildUpOpenParam(pWrapperCtx,pCodec,pOpenInfo);
                if ((RVar1 != RETCODE_SUCCESS) && (-1 < ven_log_filters[0xc].log_level))
                {
                    CamOsPrintf("[ven-e][%s] ProductVpuEncBuildUpOpenParam error ret:%d\n", ven_log_filters[0xc].tag_str,RVar1);
                }
                UnlockCore(pCodec->coreIdx);
            }
        }
    }
    return RVar1;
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

RetType VPU_EncRegisterFrameBuffer(void *pMhalHanle, EncHandle handle, FrameBuffer_t *bufArray, int num, int stride, int height, TiledMapType mapType)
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
    RetType RVar1;
    vpu_instance_pool_t *pvVar2;
    CodecInst *pCVar3;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    uint32 coreIdx;
    int iVar5;
    uint64 uVar6;
    RVar1 = CheckCodecInstanceEffective(handle);
    if (RVar1 == RETCODE_SUCCESS)
    {
        paVar4 = handle->CodecInfo;
        pvVar2 = codec3_get_instance_pool(handle->coreIdx);
        if (pvVar2 == NULL)
        {
            return RETCODE_INVALID_HANDLE;
        }
        if ((paVar4->encInfo).stride == 0)
        {
            RVar1 = RETCODE_WRONG_CALL_SEQUENCE;
        }
        else
        {
            RVar1 = CheckEncParam(handle,param);
            if (RVar1 == RETCODE_SUCCESS)
            {
                coreIdx = handle->coreIdx;
                LockCore(coreIdx);
                iVar5 = param->srcIdx;
                if (((paVar4->encInfo).openInfo)->enablePTS == 1)
                {
                    uVar6 = GetTimestamp(handle);
                }
                else
                {
                    uVar6 = param->pts;
                }
                *(uint64 *)((int)paVar4 + (iVar5 + 0x31d) * 8) = uVar6;
                pCVar3 = GetPendedInstance(handle->coreIdx);
                if (pCVar3 != NULL)
                {
                    UnlockCore(handle->coreIdx);
                    return RETCODE_FRAME_NOT_COMPLETE;
                }
                RVar1 = ProductVpuEncode(handle,param);
                if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
                {
                    PendInstance(handle->coreIdx,NULL);
                    UnlockCore(handle->coreIdx);
                }
                else
                {
                    PendInstance(handle->coreIdx,handle);
                }
                return RVar1;
            }
        }
    }
    return RVar1;
}

RetType VPU_EncGetOutputInfo(EncHandle handle, EncOutputInfo *info)
{
    RetType RVar1;
    uint32 coreIdx;
    CodecInst *pCVar2;
    u32 uVar3;
    u32 *puVar4;
    u32 uVar5;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar6;
    RVar1 = CheckCodecInstanceEffective(handle);
    if (RVar1 != RETCODE_SUCCESS)
    {
        return RVar1;
    }
    if (info == NULL)
    {
        return RETCODE_UNKNOW_PARAM;
    }
    coreIdx = handle->coreIdx;
    paVar6 = handle->CodecInfo;
    if (g_VpuCoreAttributes[coreIdx].supportCommandQueue == 1)
    {
        LockCore(coreIdx);
    }
    else
    {
        pCVar2 = GetPendedInstance(coreIdx);
        if (handle != pCVar2)
        {
            PendInstance(handle->coreIdx,NULL);
            UnlockCore(handle->coreIdx);
            return RETCODE_WRONG_CALL_SEQUENCE;
        }
    }
    RVar1 = ProductVpuEncGetResult(handle,info);
    if (RVar1 == RETCODE_SUCCESS)
    {
        if ((info->encSrcIdx < 0) || (info->reconFrameIndex < 0)) goto LAB_0006847a;
        puVar4 = (u32 *)((int)paVar6 + (info->encSrcIdx + 0x31d) * 8);
        uVar3 = *puVar4;
        uVar5 = puVar4[1];
    }
    else
    {
        uVar3 = 0;
        uVar5 = 0;
    }
    *(u32 *)&info->pts = uVar3;
    *(u32 *)((int)&info->pts + 4) = uVar5;
LAB_0006847a:
    PendInstance(handle->coreIdx,NULL);
    UnlockCore(handle->coreIdx);
    return RVar1;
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
