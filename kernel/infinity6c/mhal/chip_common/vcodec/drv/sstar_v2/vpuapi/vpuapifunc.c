#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "product.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_RETURN_ERR(line, err)                              \
    do                                                         \
    {                                                          \
        VEN_ERR("[%s:%u] RETURN ERR\n", __func__, line);       \
        return err;                                            \
    } while (0)

#define VEN_MEM_CALLOC(ptr, size)      \
    do                                 \
    {                                  \
        g_s32VenMemAllcReleaseCnt++;   \
        ptr = CamOsMemCalloc(1, size); \
        if (ptr)                       \
            memset(ptr, 0, size);      \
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

#define MAX_NUM_INSTANCE 64
#define PRODUCT_ID_521   6
#define W_AVC_ENC        0x03

#define VPU_ALIGN16(_x) (((_x) + 0x0f) & ~0x0f)
#define VPU_ALIGN32(_x) (((_x) + 0x1f) & ~0x1f)
#define VPU_ALIGN64(_x) (((_x) + 0x3f) & ~0x3f)

RetType DrvVcodecVpuFuncCheckInstanceValidity(CodecInst *pstInst);
int32 DrvVcodecVpuFuncCalcStride(uint32 u32Width, uint32 u32Height, FormatFrmBuffer eFormat, uint32 u32CbCrInterleave,
                                 TiledMapType eMapType, uint32 bIsVP9);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_VPUFUN;

RetType DrvVcodecVpuFuncInitInstPoolForCodec(uint32 u32CoreIdx)
{
    int i;
    CodecInst *pstInst;
    vpu_instance_pool_t *pstVpuInstPool;

    pstVpuInstPool = (vpu_instance_pool_t *)DrvVcodecVdiGetInstancePool(u32CoreIdx);
    if (!pstVpuInstPool)
        return RETCODE_INSUFFICIENT_RESOURCE;

    if (pstVpuInstPool->s32InstancePoolInited == 0)
    {
        for (i = 0; i < MAX_NUM_INSTANCE; i++)
        {
            pstInst = (CodecInst *)pstVpuInstPool->codecInstPool[i];
            pstInst->inUse = 0;
            pstInst->instIndex = i;
        }
        pstVpuInstPool->s32InstancePoolInited = 1;
    }

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuFuncAllocateCodecInfo(CodecInst *pstInst)
{
    uint32 u32HandleSize = sizeof(EncInfo);

    VEN_MEM_CALLOC(pstInst->CodecInfo, u32HandleSize);
    if (pstInst->CodecInfo == NULL)
    {
        VEN_ERR("%s:%d handleSize=%u pstInst->CodecInfo is null.\n", __FUNCTION__, 57, u32HandleSize);
        return RETCODE_INSUFFICIENT_RESOURCE;
    }
    memset(pstInst->CodecInfo, 0x00, u32HandleSize);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuFuncGetInstOfCodec(uint32 u32CoreIdx, CodecInst **ppstInst)
{
    int i;
    CodecInst *pstInst = NULL;
    vpu_instance_pool_t *pstVpuInstPool;

    pstVpuInstPool = (vpu_instance_pool_t *)DrvVcodecVdiGetInstancePool(u32CoreIdx);
    if (!pstVpuInstPool)
        return RETCODE_INSUFFICIENT_RESOURCE;

    for (i = 0; i < MAX_NUM_INSTANCE; i++)
    {
        pstInst = (CodecInst *)pstVpuInstPool->codecInstPool[i];

        if (!pstInst)
            return RETCODE_FAILURE;

        if (!pstInst->inUse)
            break;
    }

    if (i == MAX_NUM_INSTANCE)
    {
        *ppstInst = NULL;
        return RETCODE_FAILURE;
    }

    pstInst->inUse = 1;
    pstInst->coreIdx = u32CoreIdx;
    pstInst->codecMode = -1;
    pstInst->codecModeAux = -1;
    pstInst->logEnFlag = 0;
    pstInst->isDecoder = 1;
    pstInst->productId = PRODUCT_ID_521;
    pstInst->CodecInfo = NULL;
    *ppstInst = pstInst;

    if (DrvVcodecVdiOpenInstance(pstInst->coreIdx, pstInst->instIndex) < 0)
    {
        pstInst->inUse = 0;
        return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

void DrvVcodecVpuFuncFreeCodecInstance(CodecInst *pstInst)
{
    pstInst->codecMode = -1;
    pstInst->codecModeAux = -1;
    DrvVcodecVdiCloseInstance(pstInst->coreIdx, pstInst->instIndex);
    VEN_MEM_FREE(pstInst->CodecInfo);
    pstInst->CodecInfo = NULL;
    pstInst->inUse = 0;
}

RetType DrvVcodecVpuFuncCheckInstanceValidity(CodecInst *pstInst)
{
    int i;
    vpu_instance_pool_t *pstVpuInstPool;

    pstVpuInstPool = (vpu_instance_pool_t *)DrvVcodecVdiGetInstancePool(pstInst->coreIdx);
    if (!pstVpuInstPool)
        return RETCODE_INSUFFICIENT_RESOURCE;

    for (i = 0; i < MAX_NUM_INSTANCE; i++)
    {
        if ((CodecInst *)pstVpuInstPool->codecInstPool[i] == pstInst)
            return RETCODE_SUCCESS;
    }

    return RETCODE_INVALID_HANDLE;
}

RetType DrvVcodecVpuFuncCheckCodecInstanceEffective(EncHandle pstEncHandle)
{
    CodecInst *pstInst;
    RetType eRet;

    if (pstEncHandle == NULL)
        return RETCODE_INVALID_HANDLE;

    pstInst = pstEncHandle;
    eRet = DrvVcodecVpuFuncCheckInstanceValidity(pstInst);
    if (eRet != RETCODE_SUCCESS)
        return RETCODE_INVALID_HANDLE;

    if (!pstInst->inUse)
        return RETCODE_INVALID_HANDLE;

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuFuncCheckEncParam(EncHandle pstEncHandle, EncParam *pstEncParam)
{
    if (pstEncParam == NULL)
        VEN_RETURN_ERR(184, RETCODE_UNKNOW_PARAM);

    if (pstEncParam->skipPicture == 0)
    {
        if (pstEncParam->sourceFrame == NULL)
            return RETCODE_INVALID_FRAME_BUFFER;

        if (pstEncParam->forceIPicture != 0 && pstEncParam->forceIPicture != 1)
            VEN_RETURN_ERR(195, RETCODE_UNKNOW_PARAM);
    }

    if (pstEncParam->picStreamBufferAddr % 16 || pstEncParam->picStreamBufferSize % 16
        || (pstEncParam->u8OutputEs && pstEncParam->picStreamBufferSize == 0))
        VEN_RETURN_ERR(202, RETCODE_UNKNOW_PARAM);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuFuncLockCore(uint32 u32CoreIdx, uint8 HwSemLockEnable)
{
    uint32 u32Retry = 100000;

    if (DrvVcodecVdiLock(u32CoreIdx) != 0)
        return RETCODE_FAILURE;

    if (HwSemLockEnable)
    {
        while (1)
        {
            VEN_OUTREG16(VPU_HW_SEM_LOCK_REG, VEN_INREG16(VPU_HW_SEM_LOCK_REG) | 0x1);
            if (VEN_INREG16(VPU_HW_SEM_LOCK_REG) & 0x1)
                break;
            if (--u32Retry == 0)
            {
                VEN_ERR("wait hw semaphore timeout\n");
                DrvVcodecVdiUnlock(u32CoreIdx);
                return RETCODE_FAILURE;
            }
            CamOsUsDelay(10);
        }
    }

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuFuncUnlockCore(uint32 u32CoreIdx, uint8 HwSemLockDisable)
{
    if (HwSemLockDisable)
        VEN_OUTREG16(VPU_HW_SEM_LOCK_REG, VEN_INREG16(VPU_HW_SEM_LOCK_REG) & ~0x1);

    DrvVcodecVdiUnlock(u32CoreIdx);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecVpuFuncUpdateFrameBufferAddr(TiledMapType eMapType, FrameBuffer_t *parrstFrameBuff,
                                              uint32 u32NumOfFrameBuffers, int32 s32ReserveBuf)
{
    uint32 i;
    uint32 u32FieldFrame = (uint32)(eMapType == LINEAR_FIELD_MAP);
    uint32 bCbCrInterleave = (uint32)(eMapType >= COMPRESSED_FRAME_MAP || parrstFrameBuff[0].cbcrInterleave == 1);
    uint32 bReuseFb = 0;
    uint32 u32SizeLuma;
    uint32 u32SizeChroma;

    for (i = 0; i < u32NumOfFrameBuffers; i++)
    {
        if (eMapType == LINEAR_FRAME_MAP || eMapType == LINEAR_FIELD_MAP)
        {
            u32SizeLuma = parrstFrameBuff[0].u32FrmBufLumaSize;
            u32SizeChroma = parrstFrameBuff[0].u32FrmBufChromaSize;
        }
        else
        {
            u32SizeLuma = DrvVcodecVpuFuncCalcLumaSize(NULL, 0, parrstFrameBuff[i].stride, parrstFrameBuff[i].height,
                                                       FORMAT_420, 0, eMapType, NULL);
            u32SizeChroma = DrvVcodecVpuFuncCalcChromaSize(NULL, 0, parrstFrameBuff[i].stride,
                                                           parrstFrameBuff[i].height, FORMAT_420, 0, eMapType, NULL);
        }

        bReuseFb = (parrstFrameBuff[i].bufY != 0 && parrstFrameBuff[i].bufCb != 0 && parrstFrameBuff[i].bufCr != 0);
        if (!bReuseFb)
        {
            if (parrstFrameBuff[i].bufY != 0 && parrstFrameBuff[i].bufCb == 0)
                parrstFrameBuff[i].bufCb = parrstFrameBuff[i].bufY + s32ReserveBuf + (u32SizeLuma >> u32FieldFrame);

            if (parrstFrameBuff[i].bufCr == 0 && !bCbCrInterleave && parrstFrameBuff[i].bufCb != 0)
                parrstFrameBuff[i].bufCr = parrstFrameBuff[i].bufCb + (u32SizeChroma >> u32FieldFrame);
        }
    }

    return RETCODE_SUCCESS;
}

int32 DrvVcodecVpuFuncConfigSecAXIWave(uint32 u32CoreIdx, int32 s32CodecMode, ImiBufferInfo *pstIMIBuff, uint32 u32Width,
                                       uint32 u32Height, uint32 u32Profile, uint32 u32LevelIdc, uint8 bCheck)
{
    vpuBuffer_t stVpuBuff;
    int s32Offset;
    uint32 u32LumaSize;
    uint32 u32ChromaSize;

    if (pstIMIBuff->eImiMode != E_CODEC3_IMI_MODE_STATIC)
        return 1;

    if (DrvVcodecVdiGetSramMemory(u32CoreIdx, &stVpuBuff) < 0)
        return 0;

    if (!stVpuBuff.size)
    {
        pstIMIBuff->bufSize = 0;
        pstIMIBuff->u.wave.useIpEnable = 0;
        pstIMIBuff->u.wave.useLfRowEnable = 0;
        pstIMIBuff->u.wave.useBitEnable = 0;
        pstIMIBuff->u.wave.useSclEnable = 0;
        pstIMIBuff->u.wave.useEncImdEnable = 0;
        pstIMIBuff->u.wave.useEncRdoEnable = 0;
        pstIMIBuff->u.wave.useEncLfEnable = 0;
        return 0;
    }

    if (bCheck)
    {
        pstIMIBuff->u.wave.useIpEnable = 0;
        pstIMIBuff->u.wave.useLfRowEnable = 0;
        pstIMIBuff->u.wave.useBitEnable = 0;
        pstIMIBuff->u.wave.useSclEnable = 0;
    }

    pstIMIBuff->bufBase = stVpuBuff.u64PhysAddr;
    s32Offset = 0;

    if (pstIMIBuff->u.wave.useEncLfEnable == 1)
    {
        pstIMIBuff->u.wave.bufLf = pstIMIBuff->bufBase + s32Offset;
        if (s32CodecMode == W_AVC_ENC)
        {
            u32LumaSize = VPU_ALIGN16(u32Width) * 4;
            u32ChromaSize = VPU_ALIGN16(u32Width) * 3;
        }
        else
        {
            u32LumaSize = VPU_ALIGN64(u32Width) * 5;
            u32ChromaSize = VPU_ALIGN64(u32Width) * 3;
        }
        s32Offset += u32LumaSize + u32ChromaSize;
        if (s32Offset > stVpuBuff.size)
        {
            pstIMIBuff->bufSize = 0;
            return 0;
        }
    }

    if (pstIMIBuff->u.wave.useEncRdoEnable == 1)
    {
        pstIMIBuff->u.wave.bufRdo = pstIMIBuff->bufBase + s32Offset;
        if (s32CodecMode == W_AVC_ENC)
            s32Offset += (VPU_ALIGN64(u32Width) >> 6) * 384;
        else
            s32Offset += (VPU_ALIGN64(u32Width) >> 6) * 288;
        if (s32Offset > stVpuBuff.size)
        {
            pstIMIBuff->bufSize = 0;
            return 0;
        }
    }

    pstIMIBuff->bufSize = s32Offset;

    return 1;
}

int32 DrvVcodecVpuFuncCalcStride(uint32 u32Width, uint32 u32Height, FormatFrmBuffer eFormat, uint32 u32CbCrInterleave,
                                 TiledMapType eMapType, uint32 bIsVP9)
{
    uint32 u32LumaStride = 0;

    if (eMapType == LINEAR_FRAME_MAP || eMapType == LINEAR_FIELD_MAP)
    {
        u32LumaStride = VPU_ALIGN32(u32Width);
    }
    else if (eMapType == COMPRESSED_FRAME_MAP)
    {
        u32LumaStride = VPU_ALIGN16(u32Width);
    }
    else
    {
        u32Width = (u32Width < u32Height) ? u32Height : u32Width;

        u32LumaStride = (u32Width > 4096) ? 8192
                        : (u32Width > 2048) ? 4096
                        : (u32Width > 1024) ? 2048
                        : (u32Width > 512) ? 1024
                                           : 512;
    }

    return u32LumaStride;
}

inline int32 DrvVcodecVpuFuncCalcLumaSize(CodecInst *pstInst, int32 s32ProductId, int32 s32Stride, int32 s32Height,
                                          FormatFrmBuffer eFormat, uint32 u32CbCrIntl, TiledMapType eMapType,
                                          DramCfg *pstDramCfg)
{
    int32 s32UnitSizeHorLuma, s32UnitSizeVerLuma, s32SizeDpbLuma;

    if (eMapType == LINEAR_FRAME_MAP || eMapType == LINEAR_FIELD_MAP || eMapType == COMPRESSED_FRAME_MAP)
    {
        s32SizeDpbLuma = s32Stride * s32Height;
    }
    else
    {
        s32UnitSizeHorLuma = s32Stride;
        s32UnitSizeVerLuma = (s32Height + 63) / 64 * 64;
        s32SizeDpbLuma = s32UnitSizeHorLuma * s32UnitSizeVerLuma;
    }

    return s32SizeDpbLuma;
}

inline int32 DrvVcodecVpuFuncCalcChromaSize(CodecInst *pstInst, int32 s32ProductId, int32 s32Stride, int32 s32Height,
                                            FormatFrmBuffer eFormat, uint32 u32CbCrIntl, TiledMapType eMapType,
                                            DramCfg *pstDramCfg)
{
    int32 s32ChromaSizeY, s32ChromaSizeX;
    int32 s32UnitSizeHorChroma, s32UnitSizeVerChroma;
    int32 s32SizeDpbChroma;

    if (eMapType == LINEAR_FRAME_MAP || eMapType == LINEAR_FIELD_MAP)
    {
        s32SizeDpbChroma = (s32Stride / 2) * (s32Height / 2);
    }
    else if (eMapType == COMPRESSED_FRAME_MAP)
    {
        s32SizeDpbChroma = VPU_ALIGN16(s32Stride / 2) * s32Height;
    }
    else
    {
        s32ChromaSizeY = s32Height / 2;
        s32ChromaSizeX = (u32CbCrIntl == 1) ? s32Stride : s32Stride / 2;

        s32UnitSizeHorChroma = (s32ChromaSizeX > 4096) ? 8192
                               : (s32ChromaSizeX > 2048) ? 4096
                               : (s32ChromaSizeX > 1024) ? 2048
                               : (s32ChromaSizeX > 512) ? 1024
                                                        : 512;
        s32UnitSizeVerChroma = (s32ChromaSizeY + 63) / 64 * 64;
        s32SizeDpbChroma = s32UnitSizeHorChroma * s32UnitSizeVerChroma / ((u32CbCrIntl == 1) ? 2 : 1);
    }

    return s32SizeDpbChroma;
}
