#include "cam_os_wrapper.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/jpe/inc/hal_jpe_ops.h"
#include "inc/drv_jpe_ctx.h"
#include "inc/drv_jpe_dev.h"
#include "inc/drv_jpe_marker.h"
#include "inc/drv_jpe_rc.h"
#include <linux/string.h>

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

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

#define VEN_MEM_FLUSH(func, ptr, size) \
    do                                 \
    {                                  \
        if (func)                      \
            func(ptr, size);           \
        else                           \
            CamOsMemFlush(ptr, size);  \
    } while (0)

#define JPE_MAX_ENC_TASK      2
#define JPE_BSP_RING_MAGIC    0x55AAAA55
#define JPE_BSP_RING_UNIT     16
#define JPE_BSP_RING_HW_ENTRY 0x30
#define JPE_ALIGN_16(x)       (((x) + 15) & ~15)

#define JPE_PARAMS_REENC_HEADER (JPE_PARAMS_RESOLUTION | JPE_PARAMS_RC | JPE_PARAMS_RST_INTERVAL | JPE_PARAMS_USER_DATA)

#define JPE_DEFAULT_Y_QTABLE \
    { \
        16, 11, 10, 16, 24, 40, 51, 61, \
        12, 12, 14, 19, 26, 58, 60, 55, \
        14, 13, 16, 24, 40, 57, 69, 56, \
        14, 17, 22, 29, 51, 87, 80, 62, \
        18, 22, 37, 56, 68, 109, 103, 77, \
        24, 35, 55, 64, 81, 104, 113, 92, \
        49, 64, 78, 87, 103, 121, 120, 101, \
        72, 92, 95, 98, 112, 100, 103, 99 \
    }

#define JPE_DEFAULT_C_QTABLE \
    { \
        17, 18, 24, 47, 99, 99, 99, 99, \
        18, 21, 26, 66, 99, 99, 99, 99, \
        24, 26, 56, 99, 99, 99, 99, 99, \
        47, 66, 99, 99, 99, 99, 99, 99, \
        99, 99, 99, 99, 99, 99, 99, 99, \
        99, 99, 99, 99, 99, 99, 99, 99, \
        99, 99, 99, 99, 99, 99, 99, 99, \
        99, 99, 99, 99, 99, 99, 99, 99 \
    }

typedef enum
{
    E_QUERY_SIZE_TYPE_DUMPREG,
    E_QUERY_SIZE_TYPE_QTABLE,
    E_QUERY_SIZE_TYPE_ESRING_INFO,
    E_QUERY_SIZE_TYPE_HEADER,
    E_QUERY_SIZE_TYPE_MAX,
} JPE_QUERY_SIZE_TYPE_e;

extern int g_s32VenMemAllcReleaseCnt;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_CTX;

static const u8 g_u8ZigZagIdx[64] = {
      0,   1,   8,  16,   9,   2,   3,  10,
     17,  24,  32,  25,  18,  11,   4,   5,
     12,  19,  26,  33,  40,  48,  41,  34,
     27,  20,  13,   6,   7,  14,  21,  28,
     35,  42,  49,  56,  57,  50,  43,  36,
     29,  22,  15,  23,  30,  37,  44,  51,
     58,  59,  52,  45,  38,  31,  39,  46,
     53,  60,  61,  54,  47,  55,  62,  63,
};

u32 _DrvJpeCtxGetAlignSize(JPE_QUERY_SIZE_TYPE_e eType);

inline u32 _DrvJpeCtxGetAlignSize(JPE_QUERY_SIZE_TYPE_e eType)
{
    switch (eType)
    {
        case E_QUERY_SIZE_TYPE_DUMPREG:
        case E_QUERY_SIZE_TYPE_QTABLE:
        case E_QUERY_SIZE_TYPE_ESRING_INFO:
            return 256;
        case E_QUERY_SIZE_TYPE_HEADER:
            return 2048;
        default:
            return 0;
    }
}

static inline void _DrvJpeCtxSetEncTaskBuf(JpeCtx_t *pstJpeCtx, ST_JpeBuffer *pstBuffer)
{
    int       i;
    u32       u32Offset            = 0;
    const u32 u32DumpRegSize       = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_DUMPREG);
    const u32 u32QtableSize        = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_QTABLE);
    const u32 u32BspOutputRingSize = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_ESRING_INFO);
    const u32 u32HeaderSize        = _DrvJpeCtxGetAlignSize(E_QUERY_SIZE_TYPE_HEADER);

    pstJpeCtx->stInternalBuf = *pstBuffer;
    if (!pstBuffer->uBufSize)
    {
        VEN_ERR("internal buffer size is 0 \n");
        return;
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

    pstJpeCtx->stBspOutputRing.stEntryBuffer.pVirAddr = pstBuffer->pVirAddr + u32Offset;
    pstJpeCtx->stBspOutputRing.stEntryBuffer.uMiuAddr = pstBuffer->uMiuAddr + u32Offset;
    pstJpeCtx->stBspOutputRing.stEntryBuffer.uBufSize = u32BspOutputRingSize;
    u32Offset += u32BspOutputRingSize;

    if (pstBuffer->uBufSize < u32Offset)
        VEN_ERR("internal buffer isn't enough offset=0x%x buf size=0x%x\n", u32Offset, pstBuffer->uBufSize);
}

static inline void _DrvJpeCtxSetRingEntry(JpeCtx_t *pstJpeCtx, ST_JpeBuffer *pstOutEsRingBuf)
{
    ST_BspOutputRing * pstBspOutputRing = &pstJpeCtx->stBspOutputRing;
    ST_JpeBuffer *     pstEntryBuf      = &pstBspOutputRing->stEntryBuffer;
    ST_BspRingHwEntry *pstBspRingEntry;

    if (!pstEntryBuf->pVirAddr)
    {
        VEN_ERR("flush bsp ring entry vir addr == 0x%x\n", (u32)pstEntryBuf->pVirAddr);
        return;
    }

    pstBspRingEntry                  = pstEntryBuf->pVirAddr + JPE_BSP_RING_HW_ENTRY;
    pstBspOutputRing->u32MagicNum    = JPE_BSP_RING_MAGIC;
    pstBspOutputRing->u64BaseAddr    = pstOutEsRingBuf->uMiuAddr;
    pstBspOutputRing->u64EndAddr     = pstOutEsRingBuf->uMiuAddr + pstOutEsRingBuf->uBufSize;
    pstBspOutputRing->u32ReadOffset  = pstOutEsRingBuf->uBufSize - JPE_BSP_RING_UNIT;
    pstBspOutputRing->u32WriteOffset = 0;
    pstBspOutputRing->u32RingBufSize = pstOutEsRingBuf->uBufSize;
    pstBspOutputRing->pVirBaseAddr   = pstOutEsRingBuf->pVirAddr;
    pstBspOutputRing->pVirEndAddr    = pstOutEsRingBuf->pVirAddr + pstOutEsRingBuf->uBufSize;

    pstBspRingEntry->u32EndAddr  = (pstBspOutputRing->u64EndAddr - 1) >> 4;
    pstBspRingEntry->u32MagicNum = pstBspOutputRing->u32MagicNum;
    pstBspRingEntry->u32ReadPtr  = (pstBspOutputRing->u64BaseAddr + pstBspOutputRing->u32ReadOffset) >> 4;
    pstBspRingEntry->u32BaseAddr = pstBspOutputRing->u64BaseAddr >> 4;
    pstBspRingEntry->u32WritePtr = (pstBspOutputRing->u64BaseAddr + pstBspOutputRing->u32WriteOffset) >> 4;
}

int DrvJpeCtxStreamOn(JpeCtx_t *pstJpeCtx, u8 u8On, ST_JpeBuffer *pstInternalBuf, ST_JpeBuffer *pstOutEsRingBuf)
{
    ST_JpeBuffer *   pstBuffer       = &pstJpeCtx->stBspOutputRing.stEntryBuffer;
    s32              s32Ret          = 0;
    ST_JpeEncParams *pstJpeEncParams = &pstJpeCtx->stJpeEncParams[1];

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (DrvJpeCtxGetCurrEncTask(pstJpeCtx))
    {
        VEN_ERR("make sure no encoding frame before call stream on/off");
        s32Ret = -1;
        goto out;
    }

    if (u8On == 1)
    {
        if (pstInternalBuf)
        {
            _DrvJpeCtxSetEncTaskBuf(pstJpeCtx, pstInternalBuf);
            pstJpeCtx->u8StreamOn = 1;
        }
        if (pstOutEsRingBuf && pstOutEsRingBuf->uMiuAddr)
        {
            _DrvJpeCtxSetRingEntry(pstJpeCtx, pstOutEsRingBuf);
            VEN_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstBuffer->pVirAddr, pstBuffer->uBufSize);
            pstJpeCtx->u8OneEsRingEnable = 1;
        }
        else
        {
            pstJpeCtx->u8OneEsRingEnable = 0;
        }
    }
    else
    {
        pstJpeCtx->u8StreamOn        = 0;
        pstJpeCtx->u8OneEsRingEnable = 0;
    }

out:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    return s32Ret;
}

static void _DrvJpeCtxInitParams(JpeCtx_t *pstJpeCtx, ST_JpeEncParams *pstEncParam)
{
    ST_JpeRcParams *pstRc = &pstEncParam->stJpeRcParams;

    pstRc->s32InitialDelay = 1000;
    pstRc->s32BufLevel     = 8;
    pstRc->u8QFactor       = 70;
    pstRc->u8MaxQFactor    = 100;
    pstRc->u8MinQFactor    = 1;
    pstRc->u32FrmRateDen   = 1;
    pstRc->u32BitRate      = 20000000;
    pstRc->u32FrmRateNum   = 0;
    pstRc->eRCMod          = JPE_RCMOD_CQP;
    memcpy(pstRc->u8YQTable, (u8[64])JPE_DEFAULT_Y_QTABLE, sizeof(pstRc->u8YQTable));
    memcpy(pstRc->u8CQTable, (u8[64])JPE_DEFAULT_C_QTABLE, sizeof(pstRc->u8CQTable));

    pstEncParam->pJpeFlushFunc = (int (*)(void *, u32))((JpeDev_t *)pstJpeCtx->pJpeDev)->pstJpeMMACB->Flush;
    pstEncParam->u32ParamsOperation |= JPE_PARAMS_RC;
}

int DrvJpeCtxUpdateBspRingReadPtr(JpeCtx_t *pstJpeCtx, u64 u64PhyAddr, u32 u32Size)
{
    ST_BspOutputRing * pstBspOutputRing = &pstJpeCtx->stBspOutputRing;
    ST_JpeBuffer *     pstEntryBuf      = &pstBspOutputRing->stEntryBuffer;
    ST_JpeEncParams *  pstJpeEncParams  = &pstJpeCtx->stJpeEncParams[1];
    int                s32Ret           = -1;
    ST_BspRingHwEntry *pstBspRingEntry  = pstEntryBuf->pVirAddr + JPE_BSP_RING_HW_ENTRY;
    u32                u32Offset;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (pstJpeCtx->u8OneEsRingEnable && pstBspRingEntry)
    {
        u32Size   = JPE_ALIGN_16(u32Size);
        u32Offset = pstBspOutputRing->u32ReadOffset + JPE_BSP_RING_UNIT;
        if (u32Offset >= pstBspOutputRing->u32RingBufSize)
            u32Offset -= pstBspOutputRing->u32RingBufSize;

        if (u64PhyAddr == pstBspOutputRing->u64BaseAddr + u32Offset)
        {
            u32Offset = pstBspOutputRing->u32ReadOffset + u32Size;
            if (u32Offset >= pstBspOutputRing->u32RingBufSize)
                u32Offset -= pstBspOutputRing->u32RingBufSize;
            pstBspOutputRing->u32ReadOffset = u32Offset;
            pstBspRingEntry->u32ReadPtr     = (pstBspOutputRing->u64BaseAddr + pstBspOutputRing->u32ReadOffset) >> 4;
            VEN_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstEntryBuf->pVirAddr, 64);
            s32Ret = 0;
        }
        else
        {
            VEN_ERR("bsp read ptr params 0x%llx != (0x%llx + 0x%x)\n", u64PhyAddr, pstBspOutputRing->u64BaseAddr, u32Offset);
        }
    }
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    return s32Ret;
}

ST_JpeEncTask *DrvJpeCtxGetCurrEncTask(JpeCtx_t *pstJpeCtx)
{
    int i;

    i = (pstJpeCtx->tEncTaskQueue[0].u64FrmNum >= pstJpeCtx->tEncTaskQueue[1].u64FrmNum) ? 1 : 0;
    if (pstJpeCtx->tEncTaskQueue[i].u8Used)
        return &pstJpeCtx->tEncTaskQueue[i];

    i ^= 1;
    if (pstJpeCtx->tEncTaskQueue[i].u8Used)
        return &pstJpeCtx->tEncTaskQueue[i];

    return NULL;
}

JpeCtx_t *DrvJpeCtxAcquire(void *pstJpeDevHandle)
{
    s32       s32Id;
    JpeDev_t *pstJpeDev = pstJpeDevHandle;
    JpeCtx_t *pstJpeCtx;

    if (!pstJpeDev)
    {
        VEN_ERR("create JpeCtx failed pstJpeDev is NULL \n");
        return NULL;
    }

    VEN_MEM_CALLOC(pstJpeCtx, sizeof(JpeCtx_t));
    if (!pstJpeCtx)
    {
        VEN_ERR("MEM_ALLC failed\n");
        return NULL;
    }

    s32Id = DrvJpeDevRegister(pstJpeDev, pstJpeCtx);
    if (s32Id < 0)
    {
        VEN_ERR("JpeDevRegister failed\n");
        VEN_MEM_FREE(pstJpeCtx);
        return NULL;
    }

    memset(pstJpeCtx, 0, sizeof(JpeCtx_t));
    pstJpeCtx->iIndex   = s32Id;
    pstJpeCtx->pJpeDev  = pstJpeDev;
    pstJpeCtx->u32DevId = pstJpeDev->u32DevId;
    CamOsMutexInit(&pstJpeCtx->stJpeCtxMutex);
    CamOsMutexInit(&pstJpeCtx->stParamsMutex);
    DrvJpeMarkerInit(&pstJpeCtx->stJpeHeaderMarker);
    _DrvJpeCtxInitParams(pstJpeCtx, &pstJpeCtx->stJpeEncParams[1]);
    _DrvJpeCtxInitParams(pstJpeCtx, &pstJpeCtx->stJpeEncParams[0]);

    return pstJpeCtx;
}

s32 DrvJpeCtxRelease(JpeCtx_t *pstJpeCtx)
{
    ST_JpeUserDataParams *pstUserDataParams;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (DrvJpeCtxGetCurrEncTask(pstJpeCtx))
    {
        VEN_ERR("release ctx(%d) with fired task \n", pstJpeCtx->iIndex);
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return -1;
    }
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    CamOsMutexDestroy(&pstJpeCtx->stJpeCtxMutex);
    CamOsMutexDestroy(&pstJpeCtx->stParamsMutex);
    DrvJpeDevUnregister(pstJpeCtx->pJpeDev, pstJpeCtx);
    DrvJpeMarkerRelease(&pstJpeCtx->stJpeHeaderMarker);

    pstUserDataParams = &pstJpeCtx->stJpeEncParams[1].stUserDataParams;
    if (pstUserDataParams->pUserData)
        VEN_MEM_FREE(pstUserDataParams->pUserData);
    pstUserDataParams = &pstJpeCtx->stJpeEncParams[0].stUserDataParams;
    if (pstUserDataParams->pUserData)
        VEN_MEM_FREE(pstUserDataParams->pUserData);
    VEN_MEM_FREE(pstJpeCtx);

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

    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
        u32Size += u32DumpRegSize + u32QtableSize + u32HeaderSize;
    u32Size += u32BspOutputRingSize;

    return (u32Size + 4095) & ~4095;
}

static inline void _DrvJpeCtxInitRcModel(JpeCtx_t *pstJpeCtx)
{
    ST_JpeRcParams *        pstRc               = &pstJpeCtx->stJpeEncParams[1].stJpeRcParams;
    ST_JpeResolutionParams *pstResolutionParams = &pstJpeCtx->stJpeEncParams[1].stJpeResolutionParams;
    ST_JpeRCEncParam *      pstJpeRcEncParams   = &pstJpeCtx->stRCEncParam;

    if (pstRc->eRCMod != JPE_RCMOD_CBR && pstRc->eRCMod != JPE_RCMOD_VBR)
        return;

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

static inline int _DrvJpeCtxQFactor2Scale(s32 s32QFactor)
{
    int s32Scale;

    if (s32QFactor <= 0)
        s32QFactor = 1;
    if (s32QFactor > 100)
        s32QFactor = 100;

    if (s32QFactor < 50)
        s32Scale = 5000 / s32QFactor;
    else
        s32Scale = 200 - s32QFactor * 2;

    return s32Scale;
}

static inline void _DrvJpeCtxSetQTable(ST_JpeRCEncParam *pstJpeRCEncParams, ST_JpeRcParams *pstJpeRcParams)
{
    int i;
    u32 u32Temp;
    u32 u32QScale;
    u8  u8Qactor   = pstJpeRCEncParams->u8FrameQf;
    u8 *pu8YQtable = pstJpeRcParams->u8YQTable;
    u8 *pu8CQtable = pstJpeRcParams->u8CQTable;

    if (!u8Qactor)
    {
        memcpy(pstJpeRCEncParams->u8YQTable, pu8YQtable, sizeof(pstJpeRCEncParams->u8YQTable));
        memcpy(pstJpeRCEncParams->u8CQTable, pu8CQtable, sizeof(pstJpeRCEncParams->u8CQTable));
        return;
    }

    u32QScale = _DrvJpeCtxQFactor2Scale(u8Qactor);
    for (i = 0; i < 64; i++)
    {
        u32Temp = (pu8YQtable[g_u8ZigZagIdx[i]] * u32QScale + 50) / 100;
        if (u32Temp < 1)
            u32Temp = 1;
        if (u32Temp > 255)
            u32Temp = 255;
        pstJpeRCEncParams->u8YQTable[i] = u32Temp;

        u32Temp = (pu8CQtable[g_u8ZigZagIdx[i]] * u32QScale + 50) / 100;
        if (u32Temp < 1)
            u32Temp = 1;
        if (u32Temp > 255)
            u32Temp = 255;
        pstJpeRCEncParams->u8CQTable[i] = u32Temp;
    }
}

static inline u8 _DrvJpeCtxCaculateQFactor(JpeCtx_t *pstJpeCtx)
{
    ST_JpeRcParams *         pstRc                 = &pstJpeCtx->stJpeEncParams[1].stJpeRcParams;
    ST_JpeFrameCfgParams *   pstFrameCfg           = &pstJpeCtx->stJpeEncParams[1].stJpeFrameCfgParams;
    u32                      u32TargetQFactor      = 0;
    u32                      u32PicTargetBit       = 0;
    u8                       u8Qp;
    ST_JpeRCEncParam *       pstJpeRcEncParams     = &pstJpeCtx->stRCEncParam;
    ST_JpeCtxInOutBufParams *pstJpexInOutBufParams = &pstJpeCtx->stJpeCtxInOutBufParams;

    if (pstRc->eRCMod == JPE_RCMOD_CQP)
    {
        u8Qp = pstRc->u8QFactor;
    }
    else
    {
        DrvJpeRcPicInit(&pstJpeRcEncParams->stRc, pstJpexInOutBufParams->u32Gradient, (int *)&u32TargetQFactor, (int *)&u32PicTargetBit);
        u8Qp = 100 - u32TargetQFactor;
    }

    if (pstFrameCfg->iQfOffset)
    {
        u8Qp -= pstFrameCfg->iQfOffset;
        pstFrameCfg->iQfOffset = 0;
    }

    return HalVcodecMathIntClip3(1, 100, u8Qp);
}

static inline ST_JpeEncTask *_DrvJpeCtxQueryUnusedEncTask(JpeCtx_t *pstJpeCtx)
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

    if (!pstTask)
    {
        VEN_ERR("Encqueue isn't enough\n");
        return NULL;
    }

    if (!pstTask->stQTableBuf.pVirAddr || !pstTask->stDumpRegBuf.pVirAddr)
    {
        VEN_ERR("task isn't set qtable buf, internal buffer isn't set\n");
        return NULL;
    }

    pstTask->u8Used              = 1;
    pstTask->u32TaskIdx          = i;
    pstTask->u64StartAddrSwRecord = 0;
    pstTask->u64HwLastSliceSize  = 0;
    pstTask->eLastIrqState       = CODEC_STATE_NULL;
    pstTask->u8OneEsRingEnable   = pstJpeCtx->u8OneEsRingEnable;

    return pstTask;
}

static inline void _DrvJpeCtxSetTaskInputNormal(ST_JpeEncTask *pstTask, ST_JpeResolutionParams *pstParams,
                                                ST_JpeCtxInOutBufParams *pstInOutBuf)
{
    u64 u64YOffset;
    u64 u64COffset;
    u8  u8CompressEnable = pstTask->stInputInfo.u8DeCompressEnable;
    u32 u32Pitch         = pstTask->stInputInfo.u32Pitch;
    u32 u32CropOffsetX   = pstParams->u32CropOffsetX;
    u32 u32CropOffsetY   = pstParams->u32CropOffsetY;

    pstTask->stInputInfo.stInBufY.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufC.pVirAddr = NULL;

    if (u8CompressEnable)
    {
        u32Pitch       = u32Pitch * 3 / 4;
        u32CropOffsetY = u32CropOffsetY * 3 / 4;
        u32CropOffsetX = u32CropOffsetX * 3 / 4;
    }

    if (pstParams->eRawFormat == JPE_RAW_YUYV || pstParams->eRawFormat == JPE_RAW_YVYU)
    {
        u64YOffset = (u32Pitch * u32CropOffsetY + u32CropOffsetX) * 2;

        pstTask->stInputInfo.stInBufY.uMiuAddr = pstInOutBuf->u64miuYInputAddr + u64YOffset;
        pstTask->stInputInfo.stInBufY.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height * 2;
        pstTask->stInputInfo.stInBufC.uMiuAddr = 0;
        pstTask->stInputInfo.stInBufC.uBufSize = 0;
    }
    else
    {
        u64YOffset = u32Pitch * u32CropOffsetY + u32CropOffsetX;
        u64COffset = u32Pitch * u32CropOffsetY / 2 + u32CropOffsetX;

        pstTask->stInputInfo.stInBufY.uMiuAddr = pstInOutBuf->u64miuYInputAddr + u64YOffset;
        pstTask->stInputInfo.stInBufY.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height;
        pstTask->stInputInfo.stInBufC.uMiuAddr = pstInOutBuf->u64miuCInputAddr + u64COffset;
        pstTask->stInputInfo.stInBufC.uBufSize = pstTask->stInputInfo.stInBufY.uBufSize / 2;
    }
}

static inline void _DrvJpeCtxSetTaskInputRing(ST_JpeEncTask *pstTask, ST_JpeResolutionParams *pstParams,
                                              ST_JpeCtxInOutBufParams *pstInOutBuf)
{
    pstTask->stInputInfo.stInBufY.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufC.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufY.uMiuAddr = pstInOutBuf->u64miuYInputAddr;

    if (pstParams->eRawFormat == JPE_RAW_NV12 || pstParams->eRawFormat == JPE_RAW_NV21)
    {
        pstTask->stInputInfo.stInBufY.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height;
        pstTask->stInputInfo.stInBufC.uMiuAddr = pstInOutBuf->u64miuCInputAddr;
        pstTask->stInputInfo.stInBufC.uBufSize = pstTask->stInputInfo.stInBufY.uBufSize / 2;
    }
    else
    {
        pstTask->stInputInfo.stInBufY.uBufSize = pstTask->stInputInfo.u32Pitch * pstParams->u32Height * 2;
        pstTask->stInputInfo.stInBufC.uMiuAddr = 0;
        pstTask->stInputInfo.stInBufC.uBufSize = 0;
    }
}

static inline void _DrvJpeCtxSetTaskInputIMI(ST_JpeEncTask *pstTask, ST_JpeResolutionParams *pstParams,
                                             ST_JpeCtxInOutBufParams *pstInOutBuf)
{
    _DrvJpeCtxSetTaskInputRing(pstTask, pstParams, pstInOutBuf);
}

static inline void _DrvJpeCtxInitEncTask(JpeCtx_t *pstJpeCtx, ST_JpeCtxInOutBufParams *pstInOutBuf, u32 u32HeaderSize,
                                         ST_JpeEncTask *pstTask)
{
    ST_JpeEncParams * pstParams     = &pstJpeCtx->stJpeEncParams[1];
    ST_JpeRCEncParam *pstRcEncParam = &pstJpeCtx->stRCEncParam;

    pstJpeCtx->u64FrameNum++;
    pstTask->s32CtxId       = pstJpeCtx->iIndex;
    pstTask->u64FrmNum      = pstJpeCtx->u64FrameNum;
    pstTask->u8Droped       = 0;
    pstTask->u32HeaderLen   = u32HeaderSize;
    pstTask->pJpeFlushFunc  = (int (*)(void *, unsigned int))pstParams->pJpeFlushFunc;
    pstTask->pCmdqInterface = pstInOutBuf->pCmdq;
    pstTask->u32CmdqCount   = 0;
    pstTask->u8FrameQf      = pstRcEncParam->u8FrameQf;

    memset(pstTask->stDumpRegBuf.pVirAddr, 0, pstTask->stDumpRegBuf.uBufSize);
    VEN_MEM_FLUSH(pstTask->pJpeFlushFunc, pstTask->stDumpRegBuf.pVirAddr, pstTask->stDumpRegBuf.uBufSize);

    pstTask->stOutputBuffer.pVirAddr = pstInOutBuf->stJpeOutBuffer.pVirAddr + u32HeaderSize;
    pstTask->stOutputBuffer.uMiuAddr = pstInOutBuf->stJpeOutBuffer.uMiuAddr + u32HeaderSize;
    pstTask->stOutputBuffer.uBufSize = pstInOutBuf->stJpeOutBuffer.uBufSize - u32HeaderSize;

    memcpy(pstTask->stQTableBuf.pVirAddr, pstRcEncParam->u8YQTable, sizeof(pstRcEncParam->u8YQTable));
    memcpy(pstTask->stQTableBuf.pVirAddr + 64, pstRcEncParam->u8CQTable, sizeof(pstRcEncParam->u8CQTable));
    memcpy(pstTask->stQTableBuf.pVirAddr + 128, pstRcEncParam->u8CQTable, sizeof(pstRcEncParam->u8CQTable));
    VEN_MEM_FLUSH(pstTask->pJpeFlushFunc, pstTask->stQTableBuf.pVirAddr, 192);

    pstTask->stInputInfo.u8DeCompressEnable  = pstParams->u8CompressEnable;
    pstTask->stInputInfo.u32FrameIdx         = pstInOutBuf->u16FrameIndex;
    pstTask->stInputInfo.u16RingBufStartline = pstInOutBuf->u16RingStartLine;
    pstTask->stInputInfo.u16RingBufHeight    = pstInOutBuf->u16RingHeight;
    pstTask->stInputInfo.eInBufMode          = pstInOutBuf->eInputMode;

    if (pstParams->stJpeResolutionParams.eRawFormat == JPE_RAW_YUYV || pstParams->stJpeResolutionParams.eRawFormat == JPE_RAW_YVYU)
    {
        if (pstTask->stInputInfo.u8DeCompressEnable)
            pstTask->stInputInfo.u32Pitch = max(pstParams->stJpeResolutionParams.u32Width * 6 / 4, pstInOutBuf->u32Pitch);
        else
            pstTask->stInputInfo.u32Pitch = max(pstInOutBuf->u32Pitch / 2, pstParams->stJpeResolutionParams.u32Width);
    }
    else
    {
        if (pstTask->stInputInfo.u8DeCompressEnable)
            pstTask->stInputInfo.u32Pitch = max(pstParams->stJpeResolutionParams.u32Width * 3 / 4, pstInOutBuf->u32Pitch);
        else
            pstTask->stInputInfo.u32Pitch = max(pstParams->stJpeResolutionParams.u32Width, pstInOutBuf->u32Pitch);
    }

    switch (pstTask->stInputInfo.eInBufMode)
    {
        case VENC_INPUT_NORMAL:
            _DrvJpeCtxSetTaskInputNormal(pstTask, &pstParams->stJpeResolutionParams, pstInOutBuf);
            break;
        case VENC_INPUT_RING:
            _DrvJpeCtxSetTaskInputRing(pstTask, &pstParams->stJpeResolutionParams, pstInOutBuf);
            break;
        case VENC_INPUT_IMI:
            _DrvJpeCtxSetTaskInputIMI(pstTask, &pstParams->stJpeResolutionParams, pstInOutBuf);
            break;
        default:
            VEN_ERR("isn't uspport mode %d \n", pstTask->stInputInfo.eInBufMode);
            break;
    }
}

static inline void _DrvJpeCtxSetEncTaskUnused(JpeCtx_t *pstJpeCtx, ST_JpeEncTask *pstTask)
{
    pstTask->u8Used = 0;
}

static u32 _DrvJpeCtxEncHeader(JpeCtx_t *pstJpeCtx, void *pOutputAddr, u32 u32BufSize, u8 u8ReEncHeader)
{
    u32              u32Size;
    ST_JpeEncParams *pstJpeEncParams = &pstJpeCtx->stJpeEncParams[1];

    pstJpeCtx->stJpeHeaderMarker.u32Width           = pstJpeEncParams->stJpeResolutionParams.u32CropW;
    pstJpeCtx->stJpeHeaderMarker.u32Height          = pstJpeEncParams->stJpeResolutionParams.u32CropH;
    pstJpeCtx->stJpeHeaderMarker.u8Fmt              = 0;
    pstJpeCtx->stJpeHeaderMarker.u8RcMode           = pstJpeEncParams->stJpeRcParams.eRCMod;
    pstJpeCtx->stJpeHeaderMarker.u8QFactor          = pstJpeCtx->stRCEncParam.u8FrameQf;
    pstJpeCtx->stJpeHeaderMarker.bDefaultDriEnable  = 0;
    pstJpeCtx->stJpeHeaderMarker.u32RestartInterval = pstJpeEncParams->u32RestartInterval;
    pstJpeCtx->stJpeHeaderMarker.pu8YQTable         = pstJpeCtx->stRCEncParam.u8YQTable;
    pstJpeCtx->stJpeHeaderMarker.pu8CQTable         = pstJpeCtx->stRCEncParam.u8CQTable;
    pstJpeCtx->stJpeHeaderMarker.u32UserDataSize    = pstJpeEncParams->stUserDataParams.uUserDataSize;
    pstJpeCtx->stJpeHeaderMarker.pUserData =
        pstJpeEncParams->stUserDataParams.uUserDataSize ? pstJpeEncParams->stUserDataParams.pUserData : NULL;

    u32Size = DrvJpeMarkerEncHeader(&pstJpeCtx->stJpeHeaderMarker, pOutputAddr, u32BufSize, u8ReEncHeader);
    if (u32Size)
        VEN_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pOutputAddr, u32Size);

    return u32Size;
}

s32 DrvJpeCtxReset(JpeCtx_t *pstJpeCtx)
{
    int i;

    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
        pstJpeCtx->tEncTaskQueue[i].u8Used = 0;

    return 0;
}

s32 DrvJpeCtxEncodeFrame(JpeCtx_t *pstJpeCtx)
{
    u32                      u32ParamsOperation;
    ST_JpeEncTask *          pstEncTask;
    ST_JpeCtxInOutBufParams *pstInOutBuf   = &pstJpeCtx->stJpeCtxInOutBufParams;
    u32                      u32HeaderSize = 0;
    u8                       u8ReEncHeader = 0;
    u8                       u8Ret         = 0xFF;
    ST_JpeEncParams *        pstParams     = &pstJpeCtx->stJpeEncParams[1];
    u8                       u8QFactor;
    JpeDev_t *               pstJpeDev     = pstJpeCtx->pJpeDev;

    pstJpeCtx->stJpeCtxMonitor.u32FireIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    u32ParamsOperation = pstParams->u32ParamsOperation;

    pstEncTask = _DrvJpeCtxQueryUnusedEncTask(pstJpeCtx);
    if (!pstEncTask)
        goto out;

    if (u32ParamsOperation & (JPE_PARAMS_RESOLUTION | JPE_PARAMS_RC))
        _DrvJpeCtxInitRcModel(pstJpeCtx);

    u8QFactor                         = pstJpeCtx->stRCEncParam.u8FrameQf;
    pstJpeCtx->stRCEncParam.u8FrameQf = _DrvJpeCtxCaculateQFactor(pstJpeCtx);
    if (u8QFactor != pstJpeCtx->stRCEncParam.u8FrameQf || !pstJpeCtx->u64FrameNum)
    {
        _DrvJpeCtxSetQTable(&pstJpeCtx->stRCEncParam, &pstParams->stJpeRcParams);
        u8ReEncHeader = 1;
    }
    u8ReEncHeader |= u32ParamsOperation & JPE_PARAMS_REENC_HEADER;

    if (!pstParams->u8HeaderRemove || u8ReEncHeader)
    {
        if (pstJpeCtx->u8OneEsRingEnable)
            u32HeaderSize = _DrvJpeCtxEncHeader(pstJpeCtx, pstEncTask->stJpeHeaderBuffer.pVirAddr,
                                                pstEncTask->stJpeHeaderBuffer.uBufSize, u8ReEncHeader);
        else
            u32HeaderSize = _DrvJpeCtxEncHeader(pstJpeCtx, pstInOutBuf->stJpeOutBuffer.pVirAddr, pstInOutBuf->stJpeOutBuffer.uBufSize,
                                                u8ReEncHeader);
        if (!u32HeaderSize)
        {
            VEN_ERR("encode jpe header failed \n");
            _DrvJpeCtxSetEncTaskUnused(pstJpeCtx, pstEncTask);
            goto out;
        }
    }

    _DrvJpeCtxInitEncTask(pstJpeCtx, pstInOutBuf, u32HeaderSize, pstEncTask);

    pstJpeCtx->stJpeRegParams.u32JpeClkCycle[0]     = pstJpeDev->u32ClockCycle[0];
    pstJpeCtx->stJpeRegParams.u32JpeClkCycle[1]     = pstJpeDev->u32ClockCycle[1];
    pstJpeCtx->stJpeRegParams.u8JpeHandShakeEnable  = pstInOutBuf->u8HskEnable;
    pstJpeCtx->stJpeRegParams.u8JpeTimeOutIrqEnable = pstJpeDev->u8JpeTimeOutIrqEnable;
    pstJpeCtx->stJpeRegParams.u8JpeHwCycleEnable    = pstJpeDev->u8JpeHwCycleEnable;
    if (pstJpeCtx->u8OneEsRingEnable)
    {
        pstJpeCtx->stJpeRegParams.u32MagicNum             = JPE_BSP_RING_MAGIC;
        pstJpeCtx->stJpeRegParams.u64OneEsRingEntryMiuAddr = pstJpeCtx->stBspOutputRing.stEntryBuffer.uMiuAddr + JPE_BSP_RING_HW_ENTRY;
    }

    HalJpeOpsParseToRegTable(pstEncTask, pstParams, &pstJpeCtx->stJpeRegParams);
    if (DrvJpeDevEncFire(pstJpeCtx->pJpeDev, &pstJpeCtx->stJpeRegParams, pstEncTask))
    {
        _DrvJpeCtxSetEncTaskUnused(pstJpeCtx, pstEncTask);
        goto out;
    }

    pstJpeCtx->pCmdqInst       = pstEncTask->pCmdqInterface;
    pstJpeCtx->u32CmdqCmdCount = pstEncTask->u32CmdqCount;
    pstJpeCtx->pCmdqBuf        = ((JpeDev_t *)pstJpeCtx->pJpeDev)->pu64CmdqBuf;
    u8Ret                      = 0;

out:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32FireOut++;

    return u8Ret;
}

u64 DrvJpeCtxBspRingGetOutputStartAddr(JpeCtx_t *pstJpeCtx, ST_JpeEncTask *pstTask, u32 *pu32FrameSize, u64 *pu64OutEndAddr)
{
    u64                 u64OutAddr;
    ST_JpeDumpRegister *pstDumpReg = pstTask->stDumpRegBuf.pVirAddr;
    u64                 u64StartAddr;
    u64                 u64EndAddr;
    u64                 u64TotalSize;
    u32                 u32FrameSize;
    u32                 u32SizeBeforeRewind;
    u64                 u64LastSliceEndAddr;
    ST_BspOutputRing *  pstBspOutputRing = &pstJpeCtx->stBspOutputRing;

    u64StartAddr = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_OUTPUT_START_ADDR) << 4;
    u64EndAddr   = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_OUTPUT_END_ADDR) << 4;
    u64TotalSize = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_TOTALSIZE);
    u32FrameSize = pstTask->u32HeaderLen + u64TotalSize;
    u64OutAddr   = u64StartAddr;

    if (pstTask->eLastIrqState == CODEC_STATE_BSBUF_EMPTY || pstTask->eLastIrqState == CODEC_STATE_SLICE_DONE)
    {
        u64LastSliceEndAddr = (pstTask->u64StartAddrSwRecord + pstTask->u64HwLastSliceSize + 15) & ~(u64)15;
        if (u64LastSliceEndAddr >= pstBspOutputRing->u64EndAddr)
            u64LastSliceEndAddr += pstBspOutputRing->u64BaseAddr - pstBspOutputRing->u64EndAddr;
        if (u64LastSliceEndAddr >= u64EndAddr)
            u64OutAddr = u64LastSliceEndAddr;
    }
    else if (u64EndAddr + JPE_BSP_RING_UNIT - u64StartAddr != JPE_ALIGN_16(u32FrameSize))
    {
        u32SizeBeforeRewind = ((u32FrameSize - 1) & ~15) - (u32)(u64EndAddr - pstBspOutputRing->u64BaseAddr);
        u64OutAddr          = pstBspOutputRing->u64BaseAddr + (u32)(pstBspOutputRing->u32RingBufSize - u32SizeBeforeRewind);
    }

    if (pu32FrameSize)
        *pu32FrameSize = u32FrameSize;
    if (pu64OutEndAddr)
        *pu64OutEndAddr = u64EndAddr;

    return u64OutAddr;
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

    pstJpeCtx->stJpeCtxMonitor.u32DoneIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
    if (!pstTask)
    {
        VEN_ERR("call encode done but task is NULL! \n");
        goto out;
    }

    DrvJpeDevEncDone(pstJpeCtx->pJpeDev, pstTask->pCmdqInterface ? 1 : 0, pstTask->u8Droped);

    pstDumpReg = pstTask->stDumpRegBuf.pVirAddr;
    if (!pstDumpReg || !pstTask->stDumpRegBuf.uBufSize)
    {
        VEN_ERR("task dump reg is empty \n");
        goto unused;
    }

    u64IrqType = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_IRQ_TYPE);
    if (pstTask->u8Droped == 1)
    {
        s32Ret = CODEC_STATE_DROP_FRAME;
    }
    else if (u64IrqType & JPE_HAL_IRQ_FRAME_DONE)
    {
        u64TotalSize                    = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_TOTALSIZE);
        pstBitStreamInfo->u32HeaderLen  = pstTask->u32HeaderLen;
        pstBitStreamInfo->u8Qfactor     = pstTask->u8FrameQf;
        pstBitStreamInfo->u32OutputSize = pstTask->u32HeaderLen + u64TotalSize;
        if (pstJpeCtx->u8OneEsRingEnable)
            pstBitStreamInfo->u64OutMiuAddrFrameStart =
                DrvJpeCtxBspRingGetOutputStartAddr(pstJpeCtx, pstTask, NULL, &pstJpeCtx->u64OutMiuAddrFrameEnd);
        else
            pstBitStreamInfo->u64OutMiuAddrFrameStart = HalJpeOpsGetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_OUTPUT_START_ADDR) << 4;

        u32EncBit                         = u64TotalSize * 8;
        pstJpeCtx->stRCEncParam.u32EncBit = u32EncBit;
        if (pstJpeCtx->stJpeEncParams[1].stJpeRcParams.eRCMod != JPE_RCMOD_CQP)
            DrvJpeRcPicEnd(&pstJpeCtx->stRCEncParam.stRc, &pstJpeCtx->stRCEncParam.stSeq, 100 - pstJpeCtx->stRCEncParam.u8FrameQf,
                           u32EncBit, &s32FillerBytesSize);
        s32Ret = CODEC_STATE_DONE;
    }
    else
    {
        VEN_ERR("type = 0x%x call encode done with wrong type task=0x%llx, we know that enc done only support drop and done\n", u64IrqType,
                pstTask->u64FrmNum);
    }

unused:
    _DrvJpeCtxSetEncTaskUnused(pstJpeCtx, pstTask);

out:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32DoneOut++;

    return s32Ret;
}

s32 DrvJpeCtxEncodeCancel(JpeCtx_t *pstJpeCtx)
{
    ST_JpeEncTask *pstTask;

    pstJpeCtx->stJpeCtxMonitor.u32CancelIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
    if (!pstTask)
    {
        VEN_ERR("call cancel with empty task \n");
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return -1;
    }

    pstTask->u8Droped = 1;
    DrvJpeDevEncCancel(pstJpeCtx->pJpeDev, pstTask->pCmdqInterface ? 1 : 0);
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32CancelOut++;

    return 0;
}

codec_status_e DrvJpeCtxCheckInstanceStatus(JpeCtx_t *pstJpeCtx)
{
    ST_JpeEncTask *     pstTask;
    ST_JpeDumpRegister *pstDumpReg;
    u64                 u64IrqType;
    codec_status_e      eStatus = CODEC_STATE_BUSY;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
    if (!pstTask || !pstTask->u8Used)
    {
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return CODEC_STATE_IDLE;
    }

    pstDumpReg = pstTask->stDumpRegBuf.pVirAddr;
    if (!pstDumpReg || !pstTask->stDumpRegBuf.uBufSize)
    {
        VEN_ERR("dump register = %p, size = %d \n", pstDumpReg, pstTask->stDumpRegBuf.uBufSize);
        goto out;
    }

    VEN_MEM_FLUSH(pstTask->pJpeFlushFunc, pstDumpReg, pstTask->stDumpRegBuf.uBufSize);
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
        eStatus = CODEC_STATE_BSBUF_EMPTY;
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

out:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    return eStatus;
}
