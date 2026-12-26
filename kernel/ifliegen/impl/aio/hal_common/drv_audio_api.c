#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "ms_platform.h"
#include "mhal_audio_common.h"
#include "hal_audio_sys.h"
#include "hal_audio_types.h"
#include "drv_audio.h"
#include "drv_audio_api.h"
#include "drv_audio_pri.h"
#include "hal_audio_os_api.h"
#include "hal_audio_api.h"

static unsigned int g_infinityIrqId;

static void _DRV_AUDIO_ApiDmaIrq(MI_U32 irq, void *dev_id)
{
    PcmRuntimeData_t *ptRuntimeData = (PcmRuntimeData_t *)dev_id;
    PcmDmaData_t     *ptDmaData;
    MI_BOOL           bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;
    MI_BOOL           bTriggerInt = FALSE, bBoundaryInt = FALSE;
    MI_BOOL           bThdFlag   = FALSE;
    MI_BOOL           bThdEnable = FALSE;

    if (ptRuntimeData == NULL)
    {
        return;
    }
    ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    if (ptDmaData == NULL)
    {
        return;
    }
    CamOsSpinLockIrqSave(&ptDmaData->tLock);
    if (ptRuntimeData->nStatus == PCM_STATUS_PAUSED)
    {
        HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
        goto END;
    }

    HAL_AUDIO_DmaGetThdFlags(ptDmaData->nChnId, &bThdFlag);
    HAL_AUDIO_DmaGetThdInt(ptDmaData->nChnId, &bThdEnable);
    if (bThdFlag == TRUE && bThdEnable == TRUE)
    {
        if (ptRuntimeData->nOriginalThdValue)
        {
            HAL_AUDIO_DmaThdValue(ptDmaData->nChnId, ptRuntimeData->nOriginalThdValue);
            ptRuntimeData->nOriginalThdValue = 0;
        }
        HAL_AUDIO_DmaThdIntClr(ptDmaData->nChnId);
        if (ptRuntimeData->dmaThdCb)
        {
            ptRuntimeData->dmaThdCb(ptRuntimeData->pDmaThdPar);
        }
        ptRuntimeData->u32PeriodIrqCnt++;
    }

    HAL_AUDIO_DmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    HAL_AUDIO_DmaGetInt(ptDmaData->nChnId, &bTriggerInt, &bBoundaryInt);
    if (bBoundary == TRUE && bBoundaryInt == TRUE)
    {
        ptRuntimeData->u32XrunIrqCnt++;
    }
    if (bLocalData == TRUE)
    {
        ptRuntimeData->u32LocalFifoCnt++;
    }
    if (!(bTrigger && bTriggerInt) && !(bBoundary && bBoundaryInt))
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return;
    }

    if (ptRuntimeData->eStream == E_PCM_STREAM_PLAYBACK && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_EMPTY)
        {
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
            {
                HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                HAL_AUDIO_DmaThdIntEnable(ptDmaData->nChnId, FALSE);
                HAL_AUDIO_DmaEnable(ptDmaData->nChnId, FALSE);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_EMPTY;
                if (ptRuntimeData->dmaXrunCb)
                {
                    ptRuntimeData->dmaXrunCb(ptRuntimeData->pDmaXrunPar);
                }
            }
            else
            {
                if (ptRuntimeData->nState != DMA_UNDERRUN && bTrigger == TRUE && bTriggerInt == TRUE)
                {
                    HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, TRUE);
                    ptRuntimeData->nState = DMA_UNDERRUN;
                    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                    CamOsTsemUp(&ptRuntimeData->tSleep);
                    CamOsSpinLockIrqSave(&ptDmaData->tLock);
                }
                else
                {
                    HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                    CamOsTsemUp(&ptRuntimeData->tSleep);
                    CamOsSpinLockIrqSave(&ptDmaData->tLock);
                }
            }
        }
        else
        {
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
            {
                HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                HAL_AUDIO_DmaThdIntEnable(ptDmaData->nChnId, FALSE);
                HAL_AUDIO_DmaEnable(ptDmaData->nChnId, FALSE);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_EMPTY;
                if (ptRuntimeData->dmaXrunCb)
                {
                    ptRuntimeData->dmaXrunCb(ptRuntimeData->pDmaXrunPar);
                }
            }
            else
            {
                HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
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
                HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                HAL_AUDIO_DmaThdIntEnable(ptDmaData->nChnId, FALSE);
                HAL_AUDIO_DmaEnable(ptDmaData->nChnId, FALSE);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_OVERRUN;
                if (ptRuntimeData->dmaXrunCb)
                {
                    ptRuntimeData->dmaXrunCb(ptRuntimeData->pDmaXrunPar);
                }
            }
            else
            {
                if (ptRuntimeData->nState != DMA_FULL && bTrigger == TRUE && bTriggerInt == TRUE)
                {
                    HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, TRUE);
                    ptRuntimeData->nState = DMA_FULL;
                    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                    CamOsTsemUp(&ptRuntimeData->tSleep);
                    CamOsSpinLockIrqSave(&ptDmaData->tLock);
                }
                else
                {
                    HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                    CamOsTsemUp(&ptRuntimeData->tSleep);
                    CamOsSpinLockIrqSave(&ptDmaData->tLock);
                }
            }
        }
        else
        {
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
            {
                HAL_AUDIO_DmaThdIntEnable(ptDmaData->nChnId, FALSE);
                HAL_AUDIO_DmaEnable(ptDmaData->nChnId, FALSE);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_OVERRUN;
                if (ptRuntimeData->dmaXrunCb)
                {
                    ptRuntimeData->dmaXrunCb(ptRuntimeData->pDmaXrunPar);
                }
            }
            else
            {
                HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
    }
    else
    {
        HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
    }

END:
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
}

int DRV_AUDIO_ApiIrqInit(void)
{
    return HAL_AUDIO_ApiGetIrqId(&g_infinityIrqId);
}

int DRV_AUDIO_ApiIrqDeInit(void)
{
    return 0;
}

int DRV_AUDIO_ApiIrqRequest(const char *name, void *dev_id)
{
    MI_S32 err;

    err = CamOsIrqRequest(g_infinityIrqId, _DRV_AUDIO_ApiDmaIrq, name, dev_id);
    if (err)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_BOOL DRV_AUDIO_ApiIrqFree(void *dev_id)
{
    CamOsIrqFree(g_infinityIrqId, dev_id);
    return TRUE;
}

MI_U64 DRV_AUDIO_ApiIoAddress(MI_U32 addr)
{
    return IO_ADDRESS(addr);
}
