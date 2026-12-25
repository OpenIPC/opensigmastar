#ifndef _IMPL_AO_MI_AO_COMMON_H_
#define _IMPL_AO_MI_AO_COMMON_H_

#include "../aio/hal_common/mhal_audio_common.h"
#include "mi_ao_datatype.h"
#include "mi_ao_impl_datatype.h"
#include "mi_common_datatype.h"

MHAL_AO_Dma_e _MI_AO_IMPL_MiDevToMhalDev(MI_U16 u16DevId);

MHAL_AO_ChMode_e _MI_AO_IMPL_GetMhalChannelModeFromMiChannelMode(MI_AO_ChannelMode_e enChannelMode);

MI_S32 _MI_AO_IMPL_GetMhalIfsFromMiIf(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf);

MI_S32 MI_AO_IMPL_GetIfIndex(MI_AO_If_e enAoIf);

MI_S32 MI_AO_IMPL_I2sIfToI2sSet(MI_AO_If_e enAoI2sIf);

MI_S32 MI_AO_IMPL_IfToStr(MI_AO_If_e enAoIf, char *ifStr, MI_U32 u32StrBufSize);

MI_S32 MI_AO_IMPL_MhalGetCurrDataLen(MI_U16 u16DevId, MI_U32 *pu32DmaBusySize);

MI_S32 MI_AO_IMPL_MhalGetIfToStr(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_BOOL bLeft, char *str, MI_U32 u32StrSize);
MI_S32 MI_AO_IMPL_MhalGetLeftIfToStr(_MI_AO_DevImplStatus_t *pDevImplStatus, char *str, MI_U32 u32StrSize);
MI_S32 MI_AO_IMPL_MhalGetRightIfToStr(_MI_AO_DevImplStatus_t *pDevImplStatus, char *str, MI_U32 u32StrSize);
MI_S32 MI_AO_IMPL_MhalGetDmaStatus(MI_U16 u16DevId, MI_U16 *pu16Status, MI_U16 *pu16Level);
MI_S32 MI_AO_IMPL_MhalDpgaMute(MI_U16 u16DevId, MI_U8 u8ChId, MI_BOOL bEnable, MI_AO_GainFading_e enFading);

MI_S32 MI_AO_IMPL_MhalDpgaGain(MI_U16 u16DevId, MI_U8 u8ChId, MI_S16 s16Gain, MI_AO_GainFading_e enFading);

MI_S32 MI_AO_IMPL_MhalSetIfMute(MI_AO_If_e enAoIf, MI_BOOL bLeftMute, MI_BOOL bRightMute);

MI_S32 MI_AO_IMPL_MhalSetIfGain(MI_AO_If_e enAoIf, MI_S16 s16LeftGain, MI_S16 s16RightGain);

MI_S32 MI_AO_IMPL_MhalSineGenStart(MI_U8 u8SinGenIdx, MI_AUDIO_SampleRate_e enSampleRate);
MI_S32 MI_AO_IMPL_MhalSineGenStop(MI_U8 u8SinGenIdx);
MI_S32 MI_AO_IMPL_MhalSetI2sTxChSwap(MI_AO_If_e enAoIf, MI_BOOL bSwap_0_2, MI_BOOL bSwap_0_4, MI_BOOL bSwap_L_R, MI_BOOL bSwap_0_8);
MI_S32 MI_AO_IMPL_MhalSetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode);

#endif
