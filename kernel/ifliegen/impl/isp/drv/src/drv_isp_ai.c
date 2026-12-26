#include "isp_macros.h"

#define IPU_STATUS_IDLE 1

int DRV_ISP_AiInvokeCmdq(ISP_ChnData_t *pChnData, u32 ipuChn, void *pTensor, u32 pipeId, int frameType, bool ring, void *pRingParam, void *pCmdqInterface);
int DRV_ISP_AiFillUpdateData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);
bool DRV_ISP_AiBnrRingBypassIpu(ISP_ChnData_t *pChnData);
int DRV_ISP_AiBnrRingDeInit(ISP_ChnData_t *pChnData, bool resetIpu);
int DRV_ISP_AiBnrRingFillUpdateData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);

int DRV_ISP_AiBnrCalSgsCtrlParam(ISP_ChnData_t *pChnData, s16 *param, char **name, int *count, int maxCount)
{
    ISP_Cus3aAeOutput_t *pAe = &pChnData->cus3aData.aeOutput;
    IqInfo_t *pIq = &pChnData->iqData.tIq[pChnData->iqData.iqActIdx];
    ISP_AiBnrCtrlParamInfo_t *pParam = (ISP_AiBnrCtrlParamInfo_t *)&pIq->tIqOutput.tIsp.Shd.AIBNR_INFO;
    s64 snrGain = pAe->snrGain[0];
    s64 preGain = pIq->tIqOutput.tIsp.Shd.isp_pre_gain;
    u64 akShift;
    u64 bkShift;
    u64 asShift;
    u64 bsShift;
    u64 akFixed;
    u64 bkFixed;
    u64 asFixed;
    u64 bsFixed;
    u64 kFix;
    u64 sFix;
    s16 ratioK = pParam->ratioK;
    s16 ratioS = pParam->ratioS;
    u32 ctrlParamNum = pChnData->aibnrData.aiDesc.inOutDesc.ctrlParamNum;

    if (maxCount < ctrlParamNum)
    {
        ISP_ERR(159, "param count(%d) small than ctrlparam count(%d)\n", maxCount, ctrlParamNum);
        return -1;
    }
    if (pChnData->aibnrData.aiDesc.inOutDesc.eCtrlParamFormat == E_ISP_CTRLPARAM_FORMAT_INT16)
    {
        akShift = pParam->int16AkShift;
        bkShift = pParam->int16BkShift;
        asShift = pParam->int16AsShift;
        bsShift = pParam->int16BsShift;
        akFixed = pParam->int16AkFixed;
        bkFixed = pParam->int16BkFixed;
        asFixed = pParam->int16AsFixed;
        bsFixed = pParam->int16BsFixed;
    }
    else
    {
        akShift = pParam->uint8AkShift;
        bkShift = pParam->uint8BkShift;
        asShift = pParam->uint8AsShift;
        bsShift = pParam->uint8BsShift;
        akFixed = pParam->uint8AkFixed;
        bkFixed = pParam->uint8BkFixed;
        asFixed = pParam->uint8AsFixed;
        bsFixed = pParam->uint8BsFixed;
    }
    akFixed = (akFixed * (snrGain * preGain)) >> 10;
    bkFixed = bkFixed * preGain;
    asFixed = (asFixed * (snrGain * preGain)) >> 10;
    bsFixed = bsFixed * preGain;
    if (akShift > bkShift)
    {
        kFix = ((akFixed >> (akShift - bkShift)) + bkFixed) >> bkShift;
        sFix = ((asFixed >> (asShift - bsShift)) + bsFixed) >> bsShift;
    }
    else
    {
        kFix = ((bkFixed >> (bkShift - akShift)) + akFixed) >> akShift;
        sFix = ((bsFixed >> (bsShift - asShift)) + asFixed) >> asShift;
    }
    kFix >>= 10;
    sFix >>= 10;
    ratioK = ratioK > 0 ? (ratioK < 200 ? ratioK : 200) : 100;
    kFix = kFix * ratioK;
    ratioS = ratioS > 0 ? (ratioS < 200 ? ratioS : 200) : 100;
    sFix = sFix * ratioS;
    param[0] = kFix < 0x320000 ? kFix / 100 : 0x7fff;
    name[0] = "K";
    param[1] = sFix < 0x320000 ? sFix / 100 : 0x7fff;
    name[1] = "S";
    param[2] = pParam->minNoiseRatio * 0x7fff / 100u;
    name[2] = "MinRatio";
    param[3] = pParam->maxNoiseRatio * 0x7fff / 100u;
    name[3] = "MaxRatio";
    param[4] = preGain;
    name[4] = "PreGain";
    param[5] = pParam->uint16AiBnrObcR;
    name[5] = "OB_R";
    param[6] = pParam->uint16AiBnrObcGr;
    name[6] = "OB_Gr";
    param[7] = pParam->uint16AiBnrObcGb;
    name[7] = "OB_Gb";
    param[8] = pParam->uint16AiBnrObcB;
    name[8] = "OB_B";
    *count = ctrlParamNum;
    return 0;
}

int DRV_ISP_AiBnrCalCusCtrlParam(ISP_ChnData_t *pChnData, s16 *param, char **name, int *count, int maxCount)
{
    u32 iqActIdx;
    u32 paramNum;

    iqActIdx = pChnData->iqData.iqActIdx;
    paramNum = pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.CUS_AIBNR_INFO.u8ParamNum;
    if (maxCount <= (int)paramNum)
    {
        paramNum = maxCount;
    }
    *count = paramNum;
    CamOsMemcpy(param, pChnData->iqData.tIq[iqActIdx].tIqOutput.tIsp.Shd.CUS_AIBNR_INFO.s16AiBnrParam, paramNum << 1);
    return 0;
}

int DRV_ISP_AiBnrSetCtrlParamReal(ISP_ChnData_t *pChnData, s16 *param, char **name, int num)
{
    ISP_AiBnrData_t *pData = &pChnData->aibnrData;
    ISP_AiBnrDebugData_t *pDebugData = pData->debugData;
    ISP_AiBnrBufInfo_t *pParamBuf = &pData->buf[4];
    bool isInt16 = pData->aiDesc.inOutDesc.eCtrlParamFormat == E_ISP_CTRLPARAM_FORMAT_INT16;
    int i;
    int maxCount = num < 64 ? num : 64;
    u32 maxSize = maxCount * (isInt16 ? 2 : 1);
    char strBuf[256] = "[";
    char *pos = strBuf + 1;
    char *end = strBuf + 255;
    s16 temp16[64] = {0};
    u8 temp8[64] = {0};
    void *temp = isInt16 ? (void *)temp16 : (void *)temp8;

    maxSize = maxSize < pParamBuf->size ? maxSize : pParamBuf->size;
    if (maxSize == 0)
    {
        return 0;
    }
    for (i = 0; i < maxCount; i++)
    {
        temp16[i] = param[i] & 0x7fff;
        temp8[i] = param[i];
        if (pDebugData->needUpdate)
        {
            if (pDebugData->userCtrlparam[i] != -1)
            {
                temp16[i] = pDebugData->userCtrlparam[i] & 0x7fff;
            }
            if (pDebugData->userCtrlparam[i] != -1)
            {
                temp8[i] = pDebugData->userCtrlparam[i];
            }
        }
        if (name[i] != NULL)
        {
            pos += CamOsSnprintf(pos, end - pos, "%s:", name[i]);
        }
        else
        {
            pos += CamOsSnprintf(pos, end - pos, "CtrlParam[%d]:", i);
        }
        pos += CamOsSnprintf(pos, end - pos, "%d%s", temp16[i], i == maxCount - 1 ? "]" : ", ");
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_AI_CTRL_PARAM))
    {
        ISP_INF(283, "%s\n", strBuf);
    }
    CamOsMemset(pParamBuf->virtAddr + pParamBuf->offsetAddr, 0, pParamBuf->frameSize);
    CamOsMemcpy(pParamBuf->virtAddr + pParamBuf->offsetAddr, temp, maxSize);
    gp_ispModule->ispHwDev[pChnData->dev]->memAlloc.flush_cache(pParamBuf->virtAddr + pParamBuf->offsetAddr, pParamBuf->size);
    return 0;
}

int DRV_ISP_AiBnrSetCtrlParam(ISP_ChnData_t *pChnData)
{
    int ret;
    int count;
    s16 param[64];
    char *name[64];

    memset(param, 0, sizeof(param));
    memset(name, 0, sizeof(name));
    count = 0;
    if (pChnData == NULL)
    {
        ISP_ERR(300, "null pointer err\n");
        return -1;
    }
    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_NONE || pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].size == 0)
    {
        return 0;
    }
    if (!pChnData->aibnrData.custParam)
    {
        ret = DRV_ISP_AiBnrCalSgsCtrlParam(pChnData, param, name, &count, 64);
    }
    else
    {
        ret = DRV_ISP_AiBnrCalCusCtrlParam(pChnData, param, name, &count, 64);
    }
    if (ret == 0)
    {
        DRV_ISP_AiBnrSetCtrlParamReal(pChnData, param, name, count);
    }
    return ret;
}

int DRV_ISP_AiBnrFusionRotInit(ISP_ChnData_t *pChnData)
{
    u32 dev;
    u32 ret;
    ISP_RotData_t *pRotData;

    dev = pChnData->dev;
    pChnData->aibnrData.rotData.baseAddr = pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_ROTHDR].miuAddr;
    pChnData->aibnrData.rotData.frameFlag ^= 1;
    ret = 0;
    if (pChnData->aibnrData.frameRecord == 0)
    {
        ret = HAL_ISP_IspIpSwReset(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_PIPE_MODULE_FROT);
    }
    DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_FROT, -1, false);
    pRotData = &pChnData->aibnrData.rotData;
    ret |= HAL_ISP_FusionRotAdvanceConfig(gp_ispModule->ispHwDev[dev]->halHnd, pRotData);
    ret |= HAL_ISP_FusionRotSetDirection(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->aibnrData.rotData.type);
    ret |= HAL_ISP_FusionRotDmaConfig(gp_ispModule->ispHwDev[dev]->halHnd, pRotData);
    DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_FROT, -1, true);
    return ret;
}

static void _DRV_ISP_AiBnrRestart(ISP_ChnData_t *pChnData)
{
    pChnData->aibnrData.frameRecord = pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG;
    pChnData->aibnrData.need1stFrameCnt = 2;
}

int DRV_ISP_AiBnrInit(ISP_ChnData_t *pChnData)
{
    int ret;
    u32 dev;
    MI_IPU_FRAME_TYPE_e frameType;
    u8 frameRecord;
    ISP_MarkFrame_e mark;
    ISP_AiBnrData_t *pData;
    ISP_AiTensorAddr_t tensorAddr;

    pData = &pChnData->aibnrData;
    dev = pChnData->dev;
    memset(&tensorAddr, 0, sizeof(tensorAddr));
    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        return 0;
    }
    if (HAL_ISP_AiBnrEngineInit(gp_ispModule->ispHwDev[dev]->halHnd, pData) != 0)
    {
        return -1;
    }
    frameRecord = pChnData->aibnrData.frameRecord;
    if (frameRecord == 0)
    {
        mark = E_ISP_MARK_FRAME_FIRST;
        HAL_ISP_AiBnrMarkFrame(gp_ispModule->ispHwDev[dev]->halHnd, mark);
    }
    else if (frameRecord == 1)
    {
        mark = E_ISP_MARK_FRAME_SECOND;
        HAL_ISP_AiBnrMarkFrame(gp_ispModule->ispHwDev[dev]->halHnd, mark);
    }
    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG)
    {
        return 0;
    }
    HAL_ISP_AiBnrBufProfile(pChnData, &tensorAddr);
    HAL_ISP_AiBnrDmaConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData);
    HAL_ISP_AiBnrSetDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    HAL_ISP_AiBnrSetEngineEnable(gp_ispModule->ispHwDev[dev]->halHnd, true);
    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_HDR_FUSION)
    {
        DRV_ISP_AiBnrFusionRotInit(pChnData);
    }
    DRV_ISP_AiBnrSetCtrlParam(pChnData);
    frameType = pChnData->aibnrData.frameRecord;
    if (frameType != E_IPU_FRAME_TYPE_FIRST && frameType != E_IPU_FRAME_TYPE_SECOND)
    {
        if (frameType == E_IPU_FRAME_TYPE_NORMAL)
        {
            HAL_ISP_AiBnrBufStatusUpdate(pData);
            return 0;
        }
        frameType = E_IPU_FRAME_TYPE_NORMAL;
    }
    ret = DRV_ISP_AiInvokeCmdq(pChnData, pChnData->aibnrData.ipuChn, &tensorAddr, pChnData->chn, frameType, false, NULL, gp_ispModule->ispHwDev[dev]->pCurCmdqHnd);
    HAL_ISP_AiBnrBufStatusUpdate(pData);
    if (ret != 0)
    {
        _DRV_ISP_AiBnrRestart(pChnData);
    }
    return ret;
}

int DRV_ISP_AiBnrDeInit(ISP_ChnData_t *pChnData)
{
    u32 dev;

    dev = pChnData->dev;
    HAL_ISP_AiBnrSetDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->aibnrData, false);
    HAL_ISP_AiBnrSetEngineEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_HDR_FUSION)
    {
        HAL_ISP_IspIpSwReset(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_PIPE_MODULE_FROT);
    }
    HAL_ISP_IspIpSwReset(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_PIPE_MODULE_AI_RDMA);
    HAL_ISP_IspIpSwReset(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_PIPE_MODULE_AI_WDMA);
    return 0;
}

int DRV_ISP_GetIpuStatus(void)
{
    return MI_IPU_GetInternalApis()->MI_IPU_IMPL_GetStatus();
}

int DRV_ISP_AiBnrReset(void)
{

    MI_IPU_GetInternalApis()->MI_IPU_IMPL_Reset();
    return 0;
}

void DRV_ISP_AiResetIpu(ISP_ChnData_t *pChnData)
{
    if (DRV_ISP_AiBnrRingMode(pChnData))
    {
        DRV_ISP_AiBnrReset();
        return;
    }
    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_NONE && pChnData->wdrData.aiWdrType == 0)
    {
        return;
    }
    if (DRV_ISP_GetIpuStatus() != IPU_STATUS_IDLE)
    {
        DRV_ISP_AiBnrReset();
    }
}

void DRV_ISP_AiWdrRestart(ISP_ChnData_t *pChnData)
{
    pChnData->wdrData.preMode = E_ISP_WDR_MODE_OFF;
    pChnData->wdrData.mode = HAL_ISP_WdrGetChangingMode(E_ISP_WDR_MODE_DELAY, E_ISP_WDR_MODE_AI);
    pChnData->wdrData.targetMode = E_ISP_WDR_MODE_AI;
    pChnData->wdrData.modeChange = true;
    pChnData->wdrData.frameRecord = 0;
    pChnData->wdrData.need1stFrameCnt = 2;
    pChnData->actFlag |= E_ISP_PIPE_ACTION_WDR_1ST_RESET;
}

u32 DRV_ISP_AiBnrCurrentMode(ISP_ChnData_t *pChnData)
{
    return pChnData->aibnrData.type;
}

u32 DRV_ISP_AiBnrGet1stframecnt(ISP_ChnData_t *pChnData)
{
    return (u32)pChnData->aibnrData.need1stFrameCnt;
}

int DRV_ISP_AiBnrSet1stframecnt(ISP_ChnData_t *pChnData)
{
    pChnData->aibnrData.need1stFrameCnt = pChnData->dnrData.need1stFrameCnt;
    return 0;
}

int DRV_ISP_AiBnrHdrLongConfig(ISP_ChnData_t *pChnData, const ISP_InBufConfig_t *pInBufCfg, ISP_UdmaAttr_t *pDmaAttr)
{
    return 0;
}

static int _DRV_ISP_AiBnrAllocBufferReal(ISP_ChnData_t *pChnData, ISP_LocalBufInfo_t *pBufInfo, int bufIndex)
{
    int ret;
    u32 dev;
    ISP_Device_t *pDev;
    char nameBuf[20];

    if (pBufInfo->valid)
    {
        return 0;
    }
    dev = pChnData->dev;
    pDev = gp_ispModule->ispHwDev[dev];
    if (bufIndex == -1)
    {
        CamOsSnprintf(nameBuf, 20, "ispnr_mem%u", pChnData->chn);
    }
    else
    {
        CamOsSnprintf(nameBuf, 20, "ispnr_ex_mem%d", bufIndex);
    }
    ret = DRV_ISP_AllocLocalBuffer(dev, &pDev->memAlloc, nameBuf, pBufInfo);
    if (ret == 0)
    {
        CamOsMemset(pBufInfo->virtAddr, 0, pBufInfo->size);
        return ret;
    }
    ISP_ERR(548, "alloc ai bnr buf fail\n");
    return -1;
}

static int _DRV_ISP_AiBnrSetRefBufInfo(ISP_ChnData_t *pChnData)
{
    if (pChnData->aibnrData.aiDesc.chnDesc.aiIspTrainingMethod != 3)
    {
        return 0;
    }
    if (pChnData->dnrData.refBufInfo.size < pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_IIR].size)
    {
        ISP_ERR(571, "3dnr iir buf size small than model's: (0x%x < 0x%x)\n", pChnData->dnrData.refBufInfo.size, pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_IIR].size);
        return -1;
    }
    pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_IIR].size = pChnData->dnrData.refBufInfo.size;
    pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_IIR].miuAddr = pChnData->dnrData.refBufInfo.miuAddr;
    pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_IIR].virtAddr = pChnData->dnrData.refBufInfo.virtAddr;
    return 0;
}

int DRV_ISP_AiBnrReleaseBuffer(ISP_ChnData_t *pChnData)
{
    ISP_Device_t *pDev;
    ISP_LocalBufInfo_t *pBufInfo;
    u32 refMask;
    int i;
    ISP_AiBnrRingBuf_t *pAibnrRingBuf;

    pBufInfo = &pChnData->aibnrData.bufInfo;
    pDev = gp_ispModule->ispHwDev[0];
    for (i = 0; i < 3; i++)
    {
        pAibnrRingBuf = &pDev->aibnrRingBuf[i];
        refMask = pAibnrRingBuf->refMask & ~(1 << pChnData->chn);
        pAibnrRingBuf->refMask = refMask;
        if (refMask == 0 && pAibnrRingBuf->bufInfo.valid)
        {
            DRV_ISP_FreeLocalBuffer(0, &pDev->memAlloc, &pAibnrRingBuf->bufInfo);
            pChnData->aibnrData.buf[i].size = 0;
        }
    }
    if (!pBufInfo->valid)
    {
        return 0;
    }
    DRV_ISP_FreeLocalBuffer(0, &pDev->memAlloc, pBufInfo);
    pChnData->aibnrData.reqSize = 0;
    pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_IIR].size = 0;
    pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].size = 0;
    pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].size = 0;
    pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].size = 0;
    pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_ROTHDR].size = 0;
    return 0;
}

int DRV_ISP_AiBnrAllocBuffer(ISP_ChnData_t *pChnData)
{
    int ret;
    int i;

    if (pChnData->aibnrData.ringMode)
    {
        for (i = 0; i < 3; i++)
        {
            if (pChnData->aibnrData.buf[i].size != 0 && pChnData->aibnrData.buf[i].share)
            {
                pChnData->aibnrData.ringData.ringBuf[i].bufInfo.size = (pChnData->aibnrData.buf[i].size + 63) & ~63;
                ret = _DRV_ISP_AiBnrAllocBufferReal(pChnData, &pChnData->aibnrData.ringData.ringBuf[i].bufInfo, i);
                if (ret != 0)
                {
                    goto fail;
                }
                pChnData->aibnrData.ringData.ringBuf[i].refMask |= 1 << pChnData->chn;
            }
        }
    }
    if (pChnData->aibnrData.reqSize != 0)
    {
        pChnData->aibnrData.bufInfo.size = (pChnData->aibnrData.reqSize + 63) & ~63;
        ret = _DRV_ISP_AiBnrAllocBufferReal(pChnData, &pChnData->aibnrData.bufInfo, -1);
        if (ret != 0)
        {
            goto fail;
        }
    }
    ret = _DRV_ISP_AiBnrSetRefBufInfo(pChnData);
    if (ret != 0)
    {
        goto fail;
    }
    ret = HAL_ISP_AiBnrBufConfigInfo(&pChnData->aibnrData, &pChnData->aibnrData.bufInfo);
    if (ret != 0)
    {
        ISP_ERR(661, "cfg ai bnr buf info fail, check size\n");
        goto fail;
    }
    ret = _DRV_ISP_AiBnrSetRefBufInfo(pChnData);
    if (ret == 0)
    {
        return 0;
    }

fail:
    DRV_ISP_AiBnrReleaseBuffer(pChnData);
    return ret;
}

void DRV_ISP_AiForceSetIq(ISP_ChnData_t *pChnData)
{
    ISP_AiBnrDebugData_t *pDebugData;

    pDebugData = pChnData->aibnrData.debugData;
    HAL_ISP_AiBnrSetPregain(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pDebugData->pregain);
    if (pDebugData->lastPostgain != pDebugData->postgain)
    {
        HAL_ISP_AiBnrSetPostgain(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pDebugData->postgain);
        if (pDebugData->postgain == 0)
        {
            pDebugData->lastPostgain = 0;
        }
    }
    HAL_ISP_AiBnrSetOb1(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pDebugData->ob[0]);
    HAL_ISP_AiBnrSetOb2(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pDebugData->ob[1]);
    HAL_ISP_AiBnrSetOb3(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, pDebugData->ob[2]);
}

int DRV_ISP_AiBnrFillUpdateData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    u32 width;
    bool isRealRot;
    u32 reqSize;
    ISP_RotType_e type;
    ISP_AiBnrSourceType_e aiBnrType;

    pChnData->aibnrData.ringMode = pChnCfg->aiCfg.aiBnrRing;
    pChnData->aibnrData.ipuChn = pChnCfg->aiCfg.aiBnrDesc.ipuChnId;
    aiBnrType = pChnCfg->aiCfg.aiBnrType;
    pChnData->aibnrData.type = aiBnrType;
    pChnData->aibnrData.bufMethod = pChnCfg->aiCfg.aiBnrBufMethod;
    memcpy(&pChnData->aibnrData.aiDesc, &pChnCfg->aiCfg.aiBnrDesc, sizeof(ISP_AiDesc_t));
    pChnData->aibnrData.frameRecord = aiBnrType == E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG;
    isRealRot = DRV_ISP_IsRealRot(pChnCfg->rotCfg.type);
    if (isRealRot && pChnData->aibnrData.type != E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG)
    {
        pChnData->aibnrData.width = pChnData->inData.rect.h;
        pChnData->aibnrData.height = pChnData->inData.rect.w;
    }
    else
    {
        pChnData->aibnrData.width = pChnData->inData.rect.w;
        pChnData->aibnrData.height = pChnData->inData.rect.h;
    }
    type = pChnCfg->rotCfg.type;
    if (type == E_ISP_ROT_TYPE_OFF || pChnData->aibnrData.type != E_ISP_AI_BNR_SOURCE_TYPE_HDR_FUSION)
    {
        pChnData->aibnrData.rotData.type = E_ISP_ROT_TYPE_OFF;
        pChnData->aibnrData.rotData.reqSize = 0;
        return 0;
    }
    pChnData->aibnrData.rotData.type = type;
    width = (pChnData->inData.rect.w + 3) >> 2;
    pChnData->aibnrData.rotData.width = width;
    pChnData->aibnrData.rotData.height = (pChnData->inData.rect.h + 3) >> 2;
    pChnData->aibnrData.rotData.pitch = width;
    pChnData->aibnrData.rotData.extraBuffer = pChnCfg->rotCfg.extraBuffer;
    pChnData->aibnrData.rotData.fps = pChnData->snrData.fps;
    pChnData->aibnrData.rotData.multiMode = true;
    HAL_ISP_RotCalBufSizeAndParam(DRV_ISP_IsRealTimeMode(pChnCfg->inputMode), &pChnData->aibnrData.rotData);
    reqSize = (pChnData->aibnrData.rotData.reqSize + 63) & 0xffffffc0;
    pChnData->aibnrData.rotData.reqSize = reqSize;
    CamOsPrintf("ai rot size : %d\n", reqSize);
    return 0;
}

int DRV_ISP_AiInit(ISP_ChnData_t *pChnData)
{
    int ret;

    DRV_ISP_AiBnrDeInit(pChnData);
    ret = 0;
    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        return ret;
    }
    if (pChnData->aibnrData.ringMode)
    {
        return 0;
    }
    DRV_ISP_InjectBuffer(pChnData);
    ret = DRV_ISP_AiBnrInit(pChnData);
    return ret;
}

int DRV_ISP_AiDeInit(ISP_ChnData_t *pChnData, bool resetIpu)
{
    DRV_ISP_AiBnrDeInit(pChnData);
    DRV_ISP_AiBnrRingDeInit(pChnData, resetIpu);
    return 0;
}

int DRV_ISP_AiAllocBuffer(ISP_ChnData_t *pChnData)
{
    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_NONE && !DRV_ISP_AiBnrRingBypassIpu(pChnData))
    {
        return 0;
    }
    return DRV_ISP_AiBnrAllocBuffer(pChnData);
}

int DRV_ISP_AiReleaseBuffer(ISP_ChnData_t *pChnData)
{
    DRV_ISP_AiBnrReleaseBuffer(pChnData);
    return 0;
}

bool DRV_ISP_IsAiAllocBuffer(ISP_ChnData_t *pChnData)
{
    u8 valid;

    valid = pChnData->aibnrData.bufInfo.valid;
    if (((1 << pChnData->chn) & gp_ispModule->ispHwDev[pChnData->dev]->aibnrRingBuf[0].refMask) != 0)
    {
        valid |= 1;
    }
    return valid;
}

int DRV_ISP_AiSwitchMode(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, int swMode)
{
    bool isAiAllocBuffer;

    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_NONE && pChnData->aibnrData.hwMode == E_ISP_AI_BNR_RUN_MODE_LEGACY)
    {
        pChnData->aibnrData.ringMode = false;
        if (DRV_ISP_IsAiAllocBuffer(pChnData))
        {
            DRV_ISP_AiBnrReleaseBuffer(pChnData);
        }
    }
    if (swMode == E_ISP_AI_BNR_RUN_MODE_LEGACY)
    {
        pChnData->aibnrData.ringMode = false;
    }
    else if (swMode == E_ISP_AI_BNR_RUN_MODE_RING)
    {
        pChnData->aibnrData.ringMode = pChnCfg->aiCfg.aiBnrRing;
        pChnData->aibnrData.ringData.byPassIpu = pChnCfg->aiCfg.aiBnrType == E_ISP_AI_BNR_SOURCE_TYPE_NONE;
        isAiAllocBuffer = DRV_ISP_IsAiAllocBuffer(pChnData);
        if (!isAiAllocBuffer || (pChnData->aibnrData.type != E_ISP_AI_BNR_SOURCE_TYPE_NONE && pChnData->aibnrData.hwMode == E_ISP_AI_BNR_RUN_MODE_BYPASS))
        {
            ISP_INF(834, "[%d]realloc aibnr mem.\n", pChnData->chn);
            if (DRV_ISP_AiFillUpdateData(pChnData, pChnCfg) != 0)
            {
                return -1;
            }
            if (DRV_ISP_AiAllocBuffer(pChnData) != 0)
            {
                DRV_ISP_AiBnrReleaseBuffer(pChnData);
                return -1;
            }
        }
    }
    if (pChnData->aibnrData.swMode != E_ISP_AI_BNR_RUN_MODE_NONE && pChnData->aibnrData.swMode != swMode)
    {
        pChnData->actFlag |= E_ISP_PIPE_ACTION_3DNR_1ST_RESET | E_ISP_PIPE_ACTION_IQ_SYNC_STATE;
        pChnData->dnrData.need1stFrameCnt = 1;
        pChnData->aibnrData.need1stFrameCnt = 1;
        HAL_ISP_StaGetDefaultSource(pChnData);
    }
    pChnData->aibnrData.swMode = swMode;
    return 0;
}

u32 DRV_ISP_AiBnrGetRefBufSize(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    if (pChnCfg->aiCfg.aiUserCfg.aibnrEn)
    {
        return (pChnData->aibnrData.height + 64) * pChnData->aibnrData.width;
    }
    return pChnData->aibnrData.buf[E_ISP_AI_BNR_BUF_TYPE_IIR].size;
}

int DRV_ISP_AiProcessFrameDone(ISP_ChnData_t *pChnData)
{
    u8 frameRecord;

    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        return 0;
    }
    if (pChnData->aibnrData.need1stFrameCnt != 0)
    {
        ISP_INF(884, "Ai needdrop: %d \n", pChnData->aibnrData.need1stFrameCnt);
        pChnData->aibnrData.need1stFrameCnt--;
        if (pChnData->aibnrData.need1stFrameCnt != 0)
        {
            return 0;
        }
    }
    frameRecord = pChnData->aibnrData.frameRecord;
    if (frameRecord < 3)
    {
        pChnData->aibnrData.frameRecord = frameRecord + 1;
    }
    return 0;
}

int DRV_ISP_AiInvokeCmdq(ISP_ChnData_t *pChnData, u32 ipuChn, void *pTensor, u32 pipeId, int frameType, bool ring, void *pRingParam, void *pCmdqInterface)
{
    int ret;

    ret = MI_IPU_GetInternalApis()->MI_IPU_IMPL_InvokeCmdq(ipuChn, pTensor, pipeId, frameType, ring, pRingParam, pCmdqInterface);
    if (ret != 0)
    {
        ISP_ERR(__LINE__, "[%d]start ipu chn%u fail, ret=%d\n", pChnData->chn, ipuChn, ret);
        return -1;
    }
    pChnData->ipuRun = true;
    return 0;
}

int DRV_ISP_AiSetIpuStatus(ISP_ChnData_t *pChnData)
{
    HAL_ISP_SetDebugFenceIdMask(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, 9, pChnData->ipuRun, 1 << pChnData->chn);
    return 0;
}

int DRV_ISP_AiGetIpuStatus(u32 dev, u32 chn)
{
    return (u32)HAL_ISP_GetDebugFenceIdMask(gp_ispModule->ispHwDev[dev]->halHnd, 9, 1 << chn);
}

int DRV_ISP_AiWaitCmdqDone(ISP_ChnData_t *pChnData)
{
    int ret;
    u32 dev;
    bool aibnr;
    bool aiWdr;

    dev = pChnData->dev;
    ret = 0;
    aibnr = pChnData->aibnrData.type != E_ISP_AI_BNR_SOURCE_TYPE_NONE && pChnData->aibnrData.frameRecord != 0;
    aiWdr = pChnData->wdrData.mode == E_ISP_WDR_MODE_AI && pChnData->wdrData.aiWdrType & (E_ISP_AI_WDR_TYPE_BG2 | E_ISP_AI_WDR_TYPE_BG1) && pChnData->wdrData.frameRecord != 0;
    if (aibnr && MI_IPU_GetInternalApis()->MI_IPU_IMPL_WaitDoneCmdq(gp_ispModule->ispHwDev[dev]->pCurCmdqHnd) != 0)
    {
        ISP_ERR(__LINE__, "[%d]wait ipu for aibnr fail\n", pChnData->chn);
        _DRV_ISP_AiBnrRestart(pChnData);
        ret = -1;
    }
    if (aiWdr && (ret != 0 || MI_IPU_GetInternalApis()->MI_IPU_IMPL_WaitDoneCmdq(gp_ispModule->ispHwDev[dev]->pCurCmdqHnd) != 0))
    {
        ISP_ERR(__LINE__, "[%d]wait ipu for aiwdr fail\n", pChnData->chn);
        DRV_ISP_AiWdrRestart(pChnData);
        ret = -1;
    }
    if (ret != 0)
    {
        DRV_ISP_AiResetIpu(pChnData);
    }
    return ret;
}

int DRV_ISP_AiFillUpdateData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    int ret;

    pChnData->aibnrData.debugData = &gp_ispModule->pDebugData[pChnData->dev][pChnData->chn]->aibnrDebugData;
    DRV_ISP_AiBnrFillUpdateData(pChnData, pChnCfg);
    if (pChnCfg->aiCfg.aiBnrRing)
    {
        ret = DRV_ISP_AiBnrRingFillUpdateData(pChnData, pChnCfg);
        if (ret != 0)
        {
            return ret;
        }
    }
    pChnData->aibnrData.reqSize = 0;
    if (pChnData->aibnrData.type != E_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        pChnData->aibnrData.reqSize = HAL_ISP_AiBnrBufGetSize(pChnData, &pChnData->aibnrData);
    }
    return 0;
}

ISP_BayerId_e DRV_ISP_AiBnrGetCorrectBayerFormat(ISP_RotType_e rotType)
{
    return HAL_ISP_AiBnrGetCorrectBayerFormat(rotType);
}

ISP_PixelFormat_e DRV_ISP_AiCfaGetCorrectPixelFormat(ISP_PixelFormat_e inPixelFormat, ISP_RotType_e rotType)
{
    ISP_BayerId_e correctBayerFormat;

    correctBayerFormat = HAL_ISP_AiBnrGetCorrectBayerFormat(rotType);
    if (correctBayerFormat != E_ISP_PIXEL_BAYERID_MAX)
    {
        inPixelFormat = (inPixelFormat - E_ISP_PIXEL_FRAME_RGB_BAYER_BASE) / 12 * 12 + correctBayerFormat + E_ISP_PIXEL_FRAME_RGB_BAYER_BASE;
    }
    return inPixelFormat;
}

bool DRV_ISP_AiWdrFillUpdateData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    u32 changingMode;
    u8 mode;

    mode = 0;
    if (pChnData->enable)
    {
        mode = pChnData->wdrData.mode;
    }
    pChnData->wdrData.preMode = mode;
    if (pChnCfg->aiCfg.aiWdrType == 0)
    {
        changingMode = HAL_ISP_WdrGetChangingMode(E_ISP_WDR_MODE_DELAY, E_ISP_WDR_MODE_DELAY);
        pChnData->wdrData.aiWdrType = 0;
        pChnData->wdrData.targetMode = E_ISP_WDR_MODE_DELAY;
        pChnData->wdrData.compressMode = E_ISP_COMPRESS_MODE_NONE;
        pChnData->wdrData.mode = changingMode;
    }
    else
    {
        changingMode = HAL_ISP_WdrGetChangingMode(E_ISP_WDR_MODE_DELAY, E_ISP_WDR_MODE_AI);
        pChnData->wdrData.targetMode = E_ISP_WDR_MODE_AI;
        pChnData->wdrData.mode = changingMode;
        pChnData->wdrData.aiWdrType = pChnCfg->aiCfg.aiWdrType;
        memcpy(&pChnData->wdrData.aiDesc, &pChnCfg->aiCfg.aiWdrDesc, sizeof(ISP_AiDesc_t));
        pChnData->wdrData.compressMode = E_ISP_COMPRESS_MODE_TO_8BIT;
        if (pChnData->wdrData.aiWdrType != 0 && pChnData->dnrData.level != 0)
        {
            pChnData->wdrData.pRefDnrData = &pChnData->dnrData;
            pChnData->wdrData.histAddrRecord[0] = pChnData->dnrData.histRdmaAddr[0];
            pChnData->wdrData.modeChange = true;
            pChnData->wdrData.frameRecord = 0;
            pChnData->wdrData.ipuChn = pChnCfg->aiCfg.aiWdrDesc.ipuChnId;
            return true;
        }
    }
    pChnData->wdrData.pRefDnrData = NULL;
    pChnData->wdrData.histAddrRecord[0] = 0;
    pChnData->wdrData.modeChange = true;
    pChnData->wdrData.frameRecord = 0;
    pChnData->wdrData.ipuChn = pChnCfg->aiCfg.aiWdrDesc.ipuChnId;
    return true;
}

int DRV_ISP_AiWdrSetSigmaMap(ISP_ChnData_t *pChnData)
{
    void *sigmaVirt = pChnData->wdrData.bufInfo.virtAddr;
    u32 iqIdx = pChnData->iqData.iqActIdx;

    if (sigmaVirt == NULL)
    {
        ISP_ERR(1070, "WDR virtAddr is NULL");
        return -1;
    }
    sigmaVirt += pChnData->wdrData.bufLayout.sigmaAddr[pChnData->swapIdx.swap2Idx] - pChnData->wdrData.bufInfo.miuAddr;
    if (pChnData->wdrData.aiDesc.inOutDesc.eCtrlParamFormat == E_ISP_CTRLPARAM_FORMAT_INT16)
    {
        s16 temp[4];

        temp[3] = 0;
        temp[0] = (u64)pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u8AIWDR_Scope * 0x7fff / pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u8AIWDR_ScopeMax;
        temp[1] = (u64)pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u16AIWDR_Sigma6 * 0x7fff / pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u16AIWDR_Sigma6Max;
        temp[2] = (u64)pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u16AIWDR_Sigma1 * 0x7fff / pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u16AIWDR_Sigma1Max;
        CamOsMemcpy(sigmaVirt, temp, sizeof(temp));
    }
    else if (pChnData->wdrData.aiDesc.inOutDesc.eCtrlParamFormat == E_ISP_CTRLPARAM_FORMAT_U8)
    {
        u8 temp[4] = {0};

        temp[0] = (u64)pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u8AIWDR_Scope * 0xff / pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u8AIWDR_ScopeMax;
        temp[1] = (u64)pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u16AIWDR_Sigma6 * 0xff / pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u16AIWDR_Sigma6Max;
        temp[2] = (u64)pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u16AIWDR_Sigma1 * 0xff / pChnData->iqData.tIq[iqIdx].tIqOutput.tIsp.Shd.u16AIWDR_Sigma1Max;
        CamOsMemcpy(sigmaVirt, temp, sizeof(temp));
    }
    gp_ispModule->ispHwDev[pChnData->dev]->memAlloc.flush_cache(sigmaVirt, pChnData->wdrData.bufLayout.sigmaSize);
    return 0;
}

u32 DRV_ISP_AiWdrGetType(ISP_ChnData_t *pChnData)
{
    return pChnData->wdrData.aiWdrType;
}

ISP_AiTensorAddr_t *DRV_ISP_AiWdrGetTsAddr(ISP_ChnData_t *pChnData)
{
    return &pChnData->wdrData.aiwdrTsAddr;
}

bool DRV_ISP_AiHdrGetEnableState(ISP_ChnData_t *pChnData)
{
    return pChnData->aihdrData.enable;
}

bool DRV_ISP_AiBnrRingMode(ISP_ChnData_t *pChnData)
{
    u8 ringMode;

    ringMode = 0;
    if (pChnData->aibnrData.type != E_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        ringMode = pChnData->aibnrData.ringMode;
    }
    return (bool)(ringMode & 1);
}

bool DRV_ISP_AiBnrRingBypassIpu(ISP_ChnData_t *pChnData)
{
    u8 ringMode;

    ringMode = 0;
    if (pChnData->aibnrData.ringData.byPassIpu)
    {
        ringMode = pChnData->aibnrData.ringMode;
    }
    return (bool)(ringMode & 1);
}

int DRV_ISP_AiBnrRingIpuRxConfig(ISP_ChnData_t *pChnData, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    MI_IPU_AiIspRingParam_t ringParam;

    memset(&ringParam, 0, sizeof(ringParam));
    HAL_ISP_AiBnrRingFillParam(pChnData, &ringParam, pChnData->aibnrData.ringData.fe.frameIndex);
    if (pChnData->aibnrData.ringData.desc.abValid[0] != 0)
    {
        MI_IPU_GetInternalApis()->MI_IPU_IMPL_AiIspRingRxConfig(pChnData->aibnrData.ipuChn, pChnData->chn, 0, ringParam.astRingChnParam, pCmdQInfo);
    }
    if (pChnData->aibnrData.ringData.desc.abValid[1] != 0)
    {
        MI_IPU_GetInternalApis()->MI_IPU_IMPL_AiIspRingRxConfig(pChnData->aibnrData.ipuChn, pChnData->chn, 1, ringParam.astRingChnParam + 1, pCmdQInfo);
    }
    return 0;
}

int DRV_ISP_AiBnrRingIpuInvoke(ISP_ChnData_t *pChnData, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    MI_IPU_AiIspRingParam_t ringParam = {0};
    ISP_AiTensorAddr_t tensorAddr = {0};
    MI_IPU_AiIspRingSkipFrameInfo_t skipInfo = {0};
    MI_IPU_FRAME_TYPE_e frameType;

    if (pChnData->aibnrData.frameRecord == 0)
    {
        frameType = E_IPU_FRAME_TYPE_FIRST;
    }
    else if (pChnData->aibnrData.frameRecord == 1)
    {
        frameType = E_IPU_FRAME_TYPE_SECOND;
    }
    else
    {
        frameType = E_IPU_FRAME_TYPE_NORMAL;
    }
    HAL_ISP_AiBnrRingFillParam(pChnData, &ringParam, pChnData->aibnrData.ringData.ipu.frameIndex);
    HAL_ISP_AiBnrRingBufProfile(pChnData, &pChnData->aibnrData, &tensorAddr);
    MI_IPU_GetInternalApis()->MI_IPU_IMPL_GetSkipFrameInfo(pChnData->aibnrData.ipuChn, pChnData->chn, &skipInfo);
    if (skipInfo.bSkipped)
    {
        ISP_INF(1187, "skip rx:%d, ipu:%d\n", skipInfo.u32RxFrameIndex, skipInfo.u32IpuFrameIndex);
        MI_IPU_GetInternalApis()->MI_IPU_IMPL_ClearSkipFrameInfo(pChnData->aibnrData.ipuChn, pChnData->chn);
    }
    return DRV_ISP_AiInvokeCmdq(pChnData, pChnData->aibnrData.ipuChn, &tensorAddr, pChnData->chn, frameType, true, &ringParam, pCmdQInfo);
}

int DRV_ISP_AiBnrRingFeInit(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    u32 dev;
    ISP_AiBnrData_t *pData;
    bool ret;
    int feFrameId;
    int sequenceNum;
    u32 frameIndex;
    u16 mode;
    ISP_AiBnrDebugData_t *pDebugData;

    dev = pChnData->dev;
    ret = DRV_ISP_AiBnrRingBypassIpu(pChnData);
    pDebugData = pChnData->aibnrData.debugData;
    pData = &pChnData->aibnrData;
    sequenceNum = pChnCfg->sequenceNum;
    if (ret)
    {
        mode = 2;
    }
    else
    {
        mode = 3;
    }
    pChnData->aibnrData.ringData.fe.frameIndex = sequenceNum;
    pChnData->aibnrData.ringData.fe.chnIndex = pChnData->chn;
    feFrameId = pDebugData->ringDebugInfo.feFrameId;
    if (feFrameId != 0)
    {
        frameIndex = sequenceNum + feFrameId;
        pChnData->aibnrData.ringData.fe.frameIndex = frameIndex;
        ISP_INF(1211, "debug update frame id to %d by add %d\n", frameIndex & 0xffff, pDebugData->ringDebugInfo.feFrameId);
        pDebugData->ringDebugInfo.feFrameId = 0;
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_FRAME))
    {
        ISP_INF(1215, "[%d]fe:%d\n", pChnData->chn, pChnData->aibnrData.ringData.fe.frameIndex);
    }
    if (!ret)
    {
        DRV_ISP_AiBnrRingIpuRxConfig(pChnData, pCmdQInfo);
    }
    HAL_ISP_SetRunMode(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->chn, mode);
    HAL_ISP_AiBnrRingFeToBeProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    HAL_ISP_AiBnrRingFeDmaConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData);
    HAL_ISP_AiBnrRingFeSetDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    HAL_ISP_AiBnrRingHdrMapDown(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    HAL_ISP_AiBnrRingFeProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    HAL_ISP_AiBnrRingBaseConfig(gp_ispModule->ispHwDev[dev]->halHnd, true);
    HAL_ISP_AiBnrSetEngineEnable(gp_ispModule->ispHwDev[dev]->halHnd, true);
    HAL_ISP_AiBnrRingFeStatusUpdate(pData);
    HAL_ISP_AiBnrRingPutGlobalAddr(pData);
    return 0;
}

int DRV_ISP_AiBnrRingIpuInit(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    int ret;
    u32 dev;
    ISP_AiBnrData_t *pData;
    int ipuFrameId;
    u32 frameIndex;
    u32 sequenceNum;
    ISP_AiBnrDebugData_t *pDebugData;

    sequenceNum = pChnCfg->sequenceNum;
    pDebugData = pChnData->aibnrData.debugData;
    dev = pChnData->dev;
    pChnData->aibnrData.ringData.ipu.frameIndex = sequenceNum;
    pData = &pChnData->aibnrData;
    pChnData->aibnrData.ringData.ipu.chnIndex = pChnData->chn;
    if (DRV_ISP_AiBnrRingBypassIpu(pChnData))
    {
        HAL_ISP_SetRunMode(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->chn, 2);
        HAL_ISP_AiBnrRingIpuProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, false);
        return 0;
    }
    ipuFrameId = pDebugData->ringDebugInfo.ipuFrameId;
    if (ipuFrameId != 0)
    {
        frameIndex = ipuFrameId + sequenceNum;
        pChnData->aibnrData.ringData.ipu.frameIndex = frameIndex;
        ISP_INF(1266, "debug update frame id to %d by add %d\n", frameIndex & 0xffff, pDebugData->ringDebugInfo.ipuFrameId);
        pDebugData->ringDebugInfo.ipuFrameId = 0;
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_FRAME))
    {
        ISP_INF(1270, "[%d]ipu:%d\n", pChnData->chn, pChnData->aibnrData.ringData.ipu.frameIndex);
    }
    HAL_ISP_SetRunMode(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->chn, 3);
    DRV_ISP_AiBnrSetCtrlParam(pChnData);
    HAL_ISP_AiBnrRingIpuProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    MI_IPU_GetInternalApis()->MI_IPU_IMPL_SetBackPressureBypass(0, 0, pCmdQInfo, 1);
    ret = DRV_ISP_AiBnrRingIpuInvoke(pChnData, pCmdQInfo);
    HAL_ISP_AiBnrRingIpuStatusUpdate(pData);
    return ret;
}

int DRV_ISP_AiBnrRingBeInit(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    u32 dev;
    ISP_AiBnrData_t *pData;
    bool enable;
    int beFrameId;
    u32 frameIndex;
    u16 mode;
    ISP_AiBnrDebugData_t *pDebugData;

    dev = pChnData->dev;
    enable = DRV_ISP_AiBnrRingBypassIpu(pChnData);
    pDebugData = pChnData->aibnrData.debugData;
    pData = &pChnData->aibnrData;
    if (enable)
    {
        mode = 2;
    }
    else
    {
        mode = 3;
    }
    pChnData->aibnrData.ringData.be.frameIndex = pChnCfg->sequenceNum;
    pChnData->aibnrData.ringData.be.chnIndex = pChnData->chn;
    if (pChnData->aibnrData.need1stFrameCnt != 0 && !enable)
    {
        MI_IPU_GetInternalApis()->MI_IPU_IMPL_ForceFirstFrame(pChnData->aibnrData.ipuChn, pChnData->chn, pChnData->aibnrData.ringData.be.frameIndex);
    }
    beFrameId = pDebugData->ringDebugInfo.beFrameId;
    if (beFrameId != 0)
    {
        frameIndex = beFrameId + (u32)pChnData->aibnrData.ringData.be.frameIndex;
        pChnData->aibnrData.ringData.be.frameIndex = frameIndex;
        ISP_INF(1309, "debug update frame id to %d by add %d\n", frameIndex & 0xffff, pDebugData->ringDebugInfo.beFrameId);
        pDebugData->ringDebugInfo.beFrameId = 0;
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_FRAME))
    {
        ISP_INF(1313, "[%d]be:%d\n", pChnData->chn, pChnData->aibnrData.ringData.be.frameIndex);
    }
    HAL_ISP_AiBnrRingGetGlobalAddr(pData);
    HAL_ISP_SetRunMode(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->chn, mode);
    HAL_ISP_AiBnrSetBypassIpu(gp_ispModule->ispHwDev[dev]->halHnd, enable);
    HAL_ISP_AiBnrRingBeBasicConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    HAL_ISP_AiBnrRingBeBackBlockConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    HAL_ISP_AiBnrRingBeDmaConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, enable);
    HAL_ISP_AiBnrRingBeSetDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, pData, true, enable);
    HAL_ISP_AiBnrRingBeProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, true);
    return 0;
}

int DRV_ISP_AiBnrRingFeTrigger(ISP_ChnData_t *pChnData)
{
    HAL_ISP_AiBnrRingFeTrigger(gp_ispModule->ispHwDev[pChnData->dev]->halHnd);
    return 0;
}

int DRV_ISP_AiBnrRingBeTrigger(ISP_ChnData_t *pChnData)
{
    HAL_ISP_AiBnrRingBeTrigger(gp_ispModule->ispHwDev[pChnData->dev]->halHnd);
    return 0;
}

int DRV_ISP_AiBnrRingDeInit(ISP_ChnData_t *pChnData, bool resetIpu)
{
    u32 dev;
    ISP_AiBnrData_t *pData;

    pData = &pChnData->aibnrData;
    dev = pChnData->dev;
    HAL_ISP_AiBnrRingFeSetDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, pData, false);
    HAL_ISP_AiBnrRingFeProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, false);
    HAL_ISP_AiBnrRingFeToBeProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, false);
    if (resetIpu)
    {
        MI_IPU_GetInternalApis()->MI_IPU_IMPL_Reset();
    }
    HAL_ISP_AiBnrRingIpuProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, false);
    HAL_ISP_AiBnrRingBeBasicConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, false);
    HAL_ISP_AiBnrRingBeSetDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, pData, false, false);
    HAL_ISP_AiBnrRingBeProtocolConfig(gp_ispModule->ispHwDev[dev]->halHnd, pData, false);
    HAL_ISP_AiBnrRingBaseConfig(gp_ispModule->ispHwDev[dev]->halHnd, false);
    return 0;
}

int DRV_ISP_AiBnrRingFillUpdateData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[pChnData->dev];
    ISP_AiBnrData_t *pAibnrData = &pChnData->aibnrData;
    ISP_AiBnrSourceType_e type = pAibnrData->type;
    u32 maxBufSize;

    pAibnrData->ringData.byPassIpu = type == E_ISP_AI_BNR_SOURCE_TYPE_NONE;
    pAibnrData->ringData.ringBuf = pDev->aibnrRingBuf;
    memcpy(&pAibnrData->ringData.userData, &pChnCfg->aiCfg.aiUserCfg, sizeof(pAibnrData->ringData.userData));
    if (pAibnrData->ringData.userData.width != 0 && pAibnrData->ringData.userData.height != 0)
    {
        if (!pAibnrData->ringData.userData.aibnrEn && type != E_ISP_AI_BNR_SOURCE_TYPE_NONE)
        {
            ISP_ERR(1398, "[chn=%d]modparam aibnr off != real aibnr on!\n", pChnData->chn);
            return -1;
        }
        if (pAibnrData->width != pAibnrData->ringData.userData.width || pAibnrData->height != pAibnrData->ringData.userData.height)
        {
            ISP_ERR(1404, "[chn=%d]modparam resolution(%d, %d) != real resolution(%d, %d)\n", pChnData->chn, pAibnrData->ringData.userData.width, pAibnrData->ringData.userData.height, pAibnrData->width, pAibnrData->height);
            return -1;
        }
    }
    pAibnrData->buf[0].share = true;
    pAibnrData->buf[1].share = true;
    pAibnrData->buf[2].share = true;
    if (type == E_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        maxBufSize = pAibnrData->ringData.userData.maxBufSize[0];
        HAL_ISP_AiBnrRingBufConfigInfo(pAibnrData);
        if (maxBufSize == 0)
        {
            maxBufSize = pAibnrData->ringData.desc.u32RingBufSize[0];
        }
        pAibnrData->buf[0].size = maxBufSize;
        pAibnrData->buf[0].frameSize = pAibnrData->buf[0].lineSize * 16 * pAibnrData->height;
        return 0;
    }
    if (!HAL_ISP_DbgGetSkipFuncCfg(pChnData->dev, pChnData->chn, E_ISP_SKIP_FUNC_CHECK_DNR) && !HAL_ISP_AiBnrRingCheckDnrLevel(pAibnrData, pChnCfg->dnrCfg.level))
    {
        ISP_ERR(1430, "current 3dnr level(%d) incompatible with model type(%d) and trainingMethod(%d)\n", pChnCfg->dnrCfg.level, pAibnrData->aiDesc.chnDesc.aiIspType, pAibnrData->aiDesc.chnDesc.aiIspTrainingMethod);
        return -1;
    }
    MI_IPU_GetInternalApis()->MI_IPU_IMPL_GetAiIspRingDesc(pAibnrData->ipuChn, &pAibnrData->ringData.desc);
    ISP_INF(1436, "[HBlock]input=%u, hdrmap=%u, output=%u\n", pAibnrData->ringData.desc.u32HBlock[0], pAibnrData->ringData.desc.u32HBlock[1], pAibnrData->ringData.desc.u32HBlock[2]);
    ISP_INF(1438, "[IpuBuf][0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x]\n", pAibnrData->ringData.desc.u32RingBufSize[0], pAibnrData->ringData.desc.u32RingBufSize[1], pAibnrData->ringData.desc.u32RingBufSize[2], pAibnrData->ringData.desc.u32RingBufSize[3], pAibnrData->ringData.desc.u32RingBufSize[4], pAibnrData->ringData.desc.u32RingBufSize[5], pAibnrData->ringData.desc.u32RingBufSize[6]);
    return 0;
}

int DRV_ISP_AiBnrRingDoSkipFrame(ISP_ChnData_t *pChnData, u32 param)
{
    u32 dev;

    dev = pChnData->dev;
    if (HAL_ISP_GetDebugFenceId(gp_ispModule->ispHwDev[dev]->halHnd, 0) != pChnData->chn)
    {
        return 0;
    }
    HAL_ISP_AiBnrRingBeTogClr(gp_ispModule->ispHwDev[dev]->halHnd, param);
    HAL_ISP_Dnr1stFrameConfigEx(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->chn, &pChnData->dnrData);
    HAL_ISP_WdrTrig1stFrameEx(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->chn);
    HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_BE_FRAME_DONE, true);
    HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_BE_FRAME_DONE);
    HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_CMDQ_IRQ_BE_FRAME_DONE, false);
    ISP_INF(1468, "[%d]current fence:%d, param:%d\n", pChnData->chn, HAL_ISP_GetDebugFenceId(gp_ispModule->ispHwDev[dev]->halHnd, 5), param);
    return 0;
}

int DRV_ISP_AiBnrRingDoWaitFrame(ISP_ChnData_t *pChnData, u32 param)
{
    ISP_INF(1483, "[%d]current fence:%d\n", pChnData->chn, HAL_ISP_GetDebugFenceId(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, 5));
    return 0;
}
