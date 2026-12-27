#ifndef _MI_AI_COMMON_H_
#define _MI_AI_COMMON_H_


#include "mhal_audio_common.h"
#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"

MHAL_AI_Dma_e MI_AI_COMMON_MiDevToMhalDev(MI_U16 u16DevId);

MHAL_AI_IF_e MI_AI_COMMON_MiIfToMhalIf(MI_AI_If_e enAiIf);

MI_S32 MI_AI_COMMON_IfToStr(MI_AI_If_e enAiIf, char *ifStr, MI_U32 u32StrBufSize);

MI_U32 MI_AI_COMMON_SoundModeToChannelCount(MI_AUDIO_SoundMode_e enSoundMode);

MI_S32 MI_AI_COMMON_I2sIfToI2sSet(MI_AI_If_e enAiI2sIf);

MI_S32 MI_AI_COMMON_MhalGetCurrDataLen(MI_U16 u16DevId, MI_U32 *pu32DmaBusySize);

MI_S32 MI_AI_COMMON_MhalSetIfGain(MI_AI_If_e enAiIf, MI_S16 s16LeftGain, MI_S16 s16RightGain);

MI_S32 MI_AI_COMMON_MhalSetIfMute(MI_AI_If_e enAiIf, MI_BOOL bLeftMute, MI_BOOL bRightMute);

MI_S32 MI_AI_COMMON_MhalDpgaGain(MI_U16 u16DevId, MI_U8 u8ChId, MI_S16 s16Gain);

MI_S32 MI_AI_COMMON_MhalDpgaMute(MI_U16 u16DevId, MI_U8 u8ChId, MI_BOOL bDpgaMute);

MI_S32 MI_AI_COMMON_MhalSineGenStart(MI_U8 u8SinGenIdx, MI_AUDIO_SampleRate_e enSampleRate, MI_S8 s8Gain);

MI_S32 MI_AI_COMMON_MhalSineGenStop(MI_U8 u8SinGenIdx);

MI_S32 MI_AI_COMMON_MhalSetI2sRxChSwap(MI_AI_If_e enAiIf, MI_BOOL bSwap_0_2, MI_BOOL bSwap_0_4, MI_BOOL bSwap_L_R, MI_BOOL bSwap_0_8);

MI_S32 MI_AI_COMMON_MhalSetDmicShareI2sClk(MI_BOOL bShareClk);

MI_S32 MI_AI_COMMON_MhalSetMicHpf(MI_AI_If_e enAiIf, MI_U16 u16HpfFreq);

#endif
