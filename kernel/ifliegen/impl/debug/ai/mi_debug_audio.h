#ifndef _IMPL_DEBUG_MI_DEBUG_AUDIO_H_
#define _IMPL_DEBUG_MI_DEBUG_AUDIO_H_

#include <linux/kernel.h>
#include "cam_proc_wrapper.h"
#include "mhal_audio.h"
#include "mi_aio_datatype.h"
#include "mi_debug.h"
#include "mi_sys_internal_rel.h"

#define AUDIO_LINE       "------------------------------------------------------------\n"
#define AUDIO_GAIN_MIN   (-127)
#define AUDIO_GAIN_MAX   128
#define AUDIO_POWER_MAX  31
#define AUDIO_I2S_FIRST  'A'

#define AUDIO_HAL_NAME(names, value) ((value) < ARRAY_SIZE(names) && (names)[value] ? (names)[value] : "UNKNOWN")

typedef struct
{
    const char *szName;
    MI_U32 u32Offset;
    MI_U32 u32Max;
} MI_DEBUG_I2sTiming_t;

typedef void (*MI_DEBUG_AudioMsg_t)(MHAL_Msg_Module_e enModule, MHAL_Msg_Proc_e enProc, MHAL_AUDIO_DebugMsg_t *pstMsg);

const char *MI_DEBUG_AudioFormatName(MI_AUDIO_Format_e enFormat);

void MI_DEBUG_PrintI2s(mi_sys_DebugHandle_t handle, const MI_AUDIO_I2sConfig_t *pstCfg);

MI_BOOL MI_DEBUG_SetI2sTiming(const MI_DEBUG_I2sTiming_t *pstOptions, MI_U32 u32Num, MI_U8 **argv, void *pCfg);

const char *MI_DEBUG_AudioSwitchName(MI_BOOL bOn);

MI_U32 MI_DEBUG_GetDmaLevel(const MHAL_AUDIO_DebugDmaConfig_t *pstDma);

void MI_DEBUG_ShowAudioClock(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg);

void MI_DEBUG_ShowAudioI2s(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg, MI_BOOL bRx);

#endif
