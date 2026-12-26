#ifndef _HAL_AUDIO_API_H_
#define _HAL_AUDIO_API_H_


#include "cam_os_wrapper.h"
#include "hal_audio_common.h"
#include "hal_audio_types.h"
#include "mhal_audio_common.h"
#include "mhal_audio_datatype.h"
#include "mi_common_datatype.h"

typedef struct
{
    MI_U32 nSampleRate;
} SrcParam_t;

int HAL_AUDIO_MainInit(void);

int HAL_AUDIO_MainDeInit(void);

int HAL_AUDIO_SetAiPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh);

int HAL_AUDIO_SetAoPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL nUseSrc);

int HAL_AUDIO_SetDirectPath(AI_CH_e eAiCh, AO_CH_e eAoCh);

int HAL_AUDIO_AoDetach(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch);

int HAL_AUDIO_AtopOpen(CHIP_AIO_ATOP_e eAtop);

void HAL_AUDIO_SrcMixStatusUpdate(void);

void HAL_AUDIO_DirectDmaRateSet(int nSampleRate);

int HAL_AUDIO_AtopClose(CHIP_AIO_ATOP_e eAtop);

int HAL_AUDIO_I2sSaveTdmWsPgm(AUDIO_TDM_e nTdm, MI_BOOL bEnable);

int HAL_AUDIO_I2sSaveTdmWsInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable);

int HAL_AUDIO_I2sSaveTdmBckInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable);

int HAL_AUDIO_I2sSaveTdmShortFF(AUDIO_TDM_e nTdm, MI_U8 nCycle);

int HAL_AUDIO_I2sSaveTdmWsWidth(AUDIO_TDM_e nTdm, MI_U8 nWsWidth);

int HAL_AUDIO_GetAoPathInfo(int nAoId, MI_BOOL lsLeft, int *nMixId, int *nMuxId, MI_BOOL *nSrcUse);

void HAL_AUDIO_GetAoSrcMixInfo(int nMixId, int *from, int *to);

int HAL_AUDIO_I2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s);

int HAL_AUDIO_I2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate);

int HAL_AUDIO_I2sSetClkRef(CHIP_AIO_I2S_e eAioI2s, AudI2sClkRef_e eI2sClkRef);

int HAL_AUDIO_SetBachPLL(AudI2sMck_e eMck, AudRate_e eRate, AudBitWidth_e eI2sWidth, int nChannelNum);

int HAL_AUDIO_I2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode);

int HAL_AUDIO_I2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode);

int HAL_AUDIO_I2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt);

int HAL_AUDIO_I2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth);

int HAL_AUDIO_I2sSetChannel(CHIP_AIO_I2S_e eAioI2s, MI_U16 nChannel);

int HAL_AUDIO_I2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode);

int HAL_AUDIO_I2sEnableMck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

int HAL_AUDIO_I2sSetMck(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck);

int HAL_AUDIO_I2sOpenClkGate(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

int HAL_AUDIO_I2sEnableBck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

int HAL_AUDIO_I2sDynamicChSwap(CHIP_AIO_I2S_e eAioI2s, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8);

int HAL_AUDIO_DmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate);

int HAL_AUDIO_DmaReset(CHIP_AIO_DMA_e eAioDma);

int HAL_AUDIO_DmaEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEnable);

int HAL_AUDIO_DmaPause(CHIP_AIO_DMA_e eAioDma);

int HAL_AUDIO_DmaResume(CHIP_AIO_DMA_e eAioDma);

int HAL_AUDIO_DmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary);

MI_S32 HAL_AUDIO_DmaGetInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bDatatrigger, MI_BOOL *bDataboundary);

int HAL_AUDIO_DmaClearInt(CHIP_AIO_DMA_e eAioDma);

int HAL_AUDIO_DmaGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbDatatrigger, MI_BOOL *pbDataboundary, MI_BOOL *pbLocalData);

int HAL_AUDIO_DmaThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable);

int HAL_AUDIO_DmaThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize);

int HAL_AUDIO_DmaGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable);

int HAL_AUDIO_DmaGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag);

int HAL_AUDIO_DmaThdIntClr(CHIP_AIO_DMA_e eAioDma);

MI_U32 HAL_AUDIO_DmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma);

MI_U32 HAL_AUDIO_DmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, MI_U32 nDataSize);

MI_BOOL HAL_AUDIO_AdjustLevelCount(CHIP_AIO_DMA_e eAioDma, long int ApplPtr, MI_U32 tBufSize);

int HAL_AUDIO_DmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, MI_U64 nBufAddrOffset, MI_U32 nBufSize);

int HAL_AUDIO_DmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nOverrunTh);

int HAL_AUDIO_DmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nUnderrunTh);

int HAL_AUDIO_AiSetClkRefAndMch(AI_ATTACH_t *aiAttach);

int HAL_AUDIO_AoSetClkRef(AO_ATTACH_t *aoAttach);

int HAL_AUDIO_AoSetClkUnRef(AO_ATTACH_t *aoAttach);

int HAL_AUDIO_AoSetChannelMode(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh, AudAoChMode_e enChMode);

int HAL_AUDIO_ConfigSrcInputClock(AudRate_e nRate);

int HAL_AUDIO_DmaMonoEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEn, MI_BOOL bMonoCopyEn);

int HAL_AUDIO_DmaSineGenEnable(MHAL_SineGen_e enSineGen, MI_BOOL bEn);

int HAL_AUDIO_DmaSineGenSetting(MHAL_SineGen_e enSineGen, MI_U8 u8Freq, MI_S8 s8Gain);

int HAL_AUDIO_AiSetGain(AI_CH_e eAiCh, MI_S16 s16Gain);

int HAL_AUDIO_AoSetGain(AO_CH_e eAoCh, MI_S16 s16Gain);

int HAL_AUDIO_AiSetIfMute(AI_CH_e eAiCh, MI_BOOL bEn);

int HAL_AUDIO_AoSetIfMute(AO_CH_e eAoCh, MI_BOOL bEn);

int HAL_AUDIO_AiSetIfSampleRate(MHAL_AI_IF_e eAiIf, CHIP_AIO_DMA_e eAioDma, u32 nSampleRate);

int HAL_AUDIO_AoSetIfSampleRate(MHAL_AO_IF_e eAoIf, MI_U32 nSampleRate);

int HAL_AUDIO_AiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_S16 s16Gain);

int HAL_AUDIO_AoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_S16 s16Gain, MI_U8 nFading);

int HAL_AUDIO_AiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_BOOL bEn);

int HAL_AUDIO_AoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL bEn, MI_U8 nFading);

int HAL_AUDIO_ConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam);

int HAL_AUDIO_AoIfMultiAttachAction(AO_CH_e eAoCh, MI_U8 nAttachCount);

int HAL_AUDIO_SpdifEnableClk(CHIP_AIO_SPDIF_e eAioSpdif, MI_BOOL bEn);

int HAL_AUDIO_ConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, MI_U32 nSampleRate);

int HAL_AUDIO_ConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, MI_U8 nChNum);

MI_S32 HAL_AUDIO_DigMicEnable(CHIP_AI_DMIC_e eDmic, MI_BOOL bEn, AudMchSel_e eSel);

MI_U32 HAL_AUDIO_DmaGetRDMAHwAddr(CHIP_AIO_DMA_e m);

MI_U32 HAL_AUDIO_DmaGetWDMAHwAddr(CHIP_AIO_DMA_e m);

void HAL_AUDIO_I2sGetStatus(CHIP_AIO_I2S_e eAioI2s, MHAL_AUDIO_DebugI2sConfig_t *stI2sConfig);

void HAL_AUDIO_TdmGetStatus(MHAL_AUDIO_DebugDtsConfig_t *stDtsConfig);

void HAL_AUDIO_ClkGetStatus(MHAL_AUDIO_DebugClkConfig_t *stClkConfig);

int HAL_AUDIO_DmaSetChannel(CHIP_AIO_DMA_e eAioDma, MI_U16 channel);

int HAL_AUDIO_DmaSetBitMode(CHIP_AIO_DMA_e eAioDma, MI_U16 bitWidth);

void HAL_AUDIO_GainResume(void);

int HAL_AUDIO_AdjustDmaSampleRate(CHIP_AIO_DMA_e eAioDma, MI_S32 s32SampleOffset, MI_U8 nPowerThr);

void HAL_AUDIO_DtsSetHpf(AudHpfDev_e eHfpDev, MI_U16 level, MI_U8 eHpfBp);

void HAL_AUDIO_DtsDmicBckExtMode(MI_U8 u8ModeExt);

void HAL_AUDIO_SetI2SDriving(MI_U8 level);

int HAL_AUDIO_GetAdcOutSel(AI_DEV_e m);

int HAL_AUDIO_SetDtsValue(const char *key, MI_U32 value);

#endif
