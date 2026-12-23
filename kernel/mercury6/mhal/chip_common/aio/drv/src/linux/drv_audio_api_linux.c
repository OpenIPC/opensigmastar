#include <linux/of.h>
#include <linux/clk.h>
#include <linux/interrupt.h>
#include "cam_clkgen.h"
#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_audio_config.h"
#include "../../../hal/mercury6/pub/hal_audio_types.h"
#include "../../inc/drv_audio_api.h"
#include "../../inc/drv_audio_pri.h"
#include "mdrv_padmux.h"
#include "padmux.h"
#include "mdrv_gpio.h"
#include "mdrv_gpio_io.h"
#include "cam_sysfs.h"
#include "../../../hal/common/hal_audio_os_api.h"
#include "../../../hal/common/hal_audio_api.h"

#define AUD_DBG_LEVEL_ERROR 1
#define AUD_DBG_LEVEL_TRACE 3
#define AUD_DBG_LEVEL       AUD_DBG_LEVEL_ERROR

#define AUD_PRINTF(level, fmt, args...)       \
    do                                        \
    {                                         \
        if ((level) <= AUD_DBG_LEVEL)         \
            CamOsPrintf(fmt, ##args);         \
    } while (0)

#define ERRMSG(fmt, args...) CamOsPrintf("[AUDIO ERROR]" fmt, ##args)

#define PCM_STATUS_RUNNING 0x10
#define PCM_STATUS_XRUN    0x20

#define DMA_EMPTY    0
#define DMA_UNDERRUN 1
#define DMA_FULL     2
#define DMA_OVERRUN  3

#define AMP_GPIO_INVALID 0xFFFF

static irqreturn_t _AudDmaIrq(int irq, void *dev_id);
void DrvAudApiDtsInit(void);
void DrvAudApiIrqInit(void);
void DrvAudApiIrqSetDmaStopCb(DmaStopChannelCbFn pfnCb);
unsigned int DrvAudApiIrqRequest(const char *name, void *dev_id);
unsigned int DrvAudApiIrqFree(void *dev_id);
unsigned int DrvAudApiAoAmpEnable(unsigned int bEnable, signed char s8Ch);
unsigned int DrvAudApiAoAmpCtrlInit(void);
u32 DrvAudApiIoAddress(u32 addr);

static unsigned int INFINITY_IRQ_ID;

static unsigned int _gaAmpGpio[4] = {AMP_GPIO_INVALID, 1, AMP_GPIO_INVALID, 1};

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

    if (!(bTrigger && bTriggerInt)
        && !(bBoundary && bBoundaryInt))
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return IRQ_NONE;
    }

    if (ptRuntimeData->eStream == PCM_STREAM_PLAYBACK && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_EMPTY)
        {
            if ((bBoundary == TRUE && bBoundaryInt == TRUE) || bLocalData == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                _gpDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;
                ptRuntimeData->nState = DMA_EMPTY;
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
                    CamOsPrintf("[AUDIO ERROR][%d] AO Runtime State %d\n", 130, ptRuntimeData->nState);
                    CamOsPrintf("[AUDIO ERROR][%d] AO UNKNOWN flags %d, %d, %d\n", 131, bTrigger, bBoundary, bLocalData);
                    CamOsPrintf("[AUDIO ERROR][%d] AO UNKNOWN interrupt %d, %d\n", 132, bTriggerInt, bBoundaryInt);
                    CamOsPrintf("[AUDIO ERROR][%d] DISABLE interrupt\n", 133);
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
                _gpDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;

                ptRuntimeData->nState = DMA_EMPTY;
            }
            else
            {
                CamOsPrintf("[AUDIO ERROR][%d] AO Runtime State %d\n", 153, ptRuntimeData->nState);
                CamOsPrintf("[AUDIO ERROR][%d] AO UNKNOWN flags %d, %d, %d\n", 154, bTrigger, bBoundary, bLocalData);
                CamOsPrintf("[AUDIO ERROR][%d] AO UNKNOWN interrupt %d, %d\n", 155, bTriggerInt, bBoundaryInt);
                CamOsPrintf("[AUDIO ERROR][%d] DISABLE interrupt\n", 156);
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
    }
    else if (ptRuntimeData->eStream == PCM_STREAM_CAPTURE && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_OVERRUN)
        {
            if ((bBoundary == TRUE && bBoundaryInt == TRUE) || bLocalData == TRUE)
            {
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                _gpDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;

                ptRuntimeData->nState = DMA_OVERRUN;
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
                    CamOsPrintf("[AUDIO ERROR][%d] AI Runtime State %d\n", 192, ptRuntimeData->nState);
                    CamOsPrintf("[AUDIO ERROR][%d] AI UNKNOWN flags %d, %d, %d\n", 193, bTrigger, bBoundary, bLocalData);
                    CamOsPrintf("[AUDIO ERROR][%d] AI UNKNOWN interrupt %d, %d\n", 194, bTriggerInt, bBoundaryInt);
                    CamOsPrintf("[AUDIO ERROR][%d] DISABLE interrupt\n", 195);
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
                _gpDmaStopChannelCbFn(ptDmaData->nChnId);
                ptRuntimeData->nStatus = PCM_STATUS_XRUN;

                ptRuntimeData->nState = DMA_OVERRUN;
            }
            else
            {
                CamOsPrintf("[AUDIO ERROR][%d] AI Runtime State %d\n", 216, ptRuntimeData->nState);
                CamOsPrintf("[AUDIO ERROR][%d] AI UNKNOWN flags %d, %d, %d\n", 217, bTrigger, bBoundary, bLocalData);
                CamOsPrintf("[AUDIO ERROR][%d] AI UNKNOWN interrupt %d, %d\n", 218, bTriggerInt, bBoundaryInt);
                CamOsPrintf("[AUDIO ERROR][%d] DISABLE interrupt\n", 219);
                HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
    }
    else
    {
        CamOsPrintf("[AUDIO ERROR][%s] Status != RUNNING\n", __func__);
        CamOsPrintf("[AUDIO ERROR]DMA Id = %d, Current Status = %d\n", ptDmaData->nChnId, ptRuntimeData->nStatus);
        CamOsPrintf("[AUDIO ERROR]Runtime State %d\n", ptRuntimeData->nState);
        CamOsPrintf("[AUDIO ERROR]bTrigger = %d   bTriggerInt = %d\r\n", bTrigger, bTriggerInt);
        CamOsPrintf("[AUDIO ERROR]bBoundary = %d  bBoundaryInt = %d\r\n", bBoundary, bBoundaryInt);

        HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
    }

    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);

    return IRQ_HANDLED;
}

void DrvAudApiDtsInit(void)
{
    int ret, i;
    struct device_node *pDevNode;
    int nPadMuxMode, nKeepI2sClk = 0, nI2sPcmMode = 0;
    const char *dts_compatible_str, *dts_amp_gpio_str, *dts_keep_i2s_clk_str;
    unsigned int nI2sRxTdmWsPgm = 0;
    unsigned int nI2sRxTdmWsWidth = 0;
    unsigned int nI2sRxTdmWsInv = 0;
    unsigned int aI2sRxTdmChSwap[2] = {0, 0};
    unsigned int nI2sTxTdmWsPgm = 0;
    unsigned int nI2sTxTdmWsWidth = 0;
    unsigned int nI2sTxTdmWsInv = 0;
    unsigned int aI2sTxTdmChSwap[2] = {0, 0};
    unsigned int nI2sTxTdmActiveSlot = 0;
    unsigned int nKeepAdcPowerOn = 0;
    unsigned int nKeepDacPowerOn = 0;
    unsigned int nDmicBckMode8K = 7;
    unsigned int nDmicBckMode16K = 12;
    unsigned int nDmicBckMode32K = 15;
    unsigned int nDmicBckMode48K = 16;
    unsigned int nAdcMode23 = 1;
    struct clk *clk;

    if (card.dts->audio_dts_compatible_str)
    {
        dts_compatible_str = card.dts->audio_dts_compatible_str;
    }
    else
    {
        ERRMSG("%s, audio_dts_compatible_str = NULL !\n", __FUNCTION__);
        return;
    }

    if (card.dts->audio_dts_amp_gpio_str)
    {
        dts_amp_gpio_str = card.dts->audio_dts_amp_gpio_str;
    }
    else
    {
        ERRMSG("%s, audio_dts_amp_gpio_str = NULL !\n", __FUNCTION__);
        return;
    }

    if (card.dts->audio_dts_keep_i2s_clk_str)
    {
        dts_keep_i2s_clk_str = card.dts->audio_dts_keep_i2s_clk_str;
    }
    else
    {
        ERRMSG("%s, audio_dts_keep_i2s_clk_str = NULL !\n", __FUNCTION__);
        return;
    }

    pDevNode = of_find_compatible_node(NULL, NULL, dts_compatible_str);
    if (pDevNode)
    {
        INFINITY_IRQ_ID = CamOfIrqToResource(pDevNode, 0, NULL);

        ret = CamOfPropertyReadU32Array(pDevNode, dts_amp_gpio_str, _gaAmpGpio, 4);
        if (!ret)
        {
            const char *label = of_find_property(pDevNode, dts_amp_gpio_str, NULL)->name;

            if (mdrv_padmux_active())
            {
                HalAudOsApiChangeAmpGpio(&_gaAmpGpio[0], 0);
                HalAudOsApiChangeAmpGpio(&_gaAmpGpio[2], 1);
            }

            if (_gaAmpGpio[0] != AMP_GPIO_INVALID)
            {
                ret = CamGpioRequest(_gaAmpGpio[0], label);
                if (ret)
                {
                    ERRMSG("%s, Failed to gpio_request amp-gpio chn0 !\n", __FUNCTION__);
                }
            }

            if (_gaAmpGpio[2] != AMP_GPIO_INVALID)
            {
                ret = CamGpioRequest(_gaAmpGpio[2], label);
                if (ret)
                {
                    ERRMSG("%s, Failed to gpio_request amp-gpio chn1 !\n", __FUNCTION__);
                }
            }
        }
        else
        {
            ERRMSG("%s, Failed to gpio_request amp-gpio !\n", __FUNCTION__);
            ERRMSG("%s, amp-gpio chn0 will use default:%d %d !\n", __FUNCTION__, _gaAmpGpio[0], _gaAmpGpio[1]);
            ERRMSG("%s, amp-gpio chn1 will use default:%d %d !\n", __FUNCTION__, _gaAmpGpio[2], _gaAmpGpio[3]);
        }

        if (mdrv_padmux_active())
        {
            HalAudOsApiPreSetAllPadmux();
        }
        else
        {
            for (i = 0; i < card.dts->num_padmux; i++)
            {
                ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_padmux_list[i].str, &nPadMuxMode);
                if (ret == 0)
                {
                    card.dts->audio_dts_padmux_list[i].fp(nPadMuxMode);
                }
                else
                {
                    ERRMSG("%s, Failed to gpio_request %s !\n", __FUNCTION__, card.dts->audio_dts_padmux_list[i].str);
                    ERRMSG("%s, %s will use default !\n", __FUNCTION__, card.dts->audio_dts_padmux_list[i].str);
                }
            }
        }

        ret = CamofPropertyReadU32(pDevNode, dts_keep_i2s_clk_str, &nKeepI2sClk);
        if (ret == 0)
        {
            HalAudI2sSetKeepClk(nKeepI2sClk);
        }
        else
        {
            ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, dts_keep_i2s_clk_str);
        }

        ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_pcm_str, &nI2sPcmMode);
        if (ret == 0)
        {
            HalAudI2sSetPcmMode(nI2sPcmMode);
        }

        if (card.dts->audio_dts_i2s_Rx_Tdm_WsPgm_str)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Rx_Tdm_WsPgm_str, &nI2sRxTdmWsPgm);
            if (ret == 0)
            {
                HalAudI2sSaveRxTdmWsPgm(nI2sRxTdmWsPgm);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Rx_Tdm_WsPgm_str);
            }
        }

        if (card.dts->audio_dts_i2s_Rx_Tdm_WsWidth_str)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Rx_Tdm_WsWidth_str, &nI2sRxTdmWsWidth);
            if (ret == 0)
            {
                HalAudI2sSaveRxTdmWsWidth(nI2sRxTdmWsWidth);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Rx_Tdm_WsWidth_str);
            }
        }

        if (card.dts->audio_dts_i2s_Rx_Tdm_WsInv_str)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Rx_Tdm_WsInv_str, &nI2sRxTdmWsInv);
            if (ret == 0)
            {
                HalAudI2sSaveRxTdmWsInv(nI2sRxTdmWsInv);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Rx_Tdm_WsInv_str);
            }
        }

        if (card.dts->audio_dts_i2s_Rx_Tdm_ChSwap_str)
        {
            ret = CamOfPropertyReadU32Array(pDevNode, card.dts->audio_dts_i2s_Rx_Tdm_ChSwap_str, aI2sRxTdmChSwap, 2);
            if (ret == 0)
            {
                HalAudI2sSaveRxTdmChSwap(aI2sRxTdmChSwap[0], aI2sRxTdmChSwap[1]);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Rx_Tdm_ChSwap_str);
            }
        }

        if (card.dts->audio_dts_i2s_Tx_Tdm_WsPgm_str)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_WsPgm_str, &nI2sTxTdmWsPgm);
            if (ret == 0)
            {
                HalAudI2sSaveTxTdmWsPgm(nI2sTxTdmWsPgm);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_WsPgm_str);
            }
        }

        if (card.dts->audio_dts_i2s_Tx_Tdm_WsWidth_str)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_WsWidth_str, &nI2sTxTdmWsWidth);
            if (ret == 0)
            {
                HalAudI2sSaveTxTdmWsWidth(nI2sTxTdmWsWidth);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_WsWidth_str);
            }
        }

        if (card.dts->audio_dts_i2s_Tx_Tdm_WsInv_str)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_WsInv_str, &nI2sTxTdmWsInv);
            if (ret == 0)
            {
                HalAudI2sSaveTxTdmWsInv((U8)nI2sTxTdmWsInv);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_WsInv_str);
            }
        }

        if (card.dts->audio_dts_i2s_Tx_Tdm_ChSwap_str)
        {
            ret = CamOfPropertyReadU32Array(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_ChSwap_str, aI2sTxTdmChSwap, 2);
            if (ret == 0)
            {
                HalAudI2sSaveTxTdmChSwap(aI2sTxTdmChSwap[0], aI2sTxTdmChSwap[1]);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_ChSwap_str);
            }
        }

        if (card.dts->audio_dts_i2s_Tx_Tdm_ActiveSlot_str)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_i2s_Tx_Tdm_ActiveSlot_str, &nI2sTxTdmActiveSlot);
            if (ret == 0)
            {
                HalAudI2sSaveTxTdmActiveSlot(nI2sTxTdmActiveSlot);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_i2s_Tx_Tdm_ActiveSlot_str);
            }
        }

        if (card.dts->audio_dts_keep_adc_power_on)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_keep_adc_power_on, &nKeepAdcPowerOn);
            if (ret == 0)
            {
                HalAudKeepAdcPowerOn(nKeepAdcPowerOn);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_keep_adc_power_on);
            }
        }

        if (card.dts->audio_dts_keep_dac_power_on)
        {
            ret = CamofPropertyReadU32(pDevNode, card.dts->audio_dts_keep_dac_power_on, &nKeepDacPowerOn);
            if (ret == 0)
            {
                HalAudKeepDacPowerOn(nKeepDacPowerOn);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_keep_dac_power_on);
            }
        }

        if (card.dts->audio_dts_dmic_bck_mode_8k_str)
        {
            if (!CamofPropertyReadU32(pDevNode, card.dts->audio_dts_dmic_bck_mode_8k_str, &nDmicBckMode8K)
                && !CamofPropertyReadU32(pDevNode, card.dts->audio_dts_dmic_bck_mode_16k_str, &nDmicBckMode16K)
                && !CamofPropertyReadU32(pDevNode, card.dts->audio_dts_dmic_bck_mode_32k_str, &nDmicBckMode32K)
                && !CamofPropertyReadU32(pDevNode, card.dts->audio_dts_dmic_bck_mode_48k_str, &nDmicBckMode48K))
            {
                HalAudDigMicBckMode(nDmicBckMode8K, nDmicBckMode16K, nDmicBckMode32K, nDmicBckMode48K);
            }
            else
            {
                ERRMSG("%s, Failed to get %s attr !\n", __FUNCTION__, card.dts->audio_dts_dmic_bck_mode_8k_str);
            }
        }

        if (card.dts->audio_dts_adc23_mode_str
            && !CamofPropertyReadU32(pDevNode, card.dts->audio_dts_adc23_mode_str, &nAdcMode23))
        {
            HalAudAtopSetAdcMode(nAdcMode23);
        }
    }
    else
    {
        ERRMSG("%s, Failed to find device node !\n", __FUNCTION__);
        ERRMSG("IRQ ID will use default:%d !\n", INFINITY_IRQ_ID);
        ERRMSG("amp-gpio chn0 will use default:%d %d !\n", _gaAmpGpio[0], _gaAmpGpio[1]);
        ERRMSG("amp-gpio chn1 will use default:%d %d !\n", _gaAmpGpio[2], _gaAmpGpio[3]);
        ERRMSG("All padmux will use default !\n");
        return;
    }

    clk = of_clk_get(pDevNode, 0);
    of_node_put(pDevNode);
    if (IS_ERR(clk))
    {
        ERRMSG("Get audio clock fail!\n");
        return;
    }

    CamClkPrepareEnable(clk);
    clk_put(clk);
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

unsigned int DrvAudApiAoAmpEnable(unsigned int bEnable, signed char s8Ch)
{
    if (_gaAmpGpio[0] == AMP_GPIO_INVALID && _gaAmpGpio[2] == AMP_GPIO_INVALID)
    {
        return TRUE;
    }

    if (bEnable == TRUE)
    {
        if (s8Ch == 0)
        {
            if (_gaAmpGpio[0] != AMP_GPIO_INVALID)
                camdriver_gpio_direction_output(NULL, _gaAmpGpio[0], _gaAmpGpio[1]);
        }
        else if (s8Ch == 1)
        {
            if (_gaAmpGpio[2] != AMP_GPIO_INVALID)
                camdriver_gpio_direction_output(NULL, _gaAmpGpio[2], _gaAmpGpio[3]);
        }
        else
        {
            ERRMSG("AmpGpio channel error, in %s\n", __FUNCTION__);
        }
    }
    else
    {
        if (s8Ch == 0)
        {
            if (_gaAmpGpio[0] != AMP_GPIO_INVALID)
                camdriver_gpio_direction_output(NULL, _gaAmpGpio[0], !_gaAmpGpio[1]);
        }
        else if (s8Ch == 1)
        {
            if (_gaAmpGpio[2] != AMP_GPIO_INVALID)
                camdriver_gpio_direction_output(NULL, _gaAmpGpio[2], !_gaAmpGpio[3]);
        }
        else
        {
            ERRMSG("AmpGpio channel error, in %s\n", __FUNCTION__);
        }
    }

    return TRUE;
}

unsigned int DrvAudApiAoAmpCtrlInit(void)
{
    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (_gaAmpGpio[0] == AMP_GPIO_INVALID && _gaAmpGpio[2] == AMP_GPIO_INVALID)
    {
        return TRUE;
    }

    if (!mdrv_padmux_active())
    {
        if (_gaAmpGpio[0] != AMP_GPIO_INVALID)
            MDrv_GPIO_PadVal_Set(_gaAmpGpio[0], PINMUX_FOR_GPIO_MODE);
        if (_gaAmpGpio[2] != AMP_GPIO_INVALID)
            MDrv_GPIO_PadVal_Set(_gaAmpGpio[2], PINMUX_FOR_GPIO_MODE);
    }

    return TRUE;
}

u32 DrvAudApiIoAddress(u32 addr)
{
    return (addr + 0xDE000000);
}
