#include "mdrv_padmux.h"
#include "mdrv_puse.h"
#include "padmux.h"
#undef U8
#undef S8
#undef U16
#undef U32
#undef S32
#undef BOOL
#include "hal_audio_common.h"
#include "hal_audio_os_api.h"
#include "hal_audio_pri_api.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

extern int IS_MHAL_SUPPORT_ES_CODEC;

BOOL HalAudOsApiChangeAmpGpio(U32 *nGpioPad)
{
    *nGpioPad = mdrv_padmux_getpad(MDRV_PUSE_AIO_AMP_PWR);

    return TRUE;
}

BOOL HalAudOsApiPreSetAllPadmux(void)
{
    BOOL bRet = TRUE;
    S32 nI2sMode;
    S32 nDmicMode;
    int nMode;

    nMode = mdrv_padmux_getmode(MDRV_PUSE_I2S_BCK);

    if (nMode == PINMUX_FOR_I2S_MODE_1)
    {
        nI2sMode = 1;
    }
    else if (nMode == PINMUX_FOR_I2S_MODE_2)
    {
        nI2sMode = 2;
    }
    else if (nMode == PINMUX_FOR_I2S_MODE_3)
    {
        nI2sMode = 3;
    }
    else
    {
        nI2sMode = 0;
        if (IS_MHAL_SUPPORT_ES_CODEC)
        {
            bRet = FALSE;
        }
    }

    HalAudPriSetPadMuxI2s(nI2sMode);

    nMode = mdrv_padmux_getmode(MDRV_PUSE_DMIC_CLK);

    if (nMode == PINMUX_FOR_DMIC_MODE_1)
    {
        nDmicMode = 1;
    }
    else if (nMode == PINMUX_FOR_DMIC_MODE_2)
    {
        nDmicMode = 2;
    }
    else if (nMode == PINMUX_FOR_DMIC_MODE_3)
    {
        nDmicMode = 3;
    }
    else if (nMode == PINMUX_FOR_DMIC_MODE_4)
    {
        nDmicMode = 4;
    }
    else
    {
        nDmicMode = 0;
    }

    HalAudPriSetPadMuxDmic(nDmicMode);

    return bRet;
}
