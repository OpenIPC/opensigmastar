#include <linux/errno.h>
#include <linux/kernel.h>
#include "MsTypes.h"
#include "cam_os_wrapper.h"
#include "mhal_audio_common.h"
#include "hal_audio_common.h"
#include "iford/hal_audio_sys.h"
#include "iford/hal_audio_types.h"
#include "drv_audio.h"
#include "drv_audio_pri.h"
#include "hal_audio_api.h"
#include "drv_audio_api.h"
#include "hal_audio_os_api.h"
#include "iford/hal_audio_reg.h"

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

PcmRuntimeData_t g_aRuntimeData[E_CHIP_AIO_DMA_TOTAL];
DmaParam_t       g_aDmaParam[E_CHIP_AIO_DMA_TOTAL];
static MI_BOOL      g_bI2sMaster[E_CHIP_AIO_I2S_TOTAL];

static PcmFrames_t _BytesToFrames(PcmRuntimeData_t *pRtd, MI_U32 size)
{
    return size / (pRtd->nFrameBits >> 3);
}

static PcmFrames_t _BytesToHwFrames(PcmRuntimeData_t *pRtd, MI_U32 size)
{
    return size / (pRtd->nHwFrameBits >> 3);
}

static MI_U32 _FramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size)
{
    return size * (pRtd->nFrameBits >> 3);
}

static MI_U32 _HwFramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size)
{
    return size * (pRtd->nHwFrameBits >> 3);
}

static PcmFrames_t _AudPcmPlaybackAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    MI_U32         nCurDmaLevelCount;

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
    MI_U32         nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetLevelCnt(pDmaData->nChnId);
    nCurDmaLevelCount -= g_aRuntimeData[pDmaData->nChnId].nRemainCount;
    tAvail = _BytesToHwFrames(&g_aRuntimeData[pDmaData->nChnId], nCurDmaLevelCount);
    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);
    return tAvail;
}

static MI_S32 _WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail)
{
    PcmDmaData_t *ptDmaData   = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_BOOL          bIsPlayback = (ptRuntimeData->eStream == E_PCM_STREAM_PLAYBACK) ? TRUE : FALSE;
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

static MI_S32 _AudDmaWrCopyI16(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_U8           *pHwbufPtr = (MI_U8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    MI_U8           *pBufPtr   = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    CamOsMemcpy(pBufPtr, pHwbufPtr, _FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static MI_S32 _AudDmaWrCopyI32(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_U8           *pHwbufPtr = (MI_U8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff);
    MI_U8           *pBufPtr   = pBuf + _FramesToBytes(ptRuntimeData, nPos);

    CamOsMemcpy(pBufPtr, pHwbufPtr, _FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static MI_S32 _AudDmaWrCopyN16(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_U16           nChannels = g_aDmaParam[ptDmaData->nChnId].nChannels;
    MI_U32           i;
    MI_S16          *pnInSample, *pnOutSample;
    MI_U32           nInterval = nBufSize / nChannels;

    pnInSample = (MI_S16 *)((MI_U8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        for (i = 0; i < nChannels; i++)
        {
            pnOutSample  = (MI_S16 *)(pBuf + nInterval * i + nPos * sizeof(MI_S16));
            *pnOutSample = pnInSample[i];
        }
        pnInSample += nChannels;
        nPos++;
        tFrames--;
    }

    return 0;
}

static MI_S32 _AudDmaWrCopyN32(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    return 0;
}

static MI_S32 _AudDmaRdCopyI16(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_S16          *pnInSample;
    MI_S16          *pnOutSample;

    pnOutSample = (MI_S16 *)((MI_U8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));
    pnInSample  = (MI_S16 *)(pBuf + _FramesToBytes(ptRuntimeData, nPos));

    CamOsMemcpy(pnOutSample, pnInSample, _FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static MI_S32 _AudDmaRdCopyI32(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    return 0;
}

static MI_S32 _AudDmaRdCopyN16(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_U16           nChannels = g_aDmaParam[ptDmaData->nChnId].nChannels;
    MI_S16          *pnInSample;
    MI_S16          *pnOutSample;
    MI_U32           nInterval = nBufSize / nChannels;
    MI_U32           i;
    MI_S32           nSampleValue;

    pnOutSample = (MI_S16 *)((MI_U8 *)ptDmaData->pDmaArea + _HwFramesToBytes(ptRuntimeData, nHwoff));

    while (tFrames > 0)
    {
        for (i = 0; i < nChannels; i++)
        {
            pnInSample     = (MI_S16 *)(pBuf + nInterval * i + nPos * sizeof(MI_S16));
            nSampleValue   = *pnInSample;
            pnOutSample[i] = (MI_S16)nSampleValue;
        }
        pnOutSample += nChannels;
        nPos++;
        tFrames--;
    }

    return 0;
}

static MI_S32 _AudDmaRdCopyN32(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    return 0;
}

static MI_S32 _AudDmaKernelCopy(struct PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_U32           nLevelCount;
    MI_U32           nTrigCount;
    MI_U32           nOldState = ptRuntimeData->nState;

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

static MI_S32 _DrvAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate)
{
    MI_S32 ret;

    ret = HalAudDmaSetRate(eAioDma, eRate);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

static MI_S32 _DrvAudDmaStartChannel(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32 ret;

    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        CamOsMiuPipeFlush();
    }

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

static MI_S32 _DrvAudDmaStopChannel(CHIP_AIO_DMA_e eAioDma)
{
    int ret;

    ret = HalAudDmaEnable(eAioDma, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MI_S32 DrvAudInit(void)
{
    int ret;
    MI_U16 i;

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
        CamOsMemset(&g_aRuntimeData[i], 0, sizeof(PcmRuntimeData_t));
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

MI_S32 DrvAudDeInit(void)
{
    int ret = 0;
    MI_U16 i;

    for (i = 0; i < E_CHIP_AIO_DMA_TOTAL; i++)
    {
        ret |= CamOsSpinDeinit(&g_aRuntimeData[i].tPcmLock);
        ret |= CamOsTsemDeinit(&g_aRuntimeData[i].tSleep);
    }

    ret |= HalAudMainDeInit();
    ret |= DrvAudApiIrqDeInit();
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MI_S32 DrvAudConfigI2s(CHIP_AIO_I2S_e eAioI2s, AudI2sCfg_t *ptI2sCfg)
{
    MI_S32      ret = 0;
    AUDIO_TDM_e eTdm;

    ret |= HalAudI2sSetWireMode(eAioI2s, ptI2sCfg->eWireMode);
    ret |= HalAudI2sSetFmt(eAioI2s, ptI2sCfg->eFormat);
    ret |= HalAudI2sSetTdmMode(eAioI2s, ptI2sCfg->enI2sMode);
    ret |= HalAudI2sSetMsMode(eAioI2s, ptI2sCfg->eMsMode);
    ret |= HalAudI2sSetWidth(eAioI2s, ptI2sCfg->enI2sWidth);
    ret |= HalAudI2sSetChannel(eAioI2s, ptI2sCfg->nChannelNum);

    if (ptI2sCfg->bDetailNeed == TRUE)
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                eTdm = E_AUDIO_TDM_RXA;
                break;
            case E_CHIP_AIO_I2S_RX_B:
                eTdm = E_AUDIO_TDM_RXB;
                break;
            case E_CHIP_AIO_I2S_TX_A:
                eTdm = E_AUDIO_TDM_TXA;
                break;
            case E_CHIP_AIO_I2S_TX_B:
                eTdm = E_AUDIO_TDM_TXB;
                break;
            default:
                goto details;
        }

        ret |= HalAudI2sSaveTdmWsPgm(eTdm, ptI2sCfg->bWsFmt);
        ret |= HalAudI2sSaveTdmWsInv(eTdm, ptI2sCfg->bWsInv);
        ret |= HalAudI2sSaveTdmBckInv(eTdm, ptI2sCfg->bBckInv);
        ret |= HalAudI2sSaveTdmShortFF(eTdm, ptI2sCfg->nShortFF);
        ret |= HalAudI2sSaveTdmWsWidth(eTdm, ptI2sCfg->nWsWidth);
    }

details:
    ret |= HalAudI2sSetTdmDetails(eAioI2s);
    ret |= HalAudI2sSetClkRef(eAioI2s, E_AUD_I2S_CLK_REF_I2S_TDM_RX);

    if (ptI2sCfg->eMsMode == E_AUD_I2S_MSMODE_MASTER)
    {
        HalAudSetBachPLL(ptI2sCfg->eMck, ptI2sCfg->eRate, ptI2sCfg->enI2sWidth, ptI2sCfg->nChannelNum);
        ret |= HalAudI2sSetMck(eAioI2s, ptI2sCfg->eMck);
        ret |= HalAudI2sSetRate(eAioI2s, ptI2sCfg->eRate);
    }

    g_bI2sMaster[eAioI2s] = (ptI2sCfg->eMsMode == E_AUD_I2S_MSMODE_MASTER) ? TRUE : FALSE;

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MI_S32 DrvAudEnableI2sNoneInput(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    int ret;

    if (eAioI2s >= E_CHIP_AIO_I2S_TOTAL)
    {
        return -1;
    }

    ret = HalAudI2sEnableNoneInput(eAioI2s, bEn);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

MI_S32 DrvAudEnableI2s(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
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

    ret = HalAudI2sOpenClkGate(eAioI2s, bEn);
    if (g_bI2sMaster[eAioI2s] == TRUE)
    {
        ret |= HalAudI2sEnableBck(eAioI2s, bEn);
    }

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

void DrvAudDirectDmaIsOnlyEvenCh(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh)
{
    g_aDmaParam[eAioDma].bIsOnlyEvenCh = bIsOnlyEvenCh;
}

MI_S32 DrvAudEnableAtop(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEn)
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

MI_S32 DrvAudConfigSrcInputClock(MI_U32 nRate)
{
    AudRate_e eRate;

    switch (nRate)
    {
        case 8000:
            eRate = E_AUD_RATE_8K;
            break;
        case 11000:
            eRate = E_AUD_RATE_11K;
            break;
        case 12000:
            eRate = E_AUD_RATE_12K;
            break;
        case 16000:
            eRate = E_AUD_RATE_16K;
            break;
        case 22000:
            eRate = E_AUD_RATE_22K;
            break;
        case 24000:
            eRate = E_AUD_RATE_24K;
            break;
        case 32000:
            eRate = E_AUD_RATE_32K;
            break;
        case 44000:
            eRate = E_AUD_RATE_44K;
            break;
        case 48000:
            eRate = E_AUD_RATE_48K;
            break;
        default:
            return -1;
    }

    return HalAudConfigSrcInputClock(eRate);
}

MI_S32 DrvAudConfigDmaParam(CHIP_AIO_DMA_e eAioDma, DmaParam_t *ptParam)
{
    int ret;
    MI_U32 nPeriodSize, nBufferSize;
    MI_U16 nThdValue;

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

    if (ptParam->nPeriodSize & 0xF)
    {
        return -1;
    }

    nThdValue = (nPeriodSize >> 4) - 1;
    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        ret = HalAudDmaAiSetThreshold(eAioDma, nPeriodSize);
        if ((nThdValue + 1) % 4)
        {
            return -1;
        }
        ret |= HalAudDmaThdValue(eAioDma, nThdValue);
        g_aRuntimeData[eAioDma].nOriginalThdValue = (ptParam->nPeriodSize >> 4) - 1;
    }
    else
    {
        ret = HalAudDmaAoSetThreshold(eAioDma, nBufferSize - nPeriodSize);
        ret |= HalAudDmaThdValue(eAioDma, nThdValue);
    }

    if (ret != 0)
    {
        return -1;
    }

    g_aRuntimeData[eAioDma].bEnableIrq = TRUE;
    CamOsMemcpy(&g_aDmaParam[eAioDma], ptParam, sizeof(DmaParam_t));
    g_aRuntimeData[eAioDma].nFrameBits   = ptParam->nChannels * ptParam->nBitWidth;
    g_aRuntimeData[eAioDma].nHwFrameBits = ptParam->nChannels * ptParam->nBitWidth;
    g_aRuntimeData[eAioDma].nStatus      = PCM_STATUS_SETUP;
    return 0;
}

MI_U32 DrvAudGetDmaSampleRate(CHIP_AIO_DMA_e eAioDma)
{
    return g_aDmaParam[eAioDma].nSampleRate;
}

MI_S32 DrvAudOpenDma(CHIP_AIO_DMA_e eAioDma)
{
    int           ret;
    PcmDmaData_t *ptPcmData;
    MI_U8            szName[20];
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

    CamOsSnprintf((char *)szName, sizeof(szName), "aio_dma%d", (MI_S16)eAioDma);
    CamOsMemcpy(ptPcmData->szName, szName, CamOsStrlen((char *)szName));
    ptPcmData->nChnId      = eAioDma;
    ptPcmData->pDmaArea    = g_aDmaParam[eAioDma].pDmaBuf;
    ptPcmData->tDmaAddr    = g_aDmaParam[eAioDma].nPhysDmaAddr;
    ptPcmData->nBufBytes   = g_aDmaParam[eAioDma].nBufferSize;
    ptPcmData->tBufSize    = _BytesToHwFrames(&g_aRuntimeData[eAioDma], g_aDmaParam[eAioDma].nBufferSize);
    ptPcmData->tPeriodSize = _BytesToHwFrames(&g_aRuntimeData[eAioDma], g_aDmaParam[eAioDma].nPeriodSize);
    ptPcmData->tApplPtr    = 0;
    CamOsMemset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);
    CamOsSpinInit(&ptPcmData->tLock);

    g_aRuntimeData[eAioDma].pPrivateData = ptPcmData;

    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        ret = DrvAudApiIrqRequest((char *)ptPcmData->szName, &g_aRuntimeData[eAioDma]);
        if (ret != 0)
        {
            return -1;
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
            return -1;
    }

    ret = _DrvAudDmaSetRate(eAioDma, eSampleRate);
    if (ret != 0)
    {
        return -1;
    }

    if (g_aDmaParam[eAioDma].nBitWidth == 16)
    {
        if (g_aDmaParam[eAioDma].nInterleaved)
        {
            if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
            {
                g_aRuntimeData[eAioDma].copy = _AudDmaRdCopyI16;
            }
            else
            {
                g_aRuntimeData[eAioDma].copy = _AudDmaWrCopyI16;
            }
        }
        else
        {
            if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
            {
                g_aRuntimeData[eAioDma].copy = _AudDmaRdCopyN16;
            }
            else
            {
                g_aRuntimeData[eAioDma].copy = _AudDmaWrCopyN16;
            }
        }
    }
    else
    {
        if (g_aDmaParam[eAioDma].nInterleaved)
        {
            if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
            {
                g_aRuntimeData[eAioDma].copy = _AudDmaRdCopyI32;
            }
            else
            {
                g_aRuntimeData[eAioDma].copy = _AudDmaWrCopyI32;
            }
        }
        else
        {
            if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
            {
                g_aRuntimeData[eAioDma].copy = _AudDmaRdCopyN32;
            }
            else
            {
                g_aRuntimeData[eAioDma].copy = _AudDmaWrCopyN32;
            }
        }
    }

    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_OPEN;
    return 0;
}

MI_S32 DrvAudPrepareDma(CHIP_AIO_DMA_e eAioDma)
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

    ptPcmData->tApplPtr = 0;
    CamOsMemset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);
    g_aRuntimeData[eAioDma].nRemainCount = 0;
    g_aRuntimeData[eAioDma].nState       = DMA_INIT;
    g_aRuntimeData[eAioDma].nStatus      = PCM_STATUS_PREPARED;

    if (g_aRuntimeData[eAioDma].DmaThdCb != NULL)
    {
        HalAudDmaThdIntEnable(eAioDma, TRUE);
    }

    return 0;
}

int DrvAudDmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary)
{
    return HalAudDmaIntEnable(eAioDma, bDatatrigger, bDataboundary);
}

MI_S32 DrvAudStartDma(CHIP_AIO_DMA_e eAioDma)
{
    int ret;

    if (eAioDma == E_CHIP_AIO_DMA_AI_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_RUNNING;
        return 0;
    }

    if (g_aRuntimeData[eAioDma].nStatus == PCM_STATUS_RUNNING)
    {
        HalAudDmaIntEnable(eAioDma, TRUE, FALSE);
        return 0;
    }

    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_PREPARED)
    {
        return -1;
    }

    ret = _DrvAudDmaStartChannel(eAioDma);
    if (ret != 0)
    {
        return -1;
    }

    if (eAioDma >= E_CHIP_AIO_DMA_AO_START)
    {
        CamOsPrintf("Start DMA%d success.\n", eAioDma - E_CHIP_AIO_DMA_AO_START);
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

MI_S32 DrvAudStopDma(CHIP_AIO_DMA_e eAioDma)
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

        ret = HalAudDmaThdIntEnable(eAioDma, FALSE);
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

MI_S32 DrvAudPauseDma(CHIP_AIO_DMA_e eAioDma)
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

MI_S32 DrvAudResumeDma(CHIP_AIO_DMA_e eAioDma)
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

MI_S32 DrvAudCloseDma(CHIP_AIO_DMA_e eAioDma)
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

MI_BOOL DrvAudIsXrun(CHIP_AIO_DMA_e eAioDma)
{
    return (g_aRuntimeData[eAioDma].nStatus == PCM_STATUS_XRUN) ? TRUE : FALSE;
}

MI_S32 DrvAudWritePcm(CHIP_AIO_DMA_e eAioDma, void *pWrBuffer, MI_U32 nSize)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;
    MI_S32           nErr = 0;
    PcmFrames_t   tAvail;
    PcmFrames_t   tFreeSize;
    PcmFrames_t   tWorkSize;
    PcmFrames_t   tOffset = 0;
    PcmFrames_t   tApplptr;
    PcmFrames_t   tBufSize;
    MI_BOOL       bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;

    if (nSize == 0)
    {
        return 0;
    }

    tFreeSize = _BytesToFrames(&g_aRuntimeData[eAioDma], nSize);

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

    HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    if (bLocalData == TRUE && bBoundary == FALSE)
    {
        nErr = HalAudAdjustLevelCount(ptDmaData->nChnId, _FramesToBytes(&g_aRuntimeData[eAioDma], ptDmaData->tApplPtr),
                                      _FramesToBytes(&g_aRuntimeData[eAioDma], ptDmaData->tBufSize));
        if (nErr != 1)
        {
            goto end;
        }
    }

    tAvail = _AudPcmPlaybackAvail(ptDmaData);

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
        nErr = _AudDmaKernelCopy(&g_aRuntimeData[eAioDma], tApplptr, (MI_U8 *)pWrBuffer, nSize, tOffset, tWorkSize);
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
    return (nErr < 0) ? nErr : (MI_S32)_FramesToBytes(&g_aRuntimeData[eAioDma], tOffset);
}

MI_S32 DrvAudReadPcm(CHIP_AIO_DMA_e eAioDma, void *pRdBuffer, MI_U32 nSize)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;
    MI_S32           nErr = 0;
    PcmFrames_t   tAvail;
    PcmFrames_t   tFreeSize;
    PcmFrames_t   tWorkSize;
    PcmFrames_t   tOffset = 0;
    PcmFrames_t   tApplptr;
    PcmFrames_t   tBufSize;
    MI_BOOL       bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;

    if (nSize == 0)
    {
        return 0;
    }

    tFreeSize = _BytesToFrames(&g_aRuntimeData[eAioDma], nSize);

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

    HalAudDmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    if (bLocalData == TRUE && bBoundary == FALSE)
    {
        nErr = HalAudAdjustLevelCount(ptDmaData->nChnId, _FramesToBytes(&g_aRuntimeData[eAioDma], ptDmaData->tApplPtr),
                                      _FramesToBytes(&g_aRuntimeData[eAioDma], ptDmaData->tBufSize));
        if (nErr != 1)
        {
            goto end;
        }
    }

    tAvail = _AudPcmCaptureAvail(ptDmaData);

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
        nErr = _AudDmaKernelCopy(&g_aRuntimeData[eAioDma], tApplptr, (MI_U8 *)pRdBuffer, nSize, tOffset, tWorkSize);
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
    return (nErr < 0) ? nErr : (MI_S32)_FramesToBytes(&g_aRuntimeData[eAioDma], tOffset);
}

MI_S32 DrvAudGetBufCurrDataLen(CHIP_AIO_DMA_e eAioDma, MI_U32 *len)
{
    MI_U32           nCurDmaLevelCount;
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

    CamOsSpinLockIrqSave(&ptDmaData->tLock);
    nCurDmaLevelCount = HalAudDmaGetLevelCnt(ptDmaData->nChnId);
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);

    *len = nCurDmaLevelCount;
    return 0;
}

MI_S32 DrvAudAoSetChannelModeDynamic(CHIP_AIO_DMA_e enAoDma, AudAoChMode_e enChMode)
{
    return HalAudAoSetChannelMode(enAoDma, g_aDmaParam[enAoDma].bIsOnlyEvenCh, enChMode);
}

