#include <linux/errno.h>
#include "cam_os_wrapper.h"
#include "hal_audio_common.h"
#include "hal_audio_config.h"
#include "hal_audio_types.h"
#include "drv_audio.h"
#include "drv_audio_pri.h"
#include "hal_audio_api.h"
#include "drv_audio_api.h"
#include "hal_audio_reg.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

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
static BOOL _AudDmaInitChannel(AudDmaChn_e eDmaChannel, u8 *pDmaBuf, u32 nPhysDmaAddr, u32 nBufferSize, u32 nChannels, AudBitWidth_e eBitWidth, u32 nPeriodSize);
static BOOL _AudDmaSetRate(AudDmaChn_e eDma, AudRate_e eRate);
static BOOL _AudDmaStartChannel(AudDmaChn_e eDmaChannel);
static BOOL _AudDmaStopChannel(AudDmaChn_e eDmaChannel);
static int _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail);
s32 _AudDmaWrCopyI16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaWrCopyI32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaWrCopyN16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaWrCopyN32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaRdCopyI16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaRdCopyI32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaRdCopyN16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaRdCopyN32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
s32 _AudDmaKernelCopy(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames);
static BOOL _DrvAudAoAmpEnable(BOOL bEnable);
void DrvAudInit(void);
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
BOOL DrvAudSetMicAmpGain(U16 nSel, S8 s8Ch);
BOOL DrvAudAdcSetMux(AudAdcSel_e eAdcSel);
BOOL DrvAudDpgaSetGain(AudDpga_e eDpga, S8 s8Gain, S8 s8Ch);
BOOL DrvAudDpgaSetGainFading(AudDpga_e eDpga, U8 u8Fading, S8 s8Ch);
BOOL DrvAudConfigDigMicParam(DigMicParam_t *ptDigMicParam);
BOOL DrvAudDigMicEnable(BOOL bEn);
BOOL DrvAudSetDigMicGain(S8 s8Gain, S8 s8Ch);
BOOL DrvAudGetBufCurrDataLen(AudDmaChn_e eDmaChannel, u32 *len);
BOOL DrvAudConfigAecParam(AecParam_t *ptAecParam);
BOOL DrvAudGetStartPts(AudDmaChn_e eDmaChannel, u64 *pnPts);
BOOL DrvAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain);
BOOL DrvAudEnableHdmi(BOOL bEnable);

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

static inline PcmFrames_t _AudPcmPlaybackAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    u32 nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetLevelCnt(pDmaData->nChnId);

    tAvail = pDmaData->tBufSize
             - _BytesToHwFrames(&_gaRuntimeData[pDmaData->nChnId],
                                nCurDmaLevelCount + _gaRuntimeData[pDmaData->nChnId].nRemainCount);

    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);

    return tAvail;
}

static inline PcmFrames_t _AudPcmCaptureAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    u32 nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetLevelCnt(pDmaData->nChnId);

    tAvail = _BytesToHwFrames(&_gaRuntimeData[pDmaData->nChnId],
                              nCurDmaLevelCount - _gaRuntimeData[pDmaData->nChnId].nRemainCount);

    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);

    if (_gaRuntimeData[pDmaData->nChnId].nRemainCount)
    {
        ERRMSG("remain %u\n", _gaRuntimeData[pDmaData->nChnId].nRemainCount);
    }

    return tAvail;
}

static inline PcmFrames_t _AudPcmCaptureRawAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    u32 nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetRawLevelCnt(pDmaData->nChnId);
    tAvail = _BytesToHwFrames(&_gaRuntimeData[pDmaData->nChnId],
                              nCurDmaLevelCount - _gaRuntimeData[pDmaData->nChnId].nRemainCount);
    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);

    return tAvail;
}

static BOOL _AudDmaInitChannel(AudDmaChn_e eDmaChannel, u8 *pDmaBuf, u32 nPhysDmaAddr, u32 nBufferSize, u32 nChannels, AudBitWidth_e eBitWidth, u32 nPeriodSize)
{
    BOOL bRet = TRUE;

    bRet &= HalAudDmaSetPhyAddr(eDmaChannel, nPhysDmaAddr, nBufferSize);

    if (eDmaChannel >= AUD_DMA_NUM)
    {
        return FALSE;
    }

    if (eDmaChannel < AUD_DMA_READER1)
    {
        bRet &= HalAudDmaWrSetThreshold(eDmaChannel, nPeriodSize);
        _gaRuntimeData[eDmaChannel].bEnableIrq = TRUE;
    }
    else
    {
        bRet &= HalAudDmaRdSetThreshold(eDmaChannel, nBufferSize - nPeriodSize);
        _gaRuntimeData[eDmaChannel].bEnableIrq = TRUE;
    }

    return bRet;
}

static BOOL _AudDmaSetRate(AudDmaChn_e eDma, AudRate_e eRate)
{
    BOOL bRet = TRUE;

    if (eDma >= AUD_DMA_NUM)
    {
        ERRMSG("%s chn = %d >= AUD_DMA_NUM\n", __FUNCTION__, eDma);
        return FALSE;
    }

    bRet &= HalAudDmaSetRate(eDma, eRate);

    return bRet;
}

static BOOL _AudDmaStartChannel(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;
    CamOsTimespec_t stTime;

    bRet &= HalAudDmaClearInt(eDmaChannel);
    bRet &= HalAudDmaEnable(eDmaChannel, TRUE);

    CamOsGetMonotonicTime(&stTime);
    ptDmaData->tAecInfo.nStartPts = (u64)stTime.nSec * 1000000 + stTime.nNanoSec / 1000;

    return bRet;
}

static BOOL _AudDmaStopChannel(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;

    bRet &= HalAudDmaEnable(eDmaChannel, FALSE);
    bRet &= HalAudDmaReset(eDmaChannel);

    ptDmaData->tAecInfo.nStartPts = 0;

    return bRet;
}

static int _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    PcmStream_e eStream = ptRuntimeData->eStream;
    PcmFrames_t tAvail;
    int nWaitTime;
    int err = 0;
    int nRet;

    if (_gaDmaParam[ptDmaData->nChnId].nSampleRate)
    {
        nWaitTime = ptDmaData->tPeriodSize * 1000 * 2 / _gaDmaParam[ptDmaData->nChnId].nSampleRate;
    }
    else
    {
        nWaitTime = 5000;
    }

    nWaitTime = (nWaitTime < 5000) ? 5000 : nWaitTime;

    while (1)
    {
        if (eStream == PCM_STREAM_PLAYBACK)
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
        nRet = CamOsTsemTimedDown(&ptRuntimeData->tSleep, nWaitTime);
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

            default:
                break;
        }

        if (nRet)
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

s32 _AudDmaWrCopyN32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    return 0;
}

s32 _AudDmaRdCopyI16(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u16 nChannels = _gaDmaParam[ptDmaData->nChnId].nChannels;
    s16 *pnInSample;
    s16 *pnOutSample;
    s32 nSampleValue;
    u32 i;

    pnOutSample = (s16 *)(ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));
    pnInSample = (s16 *)(pBuf + _FramesToBytes(ptRuntimeData, nPos));

    while (tFrames > 0)
    {
        for (i = 0; i < nChannels; i++)
        {
            nSampleValue = *(pnInSample + i);
            *(pnOutSample + i) = nSampleValue;
        }
        pnInSample += nChannels;
        pnOutSample += nChannels;
        tFrames--;
    }

    return 0;
}

s32 _AudDmaRdCopyI32(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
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
    return 0;
}

s32 _AudDmaKernelCopy(struct PcmRuntimeData *ptRuntimeData, u32 nHwoff, u8 *pBuf, u32 nBufSize, u32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u32 nDataLevel;
    u32 nTrigLevel;
    u16 nState = ptRuntimeData->nState;

    if (ptRuntimeData->eStream == PCM_STREAM_PLAYBACK)
    {
        ptRuntimeData->copy(ptRuntimeData, nHwoff, pBuf, nBufSize, nPos, tFrames);

        CamOsSpinLockIrqSave(&ptDmaData->tLock);
        if ((nState != ptRuntimeData->nState) && (ptRuntimeData->nState == DMA_EMPTY))
        {
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            return 0;
        }

        CamOsMiuPipeFlush();

        nDataLevel = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
        nTrigLevel = HalAudDmaTrigLevelCnt(ptDmaData->nChnId, _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount);
        if (ptRuntimeData->nState == DMA_EMPTY || ptRuntimeData->nState == DMA_INIT)
        {
            HalAudDmaClearInt(ptDmaData->nChnId);
            ptRuntimeData->nState = DMA_NORMAL;
        }

        if ((nDataLevel + nTrigLevel >= ptDmaData->nBufBytes - _HwFramesToBytes(ptRuntimeData, ptDmaData->tPeriodSize)) && (ptRuntimeData->nStatus == PCM_STATUS_RUNNING))
        {
            ptRuntimeData->nState = DMA_NORMAL;
            HalAudDmaIntEnable(ptDmaData->nChnId, TRUE, FALSE);
        }

        if (nDataLevel + nTrigLevel > ptDmaData->nBufBytes)
        {
            ERRMSG("l:%u, t:%u, size %u!!!\n", nDataLevel, nTrigLevel, _HwFramesToBytes(ptRuntimeData, tFrames));
        }

        ptRuntimeData->nRemainCount = _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount - nTrigLevel;
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    }
    else if (ptRuntimeData->eStream == PCM_STREAM_CAPTURE)
    {
        ptRuntimeData->copy(ptRuntimeData, nHwoff, pBuf, nBufSize, nPos, tFrames);

        CamOsSpinLockIrqSave(&ptDmaData->tLock);
        if ((nState != ptRuntimeData->nState) && (ptRuntimeData->nState == DMA_OVERRUN))
        {
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            return 0;
        }

        nDataLevel = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
        nTrigLevel = HalAudDmaTrigLevelCnt(ptDmaData->nChnId, _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount);
        if (ptRuntimeData->nState == DMA_OVERRUN || ptRuntimeData->nState == DMA_INIT)
        {
            HalAudDmaClearInt(ptDmaData->nChnId);
            ptRuntimeData->nState = DMA_NORMAL;
        }

        if ((nDataLevel - nTrigLevel < _HwFramesToBytes(ptRuntimeData, ptDmaData->tPeriodSize)) && (_gaRuntimeData[ptDmaData->nChnId].nStatus == PCM_STATUS_RUNNING))
        {
            ptRuntimeData->nState = DMA_NORMAL;
            HalAudDmaIntEnable(ptDmaData->nChnId, TRUE, FALSE);
        }

        if (nTrigLevel > nDataLevel)
        {
            ERRMSG("l:%u, t:%u, size %u!!!\n", nDataLevel, nTrigLevel, _HwFramesToBytes(ptRuntimeData, tFrames));
        }

        ptRuntimeData->nRemainCount = _HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount - nTrigLevel;
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    }

    return 0;
}

static BOOL _DrvAudAoAmpEnable(BOOL bEnable)
{
    DrvAudApiAoAmpEnable(bEnable);

    return TRUE;
}

void DrvAudInit(void)
{
    int i;

    DrvAudApiDtsInit();
    DrvAudApiIrqInit();
    DrvAudApiIrqSetDmaStopCb(_AudDmaStopChannel);
    HalAudSetAoAmpCb(_DrvAudAoAmpEnable);
    DrvAudApiAoAmpCtrlInit();

    HalBachSysSetBankBaseAddr(DrvAudApiIoAddress(0x1F000000));
    HalAudMainInit();

    for (i = 0; i < AUD_I2S_IF_NUM; i++)
    {
        _gbI2sMaster[i] = TRUE;
    }

    for (i = 0; i < AUD_DMA_NUM; i++)
    {
        memset(&_gaRuntimeData[i], 0, sizeof(PcmRuntimeData_t));
        _gaRuntimeData[i].nStatus = PCM_STATUS_INIT;
        CamOsSpinInit(&_gaRuntimeData[i].tPcmLock);
        CamOsTsemInit(&_gaRuntimeData[i].tSleep, 0);
        if (i < AUD_DMA_READER1)
        {
            _gaRuntimeData[i].eStream = PCM_STREAM_CAPTURE;
        }
        else
        {
            _gaRuntimeData[i].eStream = PCM_STREAM_PLAYBACK;
        }
        HalAudDmaIntEnable(i, FALSE, FALSE);
    }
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

    bRet &= HalAudI2sSetFmt(eI2s, ptI2sCfg->eFormat);
    bRet &= HalAudI2sSetTdmMode(eI2s, ptI2sCfg->eMode);
    bRet &= HalAudI2sSetMsMode(eI2s, ptI2sCfg->eMsMode);
    bRet &= HalAudI2sSetWidth(eI2s, ptI2sCfg->eWidth);
    bRet &= HalAudI2sSetChannel(eI2s, ptI2sCfg->nChannelNum);
    bRet &= HalAudI2sSetWireMode(eI2s, ptI2sCfg->eWireMode);
    bRet &= HalAudI2sSetMck(eI2s, ptI2sCfg->eMck);
    bRet &= HalAudI2sSetTdmDetails(eI2s);

    if ((card.i2sIfs[nI2sIf].op != NULL) && (card.i2sIfs[nI2sIf].op->CfgI2sIfPrivateCb != NULL) && (ptI2sCfg->pPriData != NULL))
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

    if ((_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_INIT) && (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_SETUP))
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

    nPeriodSize = ptParam->nPeriodSize;
    if ((eDmaChannel < AUD_DMA_READER1) && (nPeriodSize != 0))
    {
        nPeriodSize += 64;
    }

    nMchExt[eDmaChannel] = ptParam->nChannels;
    bRet &= _AudDmaInitChannel(eDmaChannel, ptParam->pDmaBuf, ptParam->nPhysDmaAddr, ptParam->nBufferSize, ptParam->nChannels, eBitWidth, nPeriodSize);
    if (info_mch)
    {
        if (info_mch->mch_bind && info_mch->num_mch_bind > 0)
        {
            for (i = 0; i < info_mch->num_mch_bind; i++)
            {
                if (ptParam->nChannels == info_mch->mch_bind[i].para_dma_ch)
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
                ERRMSG("in %s, DMA channel = %d, no find matched mch_bind ! ptParam->nChannels = %d\n", __FUNCTION__, eDmaChannel, ptParam->nChannels);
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

    if (!bRet)
    {
        return FALSE;
    }

    memcpy(&_gaDmaParam[eDmaChannel], ptParam, sizeof(DmaParam_t));
    _gaRuntimeData[eDmaChannel].nFrameBits = ptParam->nBitWidth * nMchExt[eDmaChannel];
    _gaRuntimeData[eDmaChannel].nHwFrameBits = _gaRuntimeData[eDmaChannel].nFrameBits;
    _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_SETUP;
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
            goto _free_data;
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
            goto _free_irq;
    }

    bRet &= _AudDmaSetRate(eDmaChannel, eSampleRate);

    if (bRet == FALSE)
    {
        goto _free_irq;
    }

    if (_gaDmaParam[eDmaChannel].nBitWidth == 16)
    {
        if (_gaDmaParam[eDmaChannel].nInterleaved)
        {
            if (_gaRuntimeData[eDmaChannel].eStream == PCM_STREAM_PLAYBACK)
            {
                _gaRuntimeData[eDmaChannel].copy = _AudDmaRdCopyI16;
            }
            else
            {
                _gaRuntimeData[eDmaChannel].copy = _AudDmaWrCopyI16;
            }
        }
        else
        {
            if (_gaRuntimeData[eDmaChannel].eStream == PCM_STREAM_PLAYBACK)
            {
                _gaRuntimeData[eDmaChannel].copy = _AudDmaRdCopyN16;
            }
            else
            {
                _gaRuntimeData[eDmaChannel].copy = _AudDmaWrCopyN16;
            }
        }
    }
    else
    {
        if (_gaDmaParam[eDmaChannel].nInterleaved)
        {
            if (_gaRuntimeData[eDmaChannel].eStream == PCM_STREAM_PLAYBACK)
            {
                _gaRuntimeData[eDmaChannel].copy = _AudDmaRdCopyI32;
            }
            else
            {
                _gaRuntimeData[eDmaChannel].copy = _AudDmaWrCopyI32;
            }
        }
        else
        {
            if (_gaRuntimeData[eDmaChannel].eStream == PCM_STREAM_PLAYBACK)
            {
                _gaRuntimeData[eDmaChannel].copy = _AudDmaRdCopyN32;
            }
            else
            {
                _gaRuntimeData[eDmaChannel].copy = _AudDmaWrCopyN32;
            }
        }
    }

    _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_OPEN;

    return bRet;

_free_irq:
    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
    {
        DrvAudApiIrqFree(&_gaRuntimeData[eDmaChannel]);
    }
_free_data:
    _gaRuntimeData[eDmaChannel].pPrivateData = NULL;
    CamOsMemRelease(ptPcmData);

    return FALSE;
}

BOOL DrvAudPrepareDma(AudDmaChn_e eDmaChannel)
{
    PcmDmaData_t *ptPcmData = _gaRuntimeData[eDmaChannel].pPrivateData;
    BOOL bRet = TRUE;

    if ((_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_OPEN) && (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_XRUN))
    {
        ERRMSG("%s status error!\n", __FUNCTION__);
        return FALSE;
    }

    bRet &= HalAudDmaReset(eDmaChannel);

    _gaRuntimeData[eDmaChannel].nRemainCount = 0;
    _gaRuntimeData[eDmaChannel].nState = DMA_INIT;

    ptPcmData->tApplPtr = 0;
    memset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);

    _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_PREPARED;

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
    bRet &= _AudDmaStartChannel(eDmaChannel);
    if (bRet)
    {
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_RUNNING;
    }
    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
        HalAudDmaIntEnable(eDmaChannel, TRUE, FALSE);
    return bRet;
}

BOOL DrvAudStopDma(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;

    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
    {
        bRet = HalAudDmaIntEnable(eDmaChannel, FALSE, FALSE);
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
    if (_gaRuntimeData[eDmaChannel].pPrivateData)
    {
        if (_gaRuntimeData[eDmaChannel].bEnableIrq)
        {
            DrvAudApiIrqFree(&_gaRuntimeData[eDmaChannel]);
        }

        CamOsMemRelease(_gaRuntimeData[eDmaChannel].pPrivateData);
        _gaRuntimeData[eDmaChannel].pPrivateData = NULL;
    }

    _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_INIT;

    return TRUE;
}

BOOL DrvAudIsXrun(AudDmaChn_e eDmaChannel)
{
    if (_gaRuntimeData[eDmaChannel].nStatus == PCM_STATUS_XRUN)
    {
        return TRUE;
    }

    return FALSE;
}

s32 DrvAudWritePcm(AudDmaChn_e eDmaChannel, void *pWrBuffer, u32 nSize, BOOL bBlock)
{
    PcmDmaData_t *ptPcmData = _gaRuntimeData[eDmaChannel].pPrivateData;
    PcmFrames_t tSize, tAvail;
    int err = 0;
    PcmFrames_t tXfer = 0;
    PcmFrames_t tFrames, tApplPtr, tApplOfs, tCont;

    if (nSize == 0)
    {
        return 0;
    }

    tSize = _BytesToFrames(&_gaRuntimeData[eDmaChannel], nSize);

    CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);
    switch (_gaRuntimeData[eDmaChannel].nStatus)
    {
        case PCM_STATUS_PREPARED:
        case PCM_STATUS_RUNNING:
        case PCM_STATUS_PAUSED:
            break;

        case PCM_STATUS_XRUN:
            err = -EPIPE;
            goto _end_unlock;

        default:
            err = -EBADFD;
            goto _end_unlock;
    }

    tAvail = _AudPcmPlaybackAvail(ptPcmData);

    while (tSize > 0)
    {
        if (!tAvail)
        {
            if (!bBlock)
            {
                err = -EAGAIN;
                goto _end_unlock;
            }

            err = _WaitForAvail(&_gaRuntimeData[eDmaChannel], &tAvail);
            if (err < 0)
            {
                goto _end_unlock;
            }
        }

        tApplOfs = ptPcmData->tApplPtr % ptPcmData->tBufSize;
        tCont = ptPcmData->tBufSize - tApplOfs;
        tFrames = (tSize < tAvail) ? tSize : tAvail;
        if (tFrames > tCont)
        {
            tFrames = tCont;
        }

        if (!tFrames)
        {
            err = -EINVAL;
            goto _end_unlock;
        }

        CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);
        err = _AudDmaKernelCopy(&_gaRuntimeData[eDmaChannel], tApplOfs, pWrBuffer, nSize, tXfer, tFrames);
        CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);

        if (err < 0)
        {
            goto _end_unlock;
        }

        if (_gaRuntimeData[eDmaChannel].nStatus == PCM_STATUS_XRUN)
        {
            err = -EPIPE;
            goto _end_unlock;
        }

        tApplPtr = tFrames + tApplOfs;
        if (tApplPtr >= ptPcmData->tBufSize)
        {
            tApplPtr -= ptPcmData->tBufSize;
        }
        ptPcmData->tApplPtr = tApplPtr;

        tXfer += tFrames;
        tSize -= tFrames;
        tAvail -= tFrames;
    }

_end_unlock:
    CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);

    return (err < 0) ? err : _FramesToBytes(&_gaRuntimeData[eDmaChannel], tXfer);
}

s32 DrvAudReadPcm(AudDmaChn_e eDmaChannel, void *pRdBuffer, u32 nSize, BOOL bBlock, u64 *puAiPts)
{
    PcmDmaData_t *ptPcmData = _gaRuntimeData[eDmaChannel].pPrivateData;
    PcmFrames_t tSize, tAvail;
    int err = 0;
    PcmFrames_t tXfer = 0;
    PcmFrames_t tFrames, tApplPtr, tApplOfs, tCont;
    PcmFrames_t tRawAvail;
    CamOsTimespec_t stTime;
    u64 nPts;
    u32 nDataUs;

    if (nSize == 0)
    {
        return 0;
    }

    tSize = _BytesToFrames(&_gaRuntimeData[eDmaChannel], nSize);

    CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);
    switch (_gaRuntimeData[eDmaChannel].nStatus)
    {
        case PCM_STATUS_PREPARED:
        case PCM_STATUS_RUNNING:
        case PCM_STATUS_PAUSED:
            break;

        case PCM_STATUS_XRUN:
            err = -EPIPE;
            goto _end_unlock;

        default:
            err = -EBADFD;
            goto _end_unlock;
    }

    tAvail = _AudPcmCaptureAvail(ptPcmData);

    tRawAvail = _AudPcmCaptureRawAvail(ptPcmData);
    CamOsGetMonotonicTime(&stTime);
    nPts = (u64)stTime.nSec * 1000000 + stTime.nNanoSec / 1000;

    if (_gaDmaParam[eDmaChannel].nSampleRate != 0)
    {
        nDataUs = tRawAvail * 1000000 / _gaDmaParam[eDmaChannel].nSampleRate;
        if (nPts < nDataUs)
        {
            *puAiPts = 0;
        }
        else
        {
            *puAiPts = nPts - nDataUs;
        }
    }
    else
    {
        *puAiPts = 0;
    }

    while (tSize > 0)
    {
        if (!tAvail)
        {
            if (!bBlock)
            {
                err = -EAGAIN;
                goto _end_unlock;
            }

            err = _WaitForAvail(&_gaRuntimeData[eDmaChannel], &tAvail);
            if (err < 0)
            {
                goto _end_unlock;
            }
        }

        tApplOfs = ptPcmData->tApplPtr % ptPcmData->tBufSize;
        tCont = ptPcmData->tBufSize - tApplOfs;
        tFrames = (tSize < tAvail) ? tSize : tAvail;
        if (tFrames > tCont)
        {
            tFrames = tCont;
        }

        if (!tFrames)
        {
            err = -EINVAL;
            goto _end_unlock;
        }

        CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);
        err = _AudDmaKernelCopy(&_gaRuntimeData[eDmaChannel], tApplOfs, pRdBuffer, nSize, tXfer, tFrames);
        CamOsSpinLockIrqSave(&_gaRuntimeData[eDmaChannel].tPcmLock);

        if (err < 0)
        {
            goto _end_unlock;
        }

        if (_gaRuntimeData[eDmaChannel].nStatus == PCM_STATUS_XRUN)
        {
            err = -EPIPE;
            goto _end_unlock;
        }

        tApplPtr = tApplOfs + tFrames;
        if (tApplPtr >= ptPcmData->tBufSize)
        {
            tApplPtr -= ptPcmData->tBufSize;
        }
        ptPcmData->tApplPtr = tApplPtr;

        tXfer += tFrames;
        tSize -= tFrames;
        tAvail -= tFrames;
    }

_end_unlock:
    CamOsSpinUnlockIrqRestore(&_gaRuntimeData[eDmaChannel].tPcmLock);

    return (err < 0) ? err : _FramesToBytes(&_gaRuntimeData[eDmaChannel], tXfer);
}

BOOL DrvAudSetAdcGain(AudAdcSel_e eAdc, U16 nSel, S8 s8Ch)
{
    return HalAudAtopSetAdcGain(eAdc, nSel, s8Ch);
}

BOOL DrvAudSetMicAmpGain(U16 nSel, S8 s8Ch)
{
    return HalAudAtopMicAmpGain(nSel, s8Ch);
}

BOOL DrvAudAdcSetMux(AudAdcSel_e eAdcSel)
{
    return HalAudAtopSetAdcMux(eAdcSel);
}

BOOL DrvAudDpgaSetGain(AudDpga_e eDpga, S8 s8Gain, S8 s8Ch)
{
    return HalAudDpgaSetGain(eDpga, s8Gain, s8Ch);
}

BOOL DrvAudDpgaSetGainFading(AudDpga_e eDpga, U8 u8Fading, S8 s8Ch)
{
    return HalAudDpgaSetGainFading(eDpga, u8Fading, s8Ch);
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

    ePadMux = card.dmics[0].info->pad_mux;

    bRet &= HalAudSetPadMux(ePadMux, bEn);

    bRet &= HalAudDigMicEnable(bEn);

    return bRet;
}

BOOL DrvAudSetDigMicGain(S8 s8Gain, S8 s8Ch)
{
    BOOL bRet = TRUE;

    bRet &= HalAudDigMicSetGain(s8Gain, s8Ch);

    return bRet;
}

BOOL DrvAudGetBufCurrDataLen(AudDmaChn_e eDmaChannel, u32 *len)
{
    u32 nCurDmaLevelCount;
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;

    if (ptDmaData == NULL)
    {
        return FALSE;
    }

    CamOsSpinLockIrqSave(&ptDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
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

    bRet &= HalAud2Hdmi(bEnable);

    return bRet;
}

