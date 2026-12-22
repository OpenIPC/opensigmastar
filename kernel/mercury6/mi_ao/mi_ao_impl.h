#ifndef _MI_AO_IMPL_H_
#define _MI_AO_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_ao_datatype_internal.h"

void _MI_AO_IMPL_InitGlobalData(void);

MI_S32 MI_AO_IMPL_UpdateQueueStatus(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, _MI_AO_IMPL_QueueInfo_t *pstQueueInfo);

MI_S32 _MI_AO_Init(void);

MI_S32 _MI_AO_DeInit(void);

MI_S32 MI_AO_IMPL_SetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);

MI_S32 MI_AO_IMPL_GetPubAttr(MI_AUDIO_DEV AoDevId, MI_AUDIO_Attr_t *pstAttr);

MI_S32 MI_AO_IMPL_Enable(MI_AUDIO_DEV AoDevId);

MI_S32 MI_AO_IMPL_Disable(MI_AUDIO_DEV AoDevId);

MI_S32 MI_AO_IMPL_EnableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_DisableChn(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_PauseDev(MI_AUDIO_DEV AoDevId);

MI_S32 MI_AO_IMPL_ResumeDev(MI_AUDIO_DEV AoDevId);

MI_S32 MI_AO_IMPL_ClearChnBuf(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn);

MI_S32 MI_AO_IMPL_QueryChnStat(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnState_t *pstStatus);

MI_S32 MI_AO_IMPL_SetVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 s32VolumeDb, MI_AO_GainFading_e eFading);

MI_S32 MI_AO_IMPL_GetVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 *ps32VolumeDb);

MI_S32 MI_AO_IMPL_SetLRVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 s32LeftVolumeDb, MI_S32 s32RightVolumeDb,
                              MI_AO_GainFading_e eFading);

MI_S32 MI_AO_IMPL_GetLRVolume(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_S32 *ps32LeftVolumeDb, MI_S32 *ps32RightVolumeDb);

MI_S32 MI_AO_IMPL_SetMute(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_BOOL bEnable);

MI_S32 MI_AO_IMPL_GetMute(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_BOOL *pbEnable);

MI_S32 MI_AO_IMPL_ClrPubAttr(MI_AUDIO_DEV AoDevId);

MI_S32 MI_AO_IMPL_SendFrame(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AUDIO_Frame_t *pstData);

MI_S32 MI_AO_IMPL_GetAoStartPts(MI_AUDIO_DEV AoDevId, MI_U64 *pu64StartPts);

MI_S32 MI_AO_IMPL_ReadAoData(MI_AUDIO_DEV AoDevId, MI_U8 *pu8Buff, MI_U32 u32Count);

MI_S32 MI_AO_IMPL_LseekAoData(MI_AUDIO_DEV AoDevId, MI_S64 s64Offset, MI_S32 s32Origin);

MI_S32 MI_AO_IMPL_SetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);

MI_S32 MI_AO_IMPL_GetChnParam(MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AO_ChnParam_t *pstChnParam);

MI_S32 MI_AO_IMPL_SetSrcGain(MI_AUDIO_DEV AoDevId, MI_S32 s32VolumeDb);

MI_S32 MI_AO_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum);

MI_S32 MI_AO_IMPL_SetDevMmaBufAddr(MI_AUDIO_DEV AoDevId, MI_BOOL bIsDualOs, MI_U64 u64DevMmaBufAddr);

#endif
