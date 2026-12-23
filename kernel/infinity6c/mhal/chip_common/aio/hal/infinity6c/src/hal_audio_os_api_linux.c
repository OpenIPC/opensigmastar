#include <linux/clk.h>
#include <linux/of.h>

#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"
#include "mdrv_padmux.h"
#include "mdrv_puse.h"
#include "../../../drv/pub/mhal_audio_common.h"
#include "../../common/hal_audio_common.h"
#include "../pub/hal_audio_sys.h"
#include "../pub/hal_audio_types.h"
#include "../../common/hal_audio_api.h"
#include "../../common/hal_audio_os_api.h"
#include "mdrv_gpio.h"
#include "mdrv_gpio_io.h"

#define AMP_GPIO_NONE 0xFFFF

static unsigned int g_aioIrqId;
static unsigned int g_aAmpGpio[4];

int HalAudApiDtsInit(void)
{
    int                 ret;
    struct device_node *pDevNode;
    unsigned int        nI2sRxTdmWsPgm     = 0;
    unsigned int        nI2sRxTdmWsWidth   = 0;
    unsigned int        nI2sRxTdmWsInv     = 0;
    unsigned int        nI2sRxTdmBckInv    = 0;
    unsigned int        aI2sRxTdmChSwap[2] = {0};
    unsigned int        nI2sRxTdmPcm       = 0;
    unsigned int        aHpfStatus[2]      = {0};
    unsigned int        nDmicBckMode8K     = 7;
    unsigned int        nDmicBckMode16K    = 12;
    unsigned int        nDmicBckMode32K    = 15;
    unsigned int        nDmicBckMode48K    = 16;
    unsigned int        nDmicBckExtMode    = 0;
    unsigned int        nVadActive         = 0;
    unsigned int        nKeepAdcPowerOn    = 0;
    unsigned int        nKeepDacPowerOn    = 0;
    struct clk         *clk;

    pDevNode = of_find_compatible_node(NULL, NULL, "sstar,audio");
    if (!pDevNode)
    {
        return -1;
    }
    of_node_get(pDevNode);

    g_aioIrqId = CamOfIrqToResource(pDevNode, 0, NULL);

    if (mdrv_padmux_active())
    {
        g_aAmpGpio[0] = mdrv_padmux_getpad(MDRV_PUSE_AIO_AMP_PWR);
        g_aAmpGpio[1] = 1;
        ret           = HalAudApiAoAmpEnable(0, 0);
        if (ret)
        {
            return -1;
        }

        g_aAmpGpio[2] = mdrv_padmux_getpad(MDRV_PUSE_AIO_AMP_PWR);
        g_aAmpGpio[3] = 1;
        ret           = HalAudApiAoAmpEnable(0, 1);
        if (ret)
        {
            return -1;
        }
    }
    else
    {
        ret = CamOfPropertyReadU32Array(pDevNode, "amp-pad", g_aAmpGpio, 4);
        if (ret)
        {
            return -1;
        }

        if (g_aAmpGpio[0] != AMP_GPIO_NONE)
        {
            MDrv_GPIO_PadVal_Set((U8)g_aAmpGpio[0], 0);
            ret = HalAudApiAoAmpEnable(0, 0);
            if (ret)
            {
                return -1;
            }
        }

        if (g_aAmpGpio[2] != AMP_GPIO_NONE)
        {
            MDrv_GPIO_PadVal_Set((U8)g_aAmpGpio[2], 0);
            ret = HalAudApiAoAmpEnable(0, 1);
            if (ret)
            {
                return -1;
            }
        }
    }

    ret = CamofPropertyReadU32(pDevNode, "i2s-pcm", &nI2sRxTdmPcm);
    if (ret)
    {
        return -1;
    }
    ret = HalAudI2sSetPcmMode(nI2sRxTdmPcm);
    if (ret)
    {
        return -1;
    }

    ret = CamofPropertyReadU32(pDevNode, "i2s-rx-tdm-ws-pgm", &nI2sRxTdmWsPgm);
    if (ret)
    {
        return -1;
    }
    ret = HalAudI2sSaveRxTdmWsPgm(nI2sRxTdmWsPgm);
    if (ret)
    {
        return -1;
    }

    ret = CamofPropertyReadU32(pDevNode, "i2s-rx-tdm-ws-width", &nI2sRxTdmWsWidth);
    if (ret)
    {
        return -1;
    }
    ret = HalAudI2sSaveRxTdmWsWidth(nI2sRxTdmWsWidth);
    if (ret)
    {
        return -1;
    }

    ret = CamofPropertyReadU32(pDevNode, "i2s-rx-tdm-ws-inv", &nI2sRxTdmWsInv);
    if (ret)
    {
        return -1;
    }
    ret = HalAudI2sSaveRxTdmWsInv(nI2sRxTdmWsInv);
    if (ret)
    {
        return -1;
    }

    ret = CamofPropertyReadU32(pDevNode, "i2s-rx-tdm-bck-inv", &nI2sRxTdmBckInv);
    if (ret)
    {
        return -1;
    }
    ret = HalAudI2sSaveTdmBckInv(E_AUDIO_TDM_RXA, nI2sRxTdmBckInv);
    if (ret)
    {
        return -1;
    }

    ret = CamOfPropertyReadU32Array(pDevNode, "i2s-rx-tdm-ch-swap", aI2sRxTdmChSwap, 2);
    if (ret)
    {
        return -1;
    }
    ret = HalAudI2sSaveRxTdmChSwap(aI2sRxTdmChSwap[1], aI2sRxTdmChSwap[0]);
    if (ret)
    {
        return -1;
    }

    ret = CamOfPropertyReadU32Array(pDevNode, "hpf-adc1-dmic2ch-level", aHpfStatus, 2);
    if (ret)
    {
        return -1;
    }
    if (aHpfStatus[0] == 1)
    {
        HalAudSetHpf(E_AUD_HPF_ADC1_DMIC_2CH, aHpfStatus[1]);
    }

    ret = CamOfPropertyReadU32Array(pDevNode, "hpf-dmic4ch-level", aHpfStatus, 2);
    if (ret)
    {
        return -1;
    }
    if (aHpfStatus[0] == 1)
    {
        HalAudSetHpf(E_AUD_HPF_DMIC_4CH, aHpfStatus[1]);
    }

    if (!CamofPropertyReadU32(pDevNode, "dmic-bck-mode-8k", &nDmicBckMode8K)
        && !CamofPropertyReadU32(pDevNode, "dmic-bck-mode-16k", &nDmicBckMode16K)
        && !CamofPropertyReadU32(pDevNode, "dmic-bck-mode-32k", &nDmicBckMode32K)
        && !CamofPropertyReadU32(pDevNode, "dmic-bck-mode-48k", &nDmicBckMode48K))
    {
        HalAudDigMicBckMode(nDmicBckMode8K, nDmicBckMode16K, nDmicBckMode32K, nDmicBckMode48K);
    }

    if (!CamofPropertyReadU32(pDevNode, "dmic-bck-ext-mode", &nDmicBckExtMode))
    {
        HalAudDigMicBckExtMode(nDmicBckExtMode);
    }

    if (!CamofPropertyReadU32(pDevNode, "vad-active", &nVadActive))
    {
        HalAudVadSetValue((U8)nVadActive);
    }

    if (!CamofPropertyReadU32(pDevNode, "keep_adc_power_on", &nKeepAdcPowerOn))
    {
        HalAudKeepAdcPowerOn(nKeepAdcPowerOn);
    }

    if (!CamofPropertyReadU32(pDevNode, "keep_dac_power_on", &nKeepDacPowerOn))
    {
        HalAudKeepDacPowerOn(nKeepDacPowerOn);
    }

    clk = of_clk_get(pDevNode, 0);
    if (!clk)
    {
        return -1;
    }
    CamClkPrepareEnable(clk);
    clk_put(clk);
    of_node_put(pDevNode);

    return 0;
}

int HalAudApiAoAmpEnable(unsigned int bEnable, signed char s8Ch)
{
    if (g_aAmpGpio[0] == AMP_GPIO_NONE && g_aAmpGpio[2] == AMP_GPIO_NONE)
    {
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
            return -1;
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
            return -1;
        }
    }

    return 0;
}

int HalAudApiGetIrqId(unsigned int *pIrqId)
{
    *pIrqId = g_aioIrqId;
    return 0;
}
