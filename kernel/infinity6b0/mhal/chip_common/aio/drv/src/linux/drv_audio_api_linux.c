#include <linux/of.h>
#include <linux/clk.h>
#include <linux/interrupt.h>
#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_audio_config.h"
#include "../../../hal/infinity6b0/pub/hal_audio_types.h"
#include "../../inc/drv_audio_api.h"
#include "../../inc/drv_audio_pri.h"
#include "../../../hal/common/hal_audio_api.h"
#include "../../../hal/common/hal_audio_os_api.h"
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
unsigned int DrvAudApiIoAddress(unsigned int addr);

static unsigned int INFINITY_IRQ_ID;

static unsigned int _gaAmpGpio[2] = {0xFFFF};

static DmaStopChannelCbFn _gpDmaStopChannelCbFn;

static irqreturn_t _AudDmaIrq(int irq, void *dev_id)
{
    u16 uVar1;
    char *a0;
    u32 a1;
    int iVar2;
    void *p0;
    u16 uVar3;
    u32 bTrigger;
    BOOL local_30;
    u32 bLocalData;
    BOOL local_28;
    BOOL local_24;

    iVar2 = *(int *)((int)dev_id + 0x68);
    bTrigger = 0;
    p0 = (void *)(iVar2 + 0x30);
    local_30 = 0;
    bLocalData = 0;
    local_28 = 0;
    local_24 = 0;
    CamOsSpinLockIrqSave(p0);
    HalAudDmaGetFlags((u32)*(u16 *)(iVar2 + 0x14),&bTrigger,&local_30,&bLocalData);
    HalAudDmaGetInt((u32)*(u16 *)(iVar2 + 0x14),&local_28,&local_24);
    if (((bTrigger == 0) || (local_28 == 0)) && ((local_30 == 0 || (local_24 == 0))))
    {
        CamOsSpinUnlockIrqRestore(p0);
        return IRQ_NONE;
    }
    a1 = (u32)*(u16 *)((int)dev_id + 0x70);
    if (*(int *)((int)dev_id + 100) == 0)
    {
        if (a1 != 0x10)
        {
            CamOsPrintf("[AUDIO ERROR]Status != RUNNING %d\n", a1);
            CamOsSpinUnlockIrqRestore(p0);
            return IRQ_HANDLED;
        }
        if (*(short *)((int)dev_id + 0x58) != 0)
        {
            if (local_30 == 1)
            {
                uVar1 = *(u16 *)(iVar2 + 0x14);
                uVar3 = 0;
            LAB_00012150:
                HalAudDmaIntEnable(uVar1,0,0);
                (*_gpDmaStopChannelCbFn)((AudDmaChn_e)*(u16 *)(iVar2 + 0x14));
                *(u16 *)((int)dev_id + 0x58) = uVar3;
                *(u16 *)((int)dev_id + 0x70) = 0x20;
                CamOsSpinUnlockIrqRestore(p0);
                return IRQ_HANDLED;
            }
            if ((*(short *)((int)dev_id + 0x58) != 1) && (bTrigger == 1))
            {
                HalAudDmaIntEnable((u32)*(u16 *)(iVar2 + 0x14),0,1);
                *(u16 *)((int)dev_id + 0x58) = 1;
            LAB_0001212c:
                CamOsSpinUnlockIrqRestore(p0);
                CamOsTsemUp((void *)((int)dev_id + 0x18));
                CamOsSpinLockIrqSave(p0);
                CamOsSpinUnlockIrqRestore(p0);
                return IRQ_HANDLED;
            }
            a0 = "[AUDIO ERROR]AO UNKNOWN interrupt %d %d %d\n";
        }
        else
        {
            if (local_30 == 1)
            {
                HalAudDmaIntEnable((u32)*(u16 *)(iVar2 + 0x14),0,0);
                (*_gpDmaStopChannelCbFn)((AudDmaChn_e)*(u16 *)(iVar2 + 0x14));
                *(u16 *)((int)dev_id + 0x58) = 0;
                *(u16 *)((int)dev_id + 0x70) = 0x20;
                CamOsSpinUnlockIrqRestore(p0);
                return IRQ_HANDLED;
            }
            a0 = "[AUDIO ERROR]AO UNKNOWN interrupt when EMPTY %d %d %d\n";
        }
    }
    else
    {
        if ((*(int *)((int)dev_id + 100) != 1) || (a1 != 0x10))
        {
            CamOsPrintf("[AUDIO ERROR]Status != RUNNING %d\n", a1);
            CamOsSpinUnlockIrqRestore(p0);
            return IRQ_HANDLED;
        }
        if (*(short *)((int)dev_id + 0x58) != 3)
        {
            if (local_30 == 1)
            {
                HalAudDmaIntEnable((u32)*(u16 *)(iVar2 + 0x14),0,0);
                (*_gpDmaStopChannelCbFn)((AudDmaChn_e)*(u16 *)(iVar2 + 0x14));
                *(u16 *)((int)dev_id + 0x70) = 0x20;
                *(u16 *)((int)dev_id + 0x58) = 3;
                CamOsSpinUnlockIrqRestore(p0);
                return IRQ_HANDLED;
            }
            if ((*(short *)((int)dev_id + 0x58) != 2) && (bTrigger == 1))
            {
                HalAudDmaIntEnable((u32)*(u16 *)(iVar2 + 0x14),0,1);
                *(u16 *)((int)dev_id + 0x58) = 2;
                goto LAB_0001212c;
            }
            a0 = "[AUDIO ERROR]AI UNKNOWN interrupt %d %d %d\n";
        }
        else
        {
            if (local_30 == 1)
            {
                uVar1 = *(u16 *)(iVar2 + 0x14);
                uVar3 = 3;
                goto LAB_00012150;
            }
            a0 = "[AUDIO ERROR]AI UNKNOWN interrupt when FULL %d %d %d\n";
        }
    }
    CamOsPrintf(a0,bTrigger,local_30,bLocalData);
    CamOsSpinUnlockIrqRestore(p0);
    return IRQ_HANDLED;
}

void DrvAudApiDtsInit(void)
{
    void *pvVar1;
    int iVar3;
    char *p1;
    char *pcVar4;
    int local_4c;
    int nKeepI2sClk;
    u32 nI2sRxTdmWsPgm;
    u32 local_40;
    u32 nI2sTxTdmWsPgm;
    u32 local_38;
    u32 local_34;
    u32 aI2sRxTdmChSwap[2];
    u32 aI2sTxTdmChSwap[2];

    aI2sRxTdmChSwap[0] = 0;
    aI2sRxTdmChSwap[1] = 0;
    aI2sTxTdmChSwap[0] = 0;
    aI2sTxTdmChSwap[1] = 0;
    nKeepI2sClk = 0;
    nI2sRxTdmWsPgm = 0;
    local_40 = 0;
    nI2sTxTdmWsPgm = 0;
    local_38 = 0;
    local_34 = 0;
    if ((card.dts)->audio_dts_compatible_str != NULL)
    {
        pcVar4 = (card.dts)->audio_dts_amp_gpio_str;
        if (pcVar4 != NULL)
        {
            p1 = (card.dts)->audio_dts_keep_i2s_clk_str;
            if (p1 != NULL)
            {
                pvVar1 = of_find_compatible_node (NULL,NULL,(card.dts)->audio_dts_compatible_str);
                if (pvVar1 != NULL)
                {
                    INFINITY_IRQ_ID = CamOfIrqToResource(pvVar1,0,NULL);
                    if (CamOfPropertyReadU32Array(pvVar1,pcVar4,_gaAmpGpio,2) == 0)
                    {
                        iVar3 = mdrv_padmux_active();
                        if (iVar3 != 0)
                            HalAudOsApiChangeAmpGpio(_gaAmpGpio);
                        if ((_gaAmpGpio[0] != 0xffff) && CamGpioRequest(_gaAmpGpio[0],pcVar4) != 0)
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to gpio_request amp-gpio !\n", __FUNCTION__) ;
                    }
                    else
                    {
                        CamOsPrintf("[AUDIO ERROR]%s, Failed to gpio_request amp-gpio !\n", __FUNCTION__);
                        CamOsPrintf("[AUDIO ERROR]%s, amp-gpio will use default:%d %d !\n", __FUNCTION__, _gaAmpGpio[0], _gaAmpGpio[1]);
                    }
                    iVar3 = mdrv_padmux_active();
                    if (iVar3 == 0)
                    {
                        for (iVar3 = 0; iVar3 < (card.dts)->num_padmux; iVar3 = iVar3 + 1)
                        {
                            if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_padmux_list[iVar3].str,&local_4c)) == 0)
                            {
                                (*(card.dts)->audio_dts_padmux_list[iVar3].fp)(local_4c);
                            }
                            else
                            {
                                CamOsPrintf("[AUDIO ERROR]%s, Failed to gpio_request %s !\n", __FUNCTION__, (card.dts)->audio_dts_padmux_list[iVar3].str);
                                CamOsPrintf("[AUDIO ERROR]%s, %s will use default !\n", __FUNCTION__, (card.dts)->audio_dts_padmux_list[iVar3].str);
                            }
                        }
                    }
                    else
                        HalAudOsApiPreSetAllPadmux();
                    if (CamofPropertyReadU32(pvVar1,p1,&nKeepI2sClk) == 0)
                    {
                        HalAudI2sSetKeepClk(nKeepI2sClk);
                    }
                    else
                        CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, p1);
                    if ((card.dts)->audio_dts_i2s_Rx_Tdm_WsPgm_str != NULL)
                    {
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Rx_Tdm_WsPgm_str,&nI2sRxTdmWsPgm)) == 0)
                        {
                            HalAudI2sSaveRxTdmWsPgm(nI2sRxTdmWsPgm);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Rx_Tdm_WsPgm_str);
                    }
                    if ((card.dts)->audio_dts_i2s_Rx_Tdm_WsWidth_str != NULL)
                    {
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Rx_Tdm_WsWidth_str,&local_40)) == 0)
                        {
                            HalAudI2sSaveRxTdmWsWidth((U8)local_40);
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
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Tx_Tdm_WsPgm_str,&nI2sTxTdmWsPgm)) == 0)
                        {
                            HalAudI2sSaveTxTdmWsPgm(nI2sTxTdmWsPgm);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Tx_Tdm_WsPgm_str);
                    }
                    if ((card.dts)->audio_dts_i2s_Tx_Tdm_WsWidth_str != NULL)
                    {
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Tx_Tdm_WsWidth_str,&local_38)) == 0)
                        {
                            HalAudI2sSaveTxTdmWsWidth((U8)local_38);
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
                        if ((CamofPropertyReadU32 (pvVar1,(card.dts)->audio_dts_i2s_Tx_Tdm_ActiveSlot_str,&local_34)) == 0)
                        {
                            HalAudI2sSaveTxTdmActiveSlot((U8)local_34);
                        }
                        else
                            CamOsPrintf("[AUDIO ERROR]%s, Failed to get %s attr !\n", __FUNCTION__, (card.dts)->audio_dts_i2s_Tx_Tdm_ActiveSlot_str);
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
                else
                {
                    CamOsPrintf("[AUDIO ERROR]%s, Failed to find device node !\n", __FUNCTION__);
                    CamOsPrintf("[AUDIO ERROR]IRQ ID will use default:%d !\n", INFINITY_IRQ_ID);
                    CamOsPrintf("[AUDIO ERROR]amp-gpio will use default:%d %d !\n", _gaAmpGpio[0], _gaAmpGpio[1]);
                    pcVar4 = "[AUDIO ERROR]All padmux will use default !\n";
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
    CamOsPrintf(pcVar4,__FUNCTION__);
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
    int iVar1;

    if ((_gaAmpGpio[0] != 0xffff) && (iVar1 = mdrv_padmux_active(), iVar1 == 0))
    {
        MDrv_GPIO_PadVal_Set(_gaAmpGpio[0] & 0xff,0);
    }
    return 1;
}

unsigned int DrvAudApiIoAddress(unsigned int addr)
{
    return (addr + 0xDE000000);
}
