#include "inc/drv_jpe_dev.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/ifado/jpe/inc/hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "inc/drv_jpe_ctx.h"

#define JPE_DEV_MAGIC_NUM     0x55aaaa55
#define JPE_DEV_MAX_CTX       64
#define JPE_DEV_CMDQ_BUF_SIZE 0x800

int DrvJpeDevClkForceSetBit(u8 u8On)
{
    return 0;
}

int DrvJpeDevRegister(JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx, u32 u32InstId)
{
    int s32Ret = -1;

    CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
    if (pstJpeDev->pJpeCtx[u32InstId] == NULL)
    {
        pstJpeDev->pJpeCtx[u32InstId] = pstJpeCtx;
        s32Ret                        = u32InstId;
    }
    CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);
    return s32Ret;
}

int DrvJpeDevUnregister(JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx)
{
    if (pstJpeDev == NULL || pstJpeCtx == NULL)
    {
        return -1;
    }
    CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
    pstJpeDev->pJpeCtx[pstJpeCtx->iIndex] = NULL;
    pstJpeCtx->pJpeDev                    = NULL;
    pstJpeCtx->iIndex                     = -1;
    CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);
    return 0;
}

JpeDev_t *DrvJpeDevCreate(u32 u32DevId)
{
    JpeDev_t *pstJpeDev = NULL;

    JPE_MEM_ALLOC(pstJpeDev, sizeof(JpeDev_t), 89);
    if (pstJpeDev == NULL)
    {
        VenLogE("MEM_ALLOC JpeDev_t fail\n");
        return NULL;
    }
    pstJpeDev->pstJpeIos = HalJpeIosAcquire();
    if (pstJpeDev->pstJpeIos == NULL)
    {
        VenLogE("Ios Acquire failed\n");
        goto fail;
    }
    JPE_MEM_ALLOC(pstJpeDev->pu64CmdqBuf, JPE_DEV_CMDQ_BUF_SIZE, 100);
    if (pstJpeDev->pu64CmdqBuf == NULL)
    {
        VenLogE("malloc cmdq buf failed\n");
        goto fail;
    }
    pstJpeDev->u32DevId         = u32DevId;
    pstJpeDev->s32MagicNum      = JPE_DEV_MAGIC_NUM;
    pstJpeDev->u32ClockCycle[0] = 0xff;
    pstJpeDev->u32ClockCycle[1] = 0xff;
    CamOsMutexInit(&pstJpeDev->stJpeDevMutex);
    CamOsMutexInit(&pstJpeDev->stStreamMutex);
    pstJpeDev->iDevUsers++;
    return pstJpeDev;

fail:
    if (pstJpeDev->pstJpeIos)
    {
        HalJpeIosRelease(pstJpeDev->pstJpeIos);
    }
    if (pstJpeDev->pu64CmdqBuf)
    {
        VEN_MEM_FREE(pstJpeDev->pu64CmdqBuf, 122);
    }
    VEN_MEM_FREE(pstJpeDev, 124);
    return NULL;
}

int DrvJpeDevDestroy(JpeDev_t *pstJpeDev)
{
    if (pstJpeDev == NULL)
    {
        VenLogE("pstJpeDev is NULL\n");
        return -1;
    }
    pstJpeDev->iDevUsers--;
    if (pstJpeDev->iDevUsers)
    {
        return -1;
    }
    CamOsMutexDestroy(&pstJpeDev->stJpeDevMutex);
    CamOsMutexDestroy(&pstJpeDev->stStreamMutex);
    HalJpeIosRelease(pstJpeDev->pstJpeIos);
    if (pstJpeDev->pu64CmdqBuf)
    {
        VEN_MEM_FREE(pstJpeDev->pu64CmdqBuf, 146);
    }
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
        VenLogW("%s, power off\n", __FUNCTION__);
        HalJpeIosMaskIrq(pstJpeDev->pstJpeIos);
        HalJpeIosResetHw(pstJpeDev->pstJpeIos);
        DrvJpeClkEnableClock(pstJpeDev, 0);
        pstJpeDev->u32ClkEnableRef = 0;
    }
    else
    {
        VenLogW("%s, clk disabled \n", __FUNCTION__);
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef--;

    for (s32CtxCnt = 0; s32CtxCnt < JPE_DEV_MAX_CTX; s32CtxCnt++)
    {
        pstJpeCtx = pstJpeDev->pJpeCtx[s32CtxCnt];
        if (pstJpeCtx)
        {
            DrvJpeCtxReset(pstJpeCtx);
        }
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
        if (pstJpeCtx == NULL)
        {
            continue;
        }
        for (i = 0; i < 2; i++)
        {
            if (pstJpeCtx->tEncTaskQueue[i].u8Used)
            {
                s32Ret = -1;
            }
        }
        if (s32Ret)
        {
            break;
        }
    }
    return s32Ret;
}

int DrvJpeDevPowerOn(JpeDev_t *pstJpeDev, u8 u8On, u8 u8TaskDrop)
{
    if (u8On)
    {
        if (!pstJpeDev->uClkEnabled)
        {
            DrvJpeClkEnableClock(pstJpeDev, 1);
        }
        pstJpeDev->u32ClkEnableRef++;
    }
    else
    {
        pstJpeDev->u32ClkEnableRef--;
        if (!pstJpeDev->u32ClkEnableRef && pstJpeDev->uClkEnabled && !u8TaskDrop)
        {
            DrvJpeClkEnableClock(pstJpeDev, 0);
        }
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
    {
        pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs = HalJpeIosGetHwFrameCycle(pstJpeDev->pstJpeIos) / (DrvJpeClkGetClock(pstJpeDev->u32DevId) / 1000);
    }
    else
    {
        pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs = 0;
    }
    DrvJpeDevPowerOn(pstJpeDev, 0, u8Droped);
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef--;
    return 0;
}

ST_JpeEncTask *DrvJpeDevGetHwTask(JpeDev_t *pstJpeDev, u32 u32CtxId)
{
    u32 u32TaskIdx = (JPE_IOS_READ(pstJpeDev->pstJpeIos->u64BaseAddr, 0x48) >> 8) & 3;

    if (u32CtxId >= JPE_DEV_MAX_CTX || pstJpeDev->pJpeCtx[u32CtxId] == NULL || u32TaskIdx >= 2)
    {
        return NULL;
    }
    return &pstJpeDev->pJpeCtx[u32CtxId]->tEncTaskQueue[u32TaskIdx];
}

int DrvJpeDevIsr(JpeDev_t *pstJpeDev, ST_JpeDevIsrInfo *pstJpeIsrInfo)
{
    HalJpeIosIsr(pstJpeDev->pstJpeIos, &pstJpeIsrInfo->u32CtxId, &pstJpeIsrInfo->eIrqSts, &pstJpeIsrInfo->u64PhyInAddr, &pstJpeIsrInfo->u64OutputStartAddr, &pstJpeIsrInfo->u32EncodeBufSize);

    if (pstJpeIsrInfo->eIrqSts == CODEC_STATE_BSBUF_EMPTY || pstJpeIsrInfo->eIrqSts == CODEC_STATE_SLICE_DONE || pstJpeIsrInfo->eIrqSts == CODEC_STATE_RING_FULL
        || pstJpeIsrInfo->eIrqSts == CODEC_STATE_HW_TIMEOUT)
    {
        pstJpeDev->eLastIrqState = pstJpeIsrInfo->eIrqSts;
    }
    else
    {
        pstJpeDev->eLastIrqState = CODEC_STATE_NULL;
    }
    if (pstJpeIsrInfo->eIrqSts == CODEC_STATE_RING_FULL || pstJpeIsrInfo->eIrqSts == CODEC_STATE_HW_TIMEOUT)
    {
        ST_JpeEncTask *pstTask = DrvJpeDevGetHwTask(pstJpeDev, pstJpeIsrInfo->u32CtxId);

        if (pstTask == NULL)
        {
            VenLogW("no task for ctx 0x%x\n", pstJpeIsrInfo->u32CtxId);
            return -1;
        }
        pstTask->u8Droped = 1;
    }
    return 0;
}

int DrvJpeDevAddOutBuff(JpeDev_t *pstJpeDev, u64 u64PhyOutAddr, u32 u32PhyOutSize, u32 *pu32CtxId)
{
    u32                u32CtxId        = HalJpeIosGetCurrCtxId(pstJpeDev->pstJpeIos);
    u64                u64HwObufEndAddr = HalJpeIosGetOutbufEndAddr(pstJpeDev->pstJpeIos);
    u64                u64DramBspRingReadAddr;
    JpeCtx_t *         pstJpeCtx;
    ST_BspRingHwEntry *pstBspRingEntry;

    if (u32CtxId >= JPE_DEV_MAX_CTX || pstJpeDev->pJpeCtx[u32CtxId] == NULL)
    {
        VenLogE("add buffer use invalid ctxid(%d)\n", u32CtxId);
        return -1;
    }
    if (pu32CtxId)
    {
        *pu32CtxId = u32CtxId;
    }
    pstJpeCtx = pstJpeDev->pJpeCtx[u32CtxId];
    if (pstJpeCtx->u8OneEsRingEnable)
    {
        if (pstJpeDev->eLastIrqState == CODEC_STATE_BSBUF_EMPTY)
        {
            pstBspRingEntry        = (ST_BspRingHwEntry *)((u8 *)pstJpeCtx->stBspOutputRing[0].stEntryBuffer.pVirAddr + 0x30);
            u64DramBspRingReadAddr = (u64)pstBspRingEntry->u32ReadPtr << 4;
            VenLogKmsg("buffer full, rp=0x%llx EndAd=0x%llx\n", u64DramBspRingReadAddr, u64HwObufEndAddr);
            return -1;
        }
        HalJpeIosAddBufTriggerHw(pstJpeDev->pstJpeIos);
        return 0;
    }
    if ((u64PhyOutAddr & 0xf) || (u32PhyOutSize & 0xf))
    {
        VenLogKmsg("Jpe AddOutBuff addr:0x%llx and size:0x%x need 16 align!\n", u64PhyOutAddr, u32PhyOutSize);
        return -1;
    }
    HalJpeIosAddOutBuf(pstJpeDev->pstJpeIos, u64PhyOutAddr, u32PhyOutSize);
    HalJpeIosAddBufTriggerHw(pstJpeDev->pstJpeIos);
    return 0;
}

int DrvJpeDevEncCancel(JpeDev_t *pstJpeDev, u8 u8Cmdq, s32 s32CtxId, u64 u64FrameNum)
{
    if (HalJpeIosGetCurrCtxId(pstJpeDev->pstJpeIos) == s32CtxId && (u64FrameNum & 0xff) == HalJpeIosGetCurrFrmReg(pstJpeDev->pstJpeIos))
    {
        HalJpeIosResetHw(pstJpeDev->pstJpeIos);
        if (u8Cmdq == 1)
        {
            HalJpeIosForceCmdqIrq(pstJpeDev->pstJpeIos, 1);
        }
        else
        {
            HalJpeIosResetFrameIdx(pstJpeDev->pstJpeIos);
        }
        return 0;
    }
    VenLogOut("cancel prev frm ctx:%d reg:%d frame:%lld reg:%d, ignore\n", s32CtxId, HalJpeIosGetCurrCtxId(pstJpeDev->pstJpeIos), u64FrameNum & 0xff, HalJpeIosGetCurrFrmReg(pstJpeDev->pstJpeIos));
    return -1;
}

int DrvJpeDevEncFire(JpeDev_t *pstJpeDev, ST_JpeRegParams *pstJpeRegParams, ST_JpeEncTask *pstEncTask)
{
    u64 *pu64CmdqBuf = NULL;
    u8   u8Cmdq;

    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef++;
    DrvJpeDevPowerOn(pstJpeDev, 1, 0);
    u8Cmdq = pstEncTask->pCmdqInterface != NULL;
    if (u8Cmdq)
    {
        pu64CmdqBuf = pstJpeDev->pu64CmdqBuf;
    }
    HalJpeIosEncFire(pstJpeDev->pstJpeIos, pstJpeRegParams, pu64CmdqBuf, &pstEncTask->u32CmdqCount);
    if (u8Cmdq)
    {
        CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
        pstJpeDev->s32StreamMutexRef--;
    }
    pstJpeDev->u8LoadQns = 0;
    return 0;
}

int DrvJpeDevSetBank(JpeDev_t *pstJpeDev, JpeRegIndex_t *pstJpeRegIndex)
{
    if (pstJpeRegIndex == NULL || pstJpeRegIndex->s32Id >= 2)
    {
        return -1;
    }
    pstJpeDev->pstJpeIos->u64BaseAddr = (u32)pstJpeRegIndex->base;
    return 0;
}

void DrvJpeDevDebugDump(JpeDev_t *pstJpeDev)
{
    HalJpeIosDebugDump(pstJpeDev->pstJpeIos->u64BaseAddr);
}
