#ifndef _IMPL_AO_MI_AO_IMPL_H_
#define _IMPL_AO_MI_AO_IMPL_H_

#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_ao_datatype_internal.h"
#include "mi_common_datatype.h"

MI_S32 _MI_AO_Init(void);
void _MI_AO_InitLock(void);

MI_S32 _MI_AO_DeInit(void);

MI_S32 MI_AO_IMPL_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);

MI_S32 MI_AO_IMPL_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);

MI_S32 MI_AO_IMPL_Enable(MI_AUDIO_DEV AoDevId);

MI_S32 MI_AO_IMPL_Disable(MI_AUDIO_DEV AoDevId);

MI_S32 MI_AO_IMPL_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData);

MI_S32 MI_AO_IMPL_EnableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_SampleRate_e eInSampleRate);

MI_S32 MI_AO_IMPL_DisableReSmp(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_PauseChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_ResumeChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus);

MI_S32 MI_AO_IMPL_SetVolume(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);

MI_S32 MI_AO_IMPL_GetVolume(MI_AUDIO_DEV AoDevId, MI_S32 *ps32VolumeDb);

MI_S32 MI_AO_IMPL_SetMute(MI_AUDIO_DEV AoDevId, MI_BOOL bEnable);

MI_S32 MI_AO_IMPL_GetMute(MI_AUDIO_DEV AoDevId, MI_BOOL *pbEnable);

MI_S32 MI_AO_IMPL_ClrPubAttr(MI_AUDIO_DEV AoDevId);

MI_S32 MI_AO_IMPL_SetVqeAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_VqeConfig_t *pstVqeConfig);

MI_S32 MI_AO_IMPL_EnableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_DisableVqe(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_SetAdecAttr(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_AdecConfig_t *pstAdecConfig);

MI_S32 MI_AO_IMPL_EnableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_DisableAdec(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_UpdateQueueStatus(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_IMPL_QueueInfo_t *pstQueueInfo);

MI_S32 MI_AO_IMPL_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts);

MI_S32 MI_AO_IMPL_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count);

MI_S32 MI_AO_IMPL_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin);

MI_S32 MI_AO_IMPL_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);

MI_S32 MI_AO_IMPL_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);

MI_S32 MI_AO_IMPL_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);

MI_S32 MI_AO_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum);

#endif
