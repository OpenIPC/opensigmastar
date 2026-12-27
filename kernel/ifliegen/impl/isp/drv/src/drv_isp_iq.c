#include "isp_macros.h"

static void _DRV_ISP_IqPrepareInput(ISP_ChnData_t *pChnData, IqInput_t *ptIqInput, void *ptStats)
{
    ISP_Cus3aAeOutput_t *pAe = &pChnData->cus3aData.aeOutput;
    ISP_Cus3aAwbOutput_t *pAwb = &pChnData->cus3aData.awbOutput;
    int snrTemp = 0;
    int i;

    ptIqInput->nSize = sizeof(IqInput_t);
    ptIqInput->nBV = pAe->i4BVx16384;
    ptIqInput->nGMBlendRatio = pAe->gammaBlendRatio;
    ptIqInput->nCurHDRRatio[0] = pAe->hdrRatio[0];
    ptIqInput->nCurHDRRatio[1] = pAe->hdrRatio[1];
    ptIqInput->nFrameCount = pChnData->frameCount;
    ptIqInput->n1stFrame = (pChnData->actFlag & (E_ISP_PIPE_ACTION_IQ_INIT_STATE | E_ISP_PIPE_ACTION_WDR_EF_1ST)) != E_MS_FALSE;
    DRV_ISP_SensorGetTempInfo(pChnData->snrData.bindId, &snrTemp);
    ptIqInput->nTotalGain = ((u64)pAe->ispGain[0] * pAe->snrGain[0] + 512) >> 10;
    ptIqInput->nIspGain = pAe->ispGain[0];
    ptIqInput->nIspGainHDR = pAe->ispGain[1];
    ptIqInput->nShutter = pAe->snrShutter[0];
    ptIqInput->nChipTemp = sgs_get_temp();
    ptIqInput->nSensorTemp = snrTemp;
    ptIqInput->nColorTemp = pAwb->colorTemperature;
    ptIqInput->nAwbRx1024 = pAwb->gain.r;
    ptIqInput->nAwbGx1024 = pAwb->gain.gr;
    ptIqInput->nAwbBx1024 = pAwb->gain.b;
    ptIqInput->nWdrRatiox1024 = 0x400;
    ptIqInput->nIrindex = 0;
    ptIqInput->nCropSizeW = pChnData->iqData.width;
    ptIqInput->nCropSizeH = pChnData->iqData.height;
    ptIqInput->nAwbAvgBlkX = pChnData->cus3aData.awbWin.blkNumX;
    ptIqInput->nAwbAvgBlkY = pChnData->cus3aData.awbWin.blkNumY;
    ptIqInput->nDegree = 0;
    ptIqInput->nAvgBlkX = 16;
    ptIqInput->nAvgBlkY = 16;
    ptIqInput->tAvgs = pChnData->staData.staResultRef[0];
    ptIqInput->pAwbStatis = pChnData->staData.staResultRef[1];
    ptIqInput->nBayerIIREn = HAL_ISP_BayeriirIsMode(pChnData->dnrData.level);
    ptIqInput->pHdrStats = NULL;
    if (DRV_ISP_IsYuvType(pChnData->inData.format) && pChnData->ctrlFlag & 0x20)
    {
        ptIqInput->nMode = IQ_MODE_YUV;
    }
    else if (DRV_ISP_IsRgbirType(pChnData->inData.format))
    {
        ptIqInput->nMode = IQ_MODE_RGBIR;
    }
    else if (DRV_ISP_AiHdrGetEnableState(pChnData))
    {
        ptIqInput->nMode = IQ_MODE_AIHDR;
    }
    else if (pChnData->hdrData.type == E_ISP_HDR_TYPE_COMP || pChnData->hdrData.type == E_ISP_HDR_TYPE_DCG)
    {
        ptIqInput->nMode = IQ_MODE_HDR_EMBED;
    }
    else if (pChnData->hdrData.type == E_ISP_HDR_TYPE_OFF)
    {
        ptIqInput->nMode = IQ_MODE_NORMAL;
    }
    else
    {
        ptIqInput->nMode = IQ_MODE_HDR;
        ptIqInput->bHdrDcgVsMode = pChnData->hdrData.type == E_ISP_HDR_TYPE_COMPVS;
        ptIqInput->bHdrOnlyLongMode = pChnData->hdrData.onlyLongMode;
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_HDR_LONG_INFO))
        {
            ISP_INF(123, "hdr ratio:%d exposureMask:%d bHdrOnlyLongMode:%d", pAe->hdrRatio[0], pChnData->hdrData.exposureMask, ptIqInput->bHdrOnlyLongMode);
        }
    }
    ptIqInput->nAibnrMode = DRV_ISP_AiBnrCurrentMode(pChnData);
    ptIqInput->aibnrOB = pChnData->aibnrData.aiDesc.aiBnrOB << 4;
    ptIqInput->pDefog = NULL;
    ptIqInput->tIQDebug = &pChnData->iqData.tIq[pChnData->iqData.iqActIdx].tIqDbg;
    ptIqInput->pNE0 = &pChnData->iqData.IqNE0;
    ptIqInput->pHDRDyn = &pChnData->iqData.stIspIqHdr;
    for (i = 0; i < 9; i++)
    {
        ptIqInput->nMultiLS_CaliCCM[i] = i % 4 == 0 ? 0x400 : 0;
    }
    ptIqInput->swap2Idx = pChnData->swapIdx.swap2Idx;
    switch (pChnData->inData.precision)
    {
        case E_ISP_DATA_PRECISION_8BPP:
            ptIqInput->sensorBit = 8;
            break;
        case E_ISP_DATA_PRECISION_10BPP:
            ptIqInput->sensorBit = 10;
            break;
        case E_ISP_DATA_PRECISION_12BPP:
            ptIqInput->sensorBit = 12;
            break;
        case E_ISP_DATA_PRECISION_14BPP:
            ptIqInput->sensorBit = 14;
            break;
        case E_ISP_DATA_PRECISION_16BPP:
            ptIqInput->sensorBit = 16;
            break;
        default:
            break;
    }
    if (pChnData->splitInfo.enable)
    {
        ptIqInput->splitInfo.enable = 1;
        ptIqInput->splitInfo.rows = pChnData->splitInfo.rows;
        ptIqInput->splitInfo.cols = pChnData->splitInfo.cols;
        ptIqInput->splitInfo.blks = (ISPSplitBlk_t *)pChnData->splitInfo.blks;
        ptIqInput->splitInfo.originWidth = pChnData->splitInfo.oriWidth;
        ptIqInput->splitInfo.originHeight = pChnData->splitInfo.oriHeight;
    }
    else
    {
        ptIqInput->splitInfo.enable = 0;
        ptIqInput->splitInfo.rows = 1;
        ptIqInput->splitInfo.cols = 1;
        ptIqInput->splitInfo.blks = NULL;
    }
}

static void _DRV_ISP_PrepareWqCntParam(ISP_ChnData_t *pChnData, ISP_RunState_e runState, u32 cfgFrmIqFlag, u64 *wqFrmCnt, u32 *wqFrmCntIq, u32 *wqFrmCntDgain, u32 *wqFrmCntAe)
{
    u32 snrDelay;
    bool isRealTimeMode;
    bool useSnrFrameId;

    isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
    useSnrFrameId = DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId) && !pChnData->inject3aProc;
    if (isRealTimeMode)
    {
        *wqFrmCntIq = pChnData->isp3aFrmCntInfo.frmCntDiffApplyIq;
        *wqFrmCntDgain = pChnData->isp3aFrmCntInfo.frmCntDiffIspGain;
        *wqFrmCnt = pChnData->frameCount;
        if (cfgFrmIqFlag & (E_ISP_CFG_FRAME_IQ_ADD_SENSOR | E_ISP_CFG_FRAME_IQ_ADD_3A | E_ISP_CFG_FRAME_IQ_ADD_AE))
        {
            *wqFrmCnt += 1;
        }
        if (runState == E_ISP_RUN_STATE_INIT)
        {
            *wqFrmCntIq = 0;
            *wqFrmCntDgain = 0;
        }
        return;
    }
    if (!(cfgFrmIqFlag & (E_ISP_CFG_FRAME_IQ_ADD_SENSOR | E_ISP_CFG_FRAME_IQ_ADD_3A | E_ISP_CFG_FRAME_IQ_ADD_AE | E_ISP_CFG_FRAME_IQ_ADD_DGAIN)))
    {
        if (!useSnrFrameId)
        {
            *wqFrmCnt = pChnData->frameCount;
        }
        else if (runState == E_ISP_RUN_STATE_EXEC_SENSOR)
        {
            *wqFrmCnt = DRV_ISP_SensorGetFrameCnt(pChnData->snrData.vifChnId);
        }
        else
        {
            *wqFrmCnt = pChnData->metaInfo;
        }
        return;
    }
    if (useSnrFrameId)
    {
        pChnData->snrData.curSnrFid = DRV_ISP_SensorGetFrameCnt(pChnData->snrData.vifChnId);
        if (runState == E_ISP_RUN_STATE_INIT || runState == E_ISP_RUN_STATE_SET_AE)
        {
            pChnData->snrData.lastSnrFid = pChnData->snrData.curSnrFid;
        }
        if (runState == E_ISP_RUN_STATE_INIT)
        {
            snrDelay = 1;
        }
        else
        {
            snrDelay = IQ_MAX(pChnData->snrData.aeGainDelay, pChnData->snrData.aeShutterDelay);
        }
        *wqFrmCntIq = snrDelay;
        *wqFrmCntDgain = snrDelay;
        *wqFrmCntAe = 0;
        *wqFrmCnt = pChnData->snrData.lastSnrFid + 1;
    }
    else
    {
        pChnData->snrData.curSnrFid = 0;
        pChnData->snrData.lastSnrFid = 0;
        snrDelay = runState != E_ISP_RUN_STATE_INIT && !pChnData->inject3aProc;
        *wqFrmCntIq = snrDelay;
        *wqFrmCntDgain = snrDelay;
        *wqFrmCntAe = !pChnData->inject3aProc;
        *wqFrmCnt = pChnData->frameCount;
    }
    if (runState == E_ISP_RUN_STATE_INIT)
    {
        *wqFrmCnt = 1;
    }
}

void DRV_ISP_IqSwitchIndex(ISP_ChnData_t *pChnData)
{
    u32 lastIdx = pChnData->iqData.iqActIdx;
    u32 iqActIdx = (lastIdx + 1) % 3;

    pChnData->iqData.iqActIdx = iqActIdx;
    lastIdx = iqActIdx == 0 ? 2 : iqActIdx - 1;
    CamOsMemcpy(&pChnData->iqData.tIq[iqActIdx], &pChnData->iqData.tIq[lastIdx], sizeof(IqInfo_t));
}

void DRV_ISP_IqUpdateDirtyShd(ISP_ChnData_t *pChnData)
{
    DrvIspShd_t *pIspShd = &pChnData->iqData.tIq[pChnData->iqData.iqActIdx].tIqOutput.tIsp;

    CamOsMemcpy(pChnData->iqData.iqDirtyPerFrame + pChnData->iqData.iqPerFrmActIdx, pIspShd->dirty, sizeof(pIspShd->dirty));
    CamOsMemset(pIspShd->dirty, 0, sizeof(pIspShd->dirty));
}

void DRV_ISP_IqSwitchPerFrameIndex(ISP_ChnData_t *pChnData)
{
    u32 actIdx = (pChnData->iqData.iqPerFrmActIdx + 1) % 9;
    u32 lastIdx = actIdx == 0 ? 8 : actIdx - 1;

    pChnData->iqData.iqPerFrmActIdx = actIdx;
    CamOsMemcpy(&pChnData->iqData.tIqShdPerFrm[actIdx], &pChnData->iqData.tIqShdPerFrm[lastIdx], sizeof(HalIspRegShadowPerFrame_t));
}

void DRV_ISP_IqSyncPerFrameShd(ISP_ChnData_t *pChnData)
{
    CamOsMemcpy(pChnData->iqData.tIqShdPerFrm + pChnData->iqData.iqPerFrmActIdx, &pChnData->iqData.tIq[pChnData->iqData.iqActIdx].tIqOutput.tIsp.ShdPerFrame, sizeof(HalIspRegShadowPerFrame_t));
    CamOsMemcpy(pChnData->mloadData.pVirtMloadShd + pChnData->iqData.iqPerFrmActIdx, &pChnData->iqData.tIq[pChnData->iqData.iqActIdx].tIqOutput.tMload, sizeof(DrvMloadShd_t));
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_IQ_MLOAD_FRAME))
    {
        ISP_INF(364, "[ch=%d][frm=%lld]mload iq frame: %d\n", pChnData->chn, pChnData->frameCount, pChnData->iqData.iqPerFrmActIdx);
    }
}

void DRV_ISP_IqRefreshGainData(ISP_ChnData_t *pChnData)
{
    ISP_Cus3aAeOutput_t *pAeOutput = &pChnData->cus3aData.aeOutput;
    IqInfo_t *pIq = &pChnData->iqData.tIq[pChnData->iqData.iqActIdx];
    u8 vifChnId[2] = {0};
    u32 ispGain;

    if (DRV_ISP_AiHdrGetEnableState(pChnData))
    {
        pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = 1024;
        pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = 1024;
        pIq->tIqOutput.tIsp.Shd.isp_gain_post = 1024;
    }
    else if (pChnData->hdrData.ispHdrPipeNum > 1)
    {
        if (HAL_ISP_HdrGetVifChnIdx(&pChnData->hdrData, vifChnId, 2) != 0)
        {
            ISP_ERR(417, "fail to get vif chn id\n");
            return;
        }
        if (DRV_ISP_AiBnrCurrentMode(pChnData) == 3)
        {
            pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = pIq->tIqOutput.tIsp.Shd.isp_pre_gain;
            pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = 1024;
            pIq->tIqOutput.tIsp.Shd.isp_gain_post = pIq->tIqOutput.tIsp.Shd.isp_post_gain;
        }
        else if (DRV_ISP_AiBnrCurrentMode(pChnData) == 2)
        {
            pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = pIq->tIqOutput.tIsp.Shd.isp_pre_gain;
            pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = pIq->tIqOutput.tIsp.Shd.isp_pre_gain;
            pIq->tIqOutput.tIsp.Shd.isp_gain_post = pIq->tIqOutput.tIsp.Shd.isp_post_gain;
        }
        else
        {
            pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = pAeOutput->ispGain[vifChnId[0]];
            pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = pAeOutput->ispGain[vifChnId[1]];
            pIq->tIqOutput.tIsp.Shd.isp_gain_post = 1024;
        }
    }
    else
    {
        ispGain = pAeOutput->ispGain[0];
        pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = 1024;
        if (DRV_ISP_AiBnrCurrentMode(pChnData) == 1)
        {
            pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = 1024;
            pIq->tIqOutput.tIsp.Shd.isp_gain_post = pIq->tIqOutput.tIsp.Shd.isp_post_gain;
        }
        else if (pIq->tIqOutput.nISPPosition == 1)
        {
            pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = 1024;
            pIq->tIqOutput.tIsp.Shd.isp_gain_post = ispGain;
        }
        else
        {
            pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = ispGain;
            pIq->tIqOutput.tIsp.Shd.isp_gain_post = 1024;
        }
    }
}

void DRV_ISP_DoIq(ISP_ChnData_t *pChnData, void *ptStats)
{
    ISP_Cus3aAeOutput_t *pAe = ptStats;
    bool wbgIsHdrMode;
    u32 iqActIdx;
    IqInput_t *ptIqInput;
    IqInfo_t *pTIq;

    iqActIdx = pChnData->iqData.iqActIdx;
    pTIq = &pChnData->iqData.tIq[iqActIdx];
    wbgIsHdrMode = false;
    ptIqInput = NULL;
    if (pTIq->hIq == NULL)
    {
        ISP_ERR(481, "null pointer err\n");
        return;
    }
    ptIqInput = ISP_SYS_MemAlloc(sizeof(IqInput_t));
    if (ptIqInput == NULL)
    {
        return;
    }
    CamOsMemset(&pTIq->tIqOutput.tIsp.Shd.wbg, 0, sizeof(IqWbgCfg_t));
    if (pChnData->hdrData.ispHdrPipeNum > 1)
    {
        wbgIsHdrMode = !DRV_ISP_AiHdrGetEnableState(pChnData);
    }
    pTIq->tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = wbgIsHdrMode;
    pTIq->tIqOutput.tIsp.Shd.wbg.r_gain = pChnData->cus3aData.awbOutput.gain.r;
    pTIq->tIqOutput.tIsp.Shd.wbg.gr_gain = pChnData->cus3aData.awbOutput.gain.gr;
    pTIq->tIqOutput.tIsp.Shd.wbg.gb_gain = pChnData->cus3aData.awbOutput.gain.gb;
    pTIq->tIqOutput.tIsp.Shd.wbg.b_gain = pChnData->cus3aData.awbOutput.gain.b;
    _DRV_ISP_IqPrepareInput(pChnData, ptIqInput, pAe);
    ptIqInput->bIsUpdateHDRRatio = E_MS_FALSE;
    if (pChnData->ctrlFlag & 0x30)
    {
        DoIq(pTIq->hIq, ptIqInput, &pTIq->tIqOutput);
    }
    ptIqInput->nPreHDRRatio[0] = pChnData->cus3aData.aeOutput.hdrRatio[0];
    ptIqInput->nPreHDRRatio[1] = pChnData->cus3aData.aeOutput.hdrRatio[1];
    if (ptIqInput != NULL)
    {
        ISP_SYS_MemRelease(&ptIqInput);
    }
}

void DRV_ISP_DoIqPerFrame(ISP_ChnData_t *pChnData, void *ptStats)
{
    ISP_Cus3aAeOutput_t *pAe = ptStats;
    iq_handle_t *pIqHandle;
    u32 limitedYCompensate;
    bool wbgIsHdrMode;
    u32 bgain;
    u32 gbgain;
    u32 grgain;
    u32 iqActIdx;
    u32 rgain;
    IqInput_t *ptIqInput;
    IqInfo_t *pTIq;

    iqActIdx = pChnData->iqData.iqActIdx;
    pTIq = &pChnData->iqData.tIq[iqActIdx];
    wbgIsHdrMode = false;
    ptIqInput = NULL;
    if (pTIq->hIq == NULL)
    {
        ISP_ERR(538, "null pointer err\n");
        return;
    }
    ptIqInput = ISP_SYS_MemAlloc(sizeof(IqInput_t));
    if (ptIqInput == NULL)
    {
        return;
    }
    pIqHandle = pTIq->hIq;
    CamOsMemset(&pTIq->tIqOutput.tIsp.Shd.wbg, 0, sizeof(IqWbgCfg_t));
    if (pChnData->hdrData.ispHdrPipeNum > 1)
    {
        wbgIsHdrMode = !DRV_ISP_AiHdrGetEnableState(pChnData);
    }
    pTIq->tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = wbgIsHdrMode;
    if (pIqHandle->IQAPI20.AWBALIGN.bEnable == E_SS_IQ_FALSE)
    {
        pTIq->tIqOutput.tIsp.Shd.wbg.r_gain = pChnData->cus3aData.awbOutput.gain.r;
        pTIq->tIqOutput.tIsp.Shd.wbg.gr_gain = pChnData->cus3aData.awbOutput.gain.gr;
        pTIq->tIqOutput.tIsp.Shd.wbg.gb_gain = pChnData->cus3aData.awbOutput.gain.gb;
        pTIq->tIqOutput.tIsp.Shd.wbg.b_gain = pChnData->cus3aData.awbOutput.gain.b;
    }
    else
    {
        limitedYCompensate = pIqHandle->IQAPI20.AWBALIGN.u32YCompensate;
        rgain = pIqHandle->IQAPI20.AWBALIGN.u16Rgain;
        grgain = pIqHandle->IQAPI20.AWBALIGN.u16Grgain;
        gbgain = pIqHandle->IQAPI20.AWBALIGN.u16Gbgain;
        bgain = pIqHandle->IQAPI20.AWBALIGN.u16Bgain;
        if (limitedYCompensate * rgain > 0x7fffff || limitedYCompensate * grgain > 0x7fffff || limitedYCompensate * gbgain > 0x7fffff || limitedYCompensate * bgain > 0x7fffff)
        {
            if (grgain < rgain)
            {
                grgain = rgain;
            }
            if (grgain < gbgain)
            {
                grgain = gbgain;
            }
            if (bgain < grgain)
            {
                bgain = grgain;
            }
            limitedYCompensate = 0x7ffc00 / bgain;
        }
        pTIq->tIqOutput.tIsp.Shd.wbg.r_gain = limitedYCompensate * rgain >> 10;
        pTIq->tIqOutput.tIsp.Shd.wbg.gr_gain = limitedYCompensate * pIqHandle->IQAPI20.AWBALIGN.u16Grgain >> 10;
        pTIq->tIqOutput.tIsp.Shd.wbg.gb_gain = limitedYCompensate * pIqHandle->IQAPI20.AWBALIGN.u16Gbgain >> 10;
        pTIq->tIqOutput.tIsp.Shd.wbg.b_gain = pIqHandle->IQAPI20.AWBALIGN.u16Bgain * limitedYCompensate >> 10;
    }
    _DRV_ISP_IqPrepareInput(pChnData, ptIqInput, pAe);
    if (ptIqInput->bIsUpdateHDRRatio == E_MS_TRUE)
    {
        ptIqInput->nCurHDRRatio[0] = pChnData->cus3aData.aeOutput.hdrRatio[0];
        ptIqInput->nCurHDRRatio[1] = pChnData->cus3aData.aeOutput.hdrRatio[1];
    }
    if (pChnData->ctrlFlag & 0x30)
    {
        DoIqPerFrame(pTIq->hIq, ptIqInput, &pTIq->tIqOutput);
    }
    ptIqInput->nPreHDRRatio[0] = pChnData->cus3aData.aeOutput.hdrRatio[0];
    ptIqInput->nPreHDRRatio[1] = pChnData->cus3aData.aeOutput.hdrRatio[1];
    ptIqInput->bIsUpdateHDRRatio = E_MS_TRUE;
    if (ptIqInput != NULL)
    {
        ISP_SYS_MemRelease(&ptIqInput);
    }
}

int DRV_ISP_ReadIqData(u32 dev, u32 ch, void *pBuf, u32 bufSize)
{
    int nRet;
    CamFsFd fIspBinFile;
    char szFileName[64];

    fIspBinFile = NULL;
    ISP_INF(618, "[%s] isp root:%s, iqfile chn:%d\n", "DRV_ISP_ReadIqData", DRV_ISP_ModuleGetIspRoot(dev), ch);
    CamOsSprintf(szFileName, "%s/iqfile%d.bin", DRV_ISP_ModuleGetIspRoot(dev), ch);
    if (CamFsOpen(&fIspBinFile, szFileName, 0x10001, 0) == CAM_FS_OK)
    {
        nRet = CamFsRead(fIspBinFile, pBuf, bufSize);
        CamFsClose(fIspBinFile);
        return nRet;
    }
    CamOsPrintf("*** failed to open iq file %s ****\n", szFileName);
    return 0;
}

int DRV_ISP_LoadIqFile(u32 dev, u32 ch, void **hnd)
{
    int nIqSize;
    int nRetFileSize;
    int nChecksum;
    int nRet;
    u32 *pAlignIqBuf;
    void *pIqBuf;

    pIqBuf = NULL;
    if (hnd == NULL)
    {
        ISP_ERR(647, "null pointer err\n");
        return -1;
    }
    if (DRV_IQ_RWCFG_InitDbgBuf(hnd) != 0)
    {
        ISP_ERR(650, "alloc iq buffer fail\n");
        return -1;
    }
    nIqSize = DRV_IQ_RWCFG_GetDbgBufSize(*hnd);
    pIqBuf = ISP_SYS_MemCalloc(1, (nIqSize + 31) / 16 * 16 + 64);
    if (pIqBuf == NULL)
    {
        ISP_ERR(655, "null pointer err\n");
        DRV_IQ_RWCFG_ReleaseDBGInfo((ISP_CFG_BUF_HANDLE **)hnd);
        return -1;
    }
    pAlignIqBuf = (u32 *)(((int)pIqBuf + 63) & 0xffffffc0);
    nRetFileSize = DRV_ISP_ReadIqData(dev, ch, pAlignIqBuf, nIqSize);
    ISP_INF(660, "FileSize:%d\n", nRetFileSize);
    if (nRetFileSize < 1)
    {
        nRetFileSize = IspAlgoReadIqBinH(pAlignIqBuf, nIqSize);
        ISP_INF(665, "Load default iq size = %d, GetDbgBufSize = %d\n", nRetFileSize, nIqSize);
    }
    nChecksum = DRV_IQ_RWCFG_InitBinInfo(*hnd, pAlignIqBuf);
    if (*pAlignIqBuf != nChecksum)
    {
        nRetFileSize = IspAlgoReadIqBinH(pAlignIqBuf, nIqSize);
        nChecksum = DRV_IQ_RWCFG_InitBinInfo(*hnd, pAlignIqBuf);
    }
    nRet = 0;
    if (nRetFileSize < 1 || *pAlignIqBuf != nChecksum)
    {
        ISP_ERR(678, "Error! nRetFileSize = %d, checksum = 0x%x, *pAlignIqBuf = 0x%x\n", nRetFileSize, nChecksum, *pAlignIqBuf);
        nRet = -1;
    }
    ISP_SYS_MemRelease(&pIqBuf);
    return nRet;
}

void DRV_ISP_UnloadIqFile(u32 nSensorId, void **hnd)
{
    if (hnd != NULL)
    {
        DRV_IQ_RWCFG_ReleaseDBGInfo((ISP_CFG_BUF_HANDLE **)hnd);
        return;
    }
    ISP_ERR(698, "line:%d error!\n", 698);
}

int DRV_ISP_ApplyStaGain(u32 dev, ISP_ChnData_t *pChnData)
{
    return 0;
}

int DRV_ISP_IqApplyDgain(u32 dev, u32 gainPreP0, u32 gainP0, u32 gainP1, u32 gainPost)
{
    HAL_ISP_IqSetDgainP0(gp_ispModule->ispHwDev[dev]->halHnd, gainPreP0, gainP0);
    HAL_ISP_IqSetDgainP1(gp_ispModule->ispHwDev[dev]->halHnd, gainP1);
    HAL_ISP_IqSetDgainPost(gp_ispModule->ispHwDev[dev]->halHnd, gainPost);
    return 0;
}

void DRV_ISP_IqApplyIqFE(ISP_ChnData_t *pChnData, u32 iqIndex, u32 iqPerFrameIndex)
{
    bool isRealTimeMode;
    HalIspRegShadow_t *pIspRegShd;
    HalIspRegShadowPerFrame_t *pIspRegShdPerFrame;
    u32 nIqBlk;
    ISP_Device_t *pDev;
    u32 actType;

    if (pChnData->iqData.IqNE0.dummy2 == 219)
    {
        return;
    }
    pDev = gp_ispModule->ispHwDev[pChnData->dev];
    pIspRegShd = &pChnData->iqData.tIq[iqIndex].tIqOutput.tIsp.Shd;
    pIspRegShdPerFrame = &pChnData->iqData.tIqShdPerFrm[iqPerFrameIndex];
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_IQ_SHADOW_FE))
    {
        ISP_INF(790, "Fe Apply iq ch:%u sid:%u iqIndex:%u perFrameActId:%u", pChnData->chn, pChnData->splitInfo.curWorkSliceId, iqIndex, iqPerFrameIndex);
    }
    for (nIqBlk = 0; nIqBlk < 72; nIqBlk++)
    {
        if (!HAL_ISP_DbgGetSkipFuncCfg(pChnData->dev, pChnData->chn, E_ISP_SKIP_FUNC_APPLY_IQ_ALL))
        {
            if (!HAL_ISP_DbgGetSkipFuncCfg(pChnData->dev, pChnData->chn, E_ISP_SKIP_FUNC_WDR_LOC) || nIqBlk != E_SHAD_WDRLOC)
            {
                isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
                if (!isRealTimeMode || (pDev->enableChnCount > 1 || pChnData->iqData.iqDirtyPerFrame[iqPerFrameIndex][nIqBlk] != 0 || pChnData->actFlag & E_ISP_PIPE_ACTION_IQ_APPLY_FE))
                {
                    switch (nIqBlk)
                    {
                        case E_SHAD_DECOMP:
                            HAL_ISP_IqApplyDecomp(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_FPN:
                            HAL_ISP_ApplyFpn(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_FPN_P1:
                            HAL_ISP_ApplyFpnP1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_OBC_P1:
                            HAL_ISP_ApplyObcP1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_HDR:
                            HAL_ISP_ApplyHdr(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_DPC:
                            HAL_ISP_ApplyDpc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_GE:
                            HAL_ISP_ApplyGe(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_ANTICT:
                            HAL_ISP_ApplyAntict(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_RGBIR:
                            HAL_ISP_ApplyRgbir(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_SPIKENR:
                            HAL_ISP_ApplySpikeNr(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_SDC:
                            HAL_ISP_ApplySdc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_BNR:
                            HAL_ISP_ApplyBnr(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_OBC_P2:
                            HAL_ISP_ApplyObcP2(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_DOBC0:
                            HAL_ISP_ApplyDobc0(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_OGO:
                            HAL_ISP_ApplyOgo(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_OBC_STA_PIPE:
                            HAL_ISP_ApplyObcStaPipe(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_LSC_STA_PIPE:
                            HAL_ISP_ApplyLscStaPipe(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_ALSC_STA_PIPE:
                            HAL_ISP_ApplyAlscStaPipe(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_DECOMP_P1:
                            HAL_ISP_ApplyDecompP1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_OBC_P0:
                            HAL_ISP_ApplyObc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        default:
                            continue;
                    }
                    pChnData->iqData.iqDirtyPerFrame[iqPerFrameIndex][nIqBlk] = 0;
                }
            }
        }
    }
    pChnData->actFlag &= ~E_ISP_PIPE_ACTION_IQ_APPLY_FE;
    if (!(pChnData->ctrlFlag & 0xc0))
    {
        return;
    }
    actType = E_ISP_MLOAD_ID_ACT_FRAME_ACTIVE;
    if (!DRV_ISP_IsRealTimeMode(pChnData->inputMode))
    {
        actType |= E_ISP_MLOAD_ID_ACT_FORCE;
    }
    pChnData->mloadData.curSliceId = pChnData->splitInfo.curWorkSliceId;
    pChnData->mloadData.mloadFireResultFe = DRV_ISP_MloadCombieSet(pChnData, &pChnData->mloadData, pChnData->mloadData.pVirtMloadShd + iqPerFrameIndex, actType, 1);
}

void DRV_ISP_IqApplyIqBE(ISP_ChnData_t *pChnData, u32 iqIndex, u32 iqPerFrameIndex)
{
    bool isRealTimeMode;
    HalIspRegShadow_t *pIspRegShd;
    HalIspRegShadowPerFrame_t *pIspRegShdPerFrame;
    u32 nIqBlk;
    ISP_Device_t *pDev;
    u32 actType;

    if (pChnData->iqData.IqNE0.dummy2 == 219)
    {
        return;
    }
    pDev = gp_ispModule->ispHwDev[pChnData->dev];
    pChnData->iqData.excutePerFrmActIdx = iqPerFrameIndex;
    pIspRegShd = &pChnData->iqData.tIq[iqIndex].tIqOutput.tIsp.Shd;
    pIspRegShdPerFrame = &pChnData->iqData.tIqShdPerFrm[iqPerFrameIndex];
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_IQ_SHADOW_BE))
    {
        ISP_INF(916, "BE Apply iq ch:%u iqIndex:%u perFrameActId:%u", pChnData->chn, iqIndex, iqPerFrameIndex);
    }
    for (nIqBlk = 0; nIqBlk < 72; nIqBlk++)
    {
        if (!HAL_ISP_DbgGetSkipFuncCfg(pChnData->dev, pChnData->chn, E_ISP_SKIP_FUNC_APPLY_IQ_ALL))
        {
            if (!HAL_ISP_DbgGetSkipFuncCfg(pChnData->dev, pChnData->chn, E_ISP_SKIP_FUNC_WDR_LOC) || nIqBlk != E_SHAD_WDRLOC)
            {
                isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
                if (!isRealTimeMode || (pDev->enableChnCount > 1 || pChnData->iqData.iqDirtyPerFrame[iqPerFrameIndex][nIqBlk] != 0 || pChnData->actFlag & E_ISP_PIPE_ACTION_IQ_APPLY_BE))
                {
                    switch (nIqBlk)
                    {
                        case E_SHAD_NR3D:
                            HAL_ISP_Apply3dnr(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_NR3D_P1:
                        case E_SHAD_NR3D_NE_P1:
                        case E_SHAD_NLM:
                        case E_SHAD_ACLUT:
                        case E_SHAD_WDRGBL:
                        case E_SHAD_Y2R:
                            break;
                        case E_SHAD_OBC:
                            HAL_ISP_ApplyObcb(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_GAMA_16TO16_ISP:
                            HAL_ISP_ApplyGamma16to16Isp(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_GAMA_C2C_P1_ISP:
                            HAL_ISP_ApplyGammaC2CP1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_LSC:
                            HAL_ISP_ApplyLsc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_LSC_P1:
                            HAL_ISP_ApplyLscP1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_ALSC:
                            HAL_ISP_ApplyAlsc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame, pChnData->splitInfo.curWorkSliceId);
                            break;
                        case E_SHAD_ALSC_P1:
                            HAL_ISP_ApplyAlscP1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_WDRLOC:
                            HAL_ISP_ApplyWdrLoc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_DM:
                            HAL_ISP_ApplyDm(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_CCM:
                            HAL_ISP_ApplyCcm(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_HSV:
                            HAL_ISP_ApplyHsv(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_GAMA_C2A_ISP:
                            HAL_ISP_ApplyGammaC2A(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_R2Y:
                            HAL_ISP_ApplyR2Y(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_WDRTBL:
                            HAL_ISP_ApplyWdrTbl(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_NR3D_NE:
                            HAL_ISP_Apply3dnrNe(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_XNR:
                            HAL_ISP_ApplyXnr(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_YEE:
                            HAL_ISP_ApplyYee(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_SIIR:
                            HAL_ISP_ApplySiir(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_PFC:
                            HAL_ISP_ApplyPfc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_LCE:
                            HAL_ISP_ApplyLce(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_DLC:
                            HAL_ISP_ApplyDlc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_UVC:
                            HAL_ISP_ApplyUvc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_IXC:
                            HAL_ISP_ApplyIxc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_FCC:
                            HAL_ISP_ApplyFcc(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_ACK:
                            HAL_ISP_ApplyAck(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_ADJUV:
                            HAL_ISP_ApplyAdjUV(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_MXNR:
                            HAL_ISP_ApplyMxnr(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_YUVGAMA:
                            HAL_ISP_ApplyYuvGamma(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_YCUVM10:
                            HAL_ISP_ApplyYcuvm10(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_COLORTRANS:
                            HAL_ISP_ApplyColorTrans(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_GAMA_16TO12:
                            HAL_ISP_ApplyGamma16to12(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_GAMA_12TO16:
                            HAL_ISP_ApplyGamma12to16(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_GNR:
                            HAL_ISP_ApplyGnr(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_UVM:
                            HAL_ISP_ApplyUvm(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_DARKSHADING:
                            HAL_ISP_ApplyDs(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_YEE1:
                            HAL_ISP_ApplyYee1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_YCCT:
                            HAL_ISP_ApplyYcct(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_DEFOG:
                            HAL_ISP_ApplyDefog(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_LOG:
                            HAL_ISP_ApplyLog(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_AIBNR:
                            HAL_ISP_ApplyAiBnr(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        case E_SHAD_DOBC1:
                            HAL_ISP_ApplyDobc1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pIspRegShd, pIspRegShdPerFrame);
                            break;
                        default:
                            continue;
                    }
                    pChnData->iqData.iqDirtyPerFrame[iqPerFrameIndex][nIqBlk] = 0;
                }
            }
        }
    }
    pChnData->actFlag &= ~E_ISP_PIPE_ACTION_IQ_APPLY_BE;
    if (!(pChnData->ctrlFlag & 0xc0))
    {
        return;
    }
    actType = E_ISP_MLOAD_ID_ACT_FRAME_ACTIVE;
    if (!DRV_ISP_IsRealTimeMode(pChnData->inputMode))
    {
        actType |= E_ISP_MLOAD_ID_ACT_FORCE;
    }
    pChnData->mloadData.curSliceId = pChnData->splitInfo.curWorkSliceId;
    pChnData->mloadData.mloadFireResult = DRV_ISP_MloadCombieSet(pChnData, &pChnData->mloadData, pChnData->mloadData.pVirtMloadShd + iqPerFrameIndex, actType, 0);
}

void DRV_ISP_IqApplyBypassMode(ISP_ChnData_t *pChnData, u16 nDgainMode)
{
    u32 gainP0;
    IqWbgCfg_t tWbg;

    memset(&tWbg, 0, sizeof(tWbg));
    CamOsMemset(&tWbg, 0, sizeof(tWbg));
    if (nDgainMode == 0)
    {
        gainP0 = 0;
    }
    else
    {
        gainP0 = 0x400;
        tWbg.r_gain = 0x400;
        tWbg.gr_gain = 0x400;
        tWbg.gb_gain = 0x400;
        tWbg.b_gain = 0x400;
    }
    DRV_ISP_IqApplyDgain(pChnData->dev, gainP0, gainP0, gainP0, gainP0);
    HAL_ISP_IqSetWbgCfg(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, &tWbg);
    HAL_ISP_IqBypass(gp_ispModule->ispHwDev[pChnData->dev]->halHnd);
}

void DRV_ISP_IqFrameCntInit(ISP_ChnData_t *pChnData)
{
    u32 aeGainDelay;
    u32 aeShutterDelay;
    u32 maxShutterGain;
    u32 frmCntDiffIspGain;

    aeGainDelay = pChnData->snrData.aeGainDelay;
    aeShutterDelay = pChnData->snrData.aeShutterDelay;
    maxShutterGain = aeGainDelay;
    if (aeGainDelay < aeShutterDelay)
    {
        maxShutterGain = aeShutterDelay;
    }
    if (maxShutterGain == 0)
    {
        pChnData->isp3aFrmCntInfo.frmCntDiffSnrShutter = 0;
        pChnData->isp3aFrmCntInfo.frmCntDiffSnrGain = 0;
        frmCntDiffIspGain = 1;
    }
    else
    {
        frmCntDiffIspGain = maxShutterGain - 1;
        pChnData->isp3aFrmCntInfo.frmCntDiffSnrShutter = maxShutterGain - aeShutterDelay;
        pChnData->isp3aFrmCntInfo.frmCntDiffSnrGain = maxShutterGain - aeGainDelay;
    }
    pChnData->isp3aFrmCntInfo.frmCntDiffIspGain = frmCntDiffIspGain;
    pChnData->isp3aFrmCntInfo.frmCntDiffApplyIq = 1;
    pChnData->isp3aFrmCntInfo.frmCntPeriodTotal = 3;
    pChnData->isp3aFrmCntInfo.frmCntDoIq = 1;
    pChnData->isp3aFrmCntInfo.frmCntSetShutter = 1;
    pChnData->isp3aFrmCntInfo.frmCntSetGain = 1;
    pChnData->isp3aFrmCntInfo.frmCntShadowFrameStart = 2;
    pChnData->isp3aFrmCntInfo.frmCntShadowFrameEnd = 2;
}

void DRV_ISP_IqSizeInit(ISP_ChnData_t *pChnData)
{
    ISP_IQ_IF_SetMirrorFlip(pChnData->iqData.tIq[pChnData->iqData.iqActIdx].hIq, pChnData->rotData.type);
}

int DRV_ISP_InitIq(ISP_ChnData_t *pChnData)
{
    u32 iqActIdx;
    u32 bindId;
    IqInput_t *ptIqInput;
    u32 uloop;
    bool isSensorBindValid;
    IqInfo_t *pTIq;
    IQDEBUG_t tTempInitIqDbg = {
        .IQ_DEBUG_ENABLE_IQ = 1,
        .IQ_DEBUG_LEVEL = 0,
        .IQ_DEBUG_BLKID = 0,
        .IQ_DEBUG_PARALEV = 0,
        .IQ_DEBUG_INDSHOW = 0,
        .IQ_DEBUG_TBLSCAL = 16,
        .IQ_DEBUG_SETPROPEN = 0,
        .IQ_DEBUG_ISOFIX = 0,
        .IQ_DEBUG_ISOIND = 16,
        .IQ_DEBUG_IQ_TRIGGER = 0,
        .IQ_DEBUG_IQ_TRIGMOD = 0,
        .IQ_DEBUG_AUTOIQ = 0,
        .IQ_DEBUG_SKIPCFGVC = 0,
        .IQ_DEBUG_APISHOW = 0,
        .IQ_DEBUG_APIRESET = 0,
        .IQ_DEBUG_SKIPML = 0,
        .IQ_DEBUG_FEATURE_LEVEL = 0,
        .IQ_DEBUG_DEFOG_ENABLE = 0,
        .IQ_DEBUG_DEFOG_MODE = 0,
        .IQ_DEBUG_DEFOG_AUTO_LEVEL = 0,
        .IQ_DEBUG_DEFOG_MANUAL_LEVEL = 0,
        .IQ_DEBUG_DRC_ENABLE = 0,
        .IQ_DEBUG_DRC_WHITE_LEVEL = 0,
        .IQ_DEBUG_DRC_BLACK_LEVEL = 0,
        .IQ_DEBUG_DRC_ASYMMETRY = 0,
        .IQ_DEBUG_DRC_BRIGNT_ENHANCE = 0,
        .IQ_DEBUG_DRC_EMODE = 0,
        .IQ_DEBUG_DRC_MANUAL_LEVEL = 0,
        .IQ_DEBUG_DRC_AUTO_LEVEL = 0,
        .IQ_DEBUG_LOCWDR_TblShow = 0,
        .IQ_DEBUG_LOCWDR_TblSmooth = 10,
        .IQ_DEBUG_IRIDX_THRD_0 = 45,
        .IQ_DEBUG_IRIDX_THRD_1 = 63,
        .IQ_DEBUG_IRIDX_THRD_2 = 71,
        .IQ_DEBUG_IRIDX_THRD_3 = 150,
        .IQ_DEBUG_IRIDX_THRD_4 = 200,
        .IQ_DEBUG_NLM_MEMALLOC_EN = 0,
        .IQ_DEBUG_HIST_MEMALLOC_EN = 0,
    };

    ptIqInput = NULL;
    if (pChnData == NULL)
    {
        ISP_ERR(1219, "null pointer err\n");
        return -1;
    }
    isSensorBindValid = DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId);
    bindId = 0;
    if (isSensorBindValid)
    {
        bindId = pChnData->snrData.bindId;
    }
    if (DRV_ISP_LoadIqFile(pChnData->dev, bindId, &pChnData->iqData.sIspCfgDbgHnd) != 0)
    {
        ISP_ERR(1225, "Load iq file fail\n");
        return pChnData->iqData.sIspCfgDbgHnd == NULL ? -1 : 0;
    }
    ptIqInput = ISP_SYS_MemAlloc(sizeof(IqInput_t));
    if (ptIqInput == NULL)
    {
        ISP_ERR(1230, "null pointer err\n");
        return -1;
    }
    CamOsMemcpy(&pChnData->iqData.tIq[0].tIqDbg, &tTempInitIqDbg, sizeof(IQDEBUG_t));
    ptIqInput->nSize = 224;
    ptIqInput->nIspGain = 0x400;
    ptIqInput->nIspGainHDR = 0x400;
    ptIqInput->nTotalGain = 0x400;
    ptIqInput->nShutter = 0x8235;
    ptIqInput->nAwbGx1024 = 0x400;
    ptIqInput->nAwbBx1024 = 0x400;
    ptIqInput->nChipTemp = 36;
    ptIqInput->nSensorTemp = 36;
    ptIqInput->nWdrRatiox1024 = 0x400;
    ptIqInput->nIrindex = 0;
    ptIqInput->nColorTemp = 0x16a8;
    ptIqInput->nAwbRx1024 = 0x400;
    ptIqInput->nMultiLS_CaliCCM[0] = 0x400;
    ptIqInput->nMultiLS_CaliCCM[1] = 0;
    ptIqInput->nMultiLS_CaliCCM[2] = 0;
    ptIqInput->nMultiLS_CaliCCM[3] = 0;
    ptIqInput->nMultiLS_CaliCCM[4] = 0x400;
    ptIqInput->nMultiLS_CaliCCM[5] = 0;
    ptIqInput->nMultiLS_CaliCCM[6] = 0;
    ptIqInput->nMultiLS_CaliCCM[7] = 0;
    ptIqInput->nMultiLS_CaliCCM[8] = 0x400;
    ptIqInput->nCropSizeW = 0x780;
    ptIqInput->nCropSizeH = 0x438;
    ptIqInput->tAvgs = NULL;
    ptIqInput->pAwbStatis = NULL;
    ptIqInput->nAwbAvgBlkY = 90;
    ptIqInput->pHdrStats = NULL;
    ptIqInput->nMultiLS_CaliCCMUpdate = E_MS_FALSE;
    ptIqInput->nAvgBlkX = 16;
    ptIqInput->nAvgBlkY = 16;
    ptIqInput->tIQDebug = &pChnData->iqData.tIq[0].tIqDbg;
    ptIqInput->bIsUpdateHDRRatio = E_MS_TRUE;
    ptIqInput->pNE0 = &pChnData->iqData.IqNE0;
    ptIqInput->pDefog = &pChnData->iqData.Defog;
    ptIqInput->pHDRDyn = &pChnData->iqData.stIspIqHdr;
    ptIqInput->nMode = IQ_MODE_NORMAL;
    ptIqInput->bHdrDcgVsMode = 0;
    if (pChnData->iqData.tIq[0].hIq == NULL)
    {
        pChnData->iqData.tIq[0].hIq = IqInit(pChnData->iqData.sIspCfgDbgHnd, ptIqInput, &pChnData->iqData.tIq[0].tIqOutput);
        if (pChnData->iqData.tIq[0].hIq == NULL)
        {
            ISP_ERR(__LINE__, "init iq handle fail\n");
            ISP_SYS_MemRelease(&ptIqInput);
            return -1;
        }
    }
    CamOsMemset(&pChnData->iqData.tIq[pChnData->iqData.iqActIdx].tIqOutput.tIsp.Shd.wbg, 0, sizeof(IqWbgCfg_t));
    iqActIdx = pChnData->iqData.iqActIdx;
    pTIq = &pChnData->iqData.tIq[iqActIdx];
    pTIq->tIqOutput.tIsp.Shd.wbg.r_gain = pChnData->cus3aData.awbOutput.gain.r;
    pTIq->tIqOutput.tIsp.Shd.wbg.gr_gain = pChnData->cus3aData.awbOutput.gain.gr;
    pTIq->tIqOutput.tIsp.Shd.wbg.gb_gain = pChnData->cus3aData.awbOutput.gain.gb;
    pTIq->tIqOutput.tIsp.Shd.wbg.b_gain = pChnData->cus3aData.awbOutput.gain.b;
    for (uloop = (iqActIdx + 1) % 3; uloop < 3; uloop++)
    {
        CamOsMemcpy(&pChnData->iqData.tIq[uloop], &pChnData->iqData.tIq[pChnData->iqData.iqActIdx], sizeof(IqInfo_t));
    }
    if (ptIqInput != NULL)
    {
        ISP_SYS_MemRelease(&ptIqInput);
        ptIqInput = NULL;
    }
    DRV_ISP_IqFrameCntInit(pChnData);
    return 0;
}

void DRV_ISP_DeInitIq(ISP_ChnData_t *pChnData)
{
    u32 uloop;

    if (pChnData == NULL)
    {
        ISP_ERR(1314, "null pointer err\n");
        return;
    }
    pChnData->iqData.iqActIdx = 0;
    pChnData->iqData.iqActIdxBackUp = 0;
    pChnData->iqData.iqPerFrmActIdx = 0;
    pChnData->iqData.iqPerFrmActIdxBackUp = 0;
    IqRelease(pChnData->iqData.tIq[0].hIq);
    uloop = pChnData->iqData.iqActIdx;
    pChnData->iqData.tIq[uloop].hIq = NULL;
    while (uloop + 1 < 3)
    {
        pChnData->iqData.tIq[uloop + 1].hIq = NULL;
        uloop++;
    }
    DRV_ISP_UnloadIqFile(0, &pChnData->iqData.sIspCfgDbgHnd);
}

int DRV_ISP_UpdateIq(ISP_ChnData_t *pChnData, ISP_RunState_e runState)
{
    bool doIq;
    void *pstStats;
    u32 frmCntPeriodTotal;

    if (pChnData == NULL)
    {
        ISP_ERR(1338, "null pointer err\n");
        return -1;
    }
    if (gp_ispModule->ispHwDev[pChnData->dev]->halHnd != NULL)
    {
        if (!(pChnData->ctrlFlag & 0x33))
        {
            return 0;
        }
        frmCntPeriodTotal = pChnData->isp3aFrmCntInfo.frmCntPeriodTotal;
        pstStats = NULL;
        if (pChnData->actFlag & E_ISP_PIPE_ACTION_STA_RDY)
        {
            pstStats = pChnData->staData.staResultRef[0];
        }
        doIq = ((1 << (u32)pChnData->frameCount % frmCntPeriodTotal) & pChnData->isp3aFrmCntInfo.frmCntDoIq) != 0 || runState == E_ISP_RUN_STATE_INIT;
        if (doIq)
        {
            DRV_ISP_IqSwitchIndex(pChnData);
        }
        DRV_ISP_IqSwitchPerFrameIndex(pChnData);
        if (doIq)
        {
            DRV_ISP_DoIq(pChnData, pstStats);
        }
        DRV_ISP_DoIqPerFrame(pChnData, pstStats);
        DRV_ISP_IqRefreshGainData(pChnData);
        DRV_ISP_IqUpdateDirtyShd(pChnData);
        DRV_ISP_IqSyncPerFrameShd(pChnData);
        return 0;
    }
    ISP_ERR(1341, "null pointer err\n");
    return -1;
}

int DRV_ISP_ConfigFrameIq(ISP_ChnData_t *pChnData, ISP_RunState_e runState)
{
    bool addSensor;
    bool wbgIsHdrMode;
    u32 cfgFrmIqFlag;
    u32 dgainRet;
    u32 wqFrmCntDiffApplyIq;
    u32 wqFrmCntDiffApplyDgain;
    u32 wqFrmCntDiffApplyAe;
    u32 ret;
    ISP_Sync3aGroup_t *pSync3aGroup;
    u32 sync3aMasterCh;
    bool realtimeMode;
    u32 iqActIdx;
    mi_vif_InternalMetaData_t vifMetaData;
    u64 wqFrmCnt;
    IqInfo_t *pTIq;

    wqFrmCnt = 0;
    wqFrmCntDiffApplyIq = 0;
    wqFrmCntDiffApplyDgain = 0;
    wqFrmCntDiffApplyAe = 0;
    memset(&vifMetaData, 0, sizeof(vifMetaData));
    if (pChnData == NULL)
    {
        ISP_ERR(1429, "null pointer err\n");
        return 0xffffffff;
    }
    if (gp_ispModule->ispHwDev[pChnData->dev]->halHnd == NULL)
    {
        ISP_ERR(1432, "null pointer err\n");
        return 0xffffffff;
    }
    realtimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
    DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId);
    HAL_ISP_ReadIqNoiseEst(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, &pChnData->iqData.IqNE0.dummy2);
    switch (runState)
    {
        case E_ISP_RUN_STATE_INIT:
            if (realtimeMode)
            {
                cfgFrmIqFlag = E_ISP_CFG_FRAME_IQ_ADD_3A | E_ISP_CFG_FRAME_IQ_ADD_DGAIN | E_ISP_CFG_FRAME_IQ_EXEC_3A | E_ISP_CFG_FRAME_IQ_EXEC_DGAIN;
            }
            else
            {
                cfgFrmIqFlag = E_ISP_CFG_FRAME_IQ_ADD_3A | E_ISP_CFG_FRAME_IQ_ADD_DGAIN;
            }
            break;
        case E_ISP_RUN_STATE_RUNTIME:
            if (realtimeMode)
            {
                cfgFrmIqFlag = E_ISP_CFG_FRAME_IQ_EXEC_SENSOR | E_ISP_CFG_FRAME_IQ_EXEC_3A | E_ISP_CFG_FRAME_IQ_EXEC_DGAIN;
            }
            else
            {
                cfgFrmIqFlag = E_ISP_CFG_FRAME_IQ_EXEC_3A | E_ISP_CFG_FRAME_IQ_EXEC_AE | E_ISP_CFG_FRAME_IQ_EXEC_DGAIN;
            }
            break;
        case E_ISP_RUN_STATE_EXEC_SENSOR:
            cfgFrmIqFlag = E_ISP_CFG_FRAME_IQ_EXEC_SENSOR;
            break;
        case E_ISP_RUN_STATE_SET_AE:
            cfgFrmIqFlag = E_ISP_CFG_FRAME_IQ_ADD_SENSOR;
            break;
        case E_ISP_RUN_STATE_SET_AWB:
            if (realtimeMode)
            {
                cfgFrmIqFlag = E_ISP_CFG_FRAME_IQ_ADD_3A | E_ISP_CFG_FRAME_IQ_ADD_DGAIN;
            }
            else
            {
                cfgFrmIqFlag = E_ISP_CFG_FRAME_IQ_ADD_3A | E_ISP_CFG_FRAME_IQ_ADD_AE | E_ISP_CFG_FRAME_IQ_ADD_DGAIN;
            }
            break;
        default:
            cfgFrmIqFlag = 0;
            break;
    }
    _DRV_ISP_PrepareWqCntParam(pChnData, runState, cfgFrmIqFlag, &wqFrmCnt, &wqFrmCntDiffApplyIq, &wqFrmCntDiffApplyDgain, &wqFrmCntDiffApplyAe);
    if (cfgFrmIqFlag & E_ISP_CFG_FRAME_IQ_ADD_SENSOR && pChnData->ctrlFlag & 1 && pChnData->cus3aData.aeOutput.change != 0)
    {
        pSync3aGroup = pChnData->cus3aData.pRefSync3aGroup;
        if (!DRV_ISP_IsUserSnrMode())
        {
            addSensor = true;
            if (pSync3aGroup == NULL || !(pSync3aGroup->type & 0x10))
            {
                if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_ADD_SENSOR))
                {
                    ISP_INF(1535, "[chn=%d][frm=%llu]Add Sensor runState:%u\n", pChnData->chn, wqFrmCnt, runState);
                }
            }
            else
            {
                sync3aMasterCh = 0;
                DRV_ISP_Sync3aGetMasterChId(pSync3aGroup->id, &sync3aMasterCh);
                if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_ADD_SYNC3A))
                {
                    ISP_INF(1522, "[chn=%d][frm=%llu]%s Sync3a masterChn:%d runState:%u\n", pChnData->chn, wqFrmCnt, sync3aMasterCh == pChnData->chn ? "Add" : "Skip", sync3aMasterCh, runState);
                }
                addSensor = pChnData->chn == sync3aMasterCh;
            }
            if (addSensor)
            {
                DRV_ISP_WqAddSensorShutterGain(pChnData->snrData.vifChnId, pChnData, wqFrmCnt, pChnData->isp3aFrmCntInfo.frmCntDiffSnrShutter, pChnData->isp3aFrmCntInfo.frmCntDiffSnrGain);
            }
        }
        else
        {
            if (DRV_ISP_LogGetPoint(E_ISP_LOG_USRSNR_WQ))
            {
                ISP_INF(1511, "[chn=%d][frm=%llu]Add Sensor runState:%u\n", pChnData->chn, wqFrmCnt, runState);
            }
            DRV_ISP_WqAddUserSensorRegister(pChnData->snrData.vifChnId, pChnData, wqFrmCnt);
        }
    }
    if (cfgFrmIqFlag & E_ISP_CFG_FRAME_IQ_ADD_DGAIN && pChnData->ctrlFlag & 3)
    {
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_ADD_DGAIN))
        {
            ISP_INF(1551, "[chn=%d][frm=%llu]Add DGain runState:%u diff:%d\n", pChnData->chn, wqFrmCnt, runState, wqFrmCntDiffApplyDgain);
        }
        DRV_ISP_WqAddDgain(pChnData->chn, pChnData, wqFrmCnt, wqFrmCntDiffApplyDgain);
    }
    if (cfgFrmIqFlag & E_ISP_CFG_FRAME_IQ_ADD_3A && pChnData->ctrlFlag & 0x30)
    {
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_ADD_3A))
        {
            ISP_INF(1568, "[chn=%d][frm=%llu]Add IqShadow runState:%u diff:%d\n", pChnData->chn, wqFrmCnt, runState, wqFrmCntDiffApplyIq);
        }
        DRV_ISP_WqAddIqShadow(pChnData->chn, pChnData, wqFrmCnt, wqFrmCntDiffApplyIq);
    }
    if (cfgFrmIqFlag & E_ISP_CFG_FRAME_IQ_ADD_AE && pChnData->ctrlFlag & 1)
    {
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_ADD_AE))
        {
            ISP_INF(1578, "[chn=%d][frm=%llu]Add AE runState:%u diff:%d\n", pChnData->chn, pChnData->frameCount + 1, runState, wqFrmCntDiffApplyAe);
        }
        DRV_ISP_WqAddAeOutputParam(pChnData->chn, pChnData, pChnData->frameCount + 1, wqFrmCntDiffApplyAe);
    }
    if (cfgFrmIqFlag & E_ISP_CFG_FRAME_IQ_EXEC_SENSOR && pChnData->ctrlFlag & 1)
    {
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_EXEC_SENSOR))
        {
            ISP_INF(1592, "[chn=%d][frm=%llu]Execute Sensor runState:%u\n", pChnData->chn, wqFrmCnt, runState);
        }
        if (DRV_ISP_GetUserSensorShutterGain(pChnData->snrData.vifChnId, &vifMetaData) == 1)
        {
            pChnData->cus3aData.aeOutput.snrShutter[0] = vifMetaData.u32SnrShutter;
            pChnData->cus3aData.aeOutput.snrGain[0] = vifMetaData.u32SnrGain;
            DRV_ISP_WorkQueueFlush(&pChnData->workQueue);
            pChnData->cus3aData.resumeCus3a = true;
        }
        DRV_ISP_WorkQueueExecute(&pChnData->workQueue, wqFrmCnt, E_ISP_WORK_QUEUE_PARAM_TYPE_SENSOR, 1);
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_USRSNR_WQ))
        {
            ISP_INF(1607, "[ApplySnr][%d][%d] ExecFID: [%lld]\n", pChnData->dev, pChnData->chn, wqFrmCnt);
        }
        DRV_ISP_SensorAeNotify(pChnData);
    }
    ret = 0;
    if (cfgFrmIqFlag & E_ISP_CFG_FRAME_IQ_EXEC_3A)
    {
        pChnData->ispMiscInfo.applyIqResult = 0xffffffff;
        pChnData->mloadData.mloadFireResult = 255;
        pChnData->mloadData.mloadFireResultFe = 255;
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_EXEC_3A))
        {
            ISP_INF(1618, "[chn=%d][frm=%llu]Execute 3A runState:%u\n", pChnData->chn, wqFrmCnt, runState);
        }
        ret = DRV_ISP_WorkQueueExecute(&pChnData->workQueue, wqFrmCnt, E_ISP_WORK_QUEUE_PARAM_TYPE_3A, 1);
        if (pChnData->ispMiscInfo.applyIqResult != 0)
        {
            if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_EXEC_3A))
            {
                ISP_INF(1625, "[chn=%d][frm=%llu]Execute 3A fail, force execute ActIdx:%u\n", pChnData->chn, wqFrmCnt, pChnData->iqData.iqPerFrmActIdx);
            }
            if (!pChnData->aibnrData.ringMode)
            {
                DRV_ISP_IqApplyIqFE(pChnData, pChnData->iqData.iqActIdx, pChnData->iqData.iqPerFrmActIdx);
            }
            DRV_ISP_IqApplyIqBE(pChnData, pChnData->iqData.iqActIdx, pChnData->iqData.iqPerFrmActIdx);
        }
        iqActIdx = pChnData->iqData.iqActIdx;
        pTIq = &pChnData->iqData.tIq[iqActIdx];
        wbgIsHdrMode = pChnData->hdrData.ispHdrPipeNum >= 2 && !DRV_ISP_AiHdrGetEnableState(pChnData);
        pTIq->tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = wbgIsHdrMode;
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_EXEC_AWB))
        {
            ISP_INF(1648, "[chn=%d][frm=%llu]Execute AWB runState:%u r:%d gr:%d gb:%d b:%d\n", pChnData->chn, wqFrmCnt, runState, pTIq->tIqOutput.tIsp.Shd.wbg.r_gain, pTIq->tIqOutput.tIsp.Shd.wbg.gr_gain, pTIq->tIqOutput.tIsp.Shd.wbg.gb_gain, pTIq->tIqOutput.tIsp.Shd.wbg.b_gain);
        }
        HAL_ISP_IqSetWbgCfg(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, &pTIq->tIqOutput.tIsp.Shd.wbg);
    }
    if (cfgFrmIqFlag & E_ISP_CFG_FRAME_IQ_EXEC_DGAIN)
    {
        pChnData->ispMiscInfo.applyDgainResult = 0xffffffff;
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_EXEC_DGAIN))
        {
            ISP_INF(1658, "[chn=%d][frm=%llu]Execute DGain runState:%u\n", pChnData->chn, wqFrmCnt, runState);
        }
        ret = DRV_ISP_WorkQueueExecute(&pChnData->workQueue, wqFrmCnt, E_ISP_WORK_QUEUE_PARAM_TYPE_DGAIN, 1);
        if (!DRV_ISP_AiBnrRingMode(pChnData))
        {
            pChnData->ispMiscInfo.applyDgainResult = 0xffffffff;
            dgainRet = DRV_ISP_WorkQueueExecute(&pChnData->workQueue, wqFrmCnt, E_ISP_WORK_QUEUE_PARAM_TYPE_OBC_DGAIN, 1);
            ret |= dgainRet;
        }
        if (pChnData->ispMiscInfo.applyDgainResult != 0)
        {
            if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_EXEC_DGAIN))
            {
                ISP_INF(1673, "[chn=%d][frm=%llu]Execute DGain fail, force execute last Dgain\n", pChnData->chn, wqFrmCnt);
            }
            DRV_ISP_WqApplyLastDgain(pChnData->chn, pChnData);
            if (!DRV_ISP_AiBnrRingMode(pChnData))
            {
                DRV_ISP_WqApplyLastObcDgain(pChnData->chn, pChnData);
            }
        }
    }
    if (HAL_ISP_DbgGetSkipFuncCfg(pChnData->dev, pChnData->chn, E_ISP_SKIP_FUNC_BYPASS_IQ))
    {
        DRV_ISP_IqApplyBypassMode(pChnData, 1);
    }
    return ret;
}

int DRV_ISP_ConfigFrameIqFE(ISP_ChnData_t *pChnData, ISP_RunState_e runState)
{
    int ret;
    u32 wqFrmCntIq[3] = {0};
    u64 frameId;

    frameId = 0;
    _DRV_ISP_PrepareWqCntParam(pChnData, runState, 32, &frameId, wqFrmCntIq, wqFrmCntIq + 1, wqFrmCntIq + 2);
    pChnData->ispMiscInfo.applyFeIqResult = 0xffffffff;
    DRV_ISP_WorkQueueExecute(&pChnData->workQueue, frameId, E_ISP_WORK_QUEUE_PARAM_TYPE_FE, 1);
    if (pChnData->ispMiscInfo.applyFeIqResult != 0)
    {
        DRV_ISP_IqApplyIqFE(pChnData, pChnData->iqData.iqActIdx, pChnData->iqData.iqPerFrmActIdx);
    }
    pChnData->ispMiscInfo.applyDgainResult = 0xffffffff;
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_EXEC_DGAIN))
    {
        ISP_INF(1731, "[chn=%d][frm=%llu]Execute DGain runState:%u\n", pChnData->chn, frameId, runState);
    }
    ret = DRV_ISP_WorkQueueExecute(&pChnData->workQueue, frameId, E_ISP_WORK_QUEUE_PARAM_TYPE_OBC_DGAIN, 1);
    if (pChnData->ispMiscInfo.applyDgainResult == 0)
    {
        return ret;
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_EXEC_DGAIN))
    {
        ISP_INF(1739, "[chn=%d][frm=%llu]Execute DGain fail, force execute last Dgain\n", pChnData->chn, frameId);
    }
    DRV_ISP_WqApplyLastObcDgain(pChnData->chn, pChnData);
    return ret;
}

int DRV_ISP_GetInfoString(u32 dev, u32 chn, u32 frameNum, u32 poc, u32 bitrate, u32 br1s, u32 ttff, char *str)
{
    if (str == NULL)
    {
        return -1;
    }
    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(1793, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] == NULL)
    {
        ISP_ERR(1797, "dev not create\n");
        return -1;
    }
    if (gp_ispModule->ispHwDev[0]->pChnData[chn] != NULL)
    {
        return 0;
    }
    ISP_ERR(1804, "chn%d not create\n", chn);
    return -1;
}

int DRV_ISP_SyncIq(ISP_ChnData_t *pChnData)
{
    if (!(pChnData->actFlag & E_ISP_PIPE_ACTION_IQ_SYNC_STATE))
    {
        return 0;
    }
    pChnData->actFlag &= ~E_ISP_PIPE_ACTION_IQ_SYNC_STATE;
    DRV_ISP_WorkQueueFlush(&pChnData->workQueue);
    ISP_IQ_IF_ForceTrigIQ(pChnData->iqData.tIq[pChnData->iqData.iqActIdx].hIq, IQ_PA_ALL, 0);
    DRV_ISP_FullConfig(pChnData, E_ISP_RUN_STATE_INIT);
    return 0;
}
