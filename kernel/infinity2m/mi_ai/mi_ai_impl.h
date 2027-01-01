#ifndef _MI_AI_IMPL_H_
#define _MI_AI_IMPL_H_

#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"

MI_S32 _MI_AI_Init(void);
void _MI_AI_InitLock(void);

MI_S32 _MI_AI_DeInit(void);

MI_S32 MI_AI_IMPL_SetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr);

MI_S32 MI_AI_IMPL_GetPubAttr(MI_AUDIO_DEV AiDevId, MI_AUDIO_Attr_t *pstAttr);

MI_S32 MI_AI_IMPL_Enable(MI_AUDIO_DEV AiDevId);

MI_S32 MI_AI_IMPL_Disable(MI_AUDIO_DEV AiDevId);

MI_S32 MI_AI_IMPL_EnableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_DisableChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_SetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam);

MI_S32 MI_AI_IMPL_GetChnParam(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_ChnParam_t *pstChnParam);

MI_S32 MI_AI_IMPL_EnableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_SampleRate_e eOutSampleRate);

MI_S32 MI_AI_IMPL_DisableReSmp(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_SetVqeAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AUDIO_DEV AoDevId, MI_AO_CHN AoChn, MI_AI_VqeConfig_t *pstVqeConfig);

MI_S32 MI_AI_IMPL_EnableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_DisableVqe(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_ClrPubAttr(MI_AUDIO_DEV AiDevId);

MI_S32 MI_AI_IMPL_SetAencAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AencConfig_t *pstAencConfig);

MI_S32 MI_AI_IMPL_EnableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_DisableAenc(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_SetVqeVolume(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32VolumeDb);

MI_S32 MI_AI_IMPL_SetAedAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_AedConfig_t *pstAedConfig);

MI_S32 MI_AI_IMPL_EnableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_DisableAed(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_SetExtAecChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_CHN AiAECSndChn);

MI_S32 MI_AI_IMPL_SetSslInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslInitAttr_t *pstSslInitAttr);

MI_S32 MI_AI_IMPL_SetSslConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_SslConfigAttr_t *pstSslConfigAttr);

MI_S32 MI_AI_IMPL_EnableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_DisableSsl(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_SetBfInitAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfInitAttr_t *pstBfInitAttr);

MI_S32 MI_AI_IMPL_SetBfConfigAttr(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_AI_BfConfigAttr_t *pstBfConfigAttr, MI_U8 u8Den, MI_U8 u8Num);

MI_S32 MI_AI_IMPL_EnableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_DisableBf(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn);

MI_S32 MI_AI_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum);

MI_S32 MI_AI_IMPL_SetBfDoa(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_S32 s32BfDoa);

MI_S32 MI_AI_IMPL_MuteChn(MI_AUDIO_DEV AiDevId, MI_AI_CHN AiChn, MI_BOOL bMute);

#endif
