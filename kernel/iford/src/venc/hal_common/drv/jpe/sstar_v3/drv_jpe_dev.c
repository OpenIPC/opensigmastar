#include "inc/drv_jpe_dev.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/iford/jpe/inc/hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "inc/drv_jpe_ctx.h"

#define JPE_DEV_MAGIC_NUM     0x55aaaa55
#define JPE_DEV_MAX_CTX       64
#define JPE_DEV_CMDQ_BUF_SIZE 0x800

static int _DrvJpeDevClkForceSetBit(u8 u8On)
{
    if (u8On == 0)
    {
        (*(volatile u16 *)0xFD2071A8) = (*(volatile u16 *)0xFD2071A8) | 0x80;
    }
    else
        (*(volatile u16 *)0xFD2071A8) = (*(volatile u16 *)0xFD2071A8) & 0xff7f;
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
    JpeDev_t *p0;
    JpeIos_t *pJVar1;
    char *pu8Fmt;
    u64 *p0_00;

    p0 = CamOsMemAlloc(0x2f8);
    if (p0 == NULL)
    {
        CamOsPrintf("[%s:%u] MemAlloc ERR\n","DrvJpeDevCreate",0x4e);
        VenLogE("MEM_ALLOC JpeDev_t fail\n");
    }
    else
    {
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
        CamOsMemset(p0,0,0x2f8);
        pJVar1 = HalJpeIosAcquire();
        p0->pstJpeIos = pJVar1;
        if (pJVar1 == NULL)
        {
            pu8Fmt = "Ios Acquire failed\n";
        }
        else
        {
            p0_00 = CamOsMemAlloc(0x800);
            p0->pu64CmdqBuf = p0_00;
            if (p0_00 == NULL)
            {
                CamOsPrintf("[%s:%u] MemAlloc ERR\n","DrvJpeDevCreate",0x59);
            }
            else
            {
                g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
                CamOsMemset(p0_00,0,0x800);
            }
            if (p0->pu64CmdqBuf != NULL)
            {
                p0->u32DevId = u32DevId;
                p0->s32MagicNum = 0x55aaaa55;
                CamOsMutexInit(&p0->stJpeDevMutex);
                CamOsMutexInit(&p0->stStreamMutex);
                p0->iDevUsers = p0->iDevUsers + 1;
                return p0;
            }
            pu8Fmt = "malloc cmdq buf failed\n";
        }
        VenLogE(pu8Fmt);
        if (p0->pstJpeIos != NULL)
            HalJpeIosRelease(p0->pstJpeIos);
        if (p0->pu64CmdqBuf != NULL)
        {
            CamOsMemRelease(p0->pu64CmdqBuf);
            p0->pu64CmdqBuf = NULL;
            g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
        }
        CamOsMemRelease(p0);
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
    }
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

int DrvJpeDevPowerOn(JpeDev_t *pstJpeDev, u8 u8On, u8 u8TaskDrop)
{
    u32 uVar1;

    if (u8On == 0)
    {
        uVar1 = pstJpeDev->u32ClkEnableRef - 1;
        pstJpeDev->u32ClkEnableRef = uVar1;
        if (((uVar1 == 0) && (pstJpeDev->uClkEnabled != 0)) && (u8TaskDrop == 0))
        {
            DrvJpeClkEnableClock(pstJpeDev,0);
            _DrvJpeDevClkForceSetBit(0);
        }
    }
    else
    {
        if (pstJpeDev->uClkEnabled == 0)
        {
            _DrvJpeDevClkForceSetBit(1);
            DrvJpeClkEnableClock(pstJpeDev,1);
        }
        pstJpeDev->u32ClkEnableRef = pstJpeDev->u32ClkEnableRef + 1;
    }
    return 0;
}

int DrvJpeDevEncDone(JpeDev_t *pstJpeDev, u8 u8Cmdq, u8 u8Droped)
{
    u32 a;
    u32 uVar1;

    if (u8Cmdq != 0)
    {
        CamOsMutexLock(&pstJpeDev->stStreamMutex);
        pstJpeDev->s32StreamMutexRef = pstJpeDev->s32StreamMutexRef + 1;
    }
    if (pstJpeDev->u8JpeHwCycleEnable == 0)
    {
        pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs = 0;
    }
    else
    {
        a = HalJpeIosGetHwFrameCycle(pstJpeDev->pstJpeIos);
        uVar1 = ((u32)(a) / (u32)(pstJpeDev->u32ClockRate / 1000));
        pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs = uVar1;
    }
    DrvJpeDevPowerOn(pstJpeDev,0,u8Droped);
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef = pstJpeDev->s32StreamMutexRef + -1;
    return 0;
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
        JpeCtx_t *     pstJpeCtx = pstJpeDev->pJpeCtx[pstJpeIsrInfo->u32CtxId];
        ST_JpeEncTask *pstTask   = &pstJpeCtx->tEncTaskQueue[(JPE_IOS_READ(pstJpeDev->pstJpeIos->u64BaseAddr, 0x48) >> 8) & 3];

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

    if (u32CtxId >= JPE_DEV_MAX_CTX)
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
