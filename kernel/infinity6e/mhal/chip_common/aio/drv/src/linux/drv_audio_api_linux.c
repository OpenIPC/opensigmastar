#include <linux/of.h>
#include <linux/clk.h>
#include <linux/interrupt.h>
#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_audio_config.h"
#include "../../../hal/infinity6e/pub/hal_audio_types.h"
#include "../../inc/drv_audio_api.h"
#include "../../inc/drv_audio_pri.h"
#include "../../../hal/common/hal_audio_os_api.h"
#include "../../../hal/common/hal_audio_api.h"
#include "cam_clkgen.h"
#include "mdrv_padmux.h"
#include "padmux.h"
#include "mdrv_gpio.h"
#include "mdrv_gpio_io.h"
#include "cam_sysfs.h"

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
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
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
                    CamOsPrintf("[AUDIO ERROR][%d] AO Runtime State %d\n", 129, ptRuntimeData->nState);
                    CamOsPrintf("[AUDIO ERROR][%d] AO UNKNOWN flags %d, %d, %d\n", 130, bTrigger, bBoundary, bLocalData);
                    CamOsPrintf("[AUDIO ERROR][%d] AO UNKNOWN interrupt %d, %d\n", 131, bTriggerInt, bBoundaryInt);
                    CamOsPrintf("[AUDIO ERROR][%d] DISABLE interrupt\n", 132);
                    HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                }
                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
        else if (bBoundary == TRUE && bBoundaryInt == TRUE)
        {
            HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
            _gpDmaStopChannelCbFn(ptDmaData->nChnId);
            ptRuntimeData->nStatus = PCM_STATUS_XRUN;
            ptRuntimeData->nState = DMA_EMPTY;
        }
        else
        {
            CamOsPrintf("[AUDIO ERROR][%d] AO Runtime State %d\n", 152, ptRuntimeData->nState);
            CamOsPrintf("[AUDIO ERROR][%d] AO UNKNOWN flags %d, %d, %d\n", 153, bTrigger, bBoundary, bLocalData);
            CamOsPrintf("[AUDIO ERROR][%d] AO UNKNOWN interrupt %d, %d\n", 154, bTriggerInt, bBoundaryInt);
            CamOsPrintf("[AUDIO ERROR][%d] DISABLE interrupt\n", 155);
            HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            CamOsTsemUp(&ptRuntimeData->tSleep);
            CamOsSpinLockIrqSave(&ptDmaData->tLock);
        }
    }
    else if (ptRuntimeData->eStream == PCM_STREAM_CAPTURE && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
    {
        if (ptRuntimeData->nState != DMA_OVERRUN)
        {
            if (bBoundary == TRUE && bBoundaryInt == TRUE)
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
                    CamOsPrintf("[AUDIO ERROR][%d] AI Runtime State %d\n", 191, ptRuntimeData->nState);
                    CamOsPrintf("[AUDIO ERROR][%d] AI UNKNOWN flags %d, %d, %d\n", 192, bTrigger, bBoundary, bLocalData);
                    CamOsPrintf("[AUDIO ERROR][%d] AI UNKNOWN interrupt %d, %d\n", 193, bTriggerInt, bBoundaryInt);
                    CamOsPrintf("[AUDIO ERROR][%d] DISABLE interrupt\n", 194);
                    HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
                }
                CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
                CamOsTsemUp(&ptRuntimeData->tSleep);
                CamOsSpinLockIrqSave(&ptDmaData->tLock);
            }
        }
        else if (bBoundary == TRUE && bBoundaryInt == TRUE)
        {
            HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
            _gpDmaStopChannelCbFn(ptDmaData->nChnId);
            ptRuntimeData->nStatus = PCM_STATUS_XRUN;
            ptRuntimeData->nState = DMA_OVERRUN;
        }
        else
        {
            CamOsPrintf("[AUDIO ERROR][%d] AI Runtime State %d\n", 215, ptRuntimeData->nState);
            CamOsPrintf("[AUDIO ERROR][%d] AI UNKNOWN flags %d, %d, %d\n", 216, bTrigger, bBoundary, bLocalData);
            CamOsPrintf("[AUDIO ERROR][%d] AI UNKNOWN interrupt %d, %d\n", 217, bTriggerInt, bBoundaryInt);
            CamOsPrintf("[AUDIO ERROR][%d] DISABLE interrupt\n", 218);
            HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            CamOsTsemUp(&ptRuntimeData->tSleep);
            CamOsSpinLockIrqSave(&ptDmaData->tLock);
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
    void *pvVar1;
    int iVar3;
    char *p1;
    char *pcVar4;
    int local_58;
    BOOL local_54;
    BOOL local_50;
    u32 local_4c;
    BOOL local_48;
    u32 local_44;
    u32 local_40;
    u32 local_3c;
    u32 aI2sRxTdmChSwap[2];
    u32 aI2sTxTdmChSwap[2];
    u32 nKeepAdc = 0;
    u32 nKeepDac = 0;

    aI2sRxTdmChSwap[0] = 0;
    aI2sRxTdmChSwap[1] = 0;
    aI2sTxTdmChSwap[0] = 0;
    aI2sTxTdmChSwap[1] = 0;
    local_54 = 0;
    local_50 = 0;
    local_4c = 0;
    local_48 = 0;
    local_44 = 0;
    local_40 = 0;
    local_3c = 0;
    if ((card.dts)->audio_dts_compatible_str != NULL)
    {
        pcVar4 = (card.dts)->audio_dts_amp_gpio_str;
        if (pcVar4 != NULL)
        {
            p1 = (card.dts)->audio_dts_keep_i2s_clk_str;
            if (p1 != NULL)
            {
                pvVar1 = of_find_compatible_node (NULL,NULL,(card.dts)->audio_dts_compatible_str);
                if (pvVar1 == NULL)
                {
                    CamOsPrintf("[AUDIO ERROR]%s, Failed to find device node !\n", __FUNCTION__);
                    CamOsPrintf("[AUDIO ERROR]IRQ ID will use default:%d !\n", INFINITY_IRQ_ID);
                    CamOsPrintf("[AUDIO ERROR]amp-gpio will use default:%d %d !\n", _gaAmpGpio[0], _gaAmpGpio[1]);
                    pcVar4 = "[AUDIO ERROR]All padmux will use default !\n";
                }
                else
                {
                    INFINITY_IRQ_ID = CamOfIrqToResource(pvVar1,0,NULL);
                    if (CamOfPropertyReadU32Array(pvVar1,pcVar4,_gaAmpGpio,2) == 0)
                    {
                        if (mdrv_padmux_active() != 0)
                            HalAudOsApiChangeAmpGpio(_gaAmpGpio);
                        if ((_gaAmpGpio[0] != 0xffff) && CamGpioRequest(_gaAmpGpio[0],pcVar4) != 0)
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to gpio_request amp-gpio !\n", __FUNCTION__) ;
                    }
                    else
                    {
                        CamOsPrintf("[AUDIO ERROR]%s, Failed to gpio_request amp-gpio !\n", __FUNCTION__);
                        CamOsPrintf("[AUDIO ERROR]%s, amp-gpio will use default:%d %d !\n", __FUNCTION__, _gaAmpGpio[0], _gaAmpGpio[1]);
                    }
                    if (mdrv_padmux_active() != 0)
                    {
                        HalAudOsApiPreSetAllPadmux();
                    }
                    else
                    {
                        for (iVar3 = 0; iVar3 < (card.dts)->num_padmux; iVar3 = iVar3 + 1)
                        {
                            if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_padmux_list[iVar3].str,&local_58)) == 0)
                            {
                                (*(card.dts)->audio_dts_padmux_list[iVar3].fp)(local_58);
                            }
                            else
                            {
                                CamOsPrintf("[AUDIO ERROR]%s, Failed to gpio_request %s !\n", __FUNCTION__, (card.dts)->audio_dts_padmux_list[iVar3].str);
                                CamOsPrintf("[AUDIO ERROR]%s, %s will use default !\n", __FUNCTION__, (card.dts)->audio_dts_padmux_list[iVar3].str);
                            }
                        }
                    }
                    if (CamofPropertyReadU32(pvVar1,p1,&local_54) == 0)
                    {
                        HalAudI2sSetKeepClk(local_54);
                    }
                    else
                        CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, p1);
                    if ((card.dts)->audio_dts_i2s_Rx_Tdm_WsPgm_str != NULL)
                    {
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Rx_Tdm_WsPgm_str,&local_50)) == 0)
                        {
                            HalAudI2sSaveRxTdmWsPgm(local_50);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Rx_Tdm_WsPgm_str);
                    }
                    if ((card.dts)->audio_dts_i2s_Rx_Tdm_WsWidth_str != NULL)
                    {
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Rx_Tdm_WsWidth_str,&local_4c)) == 0)
                        {
                            HalAudI2sSaveRxTdmWsWidth((U8)local_4c);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Rx_Tdm_WsWidth_str);
                    }
                    if ((card.dts)->audio_dts_i2s_Rx_Tdm_ChSwap_str != NULL)
                    {
                        if ((CamOfPropertyReadU32Array (pvVar1,(card.dts)->audio_dts_i2s_Rx_Tdm_ChSwap_str,aI2sRxTdmChSwap,2) ) == 0)
                        {
                            HalAudI2sSaveRxTdmChSwap((U8)aI2sRxTdmChSwap[0],(U8)aI2sRxTdmChSwap[1]);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Rx_Tdm_ChSwap_str);
                    }
                    if ((card.dts)->audio_dts_i2s_Tx_Tdm_WsPgm_str != NULL)
                    {
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Tx_Tdm_WsPgm_str,&local_48)) == 0)
                        {
                            HalAudI2sSaveTxTdmWsPgm(local_48);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Tx_Tdm_WsPgm_str);
                    }
                    if ((card.dts)->audio_dts_i2s_Tx_Tdm_WsWidth_str != NULL)
                    {
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Tx_Tdm_WsWidth_str,&local_44)) == 0)
                        {
                            HalAudI2sSaveTxTdmWsWidth((U8)local_44);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Tx_Tdm_WsWidth_str);
                    }
                    if ((card.dts)->audio_dts_i2s_Tx_Tdm_ChSwap_str != NULL)
                    {
                        if ((CamOfPropertyReadU32Array (pvVar1,(card.dts)->audio_dts_i2s_Tx_Tdm_ChSwap_str,aI2sTxTdmChSwap,2) ) == 0)
                        {
                            HalAudI2sSaveTxTdmChSwap((U8)aI2sTxTdmChSwap[0],(U8)aI2sTxTdmChSwap[1]);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Tx_Tdm_ChSwap_str);
                    }
                    if ((card.dts)->audio_dts_i2s_Tx_Tdm_ActiveSlot_str != NULL)
                    {
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Tx_Tdm_ActiveSlot_str,&local_40)) == 0)
                        {
                            HalAudI2sSaveTxTdmActiveSlot((U8)local_40);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Tx_Tdm_ActiveSlot_str);
                    }
                    if ((card.dts)->audio_dts_keep_adc_power_on_str != NULL)
                    {
                        if (CamofPropertyReadU32(pvVar1, (card.dts)->audio_dts_keep_adc_power_on_str, &nKeepAdc) == 0)
                            HalAudKeepAdcPowerOn((U8)nKeepAdc);
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_keep_adc_power_on_str);
                    }
                    if ((card.dts)->audio_dts_keep_dac_power_on_str != NULL)
                    {
                        if (CamofPropertyReadU32(pvVar1, (card.dts)->audio_dts_keep_dac_power_on_str, &nKeepDac) == 0)
                            HalAudKeepDacPowerOn((U8)nKeepDac);
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_keep_dac_power_on_str);
                    }
                    if ((card.dts)->audio_dts_dmic_bck_mode_str != NULL)
                    {
                        if (CamofPropertyReadU32(pvVar1,(card.dts)->audio_dts_dmic_bck_mode_str,&local_3c) == 0)
                        {
                            HalAudDigMicBckMode((U8)local_3c);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_dmic_bck_mode_str);
                    }
                    pvVar1 = of_clk_get(pvVar1,0);
                    if (pvVar1 != NULL)
                    {
                        if ((CamClkPrepare(pvVar1) == 0) && CamClkEnable(pvVar1) != 0)
                            CamClkUnprepare(pvVar1);
                        clk_put(pvVar1);
                        return;
                    }
                    pcVar4 = "[AUDIO ERROR]Get audio clock fail!\n";
                }
                CamOsPrintf(pcVar4);
                return;
            }
            pcVar4 = "[AUDIO ERROR]%s, audio_dts_keep_i2s_clk_str = NULL !\n";
        }
        else
            pcVar4 = "[AUDIO ERROR]%s, audio_dts_amp_gpio_str = NULL !\n";
    }
    else
        pcVar4 = "[AUDIO ERROR]%s, audio_dts_compatible_str = NULL !\n";
    CamOsPrintf(pcVar4,"DrvAudApiDtsInit");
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
    u32 uVar1;

    if (_gaAmpGpio[0] != 0xffff)
    {
        uVar1 = _gaAmpGpio[1];
        if (bEnable != 1)
        {
            uVar1 = (u32)(_gaAmpGpio[1] == 0);
        }
        camdriver_gpio_direction_output(0,_gaAmpGpio[0],uVar1);
    }
    return 1;
}

unsigned int DrvAudApiAoAmpCtrlInit(void)
{
    if (_gaAmpGpio[0] != AMP_GPIO_INVALID && !mdrv_padmux_active())
        MDrv_GPIO_PadVal_Set(_gaAmpGpio[0], PINMUX_FOR_GPIO_MODE);
    return TRUE;
}

u32 DrvAudApiIoAddress(u32 addr)
{
    return (addr + 0xDE000000);
}
