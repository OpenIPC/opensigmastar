#ifndef _HAL_AUDIO_OS_API_H_
#define _HAL_AUDIO_OS_API_H_

typedef union DTS_CONFIG_VALUE DTS_CONFIG_VALUE_UN;

#include "mi_common_datatype.h"

int HAL_AUDIO_ApiDtsInit(void);

int HAL_AUDIO_ApiAoAmpEnable(MI_BOOL bEnable, MI_S8 s8Ch);

int HAL_AUDIO_ApiGetIrqId(unsigned int *pIrqId);

int HAL_AUDIO_ApiDtsDeInit(void);

int HAL_AUDIO_ApiSetDtsValue(const char *key, MI_U32 value);

union DTS_CONFIG_VALUE
{
    MI_U32 *values;
    MI_U32 value;
};

typedef union DTS_CONFIG_VALUE DTS_CONFIG_VALUE_UN;

#endif
