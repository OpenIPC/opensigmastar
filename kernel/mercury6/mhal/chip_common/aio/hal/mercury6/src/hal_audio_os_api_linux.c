#include "cam_os_wrapper.h"
#include "../../common/hal_audio_common.h"
#include "mdrv_padmux.h"
#include "mdrv_puse.h"
#include "padmux.h"
#include "../inc/hal_audio_pri_api.h"

#ifndef TRUE
#define TRUE 1
#endif

BOOL HalAudOsApiChangeAmpGpio(U32 *nGpioPad, S8 s8Ch);
BOOL HalAudOsApiPreSetAllPadmux(void);

BOOL HalAudOsApiChangeAmpGpio(U32 *nGpioPad, S8 s8Ch)
{
    if (s8Ch == 0)
    {
        *nGpioPad = mdrv_padmux_getpad(MDRV_PUSE_AIO_AMP_PWR);
    }

    return TRUE;
}

BOOL HalAudOsApiPreSetAllPadmux(void)
{
    S32 nMode;
    S32 nPadMuxMode;

    nMode = mdrv_padmux_getmode(MDRV_PUSE_I2S_TX_BCK);

    switch (nMode)
    {
        case PINMUX_FOR_I2S_TX_MODE_1:
            nPadMuxMode = 1;
            break;
        case PINMUX_FOR_I2S_TX_MODE_2:
            nPadMuxMode = 2;
            break;
        case PINMUX_FOR_I2S_TX_MODE_3:
            nPadMuxMode = 3;
            break;
        case PINMUX_FOR_I2S_TX_MODE_4:
            nPadMuxMode = 4;
            break;
        case PINMUX_FOR_I2S_TX_MODE_5:
            nPadMuxMode = 5;
            break;
        case PINMUX_FOR_I2S_TX_MODE_6:
            nPadMuxMode = 6;
            break;
        case PINMUX_FOR_I2S_TX_MODE_7:
            nPadMuxMode = 7;
            break;
        case PINMUX_FOR_I2S_TX_MODE_8:
            nPadMuxMode = 8;
            break;
        case PINMUX_FOR_I2S_TX_MODE_9:
            nPadMuxMode = 9;
            break;
        case PINMUX_FOR_I2S_TX_MODE_10:
            nPadMuxMode = 10;
            break;
        default:
            nPadMuxMode = 0;
            break;
    }

    HalAudPriSetPadMuxI2sTdmTx(nPadMuxMode);

    nMode = mdrv_padmux_getmode(MDRV_PUSE_I2S_RX_BCK);

    switch (nMode)
    {
        case PINMUX_FOR_I2S_RX_MODE_1:
            nPadMuxMode = 1;
            break;
        case PINMUX_FOR_I2S_RX_MODE_2:
            nPadMuxMode = 2;
            break;
        case PINMUX_FOR_I2S_RX_MODE_3:
            nPadMuxMode = 3;
            break;
        case PINMUX_FOR_I2S_RX_MODE_4:
            nPadMuxMode = 4;
            break;
        case PINMUX_FOR_I2S_RX_MODE_5:
            nPadMuxMode = 5;
            break;
        case PINMUX_FOR_I2S_RX_MODE_6:
            nPadMuxMode = 6;
            break;
        case PINMUX_FOR_I2S_RX_MODE_7:
            nPadMuxMode = 7;
            break;
        case PINMUX_FOR_I2S_RX_MODE_8:
            nPadMuxMode = 8;
            break;
        case PINMUX_FOR_I2S_RX_MODE_9:
            nPadMuxMode = 9;
            break;
        case PINMUX_FOR_I2S_RX_MODE_10:
            nPadMuxMode = 10;
            break;
        case PINMUX_FOR_I2S_RX_MODE_11:
            nPadMuxMode = 11;
            break;
        default:
            nPadMuxMode = 0;
            break;
    }

    HalAudPriSetPadMuxI2sTdmRx(nPadMuxMode);

    nMode = mdrv_padmux_getmode(MDRV_PUSE_DMIC_CLK);

    switch (nMode)
    {
        case PINMUX_FOR_DMIC_4CH_MODE_1:
            nPadMuxMode = 1;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_2:
            nPadMuxMode = 2;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_3:
            nPadMuxMode = 3;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_4:
            nPadMuxMode = 4;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_5:
            nPadMuxMode = 5;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_6:
            nPadMuxMode = 6;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_7:
            nPadMuxMode = 7;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_8:
            nPadMuxMode = 8;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_9:
            nPadMuxMode = 9;
            break;
        case PINMUX_FOR_DMIC_4CH_MODE_10:
            nPadMuxMode = 10;
            break;
        default:
            nPadMuxMode = 0;
            break;
    }

    HalAudPriSetPadMuxDmic(nPadMuxMode);

    nMode = mdrv_padmux_getmode(MDRV_PUSE_AIO_MCK);

    switch (nMode)
    {
        case PINMUX_FOR_I2S_MCK_MODE_1:
            nPadMuxMode = 1;
            break;
        case PINMUX_FOR_I2S_MCK_MODE_2:
            nPadMuxMode = 2;
            break;
        case PINMUX_FOR_I2S_MCK_MODE_3:
            nPadMuxMode = 3;
            break;
        case PINMUX_FOR_I2S_MCK_MODE_4:
            nPadMuxMode = 4;
            break;
        case PINMUX_FOR_I2S_MCK_MODE_5:
            nPadMuxMode = 5;
            break;
        case PINMUX_FOR_I2S_MCK_MODE_6:
            nPadMuxMode = 6;
            break;
        case PINMUX_FOR_I2S_MCK_MODE_7:
            nPadMuxMode = 7;
            break;
        default:
            nPadMuxMode = 0;
            break;
    }

    HalAudPriSetPadMuxMck(nPadMuxMode);

    nMode = mdrv_padmux_getmode(MDRV_PUSE_I2S_BCK);

    switch (nMode)
    {
        case PINMUX_FOR_I2S_RXTX_MODE_1:
            nPadMuxMode = 1;
            break;
        case PINMUX_FOR_I2S_RXTX_MODE_2:
            nPadMuxMode = 2;
            break;
        case PINMUX_FOR_I2S_RXTX_MODE_3:
            nPadMuxMode = 3;
            break;
        case PINMUX_FOR_I2S_RXTX_MODE_4:
            nPadMuxMode = 4;
            break;
        case PINMUX_FOR_I2S_RXTX_MODE_5:
            nPadMuxMode = 5;
            break;
        case PINMUX_FOR_I2S_RXTX_MODE_6:
            nPadMuxMode = 6;
            break;
        case PINMUX_FOR_I2S_RXTX_MODE_7:
            nPadMuxMode = 7;
            break;
        default:
            nPadMuxMode = 0;
            break;
    }

    HalAudPriSetPadMuxI2sMode(nPadMuxMode);

    return TRUE;
}
