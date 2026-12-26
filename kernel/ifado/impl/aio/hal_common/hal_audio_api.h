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

int HalAudMainDeInit(void);

int HalAudSetMux(AudMux_e eMux, MI_U8 nChoice);

int HalAudSetDirectPath(AI_CH_e eAiCh, AO_CH_e eAoCh);

int HalAudSetAoPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL nUseSrc);

int HalAudSetAiPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh);

int HalAudSrcSetRate(AI_CH_e eAiCh, AudRate_e eRate);

int HalAudAtopOpen(CHIP_AIO_ATOP_e eAtop);

int HalAudAtopClose(CHIP_AIO_ATOP_e eAtop);

int HalAudAtopMicAmpGain(CHIP_AI_ADC_e eAdc, MI_U16 nSel);

int HalAudAtopSetAdcGain(CHIP_AI_ADC_e eAdc, MI_U16 nSel);

int HalAudAtopSetAdcMux(CHIP_AI_ADC_e eAdc, CHIP_ADC_MUX_e eAdcMux);

int HalAudI2sSetBckInv(MI_BOOL bEnable);

int HalAudI2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s);

int HalAudI2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate);

int HalAudI2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode);

int HalAudI2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode);

int HalAudI2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt);

int HalAudI2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth);

int HalAudI2sSetChannel(CHIP_AIO_I2S_e eAioI2s, MI_U16 nChannel);

int HalAudI2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode);

int HalAudI2sEnableBck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

int HalAudDmaReset(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEnable);

int HalAudDmaPause(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaResume(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary);

int HalAudDmaGetInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bDatatrigger, MI_BOOL *bDataboundary);

int HalAudDmaClearInt(CHIP_AIO_DMA_e eAioDma);

MI_U32 HalAudDmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma);

MI_U32 HalAudDmaGetRawLevelCnt(CHIP_AIO_DMA_e eAioDma);

MI_U32 HalAudDmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, MI_U32 nDataSize);

int HalAudDmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, MI_U64 nBufAddrOffset, MI_U32 nBufSize);

int HalAudDmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nOverrunTh);

int HalAudDmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nUnderrunTh);

int HalAudDmaGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbDatatrigger, MI_BOOL *pbDataboundary, MI_BOOL *pbLocalData);

int HalAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach);

int HalAudAoSetClkRef(AO_ATTACH_t *aoAttach);

int HalAudDmaMonoEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEn, MI_BOOL bMonoCopyEn);

int HalAudDpgaCtrl(EN_CHIP_DPGA eDpga, MI_BOOL bEnable, MI_BOOL bMute, MI_BOOL bFade);

int HalAudDpgaSetGain(EN_CHIP_DPGA eDpga, MI_S16 gain, MI_S8 ch);

int HalAudDpgaSetGainOffset(EN_CHIP_DPGA eDpga, MI_S8 gainRegValue, MI_S8 ch);

int HalAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate);

int HalAudDpgaSetGainFading(EN_CHIP_DPGA eDpga, MI_U8 nFading, MI_S8 ch);

int HalAudDigMicEnable(CHIP_AI_DMIC_e eDmic, MI_BOOL bEn, AudMchSel_e eSel);

int HalAudDigMicSetRate(CHIP_AI_DMIC_e eDmic, AudRate_e eRate);

int HalAudDigMicSetGain(CHIP_AI_DMIC_e eDmic, MI_S8 s8Gain, MI_S8 ch);

int HalAudDmaSineGenEnable(MHAL_SineGen_e enSineGen, MI_BOOL bEn);

int HalAudDmaSineGenSetFreq(MHAL_SineGen_e enSineGen, MI_U8 u8Freq);

int HalAudDmaSineGenSetGain(MHAL_SineGen_e enSineGen, MI_S8 s8Gain);

int HalAudDmaSineGenSetting(MHAL_SineGen_e enSineGen, MI_U8 u8Freq, MI_S8 s8Gain);

int HalAudDmaSineGenGetEnable(MHAL_SineGen_e enSineGen, MI_BOOL *pbEn);

int HalAudDmaSineGenGetSetting(MHAL_SineGen_e enSineGen, MI_U8 *pu8Freq, MI_S8 *ps8Gain);

int HalAudGetAoPathInfo(int nAoId, MI_BOOL lsLeft, int *nMixId, int *nMuxId, MI_BOOL *nSrcUse, int *nDmaSampleRate, int *nCache, int *nWrPos, int *nSetCache);

void HalDtsSetHpf(AudHpfDev_e eHfpDev, MI_U8 level, MI_U8 eHpfBp);

MI_BOOL HalAudSetHpf(AudHpfDev_e eHfpDev, MI_U8 level, MI_U8 eHpfBp);

int HalAudMainInit(void);

int HalAudI2sSaveTdmBckInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable);

MI_BOOL HalAudDigMicBckMode(MI_U32 nMode);

MI_BOOL HalAudSetAnalogPower(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEn);

int HalAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh, AudAoChMode_e enChMode);

int HalAudAiSetGain(AI_CH_e eAiCh, MI_S16 s16Gain);

int HalAudAiSetIfSampleRate(MHAL_AI_IF_e eAiIf, CHIP_AIO_DMA_e eAioDma, u32 nSampleRate);

int HalAudAoSetIfSampleRate(MHAL_AO_IF_e eAoIf, u32 nSampleRate);

int HalAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_S16 s16Gain);

int HalAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_S16 s16Gain, MI_U8 nFading);

int HalAudAiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_BOOL bEn);

int HalAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL bEn, MI_U8 nFading);

int HalAudDirectSetDpgaGain(AI_CH_e eAiCh, AO_CH_e eAoCh, MI_S16 s16Gain);

int HalAudConfigDigMicParam(CHIP_AI_DMIC_e eChipDmic, DigMicParam_t *ptDigMicParam);

int HalAudConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, u32 nSampleRate);

int HalAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum);

int HalAudConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam);

int HalAudAoIfMultiAttachAction(AO_CH_e eAoCh, MI_U8 nAttachCount);

void HalDtsKeepAdcPowerOn(MI_U8 u8AdcPowerOn);

void HalDtsKeepDacPowerOn(MI_U8 u8DacPowerOn);

#endif
