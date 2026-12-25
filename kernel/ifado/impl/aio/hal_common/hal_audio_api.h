#ifndef _IMPL_AIO_HAL_COMMON_HAL_AUDIO_API_H_
#define _IMPL_AIO_HAL_COMMON_HAL_AUDIO_API_H_

#include "cam_os_wrapper.h"
#include "hal_audio_common.h"
#include "ifado/hal_audio_types.h"
#include "mhal_audio_common.h"
#include "mi_common_datatype.h"

typedef struct
{
    MI_U32 nSampleRate;
    MI_U8 nChNum;
} DigMicParam_t;

typedef struct
{
    MI_U32 nSampleRate;
} SrcParam_t;

int HalAudMainInit(void);

int HalAudMainDeInit(void);

int HalAudSetAiPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh);

int HalAudSetAoPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL nUseSrc);

int HalAudSetDirectPath(AI_CH_e eAiCh, AO_CH_e eAoCh);

int HalAudAoDetach(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch);

int HalAudAtopOpen(CHIP_AIO_ATOP_e eAtop);

void HalAudDirectDmaRateSet(int nSampleRate);

int HalAudAtopClose(CHIP_AIO_ATOP_e eAtop);

int HalAudSetSrcOutSampleRate(AudMchSel_e Src, u32 nSampleRate);

int HalAudI2sSaveTdmWsPgm(AUDIO_TDM_e nTdm, MI_BOOL bEnable);

int HalAudI2sSaveTdmWsInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable);

int HalAudI2sSaveTdmBckInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable);

int HalAudI2sSaveTdmShortFF(AUDIO_TDM_e nTdm, MI_U8 nCycle);

int HalAudI2sSaveTdmChSwap(AUDIO_TDM_e nTdm, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8);

int HalAudI2sSaveTdmWsWidth(AUDIO_TDM_e nTdm, MI_U8 nWsWidth);

int HalAudI2sSaveTxTdmActiveSlot(MI_U16 nActiveSlot);

int HalAudI2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s);

int HalAudI2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate);

int HalAudI2sSetClkRef(CHIP_AIO_I2S_e eAioI2s, AudI2sClkRef_e eI2sClkRef);

int HalAudSetBachPLL(AudI2sMck_e eMck, AudRate_e eRate, AudBitWidth_e eI2sWidth, int nChannelNum);

int HalAudI2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode);

int HalAudI2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode);

int HalAudI2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt);

int HalAudI2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth);

int HalAudI2sSetChannel(CHIP_AIO_I2S_e eAioI2s, MI_U16 nChannel);

int HalAudI2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode);

int HalAudI2sEnableMck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

int HalAudI2sEnableNoneInput(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

int HalAudI2sSetMck(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck);

int HalAudI2sOpenClkGate(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

int HalAudI2sEnableBck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

int HalAudI2sDynamicChSwap(CHIP_AIO_I2S_e eAioI2s, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8);

int HalAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate);

int HalAudDmaReset(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEnable);

int HalAudDmaPause(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaResume(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary);

int HalAudDmaGetInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bDatatrigger, MI_BOOL *bDataboundary);

int HalAudDmaClearInt(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbDatatrigger, MI_BOOL *pbDataboundary, MI_BOOL *pbLocalData);

int HalAudDmaThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable);

int HalAudDmaThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize);

int HalAudDmaGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable);

int HalAudDmaGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag);

int HalAudDmaThdIntClr(CHIP_AIO_DMA_e eAioDma);

MI_U32 HalAudDmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma);

MI_U32 HalAudDmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, MI_U32 nDataSize);

MI_BOOL HalAudAdjustLevelCount(CHIP_AIO_DMA_e eAioDma, long int ApplPtr, u32 tBufSize);

int HalAudDmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, MI_U64 nBufAddrOffset, MI_U32 nBufSize);

int HalAudDmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nOverrunTh);

int HalAudDmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nUnderrunTh);

int HalAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach);

int HalAudAoSetClkRef(AO_ATTACH_t *aoAttach);

int HalAudAoSetClkUnRef(AO_ATTACH_t *aoAttach);

int HalAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh, AudAoChMode_e enChMode);

int HalAudConfigSrcInputClock(AudRate_e nRate);

int HalAudDmaMonoEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEn, MI_BOOL bMonoCopyEn);

int HalAudDmaSineGenEnable(MHAL_SineGen_e enSineGen, MI_BOOL bEn);

int HalAudDmaSineGenSetting(MHAL_SineGen_e enSineGen, MI_U8 u8Freq, MI_S8 s8Gain);

int HalAudAiSetGain(AI_CH_e eAiCh, MI_S16 s16Gain);

int HalAudAoSetGain(AO_CH_e eAoCh, MI_S16 s16Gain);

int HalAudAiSetIfMute(AI_CH_e eAiCh, MI_BOOL bEn);

int HalAudAoSetIfMute(AO_CH_e eAoCh, MI_BOOL bEn);

int HalAudAiSetIfSampleRate(MHAL_AI_IF_e eAiIf, CHIP_AIO_DMA_e eAioDma, u32 nSampleRate);

int HalAudAoSetIfSampleRate(MHAL_AO_IF_e eAoIf, u32 nSampleRate);

int HalAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_S16 s16Gain);

int HalAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_S16 s16Gain, MI_U8 nFading);

int HalAudAiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_BOOL bEn);

int HalAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL bEn, MI_U8 nFading);

int HalAudConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam);

int HalAudAoIfMultiAttachAction(AO_CH_e eAoCh, MI_U8 nAttachCount);

int HalAudConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, u32 nSampleRate);

int HalAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum);

int HalAudDigMicEnable(CHIP_AI_DMIC_e eDmic, MI_BOOL bEn, AudMchSel_e eSel);

void HalDtsI2sSetRxMode(MI_U8 mode);

void HalDtsSetHpf(AudHpfDev_e eHfpDev, MI_U8 level, MI_U8 eHpfBp);

void HalDtsDmicBckMode(MI_U8 u8Mode8K, MI_U8 u8Mode16K, MI_U8 u8Mode32K, MI_U8 u8Mode48K);

void HalDtsDmicBckExtMode(MI_U8 u8ModeExt);

void HalDtsKeepAdcPowerOn(MI_U8 u8AdcPowerOn);

void HalDtsKeepDacPowerOn(MI_U8 u8DacPowerOn);

void HalDtsI2sRxShortFF(MI_U8 u8Cycle);

void HalDtsI2sTxShortFF(MI_U8 u8Cycle);

void HalDtsAdcOutSel(MI_U8 u8Sel0, MI_U8 u8Sel1, MI_U8 u8Sel2, MI_U8 u8Sel3);

int HalAudGetAdcOutSel(AI_DEV_e m);

void HalDtsAdcChInmux(MI_U8 u8AdcChInmux);

#endif
