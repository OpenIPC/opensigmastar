#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "ms_platform.h"
#include "../hal_common/mhal_audio_common.h"
#include "../hal_common/ifado/hal_audio_sys.h"
#include "../hal_common/ifado/hal_audio_types.h"
#include "../hal_common/drv_audio_api.h"
#include "../hal_common/drv_audio_pri.h"
#include "../hal_common/hal_audio_os_api.h"
#include "../hal_common/hal_audio_api.h"

#define PCM_STATUS_RUNNING 0x10
#define PCM_STATUS_XRUN    0x20

#define DMA_EMPTY    0
#define DMA_UNDERRUN 1
#define DMA_FULL     2
#define DMA_OVERRUN  3

static unsigned int           g_infinityIrqId;
static DMA_STOP_CHANNEL_CB_FN g_pDmaStopChannelCbFn;
static DMA_INT_CB_FN          g_pAoDmaXrunCbFn;
static void                  *g_pAoDmaXrunPar;
static DMA_INT_CB_FN          g_pAiDma1ThdCbFn;
static DMA_INT_CB_FN          g_pAiDma2ThdCbFn;
static DMA_INT_CB_FN          g_pAoDmaThdCbFn;

CHIP_AIO_DMA_e AiWDMA1ThdCbDMA;
CHIP_AIO_DMA_e AiWDMA2ThdCbDMA;
CHIP_AIO_DMA_e AoThdCbDMA;
CHIP_AIO_DMA_e AoXrunCbDMA;
CHIP_AIO_DMA_e AiWDMA1XrunCbDMA;
CHIP_AIO_DMA_e AiWDMA2XrunCbDMA;

static void _AudDmaIrq(MI_U32 irq, void *dev_id)
{
    PcmRuntimeData_t *ptRuntimeData = (PcmRuntimeData_t *)dev_id;
    PcmDmaData_t     *ptDmaData     = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_BOOL           bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;
    MI_BOOL           bTriggerInt = FALSE, bBoundaryInt = FALSE;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);

    HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    HalAudDmaGetInt(ptDmaData->nChnId, &bTriggerInt, &bBoundaryInt);

    if (!(bTrigger && bTriggerInt) && !(bBoundary && bBoundaryInt))
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return;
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
                if (g_pAoDmaXrunCbFn)
                {
                    g_pAoDmaXrunCbFn(g_pAoDmaXrunPar);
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
            if ((bBoundary == TRUE && bBoundaryInt == TRUE) || bLocalData == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                g_pDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState  = DMA_EMPTY;
                if (g_pAoDmaXrunCbFn)
                {
                    g_pAoDmaXrunCbFn(g_pAoDmaXrunPar);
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

void DrvAudApiIrqAiDmaThdCb(CHIP_AIO_DMA_e eAioDma, DMA_INT_CB_FN pfnCb)
{
    if (eAioDma == E_CHIP_AIO_DMA_AI_A)
    {
        AiWDMA1ThdCbDMA  = eAioDma;
        g_pAiDma1ThdCbFn = pfnCb;
    }
    else if (eAioDma == E_CHIP_AIO_DMA_AI_B)
    {
        AiWDMA2ThdCbDMA  = eAioDma;
        g_pAiDma2ThdCbFn = pfnCb;
    }
}

void DrvAudApiIrqAoDmaThdCb(CHIP_AIO_DMA_e eAioDma, DMA_INT_CB_FN pfnCb)
{
    AoThdCbDMA      = eAioDma;
    g_pAoDmaThdCbFn = pfnCb;
}

int DrvAudApiGetThdCb(CHIP_AIO_DMA_e eAioDma)
{
    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        if (g_pAiDma1ThdCbFn && AiWDMA1ThdCbDMA == eAioDma)
        {
            return 0;
        }
        if (g_pAiDma2ThdCbFn && AiWDMA2ThdCbDMA == eAioDma)
        {
            return 0;
        }
        return -1;
    }

    return g_pAoDmaThdCbFn ? 0 : -1;
}

void DrvAudApiIrqAoDmaXrunCb(CHIP_AIO_DMA_e eAioDma, DMA_INT_CB_FN pfnCb, void *pParam)
{
    AoXrunCbDMA      = eAioDma;
    g_pAoDmaXrunCbFn = pfnCb;
    g_pAoDmaXrunPar  = pParam;
}

void DrvAudApiIrqAiDmaXrunCb(CHIP_AIO_DMA_e eAioDma, DMA_INT_CB_FN pfnCb, void *pParam)
{
    if (eAioDma == E_CHIP_AIO_DMA_AI_A)
    {
        AiWDMA1XrunCbDMA = eAioDma;
    }
    else if (eAioDma == E_CHIP_AIO_DMA_AI_B)
    {
        AiWDMA2XrunCbDMA = eAioDma;
    }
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
