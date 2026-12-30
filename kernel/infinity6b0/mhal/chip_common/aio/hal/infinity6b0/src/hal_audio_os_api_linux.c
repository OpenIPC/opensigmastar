#include "../../common/hal_audio_common.h"
#include "mdrv_padmux.h"
#include "mdrv_puse.h"
#include "padmux.h"

#ifndef TRUE
#define TRUE 1
#endif

BOOL HalAudOsApiChangeAmpGpio(U32 *nGpioPad);
BOOL HalAudOsApiPreSetAllPadmux(void);

BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode);

BOOL HalAudOsApiChangeAmpGpio(U32 *nGpioPad)
{
    return 1;
}

BOOL HalAudOsApiPreSetAllPadmux(void)
{
    return 1;
}
