#ifndef _IMPL_AIO_HAL_COMMON_DRV_AUDIO_H_
#define _IMPL_AIO_HAL_COMMON_DRV_AUDIO_H_

#include "ifado/hal_audio_types.h"
#include "mi_common_datatype.h"

typedef struct
{
    MI_U8 *pDmaBuf;
    MI_U64 nPhysDmaAddr;
    MI_U32 nBufferSize;
    MI_U16 nChannels;
    MI_U16 nBitWidth;
    MI_U32 nSampleRate;
    MI_U32 nPeriodSize;
    MI_U16 nInterleaved;
    MI_U8 bIsOnlyEvenCh;
    void *private;
} DmaParam_t;

MI_S32 DrvAudInit(void);

MI_S32 DrvAudDeInit(void);

MI_S32 DrvAudConfigI2s(CHIP_AIO_I2S_e eAioI2s, AudI2sCfg_t *ptI2sCfg);

MI_S32 DrvAudEnableI2s(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

void DrvAudDirectDmaIsOnlyEvenCh(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh);

MI_S32 DrvAudEnableAtop(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEn);

MI_S32 DrvAudAoSetChannelModeDynamic(CHIP_AIO_DMA_e enAoDma, AudAoChMode_e enChMode);

MI_S32 DrvAudConfigDmaParam(CHIP_AIO_DMA_e eAioDma, DmaParam_t *ptParam);

MI_S32 DrvAudConfigSrcInputClock(MI_U32 nRate);

MI_U32 DrvAudGetDmaSampleRate(CHIP_AIO_DMA_e eAioDma);

MI_S32 DrvAudOpenDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DrvAudPrepareDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DrvAudStartDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DrvAudStopDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DrvAudPauseDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DrvAudResumeDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DrvAudCloseDma(CHIP_AIO_DMA_e eAioDma);

int DrvAudDmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary);

MI_BOOL DrvAudIsXrun(CHIP_AIO_DMA_e eAioDma);

MI_S32 DrvAudWritePcm(CHIP_AIO_DMA_e eAioDma, void *pWrBuffer, MI_U32 nSize);

MI_S32 DrvAudReadPcm(CHIP_AIO_DMA_e eAioDma, void *pRdBuffer, MI_U32 nSize);

MI_S32 DrvAudGetBufCurrDataLen(CHIP_AIO_DMA_e eAioDma, MI_U32 *len);

MI_S32 DrvAudGetDmaStatus(CHIP_AIO_DMA_e eAioDma, MI_U16 *pnStatus, MI_U16 *pnState);

#endif
