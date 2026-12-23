#include <linux/interrupt.h>

#include "cam_os_wrapper.h"
#include "../../pub/mhal_audio_common.h"
#include "../../../hal/infinity6c/pub/hal_audio_sys.h"
#include "../../../hal/infinity6c/pub/hal_audio_types.h"
#include "../../inc/drv_audio_api.h"
#include "../../inc/drv_audio_pri.h"
#include "../../../hal/common/hal_audio_os_api.h"
#include "../../../hal/common/hal_audio_api.h"
#include "ms_platform.h"

#define PCM_STATUS_RUNNING 0x10
#define PCM_STATUS_XRUN    0x20
#define PCM_STATUS_PAUSED  0x40

#define DMA_EMPTY    0
#define DMA_UNDERRUN 1
#define DMA_FULL     2
#define DMA_OVERRUN  3

static unsigned int           g_infinityIrqId;
static DMA_STOP_CHANNEL_CB_FN g_pDmaStopChannelCbFn;

static irqreturn_t _AudDmaIrq(int irq, void *dev_id)
{
    PcmRuntimeData_t *ptRuntimeData = (PcmRuntimeData_t *)dev_id;
    PcmDmaData_t     *ptDmaData     = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    unsigned int      bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;
    unsigned int      bTriggerInt = FALSE, bBoundaryInt = FALSE;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);

    if (ptRuntimeData->nStatus == PCM_STATUS_PAUSED)
    {
        HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return IRQ_NONE;
    }

    HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    HalAudDmaGetInt(ptDmaData->nChnId, &bTriggerInt, &bBoundaryInt);

    if (!(bTrigger && bTriggerInt) && !(bBoundary && bBoundaryInt))
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return IRQ_NONE;
    }

    if (ptRuntimeData->eStream == E_PCM_STREAM_PLAYBACK && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_EMPTY)
        {
            if ((bBoundary == TRUE && bBoundaryInt == TRUE) || bLocalData == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_EMPTY;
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
            if ((bBoundary == TRUE && bBoundaryInt == TRUE) || bLocalData == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_EMPTY;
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
            if ((bBoundary == TRUE && bBoundaryInt == TRUE) || bLocalData == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_OVERRUN;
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
            if ((bBoundary == TRUE && bBoundaryInt == TRUE) || bLocalData == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_OVERRUN;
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

    return IRQ_HANDLED;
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
    s32 err;

    err = request_irq(g_infinityIrqId, _AudDmaIrq, IRQF_SHARED, name, dev_id);
    if (err)
    {
        return -1;
    }

    return 0;
}

unsigned int DrvAudApiIrqFree(void *dev_id)
{
    free_irq(g_infinityIrqId, dev_id);
    return 1;
}

u64 DrvAudApiIoAddress(u32 addr)
{
    return IO_ADDRESS(addr);
}
