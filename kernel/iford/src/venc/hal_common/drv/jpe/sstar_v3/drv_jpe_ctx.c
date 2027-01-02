#include <linux/kernel.h>
#include "inc/drv_jpe_ctx.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/iford/jpe/inc/hal_jpe_ios.h"
#include "../../../hal/iford/jpe/inc/hal_jpe_ops.h"
#include "cam_os_wrapper.h"
#include "inc/drv_jpe_dev.h"
#include "inc/drv_jpe_marker.h"
#include "inc/drv_jpe_rc.h"

static void _DrvJpeCtxInitEncTask(JpeCtx_t *pstJpeCtx, ST_JpeCtxInOutBufParams *pstInOutBuf, u32 u32HeaderSize, ST_JpeEncTask *pstTask);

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
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14,
    21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53,
    60, 61, 54, 47, 55, 62, 63
};

const u32 _DrvJpeCtxGetAlignSize(JPE_QUERY_SIZE_TYPE_e eType);

unsigned char g_u8QnsTable[448] = {
    3, 5, 6, 7, 7, 8, 8, 9, 10, 10, 10, 11, 11, 12, 17, 17, 14, 16, 17, 18, 18, 19, 19, 20, 21, 21, 21, 22, 22,
    23, 28, 28, 25, 27, 28, 29, 29, 30, 30, 31, 32, 32, 32, 33, 33, 34, 39, 39, 36, 38, 39, 40, 40, 41, 41, 42,
    43, 43, 43, 44, 44, 45, 50, 50, 4, 7, 10, 11, 12, 13, 14, 14, 17, 18, 18, 18, 18, 18, 18, 18, 15, 18, 21, 22,
    23, 24, 25, 25, 28, 29, 29, 29, 29, 29, 29, 29, 26, 29, 32, 33, 34, 35, 36, 36, 39, 40, 40, 40, 40, 40, 40,
    40, 37, 40, 43, 44, 45, 46, 47, 47, 50, 51, 51, 51, 51, 51, 51, 51, 6, 10, 13, 15, 19, 19, 19, 19, 19, 19,
    19, 19, 19, 19, 19, 19, 17, 21, 24, 26, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 28, 32, 35, 37, 41,
    41, 41, 41, 41, 41, 41, 41, 41, 41, 41, 41, 39, 43, 46, 48, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52,
    3, 5, 6, 6, 7, 7, 8, 8, 9, 10, 10, 10, 10, 12, 15, 16, 13, 15, 16, 16, 17, 17, 18, 18, 19, 20, 20, 20, 20,
    22, 25, 26, 23, 25, 26, 26, 27, 27, 28, 28, 29, 30, 30, 30, 30, 32, 35, 36, 33, 35, 36, 36, 37, 37, 38, 38,
    39, 40, 40, 40, 40, 42, 45, 46, 5, 8, 10, 10, 11, 12, 13, 13, 18, 18, 18, 18, 18, 18, 18, 18, 15, 18, 20, 20,
    21, 22, 23, 23, 28, 28, 28, 28, 28, 28, 28, 28, 25, 28, 30, 30, 31, 32, 33, 33, 38, 38, 38, 38, 38, 38, 38,
    38, 35, 38, 40, 40, 41, 42, 43, 43, 48, 48, 48, 48, 48, 48, 48, 48, 7, 11, 13, 13, 19, 19, 19, 19, 19, 19,
    19, 19, 19, 19, 19, 19, 17, 21, 23, 23, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 27, 31, 33, 33, 39,
    39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 37, 41, 43, 43, 49, 49, 49, 49, 49, 49, 49, 49, 49, 49, 49, 49,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 56, 60, 56, 60, 56, 53, 56, 53, 53, 56, 53, 45, 50, 48, 45, 48, 50,
    45, 40, 43, 43, 40, 40, 43, 43, 40, 38, 38, 35, 32, 35, 38, 38, 33, 30, 27, 27, 30, 33, 26, 23, 21, 23, 26,
    20, 17, 17, 20, 14, 13, 14, 10, 10, 8
};

static void _DrvJpeCtxInitQns(JpeCtx_t *pstJpeCtx)
{
    void *p0;
    int (*UNRECOVERED_JUMPTABLE)(void *, u32);

    CamOsMemcpy(pstJpeCtx->stJpeQnsBuffer.pVirAddr,g_u8QnsTable,0x1c0);
    UNRECOVERED_JUMPTABLE = pstJpeCtx->stJpeEncParams.pJpeFlushFunc;
    p0 = pstJpeCtx->stJpeQnsBuffer.pVirAddr;
    if (UNRECOVERED_JUMPTABLE != NULL)
    {
        (*UNRECOVERED_JUMPTABLE)(p0,0x1c0);
        return;
    }
    CamOsMemFlush(p0,0x1c0);
}

const u32 _DrvJpeCtxGetAlignSize(JPE_QUERY_SIZE_TYPE_e eType)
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

static u32 _DrvJpeCtxSetRingEntry(ST_JpeBuffer *pstOutEsRingBuf, ST_BspOutputRing *pstBspOutputRing)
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
    uint64 uVar1;
    ST_JpeEncTask *pSVar2;
    void *pvVar3;
    u32 uVar4;
    u32 uVar5;
    u8 uVar6;
    u32 uVar7;
    int (*p_Var8)(void *, u32);
    E_CHANNEL_STATUS EVar9;
    int iVar10;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pSVar2 = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
    if (pSVar2 == NULL)
    {
        if (u8On == 1)
        {
            if (pstJpeCtx->eStreamOn == E_CHANNEL_STATUS_NONE)
            {
                if (pstInternalBuf != NULL)
                {
                    uVar4 = *(u32 *)((u8 *)pstInternalBuf + 0x4);
                    uVar1 = pstInternalBuf->uMiuAddr;
                    uVar7 = *(u32 *)((int)&pstInternalBuf->uMiuAddr + 4);
                    pstJpeCtx->stInternalBuf.pVirAddr = pstInternalBuf->pVirAddr;
                    *(u32 *)((u8 *)&(pstJpeCtx->stInternalBuf) + 0x4) = uVar4;
                    *(int *)&pstJpeCtx->stInternalBuf.uMiuAddr = (int)uVar1;
                    *(u32 *)((int)&pstJpeCtx->stInternalBuf.uMiuAddr + 4) = uVar7;
                    uVar4 = *(u32 *)((u8 *)pstInternalBuf + 0x14);
                    pstJpeCtx->stInternalBuf.uBufSize = pstInternalBuf->uBufSize;
                    *(u32 *)((u8 *)&(pstJpeCtx->stInternalBuf) + 0x14) = uVar4;
                    _DrvJpeCtxSetEncTaskBuf(pstJpeCtx,pstInternalBuf);
                }
                if ((pstOutEsRingBuf == NULL) || (pstOutEsRingBuf->uMiuAddr == 0))
                {
                    uVar6 = 0;
                }
                else
                {
                    _DrvJpeCtxSetRingEntry(pstOutEsRingBuf,pstJpeCtx->stBspOutputRing);
                    p_Var8 = pstJpeCtx->stJpeEncParams.pJpeFlushFunc;
                    uVar5 = pstJpeCtx->stBspOutputRing[0].stEntryBuffer.uBufSize;
                    pvVar3 = pstJpeCtx->stBspOutputRing[0].stEntryBuffer.pVirAddr;
                    if (p_Var8 == NULL)
                    {
                        CamOsMemFlush(pvVar3,uVar5);
                    }
                    else
                        (*p_Var8)(pvVar3,uVar5);
                    if ((pstTmpOutEsRingBuf != NULL) && (pstTmpOutEsRingBuf->uMiuAddr != 0))
                    {
                        _DrvJpeCtxSetRingEntry(pstTmpOutEsRingBuf,pstJpeCtx->stBspOutputRing + 1);
                        p_Var8 = pstJpeCtx->stJpeEncParams.pJpeFlushFunc;
                        uVar5 = pstJpeCtx->stBspOutputRing[1].stEntryBuffer.uBufSize;
                        pvVar3 = pstJpeCtx->stBspOutputRing[1].stEntryBuffer.pVirAddr;
                        if (p_Var8 == NULL)
                        {
                            CamOsMemFlush(pvVar3,uVar5);
                        }
                        else
                            (*p_Var8)(pvVar3,uVar5);
                    }
                    uVar6 = 1;
                }
                pstJpeCtx->u8OneEsRingEnable = uVar6;
                if (pstJpeCtx->stJpeQnsBuffer.pVirAddr != NULL)
                    _DrvJpeCtxInitQns(pstJpeCtx);
                EVar9 = E_CHANNEL_STATUS_INITED;
            }
            else
                EVar9 = E_CHANNEL_STATUS_ALREADY;
        }
        else
            EVar9 = E_CHANNEL_STATUS_OFF;
        pstJpeCtx->eStreamOn = EVar9;
        iVar10 = 0;
    }
    else
    {
        iVar10 = -1;
        VenLogE("make sure no encoding frame before call stream on/off");
    }
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    return iVar10;
}

static void _DrvJpeCtxInitParams(JpeCtx_t *pstJpeCtx, ST_JpeEncParams *pstEncParam)
{
    pstEncParam->stJpeRcParams.s32InitialDelay = 1000;
    pstEncParam->stJpeRcParams.s32BufLevel = 8;
    pstEncParam->stJpeRcParams.eRCMod = JPE_RCMOD_CQP;
    pstEncParam->stJpeRcParams.u8QFactor = 'F';
    pstEncParam->stJpeRcParams.u8MaxQFactor = 'c';
    pstEncParam->stJpeRcParams.u32BitRate = 20000000;
    pstEncParam->stJpeRcParams.u32FrmRateNum = 0;
    pstEncParam->stJpeRcParams.u8MinQFactor = 1;
    pstEncParam->stJpeRcParams.u32FrmRateDen = 1;
    pstEncParam->pJpeFlushFunc = *(void **)(*(int *)((int)pstJpeCtx->pJpeDev + 0x19c) + 0x14);
    pstEncParam->u32ParamsOperation = pstEncParam->u32ParamsOperation | 4;
}

int DrvJpeCtxUpdateBspRingReadPtr(JpeCtx_t *pstJpeCtx, u64 u64PhyAddr, u32 u32Size)
{
    u64 *puVar1;
    char *pu8Fmt;
    u32 uVar2;
    u32 uVar3;
    int iVar4;
    int (*p_Var5)(void *, u32);
    void *pvVar6;
    u32 uVar7;
    u32 v3;
    u32 uVar8;
    u32 uVar9;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pvVar6 = pstJpeCtx->stBspOutputRing[0].stEntryBuffer.pVirAddr;
    if (pstJpeCtx->u8OneEsRingEnable == 0)
    {
        pu8Fmt = "bsp ring disable, ignore \n";
    LAB_6002fed8:
        VenLogW(pu8Fmt);
    }
    else
    {
        if (pvVar6 == (void *)0xffffffd0)
        {
            pu8Fmt = "bsp ring entry is NULL \n";
            goto LAB_6002fed8;
        }
        uVar8 = pstJpeCtx->stBspOutputRing[0].u32RingBufSize;
        uVar9 = (u32Size + 0xf) & 0xfffffff0;
        uVar7 = pstJpeCtx->stBspOutputRing[0].u32ReadOffset + pstJpeCtx->stBspOutputRing[0].u32SizePendingReleased;
        v3 = uVar7 + 0x10;
        puVar1 = &pstJpeCtx->stBspOutputRing[0].u64BaseAddr;
        uVar2 = (u32)*puVar1;
        iVar4 = *(int *)((int)&pstJpeCtx->stBspOutputRing[0].u64BaseAddr + 4);
        if (uVar8 <= v3)
            v3 = v3 - uVar8;
        if (u64PhyAddr == (((u64)(u32)(iVar4 + (u32)((u32)(uVar2) + (u32)(v3) < (u32)(uVar2))) << 32) | (u32)(uVar2 + v3)))
        {
            if (uVar8 <= uVar7)
                uVar7 = uVar7 - uVar8;
            pstJpeCtx->stBspOutputRing[0].u32SizePendingReleased = 0;
            uVar3 = uVar7 + uVar9;
            if (uVar3 < uVar8)
            {
            LAB_6002ff7a:
                pstJpeCtx->stBspOutputRing[0].u32ReadOffset = uVar3;
            }
            else
            {
                pstJpeCtx->stBspOutputRing[0].u32ReadOffset = uVar3 - uVar8;
                if ((uVar9 - 0x20) + uVar7 < uVar8)
                {
                    pstJpeCtx->stBspOutputRing[0].u32SizePendingReleased = (uVar3 - uVar8) + 0x10;
                    uVar3 = uVar8 - 0x10;
                    goto LAB_6002ff7a;
                }
            }
            uVar7 = pstJpeCtx->stBspOutputRing[0].u32ReadOffset;
            *(u32 *)((int)pvVar6 + 0x38) = (uVar2 + uVar7) >> 4 | (iVar4 + (u32)((u32)(uVar2) + (u32)(uVar7) < (u32)(uVar2))) * 0x10000000;
            p_Var5 = pstJpeCtx->stJpeEncParams.pJpeFlushFunc;
            pvVar6 = pstJpeCtx->stBspOutputRing[0].stEntryBuffer.pVirAddr;
            if (p_Var5 == NULL)
            {
                CamOsMemFlush(pvVar6,0x40);
                iVar4 = 0;
            }
            else
            {
                (*p_Var5)(pvVar6,0x40);
                iVar4 = 0;
            }
            goto LAB_6002fee0;
        }
        VenLogE("inst-%d bsp read ptr params 0x%llx != (0x%llx + 0x%x)\n",pstJpeCtx->iIndex,u64PhyAddr, *puVar1,v3);
    }
    iVar4 = -1;
LAB_6002fee0:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    return iVar4;
}

ST_JpeEncTask *DrvJpeCtxGetCurrEncTask(JpeCtx_t *pstJpeCtx)
{
    int i;

    i = (pstJpeCtx->tEncTaskQueue[0].u64FrmNum >= pstJpeCtx->tEncTaskQueue[1].u64FrmNum) ? 1 : 0;
    if (!pstJpeCtx->tEncTaskQueue[i].u8Used)
    {
        i ^= 1;
        if (!pstJpeCtx->tEncTaskQueue[i].u8Used)
            return NULL;
    }
    return &pstJpeCtx->tEncTaskQueue[i];
}

JpeCtx_t *DrvJpeCtxAcquire(void *pstJpeDevHandle, u32 u32InstId)
{
    JpeCtx_t *pstJpeCtx;
    int iVar1;
    u32 uVar2;
    JpeDev_t *pstJpeDev_0 = pstJpeDevHandle;

    if (pstJpeDev_0 == NULL)
    {
        VenLogE("create JpeCtx failed pstJpeDev is NULL \n");
    }
    else
    {
        pstJpeCtx = CamOsMemCalloc(1,0x6d0);
        if (pstJpeCtx == NULL)
        {
            CamOsPrintf("[%s:%u] MemAlloc ERR\n","DrvJpeCtxAcquire",0x1f2);
            VenLogE("MEM_ALLC failed\n");
            return NULL;
        }
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
        CamOsMemset(pstJpeCtx,0,0x6d0);
        iVar1 = DrvJpeDevRegister(pstJpeDev_0,pstJpeCtx,u32InstId);
        if (-1 < iVar1)
        {
            CamOsMemset(pstJpeCtx,0,0x6d0);
            pstJpeCtx->pJpeDev = pstJpeDev_0;
            pstJpeCtx->iIndex = iVar1;
            uVar2 = pstJpeDev_0->u32DevId;
            pstJpeCtx->pstJpeRegParams = &pstJpeDev_0->stJpeRegParams;
            pstJpeCtx->u32DevId = uVar2;
            pstJpeCtx->u8OneEsRingEnable = 0;
            pstJpeCtx->eStreamOn = E_CHANNEL_STATUS_NONE;
            CamOsMutexInit(&pstJpeCtx->stJpeCtxMutex);
            CamOsMutexInit(&pstJpeCtx->stParamsMutex);
            DrvJpeMarkerInit(&pstJpeCtx->stJpeHeaderMarker);
            _DrvJpeCtxInitParams(pstJpeCtx,&pstJpeCtx->stJpeEncParams);
            return pstJpeCtx;
        }
        VenLogE("JpeDevRegister failed\n");
        CamOsMemRelease(pstJpeCtx);
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
    }
    return NULL;
}

s32 DrvJpeCtxRelease(JpeCtx_t *pstJpeCtx)
{
    ST_JpeEncTask *pSVar1;
    uint8 *p0;
    CamOsMutex_t *p0_00;

    if (pstJpeCtx == NULL)
    {
        VenLogE("release JpeCtx failed pstJpeCtx is NULL \n");
    }
    else
    {
        p0_00 = &pstJpeCtx->stJpeCtxMutex;
        CamOsMutexLock(p0_00);
        pSVar1 = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
        if (pSVar1 == NULL)
        {
            CamOsMutexUnlock(p0_00);
            CamOsMutexDestroy(p0_00);
            CamOsMutexDestroy(&pstJpeCtx->stParamsMutex);
            DrvJpeDevUnregister(pstJpeCtx->pJpeDev,pstJpeCtx);
            DrvJpeMarkerRelease(&pstJpeCtx->stJpeHeaderMarker);
            p0 = pstJpeCtx->stJpeEncParams.stUserDataParams.pUserData;
            if (p0 != NULL)
            {
                CamOsMemRelease(p0);
                pstJpeCtx->stJpeEncParams.stUserDataParams.pUserData = NULL;
                g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
            }
            CamOsMemRelease(pstJpeCtx);
            g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
            return 0;
        }
        VenLogE("release ctx(%d) with fired task \n",pstJpeCtx->iIndex);
        CamOsMutexUnlock(p0_00);
    }
    return -1;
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

static u8 _DrvJpeCtxCaculateQFactor(JpeCtx_t *pstJpeCtx)
{
    u8 bVar1;
    u32 s32Value;
    int iVar2;
    int s32TargetQFactor;
    int s32PicTargetBit;

    s32TargetQFactor = 0;
    s32PicTargetBit = 0;
    if (pstJpeCtx->stJpeEncParams.stJpeRcParams.eRCMod == JPE_RCMOD_CQP)
    {
        bVar1 = pstJpeCtx->stJpeEncParams.stJpeRcParams.u8QFactor;
    }
    else
    {
        DrvJpeRcPicInit(&pstJpeCtx->stRCEncParam.stRc,pstJpeCtx->stJpeCtxInOutBufParams.u32Gradient, &s32TargetQFactor,&s32PicTargetBit);
        bVar1 = 100 - (s8)s32TargetQFactor;
    }
    s32Value = (u32)bVar1;
    iVar2 = pstJpeCtx->stJpeEncParams.stJpeFrameCfgParams.iQfOffset;
    if (iVar2 != 0)
    {
        pstJpeCtx->stJpeEncParams.stJpeFrameCfgParams.iQfOffset = 0;
        s32Value = (s32Value - iVar2) & 0xff;
    }
    iVar2 = HalVcodecMathIntClip3(1,99,s32Value);
    return (u8)iVar2;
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
    _DrvJpeCtxSetEncTaskUnused(pstJpeCtx->tEncTaskQueue);
    _DrvJpeCtxSetEncTaskUnused(pstJpeCtx->tEncTaskQueue + 1);
    return 0;
}

s32 DrvJpeCtxEncodeFrame(JpeCtx_t *pstJpeCtx, void *pstTaskInfo)
{
    u8 uVar1;
    u8 uVar2;
    ST_JpeEncTask *pstTask;
    void *pOutputAddr;
    int iVar3;
    ST_JpeRegParams *pSVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    s32 sVar9;
    void *pvVar10;

    pvVar10 = pstJpeCtx->pJpeDev;
    pstJpeCtx->stJpeCtxMonitor.u32FireIn = pstJpeCtx->stJpeCtxMonitor.u32FireIn + 1;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    uVar8 = pstJpeCtx->stJpeEncParams.u32ParamsOperation;
    pstTask = _DrvJpeCtxQueryUnusedEncTask(pstJpeCtx);
    if (pstTask != NULL)
    {
        pstTask->pstTaskInfo = pstTaskInfo;
        if (((uVar8 & 6) != 0) && (pstJpeCtx->stJpeEncParams.stJpeRcParams.eRCMod != JPE_RCMOD_CQP))
            _DrvJpeCtxInitRcModel(pstJpeCtx);
        uVar1 = pstJpeCtx->stRCEncParam.u8FrameQf;
        uVar2 = _DrvJpeCtxCaculateQFactor(pstJpeCtx);
        pstJpeCtx->stRCEncParam.u8FrameQf = uVar2;
        if ((uVar2 == uVar1) && (pstJpeCtx->u64FrameNum != 0))
        {
            uVar6 = 0;
        }
        else
        {
            _DrvJpeCtxSetQTable(&pstJpeCtx->stRCEncParam,&pstJpeCtx->stJpeEncParams.stJpeRcParams);
            uVar6 = 1;
        }
        uVar6 = (uVar8 & 0x96) | uVar6;
        if ((pstJpeCtx->stJpeEncParams.u8HeaderRemove == 0) || (uVar6 != 0))
        {
            if (pstJpeCtx->u8OneEsRingEnable == 0)
            {
                uVar7 = pstJpeCtx->stJpeCtxInOutBufParams.stJpeOutBuffer.uBufSize;
                pOutputAddr = pstJpeCtx->stJpeCtxInOutBufParams.stJpeOutBuffer.pVirAddr;
            }
            else
            {
                uVar7 = pstTask->stJpeHeaderBuffer.uBufSize;
                pOutputAddr = pstTask->stJpeHeaderBuffer.pVirAddr;
            }
            uVar7 = _DrvJpeCtxEncHeader(pstJpeCtx,pOutputAddr,uVar7,(u8)uVar6);
            if (uVar7 != 0)
                goto LAB_6003034e;
            VenLogE("encode jpe header failed \n");
        }
        else
        {
            uVar7 = 0;
        LAB_6003034e:
            uVar8 = (u32)pstJpeCtx->u64FrameNum;
            iVar3 = *(int *)((int)&pstJpeCtx->u64FrameNum + 4);
            *(u32 *)&pstJpeCtx->u64FrameNum = uVar8 + 1;
            *(u32 *)((int)&pstJpeCtx->u64FrameNum + 4) = iVar3 + (u32)(0xfffffffe < uVar8);
            _DrvJpeCtxInitEncTask(pstJpeCtx,&pstJpeCtx->stJpeCtxInOutBufParams,uVar7,pstTask);
            CamOsMemset(pstJpeCtx->pstJpeRegParams,0,0xd8);
            pstJpeCtx->pstJpeRegParams->u32JpeClkCycle[0] = *(u32 *)((int)pvVar10 + 0x10);
            pstJpeCtx->pstJpeRegParams->u32JpeClkCycle[1] = *(u32 *)((int)pvVar10 + 0x14);
            pstJpeCtx->pstJpeRegParams->u8JpeHandShakeEnable = pstJpeCtx->stJpeCtxInOutBufParams.u8HskEnable;
            pstJpeCtx->pstJpeRegParams->u8RgnAttached = pstJpeCtx->stJpeCtxInOutBufParams.u8RgnAttached;
            pstJpeCtx->pstJpeRegParams->u8JpeTimeOutIrqEnable = *(u8 *)((int)pvVar10 + 0x2f1);
            pstJpeCtx->pstJpeRegParams->u8JpeHwCycleEnable = *(u8 *)((int)pvVar10 + 0x2f2);
            if (pstJpeCtx->u8OneEsRingEnable != 0)
            {
                pstJpeCtx->pstJpeRegParams->u32MagicNum = 0x55aaaa55;
                uVar8 = (u32)pstJpeCtx->stBspOutputRing[0].stEntryBuffer.uMiuAddr;
                pSVar4 = pstJpeCtx->pstJpeRegParams;
                iVar3 = *(int *)((int)&pstJpeCtx->stBspOutputRing[0].stEntryBuffer.uMiuAddr + 4);
                *(u32 *)&pSVar4->u64OneEsRingEntryMiuAddr = uVar8 + 0x30;
                *(u32 *)((int)&pSVar4->u64OneEsRingEntryMiuAddr + 4) = iVar3 + (u32)(0xffffffcf < uVar8);
            }
            pSVar4 = pstJpeCtx->pstJpeRegParams;
            uVar5 = *(u32 *)((int)&pstJpeCtx->stJpeQnsBuffer.uMiuAddr + 4);
            *(int *)&pSVar4->u64QnsTableMiuAddr = (int)pstJpeCtx->stJpeQnsBuffer.uMiuAddr;
            *(u32 *)((int)&pSVar4->u64QnsTableMiuAddr + 4) = uVar5;
            HalJpeOpsParseToRegTable(pstTask,&pstJpeCtx->stJpeEncParams,pstJpeCtx->pstJpeRegParams);
            iVar3 = DrvJpeDevEncFire(pstJpeCtx->pJpeDev,pstJpeCtx->pstJpeRegParams,pstTask);
            if (iVar3 == 0)
            {
                pstJpeCtx->pCmdqInst = pstTask->pCmdqInterface;
                pstJpeCtx->u32CmdqCmdCount = pstTask->u32CmdqCount;
                pvVar10 = *(void **)((int)pstJpeCtx->pJpeDev + 0x288);
                pstJpeCtx->stJpeEncParams.u32ParamsOperation = 0;
                pstJpeCtx->pCmdqBuf = pvVar10;
                sVar9 = 0;
                goto LAB_60030414;
            }
        }
        _DrvJpeCtxSetEncTaskUnused(pstTask);
    }
    sVar9 = 0xff;
LAB_60030414:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32FireOut = pstJpeCtx->stJpeCtxMonitor.u32FireOut + 1;
    return sVar9;
}

s32 DrvJpeCtxEncodeDone(JpeCtx_t *pstJpeCtx, ST_JpeBitStreamInfo *pstBitStreamInfo)
{
    ST_JpeEncTask *pstTask;
    int iVar1;
    u32 p1;
    E_JPE_RCMOD EVar2;
    u32 s32RealPicBit;
    s32 sVar3;
    JpeDev_t *pstJpeDev;
    ST_JpeDumpRegister *pstDumpReg;
    u64 uVar4;
    u64 uVar5;
    s32 s32FillerBytesSize;

    pstJpeDev = pstJpeCtx->pJpeDev;
    s32FillerBytesSize = 0;
    pstJpeCtx->stJpeCtxMonitor.u32DoneIn = pstJpeCtx->stJpeCtxMonitor.u32DoneIn + 1;
    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstTask = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
    if (pstTask == NULL)
    {
        sVar3 = 0xb;
        VenLogE("call encode done but task is NULL! \n");
        goto LAB_6003046c;
    }
    pstDumpReg = pstTask->stDumpRegBuf.pVirAddr;
    if ((pstDumpReg == NULL) || (p1 = pstTask->stDumpRegBuf.uBufSize, p1 == 0))
    {
        VenLogE("task dump reg is empty \n");
    LAB_60030564:
        sVar3 = 0xb;
    }
    else
    {
        if (pstTask->pJpeFlushFunc == NULL)
        {
            CamOsMemFlush(pstDumpReg,p1);
        }
        else
            (*pstTask->pJpeFlushFunc)(pstDumpReg,p1);
        uVar4 = HalJpeOpsGetDumpRegValue(pstDumpReg,E_DUMP_REG_COMMAND_IRQ_TYPE);
        if (pstTask->u8Droped == 1)
        {
            sVar3 = 7;
            VenLogW("Drop Frame Call Encode Done %llu, ctx:%d\n", pstTask->u64FrmNum, pstJpeCtx->iIndex);
        }
        else
        {
            if ((uVar4 & 1) == 0)
            {
                VenLogE("type = 0x%x call encode done with wrong type task=0x%llx, we know that enc done only support drop and done\n" ,(u32)uVar4 & 1,uVar4);
                goto LAB_60030564;
            }
            uVar4 = HalJpeOpsGetDumpRegValue(pstDumpReg,E_DUMP_REG_COMMAND_TOTALSIZE);
            pstBitStreamInfo->u32HeaderLen = pstTask->u32HeaderLen;
            pstBitStreamInfo->u8Qfactor = pstTask->u8FrameQf;
            pstBitStreamInfo->u32OutputSize = pstTask->u32HeaderLen + (int)uVar4;
            uVar5 = HalJpeOpsGetDumpRegValue(pstDumpReg,E_DUMP_REG_COMMAND_OUTPUT_START_ADDR);
            s32RealPicBit = (int)uVar4 << 3;
            pstBitStreamInfo->u64OutMiuAddrFrameStart = uVar5 << 4;
            EVar2 = pstJpeCtx->stJpeEncParams.stJpeRcParams.eRCMod;
            pstJpeCtx->stRCEncParam.u32EncBit = s32RealPicBit;
            if (EVar2 != JPE_RCMOD_CQP)
                DrvJpeRcPicEnd(&pstJpeCtx->stRCEncParam.stRc,&pstJpeCtx->stRCEncParam.stSeq, 100 - (u32)pstJpeCtx->stRCEncParam.u8FrameQf,s32RealPicBit, &s32FillerBytesSize);
            sVar3 = 2;
        }
    }
    _DrvJpeCtxSetEncTaskUnused(pstTask);
    iVar1 = DrvJpeDevCheckTaskUsed(pstJpeDev);
    if (iVar1 == 0)
        _HalJpeIosClearIrq(pstJpeDev->pstJpeIos,JPE_HAL_IRQ_ALL);
    DrvJpeDevEncDone(pstJpeCtx->pJpeDev,pstTask->pCmdqInterface != NULL,pstTask->u8Droped);
LAB_6003046c:
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32DoneOut = pstJpeCtx->stJpeCtxMonitor.u32DoneOut + 1;
    return sVar3;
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
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return -1;
    }
    s32Ret = DrvJpeDevEncCancel(pstJpeCtx->pJpeDev, pstTask->pCmdqInterface ? 1 : 0, pstJpeCtx->iIndex, pstTask->u64FrmNum);
    if (s32Ret == 0)
    {
        pstTask->u8Droped = 1;
    }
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
