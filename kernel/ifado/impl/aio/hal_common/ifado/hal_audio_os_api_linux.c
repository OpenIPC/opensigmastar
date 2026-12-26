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
#include "../../../../linux/init/aio/aio_init.h"

#define AMP_GPIO_NONE 0xFFFF

static unsigned int g_aAmpGpio[4];
static unsigned int g_aioIrqId;

int HalAudApiDtsInit(void)
{
    MI_U32 nIrqId          = 0;
    MI_U32 nDmicBckMode    = 2;
    MI_U32 nHpfLevel       = 0;
    MI_U32 nI2sBckInv      = 0;
    MI_U32 nKeepPowerOn    = 0;

    if (_GetU32InfoFromDtsByType(E_INFO_TYPE_IRQ_NUM, &nIrqId))
    {
        return -1;
    }
    g_aioIrqId = nIrqId;

    if (_GetU32InfoFromDtsByType(E_INFO_TYPE_DMIC_BCK_MODE, &nDmicBckMode))
    {
        return -1;
    }
    HalAudDigMicBckMode(nDmicBckMode);

    if (_GetU32InfoFromDtsByType(E_INFO_TYPE_HPF_ADC1_LEVEL, &nHpfLevel))
    {
        return -1;
    }
    HalDtsSetHpf(0, nHpfLevel != 0xFF, nHpfLevel);

    if (_GetU32InfoFromDtsByType(E_INFO_TYPE_I2S_RX0_TDM_BCK_INV, &nI2sBckInv))
    {
        return -1;
    }
    HalAudI2sSetBckInv(nI2sBckInv);

    if (_GetU32InfoFromDtsByType(E_INFO_TYPE_KEEP_ADC_POWER_ON, &nKeepPowerOn))
    {
        return -1;
    }
    HalDtsKeepAdcPowerOn(nKeepPowerOn);

    if (_GetU32InfoFromDtsByType(E_INFO_TYPE_KEEP_DAC_POWER_ON, &nKeepPowerOn))
    {
        return -1;
    }
    HalDtsKeepDacPowerOn(nKeepPowerOn);

    g_aAmpGpio[0] = drv_padmux_getpad(MDRV_PUSE_AIO_AMP_PWR);
    g_aAmpGpio[1] = 1;
    HalAudApiAoAmpEnable(0, 0);

    g_aAmpGpio[2] = drv_padmux_getpad(MDRV_PUSE_AIO_AMP_PWR);
    g_aAmpGpio[3] = 1;
    HalAudApiAoAmpEnable(0, 1);

    return 0;
}

int HalAudApiAoAmpEnable(MI_BOOL bEnable, MI_S8 s8Ch)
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
