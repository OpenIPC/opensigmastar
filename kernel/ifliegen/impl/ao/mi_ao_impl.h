#ifndef _MI_AO_IMPL_H_
#define _MI_AO_IMPL_H_

typedef struct MI_AO_Attr_s MI_AO_Attr_t;
typedef struct MI_AUDIO_I2sConfig_s MI_AUDIO_I2sConfig_t;

#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_common_datatype.h"

MI_S32 MI_AO_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum);

MI_S32 MI_AO_IMPL_GetDevAttr(MI_U16 u16DevId, MI_AO_Attr_t *pstAttr);

MI_S32 MI_AO_IMPL_Open(MI_U16 u16DevId, MI_AO_Attr_t *pstAttr);

MI_S32 MI_AO_IMPL_Close(MI_U16 u16DevId);

MI_S32 MI_AO_IMPL_AttachIf(MI_U16 u16DevId, MI_AO_If_e enAoIfs, MI_U32 u32AudioDelay);

MI_S32 MI_AO_IMPL_DetachIf(MI_U16 u16DevId, MI_AO_If_e enAoIfs);

MI_S32 MI_AO_IMPL_SetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode);

MI_S32 MI_AO_IMPL_QueryDmaBufferStatus(MI_U16 u16DevId, MI_U32 *pu32DmaBufferSize, MI_U32 *pu32CurrentLen);

MI_S32 MI_AO_IMPL_GetDevBuf(MI_U16 u16DevId, MI_PHY *pu64DevBufPhyAddr, MI_U32 *pu32BufferSize);

MI_S32 MI_AO_IMPL_Write(MI_U16 u16DevId, MI_U32 u32Size);

MI_S32 MI_AO_IMPL_Start(MI_U16 u16DevId);

MI_S32 MI_AO_IMPL_Stop(MI_U16 u16DevId);

MI_S32 MI_AO_IMPL_Pause(MI_U16 u16DevId);

MI_S32 MI_AO_IMPL_Resume(MI_U16 u16DevId);

MI_S32 MI_AO_IMPL_SetVolume(MI_U16 u16DevId, MI_S16 s16LeftVolume, MI_S16 s16RightVolume, MI_AO_GainFading_e enFading);

MI_S32 MI_AO_IMPL_GetVolume(MI_U16 u16DevId, MI_S16 *ps16LeftVolume, MI_S16 *ps16RightVolume, MI_AO_GainFading_e *penFading);

MI_S32 MI_AO_IMPL_SetMute(MI_U16 u16DevId, MI_BOOL bLeftMute, MI_BOOL bRightMute, MI_AO_GainFading_e enFading);

MI_S32 MI_AO_IMPL_GetMute(MI_U16 u16DevId, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute, MI_AO_GainFading_e *penFading);

MI_S32 MI_AO_IMPL_SetIfVolume(MI_AO_If_e enAoIf, MI_S16 s16LeftVolume, MI_S16 s16RightVolume);

MI_S32 MI_AO_IMPL_GetIfVolume(MI_AO_If_e enAoIf, MI_S16 *ps16LeftVolume, MI_S16 *ps16RightVolume);

MI_S32 MI_AO_IMPL_SetIfMute(MI_AO_If_e enAoIf, MI_BOOL bLeftMute, MI_BOOL bRightMute);

MI_S32 MI_AO_IMPL_GetIfMute(MI_AO_If_e enAoIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute);

MI_S32 MI_AO_IMPL_SetI2sConfig(MI_AO_If_e enAoIf, MI_AUDIO_I2sConfig_t *pstConfig);

MI_S32 MI_AO_IMPL_GetI2sConfig(MI_AO_If_e enAoIf, MI_AUDIO_I2sConfig_t *pstConfig);

MI_S32 MI_AO_IMPL_AdjustSpeed(MI_U16 u16DevId, MI_S32 s32Speed);

MI_S32 MI_AO_IMPL_GetLatency(MI_U16 u16DevId, MI_U32 *pu32Latency);

MI_S32 MI_AO_IMPL_OpenWithCfgFile(MI_U16 u16DevId, MI_U8 *pu8Path);

MI_S32 MI_AO_IMPL_Init(void);

MI_S32 MI_AO_IMPL_DeInit(void);

void MI_AO_IMPL_InitGlobalData(void);

void MI_AO_IMPL_DeInitGlobalData(void);

MI_S32 MI_AO_IMPL_Dup(MI_U16 u16DevId);

#endif
