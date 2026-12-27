#include "isp_macros.h"

void DRV_ISP_WqApplySensorShutter(void *pParam)
{
    ISP_WorkQueueParam_u *wqParam = pParam;

    if (!HAL_ISP_DbgGetSkipFuncCfg(wqParam->ISP_WorkQueueSensorParam_t.dev, wqParam->ISP_WorkQueueSensorParam_t.chn, E_ISP_SKIP_FUNC_SENSOR))
    {
        DRV_ISP_SensorSetShutter(wqParam->ISP_WorkQueueSensorParam_t.vifChn, wqParam->ISP_WorkQueueSensorParam_t.shutter);
    }
}

void DRV_ISP_WqApplySensorGain(void *pParam)
{
    ISP_WorkQueueParam_u *wqParam = pParam;

    if (!HAL_ISP_DbgGetSkipFuncCfg(wqParam->ISP_WorkQueueSensorParam_t.dev, wqParam->ISP_WorkQueueSensorParam_t.chn, E_ISP_SKIP_FUNC_SENSOR))
    {
        DRV_ISP_SensorSetGain(wqParam->ISP_WorkQueueSensorParam_t.vifChn, wqParam->ISP_WorkQueueSensorParam_t.gain);
    }
}

int DRV_ISP_WqAddSensorShutterGain(u32 vifCh, ISP_ChnData_t *pChnData, u64 frameId, u32 shutterFrameCntDiff, u32 gainFrameCntDiff)
{
    int i;
    u32 runMode;
    u32 snrHdrPipeNum;
    ISP_WorkQueueParam_u workQueueParam;
    u32 vifChn[3] = {0};
    u32 gain[3] = {0};
    u32 shutter[3] = {0};
    char shutterMsg[3][10];
    char gainMsg[3][10];

    memset(&workQueueParam, 0, sizeof(workQueueParam));
    runMode = !DRV_ISP_IsRealTimeMode(pChnData->inputMode);
    snrHdrPipeNum = pChnData->hdrData.snrHdrPipeNum;
    if (snrHdrPipeNum < 1 || snrHdrPipeNum > 3)
    {
        ISP_ERR(88, "not support snrHdrPipeNum:%d\n", snrHdrPipeNum);
        return -1;
    }
    for (i = 0; i < (int)snrHdrPipeNum; i++)
    {
        vifChn[i] = vifCh + i;
        gain[i] = pChnData->cus3aData.aeOutput.snrGain[i];
        shutter[i] = pChnData->cus3aData.aeOutput.snrShutter[i];
        CamOsMemset(shutterMsg[i], 0, sizeof(shutterMsg[i]));
        CamOsSnprintf(shutterMsg[i], 10, "Shutter%u", i);
        CamOsMemset(gainMsg[i], 0, sizeof(gainMsg[i]));
        CamOsSnprintf(gainMsg[i], 10, "SenGain%u", i);
    }
    for (i = snrHdrPipeNum - 1; i >= 0; i--)
    {
        workQueueParam.ISP_WorkQueueSensorParam_t.dev = pChnData->dev;
        workQueueParam.ISP_WorkQueueSensorParam_t.chn = pChnData->chn;
        workQueueParam.ISP_WorkQueueSensorParam_t.vifChn = vifChn[i];
        workQueueParam.ISP_WorkQueueSensorParam_t.gain = gain[i];
        workQueueParam.ISP_WorkQueueSensorParam_t.shutter = shutter[i];
        DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId + shutterFrameCntDiff, DRV_ISP_WqApplySensorShutter, E_ISP_WORK_QUEUE_PARAM_TYPE_SENSOR, &workQueueParam, shutterMsg[i], runMode | (shutterFrameCntDiff << 16));
        DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId + gainFrameCntDiff, DRV_ISP_WqApplySensorGain, E_ISP_WORK_QUEUE_PARAM_TYPE_SENSOR, &workQueueParam, gainMsg[i], runMode | (gainFrameCntDiff << 16));
    }
    return -1;
}

int DRV_ISP_WqApplyLastDgain(u32 ispCh, ISP_ChnData_t *pChnData)
{
    u32 iqActIdx;

    iqActIdx = pChnData->iqData.iqActIdx;
    DRV_ISP_IqApplyDgain(pChnData->dev, 0, pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.isp_gain_p0, pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.isp_gain_p1, pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.isp_gain_post);
    pChnData->ispMiscInfo.applyDgainResult = 0;
    return 0;
}

void DRV_ISP_WqApplyDgain(void *pParam)
{
    ISP_ChnData_t *pChnData;
    ISP_WorkQueueParam_u *ptParam = pParam;
    u32 gainP0;
    u32 gainP1;
    u32 gainPost;

    gainP0 = 0;
    gainP1 = 0;
    gainPost = 0;
    if (ptParam->ISP_WorkQueueIspParam_t.dev != 0)
    {
        ISP_ERR(170, "dev=%d out of range\n", ptParam->ISP_WorkQueueIspParam_t.dev);
        return;
    }
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[ptParam->ISP_WorkQueueIspParam_t.chn];
    if (pChnData == NULL)
    {
        ISP_ERR(173, "null pointer err\n");
        return;
    }
    CamOsMemcpy(&gainP0, &ptParam->ISP_WorkQueueIspParam_t.data[0], 4);
    CamOsMemcpy(&gainP1, &ptParam->ISP_WorkQueueIspParam_t.data[4], 4);
    CamOsMemcpy(&gainPost, &ptParam->ISP_WorkQueueIspParam_t.data[8], 4);
    DRV_ISP_IqApplyDgain(0, 0, gainP0, gainP1, gainPost);
    pChnData->ispMiscInfo.applyDgainResult = 0;
}

void DRV_ISP_WqApplyVifDgain(void *pParam)
{
    ISP_WorkQueueParam_u *ptParam = pParam;
    ISP_ChnData_t *pChnData;
    VIF_IqCfg_t vifIqCfg;
    bool isRealTimeMode;
    u32 iqPerFrameIndex;
    HalIspRegShadowPerFrame_t *pTIqShdPerFrm;

    memset(&vifIqCfg, 0, sizeof(vifIqCfg));
    if (ptParam->ISP_ShadowTypeParam_t.dev != 0)
    {
        ISP_ERR(205, "dev=%d out of range\n", ptParam->ISP_ShadowTypeParam_t.dev);
        return;
    }
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[ptParam->ISP_ShadowTypeParam_t.chn];
    if (pChnData == NULL)
    {
        ISP_ERR(208, "null pointer err\n");
        return;
    }
    iqPerFrameIndex = ptParam->ISP_ShadowTypeParam_t.iqPerFrameIndex;
    pTIqShdPerFrm = &pChnData->iqData.tIqShdPerFrm[iqPerFrameIndex];
    pChnData->iqData.iqActIdxBackUp = ptParam->ISP_ShadowTypeParam_t.iqIndex;
    pChnData->iqData.iqPerFrmActIdxBackUp = iqPerFrameIndex;
    if (pChnData->iqData.iqDirtyPerFrame[iqPerFrameIndex][E_SHAD_VIF_OGO] == 1)
    {
        vifIqCfg.ogocfg0 = &pTIqShdPerFrm->vif_ogo_cfg;
    }
    if (pChnData->iqData.iqDirtyPerFrame[iqPerFrameIndex][E_SHAD_VIF_OGO_P1] == 1)
    {
        vifIqCfg.ogocfg1 = &pTIqShdPerFrm->vif_ogo_p1_cfg;
    }
    isRealTimeMode = HAL_ISP_IsRealTimeMode(pChnData->inputMode);
    if (!isRealTimeMode)
    {
        vifIqCfg.aegcfg1 = &pTIqShdPerFrm->vif_aeg_p1_cfg;
    }
    if (!HAL_ISP_IsRealTimeMode(pChnData->inputMode) && pChnData->aihdrData.enable)
    {
        vifIqCfg.aegcfg0 = &pTIqShdPerFrm->vif_aeg_cfg;
    }
    else if (isRealTimeMode && vifIqCfg.ogocfg0 == NULL && vifIqCfg.ogocfg1 == NULL)
    {
        return;
    }
    DRV_ISP_VifStaIqParamSet(pChnData->snrData.bindId, &vifIqCfg);
}

void DRV_ISP_WqApplyLastVifDgain(ISP_ChnData_t *pChnData)
{
    VIF_IqCfg_t vifIqCfg;
    u32 iqPerFrmActIdxBackUp;
    HalIspRegShadowPerFrame_t *pTIqShdPerFrm;

    vifIqCfg.wbgcfg0 = NULL;
    vifIqCfg.wbgcfg1 = NULL;
    iqPerFrmActIdxBackUp = pChnData->iqData.iqPerFrmActIdxBackUp;
    pTIqShdPerFrm = &pChnData->iqData.tIqShdPerFrm[iqPerFrmActIdxBackUp];
    vifIqCfg.ogocfg0 = &pTIqShdPerFrm->vif_ogo_cfg;
    vifIqCfg.ogocfg1 = &pTIqShdPerFrm->vif_ogo_p1_cfg;
    vifIqCfg.aegcfg1 = &pTIqShdPerFrm->vif_aeg_p1_cfg;
    vifIqCfg.aegcfg0 = &pTIqShdPerFrm->vif_aeg_cfg;
    DRV_ISP_VifStaIqParamSet(pChnData->snrData.bindId, &vifIqCfg);
}

int DRV_ISP_WqAddVifDgain(u32 ispCh, ISP_ChnData_t *pChnData, u64 frameId, u32 dgainFrameCntDiff)
{
    bool isRealTimeMode;
    ISP_WorkQueueParam_u workQueueParam;

    memset(&workQueueParam, 0, sizeof(workQueueParam));
    isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
    workQueueParam.ISP_ShadowTypeParam_t.dev = pChnData->dev;
    workQueueParam.ISP_ShadowTypeParam_t.iqIndex = pChnData->iqData.iqActIdx;
    workQueueParam.ISP_ShadowTypeParam_t.iqPerFrameIndex = pChnData->iqData.iqPerFrmActIdx;
    workQueueParam.ISP_ShadowTypeParam_t.chn = ispCh;
    return DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId - 1 + (u64)dgainFrameCntDiff, DRV_ISP_WqApplyVifDgain, E_ISP_WORK_QUEUE_PARAM_TYPE_SENSOR, &workQueueParam, "VIF_DGain", (u32)!isRealTimeMode | (dgainFrameCntDiff << 16));
}

void DRV_ISP_WqApplyObcDgain(void *pParam)
{
    ISP_ChnData_t *pChnData;
    ISP_WorkQueueParam_u *ptParam = pParam;
    u32 gainP0;
    u32 gainP1;
    int gainPost;

    gainP0 = 0;
    gainP1 = 0;
    gainPost = 0;
    if (ptParam->ISP_WorkQueueIspParam_t.dev != 0)
    {
        ISP_ERR(317, "dev=%d out of range\n", ptParam->ISP_WorkQueueIspParam_t.dev);
        return;
    }
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[ptParam->ISP_WorkQueueIspParam_t.chn];
    if (pChnData == NULL)
    {
        ISP_ERR(320, "null pointer err\n");
        return;
    }
    CamOsMemcpy(&gainP0, &ptParam->ISP_WorkQueueIspParam_t.data[0], 4);
    CamOsMemcpy(&gainP1, &ptParam->ISP_WorkQueueIspParam_t.data[4], 4);
    CamOsMemcpy(&gainPost, &ptParam->ISP_WorkQueueIspParam_t.data[8], 4);
    HAL_ISP_SetObcDGain(gp_ispModule->ispHwDev[0]->halHnd, 1, gainPost);
    pChnData->ispMiscInfo.applyDgainResult = 0;
}

int DRV_ISP_WqApplyLastObcDgain(u32 ispCh, ISP_ChnData_t *pChnData)
{
    HAL_ISP_SetObcDGain(gp_ispModule->ispHwDev[0]->halHnd, 1, pChnData->iqData.tIq[pChnData->iqData.iqActIdx].tIqOutput.tIsp.Shd.isp_gain_post);
    pChnData->ispMiscInfo.applyDgainResult = 0;
    return 0;
}

int DRV_ISP_WqAddDgain(u32 ispCh, ISP_ChnData_t *pChnData, u64 frameId, u32 dgainFrameCntDiff)
{
    bool isRealTimeMode;
    int ret;
    u32 iqActIdx;
    u32 diffCntAndRunMode;
    ISP_WorkQueueParam_u workQueueParam;

    memset(&workQueueParam, 0, sizeof(workQueueParam));
    iqActIdx = pChnData->iqData.iqActIdx;
    isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
    workQueueParam.ISP_WorkQueueIspParam_t.dev = pChnData->dev;
    workQueueParam.ISP_WorkQueueIspParam_t.chn = ispCh;
    CamOsMemcpy(&workQueueParam.ISP_WorkQueueIspParam_t.data[0], &pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.isp_gain_p0, 4);
    CamOsMemcpy(&workQueueParam.ISP_WorkQueueIspParam_t.data[4], &pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.isp_gain_p1, 4);
    CamOsMemcpy(&workQueueParam.ISP_WorkQueueIspParam_t.data[8], &pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.isp_gain_post, 4);
    diffCntAndRunMode = (u32)!isRealTimeMode | (dgainFrameCntDiff << 16);
    DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId + dgainFrameCntDiff, DRV_ISP_WqApplyDgain, E_ISP_WORK_QUEUE_PARAM_TYPE_DGAIN, &workQueueParam, "DGain", diffCntAndRunMode);
    ret = DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId + dgainFrameCntDiff, DRV_ISP_WqApplyObcDgain, E_ISP_WORK_QUEUE_PARAM_TYPE_OBC_DGAIN, &workQueueParam, "ObcDGain", diffCntAndRunMode);
    if (HAL_ISP_GetSharedStaPosition(pChnData, E_ISP_SHARED_STA_MODULE_AE))
    {
        ret = DRV_ISP_WqAddVifDgain(ispCh, pChnData, frameId, dgainFrameCntDiff);
    }
    return ret;
}

void DRV_ISP_WqApplyAwbgain(void *pParam)
{
    ISP_WorkQueueParam_u *ptParam = pParam;
    ISP_ChnData_t *pChnData;
    IqWbgCfg_t *pWbgCfg;
    VIF_IqCfg_t iqCfg;

    if (ptParam->ISP_WorkQueueIspParam_t.dev != 0)
    {
        ISP_ERR(424, "dev=%d out of range\n", ptParam->ISP_WorkQueueIspParam_t.dev);
        return;
    }
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[ptParam->ISP_WorkQueueIspParam_t.chn];
    if (pChnData == NULL)
    {
        ISP_ERR(427, "null pointer err\n");
        return;
    }
    pWbgCfg = (IqWbgCfg_t *)ptParam->ISP_WorkQueueIspParam_t.data;
    pWbgCfg->bWbgIsHdrMode = pChnData->hdrData.ispHdrPipeNum > 1 && !pChnData->aihdrData.enable;
    HAL_ISP_IqSetWbgCfg(gp_ispModule->ispHwDev[0]->halHnd, pWbgCfg);
    if (HAL_ISP_GetSharedStaPosition(pChnData, E_ISP_SHARED_STA_MODULE_AWB))
    {
        memset(&iqCfg, 0, sizeof(iqCfg));
        DRV_ISP_VifStaIqParamSet(pChnData->snrData.bindId, &iqCfg);
    }
}

int DRV_ISP_WqAddAwbgain(u32 ispCh, ISP_ChnData_t *pChnData, u64 frameId, u32 dgainFrameCntDiff)
{
    bool isRealTimeMode;
    u32 iqActIdx;
    ISP_WorkQueueParam_u workQueueParam;

    memset(&workQueueParam, 0, sizeof(workQueueParam));
    iqActIdx = pChnData->iqData.iqActIdx;
    isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
    workQueueParam.ISP_WorkQueueIspParam_t.dev = pChnData->dev;
    workQueueParam.ISP_WorkQueueIspParam_t.chn = ispCh;
    CamOsMemcpy(workQueueParam.ISP_WorkQueueIspParam_t.data, &pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.wbg, sizeof(IqWbgCfg_t));
    return DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId + dgainFrameCntDiff, DRV_ISP_WqApplyAwbgain, E_ISP_WORK_QUEUE_PARAM_TYPE_3A, &workQueueParam, "AwbGain", (u32)!isRealTimeMode | (dgainFrameCntDiff << 16));
}

void DRV_ISP_WqApplyIqShadow(void *pParam)
{
    ISP_WorkQueueParam_u *ptParam = pParam;
    ISP_ChnData_t *pChnData;

    if (ptParam->ISP_ShadowTypeParam_t.dev != 0)
    {
        ISP_ERR(503, "dev=%d out of range\n", ptParam->ISP_ShadowTypeParam_t.dev);
        return;
    }
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[ptParam->ISP_ShadowTypeParam_t.chn];
    if (pChnData == NULL)
    {
        ISP_ERR(506, "null pointer err\n");
        return;
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_IQ_APPLY_BE))
    {
        ISP_INF(508, "[chn=%d][frm=%lld]iqIndex:%d perFrameActId:%d", pChnData->chn, pChnData->frameCount, ptParam->ISP_ShadowTypeParam_t.iqIndex, ptParam->ISP_ShadowTypeParam_t.iqPerFrameIndex);
    }
    DRV_ISP_WdrInit(pChnData, ptParam->ISP_ShadowTypeParam_t.iqPerFrameIndex);
    if (ptParam->ISP_ShadowTypeParam_t.ringMode == 0)
    {
        DRV_ISP_IqApplyIqFE(pChnData, ptParam->ISP_ShadowTypeParam_t.iqIndex, ptParam->ISP_ShadowTypeParam_t.iqPerFrameIndex);
    }
    DRV_ISP_IqApplyIqBE(pChnData, ptParam->ISP_ShadowTypeParam_t.iqIndex, ptParam->ISP_ShadowTypeParam_t.iqPerFrameIndex);
    pChnData->ispMiscInfo.applyIqResult = 0;
}

void DRV_ISP_WqApplyIqShadowFE(void *pParam)
{
    ISP_WorkQueueParam_u *ptParam = pParam;
    ISP_ChnData_t *pChnData;

    if (ptParam->ISP_ShadowTypeParam_t.dev != 0)
    {
        ISP_ERR(534, "dev=%d out of range\n", ptParam->ISP_ShadowTypeParam_t.dev);
        return;
    }
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[ptParam->ISP_ShadowTypeParam_t.chn];
    if (pChnData == NULL)
    {
        ISP_ERR(537, "null pointer err\n");
        return;
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_IQ_APPLY_FE))
    {
        ISP_INF(539, "[chn=%d][frm=%lld]iqIndex:%d perFrameActId:%d", pChnData->chn, pChnData->frameCount, ptParam->ISP_ShadowTypeParam_t.iqIndex, ptParam->ISP_ShadowTypeParam_t.iqPerFrameIndex);
    }
    DRV_ISP_IqApplyIqFE(pChnData, ptParam->ISP_ShadowTypeParam_t.iqIndex, ptParam->ISP_ShadowTypeParam_t.iqPerFrameIndex);
    pChnData->ispMiscInfo.applyFeIqResult = 0;
}

int DRV_ISP_WqAddIqShadow(u32 ispCh, ISP_ChnData_t *pChnData, u64 frameId, u32 shadowFrameCntDiff)
{
    int ret;
    bool isRealTimeMode;
    u32 diffCntAndRunMode;
    ISP_WorkQueueParam_u workQueueParam;

    memset(&workQueueParam, 0, sizeof(workQueueParam));
    isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
    workQueueParam.ISP_ShadowTypeParam_t.dev = pChnData->dev;
    workQueueParam.ISP_ShadowTypeParam_t.iqIndex = pChnData->iqData.iqActIdx;
    workQueueParam.ISP_ShadowTypeParam_t.iqPerFrameIndex = pChnData->iqData.iqPerFrmActIdx;
    workQueueParam.ISP_ShadowTypeParam_t.ringMode = pChnData->aibnrData.ringMode;
    diffCntAndRunMode = (u32)!isRealTimeMode | (shadowFrameCntDiff << 16);
    workQueueParam.ISP_ShadowTypeParam_t.chn = ispCh;
    ret = DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId + shadowFrameCntDiff, DRV_ISP_WqApplyIqShadow, E_ISP_WORK_QUEUE_PARAM_TYPE_3A, &workQueueParam, "IqSG0FS", diffCntAndRunMode);
    if (workQueueParam.ISP_ShadowTypeParam_t.ringMode != 0)
    {
        ret |= DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId + shadowFrameCntDiff, DRV_ISP_WqApplyIqShadowFE, E_ISP_WORK_QUEUE_PARAM_TYPE_FE, &workQueueParam, "IqSG0FSFE", diffCntAndRunMode);
    }
    return ret;
}

void DRV_ISP_WqApplyAeOutputParam(void *pParam)
{
    ISP_WorkQueueParam_u *ptParam = pParam;
    ISP_ChnData_t *pChnData;

    if (ptParam->ISP_WorkQueueAeOutputParam_t.dev != 0)
    {
        ISP_ERR(595, "dev=%d out of range\n", ptParam->ISP_WorkQueueAeOutputParam_t.dev);
        return;
    }
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[ptParam->ISP_WorkQueueAeOutputParam_t.chn];
    if (pChnData == NULL)
    {
        ISP_ERR(598, "null pointer err\n");
        return;
    }
    pChnData->cus3aData.aeOutput.snrShutter[0] = ptParam->ISP_WorkQueueAeOutputParam_t.shutter[0];
    pChnData->cus3aData.aeOutput.snrGain[0] = ptParam->ISP_WorkQueueAeOutputParam_t.snrGain[0];
    pChnData->cus3aData.aeOutput.ispGain[0] = ptParam->ISP_WorkQueueAeOutputParam_t.ispGain[0];
    pChnData->cus3aData.aeOutput.snrShutter[1] = ptParam->ISP_WorkQueueAeOutputParam_t.shutter[1];
    pChnData->cus3aData.aeOutput.snrGain[1] = ptParam->ISP_WorkQueueAeOutputParam_t.snrGain[1];
    pChnData->cus3aData.aeOutput.ispGain[1] = ptParam->ISP_WorkQueueAeOutputParam_t.ispGain[1];
    pChnData->cus3aData.aeOutput.snrShutter[2] = ptParam->ISP_WorkQueueAeOutputParam_t.shutter[2];
    pChnData->cus3aData.aeOutput.snrGain[2] = ptParam->ISP_WorkQueueAeOutputParam_t.snrGain[2];
    pChnData->cus3aData.aeOutput.ispGain[2] = ptParam->ISP_WorkQueueAeOutputParam_t.ispGain[2];
    pChnData->cus3aData.aeOutput.curYx10[0] = ptParam->ISP_WorkQueueAeOutputParam_t.curYx10;
    pChnData->cus3aData.aeOutput.avgYx10[0] = ptParam->ISP_WorkQueueAeOutputParam_t.avgYx10;
    pChnData->cus3aData.aeOutput.fnx10 = ptParam->ISP_WorkQueueAeOutputParam_t.fnx10;
    pChnData->cus3aData.aeOutput.debandfps = ptParam->ISP_WorkQueueAeOutputParam_t.debandFps;
    pChnData->cus3aData.aeOutput.targetx10 = ptParam->ISP_WorkQueueAeOutputParam_t.targetx10;
}

void DRV_ISP_WqAddAeOutputParam(u32 ispCh, ISP_ChnData_t *pChnData, u64 frameId, u32 aeOutputParamFrameDiff)
{
    bool isRealTimeMode;
    ISP_WorkQueueParam_u workQueueParam;

    memset(&workQueueParam, 0, sizeof(workQueueParam));
    isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
    workQueueParam.ISP_WorkQueueAeOutputParam_t.dev = pChnData->dev;
    workQueueParam.ISP_WorkQueueAeOutputParam_t.shutter[0] = pChnData->cus3aData.aeOutput.snrShutter[0];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.snrGain[0] = pChnData->cus3aData.aeOutput.snrGain[0];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.ispGain[0] = pChnData->cus3aData.aeOutput.ispGain[0];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.shutter[1] = pChnData->cus3aData.aeOutput.snrShutter[1];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.snrGain[1] = pChnData->cus3aData.aeOutput.snrGain[1];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.ispGain[1] = pChnData->cus3aData.aeOutput.ispGain[1];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.shutter[2] = pChnData->cus3aData.aeOutput.snrShutter[2];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.snrGain[2] = pChnData->cus3aData.aeOutput.snrGain[2];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.ispGain[2] = pChnData->cus3aData.aeOutput.ispGain[2];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.curYx10 = pChnData->cus3aData.aeOutput.curYx10[0];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.avgYx10 = pChnData->cus3aData.aeOutput.avgYx10[0];
    workQueueParam.ISP_WorkQueueAeOutputParam_t.fnx10 = pChnData->cus3aData.aeOutput.fnx10;
    workQueueParam.ISP_WorkQueueAeOutputParam_t.debandFps = pChnData->cus3aData.aeOutput.debandfps;
    workQueueParam.ISP_WorkQueueAeOutputParam_t.targetx10 = pChnData->cus3aData.aeOutput.targetx10;
    workQueueParam.ISP_WorkQueueAeOutputParam_t.chn = ispCh;
    DRV_ISP_WorkQueueAdd(&pChnData->workQueue, frameId + aeOutputParamFrameDiff, DRV_ISP_WqApplyAeOutputParam, E_ISP_WORK_QUEUE_PARAM_TYPE_AE_OUTPUT, &workQueueParam, "AeOutParam", (u32)!isRealTimeMode | (aeOutputParamFrameDiff << 16));
}

int DRV_ISP_WqAddUserSensorRegister(u32 vifCh, ISP_ChnData_t *pChnData, u64 frameId)
{
    return DRV_ISP_UserSnrWqAddSnrReg(vifCh, pChnData, frameId);
}
