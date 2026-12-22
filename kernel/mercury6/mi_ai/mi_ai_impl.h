#ifndef _MI_AI_IMPL_H_
#define _MI_AI_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"

void _MI_AI_IMPL_InitGlobalData(void);

MI_S32 _MI_AI_Init(void);

MI_S32 _MI_AI_DeInit(void);

MI_S32 MI_AI_IMPL_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr);

MI_S32 MI_AI_IMPL_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr);

MI_S32 MI_AI_IMPL_Enable(MI_AUDIO_DEV AiDevId);

MI_S32 MI_AI_IMPL_Disable(MI_AUDIO_DEV AiDevId);

MI_S32 MI_AI_IMPL_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_DisableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam);

MI_S32 MI_AI_IMPL_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam);

MI_S32 MI_AI_IMPL_ClrPubAttr(MI_AUDIO_DEV AiDevId);

MI_S32 MI_AI_IMPL_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb);

MI_S32 MI_AI_IMPL_GetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 *ps32VolumeDb);

MI_S32 MI_AI_IMPL_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAecSndChn);

MI_S32 MI_AI_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum);

MI_S32 MI_AI_IMPL_MuteChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute);

MI_S32 MI_AI_IMPL_GetChnMuteStatus(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL *pbMute);

MI_S32 MI_AI_IMPL_GetChnDataInfo(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_U32 *pu32MicDataChnCnt, MI_U32 *pu32SrcDataChnCnt);

#endif
