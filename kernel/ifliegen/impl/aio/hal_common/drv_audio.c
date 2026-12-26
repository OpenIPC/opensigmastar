#include <linux/errno.h>
#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mhal_audio_common.h"
#include "hal_audio_common.h"
#include "hal_audio_sys.h"
#include "hal_audio_types.h"
#include "drv_audio.h"
#include "drv_audio_pri.h"
#include "hal_audio_api.h"
#include "drv_audio_api.h"
#include "hal_audio_os_api.h"
#include "hal_audio_reg.h"

PcmRuntimeData_t g_aRuntimeData[E_CHIP_AIO_DMA_TOTAL];
DmaParam_t       g_aDmaParam[E_CHIP_AIO_DMA_TOTAL];
static MI_BOOL      g_bI2sMaster[E_CHIP_AIO_I2S_TOTAL];

static PcmFrames_t _DRV_AUDIO_BytesToFrames(PcmRuntimeData_t *pRtd, MI_U32 size)
{
    return size / (pRtd->nFrameBits >> 3);
}

static PcmFrames_t _DRV_AUDIO_BytesToHwFrames(PcmRuntimeData_t *pRtd, MI_U32 size)
{
    return size / (pRtd->nHwFrameBits >> 3);
}

static MI_U32 _DRV_AUDIO_FramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size)
{
    return size * (pRtd->nFrameBits >> 3);
}

static MI_U32 _DRV_AUDIO_HwFramesToBytes(PcmRuntimeData_t *pRtd, PcmFrames_t size)
{
    return size * (pRtd->nHwFrameBits >> 3);
}

static PcmFrames_t _DRV_AUDIO_PcmPLaybackAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    MI_U32      nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = HAL_AUDIO_DmaGetLevelCnt(pDmaData->nChnId);
    AUD_INFO(93, " AO --- Curr LC = %u\r\n", nCurDmaLevelCount);
    nCurDmaLevelCount += g_aRuntimeData[pDmaData->nChnId].nRemainCount;
    tAvail = pDmaData->tBufSize - _DRV_AUDIO_BytesToHwFrames(&g_aRuntimeData[pDmaData->nChnId], nCurDmaLevelCount);
    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);
    return tAvail;
}

static PcmFrames_t _DRV_AUDIO_PcmCaptureAvail(PcmDmaData_t *pDmaData)
{
    PcmFrames_t tAvail;
    MI_U32      nCurDmaLevelCount;

    CamOsSpinLockIrqSave(&pDmaData->tLock);
    nCurDmaLevelCount = HAL_AUDIO_DmaGetLevelCnt(pDmaData->nChnId);
    AUD_INFO(116, " AI - Curr LC = %u\r\n", nCurDmaLevelCount);
    nCurDmaLevelCount -= g_aRuntimeData[pDmaData->nChnId].nRemainCount;
    tAvail = _DRV_AUDIO_BytesToHwFrames(&g_aRuntimeData[pDmaData->nChnId], nCurDmaLevelCount);
    CamOsSpinUnlockIrqRestore(&pDmaData->tLock);
    if (g_aRuntimeData[pDmaData->nChnId].nRemainCount != 0)
    {
        AUD_ERR(128, "remain %u\n", g_aRuntimeData[pDmaData->nChnId].nRemainCount);
    }
    return tAvail;
}

static MI_S32 _DRV_AUDIO_WaitForAvail(PcmRuntimeData_t *ptRuntimeData, PcmFrames_t *ptAvail)
{
    PcmDmaData_t *ptDmaData   = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_BOOL       bIsPlayback = (ptRuntimeData->eStream == E_PCM_STREAM_PLAYBACK) ? TRUE : FALSE;
    MI_S32        err         = 0;
    MI_S32        nWaitTime   = 5000;
    CamOsRet_e    eRet;
    PcmFrames_t   tAvail = 0;

    if (g_aDmaParam[ptDmaData->nChnId].nSampleRate != 0)
    {
        nWaitTime = ptDmaData->tPeriodSize * 2000 / g_aDmaParam[ptDmaData->nChnId].nSampleRate;
    }
    nWaitTime = max(5000, nWaitTime);
    for (;;)
    {
        if (bIsPlayback)
        {
            tAvail = _DRV_AUDIO_PcmPLaybackAvail(ptDmaData);
        }
        else
        {
            tAvail = _DRV_AUDIO_PcmCaptureAvail(ptDmaData);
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
                goto _endloop;
            case PCM_STATUS_XRUN:
                err = -EPIPE;
                goto _endloop;
            case PCM_STATUS_PAUSED:
                continue;
            default:
                break;
        }
        if (eRet != CAM_OS_OK)
        {
            switch (eRet)
            {
                case CAM_OS_TIMEOUT:
                    AUD_DBG(210, "TIMEOUT\n");
                    break;
                case CAM_OS_PARAM_ERR:
                    AUD_DBG(213, "PARAM_ERR\n");
                    break;
                default:
                    AUD_DBG(216, "Condition not init\n");
                    break;
            }
            err = -EIO;
            break;
        }
    }

_endloop:
    *ptAvail = tAvail;
    return err;
}

static MI_S32 _DRV_AUDIO_DmaWrCopyI16(struct DRV_AUDIO_PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_U8        *pHwbufPtr = (MI_U8 *)ptDmaData->pDmaArea + _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, nHwoff);
    MI_U8        *pBufPtr   = pBuf + _DRV_AUDIO_FramesToBytes(ptRuntimeData, nPos);

    CamOsMemcpy(pBufPtr, pHwbufPtr, _DRV_AUDIO_FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static MI_S32 _DRV_AUDIO_DmaRdCopyI16(struct DRV_AUDIO_PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_S16       *pnInSample;
    MI_S16       *pnOutSample;

    pnOutSample = (MI_S16 *)((MI_U8 *)ptDmaData->pDmaArea + _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, nHwoff));
    pnInSample  = (MI_S16 *)(pBuf + _DRV_AUDIO_FramesToBytes(ptRuntimeData, nPos));
    CamOsMemcpy(pnOutSample, pnInSample, _DRV_AUDIO_FramesToBytes(ptRuntimeData, tFrames));
    return 0;
}

static MI_S32 _DRV_AUDIO_DmaKernelCopy(struct DRV_AUDIO_PcmRuntimeData_s *ptRuntimeData, MI_U32 nHwoff, MI_U8 *pBuf, MI_U32 nBufSize, MI_U32 nPos, PcmFrames_t tFrames)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)ptRuntimeData->pPrivateData;
    MI_U32        nLevelCount;
    MI_U32        nTrigCount;
    MI_U32        nOldState = ptRuntimeData->nState;

    if (ptRuntimeData->eStream == E_PCM_STREAM_PLAYBACK)
    {
        AUD_INFO(273, "%s pos=%u, frames %lu\n", __FUNCTION__, nPos, tFrames);
        ptRuntimeData->copy(ptRuntimeData, nHwoff, pBuf, nBufSize, nPos, tFrames);
        CamOsSpinLockIrqSave(&ptDmaData->tLock);
        if (nOldState != DMA_EMPTY && ptRuntimeData->nState == DMA_EMPTY)
        {
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            AUD_INFO(280, "%s state changing!!!\n", __FUNCTION__);
            return 0;
        }
        CamOsMiuPipeFlush();
        nLevelCount = HAL_AUDIO_DmaGetLevelCnt(ptDmaData->nChnId);
        nTrigCount  = _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount;
        nTrigCount  = HAL_AUDIO_DmaTrigLevelCnt(ptDmaData->nChnId, nTrigCount);
        if (ptRuntimeData->nState == DMA_EMPTY || ptRuntimeData->nState == DMA_INIT)
        {
            HAL_AUDIO_DmaClearInt(ptDmaData->nChnId);
            ptRuntimeData->nState = DMA_NORMAL;
        }
        if (nLevelCount + nTrigCount >= ptDmaData->nBufBytes - _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, ptDmaData->tPeriodSize))
        {
            if (ptRuntimeData->nStatus == PCM_STATUS_RUNNING)
            {
                ptRuntimeData->nState = DMA_NORMAL;
                HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, TRUE, FALSE);
            }
        }
        if (nLevelCount + nTrigCount > ptDmaData->nBufBytes)
        {
            AUD_ERR(323, "l:%u, t:%u, size %u!!!\n", nLevelCount, nTrigCount, _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, tFrames));
        }
        ptRuntimeData->nRemainCount = _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount - nTrigCount;
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    }
    else if (ptRuntimeData->eStream == E_PCM_STREAM_CAPTURE)
    {
        AUD_INFO(334, "%s pos=%u, frames %lu\n", __FUNCTION__, nPos, tFrames);
        ptRuntimeData->copy(ptRuntimeData, nHwoff, pBuf, nBufSize, nPos, tFrames);
        CamOsSpinLockIrqSave(&ptDmaData->tLock);
        if (nOldState != DMA_OVERRUN && ptRuntimeData->nState == DMA_OVERRUN)
        {
            CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
            AUD_INFO(341, "%s state changing!!!\n", __FUNCTION__);
            return 0;
        }
        nLevelCount = HAL_AUDIO_DmaGetLevelCnt(ptDmaData->nChnId);
        nTrigCount  = _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount;
        nTrigCount  = HAL_AUDIO_DmaTrigLevelCnt(ptDmaData->nChnId, nTrigCount);
        if (ptRuntimeData->nState == DMA_OVERRUN || ptRuntimeData->nState == DMA_INIT)
        {
            HAL_AUDIO_DmaClearInt(ptDmaData->nChnId);
            ptRuntimeData->nState = DMA_NORMAL;
        }
        if (nLevelCount - nTrigCount < _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, ptDmaData->tPeriodSize))
        {
            if (g_aRuntimeData[ptDmaData->nChnId].nStatus == PCM_STATUS_RUNNING)
            {
                ptRuntimeData->nState = DMA_NORMAL;
                HAL_AUDIO_DmaIntEnable(ptDmaData->nChnId, TRUE, FALSE);
            }
        }
        if (nLevelCount < nTrigCount)
        {
            AUD_ERR(376, "l:%u, t:%u, size %u!!!\n", nLevelCount, nTrigCount, _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, tFrames));
        }
        ptRuntimeData->nRemainCount = _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, tFrames) + ptRuntimeData->nRemainCount - nTrigCount;
        if (ptRuntimeData->nRemainCount != 0)
        {
            AUD_INFO(384, "%s remain count = %ul\n", __FUNCTION__, ptRuntimeData->nRemainCount);
        }
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    }
    AUD_INFO(391, "%s chn=%d, frames size %d bytes, Hw pos %d \n", __FUNCTION__, ptDmaData->nChnId, _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, tFrames),
             _DRV_AUDIO_HwFramesToBytes(ptRuntimeData, nHwoff));
    return 0;
}

static MI_S32 _DRV_AUDIO_DmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate)
{
    MI_S32 ret;

    AUD_DBG(400, "%s chn = %d, rate %d\n", __FUNCTION__, eAioDma, eRate);
    ret = HAL_AUDIO_DmaSetRate(eAioDma, eRate);
    if (ret != 0)
    {
        AUD_ERR(405, "%s HAL_AUDIO_DmaSetRate eAioDma[%d] eRate[%d]\n", __FUNCTION__, eAioDma, eRate);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

static MI_S32 _DRV_AUDIO_DmaStartChannel(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32 ret;

    AUD_DBG(420, "%s eAioDma = %d, level %u\n", __FUNCTION__, eAioDma, HAL_AUDIO_DmaGetLevelCnt(eAioDma));
    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        CamOsMiuPipeFlush();
    }
    ret = HAL_AUDIO_DmaClearInt(eAioDma);
    if (ret != 0)
    {
        AUD_ERR(434, "%s HAL_AUDIO_DmaClearInt eAioDma[%d]\n", __FUNCTION__, eAioDma);
        goto FAIL;
    }
    ret = HAL_AUDIO_DmaEnable(eAioDma, TRUE);
    if (ret != 0)
    {
        AUD_ERR(441, "%s HAL_AUDIO_DmaEnable eAioDma[%d]\n", __FUNCTION__, eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

static MI_S32 _DRV_AUDIO_DmaStopChannel(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32 ret;

    AUD_DBG(456, "%s chn = %d\n", __FUNCTION__, eAioDma);
    ret = HAL_AUDIO_DmaEnable(eAioDma, FALSE);
    if (ret != 0)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_Init(void)
{
    MI_S32 ret;
    MI_U16 i;

    AUD_DBG(487, "%s\n", __FUNCTION__);
    ret = HAL_AUDIO_ApiDtsInit();
    if (ret != 0)
    {
        goto FAIL;
    }
    ret = DRV_AUDIO_ApiIrqInit();
    if (ret != 0)
    {
        goto FAIL;
    }
    HAL_AUDIO_SysSetBankBaseAddr(DRV_AUDIO_ApiIoAddress(0x1f000000));
    HAL_AUDIO_MainInit();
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
        ret = HAL_AUDIO_DmaIntEnable(i, FALSE, FALSE);
        if (ret != 0)
        {
            goto FAIL;
        }
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_DeInit(void)
{
    MI_S32 ret = 0;
    MI_U16 i;

    for (i = 0; i < E_CHIP_AIO_DMA_TOTAL; i++)
    {
        ret |= CamOsSpinDeinit(&g_aRuntimeData[i].tPcmLock);
        ret |= CamOsTsemDeinit(&g_aRuntimeData[i].tSleep);
    }
    ret |= HAL_AUDIO_ApiDtsDeInit();
    ret |= HAL_AUDIO_MainDeInit();
    ret |= DRV_AUDIO_ApiIrqDeInit();
    if (ret != 0)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_Resume(void)
{
    HAL_AUDIO_MainInit();
    HAL_AUDIO_GainResume();
    return 0;
}

MI_S32 DRV_AUDIO_Suspend(void)
{
    HAL_AUDIO_MainDeInit();
    return 0;
}

MI_S32 DRV_AUDIO_ConfigI2s(CHIP_AIO_I2S_e eAioI2s, AudI2sCfg_t *ptI2sCfg)
{
    MI_S32      ret = 0;
    AUDIO_TDM_e nTdm;

    ret |= HAL_AUDIO_I2sSetWireMode(eAioI2s, ptI2sCfg->eWireMode);
    ret |= HAL_AUDIO_I2sSetTdmMode(eAioI2s, ptI2sCfg->enI2sMode);
    ret |= HAL_AUDIO_I2sSetMsMode(eAioI2s, ptI2sCfg->eMsMode);
    ret |= HAL_AUDIO_I2sSetWidth(eAioI2s, ptI2sCfg->enI2sWidth);
    if (ret != 0)
    {
        goto FAIL;
    }
    ret |= HAL_AUDIO_I2sSetChannel(eAioI2s, ptI2sCfg->nChannelNum);
    ret |= HAL_AUDIO_I2sSetFmt(eAioI2s, ptI2sCfg->eFormat);
    if (ptI2sCfg->bDetailNeed == TRUE)
    {
        if (eAioI2s >= E_CHIP_AIO_I2S_RX_START && eAioI2s <= E_CHIP_AIO_I2S_RX_END)
        {
            nTdm = E_AUDIO_TDM_START + eAioI2s - E_CHIP_AIO_I2S_RX_START;
        }
        else if (eAioI2s <= E_CHIP_AIO_I2S_TX_END)
        {
            nTdm = E_AUDIO_TDM_TXA + eAioI2s - E_CHIP_AIO_I2S_TX_START;
        }
        else
        {
            AUD_ERR(620, "%s I2S TDM Not configured eAioI2s %d\n", __FUNCTION__, eAioI2s);
            goto FAIL;
        }
        ret |= HAL_AUDIO_I2sSaveTdmWsPgm(nTdm, ptI2sCfg->bWsFmt);
        ret |= HAL_AUDIO_I2sSaveTdmWsInv(nTdm, ptI2sCfg->bWsInv);
        ret |= HAL_AUDIO_I2sSaveTdmBckInv(nTdm, ptI2sCfg->bBckInv);
        ret |= HAL_AUDIO_I2sSaveTdmShortFF(nTdm, ptI2sCfg->nShortFF);
        ret |= HAL_AUDIO_I2sSaveTdmWsWidth(nTdm, ptI2sCfg->nWsWidth);
    }
    ret |= HAL_AUDIO_I2sSetTdmDetails(eAioI2s);
    ret |= HAL_AUDIO_I2sSetClkRef(eAioI2s, E_AUD_I2S_CLK_REF_I2S_TDM_RX);
    if (ptI2sCfg->eMsMode == E_AUD_I2S_MSMODE_MASTER)
    {
        ret |= HAL_AUDIO_SetBachPLL(ptI2sCfg->eMck, ptI2sCfg->eRate, ptI2sCfg->enI2sWidth, ptI2sCfg->nChannelNum);
        ret |= HAL_AUDIO_I2sSetMck(eAioI2s, ptI2sCfg->eMck);
        ret |= HAL_AUDIO_I2sSetRate(eAioI2s, ptI2sCfg->eRate);
    }
    g_bI2sMaster[eAioI2s] = (ptI2sCfg->eMsMode == E_AUD_I2S_MSMODE_MASTER) ? TRUE : FALSE;
    if (ret != 0)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_EnableSpdif(CHIP_AIO_SPDIF_e eAioSpdif, MI_BOOL bEn)
{
    int ret;

    AUD_DBG(670, "%s eAioSpdif = %d, bEn = %d\n", __FUNCTION__, eAioSpdif, bEn);
    if (eAioSpdif >= E_CHIP_AIO_SPDIF_TOTAL)
    {
        AUD_ERR(674, "%s[%d] eAioSpdif = %d\n", __FUNCTION__, 674, eAioSpdif);
        goto FAIL;
    }
    ret = HAL_AUDIO_SpdifEnableClk(eAioSpdif, bEn);
    if (ret != 0)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_EnableI2s(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    MI_S32 ret;

    AUD_DBG(720, "%s eAioI2s = %d, bEn = %d\n", __FUNCTION__, eAioI2s, bEn);
    if (eAioI2s >= E_CHIP_AIO_I2S_TOTAL)
    {
        AUD_ERR(725, "%s[%d] eAioI2s = %d\n", __FUNCTION__, 725, eAioI2s);
        goto FAIL;
    }
    ret = HAL_AUDIO_I2sEnableMck(eAioI2s, bEn);
    if (ret != 0)
    {
        goto FAIL;
    }
    ret |= HAL_AUDIO_I2sOpenClkGate(eAioI2s, bEn);
    if (g_bI2sMaster[eAioI2s] == TRUE)
    {
        ret |= HAL_AUDIO_I2sEnableBck(eAioI2s, bEn);
    }
    if (ret != 0)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

void DRV_AUDIO_DirectDmaIsOnlyEvenCh(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh)
{
    g_aDmaParam[eAioDma].bIsOnlyEvenCh = bIsOnlyEvenCh;
}

MI_S32 DRV_AUDIO_EnableAtop(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEn)
{
    MI_S32 ret;

    if (eAtop >= E_CHIP_AIO_ATOP_TOTAL)
    {
        AUD_ERR(766, "%s[%d] eAtop = %d\n", __FUNCTION__, 766, eAtop);
        goto FAIL;
    }
    if (bEn)
    {
        ret = HAL_AUDIO_AtopOpen(eAtop);
    }
    else
    {
        ret = HAL_AUDIO_AtopClose(eAtop);
    }
    if (ret != 0)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_ConfigSrcInputClock(MI_U32 nRate)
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
            AUD_ERR(829, "%s[%d] eSampleRate unknown !\n", __FUNCTION__, 829);
            goto FAIL;
    }
    return HAL_AUDIO_ConfigSrcInputClock(eSampleRate);

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_ConfigDmaParam(CHIP_AIO_DMA_e eAioDma, DmaParam_t *ptParam)
{
    MI_S32 ret;
    MI_S32 line = 0;
    MI_U32 nPeriodSize, nBufferSize;
    MI_U16 nThdValue;

    AUD_DBG(848, "%s chn = %d,status %d\n", __FUNCTION__, eAioDma, g_aRuntimeData[eAioDma].nStatus);
    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_INIT && g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_SETUP)
    {
        AUD_ERR(851, "%s error status %d\n", __FUNCTION__, g_aRuntimeData[eAioDma].nStatus);
        line = 852;
        goto FAIL;
    }
    nPeriodSize = ptParam->nPeriodSize;
    nBufferSize = ptParam->nBufferSize;
    if (nPeriodSize >= nBufferSize)
    {
        line = 858;
        goto FAIL;
    }
    if (eAioDma < E_CHIP_AIO_DMA_AO_START && nPeriodSize != 0)
    {
        nPeriodSize += 64;
    }
    ret = HAL_AUDIO_DmaSetPhyAddr(eAioDma, ptParam->nPhysDmaAddr, nBufferSize);
    if (ret != 0)
    {
        line = 877;
        goto FAIL;
    }
    if (ptParam->nPeriodSize & 0xF)
    {
        line = 1;
        goto FAIL;
    }
    nThdValue = nPeriodSize / 16 - 1;
    if (eAioDma >= E_CHIP_AIO_DMA_AO_START)
    {
        ret = HAL_AUDIO_DmaAoSetThreshold(eAioDma, nBufferSize - nPeriodSize);
        ret |= HAL_AUDIO_DmaThdValue(eAioDma, nThdValue);
    }
    else
    {
        ret = HAL_AUDIO_DmaAiSetThreshold(eAioDma, nPeriodSize);
        if ((nThdValue + 1) % 4)
        {
            line = 908;
            goto FAIL;
        }
        ret |= HAL_AUDIO_DmaThdValue(eAioDma, nThdValue);
        g_aRuntimeData[eAioDma].nOriginalThdValue = ptParam->nPeriodSize / 16 - 1;
    }
    if (ret != 0)
    {
        line = 915;
        goto FAIL;
    }
    g_aRuntimeData[eAioDma].bEnableIrq = TRUE;
    CamOsMemcpy(&g_aDmaParam[eAioDma], ptParam, sizeof(DmaParam_t));
    g_aRuntimeData[eAioDma].nHwFrameBits = g_aRuntimeData[eAioDma].nFrameBits = ptParam->nChannels * ptParam->nBitWidth;
    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_SETUP;
    HAL_AUDIO_DmaSetChannel(eAioDma, g_aDmaParam[eAioDma].nChannels);
    HAL_AUDIO_DmaSetBitMode(eAioDma, g_aDmaParam[eAioDma].nBitWidth);
    return 0;

FAIL:
    AUD_ERR(933, "%s[%d] eAioDma %d error\n", __FUNCTION__, line, eAioDma);
    return -1;
}

MI_U32 DRV_AUDIO_GetDmaSampleRate(CHIP_AIO_DMA_e eAioDma)
{
    return g_aDmaParam[eAioDma].nSampleRate;
}

MI_S32 DRV_AUDIO_OpenDma(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32        ret;
    PcmDmaData_t *ptPcmData;
    MI_U8         szName[20];
    AudRate_e     eSampleRate;

    AUD_DBG(949, "%s\n", __FUNCTION__);
    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_SETUP)
    {
        goto FAIL;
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
            eSampleRate = E_AUD_RATE_48K;
            break;
        case 96000:
            eSampleRate = E_AUD_RATE_48K;
            break;
        case 192000:
            eSampleRate = E_AUD_RATE_48K;
            break;
        default:
            AUD_ERR(1023, "%s[%d] eSampleRate unknown !\n", __FUNCTION__, 1023);
            goto FAIL;
    }
    ptPcmData = (PcmDmaData_t *)CamOsMemCalloc(1, sizeof(PcmDmaData_t));
    if (ptPcmData == NULL)
    {
        AUD_ERR(960, "%s[%d] insufficient resource\n", __FUNCTION__, 960);
        goto FAIL;
    }
    CamOsSnprintf((char *)szName, sizeof(szName), "aio_dma%d", (MI_S16)eAioDma);
    CamOsMemcpy(ptPcmData->szName, szName, CamOsStrlen((char *)szName));
    ptPcmData->nChnId      = eAioDma;
    ptPcmData->pDmaArea    = g_aDmaParam[eAioDma].pDmaBuf;
    ptPcmData->tDmaAddr    = g_aDmaParam[eAioDma].nPhysDmaAddr;
    ptPcmData->nBufBytes   = g_aDmaParam[eAioDma].nBufferSize;
    ptPcmData->tBufSize    = _DRV_AUDIO_BytesToHwFrames(&g_aRuntimeData[eAioDma], g_aDmaParam[eAioDma].nBufferSize);
    ptPcmData->tPeriodSize = _DRV_AUDIO_BytesToHwFrames(&g_aRuntimeData[eAioDma], g_aDmaParam[eAioDma].nPeriodSize);
    ptPcmData->tApplPtr    = 0;
    CamOsMemset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);
    CamOsSpinInit(&ptPcmData->tLock);
    g_aRuntimeData[eAioDma].pPrivateData = ptPcmData;
    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        ret = DRV_AUDIO_ApiIrqRequest((char *)ptPcmData->szName, &g_aRuntimeData[eAioDma]);
        if (ret != 0)
        {
            goto FAIL_IRQ;
        }
    }
    ret = _DRV_AUDIO_DmaSetRate(eAioDma, eSampleRate);
    if (ret != 0)
    {
        goto FAIL_RATE;
    }
    if (g_aRuntimeData[eAioDma].eStream == E_PCM_STREAM_PLAYBACK)
    {
        g_aRuntimeData[eAioDma].copy = _DRV_AUDIO_DmaRdCopyI16;
    }
    else
    {
        g_aRuntimeData[eAioDma].copy = _DRV_AUDIO_DmaWrCopyI16;
    }
    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_OPEN;
    return 0;

FAIL_RATE:
    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        DRV_AUDIO_ApiIrqFree(&g_aRuntimeData[eAioDma]);
    }

FAIL_IRQ:
    g_aRuntimeData[eAioDma].pPrivateData = NULL;
    CamOsSpinDeinit(&ptPcmData->tLock);
    CamOsMemRelease(ptPcmData);

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_PrepareDma(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32        ret;
    PcmDmaData_t *ptPcmData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

    AUD_DBG(1056, "in %s\n", __FUNCTION__);
    if (eAioDma == E_CHIP_AIO_DMA_AI_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_PREPARED;
        return 0;
    }
    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_OPEN && g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_XRUN)
    {
        AUD_ERR(1066, "%s[%d] status error!\n", __FUNCTION__, 1066);
        goto FAIL;
    }
    ret = HAL_AUDIO_DmaReset(eAioDma);
    if (ret != 0)
    {
        goto FAIL;
    }
    ptPcmData->tApplPtr = 0;
    CamOsMemset(ptPcmData->pDmaArea, 0, ptPcmData->nBufBytes);
    g_aRuntimeData[eAioDma].nRemainCount = 0;
    g_aRuntimeData[eAioDma].nState       = DMA_INIT;
    g_aRuntimeData[eAioDma].nStatus      = PCM_STATUS_PREPARED;
    if (g_aRuntimeData[eAioDma].dmaThdCb)
    {
        HAL_AUDIO_DmaThdIntEnable(eAioDma, TRUE);
    }
    return 0;

FAIL:
    return -1;
}

int DRV_AUDIO_DmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary)
{
    return HAL_AUDIO_DmaIntEnable(eAioDma, bDatatrigger, bDataboundary);
}

MI_S32 DRV_AUDIO_StartDma(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32 ret;

    AUD_DBG(1104, "in %s\n", __FUNCTION__);
    if (eAioDma == E_CHIP_AIO_DMA_AI_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_RUNNING;
        return 0;
    }
    if (g_aRuntimeData[eAioDma].nStatus == PCM_STATUS_RUNNING)
    {
        HAL_AUDIO_DmaIntEnable(eAioDma, TRUE, FALSE);
        return 0;
    }
    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_PREPARED)
    {
        AUD_ERR(1120, "%s[%d] error status %d\n", __FUNCTION__, 1120, g_aRuntimeData[eAioDma].nStatus);
        goto FAIL;
    }
    ret = _DRV_AUDIO_DmaStartChannel(eAioDma);
    if (ret != 0)
    {
        goto FAIL;
    }
    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_RUNNING;
    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        ret = HAL_AUDIO_DmaIntEnable(eAioDma, TRUE, FALSE);
        if (ret != 0)
        {
            goto FAIL;
        }
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_StopDma(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32 ret;

    if (eAioDma == E_CHIP_AIO_DMA_AI_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_OPEN;
        return 0;
    }
    if (g_aRuntimeData[eAioDma].bEnableIrq)
    {
        ret = HAL_AUDIO_DmaIntEnable(eAioDma, FALSE, FALSE);
        if (ret != 0)
        {
            goto FAIL;
        }
        ret = HAL_AUDIO_DmaThdIntEnable(eAioDma, FALSE);
        if (ret != 0)
        {
            goto FAIL;
        }
    }
    ret = _DRV_AUDIO_DmaStopChannel(eAioDma);
    if (ret != 0)
    {
        goto FAIL;
    }
    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_OPEN;
    return 0;

FAIL:
    return -1;
}

MI_S32 DRV_AUDIO_PauseDma(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32        ret;
    MI_S32        status;
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

    if (eAioDma == E_CHIP_AIO_DMA_AI_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        return 0;
    }
    if (ptDmaData == NULL)
    {
        return -1;
    }
    CamOsSpinLockIrqSave(&ptDmaData->tLock);
    status = g_aRuntimeData[eAioDma].nStatus;
    if (!(status & (PCM_STATUS_RUNNING | PCM_STATUS_PAUSED)))
    {
        goto FAIL;
    }
    ret = HAL_AUDIO_DmaPause(eAioDma);
    if (ret != 0)
    {
        goto FAIL;
    }
    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_PAUSED;
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    return 0;

FAIL:
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    return -1;
}

MI_S32 DRV_AUDIO_ResumeDma(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32        ret;
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

    if (eAioDma == E_CHIP_AIO_DMA_AI_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        return 0;
    }
    if (ptDmaData == NULL)
    {
        return -1;
    }
    CamOsSpinLockIrqSave(&ptDmaData->tLock);
    if (g_aRuntimeData[eAioDma].nStatus != PCM_STATUS_PAUSED)
    {
        goto FAIL;
    }
    ret = HAL_AUDIO_DmaResume(eAioDma);
    if (ret != 0)
    {
        goto FAIL;
    }
    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_RUNNING;
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    return 0;

FAIL:
    CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
    return -1;
}

MI_S32 DRV_AUDIO_CloseDma(CHIP_AIO_DMA_e eAioDma)
{
    MI_S32        ret = 0;
    PcmDmaData_t *ptPcmData;

    AUD_DBG(1256, "in %s\n", __FUNCTION__);
    ptPcmData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;
    if (ptPcmData != NULL)
    {
        if (g_aRuntimeData[eAioDma].bEnableIrq)
        {
            DRV_AUDIO_ApiIrqFree(&g_aRuntimeData[eAioDma]);
        }
        ret = CamOsSpinDeinit(&ptPcmData->tLock);
        CamOsMemRelease(g_aRuntimeData[eAioDma].pPrivateData);
        g_aRuntimeData[eAioDma].pPrivateData = NULL;
    }
    g_aRuntimeData[eAioDma].nStatus = PCM_STATUS_INIT;
    if (ret != 0)
    {
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_BOOL DRV_AUDIO_IsXrun(CHIP_AIO_DMA_e eAioDma)
{
    return (g_aRuntimeData[eAioDma].nStatus == PCM_STATUS_XRUN);
}

MI_S32 DRV_AUDIO_WritePcm(CHIP_AIO_DMA_e eAioDma, void *pWrBuffer, MI_U32 nSize)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;
    MI_S32        nErr      = 0;
    PcmFrames_t   tAvail;
    PcmFrames_t   tFreeSize;
    PcmFrames_t   tWorkSize;
    PcmFrames_t   tOffset = 0;
    PcmFrames_t   tApplptr;
    PcmFrames_t   tBufSize;
    long int      tSwPtr;
    MI_U32        tDMABufSize;
    MI_BOOL       bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;

    if (nSize == 0)
    {
        goto null_data;
    }
    tFreeSize = _DRV_AUDIO_BytesToFrames(&g_aRuntimeData[eAioDma], nSize);
    CamOsSpinLockIrqSave(&g_aRuntimeData[eAioDma].tPcmLock);
    switch (g_aRuntimeData[eAioDma].nStatus)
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
    HAL_AUDIO_DmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    if (bLocalData == TRUE && bBoundary == FALSE)
    {
        tSwPtr      = _DRV_AUDIO_FramesToBytes(&g_aRuntimeData[eAioDma], ptDmaData->tApplPtr);
        tDMABufSize = _DRV_AUDIO_FramesToBytes(&g_aRuntimeData[eAioDma], ptDmaData->tBufSize);
        nErr        = HAL_AUDIO_AdjustLevelCount(ptDmaData->nChnId, tSwPtr, tDMABufSize);
        if (nErr != TRUE)
        {
            goto _end_unlock;
        }
    }
    tAvail = _DRV_AUDIO_PcmPLaybackAvail(ptDmaData);
    AUD_INFO(1343, "%s tAvail %lu,tBufSize %lu\n", __FUNCTION__, tAvail, tFreeSize);
    while (tFreeSize > 0)
    {
        if (tAvail == 0)
        {
            AUD_INFO(1355, "_DRV_AUDIO_WaitForAvail\n");
            nErr = _DRV_AUDIO_WaitForAvail(&g_aRuntimeData[eAioDma], &tAvail);
            if (nErr < 0)
            {
                goto _end_unlock;
            }
            AUD_INFO(1361, "_DRV_AUDIO_WaitForAvail avail %lu\n", tAvail);
        }
        tBufSize  = ptDmaData->tBufSize;
        tApplptr  = ptDmaData->tApplPtr % tBufSize;
        tWorkSize = tBufSize - tApplptr;
        tWorkSize = (tWorkSize < tAvail) ? tWorkSize : tAvail;
        tWorkSize = (tWorkSize < tFreeSize) ? tWorkSize : tFreeSize;
        if (tWorkSize == 0)
        {
            nErr = -EINVAL;
            goto _end_unlock;
        }
        CamOsSpinUnlockIrqRestore(&g_aRuntimeData[eAioDma].tPcmLock);
        nErr = _DRV_AUDIO_DmaKernelCopy(&g_aRuntimeData[eAioDma], tApplptr, (MI_U8 *)pWrBuffer, nSize, tOffset, tWorkSize);
        CamOsSpinLockIrqSave(&g_aRuntimeData[eAioDma].tPcmLock);
        if (nErr < 0)
        {
            goto _end_unlock;
        }
        switch (g_aRuntimeData[eAioDma].nStatus)
        {
            case PCM_STATUS_XRUN:
                nErr = -EPIPE;
                goto _end_unlock;
            default:
                break;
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

_end_unlock:
    CamOsSpinUnlockIrqRestore(&g_aRuntimeData[eAioDma].tPcmLock);
    return (nErr < 0) ? nErr : (MI_S32)_DRV_AUDIO_FramesToBytes(&g_aRuntimeData[eAioDma], tOffset);

null_data:
    return 0;
}

MI_S32 DRV_AUDIO_ReadPcm(CHIP_AIO_DMA_e eAioDma, void *pRdBuffer, MI_U32 nSize)
{
    PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;
    MI_S32        nErr      = 0;
    PcmFrames_t   tAvail;
    PcmFrames_t   tFreeSize;
    PcmFrames_t   tWorkSize;
    PcmFrames_t   tOffset = 0;
    PcmFrames_t   tApplptr;
    PcmFrames_t   tBufSize;
    long int      tSwPtr;
    MI_U32        tDMABufSize;
    MI_BOOL       bTrigger = FALSE, bBoundary = FALSE, bLocalData = FALSE;

    if (nSize == 0)
    {
        goto null_data;
    }
    tFreeSize = _DRV_AUDIO_BytesToFrames(&g_aRuntimeData[eAioDma], nSize);
    CamOsSpinLockIrqSave(&g_aRuntimeData[eAioDma].tPcmLock);
    switch (g_aRuntimeData[eAioDma].nStatus)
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
    HAL_AUDIO_DmaGetFlags(ptDmaData->nChnId, &bTrigger, &bBoundary, &bLocalData);
    if (bLocalData == TRUE && bBoundary == FALSE)
    {
        tSwPtr      = _DRV_AUDIO_FramesToBytes(&g_aRuntimeData[eAioDma], ptDmaData->tApplPtr);
        tDMABufSize = _DRV_AUDIO_FramesToBytes(&g_aRuntimeData[eAioDma], ptDmaData->tBufSize);
        nErr        = HAL_AUDIO_AdjustLevelCount(ptDmaData->nChnId, tSwPtr, tDMABufSize);
        if (nErr != TRUE)
        {
            goto _end_unlock;
        }
    }
    tAvail = _DRV_AUDIO_PcmCaptureAvail(ptDmaData);
    AUD_INFO(1477, "%s tAvail %lu,tBufSize %lu\n", __FUNCTION__, tAvail, tFreeSize);
    while (tFreeSize > 0)
    {
        if (tAvail == 0)
        {
            AUD_INFO(1489, "_DRV_AUDIO_WaitForAvail\n");
            nErr = _DRV_AUDIO_WaitForAvail(&g_aRuntimeData[eAioDma], &tAvail);
            if (nErr < 0)
            {
                goto _end_unlock;
            }
            AUD_INFO(1495, "_DRV_AUDIO_WaitForAvail avail %lu\n", tAvail);
        }
        tBufSize  = ptDmaData->tBufSize;
        tApplptr  = ptDmaData->tApplPtr % tBufSize;
        tWorkSize = tBufSize - tApplptr;
        tWorkSize = (tWorkSize < tAvail) ? tWorkSize : tAvail;
        tWorkSize = (tWorkSize < tFreeSize) ? tWorkSize : tFreeSize;
        if (tWorkSize == 0)
        {
            nErr = -EINVAL;
            goto _end_unlock;
        }
        CamOsSpinUnlockIrqRestore(&g_aRuntimeData[eAioDma].tPcmLock);
        nErr = _DRV_AUDIO_DmaKernelCopy(&g_aRuntimeData[eAioDma], tApplptr, (MI_U8 *)pRdBuffer, nSize, tOffset, tWorkSize);
        CamOsSpinLockIrqSave(&g_aRuntimeData[eAioDma].tPcmLock);
        if (nErr < 0)
        {
            goto _end_unlock;
        }
        switch (g_aRuntimeData[eAioDma].nStatus)
        {
            case PCM_STATUS_XRUN:
                nErr = -EPIPE;
                goto _end_unlock;
            default:
                break;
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

_end_unlock:
    CamOsSpinUnlockIrqRestore(&g_aRuntimeData[eAioDma].tPcmLock);
    return (nErr < 0) ? nErr : (MI_S32)_DRV_AUDIO_FramesToBytes(&g_aRuntimeData[eAioDma], tOffset);

null_data:
    return 0;
}

MI_S32 DRV_AUDIO_GetBufCurrDataLen(CHIP_AIO_DMA_e eAioDma, MI_U32 *len)
{
    MI_U32 nCurDmaLevelCount;

    if (g_aRuntimeData[eAioDma].pPrivateData != NULL)
    {
        PcmDmaData_t *ptDmaData = (PcmDmaData_t *)g_aRuntimeData[eAioDma].pPrivateData;

        CamOsSpinLockIrqSave(&ptDmaData->tLock);
        nCurDmaLevelCount = HAL_AUDIO_DmaGetLevelCnt(ptDmaData->nChnId);
        if (g_aRuntimeData[eAioDma].nState == DMA_EMPTY && nCurDmaLevelCount != 0)
        {
            nCurDmaLevelCount = 0;
        }
        else if (g_aRuntimeData[eAioDma].nStatus == PCM_STATUS_XRUN)
        {
            nCurDmaLevelCount = 0;
        }
        CamOsSpinUnlockIrqRestore(&ptDmaData->tLock);
        *len = nCurDmaLevelCount;
        return 0;
    }
    CamOsPrintf("DrvAudGetBufCurrDataLen err device is closed g_aRuntimeData[eAioDma].nStatus is %d eAioDma is %d\n", g_aRuntimeData[eAioDma].nStatus, eAioDma);
    return -1;
}

MI_S32 DRV_AUDIO_AoSetChannelModeDynamic(CHIP_AIO_DMA_e enAoDma, AudAoChMode_e enChMode)
{
    return HAL_AUDIO_AoSetChannelMode(enAoDma, g_aDmaParam[enAoDma].bIsOnlyEvenCh, enChMode);
}
