#ifndef _DRV_AUDIO_H_
#define _DRV_AUDIO_H_


#include "hal_audio_types.h"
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

MI_S32 DRV_AUDIO_Init(void);

MI_S32 DRV_AUDIO_DeInit(void);

MI_S32 DRV_AUDIO_ConfigI2s(CHIP_AIO_I2S_e eAioI2s, AudI2sCfg_t *ptI2sCfg);

MI_S32 DRV_AUDIO_EnableI2s(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn);

void DRV_AUDIO_DirectDmaIsOnlyEvenCh(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh);

MI_S32 DRV_AUDIO_EnableAtop(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEn);

MI_S32 DRV_AUDIO_AoSetChannelModeDynamic(CHIP_AIO_DMA_e enAoDma, AudAoChMode_e enChMode);

MI_S32 DRV_AUDIO_ConfigDmaParam(CHIP_AIO_DMA_e eAioDma, DmaParam_t *ptParam);

MI_S32 DRV_AUDIO_ConfigSrcInputClock(MI_U32 nRate);

MI_U32 DRV_AUDIO_GetDmaSampleRate(CHIP_AIO_DMA_e eAioDma);

MI_S32 DRV_AUDIO_OpenDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DRV_AUDIO_PrepareDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DRV_AUDIO_StartDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DRV_AUDIO_StopDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DRV_AUDIO_PauseDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DRV_AUDIO_ResumeDma(CHIP_AIO_DMA_e eAioDma);

MI_S32 DRV_AUDIO_CloseDma(CHIP_AIO_DMA_e eAioDma);

int DRV_AUDIO_DmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary);

MI_BOOL DRV_AUDIO_IsXrun(CHIP_AIO_DMA_e eAioDma);

MI_S32 DRV_AUDIO_WritePcm(CHIP_AIO_DMA_e eAioDma, void *pWrBuffer, MI_U32 nSize);

MI_S32 DRV_AUDIO_ReadPcm(CHIP_AIO_DMA_e eAioDma, void *pRdBuffer, MI_U32 nSize);

MI_S32 DRV_AUDIO_Resume(void);

MI_S32 DRV_AUDIO_Suspend(void);

MI_S32 DRV_AUDIO_GetBufCurrDataLen(CHIP_AIO_DMA_e eAioDma, MI_U32 *len);

#endif
