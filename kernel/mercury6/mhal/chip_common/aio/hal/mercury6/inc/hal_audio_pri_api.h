#ifndef _CHIP_COMMON_AIO_HAL_MERCURY6_INC_HAL_AUDIO_PRI_API_H_
#define _CHIP_COMMON_AIO_HAL_MERCURY6_INC_HAL_AUDIO_PRI_API_H_

#include "../../common/hal_audio_common.h"

BOOL HalAudPriSetPadMuxI2sTdmTx(S32 nPadMuxMode);

BOOL HalAudPriSetPadMuxI2sTdmRx(S32 nPadMuxMode);

BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode);

BOOL HalAudPriSetPadMuxMck(S32 nPadMuxMode);

BOOL HalAudPriSetPadMuxI2sMode(S32 nPadMuxMode);

#endif
