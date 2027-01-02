#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_audio_common.h"
#include "../../../hal/common/hal_audio_config.h"
#include "../../../hal/infinity6b0/pub/hal_audio_types.h"
#include "../../../hal/common/hal_audio_api.h"
#include "../../inc/drv_audio.h"
#include "../../inc/drv_audio_api.h"
#include "../../inc/drv_audio_pri.h"
#include "../../../hal/infinity6b0/pub/hal_audio_reg.h"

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

static inline PcmFrames_t _BytesToHwFrames(PcmRuntimeData_t *pRtd, unsigned int size);
static inline unsigned int _FramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size);
static inline unsigned int _HwFramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size);
static inline BOOL _AudDmaSetRate(AudDmaChn_e eDma, AudRate_e eRate);
static inline BOOL _AudDmaStartChannel(AudDmaChn_e eDmaChannel);
static BOOL _AudDmaStopChannel(AudDmaChn_e eDmaChannel);
static int _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail);
int _AudDmaWrCopyI16(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
int _AudDmaWrCopyI32(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
int _AudDmaWrCopyN16(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
int _AudDmaWrCopyN32(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
int _AudDmaRdCopyI16(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
int _AudDmaRdCopyI32(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
int _AudDmaRdCopyN16(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
int _AudDmaRdCopyN32(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
int _AudDmaKernelCopy(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames);
static BOOL _DrvAudAoAmpEnable(BOOL bEnable);
void DrvAudInit(void);
void DrvAudDeInit(void);
BOOL DrvAudConfigI2s(AudI2sIf_e eI2sIf, AudI2sCfg_t *ptI2sCfg);
BOOL DrvAudEnableI2s(AudI2sIf_e eI2sIf, BOOL bEnable);
BOOL DrvAudSetMux(AudMux_e eMux, unsigned char nChoice);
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
int DrvAudWritePcm(AudDmaChn_e eDmaChannel, void *pWrBuffer, unsigned int nSize, BOOL bBlock);
int DrvAudReadPcm(AudDmaChn_e eDmaChannel, void *pRdBuffer, unsigned int nSize, BOOL bBlock, long long unsigned int *puAiPts);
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
BOOL DrvAudEnableHdmi(BOOL bEnable);

PcmRuntimeData_t _gaRuntimeData[2];

DmaParam_t _gaDmaParam[2];

static BOOL _gbI2sMaster[2];

int nMchExt[2];

static inline PcmFrames_t _BytesToHwFrames(PcmRuntimeData_t *pRtd, unsigned int size)
{
    return size / (pRtd->nHwFrameBits >> 3);
}

static inline unsigned int _FramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size)
{
    return size * (pRtd->nFrameBits >> 3);
}

static inline unsigned int _HwFramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size)
{
    return size * (pRtd->nHwFrameBits >> 3);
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

static BOOL _AudDmaStopChannel(AudDmaChn_e eDmaChannel)
{
    BOOL bRet = TRUE;
    PcmDmaData_t *ptDmaData = _gaRuntimeData[eDmaChannel].pPrivateData;

    AUD_PRINTF(AUD_DBG_LEVEL_TRACE, "in %s\n", __FUNCTION__);

    bRet &= HalAudDmaEnable(eDmaChannel, FALSE);
    bRet &= HalAudDmaReset(eDmaChannel);

    ptDmaData->tAecInfo.nStartPts = 0;

    return bRet;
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

int _AudDmaWrCopyI16(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u8 *pHwbufPtr = ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    u8 *pBufPtr = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    memcpy(pBufPtr, pHwbufPtr, _FramesToBytes(ptRuntimeData, tFrames));

    return 0;
}

int _AudDmaWrCopyI32(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = ptRuntimeData->pPrivateData;
    u8 *pHwbufPtr = ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    u8 *pBufPtr = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    memcpy(pBufPtr, pHwbufPtr, _FramesToBytes(ptRuntimeData, tFrames));

    return 0;
}

int _AudDmaWrCopyN16(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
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

int _AudDmaWrCopyN32(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
{
    return 0;
}

int _AudDmaRdCopyI16(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
{
    u16 uVar1;
    int iVar2;
    u8 *puVar3;
    u32 uVar4;
    int iVar5;

    iVar2 = (ptRuntimeData->nHwFrameBits >> 3) * nHwoff + *(int *)((int)ptRuntimeData->pPrivateData + 0x18);
    puVar3 = pBuf + (ptRuntimeData->nFrameBits >> 3) * nPos;
    uVar1 = _gaDmaParam[*(u16 *)((int)ptRuntimeData->pPrivateData + 0x14)].nChannels;
    iVar5 = (u32)uVar1 * 2;
    for (; 0 < tFrames; tFrames = tFrames + -1)
    {
        for (uVar4 = 0; uVar4 < uVar1; uVar4 = uVar4 + 1)
        {
            *(u16 *)(iVar2 + uVar4 * 2) = *(u16 *)(puVar3 + uVar4 * 2);
        }
        puVar3 = puVar3 + iVar5;
        iVar2 = iVar2 + iVar5;
    }
    return 0;
}

int _AudDmaRdCopyI32(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
{
    return 0;
}

int _AudDmaRdCopyN16(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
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

int _AudDmaRdCopyN32(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
{
    return 0;
}

int _AudDmaKernelCopy(struct PcmRuntimeData *ptRuntimeData, unsigned int nHwoff, unsigned char *pBuf, unsigned int nBufSize, unsigned int nPos, PcmFrames_t tFrames)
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
        CamOsSpinLockIrqSave((void *)((int)pvVar4 + 0x30));
        if ((uVar1 == ptRuntimeData->nState) || (ptRuntimeData->nState != 0))
        {
            CamOsMiuPipeFlush();
            UVar2 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar4 + 0x14));
            UVar3 = HalAudDmaTrigLevelCnt ((u32)*(u16 *)((int)pvVar4 + 0x14), (u32)(ptRuntimeData->nHwFrameBits >> 3) * tFrames + ptRuntimeData->nRemainCount);
            if (ptRuntimeData->nState == 0)
            {
                HalAudDmaClearInt((u32)*(u16 *)((int)pvVar4 + 0x14));
                ptRuntimeData->nState = 4;
            }
            if ((*(int *)((int)pvVar4 + 0x20) - *(int *)((int)pvVar4 + 0x28) * (u32)(ptRuntimeData->nHwFrameBits >> 3) <= UVar3 + UVar2) && (ptRuntimeData->nStatus == 0x10))
            {
                ptRuntimeData->nState = 4;
                HalAudDmaIntEnable((u32)*(u16 *)((int)pvVar4 + 0x14),1,0);
            }
            if (*(u32 *)((int)pvVar4 + 0x20) < UVar3 + UVar2)
            {
                CamOsPrintf("[AUDIO ERROR]l:%u, t:%u, size %u!!!\n",UVar2,UVar3, tFrames * (u32)(ptRuntimeData->nHwFrameBits >> 3));
            }
            ptRuntimeData->nRemainCount = ((u32)(ptRuntimeData->nHwFrameBits >> 3) * tFrames + ptRuntimeData->nRemainCount) - UVar3;
        }
    }
    else
    {
        if (ptRuntimeData->eStream != PCM_STREAM_CAPTURE)
        {
            return 0;
        }
        (*ptRuntimeData->copy)(ptRuntimeData,nHwoff,pBuf,nBufSize,nPos,tFrames);
        CamOsSpinLockIrqSave((void *)((int)pvVar4 + 0x30));
        if ((uVar1 == ptRuntimeData->nState) || (ptRuntimeData->nState != 3))
        {
            UVar2 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar4 + 0x14));
            UVar3 = HalAudDmaTrigLevelCnt ((u32)*(u16 *)((int)pvVar4 + 0x14), (u32)(ptRuntimeData->nHwFrameBits >> 3) * tFrames + ptRuntimeData->nRemainCount);
            if (ptRuntimeData->nState == 3)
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
            {
                CamOsPrintf("[AUDIO ERROR]l:%u, t:%u, size %u!!!\n",UVar2,UVar3, tFrames * (u32)(ptRuntimeData->nHwFrameBits >> 3));
            }
            ptRuntimeData->nRemainCount = ((u32)(ptRuntimeData->nHwFrameBits >> 3) * tFrames + ptRuntimeData->nRemainCount) - UVar3;
        }
    }
    CamOsSpinUnlockIrqRestore((void *)((int)pvVar4 + 0x30));
    return 0;
}

static BOOL _DrvAudAoAmpEnable(BOOL bEnable)
{
    DrvAudApiAoAmpEnable(bEnable);
    return 1;
}

void DrvAudInit(void)
{
    u32 nAddr;

    DrvAudApiDtsInit();
    DrvAudApiIrqInit();
    DrvAudApiIrqSetDmaStopCb(_AudDmaStopChannel);
    HalAudSetAoAmpCb(_DrvAudAoAmpEnable);
    DrvAudApiAoAmpCtrlInit();
    nAddr = DrvAudApiIoAddress(0x1f000000);
    HalBachSysSetBankBaseAddr(nAddr);
    HalAudMainInit();
    _gbI2sMaster[0] = 1;
    _gbI2sMaster[1] = 1;
    __memzero(_gaRuntimeData,0x78);
    _gaRuntimeData[0].nStatus = 1;
    CamOsSpinInit(&_gaRuntimeData[0].tPcmLock);
    CamOsTsemInit(&_gaRuntimeData[0].tSleep,0);
    _gaRuntimeData[0].eStream = PCM_STREAM_CAPTURE;
    __memzero(_gaRuntimeData + 1,0x78);
    _gaRuntimeData[1].nStatus = 1;
    CamOsSpinInit(&_gaRuntimeData[1].tPcmLock);
    CamOsTsemInit(&_gaRuntimeData[1].tSleep,0);
    _gaRuntimeData[1].eStream = PCM_STREAM_PLAYBACK;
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

    bRet &= HalAudI2sSetFmt(eI2s, ptI2sCfg->eFormat);
    bRet &= HalAudI2sSetTdmMode(eI2s, ptI2sCfg->eMode);
    bRet &= HalAudI2sSetMsMode(eI2s, ptI2sCfg->eMsMode);
    bRet &= HalAudI2sSetWidth(eI2s, ptI2sCfg->eWidth);
    bRet &= HalAudI2sSetChannel(eI2s, ptI2sCfg->nChannelNum);
    bRet &= HalAudI2sSetWireMode(eI2s, ptI2sCfg->eWireMode);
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

BOOL DrvAudSetMux(AudMux_e eMux, unsigned char nChoice)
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
    char *a0;
    BOOL BVar2;
    u32 uVar3;
    AudMchSet_e AVar4;
    u32 uVar5;
    u32 *puVar6;
    u16 uVar8;
    u32 a3;
    U32 nOverrunTh;
    AudMchSet_e AVar10;
    AudMchSet_e *pAVar11;
    U32 nBufSize;
    int *mch_sel;

    pAVar11 = ptParam->private;
    if ((u16)(_gaRuntimeData[eDmaChannel].nStatus - 1) < 2)
    {
        if ((ptParam->nBitWidth == 0x10) || (ptParam->nBitWidth == 0x20))
        {
            nOverrunTh = ptParam->nPeriodSize;
            if ((eDmaChannel == AUD_DMA_WRITER1) && (nOverrunTh != 0))
                nOverrunTh = nOverrunTh + 0x40;
            nBufSize = ptParam->nBufferSize;
            nMchExt[eDmaChannel] = (u32)ptParam->nChannels;
            BVar2 = HalAudDmaSetPhyAddr(eDmaChannel,ptParam->nPhysDmaAddr,nBufSize);
            if (eDmaChannel < AUD_DMA_NUM)
            {
                if (eDmaChannel == AUD_DMA_WRITER1)
                {
                    uVar3 = HalAudDmaWrSetThreshold(AUD_DMA_WRITER1,nOverrunTh);
                    _gaRuntimeData[0].bEnableIrq = 1;
                }
                else
                {
                    uVar3 = HalAudDmaRdSetThreshold(AUD_DMA_READER1,nBufSize - nOverrunTh);
                    _gaRuntimeData[1].bEnableIrq = 1;
                }
                uVar3 = uVar3 & BVar2 & 1;
                if (pAVar11 == NULL)
                {
                LAB_000107a0:
                    if (uVar3 == 0)
                        return 0;
                    _gaDmaParam[eDmaChannel] = *ptParam;
                    uVar8 = ptParam->nBitWidth * (short)nMchExt[eDmaChannel];
                    _gaRuntimeData[eDmaChannel].nFrameBits = uVar8;
                    _gaRuntimeData[eDmaChannel].nHwFrameBits = uVar8;
                    _gaRuntimeData[eDmaChannel].nStatus = 2;
                    return 1;
                }
            }
            else
            {
                if (pAVar11 == NULL)
                    return 0;
                uVar3 = 0;
            }
            puVar6 = (u32 *)pAVar11[1];
            if (puVar6 != NULL && (AVar10 = pAVar11[2], (int)AVar10 >= 1))
            {
                a3 = (u32)ptParam->nChannels;
                AVar4 = AUD_MCH_SET_W1;
                do
                {
                    if (a3 == *puVar6)
                    {
                        uVar5 = puVar6[1];
                        mch_sel = (int *)puVar6[2];
                        nMchExt[eDmaChannel] = (a3 == 1) ? (int)uVar5 / 2 : uVar5;
                        if ((int)AVar4 >= (int)AVar10)
                            break;
                        BVar2 = HalAudDmaWrConfigMch(*pAVar11,(U16)uVar5,pAVar11[3],mch_sel);
                        uVar3 = BVar2 & uVar3;
                        goto LAB_000107a0;
                    }
                    AVar4 = AVar4 + AUD_MCH_SET_NUM;
                    puVar6 = puVar6 + 3;
                } while (AVar4 != AVar10);
                CamOsPrintf("[AUDIO ERROR]in %s, DMA channel = %d, no find matched mch_bind ! ptParam->nChannels = %d\n", __FUNCTION__, eDmaChannel, a3);
                return 0;
            }
            CamOsPrintf("[AUDIO ERROR]in %s, DMA channel = %d, no define mch_bind !\n", __FUNCTION__, eDmaChannel);
            return 0;
        }
        a0 = "[AUDIO ERROR]%s bitwidth not support\n";
    }
    else
        a0 = "[AUDIO ERROR]%s error status\n";
    CamOsPrintf(a0,__FUNCTION__);
    return 0;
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

    pvVar2 = _gaRuntimeData[eDmaChannel].pPrivateData;
    if ((_gaRuntimeData[eDmaChannel].nStatus != 4) && (_gaRuntimeData[eDmaChannel].nStatus != 0x20))
    {
        CamOsPrintf("[AUDIO ERROR]%s status error!\n", __FUNCTION__);
        return 0;
    }
    BVar1 = HalAudDmaReset(eDmaChannel);
    _gaRuntimeData[eDmaChannel].nRemainCount = 0;
    _gaRuntimeData[eDmaChannel].nState = 0;
    *(u32 *)((int)pvVar2 + 0x2c) = 0;
    if (*(u32 *)((int)pvVar2 + 0x20) != 0)
        __memzero(*(void **)((int)pvVar2 + 0x18),*(u32 *)((int)pvVar2 + 0x20));
    _gaRuntimeData[eDmaChannel].nStatus = 8;
    return BVar1 & 1;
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

    if (_gaRuntimeData[eDmaChannel].bEnableIrq)
        bRet = HalAudDmaIntEnable(eDmaChannel, 0, 0);
    bRet &= _AudDmaStopChannel(eDmaChannel);
    if (bRet)
        _gaRuntimeData[eDmaChannel].nStatus = 4;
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

int DrvAudWritePcm(AudDmaChn_e eDmaChannel, void *pWrBuffer, unsigned int nSize, BOOL bBlock)
{
    u16 uVar1;
    u16 uVar2;
    u32 uVar3;
    U32 UVar4;
    u32 uVar5;
    u32 nHwoff;
    int iVar6;
    int iVar7;
    PcmRuntimeData_t *ptRuntimeData;
    void *pvVar8;
    u32 nPos;
    bool bVar9;
    u64 uVar10;
    u32 local_2c[2];

    pvVar8 = _gaRuntimeData[eDmaChannel].pPrivateData;
    if (nSize == 0)
    {
        return 0;
    }
    uVar1 = _gaRuntimeData[eDmaChannel].nFrameBits;
    ptRuntimeData = _gaRuntimeData + eDmaChannel;
    CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
    uVar2 = _gaRuntimeData[eDmaChannel].nStatus;
    if (uVar2 != 0x10)
    {
        if (uVar2 < 0x11)
        {
            bVar9 = uVar2 == 8;
        }
        else
        {
            if (uVar2 == 0x20)
            {
                nPos = 0;
LAB_00010d86:
                iVar6 = -0x20;
                goto LAB_00010d8a;
            }
            bVar9 = uVar2 == 0x40;
        }
        if (!bVar9)
        {
            nPos = 0;
            iVar6 = -0x4d;
            goto LAB_00010d8a;
        }
    }
    uVar3 = ((u32)(nSize) / (u32)((u32)(uVar1 >> 3)));
    CamOsSpinLockIrqSave((void *)((int)pvVar8 + 0x30));
    UVar4 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar8 + 0x14));
    uVar5 = ((u32)(UVar4 + _gaRuntimeData[*(u16 *)((int)pvVar8 + 0x14)].nRemainCount) / (u32)((u32)(_gaRuntimeData[*(u16 *)((int)pvVar8 + 0x14)].nHwFrameBits >> 3)));
    iVar7 = *(int *)((int)pvVar8 + 0x24);
    CamOsSpinUnlockIrqRestore((void *)((int)pvVar8 + 0x30));
    nPos = 0;
    iVar6 = 0;
    local_2c[0] = iVar7 - uVar5;
    while (0 < (int)uVar3)
    {
        if (local_2c[0] == 0)
        {
            if (bBlock == 0)
            {
                iVar6 = -0xb;
                break;
            }
            iVar6 = _WaitForAvail(ptRuntimeData,(PcmFrames_t *)local_2c);
            if (iVar6 < 0) break;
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
            iVar6 = -0x16;
            break;
        }
        CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
        iVar6 = _AudDmaKernelCopy(ptRuntimeData,nHwoff,pWrBuffer,nSize,nPos,uVar5);
        CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
        if (iVar6 < 0) break;
        if (_gaRuntimeData[eDmaChannel].nStatus == 0x20) goto LAB_00010d86;
        nPos = nPos + uVar5;
        uVar3 = uVar3 - uVar5;
        iVar7 = nHwoff + uVar5;
        if (*(int *)((int)pvVar8 + 0x24) <= iVar7)
        {
            iVar7 = iVar7 - *(int *)((int)pvVar8 + 0x24);
        }
        *(int *)((int)pvVar8 + 0x2c) = iVar7;
        local_2c[0] = local_2c[0] - uVar5;
    }
LAB_00010d8a:
    CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
    if (-1 < iVar6)
    {
        iVar6 = nPos * (_gaRuntimeData[eDmaChannel].nFrameBits >> 3);
    }
    return iVar6;
}

int DrvAudReadPcm(AudDmaChn_e eDmaChannel, void *pRdBuffer, unsigned int nSize, BOOL bBlock, long long unsigned int *puAiPts)
{
    u16 uVar1;
    u16 uVar2;
    s64 lVar3;
    U32 UVar4;
    u32 nHwoff;
    int iVar5;
    PcmRuntimeData_t *ptRuntimeData;
    void *pvVar6;
    void *p0;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    int iVar10;
    bool bVar11;
    u64 uVar12;
    u32 local_34;
    CamOsTimespec_t stTime;

    pvVar6 = _gaRuntimeData[eDmaChannel].pPrivateData;
    if (nSize == 0)
    {
        return 0;
    }
    uVar1 = _gaRuntimeData[eDmaChannel].nFrameBits;
    ptRuntimeData = _gaRuntimeData + eDmaChannel;
    CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
    uVar2 = _gaRuntimeData[eDmaChannel].nStatus;
    if (uVar2 != 0x10)
    {
        if (uVar2 < 0x11)
        {
            bVar11 = uVar2 == 8;
        }
        else
        {
            if (uVar2 == 0x20)
            {
                uVar8 = 0;
LAB_00010f96:
                iVar10 = -0x20;
                goto LAB_00010f9a;
            }
            bVar11 = uVar2 == 0x40;
        }
        if (!bVar11)
        {
            uVar8 = 0;
            iVar10 = -0x4d;
            goto LAB_00010f9a;
        }
    }
    p0 = (void *)((int)pvVar6 + 0x30);
    CamOsSpinLockIrqSave(p0);
    UVar4 = HalAudDmaGetLevelCnt((u32)*(u16 *)((int)pvVar6 + 0x14));
    uVar8 = ((u32)(UVar4 - _gaRuntimeData[*(u16 *)((int)pvVar6 + 0x14)].nRemainCount) / (u32)((u32)(_gaRuntimeData[*(u16 *)((int)pvVar6 + 0x14)].nHwFrameBits >> 3)));
    CamOsSpinUnlockIrqRestore(p0);
    if (_gaRuntimeData[*(u16 *)((int)pvVar6 + 0x14)].nRemainCount != 0)
    {
        CamOsPrintf("[AUDIO ERROR]remain %u\n", _gaRuntimeData[*(u16 *)((int)pvVar6 + 0x14)].nRemainCount);
    }
    local_34 = uVar8;
    CamOsSpinLockIrqSave(p0);
    UVar4 = HalAudDmaGetRawLevelCnt((u32)*(u16 *)((int)pvVar6 + 0x14));
    uVar8 = _gaRuntimeData[*(u16 *)((int)pvVar6 + 0x14)].nRemainCount;
    uVar2 = _gaRuntimeData[*(u16 *)((int)pvVar6 + 0x14)].nHwFrameBits;
    CamOsSpinUnlockIrqRestore(p0);
    CamOsGetMonotonicTime(&stTime);
    uVar9 = _gaDmaParam[eDmaChannel].nSampleRate;
    if (uVar9 == 0)
    {
LAB_00010ec8:
        *(u32 *)puAiPts = 0;
        *(u32 *)((int)puAiPts + 4) = 0;
    }
    else
    {
        lVar3 = (u64)stTime.nSec * 1000000 + (u64)stTime.nNanoSec / 1000;
        uVar7 = (u32)lVar3;
        iVar10 = (int)((u64)lVar3 >> 0x20);
        uVar8 = ((u32)(UVar4 - uVar8) / (u32)((u32)(uVar2 >> 3)));
        uVar8 = ((u32)(uVar8 * 1000000) / (u32)(uVar9));
        if (iVar10 == 0 && uVar7 < uVar8) goto LAB_00010ec8;
        *(u32 *)puAiPts = uVar7 - uVar8;
        *(u32 *)((int)puAiPts + 4) = iVar10 - (u32)(uVar7 < uVar8);
    }
    uVar8 = 0;
    iVar10 = 0;
    uVar9 = ((u32)(nSize) / (u32)((u32)(uVar1 >> 3)));
    while (0 < (int)uVar9)
    {
        if (local_34 == 0)
        {
            if (bBlock == 0)
            {
                iVar10 = -0xb;
                break;
            }
            iVar10 = _WaitForAvail(ptRuntimeData,(PcmFrames_t *)&local_34);
            if (iVar10 < 0) break;
        }
        iVar10 = *(int *)((int)pvVar6 + 0x24);
        uVar12 = (((u64)(u32)((int)(*(int *)((int)pvVar6 + 0x2c)) % (int)(iVar10)) << 32) | (u32)((int)(*(int *)((int)pvVar6 + 0x2c)) / (int)(iVar10)));
        nHwoff = (u32)(uVar12 >> 0x20);
        uVar7 = iVar10 - nHwoff;
        if ((int)local_34 <= (int)uVar7)
        {
            uVar7 = local_34;
        }
        if ((int)uVar9 <= (int)uVar7)
        {
            uVar7 = uVar9;
        }
        if (uVar7 == 0)
        {
            iVar10 = -0x16;
            break;
        }
        CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
        iVar10 = _AudDmaKernelCopy(ptRuntimeData,nHwoff,pRdBuffer,nSize,uVar8,uVar7);
        CamOsSpinLockIrqSave(&ptRuntimeData->tPcmLock);
        if (iVar10 < 0) break;
        if (_gaRuntimeData[eDmaChannel].nStatus == 0x20) goto LAB_00010f96;
        iVar5 = nHwoff + uVar7;
        uVar8 += uVar7;
        uVar9 -= uVar7;
        if (*(int *)((int)pvVar6 + 0x24) <= iVar5)
        {
            iVar5 -= *(int *)((int)pvVar6 + 0x24);
        }
        *(int *)((int)pvVar6 + 0x2c) = iVar5;
        local_34 -= uVar7;
    }
LAB_00010f9a:
    CamOsSpinUnlockIrqRestore(&ptRuntimeData->tPcmLock);
    if (-1 < iVar10)
    {
        iVar10 = uVar8 * (_gaRuntimeData[eDmaChannel].nFrameBits >> 3);
    }
    return iVar10;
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

BOOL DrvAudGetBufCurrDataLen(AudDmaChn_e eDmaChannel, unsigned int *len)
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

BOOL DrvAudGetStartPts(AudDmaChn_e eDmaChannel, long long unsigned int *pnPts)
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

