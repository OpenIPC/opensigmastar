#ifndef _CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_OS_API_H_
#define _CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_OS_API_H_

#include "hal_audio_common.h"

BOOL HalAudOsApiChangeAmpGpio(U32 *nGpioPad, S8 s8Ch);

BOOL HalAudOsApiPreSetAllPadmux(void);

#endif
