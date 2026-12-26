#ifndef _IMPL_DEBUG_MI_DEBUG_AUDIO_H_
#define _IMPL_DEBUG_MI_DEBUG_AUDIO_H_

#include "mi_debug.h"
#include "mi_aio_datatype.h"

typedef struct
{
    const char *szName;
    MI_U32 u32Offset;
    MI_U32 u32Max;
} MI_DEBUG_I2sTiming_t;

const char *MI_DEBUG_AudioFormatName(MI_AUDIO_Format_e enFormat);

void MI_DEBUG_PrintI2s(MI_SYS_DEBUG_HANDLE_t handle, const char *szTitle, const MI_AUDIO_I2sConfig_t *pstCfg);

MI_BOOL MI_DEBUG_SetI2sTiming(const MI_DEBUG_I2sTiming_t *pstOptions, MI_U32 u32Num, MI_U8 **argv, void *pCfg);

#endif
