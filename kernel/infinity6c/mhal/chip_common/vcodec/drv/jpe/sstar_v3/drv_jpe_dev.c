#include "cam_os_wrapper.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/jpe/inc/hal_jpe_ios.h"
#include "inc/drv_jpe_ctx.h"
#include "inc/drv_jpe_dev.h"
#include <linux/string.h>

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_KERN(fmt, args...) CamOsPrintf("\0017[ven-k][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_MEM_ALLOC(ptr, size)     \
    do                               \
    {                                \
        g_s32VenMemAllcReleaseCnt++; \
        ptr = CamOsMemAlloc(size);   \
        if (ptr)                     \
            memset(ptr, 0, size);    \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define JPE_DEV_MAGIC_NUM     0x55AAAA55
#define JPE_DEV_MAX_CTX       64
#define JPE_DEV_CMDQ_BUF_SIZE 2048
#define JPE_ALIGN_16(x)       (((x) + 15) & ~(u64)15)

extern int g_s32VenMemAllcReleaseCnt;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEV;

int  DrvJpeDevCheckTaskUsed(JpeDev_t *pstJpeDev);
int  DrvJpeDevPowerOn(JpeDev_t *pstJpeDev, u8 u8On, u8 u8TaskDrop);
void DrvJpeDevDebugDump(JpeDev_t *pstJpeDev);

int DrvJpeDevRegister(JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx)
{
    int i;
    u8  u8Found = 0;

    CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
    for (i = 0; i < JPE_DEV_MAX_CTX; i++)
    {
        if (!pstJpeDev->pJpeCtx[i])
        {
            pstJpeDev->pJpeCtx[i] = pstJpeCtx;
            u8Found               = 1;
            break;
        }
    }
    CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);

    return u8Found ? i : -1;
}

int DrvJpeDevUnregister(JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx)
{
    if (!pstJpeDev || !pstJpeCtx)
        return -1;

    CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
    pstJpeDev->pJpeCtx[pstJpeCtx->iIndex] = NULL;
    pstJpeCtx->pJpeDev                    = NULL;
    pstJpeCtx->iIndex                     = -1;
    CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);

    return 0;
}

JpeDev_t *DrvJpeDevCreate(u32 u32DevId)
{
    JpeDev_t *pstJpeDev;

    VEN_MEM_ALLOC(pstJpeDev, sizeof(JpeDev_t));
    if (!pstJpeDev)
    {
        VEN_ERR("MEM_ALLOC JpeDev_t fail\n");
        return NULL;
    }

    pstJpeDev->pstJpeIos = HalJpeIosAcquire();
    if (!pstJpeDev->pstJpeIos)
    {
        VEN_ERR("Ios Acquire failed\n");
        goto fail;
    }

    VEN_MEM_ALLOC(pstJpeDev->pu64CmdqBuf, JPE_DEV_CMDQ_BUF_SIZE);
    if (!pstJpeDev->pu64CmdqBuf)
    {
        VEN_ERR("malloc cmdq buf failed\n");
        goto fail;
    }

    pstJpeDev->u32DevId    = u32DevId;
    pstJpeDev->s32MagicNum = JPE_DEV_MAGIC_NUM;
    CamOsMutexInit(&pstJpeDev->stJpeDevMutex);
    CamOsMutexInit(&pstJpeDev->stStreamMutex);
    pstJpeDev->iDevUsers++;

    return pstJpeDev;

fail:
    if (pstJpeDev->pstJpeIos)
        HalJpeIosRelease(pstJpeDev->pstJpeIos);
    if (pstJpeDev->pu64CmdqBuf)
        VEN_MEM_FREE(pstJpeDev->pu64CmdqBuf);
    VEN_MEM_FREE(pstJpeDev);

    return NULL;
}

int DrvJpeDevDestroy(JpeDev_t *pstJpeDev)
{
    if (!pstJpeDev)
    {
        VEN_ERR("pstJpeDev is NULL\n");
        return -1;
    }

    pstJpeDev->iDevUsers--;
    if (pstJpeDev->iDevUsers)
        return -1;

    CamOsMutexDestroy(&pstJpeDev->stJpeDevMutex);
    CamOsMutexDestroy(&pstJpeDev->stStreamMutex);
    HalJpeIosRelease(pstJpeDev->pstJpeIos);
    if (pstJpeDev->pu64CmdqBuf)
        VEN_MEM_FREE(pstJpeDev->pu64CmdqBuf);

    return 0;
}

int DrvJpeDevReset(JpeDev_t *pstJpeDev)
{
    int       s32CtxCnt;
    JpeCtx_t *pstJpeCtx;

    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef++;
    if (pstJpeDev->uClkEnabled)
    {
        HalJpeIosMaskIrq(pstJpeDev->pstJpeIos);
        HalJpeIosResetHw(pstJpeDev->pstJpeIos);
        DrvJpeClkEnableClock(pstJpeDev, 0);
        pstJpeDev->u32ClkEnableRef = 0;
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef--;

    for (s32CtxCnt = 0; s32CtxCnt < JPE_DEV_MAX_CTX; s32CtxCnt++)
    {
        pstJpeCtx = pstJpeDev->pJpeCtx[s32CtxCnt];
        if (pstJpeCtx)
            DrvJpeCtxReset(pstJpeCtx);
    }

    return 0;
}

int DrvJpeDevCheckTaskUsed(JpeDev_t *pstJpeDev)
{
    JpeCtx_t *pstJpeCtx;
    int       s32CtxCnt;
    int       i;
    int       s32Ret = 0;

    for (s32CtxCnt = 0; s32CtxCnt < JPE_DEV_MAX_CTX; s32CtxCnt++)
    {
        pstJpeCtx = pstJpeDev->pJpeCtx[s32CtxCnt];
        if (!pstJpeCtx)
            continue;

        for (i = 0; i < 2; i++)
        {
            if (pstJpeCtx->tEncTaskQueue[i].u8Used)
                s32Ret = -1;
        }
        if (s32Ret)
            break;
    }

    return s32Ret;
}

inline int DrvJpeDevPowerOn(JpeDev_t *pstJpeDev, u8 u8On, u8 u8TaskDrop)
{
    if (u8On)
    {
        if (!pstJpeDev->uClkEnabled)
            DrvJpeClkEnableClock(pstJpeDev, 1);
        pstJpeDev->u32ClkEnableRef++;
    }
    else
    {
        pstJpeDev->u32ClkEnableRef--;
        if (!pstJpeDev->u32ClkEnableRef && pstJpeDev->uClkEnabled && !u8TaskDrop)
            DrvJpeClkEnableClock(pstJpeDev, 0);
    }

    return 0;
}

int DrvJpeDevEncDone(JpeDev_t *pstJpeDev, u8 u8Cmdq, u8 u8Droped)
{
    if (u8Cmdq)
    {
        CamOsMutexLock(&pstJpeDev->stStreamMutex);
        pstJpeDev->s32StreamMutexRef++;
    }

    if (pstJpeDev->u8JpeHwCycleEnable)
        pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs =
            HalJpeIosGetHwFrameCycle(pstJpeDev->pstJpeIos) / (DrvJpeClkGetClock(pstJpeDev->u32DevId) / 1000);
    else
        pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs = 0;

    DrvJpeDevPowerOn(pstJpeDev, 0, u8Droped);
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef--;

    return 0;
}

static inline void DrvJpeDevBspRingUpdateAddrInfo(JpeDev_t *pstJpeDev, ST_JpeDevIsrInfo *pstJpeIsrInfo)
{
    JpeCtx_t *        pstJpeCtx;
    ST_JpeEncTask *   pstTask;
    ST_BspOutputRing *pstBspOutputRing;
    u64               u64OutMiuAddrSliceStart = 0;
    u32               u32FrameSize            = 0;
    u64               u64LastSliceEndAddr;
    u64               u64CurrSliceEndAddr;

    if (pstJpeDev->eLastIrqState != CODEC_STATE_BSBUF_EMPTY && pstJpeDev->eLastIrqState != CODEC_STATE_SLICE_DONE)
        return;

    if (pstJpeIsrInfo->u32CtxId >= JPE_DEV_MAX_CTX || !pstJpeDev->pJpeCtx[pstJpeIsrInfo->u32CtxId])
        return;

    pstJpeCtx        = pstJpeDev->pJpeCtx[pstJpeIsrInfo->u32CtxId];
    pstTask          = &pstJpeCtx->tEncTaskQueue[(JPE_IOS_READ(pstJpeDev->pstJpeIos->u64BaseAddr, 0x48) >> 8) & 3];
    pstBspOutputRing = &pstJpeCtx->stBspOutputRing;

    u64LastSliceEndAddr = JPE_ALIGN_16(pstTask->u64StartAddrSwRecord + pstTask->u64HwLastSliceSize);
    if (u64LastSliceEndAddr >= pstBspOutputRing->u64EndAddr)
        u64LastSliceEndAddr += pstBspOutputRing->u64BaseAddr - pstBspOutputRing->u64EndAddr;
    u64CurrSliceEndAddr = HalJpeIosGetOutbufEndAddr(pstJpeDev->pstJpeIos);

    if (u64LastSliceEndAddr >= u64CurrSliceEndAddr)
    {
        if (pstTask->eLastIrqState == CODEC_STATE_BSBUF_EMPTY || pstTask->eLastIrqState == CODEC_STATE_SLICE_DONE)
        {
            u64OutMiuAddrSliceStart = u64LastSliceEndAddr;
        }
        else if (pstTask->eLastIrqState == CODEC_STATE_NULL)
        {
            if (!DrvJpeCtxGetCurrEncTask(pstJpeCtx))
            {
                VEN_ERR("DrvJpeCtxGetCurrEncTask is NULL! \n");
                return;
            }
            if (DrvJpeCtxGetCurrEncTask(pstJpeCtx) == pstTask)
                u64OutMiuAddrSliceStart = pstJpeCtx->u64OutMiuAddrFrameEnd;
            else
                DrvJpeCtxBspRingGetOutputStartAddr(pstJpeCtx, DrvJpeCtxGetCurrEncTask(pstJpeCtx), &u32FrameSize, &u64OutMiuAddrSliceStart);
            u64OutMiuAddrSliceStart += 16;
        }
        pstJpeIsrInfo->u64OutputStartAddr = u64OutMiuAddrSliceStart;
        pstJpeIsrInfo->u32EncodeBufSize += pstBspOutputRing->u64EndAddr - u64OutMiuAddrSliceStart;
    }

    pstTask->u64StartAddrSwRecord = pstJpeIsrInfo->u64OutputStartAddr;
    pstTask->u64HwLastSliceSize   = pstJpeIsrInfo->u32EncodeBufSize;
    pstTask->eLastIrqState        = pstJpeDev->eLastIrqState;
}

int DrvJpeDevIsr(JpeDev_t *pstJpeDev, ST_JpeDevIsrInfo *pstJpeIsrInfo)
{
    HalJpeIosIsr(pstJpeDev->pstJpeIos, &pstJpeIsrInfo->u32CtxId, &pstJpeIsrInfo->eIrqSts, &pstJpeIsrInfo->u64PhyInAddr,
                 &pstJpeIsrInfo->u64OutputStartAddr, &pstJpeIsrInfo->u32EncodeBufSize);

    if (pstJpeIsrInfo->eIrqSts == CODEC_STATE_BSBUF_EMPTY || pstJpeIsrInfo->eIrqSts == CODEC_STATE_SLICE_DONE
        || pstJpeIsrInfo->eIrqSts == CODEC_STATE_RING_FULL || pstJpeIsrInfo->eIrqSts == CODEC_STATE_HW_TIMEOUT)
        pstJpeDev->eLastIrqState = pstJpeIsrInfo->eIrqSts;
    else
        pstJpeDev->eLastIrqState = CODEC_STATE_NULL;

    if ((pstJpeIsrInfo->eIrqSts == CODEC_STATE_RING_FULL || pstJpeIsrInfo->eIrqSts == CODEC_STATE_HW_TIMEOUT)
        && pstJpeIsrInfo->u32CtxId < JPE_DEV_MAX_CTX && pstJpeDev->pJpeCtx[pstJpeIsrInfo->u32CtxId])
    {
        JpeCtx_t *     pstJpeCtx = pstJpeDev->pJpeCtx[pstJpeIsrInfo->u32CtxId];
        ST_JpeEncTask *pstTask   = &pstJpeCtx->tEncTaskQueue[(JPE_IOS_READ(pstJpeDev->pstJpeIos->u64BaseAddr, 0x48) >> 8) & 3];

        pstTask->u8Droped = 1;
    }

    if (JPE_IOS_READ(pstJpeDev->pstJpeIos->u64BaseAddr, 0x5a) & 1)
        DrvJpeDevBspRingUpdateAddrInfo(pstJpeDev, pstJpeIsrInfo);

    return 0;
}

int DrvJpeDevAddOutBuff(JpeDev_t *pstJpeDev, u64 u64PhyOutAddr, u32 u32PhyOutSize, u32 *pu32CtxId)
{
    u32                u32CtxId              = HalJpeIosGetCurrCtxId(pstJpeDev->pstJpeIos);
    u64                u64HwObufEndAddr      = HalJpeIosGetOutbufEndAddr(pstJpeDev->pstJpeIos);
    u64                u64DramBspRingReadAddr;
    JpeCtx_t *         pstJpeCtx;
    ST_BspRingHwEntry *pstBspRingEntry;

    if (u32CtxId >= JPE_DEV_MAX_CTX)
    {
        VEN_ERR("add buffer use invalid ctxid(%d)\n", u32CtxId);
        return -1;
    }

    if (pu32CtxId)
        *pu32CtxId = u32CtxId;

    pstJpeCtx = pstJpeDev->pJpeCtx[u32CtxId];
    if (pstJpeCtx->u8OneEsRingEnable)
    {
        pstBspRingEntry        = (ST_BspRingHwEntry *)((u8 *)pstJpeCtx->stBspOutputRing.stEntryBuffer.pVirAddr + 0x30);
        u64DramBspRingReadAddr = (u64)pstBspRingEntry->u32ReadPtr << 4;
        if (u64DramBspRingReadAddr == u64HwObufEndAddr && pstJpeDev->eLastIrqState == CODEC_STATE_BSBUF_EMPTY)
        {
            VEN_KERN("buffer full, no any space to continue, rptr=0x%llx\n", u64DramBspRingReadAddr);
            return -1;
        }
        HalJpeIosAddBufTriggerHw(pstJpeDev->pstJpeIos);
    }
    else
    {
        if ((u64PhyOutAddr & 0xF) || (u32PhyOutSize & 0xF))
        {
            VEN_KERN("Jpe AddOutBuff addr:0x%llx and size:0x%x need 16 align!\n", u64PhyOutAddr, u32PhyOutSize);
            return -1;
        }
        HalJpeIosAddOutBuf(pstJpeDev->pstJpeIos, u64PhyOutAddr, u32PhyOutSize);
        HalJpeIosAddBufTriggerHw(pstJpeDev->pstJpeIos);
    }

    return 0;
}

int DrvJpeDevEncCancel(JpeDev_t *pstJpeDev, u8 u8Cmdq)
{
    HalJpeIosResetHw(pstJpeDev->pstJpeIos);
    if (u8Cmdq == 1)
        HalJpeIosForceCmdqIrq(pstJpeDev->pstJpeIos, 1);
    else
        HalJpeIosResetFrameIdx(pstJpeDev->pstJpeIos);

    return 0;
}

int DrvJpeDevEncFire(JpeDev_t *pstJpeDev, ST_JpeRegParams *pstJpeRegParams, ST_JpeEncTask *pstEncTask)
{
    u64 *pu64CmdqBuf = NULL;
    u8   u8Cmdq      = 0;

    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef++;
    DrvJpeDevPowerOn(pstJpeDev, 1, 0);

    if (pstEncTask->pCmdqInterface)
    {
        u8Cmdq      = 1;
        pu64CmdqBuf = pstJpeDev->pu64CmdqBuf;
    }

    HalJpeIosEncFire(pstJpeDev->pstJpeIos, pstJpeRegParams, pu64CmdqBuf, &pstEncTask->u32CmdqCount);

    if (u8Cmdq)
    {
        CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
        pstJpeDev->s32StreamMutexRef--;
    }

    return 0;
}

int DrvJpeDevSetBank(JpeDev_t *pstJpeDev, JpeRegIndex_t *pstJpeRegIndex)
{
    if (!pstJpeRegIndex || pstJpeRegIndex->s32Id >= 2)
        return -1;

    pstJpeDev->pstJpeIos->u64BaseAddr = (u32)pstJpeRegIndex->base;

    return 0;
}

void DrvJpeDevDebugDump(JpeDev_t *pstJpeDev)
{
    HalJpeIosDebugDump(pstJpeDev->pstJpeIos->u64BaseAddr);
}
