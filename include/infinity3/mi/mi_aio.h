#ifndef __MI_AIO_H__
#define __MI_AIO_H__

#include "mi_common.h"
#include "mi_audio_type.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_RET MI_Audio_Init();
MI_RET MI_Audio_Exit();

MI_RET MI_AI_SetDevAttr(AUDIO_DEV AudioDevId, const AioDevAttr_t *pstAttr);

MI_RET MI_AI_GetDevAttr(AUDIO_DEV AudioDevId, AioDevAttr_t *pstAttr);

MI_RET MI_AI_SetChnAttr(AIO_CHN AiChn, const AioChnAttr_t *pstChnParam);

MI_RET MI_AI_GetChnAttr(AIO_CHN AiChn, AioChnAttr_t *pstChnParam);

MI_RET MI_AI_Enable(AUDIO_DEV AudioDevId);

MI_RET MI_AI_Disable(AUDIO_DEV AudioDevId);

MI_RET MI_AI_EnableChn(AUDIO_DEV AudioDevId, AIO_CHN AiChn);

MI_RET MI_AI_DisableChn(AUDIO_DEV AudioDevId, AIO_CHN AiChn);

MI_RET MI_AI_GetFd(AIO_CHN AiChn);

MI_RET MI_AI_SetVolume(AUDIO_DEV AudioDevId, S32 sVolume);

MI_RET MI_AI_GetVolume(AUDIO_DEV AudioDevId, S32 *sVolume);

MI_RET MI_AI_EnableReSmp(AUDIO_DEV AudioDevId, AIO_CHN AiChn, AudioSampleRate_e enOutSampleRate);

MI_RET MI_AI_SetMute(AUDIO_DEV AudioDevId, AudioMute_t *ptMute);

MI_RET MI_AI_GetMute(AUDIO_DEV AudioDevId, AudioMute_t *ptMute);

MI_RET MI_AI_DisableReSmp(AUDIO_DEV AudioDevId, AIO_CHN AiChn);

MI_RET MI_AI_StartFrame(AUDIO_DEV AudioDevId, AIO_CHN AiChn);

MI_RET MI_AI_GetFrame(AUDIO_DEV AudioDevId, AIO_CHN AiChn, AudioFrame_t *pstFrm, S32 sMilliSec);

MI_RET MI_AI_ReleaseFrame(AUDIO_DEV AudioDevId, AIO_CHN AiChn, AudioFrame_t *pstFrm);

MI_RET MI_AI_EnableAEC(AUDIO_DEV AudioDevId);

MI_RET MI_AI_DisableAEC(AUDIO_DEV AudioDevId);

MI_RET MI_AI_EnableANR(AUDIO_DEV AudioDevId);

MI_RET MI_AI_DisableANR(AUDIO_DEV AudioDevId);

MI_RET MI_AI_EnableAGC(AUDIO_DEV AudioDevId);

MI_RET MI_AI_DisableAGC(AUDIO_DEV AudioDevId);

MI_RET MI_AI_EnableWNR(AUDIO_DEV AudioDevId);

MI_RET MI_AI_DisableWNR(AUDIO_DEV AudioDevId);

MI_RET MI_AI_EnableEQ(AUDIO_DEV AudioDevId);

MI_RET MI_AI_DisableEQ(AUDIO_DEV AudioDevId);

MI_RET MI_AI_SetVqeAttr(AUDIO_DEV AudioDevId, AI_VQE_CONFIG *pVqeConfig);

MI_RET MI_AI_GetVqeAttr(AUDIO_DEV AudioDevId, AI_VQE_CONFIG *pVqeConfig);

MI_RET MI_AI_GetRTVolume(AUDIO_DEV AudioDevId, U16 *pRtVolume);

MI_RET MI_AI_SetADC(AUDIO_DEV AudioDevId, AiAdcConfig_t *pAdc);

MI_RET MI_AI_GetADC(AUDIO_DEV AudioDevId, AiAdcConfig_t *pAdc);

MI_RET MI_AO_SetDevAttr(AUDIO_DEV AudioDevId, const AioDevAttr_t *pstAttr);

MI_RET MI_AO_GetDevAttr(AUDIO_DEV AudioDevId, AioDevAttr_t *pstAttr);

MI_RET MI_AO_SetChnAttr(AIO_CHN AoChn, const AioChnAttr_t *pstChnParam);

MI_RET MI_AO_GetChnAttr(AIO_CHN AoChn, AioChnAttr_t *pstChnParam);

MI_RET MI_AO_Enable(AUDIO_DEV AudioDevId);

MI_RET MI_AO_Disable(AUDIO_DEV AudioDevId);

MI_RET MI_AO_EnableChn(AUDIO_DEV AudioDevId, AIO_CHN AoChn);

MI_RET MI_AO_DisableChn(AUDIO_DEV AudioDevId, AIO_CHN AoChn);

MI_RET MI_AO_SetVolume(AUDIO_DEV AudioDevId, S32 sVolume);

MI_RET MI_AO_GetVolume(AUDIO_DEV AudioDevId, S32 *sVolume);

MI_RET MI_AO_SetMute(AUDIO_DEV AudioDevId, AudioMute_t *ptMute);

MI_RET MI_AO_GetMute(AUDIO_DEV AudioDevId, AudioMute_t *ptMute);

MI_RET MI_AO_SendFrame(AUDIO_DEV AudioDevId, AIO_CHN AoChn, AudioFrame_t *pFrame, S32 sBlock, AdecCallback_t *pAoCB);

#ifdef __cplusplus
}
#endif

#endif
