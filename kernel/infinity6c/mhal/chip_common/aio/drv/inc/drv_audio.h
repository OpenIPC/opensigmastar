#ifndef _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_H_
#define _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_H_

#include "../../hal/common/hal_audio_api.h"
#include "../../hal/common/hal_audio_common.h"
#include "../../hal/infinity6c/pub/hal_audio_types.h"
#include "../pub/mhal_audio_common.h"
#include "cam_os_wrapper.h"

typedef struct
{
    u8 *pDmaBuf;
    u64 nPhysDmaAddr;
    u32 nBufferSize;
    u16 nChannels;
    u16 nBitWidth;
    u32 nSampleRate;
    u32 nPeriodSize;
    u16 nInterleaved;
    u8 bIsOnlyEvenCh;
    void *private;
} DmaParam_t;

int DrvAudInit(void);

int DrvAudDeInit(void);

int DrvAudConfigI2s(CHIP_AIO_I2S_e eAioI2s, AudI2sCfg_t *ptI2sCfg);

int DrvAudEnableI2s(CHIP_AIO_I2S_e eAioI2s, BOOL bEn);

int DrvAudSetAiPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh);

int DrvAudSetAoPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh);

int DrvAudDetachAo(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch);

int DrvAudMonoEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEn, BOOL bMonoCopyEn);

void DrvAudDirectDmaRateSet(int nSampleRate);

void DrvAudDirectDmaIsOnlyEvenCh(CHIP_AIO_DMA_e eAioDma, BOOL bIsOnlyEvenCh);

int DrvAudEnableAtop(CHIP_AIO_ATOP_e eAtop, BOOL bEn);

int DrvAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach);

int DrvAudAoSetClkRef(AO_ATTACH_t *aoAttach);

int DrvAudAoSetClkUnRef(AO_ATTACH_t *aoAttach);

int DrvAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, BOOL bIsOnlyEvenCh, AudAoChMode_e enChMode);

int DrvAudAoSetChannelModeDynamic(CHIP_AIO_DMA_e enAoDma, AudAoChMode_e enChMode);

int DrvAudConfigDmaParam(CHIP_AIO_DMA_e eAioDma, DmaParam_t *ptParam);

int DrvAudConfigSrcInputClock(u32 nRate);

u32 DrvAudGetDmaSampleRate(CHIP_AIO_DMA_e eAioDma);

int DrvAudOpenDma(CHIP_AIO_DMA_e eAioDma);

int DrvAudPrepareDma(CHIP_AIO_DMA_e eAioDma);

int DrvAudStartDma(CHIP_AIO_DMA_e eAioDma);

int DrvAudStopDma(CHIP_AIO_DMA_e eAioDma);

int DrvAudPauseDma(CHIP_AIO_DMA_e eAioDma);

int DrvAudResumeDma(CHIP_AIO_DMA_e eAioDma);

int DrvAudCloseDma(CHIP_AIO_DMA_e eAioDma);

BOOL DrvAudIsXrun(CHIP_AIO_DMA_e eAioDma);

s32 DrvAudWritePcm(CHIP_AIO_DMA_e eAioDma, void *pWrBuffer, u32 nSize);

s32 DrvAudReadPcm(CHIP_AIO_DMA_e eAioDma, void *pRdBuffer, u32 nSize);

int DrvAudConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, u32 nSampleRate);

int DrvAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum);

int DrvAudDigMicEnable(CHIP_AI_DMIC_e eDmic, BOOL bEn);

int DrvAudGetBufCurrDataLen(CHIP_AIO_DMA_e eAioDma, u32 *len);

int DrvAudConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam);

int DrvAudAiIfSetGain(AI_CH_e eAiCh, S16 s16Gain);

int DrvAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, S16 s16Gain);

int DrvAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, S16 s16Gain, U8 nFading);

int DrvAudAiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, BOOL bEn);

int DrvAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, BOOL bEn, U8 nFading);

int DrvAudAoIfMultiAttachAction(AO_CH_e eAoCh, U8 nAttachCount);

int DrvAudAiSetIfSampleRate(MHAL_AI_IF_e eAiIf, u32 nSampleRate);

int DrvAudAoSetIfSampleRate(MHAL_AO_IF_e eAoIf, u32 nSampleRate);

int DrvAudGetImiWaddrStart(CHIP_AIO_DMA_e eAioDma, u32 *nAddr);

int DrvAudGetImiWaddrEnd(CHIP_AIO_DMA_e eAioDma, u32 *nAddr);

int DrvAudDmaImiEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEn);

int DrvAudDmaImiInit(U64 nBufAddrOffset, U32 nBufSize);

#endif
