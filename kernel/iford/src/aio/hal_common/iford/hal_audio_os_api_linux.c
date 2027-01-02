#include "cam_os_wrapper.h"
#include "drv_gpio.h"
#include "drv_gpio_io.h"
#include "drv_padmux.h"
#include "drv_puse.h"
#include "../mhal_audio_common.h"
#include "../hal_audio_common.h"
#include "../hal_audio_api.h"
#include "../hal_audio_os_api.h"
#include "hal_audio_sys.h"
#include "hal_audio_types.h"
#include "aio_init.h"

#define AMP_GPIO_NONE 0xFFFF

static unsigned int g_aAmpGpio[4];
static unsigned int g_aioIrqId;

int HalAudApiDtsInit(void)
{
    int    ret;
    MI_U32 nIrqId           = 0;
    MI_U32 nValue           = 0;
    MI_U32 aHpfLevel[2]     = {0};
    MI_U32 aRxTdmChSwap[4]  = {0};
    MI_U32 aTxTdmChSwap[4]  = {0};
    MI_U32 aAdcOutSel[4]    = {0};
    MI_U32 aDmicBckMode[4]  = {0};

    ret = _GetU32InfoFromDtsByType(E_INFO_TYPE_IRQ_NUM, &nIrqId);
    if (ret)
    {
        CamOsPrintf("[AUDIO HAL] %s[%d], Failed to get Audio Irq Num!\n", __FUNCTION__, 105);
        return -1;
    }
    g_aioIrqId = nIrqId;

    ret = _GetArrayInfoFromDtsByType(E_INFO_TYPE_AMP_GPIO, g_aAmpGpio, 4);
    if (drv_padmux_active())
    {
        g_aAmpGpio[0] = drv_padmux_getpad(MDRV_PUSE_AIO_AMP_PWR);
        ret |= HalAudApiAoAmpEnable(0, 0);
        if (ret)
        {
            CamOsPrintf("[AUDIO HAL] %s[%d], Failed to HalAudApiAoAmpEnable!\n", __FUNCTION__, 152);
        }

        g_aAmpGpio[2] = drv_padmux_getpad(MDRV_PUSE_AIO_AMP_PWR);
        ret |= HalAudApiAoAmpEnable(0, 1);
        if (ret)
        {
            CamOsPrintf("[AUDIO HAL] %s[%d], Failed to HalAudApiAoAmpEnable!\n", __FUNCTION__, 161);
        }
    }
    else if (!ret)
    {
        if (g_aAmpGpio[0] != AMP_GPIO_NONE)
        {
            sstar_gpio_pad_val_set((u8)g_aAmpGpio[0], 0);
            ret |= HalAudApiAoAmpEnable(0, 0);
            if (ret)
            {
                CamOsPrintf("[AUDIO HAL] %s[%d], Failed to HalAudApiAoAmpEnable!\n", __FUNCTION__, 122);
            }
        }

        if (g_aAmpGpio[2] != AMP_GPIO_NONE)
        {
            sstar_gpio_pad_val_set((u8)g_aAmpGpio[2], 0);
            ret |= HalAudApiAoAmpEnable(0, 1);
            if (ret)
            {
                CamOsPrintf("[AUDIO HAL] %s[%d], Failed to HalAudApiAoAmpEnable!\n", __FUNCTION__, 134);
            }
        }
    }
    else
    {
        CamOsPrintf("[AUDIO HAL] %s[%d], Failed to gpio_request amp-pad !\n", __FUNCTION__, 141);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_RX0_TDM_WS_PGM, &nValue))
    {
        HalAudI2sSaveTdmWsPgm(E_AUDIO_TDM_RXA, nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_RX0_TDM_WS_WIDTH, &nValue))
    {
        HalAudI2sSaveTdmWsWidth(E_AUDIO_TDM_RXA, nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_RX0_TDM_WS_INV, &nValue))
    {
        HalAudI2sSaveTdmWsInv(E_AUDIO_TDM_RXA, nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_RX0_TDM_BCK_INV, &nValue))
    {
        HalAudI2sSaveTdmBckInv(E_AUDIO_TDM_RXA, nValue);
    }

    if (0 == _GetArrayInfoFromDtsByType(E_INFO_TYPE_I2S_RX0_TDM_CH_SWAP, aRxTdmChSwap, 4))
    {
        HalAudI2sSaveTdmChSwap(E_AUDIO_TDM_RXA, aRxTdmChSwap[0], aRxTdmChSwap[1], aRxTdmChSwap[2], aRxTdmChSwap[3]);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_TX0_TDM_WS_PGM, &nValue))
    {
        HalAudI2sSaveTdmWsPgm(E_AUDIO_TDM_TXA, nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_TX0_TDM_WS_WIDTH, &nValue))
    {
        HalAudI2sSaveTdmWsWidth(E_AUDIO_TDM_TXA, nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_TX0_TDM_WS_INV, &nValue))
    {
        HalAudI2sSaveTdmWsInv(E_AUDIO_TDM_TXA, nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_TX0_TDM_BCK_INV, &nValue))
    {
        HalAudI2sSaveTdmBckInv(E_AUDIO_TDM_TXA, nValue);
    }

    if (0 == _GetArrayInfoFromDtsByType(E_INFO_TYPE_I2S_TX0_TDM_CH_SWAP, aTxTdmChSwap, 4))
    {
        HalAudI2sSaveTdmChSwap(E_AUDIO_TDM_TXA, aTxTdmChSwap[0], aTxTdmChSwap[1], aTxTdmChSwap[2], aTxTdmChSwap[3]);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_TX0_TDM_ACTIVE_SLOT, &nValue))
    {
        HalAudI2sSaveTxTdmActiveSlot(nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_RX_MODE, &nValue))
    {
        HalDtsI2sSetRxMode(nValue);
    }

    if (0 == _GetArrayInfoFromDtsByType(E_INFO_TYPE_HPF_ADC1_LEVEL, aHpfLevel, 2))
    {
        if (aHpfLevel[0] <= 1)
        {
            HalDtsSetHpf(E_AUD_HPF_ADC1, aHpfLevel[1], aHpfLevel[0]);
        }
    }

    if (0 == _GetArrayInfoFromDtsByType(E_INFO_TYPE_HPF_DMIC_LEVEL, aHpfLevel, 2))
    {
        if (aHpfLevel[0] <= 1)
        {
            HalDtsSetHpf(E_AUD_HPF_DMIC, aHpfLevel[1], aHpfLevel[0]);
        }
    }

    if (0 == _GetArrayInfoFromDtsByType(E_INFO_TYPE_DMIC_BCK_MODE, aDmicBckMode, 4))
    {
        HalDtsDmicBckMode(aDmicBckMode[0], aDmicBckMode[1], aDmicBckMode[2], aDmicBckMode[3]);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_DMIC_BCK_EXT_MODE, &nValue))
    {
        HalDtsDmicBckExtMode(nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_KEEP_ADC_POWER_ON, &nValue))
    {
        HalDtsKeepAdcPowerOn(nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_KEEP_DAC_POWER_ON, &nValue))
    {
        HalDtsKeepDacPowerOn(nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_RX_SHORT_FF_MODE, &nValue))
    {
        HalDtsI2sRxShortFF(nValue);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_TX_SHORT_FF_MODE, &nValue))
    {
        HalDtsI2sTxShortFF(nValue);
    }

    if (0 == _GetArrayInfoFromDtsByType(E_INFO_TYPE_ADC_OUT_SEL, aAdcOutSel, 2))
    {
        HalDtsAdcOutSel(aAdcOutSel[0], aAdcOutSel[1], aAdcOutSel[2], aAdcOutSel[3]);
    }

    if (0 == _GetU32InfoFromDtsByType(E_INFO_TYPE_ADC_CH_INMUX, &nValue))
    {
        HalDtsAdcChInmux(nValue);
    }

    return 0;
}

int HalAudApiAoAmpEnable(MI_BOOL bEnable, MI_S8 s8Ch)
{
    int ret = 0;

    if (g_aAmpGpio[0] == AMP_GPIO_NONE && g_aAmpGpio[2] == AMP_GPIO_NONE)
    {
        CamOsPrintf("[AUDIO HAL]AmpGpio chn0 & chn1 = PAD_UNKNOWN in %s\n", __FUNCTION__);
        return 0;
    }

    if (bEnable == 1)
    {
        if (s8Ch == 0)
        {
            if (g_aAmpGpio[0] != AMP_GPIO_NONE)
            {
                camdriver_gpio_direction_output(NULL, g_aAmpGpio[0], g_aAmpGpio[1]);
            }
        }
        else if (s8Ch == 1)
        {
            if (g_aAmpGpio[2] != AMP_GPIO_NONE)
            {
                camdriver_gpio_direction_output(NULL, g_aAmpGpio[2], g_aAmpGpio[3]);
            }
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]AmpGpio channel error, in %s\n", __FUNCTION__);
            ret = -1;
        }
    }
    else
    {
        if (s8Ch == 0)
        {
            if (g_aAmpGpio[0] != AMP_GPIO_NONE)
            {
                camdriver_gpio_direction_output(NULL, g_aAmpGpio[0], !g_aAmpGpio[1]);
            }
        }
        else if (s8Ch == 1)
        {
            if (g_aAmpGpio[2] != AMP_GPIO_NONE)
            {
                camdriver_gpio_direction_output(NULL, g_aAmpGpio[2], !g_aAmpGpio[3]);
            }
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]AmpGpio channel error, in %s\n", __FUNCTION__);
            ret = -1;
        }
    }

    return ret;
}

int HalAudApiGetIrqId(unsigned int *pIrqId)
{
    *pIrqId = g_aioIrqId;
    return 0;
}
