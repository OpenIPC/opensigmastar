#include <stdio.h>
#include <string.h>

#include "isp_cus3a_if_private.h"
#include "isp_sigma3a_ext.h"
#include "ispalgo_types.h"
#include "sigma_isp_general.h"
#include "isp_3a_if.h"
#include "isp/mi_isp_api_id.h"

int LoadIqFile(ISP_DBGBUF_HANDLE *pHandle, u32 uIspDev, u32 uIspCh);
void FreeIqFile(ISP_DBGBUF_HANDLE *pHandle);
int SigmaAeInit(void *pdata, ISP_AE_INIT_PARAM *init_state);
void SigmaAeRelease(void *pdata);
void SigmaAeRun(void *pdata, const ISP_AE_INFO *info, ISP_AE_RESULT *result);
int SigmaAeCtrl(void *pdata, ISP_AE_CTRL_CMD cmd, void *param);
int SigmaAwbInit(void *pdata, ISP_AWB_INIT_PARAM *param);
void SigmaAwbRelease(void *pdata);
void SigmaAwbRun(void *pdata, const ISP_AWB_INFO *info, ISP_AWB_RESULT *result);
int SigmaAwbCtrl(void *pdata, ISP_AWB_CTRL_CMD cmd, void *param);
int SigmaAfInit(void *pdata, ISP_AF_INIT_PARAM *pInitParam);
int _SigmaAfInit(void *pdata, ISP_AF_INFO *pAfInput);
void SigmaAfRelease(void *pdata);
void SigmaAfRun(void *pdata, const ISP_AF_INFO *af_info, ISP_AF_RESULT *result);
int SigmaAfCtrl(void *pdata, ISP_AF_CTRL_CMD cmd, void *param);
int Sigma3AGetAeInterface(unsigned int nDev, unsigned int nCh, ISP_AE_INTERFACE *pAeIf);
int Sigma3AGetAwbInterface(unsigned int nDev, unsigned int nCh, ISP_AWB_INTERFACE *pAwbIf);
int Sigma3AGetAfInterface(unsigned int nDev, unsigned int nCh, ISP_AF_INTERFACE *pAfIf);

#define CUS3A_ERR_API ((s32)0xA0212209)
#ifdef CHIP_IFORD
#define DEFAULT_FNX10 16
#else
#define DEFAULT_FNX10 18
#endif

static int _CUS3A_ApiAlgo(u32 nCtlID, CUS3A_ALGO_TYPE_e *peType, u8 *pbCustom)
{
    *pbCustom = 0;

    if (nCtlID >= ID_API_ISP_AE_BASE && nCtlID <= ID_API_ISP_AE_END)
        *peType = E_ALGO_TYPE_AE;
    else if (nCtlID >= ID_API_ISP_AWB_BASE && nCtlID <= ID_API_ISP_AWB_END)
        *peType = E_ALGO_TYPE_AWB;
    else if (nCtlID >= ID_API_ISP_AF_BASE && nCtlID <= ID_API_ISP_AF_END)
        *peType = E_ALGO_TYPE_AF;
    else if (nCtlID == ID_API_CUS_CUSTOMER_AE_CTRL || nCtlID == ID_API_CUS_CUSTOMER_AWB_CTRL || nCtlID == ID_API_CUS_CUSTOMER_AF_CTRL)
    {
        *peType = E_ALGO_TYPE_AE + (nCtlID - ID_API_CUS_CUSTOMER_AE_CTRL);
        *pbCustom = 1;
    }
    else
        return -1;

    return 0;
}

static s32 _CUS3A_ApiCtrl(CUS3A_ALGO_TYPE_e eType, u32 nChannel, u32 nCtlID, MI_CUS3A_CtrlCmd_t *pstCmd)
{
    int ret;

    if (eType == E_ALGO_TYPE_AE)
        ret = Cus3A_ProcAeCtrl(0, nChannel, nCtlID, pstCmd);
    else if (eType == E_ALGO_TYPE_AWB)
        ret = Cus3A_ProcAwbCtrl(0, nChannel, nCtlID, pstCmd);
    else
        ret = Cus3A_ProcAfCtrl(0, nChannel, nCtlID, pstCmd);

    return ret < 0 ? CUS3A_ERR_API : 0;
}

static s32 _CUS3A_IspApi(u32 u32Dir, u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    MI_CUS3A_CtrlCmd_t tCtrlCmd;
    CUS3A_ALGO_TYPE_e eType;
    u8 bCustom;

    memset(&tCtrlCmd, 0, sizeof(MI_CUS3A_CtrlCmd_t));
    tCtrlCmd.u32Dir = u32Dir;
    tCtrlCmd.stApiHeader.u32HeadSize = sizeof(MI_ISP_IQApiHeader_t);
    tCtrlCmd.stApiHeader.u32DataLen = nSize;
    tCtrlCmd.stApiHeader.u32CtrlID = nCtlID;
    tCtrlCmd.stApiHeader.u32Channel = nChannel;
    tCtrlCmd.pData = pData;

    if (_CUS3A_ApiAlgo(nCtlID, &eType, &bCustom) == 0)
    {
        if ((CUS3A_GetAlgoAdaptor(E_ISP_DEV_0, nChannel, eType) > 0) != bCustom)
            return CUS3A_ERR_API;
        if (bCustom)
        {
            _CUS3A_ApiCtrl(eType, nChannel, nCtlID, &tCtrlCmd);
            return 0;
        }
        return _CUS3A_ApiCtrl(eType, nChannel, nCtlID, &tCtrlCmd);
    }

    switch (nCtlID)
    {
        case ID_API_CALIBRATION_30_ApplyAWB:
        case ID_API_PLUGIN_WBCT:
        case ID_API_PLUGIN_AWBCTStats:
        case ID_API_PLUGIN_AWBHWStats:
        case ID_API_PLUGIN_CUR_WBCT:
        case ID_API_ISP_DeBugLevel_AWB:
            return _CUS3A_ApiCtrl(E_ALGO_TYPE_AWB, nChannel, nCtlID, &tCtrlCmd);
        case ID_API_ISP_DeBugLevel_AE:
            return _CUS3A_ApiCtrl(E_ALGO_TYPE_AE, nChannel, nCtlID, &tCtrlCmd);
        case ID_API_ISP_DeBugLevel_AF:
            return _CUS3A_ApiCtrl(E_ALGO_TYPE_AF, nChannel, nCtlID, &tCtrlCmd);
        default:
            break;
    }

    if (nCtlID >= ID_API_DEBUG_LEVEL_BASE && nCtlID <= ID_API_DEBUG_LEVEL_END)
        return 0;

    return CUS3A_ERR_API;
}

s32 CUS3A_IspApiSet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    return _CUS3A_IspApi(0, nChannel, nCtlID, nSize, pData);
}

s32 CUS3A_IspApiGet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    if (nCtlID == ID_API_CUS_3A_ENABLE)
        return 0;

    return _CUS3A_IspApi(1, nChannel, nCtlID, nSize, pData);
}

typedef struct
{
    AeHandle hAe;
    AeOutput_t tAeOutput;
    AEDEBUG_t tAeDbg;
} CusAeInfo_t;

typedef struct
{
    AwbHandle hAwb;
    AwbOutput_t tAwbOutput;
    AWBDEBUG_t tAwbDbg;
} CusAwbInfo_t;

typedef struct
{
    AfHandle hAf;
    AfOutput_t tAfOutput;
    AFDEBUG_t tAfDbg;
} CusAfInfo_t;

typedef struct
{
    CusAeInfo_t tCusAeInfo;
    CusAwbInfo_t tCusAwbInfo;
    CusAfInfo_t tCusAfInfo;
    unsigned int nAeFrameCnt;
    unsigned int nAwbFrameCnt;
    unsigned int nDev;
    unsigned int nCh;
} Cus3A_Priv_Data_t;

static Cus3A_Priv_Data_t g_tCus3APrivData[MAX_CUST_3A_DEV_NUM][MAX_CUST_3A_CHINFO_NUM];

#ifdef CHIP_IFORD
int LoadIqFile(ISP_DBGBUF_HANDLE *pHandle, u32 uIspDev, u32 uIspCh)
{
    MI_PTR pIqBuf = NULL;
    MI_U32 nSize = 0;
    int ret;

    if (MI_ISP_CUS3A_GetIqSize(uIspDev, uIspCh, &nSize) != MI_SUCCESS)
        return -1;

    pIqBuf = CamOsMemAlloc(nSize);
    if (pIqBuf == NULL)
        return -1;

    ret = MI_ISP_CUS3A_LoadIqData(uIspDev, uIspCh, &pIqBuf) == MI_SUCCESS ? 0 : -1;
    if (ret == 0 && IspLoadIqCfg(pHandle, pIqBuf, nSize) != 0)
    {
        IspFreeIqCfg(pHandle);
        ret = -1;
    }
    CamOsMemRelease(pIqBuf);

    return ret;
}
#else
int LoadIqFile(ISP_DBGBUF_HANDLE *pHandle, u32 uIspDev, u32 uIspCh)
{
    MI_ISP_ROOT_PATH_T tRoot;
    char szPath[128];
    void *pIqBuf;
    FILE *fp;
    long nSize;
    int ret = -1;

    *pHandle = NULL;

    memset(&tRoot, 0, sizeof(tRoot));
    if (MI_ISP_GetIspRoot(uIspDev, uIspCh, &tRoot) != MI_SUCCESS)
        snprintf((char *)&tRoot, sizeof(tRoot), "%s", "/config/iqfile");

    snprintf(szPath, sizeof(szPath), "%.*s/iqfile0.bin", (int)sizeof(tRoot), (char *)&tRoot);
    fp = fopen(szPath, "rb");
    if (fp == NULL)
    {
        CamOsPrintf("Failed to open IQ file %s.\n", szPath);
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    nSize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    pIqBuf = nSize > 0 ? CamOsMemAlloc(nSize) : NULL;
    if (pIqBuf != NULL)
    {
        if (fread(pIqBuf, nSize, 1, fp) == 1 && IspLoadIqCfg(pHandle, pIqBuf, nSize) == 0)
            ret = 0;
        else
            *pHandle = NULL;
        CamOsMemRelease(pIqBuf);
    }
    fclose(fp);

    return ret;
}
#endif

void FreeIqFile(ISP_DBGBUF_HANDLE *pHandle)
{
    IspFreeIqCfg(pHandle);
}

int SigmaAeInit(void *pdata, ISP_AE_INIT_PARAM *init_state)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAeInfo_t *pAe = &pstCus3a->tCusAeInfo;
    AeInitParam_t tAeInit;
    AeInput_t tAeInput;
    ISP_DBGBUF_HANDLE CfgHandle = NULL;

    if (pdata == NULL)
        return -1;

    memset(&tAeInit, 0, sizeof(AeInitParam_t));
    memset(&tAeInput, 0, sizeof(AeInput_t));
    tAeInit.FNx10 = init_state->FNx10;
    tAeInit.Size = sizeof(AeInitParam_t);
    tAeInit.fps = init_state->fps;
    tAeInit.isp_gain = init_state->isp_gain;
    tAeInit.isp_gain_max = init_state->isp_gain_max;

    tAeInit.sensor_gain = init_state->sensor_gain;
    tAeInit.sensor_gain_min = init_state->sensor_gain_min;
    tAeInit.sensor_gain_max = init_state->sensor_gain_max;
    tAeInit.sensor_id[0] = init_state->sensor_id[0];
    tAeInit.shutter = init_state->shutter;
    tAeInit.shutter_min = init_state->shutter_min;
    tAeInit.shutter_max = init_state->shutter_max;
    tAeInit.shutter_step = init_state->shutter_step;

    tAeInit.sensor_gainHDRShort_min = init_state->sensor_gainHDRShort_min;
    tAeInit.sensor_gainHDRShort_max = init_state->sensor_gainHDRShort_max;
    tAeInit.shutterHDRShort_min = init_state->shutterHDRShort_min;
    tAeInit.shutterHDRShort_max = init_state->shutterHDRShort_max;
    tAeInit.shutterHDRShort_step = init_state->shutterHDRShort_step;

    pAe->tAeDbg.AE_DEBUG_ENABLE_AE = 1;
    pAe->tAeDbg.AE_DEBUG_LEVEL = 0;

    tAeInput.tAEDebug = &pAe->tAeDbg;

    tAeInput.AvgBlkX = init_state->AvgBlkX;
    tAeInput.AvgBlkY = init_state->AvgBlkY;

    pAe->tAeOutput.FNx10 = DEFAULT_FNX10;
    pAe->tAeOutput.CurYx10 = 100;
    pAe->tAeOutput.Shutter = 300;
    pAe->tAeOutput.SensorGain = 1024;
    pAe->tAeOutput.IspGain = 1024;
    pAe->tAeOutput.ShutterHDR = 30;
    pAe->tAeOutput.SensorGainHDR = 1024;
    pAe->tAeOutput.IspGainHDR = 1024;

#ifdef CHIP_IFORD
    if (LoadIqFile(&CfgHandle, pstCus3a->nDev, pstCus3a->nCh) < 0)
    {
        if (CfgHandle)
            FreeIqFile(&CfgHandle);
        return -1;
    }
#else
    LoadIqFile(&CfgHandle, pstCus3a->nDev, pstCus3a->nCh);
#endif

    pAe->hAe = AeInit(CfgHandle, &tAeInit, &tAeInput, &pAe->tAeOutput);
    FreeIqFile(&CfgHandle);

    pstCus3a->nAeFrameCnt = 0;

    return 0;
}

void SigmaAeRelease(void *pdata)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;

    if (pdata == NULL)
        return;

    if (pstCus3a->tCusAeInfo.hAe)
        AeRelease(pstCus3a->tCusAeInfo.hAe);
    pstCus3a->tCusAeInfo.hAe = NULL;
}

#ifndef CHIP_IFORD
static u32 _SigmaHdrRatio(const AeOutput_t *pOut)
{
    u64 uShort = (u64)pOut->ShutterHDR * pOut->SensorGainHDR;
    u64 uRatio;

    if (uShort == 0)
        return pOut->HdrRatio;

    uRatio = (((u64)pOut->Shutter * pOut->SensorGain) << 10) / uShort;
    if (uRatio < 2048)
        return 2048;
    return uRatio > 65535 ? 65535 : uRatio;
}
#endif

static void _SigmaAeResult(CusAeInfo_t *pAe, ISP_AE_RESULT *result)
{
    AeOutput_t *pOut = &pAe->tAeOutput;

    result->Size = sizeof(ISP_AE_RESULT);
    result->Shutter = pOut->Shutter;
    result->SensorGain = pOut->SensorGain;
    result->IspGain = pOut->IspGain;
    result->ShutterHdrShort = pOut->ShutterHDR;
    result->SensorGainHdrShort = pOut->SensorGainHDR;
    result->IspGainHdrShort = pOut->IspGainHDR;
    result->i4BVx16384 = pOut->i4BVx16384;
    result->HdrRatio = pOut->HdrRatio;
#ifdef CHIP_IFORD
    result->HdrRatio1 = pOut->HdrRatio1;
#endif
}

void SigmaAeRun(void *pdata, const ISP_AE_INFO *info, ISP_AE_RESULT *result)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAeInfo_t *pAe = &pstCus3a->tCusAeInfo;
    AeInput_t tAeInput;

    if (pdata == NULL || info == NULL)
        return;

    _SigmaAeResult(pAe, result);
    result->Change = 0;
    result->AvgY = pAe->tAeOutput.CurYx10 / 10;
    pstCus3a->nAeFrameCnt++;

    if (pAe->hAe == NULL)
        return;

    memset(&tAeInput, 0, sizeof(AeInput_t));
    tAeInput.Size = sizeof(AeInput_t);
    tAeInput.hist1 = (ISPHistX_t *)info->hist1;
    tAeInput.hist2 = (ISPHistX_t *)info->hist2;
    tAeInput.histIR = (ISPHistIR_t *)info->histIR;
    tAeInput.AvgBlkX = info->AvgBlkX;
    tAeInput.AvgBlkY = info->AvgBlkY;
    tAeInput.avgs = (ISPAESample_t *)info->avgs;
    tAeInput.FNx10 = info->FNx10;
    if (tAeInput.FNx10 == 0)
        tAeInput.FNx10 = DEFAULT_FNX10;
    tAeInput.Shutter = info->Shutter;
    tAeInput.SensorGain = info->SensorGain;
    tAeInput.IspGain = info->IspGain;
    tAeInput.ShutterHDR = info->ShutterHDRShort;
    tAeInput.SensorGainHDR = info->SensorGainHDRShort;
    tAeInput.IspGainHDR = info->IspGainHDRShort;
    tAeInput.PreCurYx10 = pAe->tAeOutput.CurYx10;
    tAeInput.PreAvgYx10 = info->PreAvgY * 10;
    tAeInput.HDRMode = info->HDRCtlMode;
    tAeInput.tAEDebug = &pAe->tAeDbg;
    tAeInput.CurFPS = info->CurFPS;
    tAeInput.hist1_short = (ISPHistX_t *)info->hist1_short;
    tAeInput.hist2_short = (ISPHistX_t *)info->hist2_short;
    tAeInput.nTotalStatsNum = info->nTotalStatsNum;
    tAeInput.nNextStatsOffset = info->nNextStatsOffset;
    tAeInput.u32SensorDelayValidStatsFrame = info->u32SensorDelayValidStatsFrame;

    DoAe(pAe->hAe, &tAeInput, &pAe->tAeOutput);

    _SigmaAeResult(pAe, result);
#ifndef CHIP_IFORD
    result->HdrRatio = _SigmaHdrRatio(&pAe->tAeOutput);
#endif
    result->Change = pAe->tAeOutput.Change;
    result->AvgY = pAe->tAeOutput.AvgYx10 / 10;
    result->WeightY = pAe->tAeOutput.CurYx10 / 10;
    result->FNx10 = pAe->tAeOutput.FNx10;
    result->DebandFPS = pAe->tAeOutput.DebandFPS;
    result->GMBlendRatio = pAe->tAeOutput.GMBlendRatio;
}

int SigmaAeCtrl(void *pdata, ISP_AE_CTRL_CMD cmd, void *param)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAeInfo_t *pAe = &pstCus3a->tCusAeInfo;
    MI_CUS3A_CtrlCmd_t *pstCus3aCtrlCmd = (MI_CUS3A_CtrlCmd_t *)param;

    if (pdata == NULL || param == NULL)
        return -1;

    if (cmd == ID_API_COMMON_REOPEN)
    {
        AeInitParam_t tAeInitParam;
        CusAEInitParam_t *pAeInitParam = (CusAEInitParam_t *)param;

        memset(&tAeInitParam, 0, sizeof(AeInitParam_t));
        tAeInitParam.shutter = pAeInitParam->shutter;
        tAeInitParam.shutter_step = pAeInitParam->shutter_step;
        tAeInitParam.Size = sizeof(AeInitParam_t);
        tAeInitParam.shutter_max = pAeInitParam->shutter_max;
        tAeInitParam.fps = pAeInitParam->fps;
        tAeInitParam.shutter_min = pAeInitParam->shutter_min;
        tAeInitParam.sensor_gain_max = pAeInitParam->sensor_gain_max;
        tAeInitParam.shutterHDRShort_min = pAeInitParam->shutterHDRShort_min;
        tAeInitParam.FNx10 = pAeInitParam->FNx10;
        tAeInitParam.shutterHDRShort_step = pAeInitParam->shutterHDRShort_step;
        tAeInitParam.isp_gain_max = pAeInitParam->isp_gain_max;
        tAeInitParam.sensor_gain_min = pAeInitParam->sensor_gain_min;
        tAeInitParam.shutterHDRShort_max = pAeInitParam->shutterHDRShort_max;
        tAeInitParam.sensor_gainHDRShort_min = pAeInitParam->sensor_gainHDRShort_min;
        tAeInitParam.sensor_gainHDRShort_max = pAeInitParam->sensor_gainHDRShort_max;
        tAeInitParam.sensor_gain = pAeInitParam->sensor_gain;
        tAeInitParam.isp_gain = pAeInitParam->isp_gain;

        return AeInitParamConversion(pAe->hAe, &tAeInitParam);
    }

    if (pstCus3aCtrlCmd->u32Dir)
    {
        if (cmd == ID_API_ISP_DeBugLevel_AE)
        {
            *(MI_S32 *)pstCus3aCtrlCmd->pData = pAe->tAeDbg.AE_DEBUG_LEVEL;
            pstCus3aCtrlCmd->stApiHeader.s32Ret = 0;
        }
        else if (pAe->hAe)
        {
            pstCus3aCtrlCmd->stApiHeader.s32Ret =
                DrvAlgo_IF_ApiGet(cmd, pAe->hAe, NULL, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen,
                                   pstCus3aCtrlCmd->pData);
        }
        else
        {
            return -1;
        }
    }
    else
    {
        if (cmd == ID_API_ISP_DeBugLevel_AE)
        {
            pAe->tAeDbg.AE_DEBUG_LEVEL = *(MI_S32 *)pstCus3aCtrlCmd->pData;
            pstCus3aCtrlCmd->stApiHeader.s32Ret = 0;
        }
        else if (pAe->hAe)
        {
            pstCus3aCtrlCmd->stApiHeader.s32Ret =
                DrvAlgo_IF_ApiSet(cmd, pAe->hAe, NULL, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen,
                                   pstCus3aCtrlCmd->pData);
        }
        else
        {
            return -1;
        }
    }

    return 0;
}

int SigmaAwbInit(void *pdata, ISP_AWB_INIT_PARAM *param)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAwbInfo_t *pAwb = &pstCus3a->tCusAwbInfo;
    AwbInput_t tAwbInput;
    ISP_DBGBUF_HANDLE CfgHandle = NULL;
#ifdef CHIP_IFORD
    CusAWBResult_t tResult;
#endif

    pAwb->tAwbDbg.AWB_DEBUG_AWB_ENABLE = 1;
    pAwb->tAwbDbg.AWB_DEBUG_LEVEL = 0;

    memset(&tAwbInput, 0, sizeof(AwbInput_t));
    tAwbInput.InitRgain = param ? param->InitRgain : 1024;
    tAwbInput.InitGgain = param ? param->InitGgain : 1024;
    tAwbInput.InitBgain = param ? param->InitBgain : 1024;

    tAwbInput.tAWBDebug = &pAwb->tAwbDbg;

#ifdef CHIP_IFORD
    if (LoadIqFile(&CfgHandle, pstCus3a->nDev, pstCus3a->nCh) < 0)
    {
        if (CfgHandle)
            FreeIqFile(&CfgHandle);
        return -1;
    }
#else
    LoadIqFile(&CfgHandle, pstCus3a->nDev, pstCus3a->nCh);
#endif

    pAwb->hAwb = AwbInit(CfgHandle, &tAwbInput, &pAwb->tAwbOutput);
#ifdef CHIP_IFORD
    memset(&tResult, 0, sizeof(CusAWBResult_t));
    tResult.Size = sizeof(CusAEResult_t);
    tResult.Change = 1;
    tResult.R_gain = pAwb->tAwbOutput.tGain.nRgain;
    tResult.G_gain = pAwb->tAwbOutput.tGain.nGbgain;
    tResult.B_gain = pAwb->tAwbOutput.tGain.nBgain;
    tResult.ColorTmp = pAwb->tAwbOutput.nColorTmp;
    MI_ISP_CUS3A_SetAwbParam(pstCus3a->nDev, pstCus3a->nCh, &tResult);
#endif

    FreeIqFile(&CfgHandle);
    pstCus3a->nAwbFrameCnt = 0;

    return 0;
}

void SigmaAwbRelease(void *pdata)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;

    if (pdata == NULL)
            return;

    if (pstCus3a->tCusAwbInfo.hAwb)
        AwbRelease(pstCus3a->tCusAwbInfo.hAwb);
    pstCus3a->tCusAwbInfo.hAwb = NULL;
}

void SigmaAwbRun(void *pdata, const ISP_AWB_INFO *info, ISP_AWB_RESULT *result)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAwbInfo_t *pAwb = &pstCus3a->tCusAwbInfo;
    AwbInput_t tAwbInput;
    AwbInput_t *ptAwbInput = &tAwbInput;
    CusAEAWBCropSize_t tInputSize = {0};
    CusAWBSample_t tAwbSample;

    if (MI_ISP_CUS3A_GetInputSize(pstCus3a->nDev, pstCus3a->nCh, &tInputSize) != MI_SUCCESS)
    {
        tInputSize.CropW = 1920;
        tInputSize.CropH = 1080;
    }

    result->Size = sizeof(ISP_AWB_RESULT);
    result->Change = 0;

    result->ColorTmp = pAwb->tAwbOutput.nColorTmp;
    result->R_gain = pAwb->tAwbOutput.tGain.nRgain;
    result->G_gain = pAwb->tAwbOutput.tGain.nGrgain;
    result->B_gain = pAwb->tAwbOutput.tGain.nBgain;

    pstCus3a->nAwbFrameCnt++;

    if (pAwb->hAwb)
    {
        memset(ptAwbInput, 0, sizeof(AwbInput_t));
        ptAwbInput->nSize = sizeof(AwbInput_t);

        ptAwbInput->tBlock.u2BlkNum_x = info->AvgBlkX;
        ptAwbInput->tBlock.u2BlkNum_y = info->AvgBlkY;
        ptAwbInput->tBlock.u2BlkVaild_x = 4;
        ptAwbInput->tBlock.u2BlkVaild_y = 2;
        ptAwbInput->tBlock.u2BlkValidLowLux_x = 10;
        ptAwbInput->tBlock.u2BlkValidLowLux_y = 8;
        ptAwbInput->tCrop.x_start = 1;
        ptAwbInput->tCrop.y_start = 1;
        ptAwbInput->tCrop.width = tInputSize.CropW;
        ptAwbInput->tCrop.height = tInputSize.CropH;
        ptAwbInput->pAwbStatis = (IspAwbStatis_t *)info->avgs;
        ptAwbInput->tAWBDebug = &pAwb->tAwbDbg;

        ptAwbInput->nColorToGrayFlag = 0;
        ptAwbInput->nGrayToColorFlag = 0;

        ptAwbInput->nFrameCount = pstCus3a->nAwbFrameCnt;

        ptAwbInput->HDRMode = info->HDRMode;
        ptAwbInput->pAwbStatisShort = (IspAwbStatis_t *)info->pAwbStatisShort;

        ptAwbInput->nBV = info->i4BVx16384;
        ptAwbInput->CurYx10 = info->WeightY * 10;

        ptAwbInput->nTotalStatsNum = info->nTotalStatsNum;
        ptAwbInput->nNextStatsOffset = info->nNextStatsOffset;

        DoAwb(pAwb->hAwb, ptAwbInput, &pAwb->tAwbOutput);

        result->Size = sizeof(ISP_AWB_RESULT);
        result->Change = 1;
        result->ColorTmp = pAwb->tAwbOutput.nColorTmp;
        result->R_gain = pAwb->tAwbOutput.tGain.nRgain;
        result->G_gain = pAwb->tAwbOutput.tGain.nGrgain;
        result->B_gain = pAwb->tAwbOutput.tGain.nBgain;

        tAwbSample.SizeX = pAwb->tAwbOutput.tBlock.u2BlkVaild_x;
        tAwbSample.SizeY = pAwb->tAwbOutput.tBlock.u2BlkVaild_y;
        if (ptAwbInput->tAWBDebug->AWB_DEBUG_LEVEL == 10)
            tAwbSample.IncRatio = 1;
        else
            tAwbSample.IncRatio = pAwb->tAwbOutput.tBlock.AccEnhanceRatio;
        MI_ISP_CUS3A_SetAWBSampling(pstCus3a->nDev, pstCus3a->nCh, &tAwbSample);
    }
}

int SigmaAwbCtrl(void *pdata, ISP_AWB_CTRL_CMD cmd, void *param)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAwbInfo_t *pAwb = &pstCus3a->tCusAwbInfo;
    MI_CUS3A_CtrlCmd_t *pstCus3aCtrlCmd = (MI_CUS3A_CtrlCmd_t *)param;

    if (cmd == ID_API_COMMON_REOPEN)
            return 0;

    if (pdata == NULL)
            return -1;

    if (param == NULL)
            return -1;

    if (pstCus3aCtrlCmd->u32Dir)
    {
        if (cmd == ID_API_ISP_DeBugLevel_AWB)
        {
            *(MI_S32 *)pstCus3aCtrlCmd->pData = pAwb->tAwbDbg.AWB_DEBUG_LEVEL;
            pstCus3aCtrlCmd->stApiHeader.s32Ret = 0;
        }
        else if (pAwb->hAwb)
        {
            pstCus3aCtrlCmd->stApiHeader.s32Ret =
                DrvAlgo_IF_ApiGet(cmd, NULL, pAwb->hAwb, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen,
                                   pstCus3aCtrlCmd->pData);
        }
        else
        {
            return -1;
        }
    }
    else
    {
        if (cmd == ID_API_ISP_DeBugLevel_AWB)
        {
            pAwb->tAwbDbg.AWB_DEBUG_LEVEL = *(MI_S32 *)pstCus3aCtrlCmd->pData;
            pstCus3aCtrlCmd->stApiHeader.s32Ret = 0;
        }
        else if (pAwb->hAwb)
        {
            pstCus3aCtrlCmd->stApiHeader.s32Ret =
                DrvAlgo_IF_ApiSet(cmd, NULL, pAwb->hAwb, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen,
                                   pstCus3aCtrlCmd->pData);
        }
        else
        {
            return -1;
        }
    }

    return 0;
}

int SigmaAfInit(void *pdata, ISP_AF_INIT_PARAM *pInitParam)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    ISP_AF_INFO tAfInput;

    tAfInput.Size = pInitParam->Size;
    tAfInput.pStats = NULL;
    tAfInput.CurPos = pInitParam->CurPos;
    tAfInput.MinPos = pInitParam->MinPos;
    tAfInput.MaxPos = pInitParam->MaxPos;

    pstCus3a->tCusAfInfo.hAf = NULL;
    memset(&pstCus3a->tCusAfInfo.tAfOutput, 0, sizeof(AfOutput_t));

    return _SigmaAfInit(pdata, &tAfInput);
}

int _SigmaAfInit(void *pdata, ISP_AF_INFO *pAfInput)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    AfInitParam_t tInitParam;
    AfInput_t tInput;
    AfOutput_t tOutput;

    tInitParam.nDev = pstCus3a->nDev;
    tInitParam.nCh = pstCus3a->nCh;
    tInitParam.InitPos = pAfInput->CurPos;
    tInitParam.MaxMotorPos = pAfInput->MaxPos;
    tInitParam.MinMotorPos = pAfInput->MinPos;
    tInitParam.MinMotorStep = 1;
    tInitParam.MaxMotorStep = pAfInput->MaxPos - pAfInput->MinPos;

    pstCus3a->tCusAfInfo.tAfDbg.AF_DEBUG_ENABLE_AF = 1;
    pstCus3a->tCusAfInfo.tAfDbg.AF_DEBUG_LEVEL = 0;

    tInput.af_stats = (IQ_ISP_AF_INFO_STATS *)pAfInput->pStats;
    tInput.fps = 30;
    tInput.CurPos = pAfInput->CurPos;
    tInput.tAFDebug = &pstCus3a->tCusAfInfo.tAfDbg;

    pstCus3a->tCusAfInfo.hAf = AfInit(NULL, &tInitParam, &tInput, &tOutput);

    return 0;
}

void SigmaAfRelease(void *pdata)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;

    if (pdata == NULL)
            return;

    if (pstCus3a->tCusAfInfo.hAf)
        AfRelease(pstCus3a->tCusAfInfo.hAf);
    pstCus3a->tCusAfInfo.hAf = NULL;
}

void SigmaAfRun(void *pdata, const ISP_AF_INFO *af_info, ISP_AF_RESULT *result)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    AfInput_t tInput;
    AfOutput_t tOutput;
    CusAfInfo_t *pAf = &pstCus3a->tCusAfInfo;

    memset(&tOutput, 0, sizeof(AfOutput_t));

    tInput.CurPos = af_info->CurPos;
    tInput.af_stats = (IQ_ISP_AF_INFO_STATS *)af_info->pStats;
    tInput.fps = 30;
    tInput.nCropSizeW = 0;
    tInput.nCropSizeH = 0;

    tInput.tAFDebug = &pAf->tAfDbg;

    DoAf(pAf->hAf, &tInput, &tOutput);

    result->Change = 1;
    result->NextPos = tOutput.FocusPos;
}

int SigmaAfCtrl(void *pdata, ISP_AF_CTRL_CMD cmd, void *param)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAfInfo_t *pAf = &pstCus3a->tCusAfInfo;
    MI_CUS3A_CtrlCmd_t *pstCus3aCtrlCmd = (MI_CUS3A_CtrlCmd_t *)param;

    if (cmd == ID_API_COMMON_REOPEN)
            return 0;

    if (pdata == NULL)
            return -1;

    if (param == NULL)
            return -1;

    if (pstCus3aCtrlCmd->u32Dir)
    {
        if (cmd == ID_API_ISP_DeBugLevel_AF)
        {
            *(MI_S32 *)pstCus3aCtrlCmd->pData = pAf->tAfDbg.AF_DEBUG_LEVEL;
            pstCus3aCtrlCmd->stApiHeader.s32Ret = 0;
        }
        else if (pAf->hAf)
        {
            pstCus3aCtrlCmd->stApiHeader.s32Ret =
                DrvAlgo_IF_ApiGet(cmd, NULL, NULL, pAf->hAf, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen,
                                   pstCus3aCtrlCmd->pData);
        }
        else
        {
            return -1;
        }
    }
    else
    {
        if (cmd == ID_API_ISP_DeBugLevel_AF)
        {
            pAf->tAfDbg.AF_DEBUG_LEVEL = *(MI_S32 *)pstCus3aCtrlCmd->pData;
            pstCus3aCtrlCmd->stApiHeader.s32Ret = 0;
        }
        else if (pAf->hAf)
        {
            pstCus3aCtrlCmd->stApiHeader.s32Ret =
                DrvAlgo_IF_ApiSet(cmd, NULL, NULL, pAf->hAf, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen,
                                   pstCus3aCtrlCmd->pData);
        }
        else
        {
            return -1;
        }
    }

    return 0;
}

int Sigma3AGetAeInterface(unsigned int nDev, unsigned int nCh, ISP_AE_INTERFACE *pAeIf)
{
    Cus3A_Priv_Data_t *pData;

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    pData = &g_tCus3APrivData[nDev][nCh];
    pData->nDev = nDev;
    pData->nCh = nCh;

    pAeIf->pdata = pData;
    pAeIf->init = SigmaAeInit;
    pAeIf->release = SigmaAeRelease;
    pAeIf->run = SigmaAeRun;
    pAeIf->ctrl = SigmaAeCtrl;
    return 0;
}

int Sigma3AGetAwbInterface(unsigned int nDev, unsigned int nCh, ISP_AWB_INTERFACE *pAwbIf)
{
    Cus3A_Priv_Data_t *pData;

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    pData = &g_tCus3APrivData[nDev][nCh];
    pData->nDev = nDev;
    pData->nCh = nCh;

    pAwbIf->pdata = pData;
    pAwbIf->init = SigmaAwbInit;
    pAwbIf->release = SigmaAwbRelease;
    pAwbIf->run = SigmaAwbRun;
    pAwbIf->ctrl = SigmaAwbCtrl;
    return 0;
}

int Sigma3AGetAfInterface(unsigned int nDev, unsigned int nCh, ISP_AF_INTERFACE *pAfIf)
{
    Cus3A_Priv_Data_t *pData;

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    pData = &g_tCus3APrivData[nDev][nCh];
    pData->nDev = nDev;
    pData->nCh = nCh;

    pAfIf->pdata = pData;
    pAfIf->init = SigmaAfInit;
    pAfIf->release = SigmaAfRelease;
    pAfIf->run = SigmaAfRun;
    pAfIf->ctrl = SigmaAfCtrl;
    return 0;
}
