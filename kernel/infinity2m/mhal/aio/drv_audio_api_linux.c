#include <linux/of.h>
#include <linux/clk.h>
#include <linux/interrupt.h>
#include "cam_os_wrapper.h"
#include "hal_audio_config.h"
#include "hal_audio_types.h"
#include "drv_audio_api.h"
#include "drv_audio_pri.h"
#include "hal_audio_os_api.h"
#include "hal_audio_api.h"
#include "cam_clkgen.h"
#include "mdrv_padmux.h"
#include "padmux.h"
#include "mdrv_gpio.h"
#include "mdrv_gpio_io.h"
#include "cam_sysfs.h"

#define ERRMSG(fmt, args...) CamOsPrintf("[AUDIO ERROR]" fmt, ##args)

#define PCM_STATUS_RUNNING 0x10
#define PCM_STATUS_XRUN    0x20

#define DMA_EMPTY    0
#define DMA_UNDERRUN 1
#define DMA_FULL     2
#define DMA_OVERRUN  3

#define AMP_GPIO_INVALID 0xFFFF

extern int IS_MHAL_SUPPORT_ES_CODEC;

static irqreturn_t _AudDmaIrq(int irq, void *dev_id);
void DrvAudApiDtsInit(void);
void DrvAudApiIrqInit(void);
void DrvAudApiIrqSetDmaStopCb(DmaStopChannelCbFn pfnCb);
unsigned int DrvAudApiIrqRequest(const char *name, void *dev_id);
unsigned int DrvAudApiIrqFree(void *dev_id);
unsigned int DrvAudApiAoAmpEnable(unsigned int bEnable);
unsigned int DrvAudApiAoAmpCtrlInit(void);
u32 DrvAudApiIoAddress(u32 addr);

static unsigned int INFINITY_IRQ_ID;

static unsigned int _gaAmpGpio[2] = {0xFFFF};

static DmaStopChannelCbFn _gpDmaStopChannelCbFn = NULL;

static irqreturn_t _AudDmaIrq(int irq, void *dev_id)
{
    PcmRuntimeData_t *ptRuntimeData = (PcmRuntimeData_t *)dev_id;
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    unsigned int bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;
    unsigned int bTriggerInt = FALSE, bBoundaryInt = FALSE;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);

    HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    HalAudDmaGetInt(ptDmaData->nChnId, &bTriggerInt, &bBoundaryInt);

    if (!(bTrigger && bTriggerInt) && !(bBoundary && bBoundaryInt))
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return IRQ_NONE;
    }

    if (ptRuntimeData->eStream == PCM_STREAM_PLAYBACK && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_EMPTY)
        {
            if (bBoundary == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                _gpDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState = DMA_EMPTY;
            }
            else if (ptRuntimeData->nState != DMA_UNDERRUN && bTrigger == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, TRUE);
                ptRuntimeData->nState = DMA_UNDERRUN;

                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
            else
            {
                ERRMSG("AO UNKNOWN interrupt %d %d %d\n", bTrigger, bBoundary, bLocalData);
            }
        }
        else
        {
            if (bBoundary == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                _gpDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState = DMA_EMPTY;
            }
            else
            {
                ERRMSG("AO UNKNOWN interrupt when EMPTY %d %d %d\n", bTrigger, bBoundary, bLocalData);
            }
        }
    }
    else if (ptRuntimeData->eStream == PCM_STREAM_CAPTURE && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_OVERRUN)
        {
            if (bBoundary == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                _gpDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState = DMA_OVERRUN;
            }
            else if (ptRuntimeData->nState != DMA_FULL && bTrigger == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, TRUE);
                ptRuntimeData->nState = DMA_FULL;

                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
            else
            {
                ERRMSG("AI UNKNOWN interrupt %d %d %d\n", bTrigger, bBoundary, bLocalData);
            }
        }
        else
        {
            if (bBoundary == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                _gpDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState = DMA_OVERRUN;
            }
            else
            {
                ERRMSG("AI UNKNOWN interrupt when FULL %d %d %d\n", bTrigger, bBoundary, bLocalData);
            }
        }
    }
    else
    {
        ERRMSG("Status != RUNNING %d\n", ptRuntimeData->nStatus);
    }

    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);

    return IRQ_HANDLED;
}

void DrvAudApiDtsInit(void)
{
    struct device_node *pDevNode = NULL;
    struct clk *pClk;
    const char *pCompatibleStr;
    const char *pAmpGpioStr;
    const char *pKeepI2sClkStr;
    int nPadmux;
    int bKeepI2sClk = 0;
    int bI2sRxTdmWsPgm = 0;
    unsigned int nI2sRxTdmWsWidth = 0;
    unsigned int aI2sRxTdmChSwap[2] = {0};
    int bI2sTxTdmWsPgm = 0;
    unsigned int nI2sTxTdmWsWidth = 0;
    unsigned int aI2sTxTdmChSwap[2] = {0};
    unsigned int nI2sTxTdmActiveSlot = 0;
    int i, ret;

    if (card.dts->audio_dts_compatible_str != NULL)
    {
        pCompatibleStr = card.dts->audio_dts_compatible_str;
    }
    else
    {
        ERRMSG("%s, audio_dts_compatible_str = NULL !\n", __FUNCTION__);
        return;
    }

    if (card.dts->audio_dts_amp_gpio_str != NULL)
    {
        pAmpGpioStr = card.dts->audio_dts_amp_gpio_str;
    }
    else
    {
        ERRMSG("%s, audio_dts_amp_gpio_str = NULL !\n", __FUNCTION__);
        return;
    }

    if (card.dts->audio_dts_keep_i2s_clk_str != NULL)
    {
        pKeepI2sClkStr = card.dts->audio_dts_keep_i2s_clk_str;
    }
    else
    {
        ERRMSG("%s, audio_dts_keep_i2s_clk_str = NULL !\n", __FUNCTION__);
        return;
    }

    pDevNode = of_find_compatible_node(NULL, NULL, pCompatibleStr);
    if (pDevNode == NULL)
    {
        ERRMSG("%s, Failed to find device node !\n", __FUNCTION__);
        ERRMSG("IRQ ID will use default:%d !\n", INFINITY_IRQ_ID);
        ERRMSG("amp-gpio will use default:%d %d !\n", _gaAmpGpio[0], _gaAmpGpio[1]);
        ERRMSG("All padmux will use default !\n");
        return;
    }

    INFINITY_IRQ_ID = CamOfIrqToResource(pDevNode, 0, NULL);

    ret = CamOfPropertyReadU32Array(pDevNode, pAmpGpioStr, _gaAmpGpio, 2);
    if (ret == 0)
    {
        if (mdrv_padmux_active())
        {
            HalAudOsApiChangeAmpGpio(_gaAmpGpio);
        }

        if (_gaAmpGpio[0] != AMP_GPIO_INVALID)
        {
            ret = CamGpioRequest(_gaAmpGpio[0], pAmpGpioStr);
            if (ret != 0)
            {
                ERRMSG("%s, Failed to gpio_request amp-gpio !\n", __FUNCTION__);
            }
        }
    }
    else
    {
        ERRMSG("%s, Failed to gpio_request amp-gpio !\n", __FUNCTION__);
        ERRMSG("%s, amp-gpio will use default:%d %d !\n", __FUNCTION__, _gaAmpGpio[0], _gaAmpGpio[1]);
    }

    if (mdrv_padmux_active())
    {
        ERRMSG("%s, IS_MHAL_SUPPORT_ES_CODEC=%d.\n", __FUNCTION__, IS_MHAL_SUPPORT_ES_CODEC);
        if (IS_MHAL_SUPPORT_ES_CODEC == 0)
        {
            HalAudOsApiPreSetAllPadmux();
        }
        else
        {
            ERRMSG("%s, Mhal supports ES codec!\n", __FUNCTION__);
            if (HalAudOsApiPreSetAllPadmux() == FALSE)
            {
                for (i = 0; i < card.dts->num_padmux; i++)
                {
                    ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_padmux_list[i].str, &nPadmux);
                    if (ret == 0)
                    {
                        card.dts->audio_dts_padmux_list[i].fp(nPadmux);
                    }
                    else
                    {
                        ERRMSG("%s, Failed to gpio_request %s !\n", __FUNCTION__, card.dts->audio_dts_padmux_list[i].str);
                        ERRMSG("%s, %s will use default !\n", __FUNCTION__, card.dts->audio_dts_padmux_list[i].str);
                    }
                }
            }
        }
    }
    else
    {
        for (i = 0; i < card.dts->num_padmux; i++)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_padmux_list[i].str, &nPadmux);
            if (ret == 0)
            {
                card.dts->audio_dts_padmux_list[i].fp(nPadmux);
            }
            else
            {
                ERRMSG("%s, Failed to gpio_request %s !\n", __FUNCTION__, card.dts->audio_dts_padmux_list[i].str);
                ERRMSG("%s, %s will use default !\n", __FUNCTION__, card.dts->audio_dts_padmux_list[i].str);
            }
        }
    }

    ret = CamofPropertyReadU32(pDevNode, pKeepI2sClkStr, &bKeepI2sClk);
    if (ret == 0)
    {
        HalAudI2sSetKeepClk(bKeepI2sClk);
    }
    else
    {
        ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, pKeepI2sClkStr);
    }

    if (card.dts->audio_dts_i2s_Rx_Tdm_WsPgm_str != NULL)
    {
        ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Rx_Tdm_WsPgm_str, &bI2sRxTdmWsPgm);
        if (ret == 0)
        {
            HalAudI2sSaveRxTdmWsPgm(bI2sRxTdmWsPgm);
        }
        else
        {
            ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Rx_Tdm_WsPgm_str);
        }
    }

    if (card.dts->audio_dts_i2s_Rx_Tdm_WsWidth_str != NULL)
    {
        ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Rx_Tdm_WsWidth_str, &nI2sRxTdmWsWidth);
        if (ret == 0)
        {
            HalAudI2sSaveRxTdmWsWidth((U8)nI2sRxTdmWsWidth);
        }
        else
        {
            ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Rx_Tdm_WsWidth_str);
        }
    }

    if (card.dts->audio_dts_i2s_Rx_Tdm_ChSwap_str != NULL)
    {
        ret = CamOfPropertyReadU32Array(pDevNode, card.dts->audio_dts_i2s_Rx_Tdm_ChSwap_str, aI2sRxTdmChSwap, 2);
        if (ret == 0)
        {
            HalAudI2sSaveRxTdmChSwap((U8)aI2sRxTdmChSwap[0], (U8)aI2sRxTdmChSwap[1]);
        }
        else
        {
            ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Rx_Tdm_ChSwap_str);
        }
    }

    if (card.dts->audio_dts_i2s_Tx_Tdm_WsPgm_str != NULL)
    {
        ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_WsPgm_str, &bI2sTxTdmWsPgm);
        if (ret == 0)
        {
            HalAudI2sSaveTxTdmWsPgm(bI2sTxTdmWsPgm);
        }
        else
        {
            ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_WsPgm_str);
        }
    }

    if (card.dts->audio_dts_i2s_Tx_Tdm_WsWidth_str != NULL)
    {
        ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_WsWidth_str, &nI2sTxTdmWsWidth);
        if (ret == 0)
        {
            HalAudI2sSaveTxTdmWsWidth((U8)nI2sTxTdmWsWidth);
        }
        else
        {
            ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_WsWidth_str);
        }
    }

    if (card.dts->audio_dts_i2s_Tx_Tdm_ChSwap_str != NULL)
    {
        ret = CamOfPropertyReadU32Array(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_ChSwap_str, aI2sTxTdmChSwap, 2);
        if (ret == 0)
        {
            HalAudI2sSaveTxTdmChSwap((U8)aI2sTxTdmChSwap[0], (U8)aI2sTxTdmChSwap[1]);
        }
        else
        {
            ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_ChSwap_str);
        }
    }

    if (card.dts->audio_dts_i2s_Tx_Tdm_ActiveSlot_str != NULL)
    {
        ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_ActiveSlot_str, &nI2sTxTdmActiveSlot);
        if (ret == 0)
        {
            HalAudI2sSaveTxTdmActiveSlot((U8)nI2sTxTdmActiveSlot);
        }
        else
        {
            ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_ActiveSlot_str);
        }
    }

    pClk = of_clk_get(pDevNode, 0);
    if (!pClk)
    {
        ERRMSG("Get audio clock fail!\n");
        return;
    }

    CamClkPrepareEnable(pClk);
}

void DrvAudApiIrqInit(void)
{
}

void DrvAudApiIrqSetDmaStopCb(DmaStopChannelCbFn pfnCb)
{
    _gpDmaStopChannelCbFn = pfnCb;
}

unsigned int DrvAudApiIrqRequest(const char *name, void *dev_id)
{
    s32 err;

    err = request_irq(INFINITY_IRQ_ID, _AudDmaIrq, IRQF_SHARED, name, dev_id);

    if (err)
    {
        ERRMSG("%s request irq err=%d\n", __FUNCTION__, err);
        return FALSE;
    }

    return TRUE;
}

unsigned int DrvAudApiIrqFree(void *dev_id)
{
    free_irq(INFINITY_IRQ_ID, dev_id);

    return TRUE;
}

unsigned int DrvAudApiAoAmpEnable(unsigned int bEnable)
{
    unsigned int nVal;

    if (_gaAmpGpio[0] != AMP_GPIO_INVALID)
    {
        if (bEnable == TRUE)
        {
            nVal = _gaAmpGpio[1];
        }
        else
        {
            nVal = !_gaAmpGpio[1];
        }
        camdriver_gpio_direction_output(0, _gaAmpGpio[0], nVal);
    }

    return TRUE;
}

unsigned int DrvAudApiAoAmpCtrlInit(void)
{
    if (_gaAmpGpio[0] != AMP_GPIO_INVALID)
    {
        if (!mdrv_padmux_active())
        {
            MDrv_GPIO_PadVal_Set(_gaAmpGpio[0], PINMUX_FOR_GPIO_MODE);
        }
    }

    return TRUE;
}

u32 DrvAudApiIoAddress(u32 addr)
{
    return (addr + 0xDE000000);
}
