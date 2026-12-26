#ifndef _IMPL_AIO_HAL_COMMON_HAL_AUDIO_OS_API_H_
#define _IMPL_AIO_HAL_COMMON_HAL_AUDIO_OS_API_H_

#include "mi_common_datatype.h"

int HalAudApiDtsInit(void);

int HalAudApiAoAmpEnable(MI_BOOL bEnable, MI_S8 s8Ch);

int HalAudApiGetIrqId(unsigned int *pIrqId);

#endif
