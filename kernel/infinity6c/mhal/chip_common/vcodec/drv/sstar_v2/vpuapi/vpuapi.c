#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/fwVPU_if.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ios.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ops.h"
#include "../inc/drv_codec40_common.h"
#include "wave/wave5.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VPUAPI_RETURN_ERR(line)                          \
    do                                                   \
    {                                                    \
        VEN_ERR("[%s:%u] RETURN ERR\n", __func__, line); \
        return RETCODE_UNKNOW_PARAM;                     \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define VEN_INREG16(x)     (*(volatile unsigned short *)(x))
#define VEN_OUTREG16(x, y) (*(volatile unsigned short *)(x) = (y))

#define VPU_HW_SEM_LOCK_REG 0xFD240248

#define MAX_NUM_VPU_CORE       1
#define MAX_NUM_INSTANCE       64
#define VPU_BUSY_CHECK_TIMEOUT 10000
#define PRODUCT_ID_521         6

#define VPU_WRITE_ADDR(core, addr, data) \
    DrvVcodecVdiWriteRegister(core, addr, (data)-DrvVcodecVdiGetBaseAddr(core))
#define VPU_READ_ADDR(core, addr) (DrvVcodecVdiReadRegister(core, addr) + DrvVcodecVdiGetBaseAddr(core))

int32 DrvVcodecVpuApiIsInit(uint32 u32CoreIdx);

static const uint16 *g_pu16BitCode[MAX_NUM_VPU_CORE] = {NULL};

static int32 g_s32CodeSize[MAX_NUM_VPU_CORE] = {0};

uint32 g_u32VpuBusyTimeout = VPU_BUSY_CHECK_TIMEOUT;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VPUAPI;

static inline RetType _DrvVcodecVpuApiInitializeVpu(uint32 u32CoreIdx, const uint16 *pu16Code, uint32 u32Size)
{
    RetType eRet;
    uint32 u32Retry = VPU_BUSY_CHECK_TIMEOUT * 10;

    while (1)
    {
        VEN_OUTREG16(VPU_HW_SEM_LOCK_REG, VEN_INREG16(VPU_HW_SEM_LOCK_REG) | 0x1);
        if (VEN_INREG16(VPU_HW_SEM_LOCK_REG) & 0x1)
            break;
        if (--u32Retry == 0)
        {
            VEN_ERR("wait hw semaphore timeout\n");
            return RETCODE_FAILURE;
        }
        CamOsUsDelay(100);
    }

    if (DrvVcodecVdiInit(u32CoreIdx) < 0)
    {
        eRet = RETCODE_FAILURE;
        goto _init_fail;
    }

    DrvVcodecVdiGetInstanceNum(u32CoreIdx);

    DrvVcodecVpuFuncInitInstPoolForCodec(u32CoreIdx);

    eRet = DrvVcodecWave5VpuReset(u32CoreIdx, SW_RESET_ON_BOOT);
    if (eRet != RETCODE_SUCCESS)
        goto _init_fail;

    eRet = DrvVcodecWave5VpuInit(u32CoreIdx, (void *)pu16Code, u32Size);
    if (eRet != RETCODE_SUCCESS)
        goto _init_fail;

    VEN_OUTREG16(VPU_HW_SEM_LOCK_REG, VEN_INREG16(VPU_HW_SEM_LOCK_REG) & ~0x1);

    return RETCODE_SUCCESS;

_init_fail:
    DrvVcodecVdiRelease(u32CoreIdx);
    VEN_OUTREG16(VPU_HW_SEM_LOCK_REG, VEN_INREG16(VPU_HW_SEM_LOCK_REG) & ~0x1);

    return eRet;
}

int32 DrvVcodecVpuApiIsInit(uint32 u32CoreIdx)
{
    int32 s32Pc;

    if (u32CoreIdx >= MAX_NUM_VPU_CORE)
        return -1;

    s32Pc = DrvVcodecWave5VpuIsInit(u32CoreIdx);

    return s32Pc;
}

int DrvVcodecVpuApiGetProductId(int s32CoreIdx)
{
    return PRODUCT_ID_521;
}

RetType DrvVcodecVpuApiInitWithBitcode(uint32 u32CoreIdx, const uint16 *pu16BitCode, uint32 u32Size)
{
    RetType eRet;

    if (u32CoreIdx >= MAX_NUM_VPU_CORE)
        VPUAPI_RETURN_ERR(395);

    if (pu16BitCode == NULL || u32Size == 0)
        VPUAPI_RETURN_ERR(399);

    g_pu16BitCode[u32CoreIdx] = NULL;
    g_s32CodeSize[u32CoreIdx] = 0;

    eRet = _DrvVcodecVpuApiInitializeVpu(u32CoreIdx, pu16BitCode, u32Size);

    return eRet;
}

RetType DrvVcodecVpuApiDeInit(uint32 u32CoreIdx)
{
    int32 s32Ret;

    if (u32CoreIdx >= MAX_NUM_VPU_CORE)
        VPUAPI_RETURN_ERR(415);

    if (DrvVcodecVpuFuncLockCore(u32CoreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;
    if (g_pu16BitCode[u32CoreIdx])
        VEN_MEM_FREE((void *)g_pu16BitCode[u32CoreIdx]);

    g_pu16BitCode[u32CoreIdx] = NULL;
    g_s32CodeSize[u32CoreIdx] = 0;
    DrvVcodecVpuFuncUnlockCore(u32CoreIdx, 1);

    s32Ret = DrvVcodecVdiRelease(u32CoreIdx);
    if (s32Ret != 0)
        return RETCODE_FAILURE;

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuApiSWReset(uint32 u32CoreIdx, ModeOfSWReset eResetMode)
{
    RetType eRet;

    if (DrvVcodecVpuFuncLockCore(u32CoreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;
    eRet = DrvVcodecWave5VpuReset(u32CoreIdx, eResetMode);
    DrvVcodecVpuFuncUnlockCore(u32CoreIdx, 1);

    return eRet;
}

RetType DrvVcodecVpuApiGetCodecInstance(uint32 u32CoreIdx, struct CodecInst **ppstInst)
{
    RetType eRet;

    if (DrvVcodecVpuFuncLockCore(u32CoreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;
    eRet = DrvVcodecVpuFuncGetInstOfCodec(u32CoreIdx, ppstInst);
    if (eRet != RETCODE_SUCCESS || (*ppstInst)->instIndex >= MAX_NUM_INSTANCE)
    {
        DrvVcodecVpuFuncUnlockCore(u32CoreIdx, 1);
        return RETCODE_FAILURE;
    }
    DrvVcodecVpuFuncUnlockCore(u32CoreIdx, 1);

    eRet = DrvVcodecVpuFuncAllocateCodecInfo(*ppstInst);
    if (eRet != RETCODE_SUCCESS)
    {
        DrvVcodecVpuFuncFreeCodecInstance(*ppstInst);
        *ppstInst = NULL;
    }

    return eRet;
}

RetType DrvVcodecVpuApiReleaseCodecInstance(struct CodecInst *pstInst)
{
    DrvVcodecVpuFuncFreeCodecInstance(pstInst);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuApiEncOpen(void *pWrapperCtx, uint32 u32InternalCodec3DevId)
{
    MhalVencCtx *pstMhalVencCtx = (MhalVencCtx *)pWrapperCtx;
    EncOpenInfo *pstEncOpenInfo = pstMhalVencCtx->pOpenInfo;
    CodecInst *pstInst;
    RetType eRet;

    eRet = DrvVcodecProductCheckEncOpenParam(pstEncOpenInfo);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    if (DrvVcodecVpuFuncLockCore(pstEncOpenInfo->coreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;

    if (DrvVcodecVpuApiIsInit(pstEncOpenInfo->coreIdx) == 0)
    {
        DrvVcodecVpuFuncUnlockCore(pstEncOpenInfo->coreIdx, 1);
        return RETCODE_NOT_INITIALIZED;
    }

    pstInst = pstMhalVencCtx->pHandle;
    if (pstInst == NULL)
    {
        DrvVcodecVpuFuncUnlockCore(pstEncOpenInfo->coreIdx, 1);
        return RETCODE_FAILURE;
    }

    pstInst->isDecoder = 0;

    eRet = DrvVcodecWave5VpuBuildUpEncParam(pstInst, pstEncOpenInfo);
    if (eRet != RETCODE_SUCCESS)
        VEN_ERR("ProductVpuEncBuildUpOpenParam error eRet:%d\n", eRet);

    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);

    return eRet;
}

RetType DrvVcodecVpuApiEncClose(void *pMhalHandle, EncHandle pstEncHandle)
{
    EncInfo *pstEncInfo;
    RetType eRet;
    CodecInst *pstInst;
    codec3_info_t *pstCodec3Info;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    pstInst = pstEncHandle;
    pstEncInfo = &pstInst->CodecInfo->encInfo;
    pstCodec3Info = DrvVcodecVdiGetDeviceInfo(pstInst->coreIdx);

    if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;

    if (!pstCodec3Info->bVencDevReset)
    {
        VPU_WRITE_ADDR(pstInst->coreIdx, pstEncInfo->streamWriteAddrReg, pstEncInfo->streamWriteAddr);
        VPU_WRITE_ADDR(pstInst->coreIdx, pstEncInfo->streamReadAddrReg, pstEncInfo->streamReadAddr);

        eRet = DrvVcodecWave5VpuEncFiniSeq(pstInst);
        if (eRet == RETCODE_VPU_STILL_RUNNING)
        {
            DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);
            return eRet;
        }

        pstEncInfo->streamWriteAddr = VPU_READ_ADDR(pstInst->coreIdx, pstEncInfo->streamWriteAddrReg);
    }

    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);

    return eRet;
}

RetType DrvVcodecVpuApiEncRegisterFrameBuffer(void *pMhalHandle, EncHandle pstEncHandle, FrameBuffer_t *parrstFrameBuff,
                                              int s32Num, int s32Stride, int s32Height, TiledMapType eMapType)
{
    CodecInst *pstInst;
    EncInfo *pstEncInfo;
    int32 i;
    RetType eRet;
    EncOpenInfo *pstEncOpenInfo;
    FrameBuffer_t *pstBuffPool;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    pstInst = pstEncHandle;
    pstEncInfo = &pstInst->CodecInfo->encInfo;

    if (pstEncInfo->stride)
        return RETCODE_CALLED_BEFORE;

    if (!pstEncInfo->initObtainedInfo)
        return RETCODE_WRONG_CALL_SEQUENCE;

    if (s32Num < pstEncInfo->stInitParam.minFrameBufferCount)
        return RETCODE_INSUFFICIENT_FRAME_BUFFERS;

    if (s32Stride == 0 || (s32Stride % 8 != 0) || s32Stride < 0)
        return RETCODE_USELESS_STRIDE;

    pstEncOpenInfo = pstEncInfo->openInfo;
    if (pstEncOpenInfo->bitstreamFormat == STD_HEVC)
    {
        if (s32Stride % 32 != 0)
            return RETCODE_USELESS_STRIDE;
    }

    if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;

    pstEncInfo->frmBuffersNum = s32Num;
    pstEncInfo->stride = s32Stride;
    pstEncInfo->mapType = eMapType;
    pstEncInfo->mapCfg.productId = pstInst->productId;
    pstBuffPool = pstEncInfo->frameBufPool;

    if (parrstFrameBuff)
    {
        for (i = 0; i < s32Num; i++)
            pstBuffPool[i] = parrstFrameBuff[i];

        if (pstEncOpenInfo->EncStdParam.waveParam.svcEnable == 1)
        {
            for (i = s32Num; i < s32Num * 2; i++)
                pstBuffPool[i] = parrstFrameBuff[i];
        }
    }

    if (pstEncInfo->frmAllocateExt == 0)
    {
        FrameBufferAllocInfo stFbAllocInfo;

        memset(&stFbAllocInfo, 0x00, sizeof(stFbAllocInfo));
        if (parrstFrameBuff)
        {
            if (parrstFrameBuff[0].bufCb == 0 && parrstFrameBuff[0].bufCr == 0)
                pstEncInfo->frmAllocateExt = 1;
        }

        stFbAllocInfo.format = pstEncOpenInfo->srcFormat;
        stFbAllocInfo.cbcrInterleave = pstEncOpenInfo->cbcrInterleave;
        stFbAllocInfo.mapType = eMapType;
        stFbAllocInfo.stride = s32Stride;
        stFbAllocInfo.height = s32Height;
        stFbAllocInfo.endian = pstEncOpenInfo->frameEndian;
        stFbAllocInfo.num = s32Num;
        eRet = DrvVcodecProductVpuAllocateFramebuffer(pstInst, pstEncInfo->frameBufPool, &pstEncInfo->vpuBufFrame, 0,
                                                      &stFbAllocInfo, FB_TYPE_CODEC);
        if (eRet != RETCODE_SUCCESS)
        {
            DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);
            return eRet;
        }
    }

    eRet = DrvVcodecProductVpuRegisterFramebuffer(pstInst);

    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);

    return eRet;
}

RetType DrvVcodecVpuApiBitstreamBufGet(EncHandle pstEncHandle, PhyAddr *pu64ReadPtr, PhyAddr *pu64WritePtr,
                                       uint32 *pu32Size, uint8 bGetFromDumpReg)
{
    CodecInst *pstInst;
    EncInfo *pstEncInfo;
    PhyAddr u64ReadPtr = 0;
    PhyAddr u64WritePtr = 0;
    uint32 u32Used;
    RetType eRet;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    if (pu64ReadPtr == NULL || pu64WritePtr == NULL || pu32Size == NULL)
        VPUAPI_RETURN_ERR(2335);

    pstInst = pstEncHandle;
    pstEncInfo = &pstInst->CodecInfo->encInfo;
    u64ReadPtr = pstEncInfo->streamReadAddr;

    if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 0) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;
    DrvVcodecProductVpuEncGetRdWrPtr(pstInst, &u64ReadPtr, &u64WritePtr, bGetFromDumpReg);
    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 0);

    if (pstEncInfo->lineBufIntEnFlag == 1 || pstEncInfo->ringBufEnFlag == 1)
    {
        if (u64WritePtr >= u64ReadPtr)
            u32Used = u64WritePtr - u64ReadPtr;
        else
            u32Used = (pstEncInfo->endOfStreamBufAddr - u64ReadPtr) + (u64WritePtr - pstEncInfo->startOfStreamBufAddr);
    }
    else
    {
        if (u64WritePtr >= u64ReadPtr)
            u32Used = u64WritePtr - u64ReadPtr;
        else
            VPUAPI_RETURN_ERR(2365);
    }

    *pu64ReadPtr = u64ReadPtr;
    *pu64WritePtr = u64WritePtr;
    *pu32Size = u32Used;

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuApiEncStartOneFrame(EncHandle pstEncHandle, EncParam *pstEncParam)
{
    CodecInst *pstInst;
    EncInfo *pstEncInfo;
    RetType eRet;
    vpu_instance_pool_t *pstInstPool;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    pstInst = pstEncHandle;
    pstEncInfo = &pstInst->CodecInfo->encInfo;
    pstInstPool = DrvVcodecVdiGetInstancePool(pstInst->coreIdx);
    if (!pstInstPool)
        return RETCODE_INVALID_HANDLE;

    if (pstEncInfo->stride == 0)
        return RETCODE_WRONG_CALL_SEQUENCE;

    eRet = DrvVcodecVpuFuncCheckEncParam(pstEncHandle, pstEncParam);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;
    eRet = DrvVcodecWave5VpuEncode(pstInst, pstEncParam);
    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);

    return eRet;
}

RetType DrvVcodecVpuApiEncGetOutputInfo(EncHandle pstEncHandle, EncOutputInfo *pstEncOutputInfo)
{
    CodecInst *pstInst;
    RetType eRet;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    if (pstEncOutputInfo == NULL)
        VPUAPI_RETURN_ERR(2433);

    pstInst = pstEncHandle;

    if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;
    eRet = DrvVcodecWave5VpuEncGetResult(pstInst, pstEncOutputInfo);
    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);

    return eRet;
}

RetType DrvVcodecVpuApiEncGiveCommand(EncHandle pstEncHandle, CodecCommand eCmd, void *pArgs)
{
    CodecInst *pstInst;
    EncInfo *pstEncInfo;
    RetType eRet;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    pstInst = pstEncHandle;
    pstEncInfo = &pstInst->CodecInfo->encInfo;

    switch (eCmd)
    {
        case SET_SEC_AXI:
        {
            SecAxiUse stSecAxiUse;

            if (pArgs == NULL)
                VPUAPI_RETURN_ERR(2470);

            stSecAxiUse = *(SecAxiUse *)pArgs;
            pstEncInfo->stImiBufferInfo.u.wave.useEncRdoEnable = stSecAxiUse.u.wave.useEncRdoEnable;
            pstEncInfo->stImiBufferInfo.u.wave.useEncLfEnable = stSecAxiUse.u.wave.useEncLfEnable;
        }
        break;
        case ENC_SET_SUB_FRAME_SYNC:
            if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
                return RETCODE_FAILURE;
            DrvVcodecWave5VpuEncGiveCommand(pstInst, eCmd, pArgs);
            DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);
            break;
        case ENC_SET_PARA_CHANGE:
        {
            EncOpenInfo *pstEncOpenInfo = (EncOpenInfo *)pArgs;

            if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
                return RETCODE_FAILURE;
            eRet = DrvVcodecWave5VpuEncParaChange(pstEncHandle, pstEncOpenInfo);
            DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);
        }
        break;
        case ENC_GET_QUEUE_STATUS:
        {
            QueueStatusInfo *pstQueueInfo = (QueueStatusInfo *)pArgs;

            pstQueueInfo->instanceQueueCount = pstEncInfo->instanceQueueCount;
            pstQueueInfo->totalQueueCount = pstEncInfo->reportQueueCount;
        }
        break;
        case ENC_WRPTR_SEL:
            pstEncInfo->encWrPtrSel = *(uint32 *)pArgs;
            break;
        case SET_CYCLE_PER_TICK:
            pstEncInfo->cyclePerTick = *(uint32 *)pArgs;
            break;
        default:
            return RETCODE_UNKNOW_COMMAND;
    }

    return eRet;
}

RetType DrvVcodecVpuApiEncIssueSeqInit(EncHandle pstEncHandle)
{
    CodecInst *pstInst;
    RetType eRet;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    pstInst = pstEncHandle;

    if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;
    eRet = DrvVcodecWave5VpuEncInitSeq(pstInst);
    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);

    return eRet;
}

RetType DrvVcodecVpuApiEncCompleteSeqInit(EncHandle pstEncHandle, EncInitInfo *pstEncInitInfo)
{
    CodecInst *pstInst;
    EncInfo *pstEncInfo;
    RetType eRet;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    if (pstEncInitInfo == NULL)
        VPUAPI_RETURN_ERR(2604);

    pstInst = pstEncHandle;
    pstEncInfo = &pstInst->CodecInfo->encInfo;

    if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;

    eRet = DrvVcodecWave5VpuEncGetSeqInfo(pstInst, pstEncInitInfo);
    if (eRet == RETCODE_SUCCESS)
        pstEncInfo->initObtainedInfo = 1;

    pstEncInfo->stInitParam = *pstEncInitInfo;

    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);

    return eRet;
}

RetType DrvVcodecVpuApiEncUpdateNewBitstreamBuffer(EncHandle pstEncHandle, PhyAddr u64StartAddr, int s32Size)
{
    CodecInst *pstInst;
    EncInfo *pstEncInfo;
    RetType eRet;

    eRet = DrvVcodecVpuFuncCheckCodecInstanceEffective(pstEncHandle);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    if (s32Size <= 0)
        VPUAPI_RETURN_ERR(2645);

    pstInst = pstEncHandle;
    pstEncInfo = &pstInst->CodecInfo->encInfo;

    if (DrvVcodecVpuFuncLockCore(pstInst->coreIdx, 1) != RETCODE_SUCCESS)
        return RETCODE_FAILURE;

    pstEncInfo->startOfStreamBufAddr = u64StartAddr;
    pstEncInfo->streamReadAddr = u64StartAddr;
    pstEncInfo->streamBufSize = s32Size;
    pstEncInfo->streamBufTobeReadStartAddr = u64StartAddr;
    pstEncInfo->streamBufTobeReadSize = s32Size;
    pstEncInfo->streamBufTobeReadEndAddr = u64StartAddr + s32Size;

    DrvVcodecWave5VpuEncUpdateBS(pstInst, 0);
    DrvVcodecVpuFuncUnlockCore(pstInst->coreIdx, 1);

    return eRet;
}
