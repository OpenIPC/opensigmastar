#include "drv_jpe_dev.h"
#include "hal_vcodec_common.h"
#include "hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_ctx.h"
#include "drv_jpe_clk.h"
#include "venc_init.h"
#include "venc_macros.h"

#define JPE_DEV_MAGIC_NUM     0x55aaaa55
#define JPE_DEV_MAX_CTX       64
#define JPE_DEV_MAX_TASK      2
#define JPE_DEV_CMDQ_BUF_SIZE 0x800

static int _DRV_JPE_DEV_ClkForceSetBit(u8 u8On)
{
    return 0;
}

int DRV_JPE_DEV_Register(DRV_JPE_DEV_JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx, u32 u32InstId)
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

int DRV_JPE_DEV_Unregister(DRV_JPE_DEV_JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx)
{
    if (pstJpeDev == NULL || pstJpeCtx == NULL)
    {
        return -1;
    }
    if (pstJpeCtx->iIndex < 0 || pstJpeCtx->iIndex >= JPE_DEV_MAX_CTX)
    {
        HAL_VCODEC_COMMON_VenLogE("invalid iIndex:%d\n", pstJpeCtx->iIndex);
        return -1;
    }
    CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
    pstJpeDev->pJpeCtx[pstJpeCtx->iIndex] = NULL;
    pstJpeCtx->pJpeDev                    = NULL;
    pstJpeCtx->iIndex                     = -1;
    CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);
    return 0;
}

DRV_JPE_DEV_JpeDev_t *DRV_JPE_DEV_Create(u32 u32DevId)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = NULL;

    JPE_MEM_ALLOC(pstJpeDev, sizeof(DRV_JPE_DEV_JpeDev_t), 87);
    if (pstJpeDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("MEM_ALLOC DRV_JPE_DEV_JpeDev_t fail\n");
        return NULL;
    }
    pstJpeDev->pstJpeIos = HAL_JPE_IOS_Acquire();
    if (pstJpeDev->pstJpeIos == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("Ios Acquire failed\n");
        goto fail;
    }
    JPE_MEM_ALLOC(pstJpeDev->pu64CmdqBuf, JPE_DEV_CMDQ_BUF_SIZE, 98);
    if (pstJpeDev->pu64CmdqBuf == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("malloc cmdq buf failed\n");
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
        HAL_JPE_IOS_Release(pstJpeDev->pstJpeIos);
    }
    if (pstJpeDev->pu64CmdqBuf)
    {
        VEN_MEM_FREE(pstJpeDev->pu64CmdqBuf, 122);
    }
    VEN_MEM_FREE(pstJpeDev, 124);
    return NULL;
}

int DRV_JPE_DEV_Destroy(DRV_JPE_DEV_JpeDev_t *pstJpeDev)
{
    if (pstJpeDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("pstJpeDev is NULL\n");
        return -1;
    }
    pstJpeDev->iDevUsers--;
    if (pstJpeDev->iDevUsers)
    {
        return -1;
    }
    CamOsMutexDestroy(&pstJpeDev->stJpeDevMutex);
    CamOsMutexDestroy(&pstJpeDev->stStreamMutex);
    HAL_JPE_IOS_Release(pstJpeDev->pstJpeIos);
    if (pstJpeDev->pu64CmdqBuf)
    {
        VEN_MEM_FREE(pstJpeDev->pu64CmdqBuf, 146);
    }
    return 0;
}

int DRV_JPE_DEV_Reset(DRV_JPE_DEV_JpeDev_t *pstJpeDev)
{
    int       s32CtxCnt;
    JpeCtx_t *pstJpeCtx;

    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef++;
    if (pstJpeDev->uClkEnabled)
    {
        HAL_VCODEC_COMMON_VenLogW("%s, power off\n", __FUNCTION__);
        HAL_JPE_IOS_MaskIrq(pstJpeDev->pstJpeIos);
        HAL_JPE_IOS_ResetHw(pstJpeDev->pstJpeIos);
        DRV_JPE_CLK_Enable(pstJpeDev, 0);
        pstJpeDev->u32ClkEnableRef = 0;
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogW("%s, clk disabled \n", __FUNCTION__);
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef--;

    for (s32CtxCnt = 0; s32CtxCnt < JPE_DEV_MAX_CTX; s32CtxCnt++)
    {
        pstJpeCtx = pstJpeDev->pJpeCtx[s32CtxCnt];
        if (pstJpeCtx)
        {
            DRV_JPE_CTX_Reset(pstJpeCtx);
        }
    }
    return 0;
}

int DRV_JPE_DEV_CheckTaskEmpty(DRV_JPE_DEV_JpeDev_t *pstJpeDev)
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
                break;
            }
        }
        if (s32Ret)
        {
            break;
        }
    }
    return s32Ret;
}

int DRV_JPE_DEV_PowerOn(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u8 u8On, u8 u8TaskDrop)
{
    if (u8On)
    {
        if (!pstJpeDev->uClkEnabled)
        {
            DRV_JPE_CLK_Enable(pstJpeDev, 1);
        }
        pstJpeDev->u32ClkEnableRef++;
    }
    else
    {
        pstJpeDev->u32ClkEnableRef--;
        if (!pstJpeDev->u32ClkEnableRef && pstJpeDev->uClkEnabled && !u8TaskDrop)
        {
            DRV_JPE_CLK_Enable(pstJpeDev, 0);
        }
    }
    return 0;
}

int DRV_JPE_DEV_EncDone(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u8 u8Cmdq, u8 u8Droped)
{
    if (u8Cmdq)
    {
        CamOsMutexLock(&pstJpeDev->stStreamMutex);
        pstJpeDev->s32StreamMutexRef++;
    }
    if (pstJpeDev->u8JpeHwCycleEnable)
    {
        pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs = _HAL_JPE_IOS_GetHwFrameCycle(pstJpeDev->pstJpeIos) / (pstJpeDev->u32ClockRate / 1000);
    }
    else
    {
        pstJpeDev->stJpeDevMonitor.u32FrameHwCostMs = 0;
    }
    DRV_JPE_DEV_PowerOn(pstJpeDev, 0, u8Droped);
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef--;
    return 0;
}

HAL_JPE_DEFS_EncTask_t *DRV_JPE_DEV_GetHwTask(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u32 u32CtxId)
{
    u32 u32TaskIdx = (JPE_IOS_READ(pstJpeDev->pstJpeIos->u64BaseAddr, 0x48) >> 8) & 3;

    if (u32CtxId >= JPE_DEV_MAX_CTX || pstJpeDev->pJpeCtx[u32CtxId] == NULL || u32TaskIdx >= JPE_DEV_MAX_TASK)
    {
        return NULL;
    }
    return &pstJpeDev->pJpeCtx[u32CtxId]->tEncTaskQueue[u32TaskIdx];
}

int DRV_JPE_DEV_Isr(DRV_JPE_DEV_JpeDev_t *pstJpeDev, DRV_JPE_DEV_IsrInfo_t *pstJpeIsrInfo)
{
    HAL_JPE_IOS_Isr(pstJpeDev->pstJpeIos, &pstJpeIsrInfo->u32CtxId, &pstJpeIsrInfo->eIrqSts, &pstJpeIsrInfo->u64PhyInAddr, &pstJpeIsrInfo->u64OutputStartAddr, &pstJpeIsrInfo->u32EncodeBufSize);

    if (pstJpeIsrInfo->eIrqSts == E_CODEC_STATE_BSBUF_EMPTY || pstJpeIsrInfo->eIrqSts == E_CODEC_STATE_SLICE_DONE || pstJpeIsrInfo->eIrqSts == E_CODEC_STATE_RING_FULL
        || pstJpeIsrInfo->eIrqSts == E_CODEC_STATE_HW_TIMEOUT || pstJpeIsrInfo->eIrqSts == E_CODEC_STATE_BSBUF_OVERFLOW)
    {
        pstJpeDev->eLastIrqState = pstJpeIsrInfo->eIrqSts;
    }
    else
    {
        pstJpeDev->eLastIrqState = E_CODEC_STATE_NULL;
    }
    if (pstJpeIsrInfo->eIrqSts == E_CODEC_STATE_RING_FULL || pstJpeIsrInfo->eIrqSts == E_CODEC_STATE_HW_TIMEOUT)
    {
        HAL_JPE_DEFS_EncTask_t *pstTask = DRV_JPE_DEV_GetHwTask(pstJpeDev, pstJpeIsrInfo->u32CtxId);

        if (pstTask == NULL)
        {
            HAL_VCODEC_COMMON_VenLogW("no task for ctx 0x%x\n", pstJpeIsrInfo->u32CtxId);
            return -1;
        }
        pstTask->u8Droped = 1;
    }
    return 0;
}

int DRV_JPE_DEV_AddOutBuff(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u64 u64PhyOutAddr, u32 u32PhyOutSize, u32 *pu32CtxId)
{
    u32                u32CtxId        = _HAL_JPE_IOS_GetCurrCtxId(pstJpeDev->pstJpeIos);
    u64                u64HwObufEndAddr = _HAL_JPE_IOS_GetOutbufEndAddr(pstJpeDev->pstJpeIos);
    u64                u64DramBspRingReadAddr;
    JpeCtx_t *         pstJpeCtx;
    DRV_JPE_CTX_BspRingHwEntry_t *pstBspRingEntry;

    if (u32CtxId >= JPE_DEV_MAX_CTX || pstJpeDev->pJpeCtx[u32CtxId] == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("add buffer use invalid ctxid(%d)\n", u32CtxId);
        return -1;
    }
    if (pu32CtxId)
    {
        *pu32CtxId = u32CtxId;
    }
    pstJpeCtx = pstJpeDev->pJpeCtx[u32CtxId];
    if (pstJpeCtx->u8OneEsRingEnable)
    {
        if (pstJpeDev->eLastIrqState == E_CODEC_STATE_BSBUF_EMPTY)
        {
            pstBspRingEntry        = (DRV_JPE_CTX_BspRingHwEntry_t *)((u8 *)pstJpeCtx->stBspOutputRing[0].stEntryBuffer.pVirAddr + 0x30);
            u64DramBspRingReadAddr = (u64)pstBspRingEntry->u32ReadPtr << 4;
            HAL_VCODEC_COMMON_VenLogKmsg("buffer full, rp=0x%llx EndAd=0x%llx\n", u64DramBspRingReadAddr, u64HwObufEndAddr);
            return -1;
        }
        HAL_JPE_IOS_AddBufTriggerHw(pstJpeDev->pstJpeIos);
        return 0;
    }
    if ((u64PhyOutAddr & 0xf) || (u32PhyOutSize & 0xf))
    {
        HAL_VCODEC_COMMON_VenLogKmsg("Jpe AddOutBuff addr:0x%llx and size:0x%x need 16 align!\n", u64PhyOutAddr, u32PhyOutSize);
        return -1;
    }
    HAL_JPE_IOS_AddOutBuf(pstJpeDev->pstJpeIos, u64PhyOutAddr, u32PhyOutSize);
    HAL_JPE_IOS_AddBufTriggerHw(pstJpeDev->pstJpeIos);
    return 0;
}

int DRV_JPE_DEV_EncCancel(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u8 u8Cmdq, s32 s32CtxId, u64 u64FrameNum)
{
    if (_HAL_JPE_IOS_GetCurrCtxId(pstJpeDev->pstJpeIos) == s32CtxId && (u64FrameNum & 0xff) == _HAL_JPE_IOS_GetCurrFrmReg(pstJpeDev->pstJpeIos))
    {
        HAL_JPE_IOS_ResetHw(pstJpeDev->pstJpeIos);
        if (u8Cmdq == 1)
        {
            HAL_JPE_IOS_ForceCmdqIrq(pstJpeDev->pstJpeIos, 1);
        }
        else
        {
            HAL_JPE_IOS_ResetFrameIdx(pstJpeDev->pstJpeIos);
        }
        return 0;
    }
    HAL_VCODEC_COMMON_VenLogOut("cancel prev frm ctx:%d reg:%d frame:%lld reg:%d, ignore\n", s32CtxId, _HAL_JPE_IOS_GetCurrCtxId(pstJpeDev->pstJpeIos), u64FrameNum & 0xff, _HAL_JPE_IOS_GetCurrFrmReg(pstJpeDev->pstJpeIos));
    return -1;
}

int DRV_JPE_DEV_EncFire(DRV_JPE_DEV_JpeDev_t *pstJpeDev, HAL_JPE_DEFS_RegParams_t *pstJpeRegParams, HAL_JPE_DEFS_EncTask_t *pstEncTask)
{
    u64 *pu64CmdqBuf = NULL;
    u8   u8Cmdq;

    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef++;
    DRV_JPE_DEV_PowerOn(pstJpeDev, 1, 0);
    u8Cmdq = pstEncTask->pCmdqInterface != NULL;
    if (u8Cmdq)
    {
        pu64CmdqBuf = pstJpeDev->pu64CmdqBuf;
    }
    HAL_JPE_IOS_EncFire(pstJpeDev->pstJpeIos, pstJpeRegParams, pu64CmdqBuf, &pstEncTask->u32CmdqCount);
    if (u8Cmdq)
    {
        CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
        pstJpeDev->s32StreamMutexRef--;
    }
    pstJpeDev->u8LoadQns = 0;
    return 0;
}

int DRV_JPE_DEV_SetBank(DRV_JPE_DEV_JpeDev_t *pstJpeDev, DRV_JPE_DEV_RegIndex_t *pstJpeRegIndex)
{
    if (pstJpeRegIndex == NULL || pstJpeRegIndex->s32Id >= 2)
    {
        return -1;
    }
    pstJpeDev->pstJpeIos->u64BaseAddr = (u32)pstJpeRegIndex->base;
    return 0;
}

int DRV_JPE_DEV_GetRegBase(uint32 u32DevId, void **ppBase, int *ps32Size)
{
    return 0;
}

int DRV_JPE_DEV_GetIrq(uint32 u32DevId, int *ps32Irq)
{
    if (ps32Irq == NULL)
    {
        return -1;
    }
    else
    {
        void *pstDeviceNode;

        pstDeviceNode = DrvVencOfFindCompatibleNode(NULL, NULL, "sgs,cedric-jpe");
        if (pstDeviceNode == NULL)
        {
            return -1;
        }
        *ps32Irq = DrvVencCamIrqOfParseAndMap(pstDeviceNode, 0);
        return 0;
    }
}

void DRV_JPE_DEV_DebugDump(DRV_JPE_DEV_JpeDev_t *pstJpeDev)
{
    HAL_JPE_IOS_DebugDump(pstJpeDev->pstJpeIos->u64BaseAddr);
}
