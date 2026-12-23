#include "cam_os_wrapper.h"
#include "../../pub/mhal_audio_common.h"
#include "../../../hal/common/hal_audio_common.h"
#include "../../../hal/infinity6c/pub/hal_audio_sys.h"
#include "../../../hal/infinity6c/pub/hal_audio_types.h"
#include "../../../hal/common/hal_audio_api.h"
#include "../../inc/drv_audio.h"
#include "../../inc/drv_audio_pri.h"
#include "../../inc/drv_audio_api.h"
#include "../../../hal/common/hal_audio_os_api.h"
#include "../../../hal/infinity6c/pub/hal_audio_reg.h"

#define PCM_STATUS_INIT     0x01
#define PCM_STATUS_SETUP    0x02
#define PCM_STATUS_OPEN     0x04
#define PCM_STATUS_PREPARED 0x08
#define PCM_STATUS_RUNNING  0x10
#define PCM_STATUS_XRUN     0x20
#define PCM_STATUS_PAUSED   0x40

#define DMA_EMPTY   0
#define DMA_OVERRUN 3
#define DMA_NORMAL  4
#define DMA_INIT    5

static inline PcmFrames_t _BytesToFrames(PcmRuntimeData_t *pRtd, u32 size);
static inline PcmFrames_t _BytesToHwFrames(PcmRuntimeData_t *pRtd, u32 size);
static inline u32 _FramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size);
static inline u32 _HwFramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size);
static PcmFrames_t _AudPcmPlaybackAvail(PcmDmaData_t *pDmaData);
static PcmFrames_t _AudPcmCaptureAvail(PcmDmaData_t *pDmaData);
static int _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail);
static s32 _AudDmaWrCopyI16(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static s32 _AudDmaWrCopyI32(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static s32 _AudDmaWrCopyN16(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static inline s32 _AudDmaWrCopyN32(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static s32 _AudDmaRdCopyI16(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static s32 _AudDmaRdCopyI32(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static s32 _AudDmaRdCopyN16(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static s32 _AudDmaRdCopyN32(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static s32 _AudDmaKernelCopy(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static inline int _DrvAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate);
static inline int _DrvAudDmaStartChannel(CHIP_AIO_DMA_e eAioDma);
static int _DrvAudDmaStopChannel(CHIP_AIO_DMA_e eAioDma);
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
int DrvAudConfigSrcInputClock(u32 nRate);
int DrvAudConfigDmaParam(CHIP_AIO_DMA_e eAioDma, DmaParam_t *ptParam);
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
int DrvAudAoSetChannelModeDynamic(CHIP_AIO_DMA_e enAoDma, AudAoChMode_e enChMode);
int DrvAudGetImiWaddrStart(CHIP_AIO_DMA_e eAioDma, u32 *nAddr);
int DrvAudGetImiWaddrEnd(CHIP_AIO_DMA_e eAioDma, u32 *nAddr);
int DrvAudDmaImiEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEn);
int DrvAudDmaImiInit(U64 nBufAddrOffset, U32 nBufSize);

PcmRuntimeData_t g_aRuntimeData[6];
DmaParam_t       g_aDmaParam[6];
static BOOL      g_bI2sMaster[2];

static inline PcmFrames_t _BytesToFrames(PcmRuntimeData_t *pRtd, u32 size)
{
    return size / (pRtd->nFrameBits >> 3);
}

static inline PcmFrames_t _BytesToHwFrames(PcmRuntimeData_t *pRtd, u32 size)
{
    return size / (pRtd->nHwFrameBits >> 3);
}

static inline u32 _FramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size)
{
    return size * (pRtd->nFrameBits >> 3);
}

static inline u32 _HwFramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size)
{
    return size * (pRtd->nHwFrameBits >> 3);
}

static PcmFrames_t _AudPcmPlaybackAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    u32         nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetLevelCnt(pDmaData->nChnId);
    nCurDmaLevelCount += g_aRuntimeData[pDmaData->nChnId].nRemainCount;
    tAvail = pDmaData->tBufSize - _BytesToHwFrames(&g_aRuntimeData[pDmaData->nChnId], nCurDmaLevelCount);
    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);
    return tAvail;
}

static PcmFrames_t _AudPcmCaptureAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    u32         nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetLevelCnt(pDmaData->nChnId);
    nCurDmaLevelCount -= g_aRuntimeData[pDmaData->nChnId].nRemainCount;
    tAvail = _BytesToHwFrames(&g_aRuntimeData[pDmaData->nChnId], nCurDmaLevelCount);
    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);
    return tAvail;
}

static int _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail)
{
    PcmDmaData_t *ptDmaData   = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    BOOL          bIsPlayback = (ptRuntimeData->eStream == E_PCM_STREAM_PLAYBACK) ? TRUE : FALSE;
    int           err         = 0;
    long int      nWaitTime   = 5000;
    CamOsRet_e    eRet;
    PcmFrames_t   tAvail = 0;

    if (g_aDmaParam[ptDmaData->nChnId].nSampleRate != 0)
    {
        nWaitTime = ptDmaData->tPeriodSize * 2000 / g_aDmaParam[ptDmaData->nChnId].nSampleRate;
    }
    nWaitTime = max((long int)5000, nWaitTime);

    for (;;)
    {
        if (bIsPlayback)
        {
            tAvail = _AudPcmPlaybackAvail(ptDmaData);
        }
        else
        {
            tAvail = _AudPcmCaptureAvail(ptDmaData);
        }

        if (tAvail >= ptDmaData->tPeriodSize)
        {
            break;
        }

        CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
        eRet = CamOsTsemTimedDown(&ptRuntimeData->tSleep, nWaitTime);
        CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);

        switch (ptRuntimeData->nStatus)
        {
            case PCM_STATUS_SETUP:
            case PCM_STATUS_OPEN:
                err = -EBADFD;
                goto endloop;
            case PCM_STATUS_XRUN:
                err = -EPIPE;
                goto endloop;
            case PCM_STATUS_PAUSED:
                continue;
            default:
                break;
        }

        if (eRet != CAM_OS_OK)
        {
            err = -EIO;
            break;
        }
    }

endloop:
    *ptAvail = tAvail;
    return err;
}

static s32 _AudDmaWrCopyI16(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    u8           *pHwbufPtr = (u8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    u8           *pBufPtr   = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    memcpy(pBufPtr, pHwbufPtr, _FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static s32 _AudDmaWrCopyI32(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    u8           *pHwbufPtr = (u8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    u8           *pBufPtr   = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    memcpy(pBufPtr, pHwbufPtr, _FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static s32 _AudDmaWrCopyN16(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    u16           nChannels = g_aDmaParam[ptDmaData->nChnId].nChannels;
    u32           i;
    s16          *pnInSample, *pnOutSample;
    u32           nInterval = nBufSize / nChannels;

    pnInSample = (s16 *)((u8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        for (i = 0; i < nChannels; i++)
        {
            pnOutSample  = (s16 *)(pBuf + nInterval * i + nPos * sizeof(s16));
            *pnOutSample = pnInSample[i];
        }
        pnInSample += nChannels;
        nPos++;
        tFrames--;
    }

    return 0;
}

static inline s32 _AudDmaWrCopyN32(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    u16           nChannels = g_aDmaParam[ptDmaData->nChnId].nChannels;
    u32           nInterval = nBufSize / nChannels;
    s32          *pnDmaSample;
    s32          *pnBufSample;
    u32           i;

    pnDmaSample = (s32 *)((u8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        for (i = 0; i < nChannels; i++)
        {
            pnBufSample = (s32 *)(pBuf + nInterval * i + nPos * sizeof(s32));
            *pnBufSample = pnDmaSample[i];
        }
        pnDmaSample += nChannels;
        nPos++;
        tFrames--;
    }

    return 0;
}

static s32 _AudDmaRdCopyI16(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    s16          *pnInSample;
    s16          *pnOutSample;

    pnOutSample = (s16 *)((u8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));
    pnInSample  = (s16 *)(pBuf + _FramesToBytes(ptRuntimeData, nPos));

    memcpy(pnOutSample, pnInSample, _FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static s32 _AudDmaRdCopyI32(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    u8           *pHwbufPtr = (u8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    u8           *pBufPtr   = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    memcpy(pHwbufPtr, pBufPtr, _FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static s32 _AudDmaRdCopyN16(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    u16           nChannels = g_aDmaParam[ptDmaData->nChnId].nChannels;
    s16          *pnInSample;
    s16          *pnOutSample;
    u32           nInterval = nBufSize / nChannels;
    u32           i;
    s32           nSampleValue;

    pnOutSample = (s16 *)((u8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        for (i = 0; i < nChannels; i++)
        {
            pnInSample     = (s16 *)(pBuf + nInterval * i + nPos * sizeof(s16));
            nSampleValue   = *pnInSample;
            pnOutSample[i] = (s16)nSampleValue;
        }
        pnOutSample += nChannels;
        nPos++;
        tFrames--;
    }

    return 0;
}

static s32 _AudDmaRdCopyN32(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    u16           nChannels = g_aDmaParam[ptDmaData->nChnId].nChannels;
    u32           nInterval = nBufSize / nChannels;
    s32          *pnDmaSample;
    s32          *pnBufSample;
    u32           i;

    pnDmaSample = (s32 *)((u8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        for (i = 0; i < nChannels; i++)
        {
            pnBufSample = (s32 *)(pBuf + nInterval * i + nPos * sizeof(s32));
            pnDmaSample[i] = *pnBufSample;
        }
        pnDmaSample += nChannels;
        nPos++;
        tFrames--;
    }

    return 0;
}

static s32 _AudDmaKernelCopy(struct PcmRuntimeData_s *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    u32           nLevelCount;
    u32           nTrigCount;
    u32           nOldState = ptRuntimeData->nState;

    if (ptRuntimeData->eStream == E_PCM_STREAM_PLAYBACK)
    {
        ptRuntimeData->copy(ptRuntimeData, nHwoff, pBuf, nBufSize, nPos, tFrames);

        CamOsSpinLockIrqSave(&ptDmaData->tLock);
        if (nOldState != DMA_EMPTY && ptRuntimeData->nState == DMA_EMPTY)
        {
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            return 0;
        }

        CamOsMiuPipeFlush();
        nLevelCount = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
        nTrigCount  = HalAudDmaTrigLevelCnt(ptDmaData->nChnId, _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount);

        if (ptRuntimeData->nState == DMA_EMPTY || ptRuntimeData->nState == DMA_INIT)
        {
            HalAudDmaClearInt(ptDmaData->nChnId);
            ptRuntimeData->nState = DMA_NORMAL;
        }

        if (nLevelCount + nTrigCount >= ptDmaData->nBufBytes - _HwFramesToBytes(ptRuntimeData, ptDmaData->tPeriodSize))
        {
            if (ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
            {
                ptRuntimeData->nState = DMA_NORMAL;
                HalAudDmaIntEnable(ptDmaData->nChnId, TRUE, FALSE);
            }
        }

        ptRuntimeData->nRemainCount = _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount - nTrigCount;
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    }
    else if (ptRuntimeData->eStream == E_PCM_STREAM_CAPTURE)
    {
        ptRuntimeData->copy(ptRuntimeData, nHwoff, pBuf, nBufSize, nPos, tFrames);

        CamOsSpinLockIrqSave(&ptDmaData->tLock);
        if (nOldState != DMA_OVERRUN && ptRuntimeData->nState == DMA_OVERRUN)
        {
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            return 0;
        }

        nLevelCount = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
        nTrigCount  = HalAudDmaTrigLevelCnt(ptDmaData->nChnId, _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount);

        if (ptRuntimeData->nState == DMA_OVERRUN || ptRuntimeData->nState == DMA_INIT)
        {
            HalAudDmaClearInt(ptDmaData->nChnId);
            ptRuntimeData->nState = DMA_NORMAL;
        }

        if (nLevelCount - nTrigCount < _HwFramesToBytes(ptRuntimeData, ptDmaData->tPeriodSize))
        {
            if (g_aRuntimeData[ptDmaData->nChnId].nStatus == PCM_STATUS_RUNNING)
            {
                ptRuntimeData->nState = DMA_NORMAL;
                HalAudDmaIntEnable(ptDmaData->nChnId, TRUE, FALSE);
            }
        }

        ptRuntimeData->nRemainCount = _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount - nTrigCount;
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    }

    return 0;
}

static inline int _DrvAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate)
{
    int ret;

    if (eAioDma >= E_CHIP_AIO_DMA_TOTAL)
    {
        return -1;
    }

    ret = HalAudDmaSetRate(eAioDma, eRate);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static inline int _DrvAudDmaStartChannel(CHIP_AIO_DMA_e eAioDma)
{
    int ret;

    ret = HalAudDmaClearInt(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudDmaEnable(eAioDma, TRUE);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static int _DrvAudDmaStopChannel(CHIP_AIO_DMA_e eAioDma)
{
    int ret;

    ret = HalAudDmaEnable(eAioDma, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int DrvAudInit(void)
{
    int ret;
    u16 i;

    ret = HalAudApiDtsInit();
    if (ret != 0)
    {
        return -1;
    }

    ret = DrvAudApiIrqInit();
    if (ret != 0)
    {
        return -1;
    }

    DrvAudApiIrqSetDmaStopCb(_DrvAudDmaStopChannel);
    HalBachSysSetBankBaseAddr(DrvAudApiIoAddress(0x1f000000));
    HalAudMainInit();

    for (i = 0; i < E_CHIP_AIO_DMA_TOTAL; i++)
    {
        memset(&g_aRuntimeData[i], 0, sizeof(PcmRuntimeData_t));
        g_aRuntimeData[i].nStatus = PCM_STATUS_INIT;
        CamOsSpinInit(&g_aRuntimeData[i].tPcmLock);
        CamOsTsemInit(&g_aRuntimeData[i].tSleep, 0);

        if (i < E_CHIP_AIO_DMA_AO_START)
        {
            g_aRuntimeData[i].eStream = E_PCM_STREAM_CAPTURE;
        }
        else
        {
            g_aRuntimeData[i].eStream = E_PCM_STREAM_PLAYBACK;
        }

        ret = HalAudDmaIntEnable(i, FALSE, FALSE);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

int DrvAudDeInit(void)
{
    int ret = 0;
    u16 i;

    for (i = 0; i < E_CHIP_AIO_DMA_TOTAL; i++)
    {
        ret |= CamOsSpinDeinit(&g_aRuntimeData[i].tPcmLock);
    }

    ret |= HalAudMainDeInit();
    ret |= DrvAudApiIrqDeInit();
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int DrvAudConfigI2s(CHIP_AIO_I2S_e eAioI2s, AudI2sCfg_t *ptI2sCfg)
{
    int ret = 0;

    ret |= HalAudI2sSetWireMode(eAioI2s, ptI2sCfg->eWireMode);
    ret |= HalAudI2sSetFmt(eAioI2s, ptI2sCfg->eFormat);
    ret |= HalAudI2sSetTdmMode(eAioI2s, ptI2sCfg->enI2sMode);
    ret |= HalAudI2sSetMsMode(eAioI2s, ptI2sCfg->eMsMode);
    ret |= HalAudI2sSetWidth(eAioI2s, ptI2sCfg->enI2sWidth);
    ret |= HalAudI2sSetChannel(eAioI2s, ptI2sCfg->nChannelNum);
    ret |= HalAudI2sSetMck(eAioI2s, ptI2sCfg->eMck);
    ret |= HalAudI2sSetTdmDetails(eAioI2s);
    ret |= HalAudI2sSetClkRef(eAioI2s, E_AUD_I2S_CLK_REF_I2S_TDM_RX);
    ret |= HalAudI2sSetRate(eAioI2s, ptI2sCfg->eRate);

    g_bI2sMaster[eAioI2s] = (ptI2sCfg->eMsMode == E_AUD_I2S_MSMODE_MASTER) ? TRUE : FALSE;

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int DrvAudEnableI2s(CHIP_AIO_I2S_e eAioI2s, BOOL bEn)
{
    int ret;

    if (eAioI2s >= E_CHIP_AIO_I2S_TOTAL)
    {
        return -1;
    }

    ret = HalAudI2sEnableMck(eAioI2s, bEn);
    if (ret != 0)
    {
        return -1;
    }

    if (g_bI2sMaster[eAioI2s] == TRUE)
    {
        ret = HalAudI2sEnableBck(eAioI2s, bEn);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

int DrvAudSetAiPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh)
{
    return HalAudSetAiPath(eAioDma, nDmaCh, eAiCh);
}

int DrvAudSetAoPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh)
{
    return HalAudSetAoPath(eAioDma, nDmaCh, eAoCh);
}

int DrvAudDetachAo(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch)
{
    return HalAudAoDetach(eAioDma, aoch);
}

int DrvAudMonoEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEn, BOOL bMonoCopyEn)
{
    return HalAudDmaMonoEnable(eAioDma, bEn, bMonoCopyEn);
}

void DrvAudDirectDmaRateSet(int nSampleRate)
{
    HalAudDirectDmaRateSet(nSampleRate);
}

void DrvAudDirectDmaIsOnlyEvenCh(CHIP_AIO_DMA_e eAioDma, BOOL bIsOnlyEvenCh)
{
    g_aDmaParam[eAioDma].bIsOnlyEvenCh = bIsOnlyEvenCh;
}

int DrvAudEnableAtop(CHIP_AIO_ATOP_e eAtop, BOOL bEn)
{
    int ret;

    if (eAtop >= E_CHIP_AIO_ATOP_TOTAL)
    {
        return -1;
    }

    if (bEn)
    {
        ret = HalAudAtopOpen(eAtop);
    }
    else
    {
        ret = HalAudAtopClose(eAtop);
    }

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int DrvAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach)
{
    return HalAudAiSetClkRefAndMch(aiAttach);
}

int DrvAudAoSetClkRef(AO_ATTACH_t *aoAttach)
{
    return HalAudAoSetClkRef(aoAttach);
}

int DrvAudAoSetClkUnRef(AO_ATTACH_t *aoAttach)
{
    return HalAudAoSetClkUnRef(aoAttach);
}

int DrvAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, BOOL bIsOnlyEvenCh, AudAoChMode_e enChMode)
{
    return HalAudAoSetChannelMode(eAioDma, bIsOnlyEvenCh, enChMode);
}

int DrvAudConfigSrcInputClock(u32 nRate)
{
    AudRate_e eSampleRate;

    switch (nRate)
    {
        case 8000:
            eSampleRate = E_AUD_RATE_8K;
            break;
        case 11000:
            eSampleRate = E_AUD_RATE_11K;
            break;
        case 12000:
            eSampleRate = E_AUD_RATE_12K;
            break;
        case 16000:
            eSampleRate = E_AUD_RATE_16K;
            break;
        case 22000:
            eSampleRate = E_AUD_RATE_22K;
            break;
        case 24000:
            eSampleRate = E_AUD_RATE_24K;
            break;
        case 32000:
            eSampleRate = E_AUD_RATE_32K;
            break;
        case 44000:
            eSampleRate = E_AUD_RATE_44K;
            break;
        case 48000:
            eSampleRate = E_AUD_RATE_48K;
            break;
        default:
            return -1;
    }

    return HalAudConfigSrcInputClock(eSampleRate);
}

int DrvAudConfigDmaParam(CHIP_AIO_DMA_e eAioDma, DmaParam_t *ptParam)
{
    int ret;
    u32 nPeriodSize, nBufferSize;

    switch (g_aRuntimeData[eAioDma].nStatus)
    {
        case PCM_STATUS_INIT:
        case PCM_STATUS_SETUP:
            break;
        default:
            return -1;
    }

    nPeriodSize = ptParam->nPeriodSize;
    nBufferSize = ptParam->nBufferSize;

    if (nPeriodSize >= nBufferSize)
    {
        return -1;
    }

    if (eAioDma < E_CHIP_AIO_DMA_AO_START && nPeriodSize != 0)
    {
        nPeriodSize += 64;
    }

    ret = HalAudDmaSetPhyAddr(eAioDma, ptParam->nPhysDmaAddr, nBufferSize);
    if (ret != 0)
    {
        return -1;
    }

    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        ret = HalAudDmaAiSetThreshold(eAioDma, nPeriodSize);
    }
    else
    {
        ret = HalAudDmaAoSetThreshold(eAioDma, nBufferSize - nPeriodSize);
    }
    if (ret != 0)
    {
        return -1;
    }

    g_aRuntimeData[eAioDma].bEnableIrq = TRUE;
    memcpy(&g_aDmaParam[eAioDma], ptParam, sizeof(DmaParam_t));
    g_aRuntimeData[eAioDma].nFrameBits   = ptParam->nChannels * ptParam->nBitWidth;
    g_aRuntimeData[eAioDma].nHwFrameBits = ptParam->nChannels * ptParam->nBitWidth;
    g_aRuntimeData[eAioDma].nStatus      = PCM_STATUS_SETUP;
    return 0;
}

u32 DrvAudGetDmaSampleRate(CHIP_AIO_DMA_e eAioDma)
{
    return g_aDmaParam[eAioDma].nSampleRate;
}

int DrvAudOpenDma(CHIP_AIO_DMA_e eAioDma)
{
    int           ret;
    PcmDmaData_t *ptPcmData;
    u8            szName[20];
    AudRate_e     eSampleRate;

    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_SETUP)
    {
        return -1;
    }

    ptPcmData = (PcmDmaData_t *)CamOsMemCalloc(1, sizeof(PcmDmaData_t));
    if (ptPcmData == NULL)
    {
        return -1;
    }

    CamOsSnprintf((char *)szName, sizeof(szName), "aio_dma%d", (s16)eAioDma);
    memcpy(ptPcmData->szName, szName, strlen((char *)szName));
    ptPcmData->nChnId      = eAioDma;
    ptPcmData->pDmaArea    = g_aDmaParam[eAioDma].pDmaBuf;
    ptPcmData->tDmaAddr    = g_aDmaParam[eAioDma].nPhysDmaAddr;
    ptPcmData->nBufBytes   = g_aDmaParam[eAioDma].nBufferSize;
    ptPcmData->tBufSize    = _BytesToHwFrames(&g_aRuntimeData[eAioDma], g_aDmaParam[eAioDma].nBufferSize);
    ptPcmData->tPeriodSize = _BytesToHwFrames(&g_aRuntimeData[eAioDma], g_aDmaParam[eAioDma].nPeriodSize);
    ptPcmData->tApplPtr    = 0;
    memset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);
    CamOsSpinInit(&ptPcmData->tLock);

    g_aRuntimeData[eAioDma].pPrivateData = ptPcmData;

    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        ret = DrvAudApiIrqRequest((char *)ptPcmData->szName, &g_aRuntimeData[eAioDma]);
        if (ret != 0)
        {
            goto free_mem;
        }
    }

    switch (g_aDmaParam[eAioDma].nSampleRate)
    {
        case 8000:
            eSampleRate = E_AUD_RATE_8K;
            break;
        case 11000:
            eSampleRate = E_AUD_RATE_11K;
            break;
        case 12000:
            eSampleRate = E_AUD_RATE_12K;
            break;
        case 16000:
            eSampleRate = E_AUD_RATE_16K;
            break;
        case 22000:
            eSampleRate = E_AUD_RATE_22K;
            break;
        case 24000:
            eSampleRate = E_AUD_RATE_24K;
            break;
        case 32000:
            eSampleRate = E_AUD_RATE_32K;
            break;
        case 44000:
            eSampleRate = E_AUD_RATE_44K;
            break;
        case 48000:
        case 96000:
        case 192000:
            eSampleRate = E_AUD_RATE_48K;
            break;
        default:
            goto free_irq;
    }

    ret = _DrvAudDmaSetRate(eAioDma, eSampleRate);
    if (ret != 0)
    {
        goto free_irq;
    }

    if (g_aDmaParam[eAioDma].nBitWidth == 16)
    {
        if (g_aDmaParam[eAioDma].nInterleaved)
        {
            if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
                g_aRuntimeData[eAioDma].copy = _AudDmaRdCopyI16;
            else
                g_aRuntimeData[eAioDma].copy = _AudDmaWrCopyI16;
        }
        else
        {
            if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
                g_aRuntimeData[eAioDma].copy = _AudDmaRdCopyN16;
            else
                g_aRuntimeData[eAioDma].copy = _AudDmaWrCopyN16;
        }
    }
    else
    {
        if (g_aDmaParam[eAioDma].nInterleaved)
        {
            if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
                g_aRuntimeData[eAioDma].copy = _AudDmaRdCopyI32;
            else
                g_aRuntimeData[eAioDma].copy = _AudDmaWrCopyI32;
        }
        else
        {
            if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
                g_aRuntimeData[eAioDma].copy = _AudDmaRdCopyN32;
            else
                g_aRuntimeData[eAioDma].copy = _AudDmaWrCopyN32;
        }
    }

    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_OPEN;
    return 0;

free_irq:
    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        DrvAudApiIrqFree(&g_aRuntimeData[eAioDma]);
    }
free_mem:
    g_aRuntimeData[eAioDma].pPrivateData = NULL;
    CamOsSpinDeinit(&ptPcmData->tLock);
    CamOsMemRelease(ptPcmData);
    return -1;
}

int DrvAudPrepareDma(CHIP_AIO_DMA_e eAioDma)
{
    int           ret;
    PcmDmaData_t *ptPcmData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_OPEN && g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_XRUN)
    {
        return -1;
    }

    ret = HalAudDmaReset(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudDmaIntEnable(eAioDma, FALSE, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    ptPcmData->tApplPtr = 0;
    memset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);
    g_aRuntimeData[eAioDma].nRemainCount = 0;
    g_aRuntimeData[eAioDma].nState       = DMA_INIT;
    g_aRuntimeData[eAioDma].nStatus      = PCM_STATUS_PREPARED;
    return 0;
}

int DrvAudStartDma(CHIP_AIO_DMA_e eAioDma)
{
    int ret;

    if (eAioDma == E_CHIP_AIO_DMA_AI_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_RUNNING;
        return 0;
    }

    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_PREPARED)
    {
        return -1;
    }

    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        CamOsMiuPipeFlush();
    }

    ret = _DrvAudDmaStartChannel(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_RUNNING;

    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        ret = HalAudDmaIntEnable(eAioDma, TRUE, FALSE);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

int DrvAudStopDma(CHIP_AIO_DMA_e eAioDma)
{
    int ret;

    if (eAioDma == E_CHIP_AIO_DMA_AI_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_OPEN;
        return 0;
    }

    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        ret = HalAudDmaIntEnable(eAioDma, FALSE, FALSE);
        if (ret != 0)
        {
            return -1;
        }
    }

    ret = _DrvAudDmaStopChannel(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_OPEN;
    return 0;
}

int DrvAudPauseDma(CHIP_AIO_DMA_e eAioDma)
{
    int           ret;
    int           status;
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);

    status = g_aRuntimeData[eAioDma].nStatus;
    if (!(status & (PCM_STATUS_RUNNING | PCM_STATUS_XRUN | PCM_STATUS_PAUSED)))
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return -1;
    }

    ret = HalAudDmaPause(eAioDma);
    if (ret != 0)
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return -1;
    }

    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_PAUSED;
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    return 0;
}

int DrvAudResumeDma(CHIP_AIO_DMA_e eAioDma)
{
    int           ret;
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);

    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_PAUSED)
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return -1;
    }

    ret = HalAudDmaResume(eAioDma);
    if (ret != 0)
    {
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        return -1;
    }

    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_RUNNING;
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    return 0;
}

int DrvAudCloseDma(CHIP_AIO_DMA_e eAioDma)
{
    int           ret = 0;
    PcmDmaData_t *ptPcmData;

    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        DrvAudApiIrqFree(&g_aRuntimeData[eAioDma]);
    }

    ptPcmData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;
    if (ptPcmData != NULL)
    {
        ret = CamOsSpinDeinit(&ptPcmData->tLock);
        CamOsMemRelease(g_aRuntimeData[eAioDma].pPrivateData);
        g_aRuntimeData[eAioDma].pPrivateData = NULL;
    }

    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_INIT;
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

BOOL DrvAudIsXrun(CHIP_AIO_DMA_e eAioDma)
{
    return (g_aRuntimeData[eAioDma].nStatus == PCM_STATUS_XRUN) ? TRUE : FALSE;
}

s32 DrvAudWritePcm(CHIP_AIO_DMA_e eAioDma, void *pWrBuffer, u32 nSize)
{
    PcmDmaData_t *ptDmaData;
    s32           nErr = 0;
    PcmFrames_t   tAvail;
    PcmFrames_t   tFreeSize;
    PcmFrames_t   tWorkSize;
    PcmFrames_t   tOffset = 0;
    PcmFrames_t   tApplptr;
    PcmFrames_t   tBufSize;

    if (nSize == 0)
    {
        return 0;
    }

    ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;
    tFreeSize = 0;

    CamOsSpinLockIrqSave(&g_aRuntimeData[eAioDma].tPcmLock);

    switch (g_aRuntimeData[eAioDma].nStatus)
    {
        case PCM_STATUS_PREPARED:
        case PCM_STATUS_RUNNING:
        case PCM_STATUS_PAUSED:
            break;
        case PCM_STATUS_XRUN:
            nErr = -EPIPE;
            goto end;
        default:
            nErr = -EBADFD;
            goto end;
    }

    tFreeSize = _BytesToFrames(&g_aRuntimeData[eAioDma], nSize);
    tAvail    = _AudPcmPlaybackAvail(ptDmaData);

    while (tFreeSize > 0)
    {
        if (tAvail == 0)
        {
            nErr = _WaitForAvail(&g_aRuntimeData[eAioDma], &tAvail);
            if (nErr < 0)
            {
                goto end;
            }
        }

        tBufSize  = ptDmaData->tBufSize;
        tApplptr  = ptDmaData->tApplPtr % tBufSize;
        tWorkSize = tBufSize - tApplptr;
        tWorkSize = (tWorkSize < tAvail) ? tWorkSize : tAvail;
        tWorkSize = (tWorkSize < tFreeSize) ? tWorkSize : tFreeSize;
        if (tWorkSize == 0)
        {
            nErr = -EINVAL;
            goto end;
        }

        CamOsSpinUnlockIrqRestore(&g_aRuntimeData[eAioDma].tPcmLock);
        nErr = _AudDmaKernelCopy(&g_aRuntimeData[eAioDma], tApplptr, (u8 *)pWrBuffer, nSize, tOffset, tWorkSize);
        CamOsSpinLockIrqSave(&g_aRuntimeData[eAioDma].tPcmLock);
        if (nErr < 0)
        {
            goto end;
        }

        if (g_aRuntimeData[eAioDma].nStatus == PCM_STATUS_XRUN)
        {
            nErr = -EPIPE;
            goto end;
        }

        tOffset += tWorkSize;
        tFreeSize -= tWorkSize;
        tApplptr += tWorkSize;
        if (tApplptr >= ptDmaData->tBufSize)
        {
            tApplptr -= ptDmaData->tBufSize;
        }
        ptDmaData->tApplPtr = tApplptr;
        tAvail -= tWorkSize;
    }

end:
    CamOsSpinUnlockIrqRestore(&g_aRuntimeData[eAioDma].tPcmLock);
    return (nErr < 0) ? nErr : (s32)_FramesToBytes(&g_aRuntimeData[eAioDma], tOffset);
}

s32 DrvAudReadPcm(CHIP_AIO_DMA_e eAioDma, void *pRdBuffer, u32 nSize)
{
    PcmDmaData_t *ptDmaData;
    s32           nErr = 0;
    PcmFrames_t   tAvail;
    PcmFrames_t   tFreeSize;
    PcmFrames_t   tWorkSize;
    PcmFrames_t   tOffset = 0;
    PcmFrames_t   tApplptr;
    PcmFrames_t   tBufSize;

    if (nSize == 0)
    {
        return 0;
    }

    ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;
    tFreeSize = 0;

    CamOsSpinLockIrqSave(&g_aRuntimeData[eAioDma].tPcmLock);

    switch (g_aRuntimeData[eAioDma].nStatus)
    {
        case PCM_STATUS_PREPARED:
        case PCM_STATUS_RUNNING:
        case PCM_STATUS_PAUSED:
            break;
        case PCM_STATUS_XRUN:
            nErr = -EPIPE;
            goto end;
        default:
            nErr = -EBADFD;
            goto end;
    }

    tFreeSize = _BytesToFrames(&g_aRuntimeData[eAioDma], nSize);
    tAvail    = _AudPcmCaptureAvail(ptDmaData);

    while (tFreeSize > 0)
    {
        if (tAvail == 0)
        {
            nErr = _WaitForAvail(&g_aRuntimeData[eAioDma], &tAvail);
            if (nErr < 0)
            {
                goto end;
            }
        }

        tBufSize  = ptDmaData->tBufSize;
        tApplptr  = ptDmaData->tApplPtr % tBufSize;
        tWorkSize = tBufSize - tApplptr;
        tWorkSize = (tWorkSize < tAvail) ? tWorkSize : tAvail;
        tWorkSize = (tWorkSize < tFreeSize) ? tWorkSize : tFreeSize;
        if (tWorkSize == 0)
        {
            nErr = -EINVAL;
            goto end;
        }

        CamOsSpinUnlockIrqRestore(&g_aRuntimeData[eAioDma].tPcmLock);
        nErr = _AudDmaKernelCopy(&g_aRuntimeData[eAioDma], tApplptr, (u8 *)pRdBuffer, nSize, tOffset, tWorkSize);
        CamOsSpinLockIrqSave(&g_aRuntimeData[eAioDma].tPcmLock);
        if (nErr < 0)
        {
            goto end;
        }

        if (g_aRuntimeData[eAioDma].nStatus == PCM_STATUS_XRUN)
        {
            nErr = -EPIPE;
            goto end;
        }

        tOffset += tWorkSize;
        tFreeSize -= tWorkSize;
        tApplptr += tWorkSize;
        if (tApplptr >= ptDmaData->tBufSize)
        {
            tApplptr -= ptDmaData->tBufSize;
        }
        ptDmaData->tApplPtr = tApplptr;
        tAvail -= tWorkSize;
    }

end:
    CamOsSpinUnlockIrqRestore(&g_aRuntimeData[eAioDma].tPcmLock);
    return (nErr < 0) ? nErr : (s32)_FramesToBytes(&g_aRuntimeData[eAioDma], tOffset);
}

int DrvAudConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, u32 nSampleRate)
{
    return HalAudConfigDigMicSampleRate(eChipDmic, nSampleRate);
}

int DrvAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum)
{
    return HalAudConfigDigMicChNum(eChipDmic, nChNum);
}

int DrvAudDigMicEnable(CHIP_AI_DMIC_e eDmic, BOOL bEn)
{
    return HalAudDigMicEnable(eDmic, bEn);
}

int DrvAudGetBufCurrDataLen(CHIP_AIO_DMA_e eAioDma, u32 *len)
{
    u32           nCurDmaLevelCount;
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);

    *len = nCurDmaLevelCount;
    return 0;
}

int DrvAudConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam)
{
    return HalAudConfigSrcParam(eAiCh, ptSrcParam);
}

int DrvAudAiIfSetGain(AI_CH_e eAiCh, S16 s16Gain)
{
    return HalAudAiSetGain(eAiCh, s16Gain);
}

int DrvAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, S16 s16Gain)
{
    return HalAudAiSetDpgaGain(eAioDma, nDmaCh, eAiCh, s16Gain);
}

int DrvAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, S16 s16Gain, U8 nFading)
{
    return HalAudAoSetDpgaGain(eAioDma, nDmaCh, eAoCh, s16Gain, nFading);
}

int DrvAudAiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, BOOL bEn)
{
    return HalAudAiSetDpgaMute(eAioDma, nDmaCh, eAiCh, bEn);
}

int DrvAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, BOOL bEn, U8 nFading)
{
    return HalAudAoSetDpgaMute(eAioDma, nDmaCh, eAoCh, bEn, nFading);
}

int DrvAudAoIfMultiAttachAction(AO_CH_e eAoCh, U8 nAttachCount)
{
    return HalAudAoIfMultiAttachAction(eAoCh, nAttachCount);
}

int DrvAudAiSetIfSampleRate(MHAL_AI_IF_e eAiIf, u32 nSampleRate)
{
    return HalAudAiSetIfSampleRate(eAiIf, nSampleRate);
}

int DrvAudAoSetIfSampleRate(MHAL_AO_IF_e eAoIf, u32 nSampleRate)
{
    return HalAudAoSetIfSampleRate(eAoIf, nSampleRate);
}

int DrvAudAoSetChannelModeDynamic(CHIP_AIO_DMA_e enAoDma, AudAoChMode_e enChMode)
{
    return HalAudAoSetChannelMode(enAoDma, g_aDmaParam[enAoDma].bIsOnlyEvenCh, enChMode);
}

int DrvAudGetImiWaddrStart(CHIP_AIO_DMA_e eAioDma, u32 *nAddr)
{
    return HalAudDmaImiWaddrStart(eAioDma, nAddr);
}

int DrvAudGetImiWaddrEnd(CHIP_AIO_DMA_e eAioDma, u32 *nAddr)
{
    return HalAudDmaImiWaddrEnd(eAioDma, nAddr);
}

int DrvAudDmaImiEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEn)
{
    return HalAudDmaEnable(eAioDma, bEn);
}

int DrvAudDmaImiInit(U64 nBufAddrOffset, U32 nBufSize)
{
    return HalAudDmaImiInit(nBufAddrOffset, nBufSize);
}

