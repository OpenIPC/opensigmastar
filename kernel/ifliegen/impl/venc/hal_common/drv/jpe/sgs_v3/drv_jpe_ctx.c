#include "drv_jpe_ctx.h"
#include "hal_math.h"
#include "hal_vcodec_common.h"
#include "mhve_def.h"
#include "hal_jpe_ios.h"
#include "hal_jpe_ops.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_dev.h"
#include "drv_jpe_marker.h"
#include "drv_jpe_rc.h"
#include "venc_macros.h"

#define JPE_MAX_ENC_TASK      2
#define JPE_BSP_RING_MAGIC    0x55AAAA55
#define JPE_BSP_RING_UNIT     16
#define JPE_BSP_RING_HW_ENTRY 0x30
#define JPE_ALIGN_16(x)       (((x) + 15) & ~15)
#define JPE_IFBC_MAX_MCU_BITS 0xFFF
#define JPE_MAX(a, b)         ((a) > (b) ? (a) : (b))
#define JPE_MIN(a, b)         ((a) < (b) ? (a) : (b))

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
    E_QUERY_SIZE_TYPE_ROI         = 5,
    E_QUERY_SIZE_TYPE_MAX         = 6,
} JPE_QUERY_SIZE_TYPE_e;

static const u8 g_gU8ZigZagIdx[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

unsigned char g_u8IfbcTable[2][4] = {{2, 4, 8, 12}, {2, 6, 10, 16}};

unsigned char g_u8QnsTable[448] = {
    0x03, 0x05, 0x06, 0x07, 0x07, 0x08, 0x08, 0x09, 0x0a, 0x0a, 0x0a, 0x0b, 0x0b, 0x0c, 0x11, 0x11,
    0x0e, 0x10, 0x11, 0x12, 0x12, 0x13, 0x13, 0x14, 0x15, 0x15, 0x15, 0x16, 0x16, 0x17, 0x1c, 0x1c,
    0x19, 0x1b, 0x1c, 0x1d, 0x1d, 0x1e, 0x1e, 0x1f, 0x20, 0x20, 0x20, 0x21, 0x21, 0x22, 0x27, 0x27,
    0x24, 0x26, 0x27, 0x28, 0x28, 0x29, 0x29, 0x2a, 0x2b, 0x2b, 0x2b, 0x2c, 0x2c, 0x2d, 0x32, 0x32,
    0x04, 0x07, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0e, 0x11, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12,
    0x0f, 0x12, 0x15, 0x16, 0x17, 0x18, 0x19, 0x19, 0x1c, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d,
    0x1a, 0x1d, 0x20, 0x21, 0x22, 0x23, 0x24, 0x24, 0x27, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
    0x25, 0x28, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x2f, 0x32, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33,
    0x06, 0x0a, 0x0d, 0x0f, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13,
    0x11, 0x15, 0x18, 0x1a, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e,
    0x1c, 0x20, 0x23, 0x25, 0x29, 0x29, 0x29, 0x29, 0x29, 0x29, 0x29, 0x29, 0x29, 0x29, 0x29, 0x29,
    0x27, 0x2b, 0x2e, 0x30, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34,
    0x03, 0x05, 0x06, 0x06, 0x07, 0x07, 0x08, 0x08, 0x09, 0x0a, 0x0a, 0x0a, 0x0a, 0x0c, 0x0f, 0x10,
    0x0d, 0x0f, 0x10, 0x10, 0x11, 0x11, 0x12, 0x12, 0x13, 0x14, 0x14, 0x14, 0x14, 0x16, 0x19, 0x1a,
    0x17, 0x19, 0x1a, 0x1a, 0x1b, 0x1b, 0x1c, 0x1c, 0x1d, 0x1e, 0x1e, 0x1e, 0x1e, 0x20, 0x23, 0x24,
    0x21, 0x23, 0x24, 0x24, 0x25, 0x25, 0x26, 0x26, 0x27, 0x28, 0x28, 0x28, 0x28, 0x2a, 0x2d, 0x2e,
    0x05, 0x08, 0x0a, 0x0a, 0x0b, 0x0c, 0x0d, 0x0d, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12,
    0x0f, 0x12, 0x14, 0x14, 0x15, 0x16, 0x17, 0x17, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c,
    0x19, 0x1c, 0x1e, 0x1e, 0x1f, 0x20, 0x21, 0x21, 0x26, 0x26, 0x26, 0x26, 0x26, 0x26, 0x26, 0x26,
    0x23, 0x26, 0x28, 0x28, 0x29, 0x2a, 0x2b, 0x2b, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
    0x07, 0x0b, 0x0d, 0x0d, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13,
    0x11, 0x15, 0x17, 0x17, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d,
    0x1b, 0x1f, 0x21, 0x21, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27,
    0x25, 0x29, 0x2b, 0x2b, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31,
    0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x38, 0x3c, 0x38, 0x3c, 0x38, 0x35,
    0x38, 0x35, 0x35, 0x38, 0x35, 0x2d, 0x32, 0x30, 0x2d, 0x30, 0x32, 0x2d, 0x28, 0x2b, 0x2b, 0x28,
    0x28, 0x2b, 0x2b, 0x28, 0x26, 0x26, 0x23, 0x20, 0x23, 0x26, 0x26, 0x21, 0x1e, 0x1b, 0x1b, 0x1e,
    0x21, 0x1a, 0x17, 0x15, 0x17, 0x1a, 0x14, 0x11, 0x11, 0x14, 0x0e, 0x0d, 0x0e, 0x0a, 0x0a, 0x08,
};

HAL_JPE_DEFS_EncTask_t *DRV_JPE_CTX_GetCurrEncTask(JpeCtx_t *pstJpeCtx);

static void _DRV_JPE_CTX_InitQns(JpeCtx_t *pstJpeCtx)
{
    HAL_JPE_DEFS_EncParams_t *pstJpeEncParams = &pstJpeCtx->stJpeEncParams;

    CamOsMemcpy(pstJpeCtx->stJpeQnsBuffer.pVirAddr, g_u8QnsTable, sizeof(g_u8QnsTable));
    JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstJpeCtx->stJpeQnsBuffer.pVirAddr, sizeof(g_u8QnsTable));
}

u32 DRV_JPE_CTX_GetAlignSize(JPE_QUERY_SIZE_TYPE_e eType)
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
            return 512;
        case E_QUERY_SIZE_TYPE_ROI:
            return 256;
        default:
            HAL_VCODEC_COMMON_VenLogW("GetAlignSize unknown type: %d\n", eType);
            return 0;
    }
}

static s32 _DRV_JPE_CTX_SetEncTaskBuf(JpeCtx_t *pstJpeCtx, HAL_JPE_DEFS_JpeBuffer_t *pstBuffer)
{
    int       i;
    u32       u32Offset            = 0;
    const u32 u32DumpRegSize       = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_DUMPREG);
    const u32 u32QtableSize        = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_QTABLE);
    const u32 u32BspOutputRingSize = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_ESRING_INFO);
    const u32 u32HeaderSize        = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_HEADER);
    const u32 u32QnsTableSize      = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_QNS);
    const u32 u32RoiBufSize        = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_ROI);

    if (pstBuffer->uBufSize == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("internal buffer size is 0 \n");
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

        pstJpeCtx->tEncTaskQueue[i].stJpeRoiBuf.pVirAddr = pstBuffer->pVirAddr + u32Offset;
        pstJpeCtx->tEncTaskQueue[i].stJpeRoiBuf.uMiuAddr = pstBuffer->uMiuAddr + u32Offset;
        pstJpeCtx->tEncTaskQueue[i].stJpeRoiBuf.uBufSize = u32RoiBufSize;
        u32Offset += u32RoiBufSize;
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
        HAL_VCODEC_COMMON_VenLogE("internal buffer isn't enough offset=0x%x buf size=0x%x\n", u32Offset, pstBuffer->uBufSize);
        return -1;
    }
    return 0;
}

static u32 _DRV_JPE_CTX_SetRingEntry(JpeCtx_t *pstJpeCtx, HAL_JPE_DEFS_JpeBuffer_t *pstOutEsRingBuf, DRV_JPE_CTX_BspOutputRing_t *pstBspOutputRing)
{
    HAL_JPE_DEFS_JpeBuffer_t *     pstEntryBuf = &pstBspOutputRing->stEntryBuffer;
    DRV_JPE_CTX_BspRingHwEntry_t *pstBspRingEntry;

    if (pstEntryBuf->pVirAddr == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("jpe bsp ring entry vir addr is null\n");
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

int DRV_JPE_CTX_StreamOn(JpeCtx_t *pstJpeCtx, u8 u8On, HAL_JPE_DEFS_JpeBuffer_t *pstInternalBuf, HAL_JPE_DEFS_JpeBuffer_t *pstOutEsRingBuf, HAL_JPE_DEFS_JpeBuffer_t *pstTmpOutEsRingBuf)
{
    HAL_JPE_DEFS_JpeBuffer_t *   pstBuffer;
    s32              s32Ret          = 0;
    HAL_JPE_DEFS_EncParams_t *pstJpeEncParams = &pstJpeCtx->stJpeEncParams;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (DRV_JPE_CTX_GetCurrEncTask(pstJpeCtx) != NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("make sure no encoding frame before call stream on/off");
        s32Ret = -1;
        goto exit;
    }

    if (u8On == 1)
    {
        if (pstJpeCtx->eStreamOn == E_CHANNEL_STATUS_NONE)
        {
            if (pstInternalBuf != NULL)
            {
                pstJpeCtx->stInternalBuf = *pstInternalBuf;
                s32Ret = _DRV_JPE_CTX_SetEncTaskBuf(pstJpeCtx, pstInternalBuf);
                if (s32Ret != 0)
                {
                    goto exit;
                }
            }
            if (pstOutEsRingBuf != NULL && pstOutEsRingBuf->uMiuAddr != 0)
            {
                pstBuffer = &pstJpeCtx->stBspOutputRing[0].stEntryBuffer;
                if (_DRV_JPE_CTX_SetRingEntry(pstJpeCtx, pstOutEsRingBuf, &pstJpeCtx->stBspOutputRing[0]) != 0)
                {
                    s32Ret = -1;
                    goto exit;
                }
                JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstBuffer->pVirAddr, pstBuffer->uBufSize);
                if (pstTmpOutEsRingBuf != NULL && pstTmpOutEsRingBuf->uMiuAddr != 0)
                {
                    pstBuffer = &pstJpeCtx->stBspOutputRing[1].stEntryBuffer;
                    _DRV_JPE_CTX_SetRingEntry(pstJpeCtx, pstTmpOutEsRingBuf, &pstJpeCtx->stBspOutputRing[1]);
                    JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstBuffer->pVirAddr, pstBuffer->uBufSize);
                }
                pstJpeCtx->u8OneEsRingEnable = 1;
            }
            else
            {
                pstJpeCtx->u8OneEsRingEnable = 0;
            }
            if (pstJpeCtx->stJpeQnsBuffer.pVirAddr != NULL)
            {
                _DRV_JPE_CTX_InitQns(pstJpeCtx);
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

exit:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    return s32Ret;
}

static void _DRV_JPE_CTX_InitParams(JpeCtx_t *pstJpeCtx, HAL_JPE_DEFS_EncParams_t *pstEncParam)
{
    HAL_JPE_DEFS_RcParams_t *pstRc = &pstEncParam->stJpeRcParams;

    pstRc->s32InitialDelay     = 1000;
    pstRc->s32BufLevel         = 8;
    pstRc->u8QFactor           = 70;
    pstRc->u8MaxQFactor        = 100;
    pstRc->u8MinQFactor        = 1;
    pstRc->u32FrmRateDen       = 1;
    pstRc->u32BitRate          = 20000000;
    pstRc->u32FrmRateNum       = 0;
    pstRc->eRCMod              = E_JPE_RCMOD_CQP;
    pstEncParam->pJpeFlushFunc = (int (*)(void *, u32))((DRV_JPE_DEV_JpeDev_t *)pstJpeCtx->pJpeDev)->pstJpeMMACB->Flush;
    pstEncParam->u32ParamsOperation |= JPE_PARAMS_RC;
}

int DRV_JPE_CTX_UpdateBspRingReadPtr(JpeCtx_t *pstJpeCtx, u64 u64PhyAddr, u32 u32Size)
{
    DRV_JPE_CTX_BspOutputRing_t * pstBspOutputRing;
    HAL_JPE_DEFS_JpeBuffer_t *     pstEntryBuf;
    HAL_JPE_DEFS_EncParams_t *  pstJpeEncParams  = &pstJpeCtx->stJpeEncParams;
    int                s32Ret           = 0;
    DRV_JPE_CTX_BspRingHwEntry_t *pstBspRingEntry;
    u32                u32Offset;
    u32                u32ThreshOffset;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (pstJpeCtx->u8UseTmpBspRing && !pstJpeCtx->u8IsTmpBspRingEmpty)
    {
        pstBspOutputRing = &pstJpeCtx->stBspOutputRing[1];
        pstEntryBuf      = &pstBspOutputRing->stEntryBuffer;
        pstBspRingEntry  = pstEntryBuf->pVirAddr + JPE_BSP_RING_HW_ENTRY;
        JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pstEntryBuf->pVirAddr, pstEntryBuf->uBufSize);
        u32Offset = pstBspOutputRing->u32ReadOffset + pstBspOutputRing->u32SizePendingReleased + JPE_BSP_RING_UNIT;
        if (u32Offset >= pstBspOutputRing->u32RingBufSize)
        {
            u32Offset -= pstBspOutputRing->u32RingBufSize;
        }
        if (pstBspRingEntry->u32WritePtr == (pstBspOutputRing->u64BaseAddr + u32Offset) >> 4)
        {
            pstJpeCtx->u8IsTmpBspRingEmpty = 1;
            pstBspOutputRing               = &pstJpeCtx->stBspOutputRing[0];
        }
    }
    else
    {
        pstBspOutputRing = &pstJpeCtx->stBspOutputRing[0];
    }
    pstEntryBuf     = &pstBspOutputRing->stEntryBuffer;
    pstBspRingEntry = pstEntryBuf->pVirAddr + JPE_BSP_RING_HW_ENTRY;
    if (!pstJpeCtx->u8OneEsRingEnable)
    {
        HAL_VCODEC_COMMON_VenLogW("bsp ring disable, ignore \n");
        s32Ret = -1;
        goto exit;
    }
    if (pstEntryBuf->pVirAddr == NULL)
    {
        HAL_VCODEC_COMMON_VenLogW("bsp ring entry is NULL \n");
        s32Ret = -1;
        goto exit;
    }

    u32Size   = JPE_ALIGN_16(u32Size);
    u32Offset = pstBspOutputRing->u32ReadOffset + pstBspOutputRing->u32SizePendingReleased + JPE_BSP_RING_UNIT;
    if (u32Offset >= pstBspOutputRing->u32RingBufSize)
    {
        u32Offset -= pstBspOutputRing->u32RingBufSize;
    }
    if (pstBspOutputRing->u64BaseAddr + u32Offset != u64PhyAddr)
    {
        HAL_VCODEC_COMMON_VenLogW("inst-%d bsp read ptr params 0x%llx != (0x%llx + 0x%x) try to release\n", pstJpeCtx->iIndex, u64PhyAddr, pstBspOutputRing->u64BaseAddr,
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

exit:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    return s32Ret;
}

HAL_JPE_DEFS_EncTask_t *DRV_JPE_CTX_GetCurrEncTask(JpeCtx_t *pstJpeCtx)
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

JpeCtx_t *DRV_JPE_CTX_Acquire(void *pstJpeDevHandle, u32 u32InstId)
{
    s32       s32Id;
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = pstJpeDevHandle;
    JpeCtx_t *pstJpeCtx;

    if (pstJpeDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("create JpeCtx failed pstJpeDev is NULL \n");
        return NULL;
    }

    VEN_MEM_ALLOC(pstJpeCtx, sizeof(JpeCtx_t), 529);
    if (pstJpeCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("MEM_ALLC failed\n");
        return NULL;
    }

    CamOsMemset(pstJpeCtx, 0, sizeof(JpeCtx_t));
    s32Id = DRV_JPE_DEV_Register(pstJpeDev, pstJpeCtx, u32InstId);
    if (s32Id < 0)
    {
        HAL_VCODEC_COMMON_VenLogE("DRV_JPE_DEV_Register failed\n");
        VEN_MEM_FREE(pstJpeCtx, 520);
        return NULL;
    }

    pstJpeCtx->pJpeDev           = pstJpeDev;
    pstJpeCtx->iIndex            = s32Id;
    pstJpeCtx->u32DevId          = pstJpeDev->u32DevId;
    pstJpeCtx->pstJpeRegParams   = &pstJpeDev->stJpeRegParams;
    pstJpeCtx->u8OneEsRingEnable = 0;
    pstJpeCtx->eStreamOn         = E_CHANNEL_STATUS_NONE;
    CamOsMutexInit(&pstJpeCtx->stJpeCtxMutex);
    CamOsMutexInit(&pstJpeCtx->stParamsMutex);
    if (DRV_JPE_MARKER_Init(&pstJpeCtx->stJpeHeaderMarker) != 0)
    {
        DRV_JPE_DEV_Unregister(pstJpeDev, pstJpeCtx);
        CamOsMutexDestroy(&pstJpeCtx->stJpeCtxMutex);
        CamOsMutexDestroy(&pstJpeCtx->stParamsMutex);
        VEN_MEM_FREE(pstJpeCtx, 520);
        return NULL;
    }
    _DRV_JPE_CTX_InitParams(pstJpeCtx, &pstJpeCtx->stJpeEncParams);
    return pstJpeCtx;
}

s32 DRV_JPE_CTX_Release(JpeCtx_t *pstJpeCtx)
{
    HAL_JPE_DEFS_UserDataParams_t *pstUserDataParams;

    if (pstJpeCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("release JpeCtx failed pstJpeCtx is NULL \n");
        return -1;
    }

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (DRV_JPE_CTX_GetCurrEncTask(pstJpeCtx) != NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("release ctx(%d) with fired task \n", pstJpeCtx->iIndex);
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return -1;
    }
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    CamOsMutexDestroy(&pstJpeCtx->stJpeCtxMutex);
    CamOsMutexDestroy(&pstJpeCtx->stParamsMutex);
    DRV_JPE_DEV_Unregister(pstJpeCtx->pJpeDev, pstJpeCtx);
    DRV_JPE_MARKER_Release(&pstJpeCtx->stJpeHeaderMarker);

    pstUserDataParams = &pstJpeCtx->stJpeEncParams.stUserDataParams;
    if (pstUserDataParams->pUserData != NULL)
    {
        VEN_MEM_FREE(pstUserDataParams->pUserData, 546);
    }
    VEN_MEM_FREE(pstJpeCtx, 548);
    return 0;
}

u32 DRV_JPE_CTX_QueryInternalBufferSize(void)
{
    int       i;
    u32       u32Size              = 0;
    const u32 u32DumpRegSize       = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_DUMPREG);
    const u32 u32QtableSize        = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_QTABLE);
    const u32 u32BspOutputRingSize = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_ESRING_INFO);
    const u32 u32HeaderSize        = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_HEADER);
    const u32 u32QnsTableSize      = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_QNS);
    const u32 u32RoiBufSize        = DRV_JPE_CTX_GetAlignSize(E_QUERY_SIZE_TYPE_ROI);

    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
    {
        u32Size += u32DumpRegSize + u32QtableSize + u32HeaderSize + u32RoiBufSize;
    }
    u32Size += u32BspOutputRingSize * 2;
    u32Size += u32QnsTableSize;
    return u32Size;
}

static void _DRV_JPE_CTX_UpdateInitQf(HAL_JPE_DEFS_RcParams_t *pstRcParams, HAL_JPE_DEFS_ResolutionParams_t *pstResParams, u8 u8UpateLv)
{
    const u64 u64Scale = 1 << 20;
    u64       u64ScalePerGopByteSize;
    u64       u64ScalePerPixelByte;
    u32       u32TotalPixel;
    u32       u32QfSlope;
    u32       u32QfIntercept;
    u32       u32Fps;
    u32       u32CalcQf;

    if (pstResParams->u32CropW && pstResParams->u32CropH)
    {
        u32TotalPixel = pstResParams->u32CropW * pstResParams->u32CropH;
    }
    else
    {
        u32TotalPixel = pstResParams->u32Width * pstResParams->u32Height;
    }
    if (u32TotalPixel == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("total pixel=%d when update init qf\n", u32TotalPixel);
        return;
    }
    if (pstResParams->eRawFormat == E_JPE_RAW_YUYV || pstResParams->eRawFormat == E_JPE_RAW_YVYU)
    {
        u32QfSlope     = 3985;
        u32QfIntercept = 7025;
    }
    else if (pstResParams->eRawFormat == E_JPE_RAW_N_V12 || pstResParams->eRawFormat == E_JPE_RAW_N_V21)
    {
        u32QfSlope     = 1782;
        u32QfIntercept = 23802;
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogE("raw fmt=%d when update init qf\n", pstResParams->eRawFormat);
        return;
    }
    if (pstRcParams->u32FrmRateNum >= pstRcParams->u32FrmRateDen)
    {
        u32Fps = pstRcParams->u32FrmRateNum / pstRcParams->u32FrmRateDen;
    }
    else
    {
        u32Fps = 1;
    }
    u64ScalePerGopByteSize = pstRcParams->u32BitRate * (u64Scale / 8);
    u64ScalePerPixelByte   = u64ScalePerGopByteSize / u32TotalPixel / u32Fps;
    if (u64ScalePerPixelByte > u32QfIntercept)
    {
        u32CalcQf = (u64ScalePerPixelByte - u32QfIntercept) / u32QfSlope;
    }
    else
    {
        u32CalcQf = 0;
    }
    pstRcParams->u8QFactor = HAL_MATH_UintClip3(HAL_MATH_UintMax(1, pstRcParams->u8MinQFactor), HAL_MATH_UintMin(75, pstRcParams->u8MaxQFactor), u32CalcQf);
}

static void _DRV_JPE_CTX_InitRcModel(JpeCtx_t *pstJpeCtx)
{
    HAL_JPE_DEFS_RcParams_t *        pstRc               = &pstJpeCtx->stJpeEncParams.stJpeRcParams;
    HAL_JPE_DEFS_ResolutionParams_t *pstResolutionParams = &pstJpeCtx->stJpeEncParams.stJpeResolutionParams;
    DRV_JPE_CTX_RcEncParams_t *      pstJpeRcEncParams   = &pstJpeCtx->stRCEncParam;

    if (pstRc->eRCMod != E_JPE_RCMOD_CBR && pstRc->eRCMod != E_JPE_RCMOD_VBR)
    {
        return;
    }

    _DRV_JPE_CTX_UpdateInitQf(pstRc, pstResolutionParams, 1);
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
    DRV_JPE_RC_Init(&pstJpeRcEncParams->stRc);
    DRV_JPE_RC_SeqInit(&pstJpeRcEncParams->stRc, &pstJpeRcEncParams->stSeq, pstJpeRcEncParams->s32BufLevel, JPE_PARAMS_RC);
}

static s32 _DRV_JPE_CTX_QFactor2Scale(s32 s32QFactor)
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

static void _DRV_JPE_CTX_SetQTable(DRV_JPE_CTX_RcEncParams_t *pstJpeRCEncParams, HAL_JPE_DEFS_RcParams_t *pstJpeRcParams)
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

    u32QScale = _DRV_JPE_CTX_QFactor2Scale(u8Qactor);
    for (i = 0; i < 64; i++)
    {
        u32Temp = (pu8YQtable[g_gU8ZigZagIdx[i]] * u32QScale + 50) / 100;
        if (u32Temp <= 1)
        {
            u32Temp = 1;
        }
        if (u32Temp > 255)
        {
            u32Temp = 255;
        }
        pstJpeRCEncParams->u8YQTable[i] = u32Temp;

        u32Temp = (pu8CQtable[g_gU8ZigZagIdx[i]] * u32QScale + 50) / 100;
        if (u32Temp <= 1)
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

static u8 _DRV_JPE_CTX_CaculateQFactor(JpeCtx_t *pstJpeCtx)
{
    HAL_JPE_DEFS_RcParams_t *         pstRc            = &pstJpeCtx->stJpeEncParams.stJpeRcParams;
    HAL_JPE_DEFS_FrameCfgParams_t *   pstFrameCfg      = &pstJpeCtx->stJpeEncParams.stJpeFrameCfgParams;
    int                      s32TargetQFactor = 0;
    int                      s32PicTargetBit  = 0;
    int                      s32Qp;
    DRV_JPE_CTX_RcEncParams_t *       pstJpeRcEncParams     = &pstJpeCtx->stRCEncParam;
    DRV_JPE_CTX_InOutBufParams_t *pstJpexInOutBufParams = &pstJpeCtx->stJpeCtxInOutBufParams;

    if (pstRc->eRCMod == E_JPE_RCMOD_CQP)
    {
        s32Qp = pstRc->u8QFactor;
    }
    else
    {
        DRV_JPE_RC_PicInit(&pstJpeRcEncParams->stRc, pstJpexInOutBufParams->u32Gradient, &s32TargetQFactor, &s32PicTargetBit);
        s32Qp = 100 - s32TargetQFactor;
    }
    if (pstFrameCfg->iQfOffset != 0)
    {
        s32Qp -= pstFrameCfg->iQfOffset;
        pstFrameCfg->iQfOffset = 0;
    }
    return HAL_MATH_IntClip3(1, 100, s32Qp);
}

static HAL_JPE_DEFS_EncTask_t *_DRV_JPE_CTX_QueryUnusedEncTask(JpeCtx_t *pstJpeCtx)
{
    HAL_JPE_DEFS_EncTask_t *pstTask = NULL;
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
        HAL_VCODEC_COMMON_VenLogE("Encqueue isn't enough\n");
        return NULL;
    }
    if (pstTask->stQTableBuf.pVirAddr == NULL || pstTask->stDumpRegBuf.pVirAddr == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("task isn't set qtable buf, internal buffer isn't set\n");
        return NULL;
    }
    pstTask->u8Used            = 1;
    pstTask->u32TaskIdx        = i;
    pstTask->u8OneEsRingEnable = pstJpeCtx->u8OneEsRingEnable;
    return pstTask;
}

static void _DRV_JPE_CTX_SetTaskInputNormal(HAL_JPE_DEFS_EncTask_t *pstTask, HAL_JPE_DEFS_ResolutionParams_t *pstParams, DRV_JPE_CTX_InOutBufParams_t *pstInOutBuf)
{
    u64 u64YOffset;
    u64 u64COffset;
    u8  u8CompressEnable = pstTask->stInputInfo.u8DeCompressEnable;

    pstTask->stInputInfo.stInBufY.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufC.pVirAddr = NULL;
    if (pstParams->eRawFormat == E_JPE_RAW_YUYV || pstParams->eRawFormat == E_JPE_RAW_YVYU)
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

static void _DRV_JPE_CTX_SetTaskInputRingImi(HAL_JPE_DEFS_EncTask_t *pstTask, HAL_JPE_DEFS_ResolutionParams_t *pstParams, DRV_JPE_CTX_InOutBufParams_t *pstInOutBuf)
{
    pstTask->stInputInfo.stInBufY.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufC.pVirAddr = NULL;
    pstTask->stInputInfo.stInBufY.uMiuAddr = pstInOutBuf->u64miuYInputAddr;
    if (pstParams->eRawFormat == E_JPE_RAW_N_V12 || pstParams->eRawFormat == E_JPE_RAW_N_V21)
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

static void _DRV_JPE_CTX_InitEncTask(JpeCtx_t *pstJpeCtx, DRV_JPE_CTX_InOutBufParams_t *pstInOutBuf, u32 u32HeaderSize, HAL_JPE_DEFS_EncTask_t *pstTask)
{
    DRV_JPE_DEV_JpeDev_t *        pstJpeDev     = pstJpeCtx->pJpeDev;
    HAL_JPE_DEFS_EncParams_t * pstParams     = &pstJpeCtx->stJpeEncParams;
    DRV_JPE_CTX_RcEncParams_t *pstRcEncParam = &pstJpeCtx->stRCEncParam;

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
    CamOsMemcpy(&pstTask->stResParam, &pstParams->stJpeResolutionParams, sizeof(HAL_JPE_DEFS_ResolutionParams_t));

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

    if (pstParams->stJpeResolutionParams.eRawFormat == E_JPE_RAW_YUYV || pstParams->stJpeResolutionParams.eRawFormat == E_JPE_RAW_YVYU)
    {
        if (pstTask->stInputInfo.u8DeCompressEnable)
        {
            pstTask->stInputInfo.u32Pitch = JPE_MAX(pstParams->stJpeResolutionParams.u32Width * 6 / 4, pstInOutBuf->u32Pitch);
        }
        else
        {
            pstTask->stInputInfo.u32Pitch = JPE_MAX(pstParams->stJpeResolutionParams.u32Width, pstInOutBuf->u32Pitch / 2);
        }
    }
    else
    {
        if (pstTask->stInputInfo.u8DeCompressEnable)
        {
            pstTask->stInputInfo.u32Pitch = JPE_MAX(pstParams->stJpeResolutionParams.u32Width * 3 / 4, pstInOutBuf->u32Pitch);
        }
        else
        {
            pstTask->stInputInfo.u32Pitch = JPE_MAX(pstParams->stJpeResolutionParams.u32Width, pstInOutBuf->u32Pitch);
        }
    }

    switch (pstTask->stInputInfo.eInBufMode)
    {
        case E_VENC_INPUT_NORMAL:
            _DRV_JPE_CTX_SetTaskInputNormal(pstTask, &pstParams->stJpeResolutionParams, pstInOutBuf);
            break;
        case E_VENC_INPUT_RING:
        case E_VENC_INPUT_IMI:
            _DRV_JPE_CTX_SetTaskInputRingImi(pstTask, &pstParams->stJpeResolutionParams, pstInOutBuf);
            break;
        default:
            HAL_VCODEC_COMMON_VenLogE("isn't uspport mode %d \n", pstTask->stInputInfo.eInBufMode);
            break;
    }
}

static void _DRV_JPE_CTX_SetEncTaskUnused(JpeCtx_t *pstJpeCtx, HAL_JPE_DEFS_EncTask_t *pstTask)
{
    pstTask->u8Used = 0;
}

static u32 _DRV_JPE_CTX_EncHeader(JpeCtx_t *pstJpeCtx, void *pOutputAddr, u32 u32BufSize, u8 u8ReEncHeader)
{
    u32              u32Size;
    HAL_JPE_DEFS_EncParams_t *pstJpeEncParams = &pstJpeCtx->stJpeEncParams;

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

    u32Size = DRV_JPE_MARKER_EncHeader(&pstJpeCtx->stJpeHeaderMarker, pOutputAddr, u32BufSize, u8ReEncHeader);
    if (u32Size != 0 && u32Size < u32BufSize)
    {
        JPE_MEM_FLUSH(pstJpeEncParams->pJpeFlushFunc, pOutputAddr, u32Size);
    }
    return u32Size;
}

s32 DRV_JPE_CTX_Reset(JpeCtx_t *pstJpeCtx)
{
    int                i;
    HAL_JPE_DEFS_JpeBuffer_t *     pstEntryBuf = NULL;
    DRV_JPE_CTX_BspRingHwEntry_t *pstBspRingEntry;
    u64                u64WriteAddr;

    if (pstJpeCtx->u8OneEsRingEnable)
    {
        u64WriteAddr = pstJpeCtx->u64ResetBspWritePtr << 4;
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
            HAL_VCODEC_COMMON_VenLogW("Invalid bsp write ptr 0x%llx\n", u64WriteAddr);
        }
        if (pstEntryBuf != NULL)
        {
            pstBspRingEntry              = pstEntryBuf->pVirAddr + JPE_BSP_RING_HW_ENTRY;
            pstBspRingEntry->u32WritePtr = pstJpeCtx->u64ResetBspWritePtr;
            JPE_MEM_FLUSH(pstJpeCtx->stJpeEncParams.pJpeFlushFunc, pstEntryBuf->pVirAddr, pstEntryBuf->uBufSize);
        }
    }
    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
    {
        _DRV_JPE_CTX_SetEncTaskUnused(pstJpeCtx, &pstJpeCtx->tEncTaskQueue[i]);
    }
    return 0;
}

s32 DRV_JPE_CTX_EncodeFrame(JpeCtx_t *pstJpeCtx, void *pstTaskInfo)
{
    u32                      u32ParamsOperation;
    HAL_JPE_DEFS_EncTask_t *          pstEncTask;
    DRV_JPE_CTX_InOutBufParams_t *pstInOutBuf   = &pstJpeCtx->stJpeCtxInOutBufParams;
    u32                      u32HeaderSize = 0;
    u8                       u8ReEncHeader = 0;
    u8                       u8Ret         = 0xFF;
    HAL_JPE_DEFS_EncParams_t *        pstParams     = &pstJpeCtx->stJpeEncParams;
    u8                       u8QFactor;
    DRV_JPE_DEV_JpeDev_t *               pstJpeDev = pstJpeCtx->pJpeDev;

    pstJpeCtx->stJpeCtxMonitor.u32FireIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    u32ParamsOperation = pstParams->u32ParamsOperation;

    pstEncTask = _DRV_JPE_CTX_QueryUnusedEncTask(pstJpeCtx);
    if (pstEncTask == NULL)
    {
        goto exit;
    }
    pstEncTask->pstTaskInfo = pstTaskInfo;

    if (u32ParamsOperation & (JPE_PARAMS_RESOLUTION | JPE_PARAMS_RC))
    {
        _DRV_JPE_CTX_InitRcModel(pstJpeCtx);
    }

    pstEncTask->u16RoiBitFlag = pstParams->stJpeRoiParams.u16RoiEnableBitMask;
    if (pstEncTask->u16RoiBitFlag)
    {
        CamOsMemcpy(pstEncTask->stJpeRoiBuf.pVirAddr, &pstParams->stJpeRoiParams, sizeof(HAL_JPE_DEFS_RoiParams_t));
        JPE_MEM_FLUSH(pstParams->pJpeFlushFunc, pstEncTask->stJpeRoiBuf.pVirAddr, pstEncTask->stJpeRoiBuf.uBufSize);
    }

    u8QFactor                         = pstJpeCtx->stRCEncParam.u8FrameQf;
    pstJpeCtx->stRCEncParam.u8FrameQf = _DRV_JPE_CTX_CaculateQFactor(pstJpeCtx);
    if (u8QFactor != pstJpeCtx->stRCEncParam.u8FrameQf || pstJpeCtx->u64FrameNum == 0 || (u32ParamsOperation & JPE_PARAMS_RC))
    {
        _DRV_JPE_CTX_SetQTable(&pstJpeCtx->stRCEncParam, &pstParams->stJpeRcParams);
        u8ReEncHeader = 1;
    }
    u8ReEncHeader |= u32ParamsOperation & JPE_PARAMS_REENC_HEADER;

    if (!pstParams->u8HeaderRemove || u8ReEncHeader)
    {
        if (pstJpeCtx->u8OneEsRingEnable)
        {
            u32HeaderSize = _DRV_JPE_CTX_EncHeader(pstJpeCtx, pstEncTask->stJpeHeaderBuffer.pVirAddr, pstEncTask->stJpeHeaderBuffer.uBufSize, u8ReEncHeader);
        }
        else
        {
            u32HeaderSize = _DRV_JPE_CTX_EncHeader(pstJpeCtx, pstInOutBuf->stJpeOutBuffer.pVirAddr, pstInOutBuf->stJpeOutBuffer.uBufSize, u8ReEncHeader);
        }
        if (u32HeaderSize == 0)
        {
            HAL_VCODEC_COMMON_VenLogE("encode jpe header failed \n");
            _DRV_JPE_CTX_SetEncTaskUnused(pstJpeCtx, pstEncTask);
            goto exit;
        }
    }

    if ((u32ParamsOperation & JPE_PARAMS_IFBC) && pstParams->stJpeIfbcParams.u8Enable)
    {
        uint8  u8AcForceZeroEndPos;
        uint32 u32McuCnt;
        uint64 u64TargetBits;

        u8QFactor = pstJpeCtx->stRCEncParam.u8FrameQf;
        if (u8QFactor < 30)
        {
            u8AcForceZeroEndPos = 0;
        }
        else if (u8QFactor < 50)
        {
            u8AcForceZeroEndPos = 1;
        }
        else if (u8QFactor < 75)
        {
            u8AcForceZeroEndPos = 2;
        }
        else
        {
            u8AcForceZeroEndPos = 3;
        }
        u32McuCnt = pstParams->stJpeResolutionParams.u32CropW * pstParams->stJpeResolutionParams.u32CropH;
        if (pstParams->stJpeResolutionParams.eRawFormat == E_JPE_RAW_YUYV || pstParams->stJpeResolutionParams.eRawFormat == E_JPE_RAW_YVYU)
        {
            u32McuCnt /= 128;
        }
        else
        {
            u32McuCnt /= 256;
        }
        if (!u32McuCnt || pstParams->stJpeIfbcParams.u32TargetSize <= u32HeaderSize)
        {
            HAL_VCODEC_COMMON_VenLogW("target size %u too small for the header, close ifbc\n", pstParams->stJpeIfbcParams.u32TargetSize);
            pstParams->stJpeIfbcParams.u8Enable = 0;
        }
        else
        {
            u64TargetBits = (uint64)(pstParams->stJpeIfbcParams.u32TargetSize - u32HeaderSize) * 8 / u32McuCnt;

            pstParams->stJpeIfbcParams.u16TargetBitsPerMcu  = JPE_MIN(u64TargetBits, JPE_IFBC_MAX_MCU_BITS);
            pstParams->stJpeIfbcParams.u8McuSmoothWin       = 6;
            pstParams->stJpeIfbcParams.u8AdjustSetupInc     = 5;
            pstParams->stJpeIfbcParams.u8AdjustSetupDec     = 3;
            pstParams->stJpeIfbcParams.u8AcForceZeroEndPosL = g_u8IfbcTable[0][u8AcForceZeroEndPos];
            pstParams->stJpeIfbcParams.u8AcForceZeroEndPosC = g_u8IfbcTable[1][u8AcForceZeroEndPos];
            pstParams->stJpeIfbcParams.u8BitsPerMcuThr      = pstParams->stJpeIfbcParams.u16TargetBitsPerMcu / 16;
            pstParams->stJpeIfbcParams.u32StartMcuPos       = u32McuCnt / 16;
        }
    }

    pstJpeCtx->u64FrameNum++;
    _DRV_JPE_CTX_InitEncTask(pstJpeCtx, pstInOutBuf, u32HeaderSize, pstEncTask);

    CamOsMemset(pstJpeCtx->pstJpeRegParams, 0, sizeof(HAL_JPE_DEFS_RegParams_t));
    pstJpeCtx->pstJpeRegParams->u32JpeClkCycle[0]     = pstJpeDev->u32ClockCycle[0];
    pstJpeCtx->pstJpeRegParams->u32JpeClkCycle[1]     = pstJpeDev->u32ClockCycle[1];
    pstJpeCtx->pstJpeRegParams->u8JpeHandShakeEnable  = pstInOutBuf->u8HskEnable;
    pstJpeCtx->pstJpeRegParams->u8RgnAttached         = pstInOutBuf->u8RgnAttached;
    pstJpeCtx->pstJpeRegParams->u8JpeTimeOutIrqEnable = pstJpeDev->u8JpeTimeOutIrqEnable;
    pstJpeCtx->pstJpeRegParams->u8JpeHwCycleEnable    = pstJpeDev->u8JpeHwCycleEnable;
    if (pstJpeCtx->u8OneEsRingEnable)
    {
        pstJpeCtx->pstJpeRegParams->u32MagicNum              = JPE_BSP_RING_MAGIC;
        pstJpeCtx->pstJpeRegParams->u64OneEsRingEntryMiuAddr = pstJpeCtx->stBspOutputRing[0].stEntryBuffer.uMiuAddr + JPE_BSP_RING_HW_ENTRY;
    }
    pstJpeCtx->pstJpeRegParams->u64QnsTableMiuAddr = pstJpeCtx->stJpeQnsBuffer.uMiuAddr;

    HAL_JPE_OPS_ParseToRegTable(pstEncTask, pstParams, pstJpeCtx->pstJpeRegParams);
    if (DRV_JPE_DEV_EncFire(pstJpeCtx->pJpeDev, pstJpeCtx->pstJpeRegParams, pstEncTask) != 0)
    {
        _DRV_JPE_CTX_SetEncTaskUnused(pstJpeCtx, pstEncTask);
        goto exit;
    }

    pstJpeCtx->pCmdqInst          = pstEncTask->pCmdqInterface;
    pstJpeCtx->u32CmdqCmdCount    = pstEncTask->u32CmdqCount;
    pstJpeCtx->pCmdqBuf           = ((DRV_JPE_DEV_JpeDev_t *)pstJpeCtx->pJpeDev)->pu64CmdqBuf;
    pstParams->u32ParamsOperation = 0;
    u8Ret                         = 0;

exit:
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32FireOut++;
    return u8Ret;
}

void DRV_JPE_CTX_EncodeAbort(JpeCtx_t *pstJpeCtx)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = pstJpeCtx->pJpeDev;
    int                   i;

    for (i = 0; i < JPE_MAX_ENC_TASK; i++)
    {
        HAL_JPE_DEFS_EncTask_t *pstTask = &pstJpeCtx->tEncTaskQueue[i];

        if (pstTask->u8Used && pstTask->u64FrmNum == pstJpeCtx->u64FrameNum)
        {
            _DRV_JPE_CTX_SetEncTaskUnused(pstJpeCtx, pstTask);
            pstJpeDev->u8LoadQns = 1;
            DRV_JPE_DEV_EncDone(pstJpeDev, 1, 0);
            break;
        }
    }
}

s32 DRV_JPE_CTX_EncodeDone(JpeCtx_t *pstJpeCtx, DRV_JPE_CTX_BitStreamInfo_t *pstBitStreamInfo)
{
    HAL_JPE_DEFS_EncTask_t *     pstTask;
    HAL_JPE_OPS_DumpRegister_t *pstDumpReg;
    u64                 u64IrqType;
    u64                 u64TotalSize;
    s32                 s32Ret             = E_CODEC_STATE_OTHERS;
    s32                 s32FillerBytesSize = 0;
    u32                 u32EncBit;
    DRV_JPE_DEV_JpeDev_t *          pstJpeDev = pstJpeCtx->pJpeDev;

    pstJpeCtx->stJpeCtxMonitor.u32DoneIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DRV_JPE_CTX_GetCurrEncTask(pstJpeCtx);
    if (pstTask == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("call encode done but task is NULL! \n");
        goto exit;
    }

    pstDumpReg = pstTask->stDumpRegBuf.pVirAddr;
    if (pstDumpReg == NULL || pstTask->stDumpRegBuf.uBufSize == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("task dump reg is empty \n");
        goto UNUSED;
    }
    JPE_MEM_FLUSH(pstTask->pJpeFlushFunc, pstDumpReg, pstTask->stDumpRegBuf.uBufSize);

    u64IrqType = HAL_JPE_OPS_GetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_IRQ_TYPE);
    if (pstTask->u8Droped == 1)
    {
        HAL_VCODEC_COMMON_VenLogW("Drop Frame Call Encode Done %llu, ctx:%d\n", pstTask->u64FrmNum, pstJpeCtx->iIndex);
        s32Ret = E_CODEC_STATE_DROP_FRAME;
    }
    else if (u64IrqType & E_JPE_HAL_IRQ_FRAME_DONE)
    {
        u64TotalSize                             = HAL_JPE_OPS_GetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_TOTALSIZE);
        pstBitStreamInfo->u32HeaderLen           = pstTask->u32HeaderLen;
        pstBitStreamInfo->u8Qfactor              = pstTask->u8FrameQf;
        pstBitStreamInfo->u32OutputSize          = pstTask->u32HeaderLen + u64TotalSize;
        pstBitStreamInfo->u64OutMiuAddrFrameStart = HAL_JPE_OPS_GetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_OUTPUT_START_ADDR) << 4;

        u32EncBit                         = u64TotalSize * 8;
        pstJpeCtx->stRCEncParam.u32EncBit = u32EncBit;
        if (pstJpeCtx->stJpeEncParams.stJpeRcParams.eRCMod != E_JPE_RCMOD_CQP)
        {
            DRV_JPE_RC_PicEnd(&pstJpeCtx->stRCEncParam.stRc, &pstJpeCtx->stRCEncParam.stSeq, 100 - pstJpeCtx->stRCEncParam.u8FrameQf, u32EncBit,
                           &s32FillerBytesSize);
        }
        pstJpeCtx->u64ResetBspWritePtr = HAL_JPE_OPS_GetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_OUTPUT_END_ADDR) + 1;
        s32Ret                           = E_CODEC_STATE_DONE;
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogE("jpe chn:%d Irqtype = 0x%llx in encode done  error u64FrmNum:0x%llx\n", pstJpeCtx->iIndex, u64IrqType,
                pstTask->u64FrmNum);
    }

UNUSED:
    _DRV_JPE_CTX_SetEncTaskUnused(pstJpeCtx, pstTask);
    if (!DRV_JPE_DEV_CheckTaskEmpty(pstJpeDev))
    {
        HAL_JPE_IOS_ClearIrq(pstJpeDev->pstJpeIos, E_JPE_HAL_IRQ_ALL);
    }
    DRV_JPE_DEV_EncDone(pstJpeCtx->pJpeDev, pstTask->pCmdqInterface ? 1 : 0, pstTask->u8Droped);

exit:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32DoneOut++;
    return s32Ret;
}

s32 DRV_JPE_CTX_EncodeCancel(JpeCtx_t *pstJpeCtx)
{
    s32            s32Ret;
    HAL_JPE_DEFS_EncTask_t *pstTask;

    pstJpeCtx->stJpeCtxMonitor.u32CancelIn++;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DRV_JPE_CTX_GetCurrEncTask(pstJpeCtx);
    if (pstTask == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("call cancel with empty task \n");
        s32Ret = -1;
        goto exit;
    }
    s32Ret = DRV_JPE_DEV_EncCancel(pstJpeCtx->pJpeDev, pstTask->pCmdqInterface ? 1 : 0, pstJpeCtx->iIndex, pstTask->u64FrmNum);
    if (s32Ret == 0)
    {
        pstTask->u8Droped = 1;
    }

exit:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32CancelOut++;
    return s32Ret;
}

codec_status_e DRV_JPE_CTX_CheckInstanceStatus(JpeCtx_t *pstJpeCtx)
{
    HAL_JPE_DEFS_EncTask_t *     pstTask;
    HAL_JPE_OPS_DumpRegister_t *pstDumpReg;
    u64                 u64IrqType;
    codec_status_e      eStatus = E_CODEC_STATE_BUSY;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DRV_JPE_CTX_GetCurrEncTask(pstJpeCtx);
    if (pstTask == NULL || !pstTask->u8Used)
    {
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return E_CODEC_STATE_IDLE;
    }

    pstDumpReg = pstTask->stDumpRegBuf.pVirAddr;
    if (pstDumpReg == NULL || pstTask->stDumpRegBuf.uBufSize == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("dump register = %p, size = %d \n", pstDumpReg, pstTask->stDumpRegBuf.uBufSize);
        goto exit;
    }
    JPE_MEM_FLUSH(pstTask->pJpeFlushFunc, pstDumpReg, pstTask->stDumpRegBuf.uBufSize);

    u64IrqType = HAL_JPE_OPS_GetDumpRegValue(pstDumpReg, E_DUMP_REG_COMMAND_IRQ_TYPE);
    if (pstTask->u8Droped == 1)
    {
        eStatus = E_CODEC_STATE_DROP_FRAME;
    }
    else if (u64IrqType & E_JPE_HAL_IRQ_FRAME_DONE)
    {
        eStatus = E_CODEC_STATE_DONE;
    }
    else if (u64IrqType & E_JPE_HAL_IRQ_BSPOBUF_RST)
    {
        eStatus = E_CODEC_STATE_SLICE_DONE;
    }
    else if (u64IrqType & E_JPE_HAL_IRQ_BSPOBUF_FULL)
    {
        eStatus = E_CODEC_STATE_BSBUF_EMPTY;
    }
    else if (u64IrqType & E_JPE_HAL_IRQ_TXIP_TIMEOUT)
    {
        pstTask->u8Droped = 1;
        eStatus           = E_CODEC_STATE_HW_TIMEOUT;
    }
    else if (u64IrqType & E_JPE_HAL_IRQ_IMI_OVERFLOW)
    {
        pstTask->u8Droped = 1;
        eStatus           = E_CODEC_STATE_RING_FULL;
    }

exit:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    return eStatus;
}
