#ifndef _MHAL_AUDIO_H_
#define _MHAL_AUDIO_H_

#include "mhal_audio_datatype.h"

MS_S32 MHAL_AUDIO_Init(void *pdata);

MS_S32 MHAL_AUDIO_DeInit(void);

MS_S32 MHAL_AUDIO_ConfigI2sOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_I2sCfg_t *pstI2sConfig);

MS_S32 MHAL_AUDIO_ConfigI2sIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_I2sCfg_t *pstI2sConfig);

MS_S32 MHAL_AUDIO_ConfigPcmOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_PcmCfg_t *pstDmaConfig);

MS_S32 MHAL_AUDIO_ConfigPcmIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_PcmCfg_t *pstDmaConfig);

MS_S32 MHAL_AUDIO_OpenPcmOut(MHAL_AUDIO_AoDev_e AoutDevId);

MS_S32 MHAL_AUDIO_OpenPcmIn(MHAL_AUDIO_AiDev_e AinDevId);

MS_S32 MHAL_AUDIO_ClosePcmOut(MHAL_AUDIO_AoDev_e AoutDevId);

MS_S32 MHAL_AUDIO_ClosePcmIn(MHAL_AUDIO_AiDev_e AinDevId);

MS_S32 MHAL_AUDIO_StartPcmOut(MHAL_AUDIO_AoDev_e AoutDevId);

MS_S32 MHAL_AUDIO_StartPcmIn(MHAL_AUDIO_AiDev_e AinDevId);

MS_S32 MHAL_AUDIO_StopPcmOut(MHAL_AUDIO_AoDev_e AoutDevId);

MS_S32 MHAL_AUDIO_StopPcmIn(MHAL_AUDIO_AiDev_e AinDevId);

MS_S32 MHAL_AUDIO_PausePcmOut(MHAL_AUDIO_AoDev_e AoutDevId);

MS_S32 MHAL_AUDIO_ResumePcmOut(MHAL_AUDIO_AoDev_e AoutDevId);

MS_S32 MHAL_AUDIO_ReadDataIn(MHAL_AUDIO_AiDev_e AinDevId, VOID *pRdBuffer, MS_U32 u32Size, MS_BOOL bBlock);

MS_S32 MHAL_AUDIO_WriteDataOut(MHAL_AUDIO_AoDev_e AoutDevId, VOID *pWrBuffer, MS_U32 u32Size, MS_BOOL bBlock);

MS_BOOL MHAL_AUDIO_IsPcmOutXrun(MHAL_AUDIO_AoDev_e AoutDevId);

MS_BOOL MHAL_AUDIO_IsPcmInXrun(MHAL_AUDIO_AiDev_e AinDevId);

MS_BOOL MHAL_AUDIO_PrepareToRestartPcmOut(MHAL_AUDIO_AoDev_e AoutDevId);

MS_BOOL MHAL_AUDIO_PrepareToRestartPcmIn(MHAL_AUDIO_AiDev_e AinDevId);

MS_S32 MHAL_AUDIO_SetGainOut(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch, MHAL_AUDIO_GainFading_e eFading);

MS_S32 MHAL_AUDIO_SetGainIn(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);

MS_S32 MHAL_AUDIO_SetAdcGain(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);

MS_S32 MHAL_AUDIO_SetDmicGain(MHAL_AUDIO_AiDev_e AinDevId, MS_S16 s16Gain, MS_S8 s8Ch);

MS_S32 MHAL_AUDIO_SetSrcGain(MHAL_AUDIO_AoDev_e AoutDevId, MS_S16 s16Gain, MS_S8 s8Ch);

MS_S32 MHAL_AUDIO_GetPcmOutCurrDataLen(MHAL_AUDIO_AoDev_e AoutDevId, MS_U32 *len);

MS_S32 MHAL_AUDIO_GetPcmInCurrDataLen(MHAL_AUDIO_AiDev_e AinDevId, MS_U32 *len);

MS_S32 MHAL_AUDIO_GetPcmOutStartPts(MHAL_AUDIO_AoDev_e AoutDevId, MS_U64 *pu64AoStartPts);

MS_S32 MHAL_AUDIO_DmaSineGenOut(MHAL_AUDIO_AoDev_e AoutDevId, MHAL_AUDIO_SineGenCfg_t SineGen);

MS_S32 MHAL_AUDIO_DmaSineGenIn(MHAL_AUDIO_AiDev_e AinDevId, MHAL_AUDIO_SineGenCfg_t SineGen);

MS_BOOL MHAL_AUDIO_AmpEnable(MS_BOOL bEnable, MS_S8 s8Ch);
MS_BOOL MHAL_AUDIO_DmaRdSwap(MS_BOOL bEnable);

#endif
