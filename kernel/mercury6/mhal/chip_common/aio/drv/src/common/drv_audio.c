#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_audio_common.h"
#include "../../../hal/common/hal_audio_config.h"
#include "../../../hal/mercury6/pub/hal_audio_types.h"
#include "../../inc/drv_audio.h"
#include "../../inc/drv_audio_pri.h"
#include "../../inc/drv_audio_api.h"
#include "../../../hal/common/hal_audio_api.h"
#include "../../../hal/mercury6/pub/hal_audio_reg.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define AUD_DBG_LEVEL_ERROR 1
#define AUD_DBG_LEVEL_TRACE 3
#define AUD_DBG_LEVEL       AUD_DBG_LEVEL_ERROR

#define AUD_PRINTF(level, fmt, args...)       \
    do                                        \
    {                                         \
        if ((level) <= AUD_DBG_LEVEL)         \
            CamOsPrintf(fmt, ##args);         \
    } while (0)

#define ERRMSG(fmt, args...) CamOsPrintf("[AUDIO ERROR]" fmt, ##args)

#define PCM_STATUS_INIT     0x01
#define PCM_STATUS_SETUP    0x02
#define PCM_STATUS_OPEN     0x04
#define PCM_STATUS_PREPARED 0x08
#define PCM_STATUS_RUNNING  0x10
#define PCM_STATUS_XRUN     0x20
#define PCM_STATUS_PAUSED   0x40

#define DMA_EMPTY    0
#define DMA_UNDERRUN 1
#define DMA_FULL     2
#define DMA_OVERRUN  3
#define DMA_NORMAL   4
#define DMA_INIT     5

static inline PcmFrames_t _BytesToFrames(PcmRuntimeData_t *pRtd, u32 size);
static inline PcmFrames_t _BytesToHwFrames(PcmRuntimeData_t *pRtd, u32 size);
static inline u32 _FramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size);
static inline u32 _HwFramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size);
static inline PcmFrames_t _AudPcmPlaybackAvail(PcmDmaData_t *pDmaData);
static inline PcmFrames_t _AudPcmCaptureAvail(PcmDmaData_t *pDmaData);
static inline PcmFrames_t _AudPcmCaptureRawAvail(PcmDmaData_t *pDmaData);
static inline BOOL _AudDmaInitChannel(AudDmaChn_e eDmaChannel, u8 *pDmaBuf, u32 nPhysDmaAddr, u32 nBufferSize, u32 nChannels, AudBitWidth_e eBitWidth, u32 nPeriodSize);
static inline BOOL _AudDmaSetRate(AudDmaChn_e eDma, AudRate_e eRate);
static inline BOOL _AudDmaStartChannel(AudDmaChn_e eDmaChannel);
static inline BOOL _AudDmaStopChannel(AudDmaChn_e eDmaChannel);
static BOOL _AudDmaStopChannelIrq(AudDmaChn_e eDmaChannel);
static int _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail);
s32 _AudDmaWrCopyI16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaWrCopyI32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaWrCopyN16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
inline s32 _AudDmaWrCopyN32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaRdCopyI16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaRdCopyI32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaRdCopyN16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaRdCopyN32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaKernelCopy(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static BOOL _DrvAudAoAmpEnable(BOOL bEnable, S8 s8Ch);
void DrvAudInit(void);
void DrvAudDeInit(void);
BOOL DrvAudConfigI2s(AudI2sIf_e eI2sIf, AudI2sCfg_t *ptI2sCfg);
BOOL DrvAudEnableI2s(AudI2sIf_e eI2sIf, BOOL bEnable);
BOOL DrvAudSetMux(AudMux_e eMux, u8 nChoice);
BOOL DrvAudMonoEnable(AudDmaChn_e eDmaChannel, BOOL bEnable);
BOOL DrvAudEnableAtop(AudAtopPath_e eAtop, BOOL bEnable);
BOOL DrvAudConfigDmaParam(AudDmaChn_e eDmaChannel, DmaParam_t *ptParam);
BOOL DrvAudOpenDma(AudDmaChn_e eDmaChannel);
BOOL DrvAudPrepareDma(AudDmaChn_e eDmaChannel);
BOOL DrvAudStartDma(AudDmaChn_e eDmaChannel);
BOOL DrvAudStopDma(AudDmaChn_e eDmaChannel);
BOOL DrvAudPauseDma(AudDmaChn_e eDmaChannel);
BOOL DrvAudResumeDma(AudDmaChn_e eDmaChannel);
BOOL DrvAudCloseDma(AudDmaChn_e eDmaChannel);
BOOL DrvAudIsXrun(AudDmaChn_e eDmaChannel);
s32 DrvAudWritePcm(AudDmaChn_e eDmaChannel, void *pWrBuffer, u32 nSize, BOOL bBlock);
s32 DrvAudReadPcm(AudDmaChn_e eDmaChannel, void *pRdBuffer, u32 nSize, BOOL bBlock, u64 *puAiPts);
BOOL DrvAudSetAdcGain(AudAdcSel_e eAdc, U16 nSel, S8 s8Ch);
BOOL DrvAudSetMicAmpGain(AudAdcSel_e eAdc, U16 nSel, S8 s8Ch);
BOOL DrvAudAdcSetMux(AudAdcSel_e eAdcSel);
BOOL DrvAudDpgaSetGain(AudDpga_e eDpga, S8 s8Gain, S8 s8Ch);
BOOL DrvAudDpgaSetGainFading(AudDpga_e eDpga, U8 nFading, S8 s8Ch);
BOOL DrvAudConfigDigMicParam(DigMicParam_t *ptDigMicParam);
BOOL DrvAudDigMicEnable(BOOL bEn);
BOOL DrvAudSetDigMicGain(S8 s8Gain, S8 s8Ch);
BOOL DrvAudGetBufCurrDataLen(AudDmaChn_e eDmaChannel, u32 *len);
BOOL DrvAudConfigAecParam(AecParam_t *ptAecParam);
BOOL DrvAudGetStartPts(AudDmaChn_e eDmaChannel, u64 *pnPts);
BOOL DrvAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain);
BOOL DrvAudEnableHdmi(BOOL bEnable);
BOOL DrvAudEnableAmp(BOOL bEnable, S8 s8Ch);

#define AUD_DMA_LEVEL_NEGATIVE 0x80000

PcmRuntimeData_t _gaRuntimeData[AUD_DMA_NUM];

DmaParam_t _gaDmaParam[AUD_DMA_NUM];

static BOOL _gbI2sMaster[AUD_I2S_IF_NUM];

int nMchExt[AUD_DMA_NUM];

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

static inline u32 _AudDmaLimitLevel(PcmDmaData_t *pDmaData, u32 nLevel)
{
    if (nLevel <= pDmaData->nBufBytes)
    {
        return nLevel;
    }

    return (nLevel >= AUD_DMA_LEVEL_NEGATIVE) ? 0 : pDmaData->nBufBytes;
}

static inline u32 _AudDmaGetLevel(PcmDmaData_t *pDmaData)
{
    PcmRuntimeData_t *pRtd = &_gaRuntimeData[pDmaData->nChnId];

    if (pRtd->eStream == PCM_STREAM_PLAYBACK && (pRtd->nState == DMA_INIT || pRtd->nState == DMA_EMPTY))
    {
        return 0;
    }

    return _AudDmaLimitLevel(pDmaData, HalAudDmaGetLevelCnt(pDmaData->nChnId));
}

static inline PcmFrames_t _AudPcmPlaybackAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    u32 nUsed;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nUsed = _AudDmaGetLevel(pDmaData) + _gaRuntimeData[pDmaData->nChnId].nRemainCount;
    nUsed = min(nUsed, pDmaData->nBufBytes);

    tAvail = pDmaData->tBufSize - _BytesToHwFrames(&_gaRuntimeData[pDmaData->nChnId], nUsed);

    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);

    return tAvail;
}

static inline PcmFrames_t _AudPcmCaptureAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    u32 nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = _AudDmaGetLevel(pDmaData);
    nCurDmaLevelCount -= min(nCurDmaLevelCount, _gaRuntimeData[pDmaData->nChnId].nRemainCount);

    tAvail = _BytesToHwFrames(&_gaRuntimeData[pDmaData->nChnId], nCurDmaLevelCount);

    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);

    if (_gaRuntimeData[pDmaData->nChnId].nRemainCount)
        ERRMSG("remain %u\n", _gaRuntimeData[pDmaData->nChnId].nRemainCount);

    return tAvail;
}

static inline PcmFrames_t _AudPcmCaptureRawAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    u32 nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = _AudDmaLimitLevel(pDmaData, HalAudDmaGetRawLevelCnt(pDmaData->nChnId));
    nCurDmaLevelCount -= min(nCurDmaLevelCount, _gaRuntimeData[pDmaData->nChnId].nRemainCount);
    tAvail = _BytesToHwFrames(&_gaRuntimeData[pDmaData->nChnId], nCurDmaLevelCount);
    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);

    return tAvail;
}

static inline BOOL _AudDmaInitChannel(AudDmaChn_e eDmaChannel, u8 *pDmaBuf, u32 nPhysDmaAddr, u32 nBufferSize, u32 nChannels, AudBitWidth_e eBitWidth, u32 nPeriodSize)
{
    BOOL bRet = TRUE;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= HalAudDmaSetPhyAddr(eDmaChannel, nPhysDmaAddr, nBufferSize);

    if (eDmaChannel >= AUD_DMA_NUM)
    {
        return FALSE;
    }

    if (eDmaChannel < AUD_DMA_READER1)
    {
        bRet &= HalAudDmaWrSetThreshold(eDmaChannel, nPeriodSize);
    }
    else
    {
        bRet &= HalAudDmaRdSetThreshold(eDmaChannel, nBufferSize - nPeriodSize);
    }

    _gaRuntimeData[eDmaChannel].bEnableIrq = TRUE;

    return bRet;
}

static inline BOOL _AudDmaSetRate(AudDmaChn_e eDma, AudRate_e eRate)
{
    BOOL bRet = TRUE;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (eDma >= AUD_DMA_NUM)
    {
        ERRMSG("%s chn = %d >= AUD_DMA_NUM\n", __FUNCTION__, eDma);
        return FALSE;
    }

    bRet &= HalAudDmaSetRate(eDma, eRate);

    return bRet;
}

static inline BOOL _AudDmaStartChannel(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;
    CamOsTimespec_t stTime;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (eDmaChannel < AUD_DMA_READER1)
    {
        CamOsMiuPipeFlush();
    }

    bRet &= HalAudDmaClearInt(eDmaChannel);
    bRet &= HalAudDmaEnable(eDmaChannel, TRUE);

    CamOsGetMonotonicTime(&stTime);
    ptDmaData->tAecInfo.nStartPts = (u64)stTime.nSec * 1000000 + stTime.nNanoSec / 1000;

    return bRet;
}

static inline BOOL _AudDmaStopChannel(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= HalAudDmaEnable(eDmaChannel, FALSE);
    bRet &= HalAudDmaReset(eDmaChannel);

    ptDmaData->tAecInfo.nStartPts = 0;

    return bRet;
}

static BOOL _AudDmaStopChannelIrq(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= HalAudDmaEnable(eDmaChannel, FALSE);

    ptDmaData->tAecInfo.nStartPts = 0;

    return bRet;
}

static int _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    BOOL bIsPlayback = (ptRuntimeData->eStream == PCM_STREAM_PLAYBACK);
    int err = 0;
    long nWaitTime;
    CamOsRet_e eRet;
    PcmFrames_t tAvail;

    if (_gaDmaParam[ptDmaData->nChnId].nSampleRate)
    {
        nWaitTime = ptDmaData->tPeriodSize * 2000 / _gaDmaParam[ptDmaData->nChnId].nSampleRate;
    }
    else
    {
        nWaitTime = 5000;
    }

    nWaitTime = max(nWaitTime, 5000L);

    for (;;)
    {
        if (bIsPlayback)
            tAvail = _AudPcmPlaybackAvail(ptDmaData);
        else
            tAvail = _AudPcmCaptureAvail(ptDmaData);

        if (tAvail >= ptDmaData->tPeriodSize)
        {
            break;
        }

        CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);

        eRet = CamOsTsemTimedDown(&ptRuntimeData->tSleep, nWaitTime);

        CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);

        switch (ptRuntimeData->nStatus)
        {
            case PCM_STATUS_XRUN:
                err = -EPIPE;
                goto _endloop;
            case PCM_STATUS_SETUP:
            case PCM_STATUS_OPEN:
                err = -EBADFD;
                goto _endloop;
            case PCM_STATUS_PAUSED:
                continue;
        }

        if (eRet != CAM_OS_OK)
        {
            err = -EIO;
            break;
        }
    }

_endloop:
    *ptAvail = tAvail;
    return err;
}

s32 _AudDmaWrCopyI16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u8 *pHwbufPtr = ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    u8 *pBufPtr = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    memcpy(pBufPtr, pHwbufPtr, _FramesToBytes(ptRuntimeData, tFrames));

    return 0;
}

s32 _AudDmaWrCopyI32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u8 *pHwbufPtr = ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    u8 *pBufPtr = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    memcpy(pBufPtr, pHwbufPtr, _FramesToBytes(ptRuntimeData, tFrames));

    return 0;
}

s32 _AudDmaWrCopyN16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u16 nChannels = nMchExt[ptDmaData->nChnId];
    u32 i;
    s16 *pnInSample, *pnOutSample;
    u32 nInterval = nBufSize / nChannels;

    pnInSample = (s16 *)(ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        pnOutSample = (s16 *)pBuf + nPos;
        for (i = 0; i < nChannels; i++)
        {
            *pnOutSample = pnInSample[i];
            pnOutSample = (s16 *)((u8 *)pnOutSample + nInterval);
        }
        pnInSample += nChannels;
        tFrames--;
        nPos++;
    }

    return 0;
}

inline s32 _AudDmaWrCopyN32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u16 nChannels = nMchExt[ptDmaData->nChnId];
    u32 i;
    s32 *pnInSample, *pnOutSample;
    u32 nInterval = nBufSize / nChannels;

    pnInSample = (s32 *)(ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        pnOutSample = (s32 *)pBuf + nPos;
        for (i = 0; i < nChannels; i++)
        {
            *pnOutSample = pnInSample[i];
            pnOutSample = (s32 *)((u8 *)pnOutSample + nInterval);
        }
        pnInSample += nChannels;
        tFrames--;
        nPos++;
    }

    return 0;
}

s32 _AudDmaRdCopyI16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    s16 *pnInSample;
    s16 *pnOutSample;

    pnOutSample = (s16 *)(ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));
    pnInSample = (s16 *)(pBuf + _FramesToBytes(ptRuntimeData, nPos));

    memcpy(pnOutSample, pnInSample, _FramesToBytes(ptRuntimeData, tFrames));

    return 0;
}

s32 _AudDmaRdCopyI32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u8 *pHwbufPtr = ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    u8 *pBufPtr = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    memcpy(pHwbufPtr, pBufPtr, _FramesToBytes(ptRuntimeData, tFrames));

    return 0;
}

s32 _AudDmaRdCopyN16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u16 nChannels = _gaDmaParam[ptDmaData->nChnId].nChannels;
    s16 *pnInSample;
    s16 *pnOutSample;
    u32 nInterval = nBufSize / nChannels;
    u32 i;
    s32 nSampleValue;

    pnOutSample = (s16 *)(ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        pnInSample = (s16 *)pBuf + nPos;
        for (i = 0; i < nChannels; i++)
        {
            nSampleValue = *pnInSample;
            pnInSample = (s16 *)((u8 *)pnInSample + nInterval);
            pnOutSample[i] = nSampleValue;
        }
        pnOutSample += nChannels;
        tFrames--;
        nPos++;
    }

    return 0;
}

s32 _AudDmaRdCopyN32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u16 nChannels = _gaDmaParam[ptDmaData->nChnId].nChannels;
    s32 *pnInSample;
    s32 *pnOutSample;
    u32 nInterval = nBufSize / nChannels;
    u32 i;

    pnOutSample = (s32 *)(ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        pnInSample = (s32 *)pBuf + nPos;
        for (i = 0; i < nChannels; i++)
        {
            pnOutSample[i] = *pnInSample;
            pnInSample = (s32 *)((u8 *)pnInSample + nInterval);
        }
        pnOutSample += nChannels;
        tFrames--;
        nPos++;
    }

    return 0;
}

s32 _AudDmaKernelCopy(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u32 nLevelCount;
    u32 nTrigCount;
    BOOL bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;

    if (ptRuntimeData->eStream == PCM_STREAM_PLAYBACK)
    {
        CamOsSpinLockIrqSave(&ptDmaData->tLock);

        ptRuntimeData->copy(ptRuntimeData, nHwoff, pBuf, nBufSize, nPos, tFrames);

        if (ptRuntimeData->nState == DMA_EMPTY)
        {
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            return 0;
        }

        CamOsMiuPipeFlush();

        nLevelCount = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
        nTrigCount = HalAudDmaTrigLevelCnt(ptDmaData->nChnId, _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount);

        if (ptRuntimeData->nState == DMA_INIT)
        {
            HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
            if (nLevelCount && bBoundary == TRUE)
            {
                HalAudDmaClearInt(ptDmaData->nChnId);
            }
            ptRuntimeData->nState = DMA_NORMAL;
        }

        if ((nLevelCount + nTrigCount) >= (ptDmaData->nBufBytes - _HwFramesToBytes(ptRuntimeData, ptDmaData->tPeriodSize))
            && ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
        {
            ptRuntimeData->nState = DMA_NORMAL;
            HalAudDmaIntEnable(ptDmaData->nChnId, TRUE, FALSE);
        }

        if ((nLevelCount + nTrigCount) > ptDmaData->nBufBytes)
        {
            ERRMSG("l:%u, t:%u, size %u!!!\n", nLevelCount, nTrigCount, _HwFramesToBytes(ptRuntimeData, tFrames));
        }

        ptRuntimeData->nRemainCount = _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount - nTrigCount;

        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    }
    else if (ptRuntimeData->eStream == PCM_STREAM_CAPTURE)
    {
        CamOsSpinLockIrqSave(&ptDmaData->tLock);

        ptRuntimeData->copy(ptRuntimeData, nHwoff, pBuf, nBufSize, nPos, tFrames);

        if (ptRuntimeData->nState == DMA_OVERRUN)
        {
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            return 0;
        }

        nLevelCount = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
        nTrigCount = HalAudDmaTrigLevelCnt(ptDmaData->nChnId, _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount);

        if (ptRuntimeData->nState == DMA_INIT)
        {
            HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
            if (nLevelCount && bBoundary == TRUE)
            {
                HalAudDmaClearInt(ptDmaData->nChnId);
            }
            ptRuntimeData->nState = DMA_NORMAL;
        }

        if ((nLevelCount - nTrigCount) < _HwFramesToBytes(ptRuntimeData, ptDmaData->tPeriodSize)
            && _gaRuntimeData[ptDmaData->nChnId].nStatus == PCM_STATUS_RUNNING)
        {
            ptRuntimeData->nState = DMA_NORMAL;
            HalAudDmaIntEnable(ptDmaData->nChnId, TRUE, FALSE);
        }

        if (nLevelCount < nTrigCount)
        {
            ERRMSG("l:%u, t:%u, size %u!!!\n", nLevelCount, nTrigCount, _HwFramesToBytes(ptRuntimeData, tFrames));
        }

        ptRuntimeData->nRemainCount = _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount - nTrigCount;

        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    }

    return 0;
}

static BOOL _DrvAudAoAmpEnable(BOOL bEnable, S8 s8Ch)
{
    DrvAudApiAoAmpEnable(bEnable, s8Ch);

    return TRUE;
}

void DrvAudInit(void)
{
    u16 n;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    DrvAudApiDtsInit();

    DrvAudApiIrqInit();

    DrvAudApiIrqSetDmaStopCb(_AudDmaStopChannelIrq);

    HalAudSetAoAmpCb(_DrvAudAoAmpEnable);

    DrvAudApiAoAmpCtrlInit();

    HalBachSysSetBankBaseAddr(DrvAudApiIoAddress(0x1F000000));
    HalAudMainInit();

    _gbI2sMaster[AUD_I2S_IF_CODEC_RX] = TRUE;
    _gbI2sMaster[AUD_I2S_IF_CODEC_TX] = TRUE;

    for (n = 0; n < AUD_DMA_NUM; n++)
    {
        memset(&_gaRuntimeData[n], 0, sizeof(PcmRuntimeData_t));
        _gaRuntimeData[n].nStatus = PCM_STATUS_INIT;
        CamOsSpinInit(&_gaRuntimeData[n].tPcmLock);
        CamOsTsemInit(&_gaRuntimeData[n].tSleep, 0);
        _gaRuntimeData[n].eStream = (n < AUD_DMA_READER1) ? PCM_STREAM_CAPTURE : PCM_STREAM_PLAYBACK;

        HalAudDmaIntEnable(n, FALSE, FALSE);
    }
}

void DrvAudDeInit(void)
{
    HalAudMainDeInit();
}

BOOL DrvAudConfigI2s(AudI2sIf_e eI2sIf, AudI2sCfg_t *ptI2sCfg)
{
    AudI2s_e eI2s;
    BOOL bRet = TRUE;
    int nI2sIf = eI2sIf;

    if (nI2sIf >= card.num_i2sIfs)
    {
        ERRMSG("In function %s, I2S If Id = %d, Error !\n", __FUNCTION__, nI2sIf);
        return FALSE;
    }

    eI2s = card.i2sIfs[nI2sIf].info->i2s;

    bRet &= HalAudI2sSetWireMode(eI2s, ptI2sCfg->eWireMode);
    bRet &= HalAudI2sSetFmt(eI2s, ptI2sCfg->eFormat);
    bRet &= HalAudI2sSetTdmMode(eI2s, ptI2sCfg->eMode);
    bRet &= HalAudI2sSetMsMode(eI2s, ptI2sCfg->eMsMode);
    bRet &= HalAudI2sSetWidth(eI2s, ptI2sCfg->eWidth);
    bRet &= HalAudI2sSetChannel(eI2s, ptI2sCfg->nChannelNum);
    bRet &= HalAudI2sSetMck(eI2s, ptI2sCfg->eMck);
    bRet &= HalAudI2sSetTdmDetails(eI2s);

    if (card.i2sIfs[nI2sIf].op && card.i2sIfs[nI2sIf].op->CfgI2sIfPrivateCb && ptI2sCfg->pPriData)
    {
        bRet &= card.i2sIfs[nI2sIf].op->CfgI2sIfPrivateCb(ptI2sCfg->pPriData);
    }

    if (ptI2sCfg->eMsMode == AUD_I2S_MSMODE_MASTER)
    {
        bRet &= HalAudI2sSetRate(eI2s, ptI2sCfg->eRate);

        _gbI2sMaster[nI2sIf] = TRUE;
    }
    else
    {
        _gbI2sMaster[nI2sIf] = FALSE;
    }

    return bRet;
}

BOOL DrvAudEnableI2s(AudI2sIf_e eI2sIf, BOOL bEnable)
{
    AudI2s_e eI2s;
    BOOL bRet = TRUE;
    AudPadMux_e ePadMux;
    int nI2sIf = eI2sIf;

    if (nI2sIf >= card.num_i2sIfs)
    {
        ERRMSG("In function %s, I2S If Id = %d, Error !\n", __FUNCTION__, nI2sIf);
        return FALSE;
    }

    eI2s = card.i2sIfs[nI2sIf].info->i2s;
    ePadMux = card.i2sIfs[nI2sIf].info->pad_mux;

    bRet &= HalAudSetPadMux(ePadMux, bEnable);

    bRet &= HalAudI2sEnableMck(eI2s, bEnable);

    if (_gbI2sMaster[nI2sIf] == TRUE)
    {
        bRet &= HalAudI2sEnable(eI2s, bEnable);
    }

    return bRet;
}

BOOL DrvAudSetMux(AudMux_e eMux, u8 nChoice)
{
    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (!HalAudSetMux(eMux, nChoice))
    {
        return FALSE;
    }

    return TRUE;
}

BOOL DrvAudMonoEnable(AudDmaChn_e eDmaChannel, BOOL bEnable)
{
    if (!HalAudDmaMonoEnable(eDmaChannel, bEnable))
    {
        return FALSE;
    }

    return TRUE;
}

BOOL DrvAudEnableAtop(AudAtopPath_e eAtop, BOOL bEnable)
{
    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (bEnable)
    {
        return HalAudAtopOpen(eAtop);
    }
    else
    {
        return HalAudAtopClose(eAtop);
    }
}

BOOL DrvAudConfigDmaParam(AudDmaChn_e eDmaChannel, DmaParam_t *ptParam)
{
    AudBitWidth_e eBitWidth;
    BOOL bRet = TRUE;
    const struct audio_info_mch *info_mch = ptParam->private;
    u32 nPeriodSize;
    int nNumMchCh = 0;
    int i;
    const int *mch_sel = NULL;

    if (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_INIT
        && _gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_SETUP)
    {
        ERRMSG("%s error status\n", __FUNCTION__);
        return FALSE;
    }

    switch (ptParam->nBitWidth)
    {
        case 16:
            eBitWidth = AUD_BITWIDTH_16;
            break;
        case 32:
            eBitWidth = AUD_BITWIDTH_32;
            break;
        default:
            ERRMSG("%s bitwidth not support\n", __FUNCTION__);
            return FALSE;
    }

    if (eDmaChannel < AUD_DMA_READER1)
    {
        nPeriodSize = ptParam->nPeriodSize ? (ptParam->nPeriodSize + 64) : 0;
    }
    else
    {
        nPeriodSize = ptParam->nPeriodSize;
    }

    nMchExt[eDmaChannel] = ptParam->nChannels;

    bRet &= _AudDmaInitChannel(eDmaChannel, ptParam->pDmaBuf, ptParam->nPhysDmaAddr, ptParam->nBufferSize,
                               ptParam->nChannels, eBitWidth, nPeriodSize);

    if (info_mch)
    {
        if (info_mch->mch_bind && info_mch->num_mch_bind > 0)
        {
            for (i = 0; i < info_mch->num_mch_bind; i++)
            {
                if (info_mch->mch_bind[i].para_dma_ch == ptParam->nChannels)
                {
                    nNumMchCh = info_mch->mch_bind[i].num_mch_ch;
                    mch_sel = info_mch->mch_bind[i].mch_sel;

                    if (ptParam->nChannels == 1)
                    {
                        nMchExt[eDmaChannel] = nNumMchCh / 2;
                    }
                    else
                    {
                        nMchExt[eDmaChannel] = nNumMchCh;
                    }
                    break;
                }
            }

            if (i >= info_mch->num_mch_bind)
            {
                ERRMSG("in %s, DMA channel = %d, no find matched mch_bind ! ptParam->nChannels = %d\n",
                       __FUNCTION__, eDmaChannel, ptParam->nChannels);
                return FALSE;
            }
        }
        else
        {
            ERRMSG("in %s, DMA channel = %d, no define mch_bind !\n", __FUNCTION__, eDmaChannel);
            return FALSE;
        }

        bRet &= HalAudDmaWrConfigMch(info_mch->mch_set, nNumMchCh, info_mch->mch_clk_ref, mch_sel);
    }

    if (bRet)
    {
        _gaDmaParam[eDmaChannel] = *ptParam;

        _gaRuntimeData[eDmaChannel].nFrameBits = ptParam->nBitWidth * nMchExt[eDmaChannel];
        _gaRuntimeData[eDmaChannel].nHwFrameBits = _gaRuntimeData[eDmaChannel].nFrameBits;
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_SETUP;
    }

    return bRet;
}

BOOL DrvAudOpenDma(AudDmaChn_e eDmaChannel)
{
    PcmDmaData_t *ptPcmData;
    u8 szName[20];
    AudRate_e eSampleRate;
    BOOL bRet = TRUE;

    if (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_SETUP)
    {
        ERRMSG("%s status wrong\n", __FUNCTION__);
        return FALSE;
    }

    ptPcmData = CamOsMemCalloc(1, sizeof(PcmDmaData_t));
    if (!ptPcmData)
    {
        ERRMSG("%s insufficient resource\n", __FUNCTION__);
        return FALSE;
    }

    CamOsSnprintf((char *)szName, sizeof(szName), "aio_dma%d", (s16)eDmaChannel);
    memcpy(ptPcmData->szName, szName, strlen((char *)szName));
    ptPcmData->nChnId = eDmaChannel;
    ptPcmData->pDmaArea = _gaDmaParam[eDmaChannel].pDmaBuf;
    ptPcmData->tDmaAddr = _gaDmaParam[eDmaChannel].nPhysDmaAddr;
    ptPcmData->nBufBytes = _gaDmaParam[eDmaChannel].nBufferSize;
    ptPcmData->tBufSize = _BytesToHwFrames(&_gaRuntimeData[eDmaChannel], _gaDmaParam[eDmaChannel].nBufferSize);
    ptPcmData->tPeriodSize = _BytesToHwFrames(&_gaRuntimeData[eDmaChannel], _gaDmaParam[eDmaChannel].nPeriodSize);
    ptPcmData->tApplPtr = 0;

    memset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);
    CamOsSpinInit(&ptPcmData->tLock);
    _gaRuntimeData[eDmaChannel].pPrivateData = ptPcmData;

    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
    {
        if (!DrvAudApiIrqRequest((const char *)ptPcmData->szName, &_gaRuntimeData[eDmaChannel]))
        {
            return FALSE;
        }
    }

    switch (_gaDmaParam[eDmaChannel].nSampleRate)
    {
        case 8000:
            eSampleRate = AUD_RATE_8K;
            break;
        case 11000:
            eSampleRate = AUD_RATE_11K;
            break;
        case 12000:
            eSampleRate = AUD_RATE_12K;
            break;
        case 16000:
            eSampleRate = AUD_RATE_16K;
            break;
        case 22000:
            eSampleRate = AUD_RATE_22K;
            break;
        case 24000:
            eSampleRate = AUD_RATE_24K;
            break;
        case 32000:
            eSampleRate = AUD_RATE_32K;
            break;
        case 44000:
            eSampleRate = AUD_RATE_44K;
            break;
        case 48000:
            eSampleRate = AUD_RATE_48K;
            break;
        default:
            ERRMSG("%s eSampleRate unknown !\n", __FUNCTION__);
            return FALSE;
    }

    bRet &= _AudDmaSetRate(eDmaChannel, eSampleRate);

    if (bRet == FALSE)
        return FALSE;

    if (_gaDmaParam[eDmaChannel].nBitWidth == 16)
    {
        if (_gaDmaParam[eDmaChannel].nInterleaved)
        {
            if (_gaRuntimeData[eDmaChannel].eStream == PCM_STREAM_PLAYBACK)
                _gaRuntimeData[eDmaChannel].copy = _AudDmaRdCopyI16;
            else
                _gaRuntimeData[eDmaChannel].copy = _AudDmaWrCopyI16;
        }
        else
        {
            if (_gaRuntimeData[eDmaChannel].eStream == PCM_STREAM_PLAYBACK)
                _gaRuntimeData[eDmaChannel].copy = _AudDmaRdCopyN16;
            else
                _gaRuntimeData[eDmaChannel].copy = _AudDmaWrCopyN16;
        }
    }
    else
    {
        if (_gaDmaParam[eDmaChannel].nInterleaved)
        {
            if (_gaRuntimeData[eDmaChannel].eStream == PCM_STREAM_PLAYBACK)
                _gaRuntimeData[eDmaChannel].copy = _AudDmaRdCopyI32;
            else
                _gaRuntimeData[eDmaChannel].copy = _AudDmaWrCopyI32;
        }
        else
        {
            if (_gaRuntimeData[eDmaChannel].eStream == PCM_STREAM_PLAYBACK)
                _gaRuntimeData[eDmaChannel].copy = _AudDmaRdCopyN32;
            else
                _gaRuntimeData[eDmaChannel].copy = _AudDmaWrCopyN32;
        }
    }

    _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_OPEN;

    return bRet;
}

BOOL DrvAudPrepareDma(AudDmaChn_e eDmaChannel)
{
    PcmDmaData_t *ptPcmData = _gaRuntimeData[eDmaChannel].pPrivateData;
    BOOL bRet = TRUE;

    if (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_OPEN
        && _gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_XRUN)
    {
        ERRMSG("%s status error!\n", __FUNCTION__);
        return FALSE;
    }

    CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);

    HalAudDmaIntEnable(eDmaChannel, FALSE, FALSE);

    _gaRuntimeData[eDmaChannel].nRemainCount = 0;
    _gaRuntimeData[eDmaChannel].nState = DMA_INIT;

    ptPcmData->tApplPtr = 0;
    memset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);

    _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_PREPARED;

    CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);

    bRet &= HalAudDmaReset(eDmaChannel);

    return bRet;
}

BOOL DrvAudStartDma(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;

    if (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_PREPARED)
    {
        ERRMSG("%s error status %d\n", __FUNCTION__, _gaRuntimeData[eDmaChannel].nStatus);
        return FALSE;
    }

    CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);

    bRet &= _AudDmaStartChannel(eDmaChannel);
    if (bRet)
    {
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_RUNNING;
    }

    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
    {
        HalAudDmaIntEnable(eDmaChannel, TRUE, FALSE);
    }

    CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);

    return bRet;
}

BOOL DrvAudStopDma(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
    {
        bRet &= HalAudDmaIntEnable(eDmaChannel, FALSE, FALSE);
    }

    bRet &= _AudDmaStopChannel(eDmaChannel);

    if (bRet)
    {
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_OPEN;
    }

    return bRet;
}

BOOL DrvAudPauseDma(AudDmaChn_e eDmaChannel)
{
    BOOL bRet;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_RUNNING)
    {
        return FALSE;
    }

    bRet = HalAudDmaPause(eDmaChannel);
    if (bRet)
    {
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_PAUSED;
        return TRUE;
    }

    return FALSE;
}

BOOL DrvAudResumeDma(AudDmaChn_e eDmaChannel)
{
    BOOL bRet;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_PAUSED)
    {
        return FALSE;
    }

    bRet = HalAudDmaResume(eDmaChannel);
    if (bRet)
    {
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_RUNNING;
        return TRUE;
    }

    return FALSE;
}

BOOL DrvAudCloseDma(AudDmaChn_e eDmaChannel)
{
    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
        DrvAudApiIrqFree(&_gaRuntimeData[eDmaChannel]);

    if (_gaRuntimeData[eDmaChannel].pPrivateData)
    {
        CamOsMemRelease(_gaRuntimeData[eDmaChannel].pPrivateData);
        _gaRuntimeData[eDmaChannel].pPrivateData = NULL;
    }

    _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_INIT;

    return TRUE;
}

BOOL DrvAudIsXrun(AudDmaChn_e eDmaChannel)
{
    PcmRuntimeData_t *ptRuntimeData = &_gaRuntimeData[eDmaChannel];
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    BOOL bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;
    BOOL bStopped = FALSE;

    if (ptDmaData == NULL)
    {
        return FALSE;
    }

    CamOsSpinLockIrqSave(&ptDmaData->tLock);

    HalAudDmaGetFlags(eDmaChannel, &bTrigger, &bBoundary, &bLocalData);

    if (ptRuntimeData->nStatus == PCM_STATUS_RUNNING && (bBoundary == TRUE || bLocalData == TRUE))
    {
        HalAudDmaIntEnable(eDmaChannel, FALSE, FALSE);
        _AudDmaStopChannelIrq(eDmaChannel);
        ptRuntimeData->nStatus = PCM_STATUS_XRUN;
        ptRuntimeData->nState = (ptRuntimeData->eStream == PCM_STREAM_PLAYBACK) ? DMA_EMPTY : DMA_OVERRUN;
        bStopped = TRUE;
    }

    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);

    if (bStopped)
    {
        ERRMSG("in %s chn=%d, bBoundary=%d, bLocalData=%d \n", __FUNCTION__, eDmaChannel, bBoundary, bLocalData);
    }

    return (ptRuntimeData->nStatus == PCM_STATUS_XRUN) ? TRUE : FALSE;
}

s32 DrvAudWritePcm(AudDmaChn_e eDmaChannel, void *pWrBuffer, u32 nSize, BOOL bBlock)
{
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;
    s32 nErr = 0;
    PcmFrames_t tAvail;
    PcmFrames_t tFreeSize;
    PcmFrames_t tWorkSize;
    PcmFrames_t tOffset = 0;
    PcmFrames_t tApplptr;
    PcmFrames_t tBufSize;
    BOOL bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;

    if (nSize == 0)
        return 0;

    tFreeSize = _BytesToFrames(&_gaRuntimeData[eDmaChannel], nSize);

    CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);
    switch (_gaRuntimeData[eDmaChannel].nStatus)
    {
        case PCM_STATUS_PREPARED:
        case PCM_STATUS_RUNNING:
        case PCM_STATUS_PAUSED:
            break;
        case PCM_STATUS_XRUN:
            nErr = -EPIPE;
            goto _end_unlock;
        default:
            nErr = -EBADFD;
            goto _end_unlock;
    }

    tAvail = _AudPcmPlaybackAvail(ptDmaData);

    while (tFreeSize > 0)
    {
        if (tAvail == 0)
        {
            if (!bBlock)
            {
                nErr = -EAGAIN;
                goto _end_unlock;
            }

            nErr = _WaitForAvail(&_gaRuntimeData[eDmaChannel], &tAvail);
            if (nErr < 0)
                goto _end_unlock;
        }

        tBufSize = ptDmaData->tBufSize;
        tApplptr = ptDmaData->tApplPtr % tBufSize;
        tWorkSize = tBufSize - tApplptr;
        tWorkSize = (tWorkSize > tAvail) ? tAvail : tWorkSize;
        tWorkSize = (tWorkSize > tFreeSize) ? tFreeSize : tWorkSize;

        if (tWorkSize <= 0)
        {
            nErr = -EINVAL;
            goto _end_unlock;
        }

        CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);

        nErr = _AudDmaKernelCopy(&_gaRuntimeData[eDmaChannel], tApplptr, pWrBuffer, nSize, tOffset, tWorkSize);

        CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);

        if (nErr < 0)
            goto _end_unlock;

        if (_gaRuntimeData[eDmaChannel].nStatus == PCM_STATUS_XRUN)
        {
            nErr = -EPIPE;
            goto _end_unlock;
        }

        tApplptr += tWorkSize;
        if (tApplptr >= ptDmaData->tBufSize)
        {
            tApplptr -= ptDmaData->tBufSize;
        }
        ptDmaData->tApplPtr = tApplptr;

        tOffset += tWorkSize;
        tFreeSize -= tWorkSize;
        tAvail -= tWorkSize;
    }

_end_unlock:
    HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    if (bLocalData && _gaRuntimeData[eDmaChannel].nStatus == PCM_STATUS_RUNNING)
    {
        HalAudDmaIntEnable(ptDmaData->nChnId, FALSE, FALSE);
        _AudDmaStopChannelIrq(ptDmaData->nChnId);
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_XRUN;
        _gaRuntimeData[eDmaChannel].nState = DMA_EMPTY;
        CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);
        return -1;
    }

    CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);
    return nErr < 0 ? nErr : _FramesToBytes(&_gaRuntimeData[eDmaChannel], tOffset);
}

s32 DrvAudReadPcm(AudDmaChn_e eDmaChannel, void *pRdBuffer, u32 nSize, BOOL bBlock, u64 *puAiPts)
{
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;
    s32 nErr = 0;
    PcmFrames_t tAvail;
    PcmFrames_t tFreeSize;
    PcmFrames_t tWorkSize;
    PcmFrames_t tOffset = 0;
    PcmFrames_t tApplptr;
    PcmFrames_t tBufSize;
    CamOsTimespec_t stTime;
    u64 uTmpPts, uOs;
    PcmFrames_t tActualDataLen;
    u32 nSr;

    if (nSize == 0)
        return 0;

    tFreeSize = _BytesToFrames(&_gaRuntimeData[eDmaChannel], nSize);

    CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);
    switch (_gaRuntimeData[eDmaChannel].nStatus)
    {
        case PCM_STATUS_PREPARED:
        case PCM_STATUS_RUNNING:
        case PCM_STATUS_PAUSED:
            break;
        case PCM_STATUS_XRUN:
            nErr = -EPIPE;
            goto _end_unlock;
        default:
            nErr = -EBADFD;
            goto _end_unlock;
    }

    tAvail = _AudPcmCaptureAvail(ptDmaData);

    tActualDataLen = _AudPcmCaptureRawAvail(ptDmaData);
    CamOsGetMonotonicTime(&stTime);
    uTmpPts = (u64)stTime.nSec * 1000000 + stTime.nNanoSec / 1000;

    nSr = _gaDmaParam[eDmaChannel].nSampleRate;

    if (nSr)
    {
        uOs = tActualDataLen * 1000000 / nSr;
        if (uTmpPts < uOs)
        {
            *puAiPts = 0;
        }
        else
        {
            *puAiPts = uTmpPts - uOs;
        }
    }
    else
    {
        *puAiPts = 0;
    }

    while (tFreeSize > 0)
    {
        if (tAvail == 0)
        {
            if (!bBlock)
            {
                nErr = -EAGAIN;
                goto _end_unlock;
            }

            nErr = _WaitForAvail(&_gaRuntimeData[eDmaChannel], &tAvail);
            if (nErr < 0)
                goto _end_unlock;
        }

        tBufSize = ptDmaData->tBufSize;
        tApplptr = ptDmaData->tApplPtr % tBufSize;
        tWorkSize = tBufSize - tApplptr;

        tWorkSize = (tWorkSize > tAvail) ? tAvail : tWorkSize;
        tWorkSize = (tWorkSize > tFreeSize) ? tFreeSize : tWorkSize;

        if (tWorkSize <= 0)
        {
            nErr = -EINVAL;
            goto _end_unlock;
        }

        CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);
        nErr = _AudDmaKernelCopy(&_gaRuntimeData[eDmaChannel], tApplptr, pRdBuffer, nSize, tOffset, tWorkSize);
        CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);

        if (nErr < 0)
            goto _end_unlock;

        if (_gaRuntimeData[eDmaChannel].nStatus == PCM_STATUS_XRUN)
        {
            nErr = -EPIPE;
            goto _end_unlock;
        }

        tApplptr += tWorkSize;
        if (tApplptr >= ptDmaData->tBufSize)
        {
            tApplptr -= ptDmaData->tBufSize;
        }
        ptDmaData->tApplPtr = tApplptr;
        tOffset += tWorkSize;
        tFreeSize -= tWorkSize;
        tAvail -= tWorkSize;
    }

_end_unlock:
    CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);
    return nErr < 0 ? nErr : _FramesToBytes(&_gaRuntimeData[eDmaChannel], tOffset);
}

BOOL DrvAudSetAdcGain(AudAdcSel_e eAdc, U16 nSel, S8 s8Ch)
{
    return HalAudAtopSetAdcGain(eAdc, nSel, s8Ch);
}

BOOL DrvAudSetMicAmpGain(AudAdcSel_e eAdc, U16 nSel, S8 s8Ch)
{
    return HalAudAtopMicAmpGain(eAdc, nSel, s8Ch);
}

BOOL DrvAudAdcSetMux(AudAdcSel_e eAdcSel)
{
    return HalAudAtopSetAdcMux(eAdcSel);
}

BOOL DrvAudDpgaSetGain(AudDpga_e eDpga, S8 s8Gain, S8 s8Ch)
{
    return HalAudDpgaSetGain(eDpga, s8Gain, s8Ch);
}

BOOL DrvAudDpgaSetGainFading(AudDpga_e eDpga, U8 nFading, S8 s8Ch)
{
    return HalAudDpgaSetGainFading(eDpga, nFading, s8Ch);
}

BOOL DrvAudConfigDigMicParam(DigMicParam_t *ptDigMicParam)
{
    BOOL bRet = TRUE;
    AudRate_e eSampleRate;

    switch (ptDigMicParam->nSampleRate)
    {
        case 8000:
            eSampleRate = AUD_RATE_8K;
            break;
        case 16000:
            eSampleRate = AUD_RATE_16K;
            break;
        case 32000:
            eSampleRate = AUD_RATE_32K;
            break;
        case 48000:
            eSampleRate = AUD_RATE_48K;
            break;
        default:
            ERRMSG("%s eSampleRate unknown !\n", __FUNCTION__);
            return FALSE;
    }

    bRet &= HalAudDigMicSetRate(eSampleRate);

    bRet &= HalAudDigMicSetChannel(ptDigMicParam->nChannels);

    return bRet;
}

BOOL DrvAudDigMicEnable(BOOL bEn)
{
    BOOL bRet = TRUE;
    AudPadMux_e ePadMux;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    ePadMux = card.dmics[0].info->pad_mux;

    bRet &= HalAudSetPadMux(ePadMux, bEn);

    bRet &= HalAudDigMicEnable(bEn);

    return bRet;
}

BOOL DrvAudSetDigMicGain(S8 s8Gain, S8 s8Ch)
{
    BOOL bRet = TRUE;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= HalAudDigMicSetGain(s8Gain, s8Ch);

    return bRet;
}

BOOL DrvAudGetBufCurrDataLen(AudDmaChn_e eDmaChannel, u32 *len)
{
    u32 nCurDmaLevelCount;
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);
    nCurDmaLevelCount = _AudDmaGetLevel(ptDmaData);
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);

    *len = nCurDmaLevelCount;

    return TRUE;
}

BOOL DrvAudConfigAecParam(AecParam_t *ptAecParam)
{
    BOOL bRet = TRUE;
    AudRate_e eSampleRate;

    switch (ptAecParam->nSampleRate)
    {
        case 8000:
            eSampleRate = AUD_RATE_8K;
            break;
        case 16000:
            eSampleRate = AUD_RATE_16K;
            break;
        case 32000:
            eSampleRate = AUD_RATE_32K;
            break;
        case 48000:
            eSampleRate = AUD_RATE_48K;
            break;
        default:
            ERRMSG("%s eSampleRate unknown !\n", __FUNCTION__);
            return FALSE;
    }

    bRet = HalAudSrcSetRate(eSampleRate);

    return bRet;
}

BOOL DrvAudGetStartPts(AudDmaChn_e eDmaChannel, u64 *pnPts)
{
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;

    if (ptDmaData == NULL)
    {
        return FALSE;
    }

    *pnPts = ptDmaData->tAecInfo.nStartPts;

    return TRUE;
}

BOOL DrvAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain)
{
    if (!HalAudDmaSineGen(eDmaChannel, bEnable, freq, gain))
    {
        return FALSE;
    }

    return TRUE;
}

BOOL DrvAudEnableHdmi(BOOL bEnable)
{
    BOOL bRet = TRUE;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= HalAud2Hdmi(bEnable);

    return bRet;
}

BOOL DrvAudEnableAmp(BOOL bEnable, S8 s8Ch)
{
    BOOL bRet = TRUE;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= DrvAudApiAoAmpEnable(bEnable, s8Ch);

    return bRet;
}

void DrvAudAoSwap(BOOL bEnable)
{
    HalAudDmaRdSwap(bEnable);
}
