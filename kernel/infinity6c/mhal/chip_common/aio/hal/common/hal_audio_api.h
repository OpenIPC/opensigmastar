#ifndef _MHAL_CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_API_H_
#define _MHAL_CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_API_H_

#include "../../drv/pub/mhal_audio_common.h"
#include "../infinity6c/pub/hal_audio_types.h"
#include "cam_os_wrapper.h"
#include "hal_audio_common.h"

typedef struct
{
    u32 nSampleRate;
} SrcParam_t;

int HalAudMainInit(void);

int HalAudMainDeInit(void);

int HalAudSetAiPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh);

int HalAudSetAoPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh);

int HalAudAoDetach(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch);

int HalAudAtopOpen(CHIP_AIO_ATOP_e eAtop);

void HalAudDirectDmaRateSet(int nSampleRate);

int HalAudAtopClose(CHIP_AIO_ATOP_e eAtop);

int HalAudI2sSaveRxTdmWsPgm(BOOL bEnable);

int HalAudI2sSaveRxTdmWsWidth(U8 nWsWidth);

int HalAudI2sSaveRxTdmWsInv(BOOL bEnable);

int HalAudI2sSaveTdmBckInv(AUDIO_TDM_e nTdm, BOOL bEnable);

int HalAudI2sSaveRxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4);

int HalAudI2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s);

int HalAudI2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate);

int HalAudI2sSetClkRef(CHIP_AIO_I2S_e eAioI2s, AudI2sClkRef_e eI2sClkRef);

int HalAudI2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode);

int HalAudI2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode);

int HalAudI2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt);

int HalAudI2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth);

int HalAudI2sSetChannel(CHIP_AIO_I2S_e eAioI2s, U16 nChannel);

int HalAudI2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode);

int HalAudI2sEnableMck(CHIP_AIO_I2S_e eAioI2s, BOOL bEn);

int HalAudI2sSetMck(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck);

int HalAudI2sEnableBck(CHIP_AIO_I2S_e eAioI2s, BOOL bEn);

int HalAudI2sSetPcmMode(BOOL bEnable);

int HalAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate);

int HalAudDmaReset(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEnable);

int HalAudDmaPause(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaResume(CHIP_AIO_DMA_e eAioDma);

int HalAudDmaIntEnable(CHIP_AIO_DMA_e eAioDma, BOOL bDatatrigger, BOOL bDataboundary);

int HalAudDmaGetInt(CHIP_AIO_DMA_e eAioDma, BOOL *bDatatrigger, BOOL *bDataboundary);

int HalAudDmaClearInt(CHIP_AIO_DMA_e eAioDma);

U32 HalAudDmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma);

U32 HalAudDmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, U32 nDataSize);

int HalAudDmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, U64 nBufAddrOffset, U32 nBufSize);

int HalAudDmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, U32 nOverrunTh);

int HalAudDmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, U32 nUnderrunTh);

int HalAudDmaGetFlags(CHIP_AIO_DMA_e eAioDma, BOOL *pbDatatrigger, BOOL *pbDataboundary, BOOL *pbLocalData);

int HalAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach);

int HalAudAoSetClkRef(AO_ATTACH_t *aoAttach);

int HalAudAoSetClkUnRef(AO_ATTACH_t *aoAttach);

int HalAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, BOOL nChannels, AudAoChMode_e enChMode);

int HalAudConfigSrcInputClock(AudRate_e nRate);

int HalAudDmaMonoEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEn, BOOL bMonoCopyEn);

int HalAudDigMicEnable(CHIP_AI_DMIC_e eDmic, BOOL bEn);

int HalAudAiSetGain(AI_CH_e eAiCh, S16 s16Gain);

int HalAudAiSetIfSampleRate(MHAL_AI_IF_e eAiIf, u32 nSampleRate);

int HalAudAoSetIfSampleRate(MHAL_AO_IF_e eAoIf, u32 nSampleRate);

int HalAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, S16 s16Gain);

int HalAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, S16 s16Gain, U8 nFading);

int HalAudAiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, BOOL bEn);

int HalAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, BOOL bEn, U8 nFading);

int HalAudConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, u32 nSampleRate);

int HalAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum);

int HalAudConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam);

int HalAudAoIfMultiAttachAction(AO_CH_e eAoCh, U8 nAttachCount);

BOOL HalAudSetHpf(AudHpfDev_e eHfpDev, U8 level);

BOOL HalAudDigMicBckMode(U8 uMode8K, U8 uMode16K, U8 uMode32K, U8 uMode48K);

BOOL HalAudDigMicBckExtMode(U8 nModeExt);

int HalAudDmaImiWaddrStart(CHIP_AIO_DMA_e eAioDma, U32 *AddrStart);

int HalAudDmaImiWaddrEnd(CHIP_AIO_DMA_e eAioDma, U32 *AddrEnd);

int HalAudDmaImiInit(U64 nBufAddrOffset, U32 nBufSize);

int HalAudVadSetValue(BOOL bEnable);

void HalAudKeepAdcPowerOn(U8 u8AdcPowerOn);

void HalAudKeepDacPowerOn(U8 u8DacPowerOn);

#endif
