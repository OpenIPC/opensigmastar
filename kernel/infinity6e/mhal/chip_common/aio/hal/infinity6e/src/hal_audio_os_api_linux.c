#include "../../common/hal_audio_common.h"
#include "../inc/hal_audio_pri_api.h"
#include "mdrv_padmux.h"
#include "mdrv_puse.h"
#include "padmux.h"

#ifndef TRUE
#define TRUE 1
#endif

BOOL HalAudOsApiChangeAmpGpio(U32 *nGpioPad);
BOOL HalAudOsApiPreSetAllPadmux(void);

BOOL HalAudOsApiChangeAmpGpio(U32 *nGpioPad)
{
    return 1;
}

BOOL HalAudOsApiPreSetAllPadmux(void)
{
    S32 nPadMode;

    nPadMode = mdrv_padmux_getmode(MDRV_PUSE_AIO_MCK);
    if (nPadMode >= PINMUX_FOR_I2S_MCK_MODE_1 && nPadMode <= PINMUX_FOR_I2S_MCK_MODE_4)
    {
        HalAudPriSetPadMuxI2sMCLK(nPadMode - PINMUX_FOR_I2S_MCK_MODE_1 + 1);
    }

    nPadMode = mdrv_padmux_getmode(MDRV_PUSE_I2S_BCK);
    if (nPadMode >= PINMUX_FOR_I2S_TX_MODE_1 && nPadMode <= PINMUX_FOR_I2S_TX_MODE_7)
    {
        HalAudPriSetPadMuxI2sTX(nPadMode - PINMUX_FOR_I2S_TX_MODE_1 + 1);
    }
    if (nPadMode >= PINMUX_FOR_I2S_RXTX_MODE_1 && nPadMode <= PINMUX_FOR_I2S_RXTX_MODE_6)
    {
        HalAudPriSetPadMuxI2sTXRX(nPadMode - PINMUX_FOR_I2S_RXTX_MODE_1 + 1);
    }
    if (nPadMode >= PINMUX_FOR_I2S_RX_MODE_1 && nPadMode <= PINMUX_FOR_I2S_RX_MODE_4)
    {
        HalAudPriSetPadMuxI2sRX(nPadMode - PINMUX_FOR_I2S_RX_MODE_1 + 1);
    }

    nPadMode = mdrv_padmux_getmode(MDRV_PUSE_DMIC_CLK);
    if (nPadMode >= PINMUX_FOR_DMIC_MODE_1 && nPadMode <= PINMUX_FOR_DMIC_MODE_8)
    {
        HalAudPriSetPadMuxDmic(nPadMode - PINMUX_FOR_DMIC_MODE_1 + 1);
    }
    else
    {
        HalAudPriSetPadMuxDmic(0);
    }

    return TRUE;
}
