#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "drv_gpio.h"
#include "drv_gpio_io.h"
#include "drv_padmux.h"
#include "../padmux/hal/ifliegen/pub/drv_puse.h"
#include "aio_init.h"
#include "mhal_audio_common.h"
#include "hal_audio_common.h"
#include "hal_audio_api.h"
#include "hal_audio_os_api.h"
#include "hal_audio_sys.h"
#include "hal_audio_types.h"

#ifndef PAD_UNKNOWN
#define PAD_UNKNOWN 0xFFFF
#endif

#define DTS_CONFIG_TABLE                                                     \
    {                                                                        \
        {"amp-pad", 4, 0}, {"i2s-rx0-tdm-bck-inv", 1, 0},                    \
        {"i2s-tx0-tdm-bck-inv", 1, 0}, {"hpf-adc1-level", 2, 0},             \
        {"dmic-bck-mode", 1, 0}, {"dmic-delay", 1, 0}, {"debug-level", 1, 0}, \
        {"keep_dac_power_on", 1, 0}, {"keep_adc_power_on", 1, 0},            \
    }

typedef enum
{
    E_DTS_AMP_GPIO_A_PAD = 0,
    E_DTS_AMP_GPIO_A_LEVEL,
    E_DTS_AMP_GPIO_B_PAD,
    E_DTS_AMP_GPIO_B_LEVEL,
    E_DTS_AMP_GPIO_TOTAL,
} DTS_AMP_GPIO;

MI_U32              g_aioIrqId;
MI_U32              g_aAmpGpio[E_DTS_AMP_GPIO_TOTAL];
DTS_CONFIG_VALUE_UN g_dtsCfgValue[E_DTS_CONFIG_KEY_TOTAL];

static MI_S32 _HAL_AUDIO_AoAmpInit(DTS_AMP_GPIO index, MI_S32 puse)
{
    MI_S32 s32Ret;

    if (drv_padmux_active())
    {
        g_aAmpGpio[index] = drv_padmux_getpad(puse);
    }
    if (g_aAmpGpio[index] == PAD_UNKNOWN)
    {
        AUD_ERR(76, "%s[%d] GPIO_PAD[%d], PUSE[%d] dosen't exist!\n", __FUNCTION__, 76, index, puse);
        return -1;
    }
    camdriver_gpio_request(NULL, (MI_U8)g_aAmpGpio[index]);
    if (!drv_padmux_active())
    {
        drv_gpio_pad_val_set((MI_U8)g_aAmpGpio[index], 0);
    }
    s32Ret = HAL_AUDIO_ApiAoAmpEnable(FALSE, index / 2);
    if (s32Ret != 0)
    {
        AUD_ERR(91, "%s[%d] GPIO_PAD[%d], PUSE[%d] AMP Enable error!\n", __FUNCTION__, 91, index, puse);
    }
    return s32Ret;
}

static void _HAL_AUDIO_ReleaseDts(void)
{
    MI_S32        i;
    DTS_CONFIG_ST dtsConfig[E_DTS_CONFIG_KEY_TOTAL] = DTS_CONFIG_TABLE;

    for (i = 0; i < E_DTS_CONFIG_KEY_TOTAL; i++)
    {
        if (dtsConfig[i].arraySize > 1 && g_dtsCfgValue[i].values)
        {
            CamOsMemRelease(g_dtsCfgValue[i].values);
            g_dtsCfgValue[i].values = NULL;
        }
    }
}

static MI_S32 _HAL_AUDIO_PraseDts(void)
{
    MI_S32        size, s32Ret, i;
    DTS_CONFIG_ST dtsConfig[E_DTS_CONFIG_KEY_TOTAL] = DTS_CONFIG_TABLE;

    if (g_dtsCfgValue[0].values)
    {
        AUD_ERR(140, "has been parse dts\n");
        return 0;
    }
    for (i = 0; i < E_DTS_CONFIG_KEY_TOTAL; i++)
    {
        size = dtsConfig[i].arraySize;
        if (size == 0)
        {
            continue;
        }
        if (drv_padmux_active() && dtsConfig[i].name && CamOsStrstr(dtsConfig[i].name, "padmux"))
        {
            continue;
        }
        if (size > 1)
        {
            g_dtsCfgValue[i].values = (MI_U32 *)CamOsMemAlloc(size * sizeof(MI_U32));
            if (g_dtsCfgValue[i].values)
            {
                s32Ret = _GetArrayInfoFromDtsByKey(dtsConfig[i].name, g_dtsCfgValue[i].values, size);
                if (s32Ret != 0)
                {
                    CamOsMemset(g_dtsCfgValue[i].values, 0, size * sizeof(MI_U32));
                }
            }
        }
        else
        {
            s32Ret = _GetU32InfoFromDtsByKey(dtsConfig[i].name, &g_dtsCfgValue[i].value);
            if (s32Ret != 0)
            {
                g_dtsCfgValue[i].value = dtsConfig[i].defValue;
            }
        }
    }
    return 0;
}

int HAL_AUDIO_ApiDtsDeInit(void)
{
    _HAL_AUDIO_ReleaseDts();
    return 0;
}

int HAL_AUDIO_ApiDtsInit(void)
{
    MI_S32      s32Ret;
    const char *dtsCompatibleStr = "irq";
    const char *dtsAmpGpioStr    = "amp-pad";

    s32Ret = _GetU32InfoFromDtsByKey(dtsCompatibleStr, &g_aioIrqId);
    if (s32Ret != 0)
    {
        goto FAIL;
    }
    _HAL_AUDIO_PraseDts();
    s32Ret = _GetArrayInfoFromDtsByKey(dtsAmpGpioStr, g_aAmpGpio, E_DTS_AMP_GPIO_TOTAL);
    if (s32Ret != 0)
    {
        g_aAmpGpio[E_DTS_AMP_GPIO_A_PAD]   = PAD_UNKNOWN;
        g_aAmpGpio[E_DTS_AMP_GPIO_A_LEVEL] = 1;
        g_aAmpGpio[E_DTS_AMP_GPIO_B_PAD]   = PAD_UNKNOWN;
        g_aAmpGpio[E_DTS_AMP_GPIO_B_LEVEL] = 1;
    }
    if (!drv_padmux_active())
    {
        if (s32Ret == 0)
        {
            _HAL_AUDIO_AoAmpInit(E_DTS_AMP_GPIO_A_PAD, 0);
            _HAL_AUDIO_AoAmpInit(E_DTS_AMP_GPIO_B_PAD, 0);
        }
        else
        {
            AUD_ERR(231, "Failed to gpio_request amp-pad !\n");
        }
    }
    else
    {
        _HAL_AUDIO_AoAmpInit(E_DTS_AMP_GPIO_A_PAD, MDRV_PUSE_AIO_AMP_PWR);
        _HAL_AUDIO_AoAmpInit(E_DTS_AMP_GPIO_B_PAD, MDRV_PUSE_AIO_AMP_PWR);
    }
    HAL_AUDIO_SetI2SDriving(3);
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_ApiAoAmpEnable(MI_BOOL bEnable, MI_S8 s8Ch)
{
    if (g_aAmpGpio[E_DTS_AMP_GPIO_A_PAD] == PAD_UNKNOWN && g_aAmpGpio[E_DTS_AMP_GPIO_B_PAD] == PAD_UNKNOWN)
    {
        AUD_DBG(254, "AmpGpio chn0 & chn1 = PAD_UNKNOWN in %s\n", __FUNCTION__);
        return 0;
    }
    if (bEnable == TRUE)
    {
        if (s8Ch == 0)
        {
            if (g_aAmpGpio[E_DTS_AMP_GPIO_A_PAD] != PAD_UNKNOWN)
            {
                camdriver_gpio_direction_output(NULL, (MI_U8)g_aAmpGpio[E_DTS_AMP_GPIO_A_PAD], (MI_U8)g_aAmpGpio[E_DTS_AMP_GPIO_A_LEVEL]);
            }
        }
        else if (s8Ch == 1)
        {
            if (g_aAmpGpio[E_DTS_AMP_GPIO_B_PAD] != PAD_UNKNOWN)
            {
                camdriver_gpio_direction_output(NULL, (MI_U8)g_aAmpGpio[E_DTS_AMP_GPIO_B_PAD], (MI_U8)g_aAmpGpio[E_DTS_AMP_GPIO_B_LEVEL]);
            }
        }
        else
        {
            AUD_ERR(280, "AmpGpio channel error, in %s\n", __FUNCTION__);
            goto FAIL;
        }
    }
    else
    {
        if (s8Ch == 0)
        {
            if (g_aAmpGpio[E_DTS_AMP_GPIO_A_PAD] != PAD_UNKNOWN)
            {
                camdriver_gpio_direction_output(NULL, (MI_U8)g_aAmpGpio[E_DTS_AMP_GPIO_A_PAD], !g_aAmpGpio[E_DTS_AMP_GPIO_A_LEVEL]);
            }
        }
        else if (s8Ch == 1)
        {
            if (g_aAmpGpio[E_DTS_AMP_GPIO_B_PAD] != PAD_UNKNOWN)
            {
                camdriver_gpio_direction_output(NULL, (MI_U8)g_aAmpGpio[E_DTS_AMP_GPIO_B_PAD], !g_aAmpGpio[E_DTS_AMP_GPIO_B_LEVEL]);
            }
        }
        else
        {
            AUD_ERR(305, "AmpGpio channel error, in %s\n", __FUNCTION__);
            goto FAIL;
        }
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_ApiGetIrqId(unsigned int *pIrqId)
{
    *pIrqId = g_aioIrqId;
    return 0;
}

int HAL_AUDIO_ApiSetDtsValue(const char *key, MI_U32 value)
{
    DTS_CONFIG_ST dtsConfig[E_DTS_CONFIG_KEY_TOTAL] = DTS_CONFIG_TABLE;
    int           i;

    for (i = 0; i < E_DTS_CONFIG_KEY_TOTAL; i++)
    {
        if (dtsConfig[i].arraySize == 1 && dtsConfig[i].name && CamOsStrncmp(key, dtsConfig[i].name, CamOsStrlen(key)) == 0)
        {
            g_dtsCfgValue[i].value = value;
            if (i == E_DEBUG_LEVEL)
            {
                g_debugSwitch = value;
            }
            return 0;
        }
    }
    return -1;
}
