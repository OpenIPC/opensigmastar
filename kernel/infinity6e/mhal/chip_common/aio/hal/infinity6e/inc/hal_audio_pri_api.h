#ifndef _CHIP_COMMON_AIO_HAL_INFINITY6E_INC_HAL_AUDIO_PRI_API_H_
#define _CHIP_COMMON_AIO_HAL_INFINITY6E_INC_HAL_AUDIO_PRI_API_H_

#include "../../common/hal_audio_common.h"

BOOL HalAudPriSetPadMuxI2sRX(S32 nPadMuxMode);

BOOL HalAudPriSetPadMuxI2sTX(S32 nPadMuxMode);

BOOL HalAudPriSetPadMuxI2sTXRX(S32 nPadMuxMode);

BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode);

BOOL HalAudPriSetPadMuxI2sMCLK(S32 nPadMuxMode);

#endif
