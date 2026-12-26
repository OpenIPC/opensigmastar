#include "inc/drv_jpe_ctx.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/ifado/jpe/inc/hal_jpe_ios.h"
#include "../../../hal/ifado/jpe/inc/hal_jpe_ops.h"
#include "cam_os_wrapper.h"
#include "inc/drv_jpe_dev.h"
#include "inc/drv_jpe_marker.h"
#include "inc/drv_jpe_rc.h"

#define JPE_MAX_ENC_TASK      2
#define JPE_BSP_RING_MAGIC    0x55AAAA55
#define JPE_BSP_RING_UNIT     16
#define JPE_BSP_RING_HW_ENTRY 0x30
#define JPE_ALIGN_16(x)       (((x) + 15) & ~15)

#define JPE_PARAMS_REENC_HEADER (JPE_PARAMS_RESOLUTION | JPE_PARAMS_RC | JPE_PARAMS_RST_INTERVAL | JPE_PARAMS_USER_DATA)

#define JPE_MEM_FLUSH(func, ptr, size) \
    do                                 \
    {                                  \
        if (func)                      \
        {                              \
            func(ptr, size);           \
        }                              \
        else                           \
        {                              \
            CamOsMemFlush(ptr, size);  \
        }                              \
    } while (0)

typedef enum
{
    E_QUERY_SIZE_TYPE_DUMPREG     = 0,
    E_QUERY_SIZE_TYPE_QTABLE      = 1,
    E_QUERY_SIZE_TYPE_ESRING_INFO = 2,
    E_QUERY_SIZE_TYPE_HEADER      = 3,
    E_QUERY_SIZE_TYPE_QNS         = 4,
    E_QUERY_SIZE_TYPE_MAX         = 5,
} JPE_QUERY_SIZE_TYPE_e;

static const u8 g_u8ZigZagIdx[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

u32 _DrvJpeCtxGetAlignSize(JPE_QUERY_SIZE_TYPE_e eType);

u32 _DrvJpeCtxGetAlignSize(JPE_QUERY_SIZE_TYPE_e eType)
{
    switch (eType)
    {
        case E_QUERY_SIZE_TYPE_DUMPREG:
            return 256;
        case E_QUERY_SIZE_TYPE_QTABLE:
            return 256;
        case E_QUERY_SIZE_TYPE_ESRING_INFO:
            return 256;
        case E_QUERY_SIZE_TYPE_HEADER:
            return 2048;
        case E_QUERY_SIZE_TYPE_QNS:
            return 0;
        default:
            VenLogW("GetAlignSize unknown type: %d\n", eType);
            return 0;
    }
}

static int _DrvJpeCtxSetEncTaskBuf(JpeCtx_t *pstJpeCtx, ST_JpeBuffer *pstBuffer)
{
    int       i;
    u32       u32Offset            = 0;
    const u32 u32DumpRegSize       = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_DUMPREG);
    const u32 u32QtableSize        = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_QTABLE);
    const u32 u32BspOutputRingSize = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_ESRING_INFO);
    const u32 u32HeaderSize        = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_HEADER);
    const u32 u32QnsTableSize      = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_QNS);

    if (pstBuffer->uBufSize == 0)
    {
        VenLogE("internal buffer size is 0 \n");
        return -1;
    }
    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
    {
        pstJpeCtx->tEncTaskQueue[i].stDumpRegBuf.pVirAddr = pstBuffer->pVirAddr + u32Offset;
        pstJpeCtx->tEncTaskQueue[i].stDumpRegBuf.uMiuAddr = pstBuffer->uMiuAddr + u32Offset;
        pstJpeCtx->tEncTaskQueue[i].stDumpRegBuf.uBufSize = u32DumpRegSize;
        u32Offset += u32DumpRegSize;

        pstJpeCtx->tEncTaskQueue[i].stQTableBuf.pVirAddr = pstBuffer->pVirAddr + u32Offset;
        pstJpeCtx->tEncTaskQueue[i].stQTableBuf.uMiuAddr = pstBuffer->uMiuAddr + u32Offset;
        pstJpeCtx->tEncTaskQueue[i].stQTableBuf.uBufSize = u32QtableSize;
        u32Offset += u32QtableSize;

        pstJpeCtx->tEncTaskQueue[i].stJpeHeaderBuffer.pVirAddr = pstBuffer->pVirAddr + u32Offset;
        pstJpeCtx->tEncTaskQueue[i].stJpeHeaderBuffer.uMiuAddr = pstBuffer->uMiuAddr + u32Offset;
        pstJpeCtx->tEncTaskQueue[i].stJpeHeaderBuffer.uBufSize = u32HeaderSize;
        u32Offset += u32HeaderSize;
    }

    pstJpeCtx->stBspOutputRing[0].stEntryBuffer.pVirAddr = pstBuffer->pVirAddr + u32Offset;
    pstJpeCtx->stBspOutputRing[0].stEntryBuffer.uMiuAddr = pstBuffer->uMiuAddr + u32Offset;
    pstJpeCtx->stBspOutputRing[0].stEntryBuffer.uBufSize = u32BspOutputRingSize;
    u32Offset += u32BspOutputRingSize;

    pstJpeCtx->stBspOutputRing[1].stEntryBuffer.pVirAddr = pstBuffer->pVirAddr + u32Offset;
    pstJpeCtx->stBspOutputRing[1].stEntryBuffer.uMiuAddr = pstBuffer->uMiuAddr + u32Offset;
    pstJpeCtx->stBspOutputRing[1].stEntryBuffer.uBufSize = u32BspOutputRingSize;
    u32Offset += u32BspOutputRingSize;

    pstJpeCtx->stJpeQnsBuffer.pVirAddr = pstBuffer->pVirAddr + u32Offset;
    pstJpeCtx->stJpeQnsBuffer.uMiuAddr = pstBuffer->uMiuAddr + u32Offset;
    pstJpeCtx->stJpeQnsBuffer.uBufSize = u32QnsTableSize;
    u32Offset += u32QnsTableSize;

    if (pstBuffer->uBufSize < u32Offset)
    {
        VenLogE("internal buffer isn't enough offset=0x%x buf size=0x%x\n", u32Offset, pstBuffer->uBufSize);
        return -1;
    }
    return 0;
}

static int _DrvJpeCtxSetRingEntry(ST_JpeBuffer *pstOutEsRingBuf, ST_BspOutputRing *pstBspOutputRing)
{
    ST_JpeBuffer *     pstEntryBuf = &pstBspOutputRing->stEntryBuffer;
    ST_BspRingHwEntry *pstBspRingEntry;

    if (pstEntryBuf->pVirAddr == NULL)
    {
        VenLogE("flush bsp ring entry vir addr == 0x%x\n", (u32)pstEntryBuf->pVirAddr);
        return -1;
    }
    pstBspRingEntry = pstEntryBuf->pVirAddr + JPE_BSP_RING_HW_ENTRY;

    pstBspOutputRing->u32MagicNum            = JPE_BSP_RING_MAGIC;
    pstBspOutputRing->u64BaseAddr            = pstOutEsRingBuf->uMiuAddr;
    pstBspOutputRing->u64EndAddr             = pstOutEsRingBuf->uMiuAddr + pstOutEsRingBuf->uBufSize;
    pstBspOutputRing->u32ReadOffset          = pstOutEsRingBuf->uBufSize - JPE_BSP_RING_UNIT;
    pstBspOutputRing->u32WriteOffset         = 0;
    pstBspOutputRing->u32RingBufSize         = pstOutEsRingBuf->uBufSize;
    pstBspOutputRing->pVirBaseAddr           = pstOutEsRingBuf->pVirAddr;
    pstBspOutputRing->pVirEndAddr            = pstOutEsRingBuf->pVirAddr + pstOutEsRingBuf->uBufSize;
    pstBspOutputRing->u32SizePendingReleased = 0;

    pstBspRingEntry->u32EndAddr  = (pstBspOutputRing->u64EndAddr - 1) >> 4;
    pstBspRingEntry->u32MagicNum = pstBspOutputRing->u32MagicNum;
    pstBspRingEntry->u32ReadPtr  = (pstBspOutputRing->u64BaseAddr + pstBspOutputRing->u32ReadOffset) >> 4;
    pstBspRingEntry->u32BaseAddr = pstBspOutputRing->u64BaseAddr >> 4;
    pstBspRingEntry->u32WritePtr = (pstBspOutputRing->u64BaseAddr + pstBspOutputRing->u32WriteOffset) >> 4;
    return 0;
}

int DrvJpeCtxStreamOn(JpeCtx_t *pstJpeCtx, u8 u8On, ST_JpeBuffer *pstInternalBuf, ST_JpeBuffer *pstOutEsRingBuf, ST_JpeBuffer *pstTmpOutEsRingBuf)
{
    ST_JpeBuffer *   pstBuffer;
    s32              s32Ret          = 0;
    ST_JpeEncParams *pstJpeEncParams = &pstJpeCtx->stJpeEncParams;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (DrvJpeCtxGetCurrEncTask(pstJpeCtx) != NULL)
    {
        VenLogE("make sure no encoding frame before call stream on/off");
        s32Ret = -1;
        goto EXIT;
    }

    if (u8On == 1)
    {
        if (pstJpeCtx->eStreamOn == E_CHANNEL_STATUS_NONE)
        {
            if (pstInternalBuf != NULL)
            {
                pstJpeCtx->stInternalBuf = *pstInternalBuf;
                if (_DrvJpeCtxSetEncTaskBuf(pstJpeCtx, pstInternalBuf) != 0)
                {
                    s32Ret = -1;
                    goto EXIT;
                }
            }
            if (pstOutEsRingBuf != NULL && pstOutEsRingBuf->uMiuAddr != 0)
            {
                pstBuffer = &pstJpeCtx->stBspOutputRing[0].stEntryBuffer;
                if (_DrvJpeCtxSetRingEntry(pstOutEsRingBuf, &pstJpeCtx->stBspOutputRing[0]) != 0)
                {
                    s32Ret = -1;
                    goto EXIT;
                }
                JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstBuffer->pVirAddr, pstBuffer->uBufSize);
                if (pstTmpOutEsRingBuf != NULL && pstTmpOutEsRingBuf->uMiuAddr != 0)
                {
                    pstBuffer = &pstJpeCtx->stBspOutputRing[1].stEntryBuffer;
                    _DrvJpeCtxSetRingEntry(pstTmpOutEsRingBuf, &pstJpeCtx->stBspOutputRing[1]);
                    JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstBuffer->pVirAddr, pstBuffer->uBufSize);
                }
                pstJpeCtx->u8OneEsRingEnable = 1;
            }
            else
            {
                pstJpeCtx->u8OneEsRingEnable = 0;
            }
            pstJpeCtx->eStreamOn = E_CHANNEL_STATUS_INITED;
        }
        else
        {
            pstJpeCtx->eStreamOn = E_CHANNEL_STATUS_ALREADY;
        }
    }
    else
    {
        pstJpeCtx->eStreamOn = E_CHANNEL_STATUS_OFF;
    }

EXIT:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    return s32Ret;
}

static void _DrvJpeCtxInitParams(JpeCtx_t *pstJpeCtx, ST_JpeEncParams *pstEncParam)
{
    ST_JpeRcParams *pstRc = &pstEncParam->stJpeRcParams;

    pstRc->s32InitialDelay     = 1000;
    pstRc->s32BufLevel         = 8;
    pstRc->u8QFactor           = 70;
    pstRc->u8MaxQFactor        = 100;
    pstRc->u8MinQFactor        = 1;
    pstRc->u32FrmRateDen       = 1;
    pstRc->u32BitRate          = 20000000;
    pstRc->u32FrmRateNum       = 0;
    pstRc->eRCMod              = JPE_RCMOD_CQP;
    pstEncParam->pJpeFlushFunc = (int (*)(void *, u32))((JpeDev_t *)pstJpeCtx->pJpeDev)->pstJpeMMACB->Flush;
    pstEncParam->u32ParamsOperation |= JPE_PARAMS_RC;
}

int DrvJpeCtxUpdateBspRingReadPtr(JpeCtx_t *pstJpeCtx, u64 u64PhyAddr, u32 u32Size)
{
    ST_BspOutputRing * pstBspOutputRing = &pstJpeCtx->stBspOutputRing[0];
    ST_JpeBuffer *     pstEntryBuf      = &pstBspOutputRing->stEntryBuffer;
    ST_JpeEncParams *  pstJpeEncParams  = &pstJpeCtx->stJpeEncParams;
    int                s32Ret           = 0;
    ST_BspRingHwEntry *pstBspRingEntry  = pstEntryBuf->pVirAddr + JPE_BSP_RING_HW_ENTRY;
    u32                u32Offset;
    u32                u32ThreshOffset;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (!pstJpeCtx->u8OneEsRingEnable)
    {
        VenLogW("bsp ring disable, ignore \n");
        s32Ret = -1;
        goto EXIT;
    }
    if (pstEntryBuf->pVirAddr == NULL)
    {
        VenLogW("bsp ring entry is NULL \n");
        s32Ret = -1;
        goto EXIT;
    }

    u32Size   = JPE_ALIGN_16(u32Size);
    u32Offset = pstBspOutputRing->u32ReadOffset + pstBspOutputRing->u32SizePendingReleased + JPE_BSP_RING_UNIT;
    if (u32Offset >= pstBspOutputRing->u32RingBufSize)
    {
        u32Offset -= pstBspOutputRing->u32RingBufSize;
    }
    if (pstBspOutputRing->u64BaseAddr + u32Offset != u64PhyAddr)
    {
        VenLogW("inst-%d bsp read ptr params 0x%llx != (0x%llx + 0x%x) try to release\n", pstJpeCtx->iIndex, u64PhyAddr, pstBspOutputRing->u64BaseAddr,
                u32Offset);
        u32Offset = u64PhyAddr - pstBspOutputRing->u64BaseAddr;
        if (u32Offset >= pstBspOutputRing->u32SizePendingReleased + JPE_BSP_RING_UNIT)
        {
            u32Offset = u32Offset - pstBspOutputRing->u32SizePendingReleased - JPE_BSP_RING_UNIT;
        }
        else
        {
            u32Offset = u32Offset + pstBspOutputRing->u32RingBufSize - JPE_BSP_RING_UNIT - pstBspOutputRing->u32SizePendingReleased;
        }
        pstBspOutputRing->u32ReadOffset = u32Offset;
    }

    u32Offset = pstBspOutputRing->u32ReadOffset + pstBspOutputRing->u32SizePendingReleased;
    if (u32Offset >= pstBspOutputRing->u32RingBufSize)
    {
        u32Offset -= pstBspOutputRing->u32RingBufSize;
    }
    pstBspOutputRing->u32SizePendingReleased = 0;
    u32ThreshOffset                          = u32Offset + u32Size - JPE_BSP_RING_UNIT * 2;
    u32Offset += u32Size;
    if (u32Offset >= pstBspOutputRing->u32RingBufSize)
    {
        u32Offset -= pstBspOutputRing->u32RingBufSize;
        pstBspOutputRing->u32ReadOffset = u32Offset;
        if (u32ThreshOffset < pstBspOutputRing->u32RingBufSize)
        {
            pstBspOutputRing->u32SizePendingReleased = u32Offset + JPE_BSP_RING_UNIT;
            pstBspOutputRing->u32ReadOffset          = pstBspOutputRing->u32RingBufSize - JPE_BSP_RING_UNIT;
        }
    }
    else
    {
        pstBspOutputRing->u32ReadOffset = u32Offset;
    }
    pstBspRingEntry->u32ReadPtr = (pstBspOutputRing->u64BaseAddr + pstBspOutputRing->u32ReadOffset) >> 4;
    JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstEntryBuf->pVirAddr, 64);

EXIT:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    return s32Ret;
}

ST_JpeEncTask *DrvJpeCtxGetCurrEncTask(JpeCtx_t *pstJpeCtx)
{
    int i;

    i = (pstJpeCtx->tEncTaskQueue[0].u64FrmNum >= pstJpeCtx->tEncTaskQueue[1].u64FrmNum) ? 1 : 0;
    if (!pstJpeCtx->tEncTaskQueue[i].u8Used)
    {
        i ^= 1;
        if (!pstJpeCtx->tEncTaskQueue[i].u8Used)
        {
            return NULL;
        }
    }
    return &pstJpeCtx->tEncTaskQueue[i];
}

JpeCtx_t *DrvJpeCtxAcquire(void *pstJpeDevHandle, u32 u32InstId)
{
    s32       s32Id;
    JpeDev_t *pstJpeDev = pstJpeDevHandle;
    JpeCtx_t *pstJpeCtx;

    if (pstJpeDev == NULL)
    {
        VenLogE("create JpeCtx failed pstJpeDev is NULL \n");
        return NULL;
    }

    VEN_MEM_ALLOC(pstJpeCtx, sizeof(JpeCtx_t), 511);
    if (pstJpeCtx == NULL)
    {
        VenLogE("MEM_ALLC failed\n");
        return NULL;
    }

    s32Id = DrvJpeDevRegister(pstJpeDev, pstJpeCtx, u32InstId);
    if (s32Id < 0)
    {
        VenLogE("JpeDevRegister failed\n");
        VEN_MEM_FREE(pstJpeCtx, 520);
        return NULL;
    }

    CamOsMemset(pstJpeCtx, 0, sizeof(JpeCtx_t));
    pstJpeCtx->pJpeDev           = pstJpeDev;
    pstJpeCtx->iIndex            = s32Id;
    pstJpeCtx->u32DevId          = pstJpeDev->u32DevId;
    pstJpeCtx->pstJpeRegParams   = &pstJpeDev->stJpeRegParams;
    pstJpeCtx->u8OneEsRingEnable = 0;
    pstJpeCtx->eStreamOn         = E_CHANNEL_STATUS_NONE;
    CamOsMutexInit(&pstJpeCtx->stJpeCtxMutex);
    CamOsMutexInit(&pstJpeCtx->stParamsMutex);
    if (DrvJpeMarkerInit(&pstJpeCtx->stJpeHeaderMarker) != 0)
    {
        DrvJpeDevUnregister(pstJpeDev, pstJpeCtx);
        CamOsMutexDestroy(&pstJpeCtx->stJpeCtxMutex);
        CamOsMutexDestroy(&pstJpeCtx->stParamsMutex);
        VEN_MEM_FREE(pstJpeCtx, 520);
        return NULL;
    }
    _DrvJpeCtxInitParams(pstJpeCtx, &pstJpeCtx->stJpeEncParams);
    return pstJpeCtx;
}

s32 DrvJpeCtxRelease(JpeCtx_t *pstJpeCtx)
{
    ST_JpeUserDataParams *pstUserDataParams;

    if (pstJpeCtx == NULL)
    {
        VenLogE("release JpeCtx failed pstJpeCtx is NULL \n");
        return -1;
    }

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (DrvJpeCtxGetCurrEncTask(pstJpeCtx) != NULL)
    {
        VenLogE("release ctx(%d) with fired task \n", pstJpeCtx->iIndex);
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return -1;
    }
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    CamOsMutexDestroy(&pstJpeCtx->stJpeCtxMutex);
    CamOsMutexDestroy(&pstJpeCtx->stParamsMutex);
    DrvJpeDevUnregister(pstJpeCtx->pJpeDev, pstJpeCtx);
    DrvJpeMarkerRelease(&pstJpeCtx->stJpeHeaderMarker);

    pstUserDataParams = &pstJpeCtx->stJpeEncParams.stUserDataParams;
    if (pstUserDataParams->pUserData != NULL)
    {
        VEN_MEM_FREE(pstUserDataParams->pUserData, 546);
    }
    VEN_MEM_FREE(pstJpeCtx, 548);
    return 0;
}

const u32 DrvJpeCtxQueryInternalBufferSize(void)
{
    int       i;
    u32       u32Size              = 0;
    const u32 u32DumpRegSize       = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_DUMPREG);
    const u32 u32QtableSize        = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_QTABLE);
    const u32 u32BspOutputRingSize = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_ESRING_INFO);
    const u32 u32HeaderSize        = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_HEADER);
    const u32 u32QnsTableSize      = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_QNS);

    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
    {
        u32Size += u32DumpRegSize + u32QtableSize + u32HeaderSize;
    }
    u32Size += u32BspOutputRingSize * 2;
    u32Size += u32QnsTableSize;
    return (u32Size + 4095) & ~4095;
}

static void _DrvJpeCtxInitRcModel(JpeCtx_t *pstJpeCtx)
{
    ST_JpeRcParams *        pstRc               = &pstJpeCtx->stJpeEncParams.stJpeRcParams;
    ST_JpeResolutionParams *pstResolutionParams = &pstJpeCtx->stJpeEncParams.stJpeResolutionParams;
    ST_JpeRCEncParam *      pstJpeRcEncParams   = &pstJpeCtx->stRCEncParam;

    if (pstRc->eRCMod != JPE_RCMOD_CBR && pstRc->eRCMod != JPE_RCMOD_VBR)
    {
        return;
    }

    pstJpeRcEncParams->stSeq.eRCMod                    = pstRc->eRCMod;
    pstJpeRcEncParams->stSeq.s32ChangePosition         = pstRc->s32ChangPos;
    pstJpeRcEncParams->stSeq.initialDelay              = pstRc->s32InitialDelay;
    pstJpeRcEncParams->s32BufLevel                     = pstRc->s32BufLevel;
    pstJpeRcEncParams->stSeq.targetRate                = pstRc->u32BitRate;
    pstJpeRcEncParams->stSeq.rcInitQp                  = 100 - pstRc->u8QFactor;
    pstJpeRcEncParams->stSeq.maxQp                     = 100 - pstRc->u8MinQFactor;
    pstJpeRcEncParams->stSeq.minQp                     = 100 - pstRc->u8MaxQFactor;
    pstJpeRcEncParams->stSeq.picWidth                  = pstResolutionParams->u32CropW;
    pstJpeRcEncParams->stSeq.picHeight                 = pstResolutionParams->u32CropH;
    pstJpeRcEncParams->stSeq.frameRate_v2.frameRateDen = pstRc->u32FrmRateDen;
    pstJpeRcEncParams->stSeq.frameRate_v2.frameRateNum = pstRc->u32FrmRateNum;
    DrvJpeRcInit(&pstJpeRcEncParams->stRc);
    DrvJpeRcSeqInit(&pstJpeRcEncParams->stRc, &pstJpeRcEncParams->stSeq, pstJpeRcEncParams->s32BufLevel, JPE_PARAMS_RC);
}

static int _DrvJpeCtxQFactor2Scale(s32 s32QFactor)
{
    int s32Scale;

    if (s32QFactor > 100)
    {
        s32QFactor = 100;
    }
    if (s32QFactor < 50)
    {
        s32Scale = 5000 / s32QFactor;
    }
    else
    {
        s32Scale = 200 - s32QFactor * 2;
    }
    return s32Scale;
}

static void _DrvJpeCtxSetQTable(ST_JpeRCEncParam *pstJpeRCEncParams, ST_JpeRcParams *pstJpeRcParams)
{
    int i;
    u32 u32Temp;
    u32 u32QScale;
    u8  u8Qactor   = pstJpeRCEncParams->u8FrameQf;
    u8 *pu8YQtable = pstJpeRcParams->u8YQTable;
    u8 *pu8CQtable = pstJpeRcParams->u8CQTable;

    if (u8Qactor == 0)
    {
        CamOsMemcpy(pstJpeRCEncParams->u8YQTable, pu8YQtable, sizeof(pstJpeRCEncParams->u8YQTable));
        CamOsMemcpy(pstJpeRCEncParams->u8CQTable, pu8CQtable, sizeof(pstJpeRCEncParams->u8CQTable));
        return;
    }

    u32QScale = _DrvJpeCtxQFactor2Scale(u8Qactor);
    for (i = 0; i < 64; i++)
    {
        u32Temp = (pu8YQtable[g_u8ZigZagIdx[i]] * u32QScale + 50) / 100;
        if (u32Temp < 1)
        {
            u32Temp = 1;
        }
        if (u32Temp > 255)
        {
            u32Temp = 255;
        }
        pstJpeRCEncParams->u8YQTable[i] = u32Temp;

        u32Temp = (pu8CQtable[g_u8ZigZagIdx[i]] * u32QScale + 50) / 100;
        if (u32Temp < 1)
        {
            u32Temp = 1;
        }
        if (u32Temp > 255)
        {
            u32Temp = 255;
        }
        pstJpeRCEncParams->u8CQTable[i] = u32Temp;
    }
}

static u8 _DrvJpeCtxCaculateQFactor(JpeCtx_t *pstJpeCtx)
{
    ST_JpeRcParams *         pstRc            = &pstJpeCtx->stJpeEncParams.stJpeRcParams;
    ST_JpeFrameCfgParams *   pstFrameCfg      = &pstJpeCtx->stJpeEncParams.stJpeFrameCfgParams;
    int                      s32TargetQFactor = 0;
    int                      s32PicTargetBit  = 0;
    int                      s32Qp;
    ST_JpeRCEncParam *       pstJpeRcEncParams     = &pstJpeCtx->stRCEncParam;
    ST_JpeCtxInOutBufParams *pstJpexInOutBufParams = &pstJpeCtx->stJpeCtxInOutBufParams;

    if (pstRc->eRCMod == JPE_RCMOD_CQP)
    {
        s32Qp = pstRc->u8QFactor;
    }
    else
    {
        DrvJpeRcPicInit(&pstJpeRcEncParams->stRc, pstJpexInOutBufParams->u32Gradient, &s32TargetQFactor, &s32PicTargetBit);
        s32Qp = 100 - s32TargetQFactor;
    }
    if (pstFrameCfg->iQfOffset != 0)
    {
        s32Qp -= pstFrameCfg->iQfOffset;
        pstFrameCfg->iQfOffset = 0;
    }
    return HalVcodecMathIntClip3(1, 100, s32Qp);
}

static ST_JpeEncTask *_DrvJpeCtxQueryUnusedEncTask(JpeCtx_t *pstJpeCtx)
{
    ST_JpeEncTask *pstTask = NULL;
    int            i;

    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
    {
        if (!pstJpeCtx->tEncTaskQueue[i].u8Used)
        {
            pstTask = &pstJpeCtx->tEncTaskQueue[i];
            break;
        }
    }
    if (pstTask == NULL)
    {
        VenLogE("Encqueue isn't enough\n");
        return NULL;
    }
    if (pstTask->stQTableBuf.pVirAddr == NULL || pstTask->stDumpRegBuf.pVirAddr == NULL)
    {
        VenLogE("task isn't set qtable buf, internal buffer isn't set\n");
        return NULL;
    }
    pstTask->u8Used            = 1;
    pstTask->u32TaskIdx        = i;
    pstTask->u8OneEsRingEnable = pstJpeCtx->u8OneEsRingEnable;
    return pstTask;
}

static void _DrvJpeCtxSetTaskInputNormal(ST_JpeEncTask *pstTask, ST_JpeResolutionParams *pstParams, ST_JpeCtxInOutBufParams *pstInOutBuf)
{
    u64 u64YOffset;
    u64 u64COffset;
    u8  u8CompressEnable = pstTask->stInputInfo.u8DeCompressEnable;

    pstTask->stInputInfo.stInBufY.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufC.pVirAddr = NULL;
    if (pstParams->eRawFormat == JPE_RAW_YUYV || pstParams->eRawFormat == JPE_RAW_YVYU)
    {
        u64YOffset = ((u8CompressEnable ? pstTask->stInputInfo.u32Pitch * 3 / 4 : pstTask->stInputInfo.u32Pitch)
                          * (u8CompressEnable ? pstParams->u32CropOffsetY * 3 / 4 : pstParams->u32CropOffsetY)
                      + (u8CompressEnable ? pstParams->u32CropOffsetX * 3 / 4 : pstParams->u32CropOffsetX))
                     * 2;
        pstTask->stInputInfo.stInBufY.uMiuAddr = pstInOutBuf->u64miuYInputAddr + u64YOffset;
        pstTask->stInputInfo.stInBufY.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height * 2;
        pstTask->stInputInfo.stInBufC.uMiuAddr = 0;
        pstTask->stInputInfo.stInBufC.uBufSize = 0;
    }
    else
    {
        u64YOffset = (u8CompressEnable ? pstTask->stInputInfo.u32Pitch * 3 / 4 : pstTask->stInputInfo.u32Pitch)
                         * (u8CompressEnable ? pstParams->u32CropOffsetY * 3 / 4 : pstParams->u32CropOffsetY)
                     + (u8CompressEnable ? pstParams->u32CropOffsetX * 3 / 4 : pstParams->u32CropOffsetX);
        u64COffset = (u8CompressEnable ? pstTask->stInputInfo.u32Pitch * 3 / 4 : pstTask->stInputInfo.u32Pitch)
                         * (u8CompressEnable ? pstParams->u32CropOffsetY * 3 / 4 : pstParams->u32CropOffsetY) / 2
                     + (u8CompressEnable ? pstParams->u32CropOffsetX * 3 / 4 : pstParams->u32CropOffsetX);
        pstTask->stInputInfo.stInBufY.uMiuAddr = pstInOutBuf->u64miuYInputAddr + u64YOffset;
        pstTask->stInputInfo.stInBufY.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height;
        pstTask->stInputInfo.stInBufC.uMiuAddr = pstInOutBuf->u64miuCInputAddr + u64COffset;
        pstTask->stInputInfo.stInBufC.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height / 2;
    }
}

static void _DrvJpeCtxSetTaskInputRingIMI(ST_JpeEncTask *pstTask, ST_JpeResolutionParams *pstParams, ST_JpeCtxInOutBufParams *pstInOutBuf)
{
    pstTask->stInputInfo.stInBufY.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufC.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufY.uMiuAddr = pstInOutBuf->u64miuYInputAddr;
    if (pstParams->eRawFormat == JPE_RAW_NV12 || pstParams->eRawFormat == JPE_RAW_NV21)
    {
        pstTask->stInputInfo.stInBufY.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height;
        pstTask->stInputInfo.stInBufC.uMiuAddr = pstInOutBuf->u64miuCInputAddr;
        pstTask->stInputInfo.stInBufC.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height / 2;
    }
    else
    {
        pstTask->stInputInfo.stInBufY.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height * 2;
        pstTask->stInputInfo.stInBufC.uMiuAddr = 0;
        pstTask->stInputInfo.stInBufC.uBufSize = 0;
    }
}

static void _DrvJpeCtxInitEncTask(JpeCtx_t *pstJpeCtx, ST_JpeCtxInOutBufParams *pstInOutBuf, u32 u32HeaderSize, ST_JpeEncTask *pstTask)
{
    JpeDev_t *        pstJpeDev     = pstJpeCtx->pJpeDev;
    ST_JpeEncParams * pstParams     = &pstJpeCtx->stJpeEncParams;
    ST_JpeRCEncParam *pstRcEncParam = &pstJpeCtx->stRCEncParam;

    pstTask->u8Droped        = 0;
    pstTask->s32CtxId        = pstJpeCtx->iIndex;
    pstTask->u64FrmNum       = pstJpeCtx->u64FrameNum;
    pstTask->u32HeaderLen    = u32HeaderSize;
    pstTask->u8LoadQns       = pstJpeDev->u8LoadQns ? 1 : 0;
    pstTask->pJpeFlushFunc   = (int (*)(void *, unsigned int))pstParams->pJpeFlushFunc;
    pstTask->pCmdqInterface  = pstInOutBuf->pCmdq;
    pstTask->u32CmdqCount    = 0;
    pstTask->u8FrameQf       = pstRcEncParam->u8FrameQf;
    pstTask->u8HeaderRemove  = pstParams->u8HeaderRemove;
    pstTask->u32FrmSizeThr   = pstParams->stJpeFrameCfgParams.uFrmSizeThr;
    pstTask->u32UserDataSize = pstParams->stUserDataParams.uUserDataSize;
    pstTask->u32RstRowCnt    = pstParams->stJpeRstMarkerParams.u32RestartIntervalRowCount;
    pstTask->u8RstIrqEnable  = pstParams->stJpeRstMarkerParams.u8RstIrqEnable;
    CamOsMemcpy(&pstTask->stResParam, &pstParams->stJpeResolutionParams, sizeof(ST_JpeResolutionParams));

    CamOsMemset(pstTask->stDumpRegBuf.pVirAddr, 0, pstTask->stDumpRegBuf.uBufSize);
    JPE_MEM_FLUSH(pstTask->pJpeFlushFunc, pstTask->stDumpRegBuf.pVirAddr, pstTask->stDumpRegBuf.uBufSize);

    pstTask->stOutputBuffer.pVirAddr = pstInOutBuf->stJpeOutBuffer.pVirAddr + u32HeaderSize;
    pstTask->stOutputBuffer.uMiuAddr = pstInOutBuf->stJpeOutBuffer.uMiuAddr + u32HeaderSize;
    pstTask->stOutputBuffer.uBufSize = pstInOutBuf->stJpeOutBuffer.uBufSize - u32HeaderSize;

    CamOsMemcpy(pstTask->stQTableBuf.pVirAddr, pstRcEncParam->u8YQTable, sizeof(pstRcEncParam->u8YQTable));
    CamOsMemcpy(pstTask->stQTableBuf.pVirAddr + 64, pstRcEncParam->u8CQTable, sizeof(pstRcEncParam->u8CQTable));
    CamOsMemcpy(pstTask->stQTableBuf.pVirAddr + 128, pstRcEncParam->u8CQTable, sizeof(pstRcEncParam->u8CQTable));
    JPE_MEM_FLUSH(pstTask->pJpeFlushFunc, pstTask->stQTableBuf.pVirAddr, 192);

    pstTask->stInputInfo.u8DeCompressEnable  = pstParams->u8CompressEnable;
    pstTask->stInputInfo.u32FrameIdx         = pstInOutBuf->u16FrameIndex;
    pstTask->stInputInfo.u16RingBufStartline = pstInOutBuf->u16RingStartLine;
    pstTask->stInputInfo.u16RingBufHeight    = pstInOutBuf->u16RingHeight;
    pstTask->stInputInfo.eInBufMode          = pstInOutBuf->eInputMode;

    if (pstParams->stJpeResolutionParams.eRawFormat == JPE_RAW_YUYV || pstParams->stJpeResolutionParams.eRawFormat == JPE_RAW_YVYU)
    {
        if (pstTask->stInputInfo.u8DeCompressEnable)
        {
            pstTask->stInputInfo.u32Pitch = max(pstParams->stJpeResolutionParams.u32Width * 6 / 4, pstInOutBuf->u32Pitch);
        }
        else
        {
            pstTask->stInputInfo.u32Pitch = max(pstParams->stJpeResolutionParams.u32Width, pstInOutBuf->u32Pitch / 2);
        }
    }
    else
    {
        if (pstTask->stInputInfo.u8DeCompressEnable)
        {
            pstTask->stInputInfo.u32Pitch = max(pstParams->stJpeResolutionParams.u32Width * 3 / 4, pstInOutBuf->u32Pitch);
        }
        else
        {
            pstTask->stInputInfo.u32Pitch = max(pstParams->stJpeResolutionParams.u32Width, pstInOutBuf->u32Pitch);
        }
    }

    switch (pstTask->stInputInfo.eInBufMode)
    {
        case VENC_INPUT_NORMAL:
            _DrvJpeCtxSetTaskInputNormal(pstTask, &pstParams->stJpeResolutionParams, pstInOutBuf);
            break;
        case VENC_INPUT_RING:
        case VENC_INPUT_IMI:
            _DrvJpeCtxSetTaskInputRingIMI(pstTask, &pstParams->stJpeResolutionParams, pstInOutBuf);
            break;
        default:
            VenLogE("isn't uspport mode %d \n", pstTask->stInputInfo.eInBufMode);
            break;
    }
}

static void _DrvJpeCtxSetEncTaskUnused(ST_JpeEncTask *pstTask)
{
    pstTask->u8Used = 0;
}

static u32 _DrvJpeCtxEncHeader(JpeCtx_t *pstJpeCtx, void *pOutputAddr, u32 u32BufSize, u8 u8ReEncHeader)
{
    u32              u32Size;
    ST_JpeEncParams *pstJpeEncParams = &pstJpeCtx->stJpeEncParams;

    pstJpeCtx->stJpeHeaderMarker.u32Width           = pstJpeEncParams->stJpeResolutionParams.u32CropW;
    pstJpeCtx->stJpeHeaderMarker.u32Height          = pstJpeEncParams->stJpeResolutionParams.u32CropH;
    pstJpeCtx->stJpeHeaderMarker.u8Fmt              = pstJpeEncParams->stJpeResolutionParams.eRawFormat;
    pstJpeCtx->stJpeHeaderMarker.u8RcMode           = pstJpeEncParams->stJpeRcParams.eRCMod;
    pstJpeCtx->stJpeHeaderMarker.u8QFactor          = pstJpeCtx->stRCEncParam.u8FrameQf;
    pstJpeCtx->stJpeHeaderMarker.pu8YQTable         = pstJpeCtx->stRCEncParam.u8YQTable;
    pstJpeCtx->stJpeHeaderMarker.pu8CQTable         = pstJpeCtx->stRCEncParam.u8CQTable;
    pstJpeCtx->stJpeHeaderMarker.bDefaultDriEnable  = 0;
    pstJpeCtx->stJpeHeaderMarker.u32RestartInterval = pstJpeEncParams->stJpeRstMarkerParams.u32RestartInterval;
    pstJpeCtx->stJpeHeaderMarker.u32UserDataSize    = pstJpeEncParams->stUserDataParams.uUserDataSize;
    pstJpeCtx->stJpeHeaderMarker.pUserData =
        pstJpeEncParams->stUserDataParams.uUserDataSize ? pstJpeEncParams->stUserDataParams.pUserData : NULL;

    u32Size = DrvJpeMarkerEncHeader(&pstJpeCtx->stJpeHeaderMarker, pOutputAddr, u32BufSize, u8ReEncHeader);
    if (u32Size != 0)
    {
        JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pOutputAddr, u32Size);
    }
    return u32Size;
}

s32 DrvJpeCtxReset(JpeCtx_t *pstJpeCtx)
{
    int                i;
    ST_JpeBuffer *     pstEntryBuf = NULL;
    ST_BspRingHwEntry *pstBspRingEntry;
    u64                u64WriteAddr;

    if (pstJpeCtx->u8OneEsRingEnable)
    {
        u64WriteAddr = pstJpeCtx->u64OutMiuAddrFrameEnd << 4;
        if (u64WriteAddr >= pstJpeCtx->stBspOutputRing[0].u64BaseAddr && u64WriteAddr < pstJpeCtx->stBspOutputRing[0].u64EndAddr)
        {
            pstEntryBuf = &pstJpeCtx->stBspOutputRing[0].stEntryBuffer;
        }
        else if (u64WriteAddr >= pstJpeCtx->stBspOutputRing[1].u64BaseAddr && u64WriteAddr < pstJpeCtx->stBspOutputRing[1].u64EndAddr)
        {
            pstEntryBuf = &pstJpeCtx->stBspOutputRing[1].stEntryBuffer;
        }
        else
        {
            VenLogW("Invalid bsp write ptr 0x%llx\n", u64WriteAddr);
        }
        if (pstEntryBuf != NULL)
        {
            pstBspRingEntry              = pstEntryBuf->pVirAddr + JPE_BSP_RING_HW_ENTRY;
            pstBspRingEntry->u32WritePtr = pstJpeCtx->u64OutMiuAddrFrameEnd;
            JPE_MEM_FLUSH(pstJpeCtx->stJpeEncParams.pJpeFlushFunc, pstEntryBuf->pVirAddr, pstEntryBuf->uBufSize);
        }
    }
    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
    {
        _DrvJpeCtxSetEncTaskUnused(&pstJpeCtx->tEncTaskQueue[i]);
    }
    return 0;
}

s32 DrvJpeCtxEncodeFrame(JpeCtx_t *pstJpeCtx, void *pstTaskInfo)
{
    u32                      u32ParamsOperation;
    ST_JpeEncTask *          pstEncTask;
    ST_JpeCtxInOutBufParams *pstInOutBuf   = &pstJpeCtx->stJpeCtxInOutBufParams;
    u32                      u32HeaderSize = 0;
    u8                       u8ReEncHeader = 0;
    u8                       u8Ret         = 0xFF;
    ST_JpeEncParams *        pstParams     = &pstJpeCtx->stJpeEncParams;
    u8                       u8QFactor;
    JpeDev_t *               pstJpeDev = pstJpeCtx->pJpeDev;

    pstJpeCtx->stJpeCtxMonitor.u32FireIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    u32ParamsOperation = pstParams->u32ParamsOperation;

    pstEncTask = _DrvJpeCtxQueryUnusedEncTask(pstJpeCtx);
    if (pstEncTask == NULL)
    {
        goto EXIT;
    }
    pstEncTask->pstTaskInfo = pstTaskInfo;

    if ((u32ParamsOperation & (JPE_PARAMS_RESOLUTION | JPE_PARAMS_RC)) && pstParams->stJpeRcParams.eRCMod != JPE_RCMOD_CQP)
    {
        _DrvJpeCtxInitRcModel(pstJpeCtx);
    }

    u8QFactor                         = pstJpeCtx->stRCEncParam.u8FrameQf;
    pstJpeCtx->stRCEncParam.u8FrameQf = _DrvJpeCtxCaculateQFactor(pstJpeCtx);
    if (u8QFactor != pstJpeCtx->stRCEncParam.u8FrameQf || pstJpeCtx->u64FrameNum == 0 || (u32ParamsOperation & JPE_PARAMS_RC))
    {
        _DrvJpeCtxSetQTable(&pstJpeCtx->stRCEncParam, &pstParams->stJpeRcParams);
        u8ReEncHeader = 1;
    }
    u8ReEncHeader |= u32ParamsOperation & JPE_PARAMS_REENC_HEADER;

    if (!pstParams->u8HeaderRemove || u8ReEncHeader)
    {
        if (pstJpeCtx->u8OneEsRingEnable)
        {
            u32HeaderSize = _DrvJpeCtxEncHeader(pstJpeCtx, pstEncTask->stJpeHeaderBuffer.pVirAddr, pstEncTask->stJpeHeaderBuffer.uBufSize, u8ReEncHeader);
        }
        else
        {
            u32HeaderSize = _DrvJpeCtxEncHeader(pstJpeCtx, pstInOutBuf->stJpeOutBuffer.pVirAddr, pstInOutBuf->stJpeOutBuffer.uBufSize, u8ReEncHeader);
        }
        if (u32HeaderSize == 0)
        {
            VenLogE("encode jpe header failed \n");
            _DrvJpeCtxSetEncTaskUnused(pstEncTask);
            goto EXIT;
        }
    }

    pstJpeCtx->u64FrameNum++;
    _DrvJpeCtxInitEncTask(pstJpeCtx, pstInOutBuf, u32HeaderSize, pstEncTask);

    CamOsMemset(pstJpeCtx->pstJpeRegParams, 0, sizeof(ST_JpeRegParams));
    pstJpeCtx->pstJpeRegParams->u32JpeClkCycle[0]     = pstJpeDev->u32ClockCycle[0];
    pstJpeCtx->pstJpeRegParams->u32JpeClkCycle[1]     = pstJpeDev->u32ClockCycle[1];
    pstJpeCtx->pstJpeRegParams->u8JpeHandShakeEnable  = pstInOutBuf->u8HskEnable;
    pstJpeCtx->pstJpeRegParams->u8JpeTimeOutIrqEnable = pstJpeDev->u8JpeTimeOutIrqEnable;
    pstJpeCtx->pstJpeRegParams->u8JpeHwCycleEnable    = pstJpeDev->u8JpeHwCycleEnable;
    if (pstJpeCtx->u8OneEsRingEnable)
    {
        pstJpeCtx->pstJpeRegParams->u32MagicNum              = JPE_BSP_RING_MAGIC;
        pstJpeCtx->pstJpeRegParams->u64OneEsRingEntryMiuAddr = pstJpeCtx->stBspOutputRing[0].stEntryBuffer.uMiuAddr + JPE_BSP_RING_HW_ENTRY;
    }
    pstJpeCtx->pstJpeRegParams->u64QnsTableMiuAddr = pstJpeCtx->stJpeQnsBuffer.uMiuAddr;

    HalJpeOpsParseToRegTable(pstEncTask, pstParams, pstJpeCtx->pstJpeRegParams);
    if (DrvJpeDevEncFire(pstJpeCtx->pJpeDev, pstJpeCtx->pstJpeRegParams, pstEncTask) != 0)
    {
        _DrvJpeCtxSetEncTaskUnused(pstEncTask);
        goto EXIT;
    }

    pstJpeCtx->pCmdqInst          = pstEncTask->pCmdqInterface;
    pstJpeCtx->u32CmdqCmdCount    = pstEncTask->u32CmdqCount;
    pstJpeCtx->pCmdqBuf           = ((JpeDev_t *)pstJpeCtx->pJpeDev)->pu64CmdqBuf;
    pstParams->u32ParamsOperation = 0;
    u8Ret                         = 0;

EXIT:
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32FireOut++;
    return u8Ret;
}

s32 DrvJpeCtxEncodeDone(JpeCtx_t *pstJpeCtx, ST_JpeBitStreamInfo *pstBitStreamInfo)
{
    ST_JpeEncTask *     pstTask;
    ST_JpeDumpRegister *pstDumpReg;
    u64                 u64IrqType;
    u64                 u64TotalSize;
    s32                 s32Ret             = CODEC_STATE_OTHERS;
    s32                 s32FillerBytesSize = 0;
    u32                 u32EncBit;
    JpeDev_t *          pstJpeDev = pstJpeCtx->pJpeDev;

    pstJpeCtx->stJpeCtxMonitor.u32DoneIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
    if (pstTask == NULL)
    {
        VenLogE("call encode done but task is NULL! \n");
        goto EXIT;
    }

    pstDumpReg = pstTask->stDumpRegBuf.pVirAddr;
    if (pstDumpReg == NULL || pstTask->stDumpRegBuf.uBufSize == 0)
    {
        VenLogE("task dump reg is empty \n");
        goto UNUSED;
    }
    JPE_MEM_FLUSH(pstTask->pJpeFlushFunc, pstDumpReg, pstTask->stDumpRegBuf.uBufSize);

    u64IrqType = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_IRQ_TYPE);
    if (pstTask->u8Droped == 1)
    {
        VenLogW("inst-%d Drop Frame Call Encode Done %llu, ctx:%d\n", pstJpeCtx->iIndex, pstTask->u64FrmNum, pstJpeCtx->iIndex);
        s32Ret = CODEC_STATE_DROP_FRAME;
    }
    else if (u64IrqType & JPE_HAL_IRQ_FRAME_DONE)
    {
        u64TotalSize                             = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_TOTALSIZE);
        pstBitStreamInfo->u32HeaderLen           = pstTask->u32HeaderLen;
        pstBitStreamInfo->u8Qfactor              = pstTask->u8FrameQf;
        pstBitStreamInfo->u32OutputSize          = pstTask->u32HeaderLen + u64TotalSize;
        pstBitStreamInfo->u64OutMiuAddrFrameStart = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_OUTPUT_START_ADDR) << 4;

        u32EncBit                         = u64TotalSize * 8;
        pstJpeCtx->stRCEncParam.u32EncBit = u32EncBit;
        if (pstJpeCtx->stJpeEncParams.stJpeRcParams.eRCMod != JPE_RCMOD_CQP)
        {
            DrvJpeRcPicEnd(&pstJpeCtx->stRCEncParam.stRc, &pstJpeCtx->stRCEncParam.stSeq, 100 - pstJpeCtx->stRCEncParam.u8FrameQf, u32EncBit,
                           &s32FillerBytesSize);
        }
        pstJpeCtx->u64OutMiuAddrFrameEnd = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_OUTPUT_END_ADDR) + 1;
        s32Ret                           = CODEC_STATE_DONE;
    }
    else
    {
        VenLogE("type = 0x%llx call encode done with wrong type task=0x%llx, we know that enc done only support drop and done\n", u64IrqType,
                pstTask->u64FrmNum);
    }

UNUSED:
    _DrvJpeCtxSetEncTaskUnused(pstTask);
    if (!DrvJpeDevCheckTaskUsed(pstJpeDev))
    {
        _HalJpeIosClearIrq(pstJpeDev->pstJpeIos, JPE_HAL_IRQ_ALL);
    }
    DrvJpeDevEncDone(pstJpeCtx->pJpeDev, pstTask->pCmdqInterface ? 1 : 0, pstTask->u8Droped);

EXIT:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32DoneOut++;
    return s32Ret;
}

s32 DrvJpeCtxEncodeCancel(JpeCtx_t *pstJpeCtx)
{
    s32            s32Ret;
    ST_JpeEncTask *pstTask;

    pstJpeCtx->stJpeCtxMonitor.u32CancelIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
    if (pstTask == NULL)
    {
        VenLogE("call cancel with empty task \n");
        s32Ret = -1;
        goto EXIT;
    }
    s32Ret = DrvJpeDevEncCancel(pstJpeCtx->pJpeDev, pstTask->pCmdqInterface ? 1 : 0, pstJpeCtx->iIndex, pstTask->u64FrmNum);
    if (s32Ret == 0)
    {
        pstTask->u8Droped = 1;
    }

EXIT:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32CancelOut++;
    return s32Ret;
}

codec_status_e DrvJpeCtxCheckInstanceStatus(JpeCtx_t *pstJpeCtx)
{
    ST_JpeEncTask *     pstTask;
    ST_JpeDumpRegister *pstDumpReg;
    u64                 u64IrqType;
    codec_status_e      eStatus = CODEC_STATE_BUSY;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
    if (pstTask == NULL || !pstTask->u8Used)
    {
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return CODEC_STATE_IDLE;
    }

    pstDumpReg = pstTask->stDumpRegBuf.pVirAddr;
    if (pstDumpReg == NULL || pstTask->stDumpRegBuf.uBufSize == 0)
    {
        VenLogE("dump register = %p, size = %d \n", pstDumpReg, pstTask->stDumpRegBuf.uBufSize);
        goto EXIT;
    }
    JPE_MEM_FLUSH(pstTask->pJpeFlushFunc, pstDumpReg, pstTask->stDumpRegBuf.uBufSize);

    u64IrqType = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_IRQ_TYPE);
    if (pstTask->u8Droped == 1)
    {
        eStatus = CODEC_STATE_DROP_FRAME;
    }
    else if (u64IrqType & JPE_HAL_IRQ_FRAME_DONE)
    {
        eStatus = CODEC_STATE_DONE;
    }
    else if (u64IrqType & JPE_HAL_IRQ_BSPOBUF_RST)
    {
        eStatus = CODEC_STATE_SLICE_DONE;
    }
    else if (u64IrqType & JPE_HAL_IRQ_BSPOBUF_FULL)
    {
        eStatus = CODEC_STATE_OUTBUF_FULL;
    }
    else if (u64IrqType & JPE_HAL_IRQ_TXIP_TIMEOUT)
    {
        pstTask->u8Droped = 1;
        eStatus           = CODEC_STATE_HW_TIMEOUT;
    }
    else if (u64IrqType & JPE_HAL_IRQ_IMI_OVERFLOW)
    {
        pstTask->u8Droped = 1;
        eStatus           = CODEC_STATE_RING_FULL;
    }

EXIT:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    return eStatus;
}
