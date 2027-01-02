#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_audio_common.h"
#include "../../../hal/common/hal_audio_config.h"
#include "../../../hal/infinity6e/pub/hal_audio_types.h"
#include "../../inc/drv_audio.h"
#include "../../inc/drv_audio_pri.h"
#include "../../../hal/common/hal_audio_api.h"
#include "../../inc/drv_audio_api.h"
#include "../../../hal/infinity6e/pub/hal_audio_reg.h"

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
BOOL DrvAudSetMicAmpGain(U16 nSel, S8 s8Ch);
BOOL DrvAudAdcSetMux(AudAdcSel_e eAdcSel);
BOOL DrvAudDpgaSetGain(AudDpga_e eDpga, S8 s8Gain, S8 s8Ch);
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
        ERRMSG("remain %u\n", _gaRuntimeData[pDmaData->nChnId].nRemainCount);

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

static BOOL _AudDmaSetRate(AudDmaChn_e eDma, AudRate_e eRate)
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

static BOOL _AudDmaStartChannel(AudDmaChn_e eDmaChannel)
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

static BOOL _AudDmaStopChannel(AudDmaChn_e eDmaChannel)
{
    BOOL BVar1;
    BOOL BVar2;
    void *pvVar3;

    pvVar3 = _gaRuntimeData[eDmaChannel].pPrivateData;
    BVar1 = HalAudDmaEnable(eDmaChannel,0);
    BVar2 = HalAudDmaReset(eDmaChannel);
    *(u32 *)((int)pvVar3 + 0x48) = 0;
    *(u32 *)((int)pvVar3 + 0x4c) = 0;
    return BVar2 & BVar1 & 1;
}

static int _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail)
{
    u16 uVar1;
    u32 p1;
    U32 UVar2;
    u32 uVar3;
    u32 uVar4;
    int iVar5;
    PcmStream_e PVar6;
    void *pvVar7;
    void *p0;

    PVar6 = ptRuntimeData->eStream;
    pvVar7 = ptRuntimeData->pPrivateData;
    if (_gaDmaParam[*(u16 *)((int)pvVar7 + 0x14)].nSampleRate == 0)
    {
        p1 = 5000;
    }
    else
        p1 = ((u32)(*(int *)((int)pvVar7 + 0x28) * 2000) / (u32)(_gaDmaParam[*(u16 *)((int)pvVar7 + 0x14)].nSampleRate));
    p0 = (void *)((int)pvVar7 + 0x30);
    if ((int)p1 < 5000)
        p1 = 5000;
LAB_00010202:
    do
    {
        if (PVar6 == PCM_STREAM_PLAYBACK)
        {
            CamOsSpinLockIrqSave(p0);
            UVar2 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar7 + 0x14));
            uVar3 = ((u32)(UVar2 + _gaRuntimeData[*(u16 *)((int)pvVar7 + 0x14)].nRemainCount) / (u32)((u32)(_gaRuntimeData[*(u16 *)((int)pvVar7 + 0x14)].nHwFrameBits >> 3 )));
            uVar3 = *(int *)((int)pvVar7 + 0x24) - uVar3;
            CamOsSpinUnlockIrqRestore(p0);
        }
        else
        {
            CamOsSpinLockIrqSave(p0);
            UVar2 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar7 + 0x14));
            uVar3 = ((u32)(UVar2 - _gaRuntimeData[*(u16 *)((int)pvVar7 + 0x14)].nRemainCount) / (u32)((u32)(_gaRuntimeData[*(u16 *)((int)pvVar7 + 0x14)].nHwFrameBits >> 3 )));
            CamOsSpinUnlockIrqRestore(p0);
            if (_gaRuntimeData[*(u16 *)((int)pvVar7 + 0x14)].nRemainCount != 0)
                CamOsPrintf("[AUDIO ERROR]remain %u\n", _gaRuntimeData[*(u16 *)((int)pvVar7 + 0x14)].nRemainCount);
        }
        if (*(int *)((int)pvVar7 + 0x28) <= (int)uVar3)
        {
            iVar5 = 0;
            goto LAB_0001026e;
        }
        CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
        uVar4 = CamOsTsemTimedDown(&ptRuntimeData->tSleep,p1);
        CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
        uVar1 = ptRuntimeData->nStatus;
        if (uVar1 == 0x20)
        {
            iVar5 = -0x20;
            goto LAB_0001026e;
        }
        if (uVar1 < 0x21)
        {
            if ((uVar1 == 2) || (uVar1 == 4))
            {
                iVar5 = -0x4d;
                goto LAB_0001026e;
            }
        }
        else if (uVar1 == 0x40)
            goto LAB_00010202;
        if (uVar4 != 0)
        {
            iVar5 = -5;
        LAB_0001026e:
            *ptAvail = uVar3;
            return iVar5;
        }
    } while ( true );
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
    u16 uVar1;
    int iVar2;
    u8 *puVar3;
    u32 uVar4;
    int iVar5;

    iVar2 = nHwoff * (ptRuntimeData->nHwFrameBits >> 3) + *(int *)((int)ptRuntimeData->pPrivateData + 0x18);
    puVar3 = pBuf + nPos * (ptRuntimeData->nFrameBits >> 3);
    uVar1 = _gaDmaParam[*(u16 *)((int)ptRuntimeData->pPrivateData + 0x14)].nChannels;
    iVar5 = (u32)uVar1 * 2;
    for (; 0 < tFrames; tFrames = tFrames + -1)
    {
        for (uVar4 = 0; uVar4 < uVar1; uVar4 = uVar4 + 1)
            *(u16 *)(iVar2 + uVar4 * 2) = *(u16 *)(puVar3 + uVar4 * 2);
        puVar3 = puVar3 + iVar5;
        iVar2 = iVar2 + iVar5;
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
    u16 uVar1;
    U32 UVar2;
    U32 UVar3;
    void *pvVar4;

    uVar1 = ptRuntimeData->nState;
    pvVar4 = ptRuntimeData->pPrivateData;
    if (ptRuntimeData->eStream == PCM_STREAM_PLAYBACK)
    {
        (*ptRuntimeData->copy)(ptRuntimeData,nHwoff,pBuf,nBufSize,nPos,tFrames);
        CamOsSpinLockIrqSave(pvVar4 + 0x30);
        if ((uVar1 != 0) && (ptRuntimeData->nState == 0))
        {
            CamOsSpinUnlockIrqRestore(pvVar4 + 0x30);
            return 0;
        }
        CamOsMiuPipeFlush();
        UVar2 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar4 + 0x14));
        UVar3 = HalAudDmaTrigLevelCnt ((u32)*(u16 *)((int)pvVar4 + 0x14), tFrames * (u32)(ptRuntimeData->nHwFrameBits >> 3) + ptRuntimeData->nRemainCount);
        if ((ptRuntimeData->nState == 0) || (ptRuntimeData->nState == 5))
        {
            HalAudDmaClearInt((u32)*(u16 *)((int)pvVar4 + 0x14));
            ptRuntimeData->nState = 4;
        }
        if ((*(int *)((int)pvVar4 + 0x20) - *(int *)((int)pvVar4 + 0x28) * (u32)(ptRuntimeData->nHwFrameBits >> 3) <= UVar2 + UVar3) && (ptRuntimeData->nStatus == 0x10))
        {
            ptRuntimeData->nState = 4;
            HalAudDmaIntEnable((u32)*(u16 *)((int)pvVar4 + 0x14),1,0);
        }
        if (*(u32 *)((int)pvVar4 + 0x20) < UVar2 + UVar3)
        {
        LAB_000103a2:
            CamOsPrintf("[AUDIO ERROR]l:%u, t:%u, size %u!!!\n", UVar2, UVar3, tFrames * (ptRuntimeData->nHwFrameBits >> 3));
        }
    }
    else
    {
        if (ptRuntimeData->eStream != PCM_STREAM_CAPTURE)
            return 0;
        (*ptRuntimeData->copy)(ptRuntimeData,nHwoff,pBuf,nBufSize,nPos,tFrames);
        CamOsSpinLockIrqSave(pvVar4 + 0x30);
        if ((uVar1 != 3) && (ptRuntimeData->nState == 3))
        {
            CamOsSpinUnlockIrqRestore(pvVar4 + 0x30);
            return 0;
        }
        UVar2 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar4 + 0x14));
        UVar3 = HalAudDmaTrigLevelCnt ((u32)*(u16 *)((int)pvVar4 + 0x14), tFrames * (u32)(ptRuntimeData->nHwFrameBits >> 3) + ptRuntimeData->nRemainCount);
        if ((ptRuntimeData->nState == 3) || (ptRuntimeData->nState == 5))
        {
            HalAudDmaClearInt((u32)*(u16 *)((int)pvVar4 + 0x14));
            ptRuntimeData->nState = 4;
        }
        if ((UVar2 - UVar3 < (u32)(ptRuntimeData->nHwFrameBits >> 3) * *(int *)((int)pvVar4 + 0x28)) && (_gaRuntimeData[*(u16 *)((int)pvVar4 + 0x14)].nStatus == 0x10))
        {
            ptRuntimeData->nState = 4;
            HalAudDmaIntEnable((u32)*(u16 *)((int)pvVar4 + 0x14),1,0);
        }
        if (UVar2 < UVar3)
            goto LAB_000103a2;
    }
    ptRuntimeData->nRemainCount = (tFrames * (ptRuntimeData->nHwFrameBits >> 3) + ptRuntimeData->nRemainCount) - UVar3;
    CamOsSpinUnlockIrqRestore(pvVar4 + 0x30);
    return 0;
}

static BOOL _DrvAudAoAmpEnable(BOOL bEnable)
{
    DrvAudApiAoAmpEnable(bEnable);
    return 1;
}

void DrvAudInit(void)
{
    void *pvVar1;

    DrvAudApiDtsInit();
    DrvAudApiIrqInit();
    DrvAudApiIrqSetDmaStopCb(_AudDmaStopChannel);
    HalAudSetAoAmpCb(_DrvAudAoAmpEnable);
    DrvAudApiAoAmpCtrlInit();
    HalBachSysSetBankBaseAddr(DrvAudApiIoAddress(0x1f000000));
    HalAudMainInit();
    _gbI2sMaster[0] = 1;
    _gbI2sMaster[1] = 1;
    _gbI2sMaster[2] = 1;
    pvVar1 = memset(_gaRuntimeData,0,0x78);
    _gaRuntimeData[0].nStatus = 1;
    CamOsSpinInit(pvVar1);
    CamOsTsemInit(&_gaRuntimeData[0].tSleep,0);
    _gaRuntimeData[0].eStream = PCM_STREAM_CAPTURE;
    HalAudDmaIntEnable(AUD_DMA_WRITER1,0,0);
    pvVar1 = memset(_gaRuntimeData + 1,0,0x78);
    _gaRuntimeData[1].nStatus = 1;
    CamOsSpinInit(pvVar1);
    CamOsTsemInit(&_gaRuntimeData[1].tSleep,0);
    _gaRuntimeData[1].eStream = PCM_STREAM_PLAYBACK;
    HalAudDmaIntEnable(AUD_DMA_READER1,0,0);
}

void DrvAudDeInit(void)
{
    HalAudMainDeInit();
}

BOOL DrvAudConfigI2s(AudI2sIf_e eI2sIf, AudI2sCfg_t *ptI2sCfg)
{
    bool bVar1;
    BOOL BVar2;
    BOOL BVar3;
    BOOL BVar4;
    BOOL BVar5;
    BOOL BVar6;
    BOOL BVar7;
    BOOL BVar8;
    BOOL (*p_Var9)(void *);
    AudI2s_e eI2s;
    BOOL BVar10;

    if ((int)eI2sIf >= card.num_i2sIfs)
    {
        BVar10 = 0;
        CamOsPrintf("[AUDIO ERROR]In function %s, I2S If Id = %d, Error !\n", __FUNCTION__, eI2sIf);
    }
    else
    {
        eI2s = (card.i2sIfs[eI2sIf].info)->i2s;
        BVar10 = HalAudI2sSetFmt(eI2s,ptI2sCfg->eFormat);
        BVar2 = HalAudI2sSetTdmMode(eI2s,ptI2sCfg->eMode);
        BVar3 = HalAudI2sSetMsMode(eI2s,ptI2sCfg->eMsMode);
        BVar4 = HalAudI2sSetWidth(eI2s,ptI2sCfg->eWidth);
        BVar5 = HalAudI2sSetChannel(eI2s,ptI2sCfg->nChannelNum);
        BVar6 = HalAudI2sSetWireMode(eI2s,ptI2sCfg->eWireMode);
        BVar7 = HalAudI2sSetMck(eI2s,ptI2sCfg->eMck);
        BVar8 = HalAudI2sSetTdmDetails(eI2s);
        BVar10 = BVar3 & BVar2 & BVar10 & BVar8 & BVar4 & BVar5 & BVar6 & BVar7 & 1;
        if (((card.i2sIfs[eI2sIf].op != NULL) && (p_Var9 = (card.i2sIfs[eI2sIf].op)->CfgI2sIfPrivateCb, p_Var9 != NULL) ) && (ptI2sCfg->pPriData != NULL))
        {
            BVar2 = (*p_Var9)(ptI2sCfg->pPriData);
            BVar10 = BVar10 & BVar2;
        }
        bVar1 = ptI2sCfg->eMsMode == AUD_I2S_MSMODE_MASTER;
        if (bVar1)
        {
            BVar2 = HalAudI2sSetRate(eI2s,ptI2sCfg->eRate);
            BVar10 = BVar10 & BVar2;
        }
        _gbI2sMaster[eI2sIf] = (u32)bVar1;
    }
    return BVar10;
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

    if (_gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_INIT && _gaRuntimeData[eDmaChannel].nStatus != PCM_STATUS_SETUP)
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
    nPeriodSize = (eDmaChannel < AUD_DMA_READER1) ? ptParam->nPeriodSize ? (ptParam->nPeriodSize + 64) : 0 : ptParam->nPeriodSize;
    nMchExt[eDmaChannel] = ptParam->nChannels;
    bRet &= _AudDmaInitChannel(eDmaChannel, ptParam->pDmaBuf, ptParam->nPhysDmaAddr, ptParam->nBufferSize, ptParam->nChannels, eBitWidth, nPeriodSize);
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
                        nMchExt[eDmaChannel] = nNumMchCh;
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
        return bRet;
    _gaDmaParam[eDmaChannel] = *ptParam;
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
            CamOsMemRelease(ptPcmData);
            _gaRuntimeData[eDmaChannel].pPrivateData = NULL;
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
            goto fail;
    }

    bRet &= _AudDmaSetRate(eDmaChannel, eSampleRate);

    if (bRet == FALSE)
        goto fail;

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

fail:
    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
        DrvAudApiIrqFree(&_gaRuntimeData[eDmaChannel]);
    CamOsMemRelease(ptPcmData);
    _gaRuntimeData[eDmaChannel].pPrivateData = NULL;
    return FALSE;
}

BOOL DrvAudPrepareDma(AudDmaChn_e eDmaChannel)
{
    BOOL BVar1;
    void *pvVar2;

    if (_gaRuntimeData[eDmaChannel].nStatus != 4 && _gaRuntimeData[eDmaChannel].nStatus != 0x20)
    {
        BVar1 = 0;
        CamOsPrintf("[AUDIO ERROR]%s status error!\n", __FUNCTION__);
    }
    else
    {
        pvVar2 = _gaRuntimeData[eDmaChannel].pPrivateData;
        BVar1 = HalAudDmaReset(eDmaChannel);
        _gaRuntimeData[eDmaChannel].nState = 5;
        BVar1 = BVar1 & 1;
        _gaRuntimeData[eDmaChannel].nRemainCount = 0;
        *(u32 *)((int)pvVar2 + 0x2c) = 0;
        memset(*(void **)((int)pvVar2 + 0x18),0,*(u32 *)((int)pvVar2 + 0x20));
        _gaRuntimeData[eDmaChannel].nStatus = 8;
    }
    return BVar1;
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
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_RUNNING;
    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
        HalAudDmaIntEnable(eDmaChannel, TRUE, FALSE);
    return bRet;
}

BOOL DrvAudStopDma(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);
    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
        bRet &= HalAudDmaIntEnable(eDmaChannel, FALSE, FALSE);
    bRet &= _AudDmaStopChannel(eDmaChannel);
    if (bRet)
        _gaRuntimeData[eDmaChannel].nStatus = PCM_STATUS_OPEN;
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

    if (_gaRuntimeData[eDmaChannel].bEnableIrq && _gaRuntimeData[eDmaChannel].pPrivateData)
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
    return (u32)(_gaRuntimeData[eDmaChannel].nStatus == 0x20);
}

s32 DrvAudWritePcm(AudDmaChn_e eDmaChannel, void *pWrBuffer, u32 nSize, BOOL bBlock)
{
    u16 uVar1;
    u16 uVar2;
    u32 uVar3;
    U32 UVar4;
    u32 uVar5;
    u32 nHwoff;
    int iVar6;
    s32 sVar7;
    u32 nPos;
    PcmRuntimeData_t *ptRuntimeData;
    void *pvVar8;
    bool bVar9;
    u64 uVar10;
    u32 local_2c[2];

    if (nSize == 0)
    {
        return 0;
    }
    ptRuntimeData = _gaRuntimeData + eDmaChannel;
    pvVar8 = _gaRuntimeData[eDmaChannel].pPrivateData;
    uVar1 = _gaRuntimeData[eDmaChannel].nFrameBits;
    CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
    uVar2 = _gaRuntimeData[eDmaChannel].nStatus;
    if (uVar2 == 0x20)
    {
        nPos = 0;
LAB_00010d62:
        sVar7 = -0x20;
        goto LAB_00010cee;
    }
    if (uVar2 < 0x21)
    {
        if (uVar2 != 8)
        {
            bVar9 = uVar2 == 0x10;
            goto LAB_00010c5c;
        }
    }
    else
    {
        bVar9 = uVar2 == 0x40;
LAB_00010c5c:
        if (!bVar9)
        {
            nPos = 0;
            sVar7 = -0x4d;
            goto LAB_00010cee;
        }
    }
    uVar3 = ((u32)(nSize) / (u32)((u32)(uVar1 >> 3)));
    CamOsSpinLockIrqSave((void *)((int)pvVar8 + 0x30));
    UVar4 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar8 + 0x14));
    uVar5 = ((u32)(UVar4 + _gaRuntimeData[*(u16 *)((int)pvVar8 + 0x14)].nRemainCount) / (u32)((u32)(_gaRuntimeData[*(u16 *)((int)pvVar8 + 0x14)].nHwFrameBits >> 3)));
    iVar6 = *(int *)((int)pvVar8 + 0x24);
    nPos = 0;
    CamOsSpinUnlockIrqRestore((void *)((int)pvVar8 + 0x30));
    sVar7 = 0;
    local_2c[0] = iVar6 - uVar5;
    while (0 < (int)uVar3)
    {
        if (local_2c[0] == 0)
        {
            if (bBlock == 0)
            {
                sVar7 = -0xb;
                break;
            }
            sVar7 = _WaitForAvail(ptRuntimeData,(PcmFrames_t *)local_2c);
            if (sVar7 < 0) break;
        }
        iVar6 = *(int *)((int)pvVar8 + 0x24);
        uVar10 = (((u64)(u32)((int)(*(int *)((int)pvVar8 + 0x2c)) % (int)(iVar6)) << 32) | (u32)((int)(*(int *)((int)pvVar8 + 0x2c)) / (int)(iVar6)));
        nHwoff = (u32)(uVar10 >> 0x20);
        uVar5 = iVar6 - nHwoff;
        if ((int)local_2c[0] <= (int)uVar5)
        {
            uVar5 = local_2c[0];
        }
        if ((int)uVar3 <= (int)uVar5)
        {
            uVar5 = uVar3;
        }
        if (uVar5 == 0)
        {
            sVar7 = -0x16;
            break;
        }
        CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
        sVar7 = _AudDmaKernelCopy(ptRuntimeData,nHwoff,pWrBuffer,nSize,nPos,uVar5);
        CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
        if (sVar7 < 0) break;
        if (_gaRuntimeData[eDmaChannel].nStatus == 0x20) goto LAB_00010d62;
        nPos = nPos + uVar5;
        uVar3 = uVar3 - uVar5;
        iVar6 = nHwoff + uVar5;
        if (*(int *)((int)pvVar8 + 0x24) <= iVar6)
        {
            iVar6 = iVar6 - *(int *)((int)pvVar8 + 0x24);
        }
        *(int *)((int)pvVar8 + 0x2c) = iVar6;
        local_2c[0] = local_2c[0] - uVar5;
    }
LAB_00010cee:
    CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
    if (-1 < sVar7)
    {
        sVar7 = nPos * (_gaRuntimeData[eDmaChannel].nFrameBits >> 3);
    }
    return sVar7;
}

s32 DrvAudReadPcm(AudDmaChn_e eDmaChannel, void *pRdBuffer, u32 nSize, BOOL bBlock, u64 *puAiPts)
{
    u16 uVar2;
    s64 lVar3;
    U32 UVar4;
    u32 uVar5;
    u32 uVar6;
    u32 nHwoff;
    u32 uVar7;
    s32 sVar8;
    PcmRuntimeData_t *ptRuntimeData;
    int iVar10;
    void *p0;
    bool bVar11;
    int local_4c;
    u32 local_34;
    CamOsTimespec_t stTime;

    if (nSize == 0)
        return 0;
    ptRuntimeData = _gaRuntimeData + eDmaChannel;
    CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
    uVar2 = _gaRuntimeData[eDmaChannel].nStatus;
    if (uVar2 != 0x20)
    {
        if (uVar2 >= 0x21)
        {
            bVar11 = uVar2 == 0x40;
        LAB_00010dc6:
            if (!bVar11)
            {
                uVar7 = 0;
                sVar8 = -0x4d;
                CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
                if (-1 >= sVar8)
                    return sVar8;
                return uVar7 * (_gaRuntimeData[eDmaChannel].nFrameBits >> 3);
            }
        }
        else if (uVar2 != 8)
        {
            bVar11 = uVar2 == 0x10;
            goto LAB_00010dc6;
        }
        p0 = (void *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x30);
        CamOsSpinLockIrqSave(p0);
        UVar4 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x14));
        uVar5 = ((u32)(UVar4 - _gaRuntimeData[*(u16 *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x14)].nRemainCount) / (u32)((u32)(_gaRuntimeData[*(u16 *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x14)].nHwFrameBits >> 3)));
        CamOsSpinUnlockIrqRestore(p0);
        if (_gaRuntimeData[*(u16 *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x14)].nRemainCount != 0)
            CamOsPrintf("[AUDIO ERROR]remain %u\n", _gaRuntimeData[*(u16 *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x14)].nRemainCount);
        local_34 = uVar5;
        CamOsSpinLockIrqSave(p0);
        UVar4 = HalAudDmaGetRawLevelCnt((u32)*(u16 *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x14));
        uVar7 = _gaRuntimeData[*(u16 *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x14)].nRemainCount;
        uVar2 = _gaRuntimeData[*(u16 *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x14)].nHwFrameBits;
        CamOsSpinUnlockIrqRestore(p0);
        CamOsGetMonotonicTime(&stTime);
        uVar5 = _gaDmaParam[eDmaChannel].nSampleRate;
        if (uVar5 != 0)
        {
            lVar3 = (u64)stTime.nSec * 1000000 + (u64)stTime.nNanoSec / 1000;
            uVar6 = ((u32)(UVar4 - uVar7) / (u32)((u32)(uVar2 >> 3)));
            uVar5 = ((u32)(uVar6 * 1000000) / (u32)(uVar5));
            local_4c = (int)((u64)lVar3 >> 0x20);
            if (local_4c == 0 && ((u32)lVar3) < uVar5)
                goto LAB_00010e92;
            *(u32 *)puAiPts = ((u32)lVar3) - uVar5;
            *(u32 *)((int)puAiPts + 4) = local_4c - (u32)(((u32)lVar3) < uVar5);
        }
        else
        {
        LAB_00010e92:
            *(u32 *)puAiPts = 0;
            *(u32 *)((int)puAiPts + 4) = 0;
        }
        uVar7 = 0;
        uVar5 = ((u32)(nSize) / (u32)((u32)(_gaRuntimeData[eDmaChannel].nFrameBits >> 3)));
        sVar8 = 0;
        while (0 < (int)uVar5)
        {
            if (local_34 == 0)
            {
                if (bBlock == 0)
                {
                    sVar8 = -0xb;
                    break;
                }
                sVar8 = _WaitForAvail(ptRuntimeData,(PcmFrames_t *)&local_34);
                if (sVar8 < 0)
                    break;
            }
            iVar10 = *(int *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x24);
            nHwoff = (u32)(((((u64)(u32)((int)(*(int *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x2c)) % (int)(iVar10)) << 32) | (u32)((int)(*(int *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x2c)) / (int)(iVar10)))) >> 0x20);
            uVar6 = iVar10 - nHwoff;
            if ((int)local_34 <= (int)uVar6)
                uVar6 = local_34;
            if ((int)uVar5 <= (int)uVar6)
                uVar6 = uVar5;
            if (uVar6 == 0)
            {
                sVar8 = -0x16;
                break;
            }
            CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
            sVar8 = _AudDmaKernelCopy(ptRuntimeData,nHwoff,pRdBuffer,nSize,uVar7,uVar6);
            CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
            if (sVar8 < 0)
                break;
            if (_gaRuntimeData[eDmaChannel].nStatus == 0x20)
            {
                sVar8 = -0x20;
                CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
                if (-1 < sVar8)
                    return uVar7 * (_gaRuntimeData[eDmaChannel].nFrameBits >> 3);
                return sVar8;
            }
            iVar10 = uVar6 + nHwoff;
            uVar7 = uVar7 + uVar6;
            uVar5 = uVar5 - uVar6;
            if (*(int *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x24) <= iVar10)
                iVar10 = iVar10 - *(int *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x24);
            *(int *)((int)_gaRuntimeData[eDmaChannel].pPrivateData + 0x2c) = iVar10;
            local_34 = local_34 - uVar6;
        }
        CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
        if (-1 >= sVar8)
            return sVar8;
        return uVar7 * (_gaRuntimeData[eDmaChannel].nFrameBits >> 3);
    }
    uVar7 = 0;
    sVar8 = -0x20;
    CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
    if (-1 >= sVar8)
        return sVar8;
    return uVar7 * (_gaRuntimeData[eDmaChannel].nFrameBits >> 3);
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

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= HalAud2Hdmi(bEnable);

    return bRet;
}

