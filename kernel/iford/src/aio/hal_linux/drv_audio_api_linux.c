#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "ms_platform.h"
#include "../hal_common/mhal_audio_common.h"
#include "../hal_common/iford/hal_audio_sys.h"
#include "../hal_common/iford/hal_audio_types.h"
#include "../hal_common/drv_audio_api.h"
#include "../hal_common/drv_audio_pri.h"
#include "../hal_common/hal_audio_os_api.h"
#include "../hal_common/hal_audio_api.h"

#define PCM_STATUS_RUNNING 0x10
#define PCM_STATUS_XRUN    0x20
#define PCM_STATUS_PAUSED  0x40

#define DMA_EMPTY    0
#define DMA_UNDERRUN 1
#define DMA_FULL     2
#define DMA_OVERRUN  3

static unsigned int           g_infinityIrqId;
static DMA_STOP_CHANNEL_CB_FN g_pDmaStopChannelCbFn;

static void _AudDmaIrq(MI_U32 irq, void *dev_id)
{
    PcmRuntimeData_t *ptRuntimeData = (PcmRuntimeData_t *)dev_id;
    PcmDmaData_t     *ptDmaData     = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_BOOL           bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;
    MI_BOOL           bTriggerInt = FALSE, bBoundaryInt = FALSE;
    MI_BOOL           bThd = FALSE, bThdInt = FALSE;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);

    if (ptRuntimeData->nStatus == PCM_STATUS_PAUSED)
    {
        HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return;
    }

    HalAudDmaGetThdFlags(ptDmaData->nChnId, &bThd);
    HalAudDmaGetThdInt(ptDmaData->nChnId, &bThdInt);
    if (bThd == TRUE && bThdInt == TRUE)
    {
        if (ptRuntimeData->nOriginalThdValue != 0)
        {
            HalAudDmaThdValue(ptDmaData->nChnId, ptRuntimeData->nOriginalThdValue);
            ptRuntimeData->nOriginalThdValue = 0;
        }

        HalAudDmaThdIntClr(ptDmaData->nChnId);
        if (ptRuntimeData->DmaThdCb)
        {
            ptRuntimeData->DmaThdCb(ptRuntimeData->pDmaThdPar);
        }
    }

    HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    HalAudDmaGetInt(ptDmaData->nChnId, &bTriggerInt, &bBoundaryInt);

    if (!(bTrigger && bTriggerInt) && !(bBoundary && bBoundaryInt) && !bLocalData)
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return;
    }

    if (bLocalData == TRUE && bBoundary == FALSE)
    {
        HalAudDmaClearInt(ptDmaData->nChnId);
    }

    if (ptRuntimeData->eStream == E_PCM_STREAM_PLAYBACK && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_EMPTY)
        {
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                ptRuntimeData->nState = DMA_EMPTY;
                HalAudDmaThdIntEnable(ptDmaData->nChnId, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_EMPTY;
                if (ptRuntimeData->DmaXrunCb)
                {
                    ptRuntimeData->DmaXrunCb(ptRuntimeData->pDmaXrunPar);
                }
            }
            else
            {
                if (ptRuntimeData->nState != DMA_UNDERRUN && bTrigger == TRUE && bTriggerInt == TRUE)
                {
                    HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, TRUE);
                    ptRuntimeData->nState = DMA_UNDERRUN;
                }
                else
                {
                    HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                }

                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
        else
        {
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                ptRuntimeData->nState = DMA_EMPTY;
                HalAudDmaThdIntEnable(ptDmaData->nChnId, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_EMPTY;
                if (ptRuntimeData->DmaXrunCb)
                {
                    ptRuntimeData->DmaXrunCb(ptRuntimeData->pDmaXrunPar);
                }
            }
            else
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
    }
    else if (ptRuntimeData->eStream == E_PCM_STREAM_CAPTURE && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_OVERRUN)
        {
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                HalAudDmaThdIntEnable(ptDmaData->nChnId, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_OVERRUN;
                if (ptRuntimeData->DmaXrunCb)
                {
                    ptRuntimeData->DmaXrunCb(ptRuntimeData->pDmaXrunPar);
                }
            }
            else
            {
                if (ptRuntimeData->nState != DMA_FULL && bTrigger == TRUE && bTriggerInt == TRUE)
                {
                    HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, TRUE);
                    ptRuntimeData->nState = DMA_FULL;
                }
                else
                {
                    HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                }

                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
        else
        {
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                HalAudDmaThdIntEnable(ptDmaData->nChnId, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_OVERRUN;
                if (ptRuntimeData->DmaXrunCb)
                {
                    ptRuntimeData->DmaXrunCb(ptRuntimeData->pDmaXrunPar);
                }
            }
            else
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
    }
    else
    {
        HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
    }

    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
}

int DrvAudApiIrqInit(void)
{
    return HalAudApiGetIrqId(&g_infinityIrqId);
}

int DrvAudApiIrqDeInit(void)
{
    return 0;
}

void DrvAudApiIrqSetDmaStopCb(DMA_STOP_CHANNEL_CB_FN pfnCb)
{
    g_pDmaStopChannelCbFn = pfnCb;
}

int DrvAudApiIrqRequest(const char *name, void *dev_id)
{
    if (CamOsIrqRequest(g_infinityIrqId, _AudDmaIrq, name, dev_id) != CAM_OS_OK)
    {
        return -1;
    }

    return 0;
}

MI_BOOL DrvAudApiIrqFree(void *dev_id)
{
    CamOsIrqFree(g_infinityIrqId, dev_id);
    return TRUE;
}

u64 DrvAudApiIoAddress(u32 addr)
{
    return IO_ADDRESS(addr);
}
