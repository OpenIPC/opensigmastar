#ifndef _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_H_
#define _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_H_

#include "../../hal/common/hal_audio_common.h"
#include "../../hal/infinity6b0/pub/hal_audio_types.h"

typedef struct
{
    unsigned char *pDmaBuf;
    unsigned int nPhysDmaAddr;
    unsigned int nBufferSize;
    short unsigned int nChannels;
    short unsigned int nBitWidth;
    unsigned int nSampleRate;
    unsigned int nPeriodSize;
    unsigned int nStartThres;
    short unsigned int nInterleaved;
    void *private;
} DmaParam_t;

typedef struct
{
    short unsigned int nChannels;
    short unsigned int nBitWidth;
    unsigned int nSampleRate;
} DigMicParam_t;

typedef struct
{
    unsigned int nSampleRate;
} AecParam_t;

void DrvAudInit(void);

void DrvAudDeInit(void);

BOOL DrvAudConfigI2s(AudI2sIf_e eI2sIf, AudI2sCfg_t *ptI2sCfg);

BOOL DrvAudSetMux(AudMux_e eMux, unsigned char nChoice);

BOOL DrvAudMonoEnable(AudDmaChn_e eDmaChannel, BOOL bEnable);

BOOL DrvAudEnableI2s(AudI2sIf_e eI2sIf, BOOL bEnable);

BOOL DrvAudEnableAtop(AudAtopPath_e eAtop, BOOL bEnable);

BOOL DrvAudEnableHdmi(BOOL bEnable);

BOOL DrvAudConfigDmaParam(AudDmaChn_e eDmaChannel, DmaParam_t *ptParam);

BOOL DrvAudOpenDma(AudDmaChn_e eDmaChannel);

BOOL DrvAudPrepareDma(AudDmaChn_e eDmaChannel);

BOOL DrvAudCloseDma(AudDmaChn_e eDmaChannel);

BOOL DrvAudStartDma(AudDmaChn_e eDmaChannel);

BOOL DrvAudStopDma(AudDmaChn_e eDmaChannel);

BOOL DrvAudPauseDma(AudDmaChn_e eDmaChannel);

BOOL DrvAudResumeDma(AudDmaChn_e eDmaChannel);

BOOL DrvAudIsXrun(AudDmaChn_e eDmaChannel);

BOOL DrvAudSetAdcGain(AudAdcSel_e eAdc, U16 nSel, S8 s8Ch);

BOOL DrvAudSetMicAmpGain(U16 nSel, S8 s8Ch);

BOOL DrvAudAdcSetMux(AudAdcSel_e eAdcSel);

BOOL DrvAudDpgaSetGain(AudDpga_e eDpga, S8 s8Gain, S8 s8Ch);

BOOL DrvAudConfigDigMicParam(DigMicParam_t *ptDigMicParam);

BOOL DrvAudDigMicEnable(BOOL bEn);

BOOL DrvAudSetDigMicGain(S8 s8Gain, S8 s8Ch);

BOOL DrvAudGetBufCurrDataLen(AudDmaChn_e eDmaChannel, unsigned int *len);

BOOL DrvAudConfigAecParam(AecParam_t *ptAecParam);

BOOL DrvAudGetStartPts(AudDmaChn_e eDmaChannel, long long unsigned int *pnPts);

BOOL DrvAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain);

int DrvAudWritePcm(AudDmaChn_e eDmaChannel, void *pWrBuffer, unsigned int nSize, BOOL bBlock);

int DrvAudReadPcm(AudDmaChn_e eDmaChannel, void *pRdBuffer, unsigned int nSize, BOOL bBlock, long long unsigned int *puAiPts);

#endif
