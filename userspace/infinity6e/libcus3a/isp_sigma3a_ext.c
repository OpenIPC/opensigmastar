#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp.h"
#include "mi_isp_iq.h"
#include "mi_isp_api_id.h"
#include "isp_sigma3a_ext.h"
#include "isp_cus3a_if.h"
#include "ispalgo_types.h"
#include "sigma_isp_general.h"
#include "isp_3a_if.h"
#include "isp_cus3a_if_private.h"

MI_S32 Cus3A_SetIspApiData(MI_VPE_IspApiHeader_t *pCmd, void *pstData);
MI_S32 Cus3A_GetIspApiData(MI_VPE_IspApiHeader_t *pCmd, void *pstData);
int LoadIqFile(ISP_DBGBUF_HANDLE *pHandle, u32 nSensorID);
void FreeIqFile(ISP_DBGBUF_HANDLE *pHandle);
int SigmaAeInit(void *pdata, ISP_AE_INIT_PARAM *init_state);
void SigmaAeRelease(void *pdata);
void SigmaAeRun(void *pdata, const ISP_AE_INFO *info, ISP_AE_RESULT *result);
int SigmaAeCtrl(void *pdata, ISP_AE_CTRL_CMD cmd, void *param);
int SigmaAwbInit(void *pdata);
void SigmaAwbRelease(void *pdata);
void SigmaAwbRun(void *pdata, const ISP_AWB_INFO *info, ISP_AWB_RESULT *result);
int SigmaAwbCtrl(void *pdata, ISP_AWB_CTRL_CMD cmd, void *param);
int SigmaAfInit(void *pdata, ISP_AF_INIT_PARAM *pInitParam);
int _SigmaAfInit(void *pdata, ISP_AF_INFO *pAfInput);
void SigmaAfRelease(void *pdata);
void SigmaAfRun(void *pdata, const ISP_AF_INFO *af_info, ISP_AF_RESULT *result);
int SigmaAfCtrl(void *pdata, ISP_AF_CTRL_CMD cmd, void *param);
int Sigma3AGetAeInterface(unsigned int nCh, ISP_AE_INTERFACE *pAeIf);
int Sigma3AGetAwbInterface(unsigned int nCh, ISP_AWB_INTERFACE *pAwbIf);
int Sigma3AGetAfInterface(unsigned int nCh, ISP_AF_INTERFACE *pAfIf);

MI_S32 Cus3A_SetIspApiData(MI_VPE_IspApiHeader_t *pCmd, void *pstData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_U32 u32CtrlID = pCmd->u32CtrlID;
    MI_CUS3A_CtrlCmd_t tCus3aCtrlCmd;

    tCus3aCtrlCmd.u32Dir = 0;
    tCus3aCtrlCmd.stApiHeader.u32HeadSize = sizeof(MI_VPE_IspApiHeader_t);
    tCus3aCtrlCmd.stApiHeader.u32DataLen = pCmd->u32DataLen;
    tCus3aCtrlCmd.stApiHeader.u32CtrlID = pCmd->u32CtrlID;
    tCus3aCtrlCmd.stApiHeader.u32Channel = pCmd->u32Channel;
    tCus3aCtrlCmd.stApiHeader.s32Ret = 0;
    tCus3aCtrlCmd.pData = pstData;

    if ((u32CtrlID >= ID_API_ISP_AE_BASE && u32CtrlID <= ID_API_ISP_AF_END)
        || (u32CtrlID >= ID_API_CALIBRATION_20_BASE && u32CtrlID <= ID_API_CALIBRATION_20_END)
        || (u32CtrlID >= ID_API_PLUGIN_BASE && u32CtrlID <= ID_API_PLUGIN_END)
        || (u32CtrlID >= ID_API_DEBUG_LEVEL_BASE && u32CtrlID <= ID_API_DEBUG_LEVEL_END))
    {
        if (u32CtrlID >= ID_API_ISP_AE_BASE && u32CtrlID <= ID_API_ISP_AE_END)
        {
            if (Cus3A_ProcAeCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
        }
        else if (u32CtrlID >= ID_API_ISP_AWB_BASE && u32CtrlID <= ID_API_ISP_AWB_END)
        {
            if (Cus3A_ProcAwbCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
        }
        else if (u32CtrlID >= ID_API_ISP_AF_BASE && u32CtrlID <= ID_API_ISP_AF_END)
        {
            if (Cus3A_ProcAfCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
        }
        else if ((u32CtrlID >= ID_API_CALIBRATION_20_BASE && u32CtrlID <= ID_API_CALIBRATION_20_END)
                 || (u32CtrlID >= ID_API_PLUGIN_BASE && u32CtrlID <= ID_API_PLUGIN_END))
        {
            switch (u32CtrlID)
            {
                case ID_API_CALIBRATION_30_ApplyAWB:
                case ID_API_PLUGIN_WBCT:
                case ID_API_PLUGIN_AWBCTStats:
                case ID_API_PLUGIN_AWBHWStats:
                case ID_API_PLUGIN_CUR_WBCT:
                    if (Cus3A_ProcAwbCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
                default:
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
            }
        }
        else if (u32CtrlID >= ID_API_DEBUG_LEVEL_BASE && u32CtrlID <= ID_API_DEBUG_LEVEL_END)
        {
            switch (u32CtrlID)
            {
                case ID_API_ISP_DeBugLevel_AE:
                    if (Cus3A_ProcAeCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
                case ID_API_ISP_DeBugLevel_AWB:
                    if (Cus3A_ProcAwbCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
                case ID_API_ISP_DeBugLevel_AF:
                    if (Cus3A_ProcAfCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
                default:
                    break;
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 Cus3A_GetIspApiData(MI_VPE_IspApiHeader_t *pCmd, void *pstData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_U32 u32CtrlID = pCmd->u32CtrlID;
    MI_CUS3A_CtrlCmd_t tCus3aCtrlCmd;

    tCus3aCtrlCmd.u32Dir = 1;
    tCus3aCtrlCmd.stApiHeader.u32HeadSize = sizeof(MI_VPE_IspApiHeader_t);
    tCus3aCtrlCmd.stApiHeader.u32DataLen = pCmd->u32DataLen;
    tCus3aCtrlCmd.stApiHeader.u32CtrlID = pCmd->u32CtrlID;
    tCus3aCtrlCmd.stApiHeader.u32Channel = pCmd->u32Channel;
    tCus3aCtrlCmd.stApiHeader.s32Ret = 0;
    tCus3aCtrlCmd.pData = pstData;

    if ((u32CtrlID >= ID_API_ISP_AE_BASE && u32CtrlID <= ID_API_ISP_AF_END)
        || (u32CtrlID >= ID_API_CALIBRATION_20_BASE && u32CtrlID <= ID_API_CALIBRATION_20_END)
        || (u32CtrlID >= ID_API_PLUGIN_BASE && u32CtrlID <= ID_API_PLUGIN_END)
        || (u32CtrlID >= ID_API_DEBUG_LEVEL_BASE && u32CtrlID <= ID_API_DEBUG_LEVEL_END))
    {
        if (u32CtrlID >= ID_API_ISP_AE_BASE && u32CtrlID <= ID_API_ISP_AE_END)
        {
            if (Cus3A_ProcAeCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
        }
        else if (u32CtrlID >= ID_API_ISP_AWB_BASE && u32CtrlID <= ID_API_ISP_AWB_END)
        {
            if (Cus3A_ProcAwbCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
        }
        else if (u32CtrlID >= ID_API_ISP_AF_BASE && u32CtrlID <= ID_API_ISP_AF_END)
        {
            if (Cus3A_ProcAfCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
        }
        else if ((u32CtrlID >= ID_API_CALIBRATION_20_BASE && u32CtrlID <= ID_API_CALIBRATION_20_END)
                 || (u32CtrlID >= ID_API_PLUGIN_BASE && u32CtrlID <= ID_API_PLUGIN_END))
        {
            switch (u32CtrlID)
            {
                case ID_API_CALIBRATION_30_ApplyAWB:
                case ID_API_PLUGIN_WBCT:
                case ID_API_PLUGIN_AWBCTStats:
                case ID_API_PLUGIN_AWBHWStats:
                case ID_API_PLUGIN_CUR_WBCT:
                    if (Cus3A_ProcAwbCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
                default:
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
            }
        }
        else if (u32CtrlID >= ID_API_DEBUG_LEVEL_BASE && u32CtrlID <= ID_API_DEBUG_LEVEL_END)
        {
            switch (u32CtrlID)
            {
                case ID_API_ISP_DeBugLevel_AE:
                    if (Cus3A_ProcAeCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
                case ID_API_ISP_DeBugLevel_AWB:
                    if (Cus3A_ProcAwbCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
                case ID_API_ISP_DeBugLevel_AF:
                    if (Cus3A_ProcAfCtrl(pCmd->u32Channel, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    break;
                default:
                    break;
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    }

    return s32Ret;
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
    /* the algorithm keeps the address, and a get of the statistics from another thread reads it */
    AwbInput_t tAwbInput;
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
    unsigned int nCh;
    u8 prevHDRCtlMode;
} Cus3A_Priv_Data_t;

static Cus3A_Priv_Data_t g_tCus3APrivData[MAX_CUST_3A_CHINFO_NUM];

int LoadIqFile(ISP_DBGBUF_HANDLE *pHandle, u32 nSensorID)
{
    MI_ISP_ROOT_PATH_T tPath;
    char IspRoot[64];
    char FileName[128];
    FILE *fd;
    long int nFileSize;
    void *pFileBuf;
    int nRet;

    strcpy(IspRoot, "/config/iqfile");

    if (MI_ISP_GetIspRoot(0, &tPath) == MI_SUCCESS)
    {
        snprintf(IspRoot, sizeof(IspRoot), "%s", tPath.strIspRoot);
        printf("change isproot : %s\n", IspRoot);
    }

    sprintf(FileName, "%s/iqfile%d.bin", IspRoot, nSensorID);
    fd = fopen(FileName, "rb");
    if (fd == NULL)
    {
        *pHandle = NULL;
        printf("Failed to open IQ file %s.\n", FileName);
        return -1;
    }

    printf("Load iq file %s\n", FileName);

    fseek(fd, 0, SEEK_END);
    nFileSize = ftell(fd);
    fseek(fd, 0, SEEK_SET);
    pFileBuf = malloc(nFileSize);
    if (pFileBuf == NULL)
    {
        fclose(fd);
        return -1;
    }

    if (fread(pFileBuf, nFileSize, 1, fd) != 1)
        nFileSize = 0;
    fclose(fd);

    nRet = IspLoadIqCfg(pHandle, pFileBuf, nFileSize);

    free(pFileBuf);

    if (nRet != 0)
    {
        printf("Failed to load IQ file.\n");
        FreeIqFile(pHandle);
        return -1;
    }

    return nRet;
}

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
    {
        printf("ae_init error!!! NULL Pointer!!!\n");
        return -1;
    }

    printf("[sstar ae_init] isp_gain_max = 0x%x, sgl_min = 0x%x, sgl_max = 0x%x, sgs_min  0x%x, sgs_max = 0x%x\n",
                init_state->isp_gain_max, init_state->sensor_gain_min, init_state->sensor_gain_max,
                init_state->sensor_gainHDRShort_min, init_state->sensor_gainHDRShort_max);

    printf("[sstar ae_init], shl_min = %d us, shl_max = %d us, shl_step = %d us, shs_min = %d us, shs_max = %d us, shs_step = %d us\n",
                init_state->shutter_min, init_state->shutter_max, init_state->shutter_step,
                init_state->shutterHDRShort_min, init_state->shutterHDRShort_max, init_state->shutterHDRShort_step);

    printf("[sstar ae_init], FNum = %d, fps = %d\n", init_state->FNx10, init_state->fps);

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

    pAe->tAeOutput.FNx10 = 18;
    pAe->tAeOutput.CurYx10 = 100;
    pAe->tAeOutput.Shutter = 300;
    pAe->tAeOutput.SensorGain = 1024;
    pAe->tAeOutput.IspGain = 1024;
    pAe->tAeOutput.ShutterHDR = 30;
    pAe->tAeOutput.SensorGainHDR = 1024;
    pAe->tAeOutput.IspGainHDR = 1024;

    if (LoadIqFile(&CfgHandle, 0) < 0)
    {
        CamOsPrintf("[sstar ae_init] no IQ file, AE not started\n");
        pAe->hAe = NULL;
        return -1;
    }
    pAe->hAe = AeInit(CfgHandle, &tAeInit, &tAeInput, &pAe->tAeOutput);
    FreeIqFile(&CfgHandle);

    pstCus3a->nAeFrameCnt = 0;

    return 0;
}

void SigmaAeRelease(void *pdata)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;

    if (pdata == NULL)
    {
        printf("ae_release error!!! NULL Pointer!!!\n");
        return;
    }

    if (pstCus3a->tCusAeInfo.hAe)
    {
        AeRelease(pstCus3a->tCusAeInfo.hAe);
        pstCus3a->tCusAeInfo.hAe = NULL;
    }
}

static int SigmaAeConversion(CusAeInfo_t *pAe, u32 nCh)
{
    CusAEInitParam_t tCusAeInitParam;
    AeInitParam_t tAeInit;
    MI_S32 nRet;

    if (pAe->hAe == NULL)
        return -1;

    nRet = MI_ISP_CUS3A_GetAeInitStatus(nCh, &tCusAeInitParam);
    if (nRet != MI_SUCCESS)
        return -1;

    memset(&tAeInit, 0, sizeof(tAeInit));
    tAeInit.Size = sizeof(AeInitParam_t);
    tAeInit.shutter = tCusAeInitParam.shutter;
    tAeInit.shutter_step = tCusAeInitParam.shutter_step;
    tAeInit.shutter_min = tCusAeInitParam.shutter_min;
    tAeInit.shutter_max = tCusAeInitParam.shutter_max;
    tAeInit.sensor_gain = tCusAeInitParam.sensor_gain;
    tAeInit.sensor_gain_min = tCusAeInitParam.sensor_gain_min;
    tAeInit.sensor_gain_max = tCusAeInitParam.sensor_gain_max;
    tAeInit.shutterHDRShort_step = tCusAeInitParam.shutterHDRShort_step;
    tAeInit.shutterHDRShort_min = tCusAeInitParam.shutterHDRShort_min;
    tAeInit.shutterHDRShort_max = tCusAeInitParam.shutterHDRShort_max;
    tAeInit.sensor_gainHDRShort_min = tCusAeInitParam.sensor_gainHDRShort_min;
    tAeInit.sensor_gainHDRShort_max = tCusAeInitParam.sensor_gainHDRShort_max;
    tAeInit.isp_gain = tCusAeInitParam.isp_gain;
    tAeInit.isp_gain_max = tCusAeInitParam.isp_gain_max;
    tAeInit.FNx10 = tCusAeInitParam.FNx10;
    tAeInit.fps = tCusAeInitParam.fps;
    AeInitParamConversion(pAe->hAe, &tAeInit);

    return 0;
}

void SigmaAeRun(void *pdata, const ISP_AE_INFO *info, ISP_AE_RESULT *result)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAeInfo_t *pAe = &pstCus3a->tCusAeInfo;
    AeInput_t tAeInput;
    AeInput_t *ptAeInput = &tAeInput;

    if (pdata == NULL || info == NULL)
    {
        printf("ae_run error!!! NULL Pointer!!! pdata=0x%X, info=0x%X\n", (u32)pdata, (u32)info);
        return;
    }

    result->Size = sizeof(ISP_AE_RESULT);
    result->Change = 0;
    result->u4BVx16384 = pAe->tAeOutput.i4BVx16384;
    result->HdrRatio = 0;
    result->Shutter = pAe->tAeOutput.Shutter;
    result->SensorGain = pAe->tAeOutput.SensorGain;
    result->IspGain = pAe->tAeOutput.IspGain;
    result->ShutterHdrShort = pAe->tAeOutput.ShutterHDR;
    result->SensorGainHdrShort = pAe->tAeOutput.SensorGainHDR;
    result->IspGainHdrShort = pAe->tAeOutput.IspGainHDR;
    result->AvgY = pAe->tAeOutput.CurYx10 / 10;

    if ((info->HDRCtlMode != 0) != pstCus3a->prevHDRCtlMode)
    {
        SigmaAeConversion(pAe, pstCus3a->nCh);
        pstCus3a->prevHDRCtlMode = (info->HDRCtlMode != 0);
    }

    if ((pstCus3a->nAeFrameCnt++ % 1) == 0 && pAe->hAe)
    {
        ptAeInput->AvgBlkX = info->AvgBlkX;
        ptAeInput->AvgBlkY = info->AvgBlkY;
        ptAeInput->PreAvgYx10 = info->PreAvgY * 10;
        ptAeInput->Shutter = info->Shutter;
        ptAeInput->SensorGain = info->SensorGain;
        ptAeInput->IspGain = info->IspGain;
        ptAeInput->ShutterHDR = info->ShutterHDRShort;
        ptAeInput->SensorGainHDR = info->SensorGainHDRShort;
        ptAeInput->IspGainHDR = info->IspGainHDRShort;

        ptAeInput->Size = sizeof(AeInput_t);
        ptAeInput->avgs = (ISPAESample_t *)info->avgs;
        ptAeInput->avgs1 = NULL;
        ptAeInput->hist1 = (ISPHistX_t *)info->hist1;
        ptAeInput->hist2 = (ISPHistX_t *)info->hist2;

        ptAeInput->tAEDebug = &pAe->tAeDbg;

        ptAeInput->PreCurYx10 = pAe->tAeOutput.CurYx10;
        ptAeInput->HDRMode = info->HDRCtlMode;

        ptAeInput->CurFPS = info->CurFPS;
        ptAeInput->FNx10 = info->FNx10;

        ptAeInput->histIR = (ISPHistIR_t *)info->histIR;

        if (ptAeInput->FNx10 == 0)
        {
            ptAeInput->FNx10 = 18;
        }

        DoAe(pAe->hAe, ptAeInput, &pAe->tAeOutput);

        result->Size = sizeof(ISP_AE_RESULT);
        result->Change = pAe->tAeOutput.Change;
        result->u4BVx16384 = pAe->tAeOutput.i4BVx16384;
        result->HdrRatio = 0;
        result->ShutterHdrShort = pAe->tAeOutput.ShutterHDR;
        result->Shutter = pAe->tAeOutput.Shutter;
        result->IspGain = pAe->tAeOutput.IspGain;
        result->SensorGain = pAe->tAeOutput.SensorGain;
        result->SensorGainHdrShort = pAe->tAeOutput.SensorGainHDR;
        result->IspGainHdrShort = pAe->tAeOutput.IspGainHDR;
        result->AvgY = pAe->tAeOutput.AvgYx10 / 10;

        result->FNx10 = pAe->tAeOutput.FNx10;
        result->DebandFPS = pAe->tAeOutput.DebandFPS;
        result->WeightY = pAe->tAeOutput.CurY1x10 / 10;
    }
}

int SigmaAeCtrl(void *pdata, ISP_AE_CTRL_CMD cmd, void *param)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAeInfo_t *pAe = &pstCus3a->tCusAeInfo;
    MI_CUS3A_CtrlCmd_t *pstCus3aCtrlCmd = (MI_CUS3A_CtrlCmd_t *)param;

    if (pdata == NULL)
    {
        printf("ae_ctrl pdata error!!! NULL Pointer!!!\n");
        return -1;
    }

    if (param == NULL)
    {
        printf("ae_ctrl param error!!! NULL Pointer!!!\n");
        return -1;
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
            pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiGet(cmd, pAe->hAe, NULL, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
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
            pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiSet(cmd, pAe->hAe, NULL, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
        }
        else
        {
            return -1;
        }
    }

    return 0;
}

int SigmaAwbInit(void *pdata)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    AwbInput_t *ptAwbInput = &pstCus3a->tCusAwbInfo.tAwbInput;
    ISP_DBGBUF_HANDLE CfgHandle = NULL;

    pstCus3a->tCusAwbInfo.tAwbDbg.AWB_DEBUG_AWB_ENABLE = 1;
    pstCus3a->tCusAwbInfo.tAwbDbg.AWB_DEBUG_LEVEL = 0;

    memset(ptAwbInput, 0, sizeof(AwbInput_t));
    ptAwbInput->InitRgain = 1024;
    ptAwbInput->InitGgain = 1024;
    ptAwbInput->InitBgain = 1024;

    if (LoadIqFile(&CfgHandle, 0) < 0)
    {
        CamOsPrintf("[sstar awb_init] no IQ file, AWB not started\n");
        pstCus3a->tCusAwbInfo.hAwb = NULL;
        return -1;
    }
    pstCus3a->tCusAwbInfo.hAwb = AwbInit(CfgHandle, ptAwbInput, &pstCus3a->tCusAwbInfo.tAwbOutput);
    FreeIqFile(&CfgHandle);

    pstCus3a->nAwbFrameCnt = 0;

    return 0;
}

void SigmaAwbRelease(void *pdata)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;

    if (pdata == NULL)
    {
        printf("awb_release error!!! NULL Pointer!!!\n");
        return;
    }

    if (pstCus3a->tCusAwbInfo.hAwb)
    {
        AwbRelease(pstCus3a->tCusAwbInfo.hAwb);
        pstCus3a->tCusAwbInfo.hAwb = NULL;
    }
}

void SigmaAwbRun(void *pdata, const ISP_AWB_INFO *info, ISP_AWB_RESULT *result)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAeInfo_t *pAe = &pstCus3a->tCusAeInfo;
    CusAwbInfo_t *pAwb = &pstCus3a->tCusAwbInfo;
    AwbInput_t *ptAwbInput = &pAwb->tAwbInput;

    result->Size = sizeof(ISP_AWB_RESULT);
    result->Change = 0;

    result->ColorTmp = pAwb->tAwbOutput.nColorTmp;
    result->R_gain = pAwb->tAwbOutput.tGain.nRgain;
    result->G_gain = pAwb->tAwbOutput.tGain.nGrgain;
    result->B_gain = pAwb->tAwbOutput.tGain.nBgain;

    if ((pstCus3a->nAwbFrameCnt++ % 3) == 0 && pAwb->hAwb)
    {
        ptAwbInput->nSize = sizeof(AwbInput_t);

        ptAwbInput->tBlock.u2BlkNum_x = 128;
        ptAwbInput->tBlock.u2BlkNum_y = 90;
        ptAwbInput->tBlock.u2BlkVaild_x = 4;
        ptAwbInput->tBlock.u2BlkVaild_y = 2;
        ptAwbInput->tBlock.u2BlkValidLowLux_x = 10;
        ptAwbInput->tBlock.u2BlkValidLowLux_y = 8;
        ptAwbInput->tCrop.x_start = 1;
        ptAwbInput->tCrop.y_start = 1;
        ptAwbInput->tCrop.width = 1920;
        ptAwbInput->tCrop.height = 1080;
        ptAwbInput->pAwbStatis = (IspAwbStatis_t *)info->avgs;
        ptAwbInput->tAWBDebug = &pAwb->tAwbDbg;

        ptAwbInput->nColorToGrayFlag = 0;
        ptAwbInput->nGrayToColorFlag = 0;

        ptAwbInput->nFrameCount = pstCus3a->nAwbFrameCnt;

        ptAwbInput->HDRMode = info->HDRMode;
        ptAwbInput->pAwbStatisShort = (IspAwbStatis_t *)info->pAwbStatisShort;

        ptAwbInput->nBV = info->u4BVx16384;
        ptAwbInput->CurYx10 = info->WeightY;

        DoAwb(pAwb->hAwb, ptAwbInput, &pAwb->tAwbOutput);

        result->Size = sizeof(ISP_AWB_RESULT);
        result->Change = 1;
        result->ColorTmp = pAwb->tAwbOutput.nColorTmp;
        result->R_gain = pAwb->tAwbOutput.tGain.nRgain;
        result->G_gain = pAwb->tAwbOutput.tGain.nGrgain;
        result->B_gain = pAwb->tAwbOutput.tGain.nBgain;
    }
}

int SigmaAwbCtrl(void *pdata, ISP_AWB_CTRL_CMD cmd, void *param)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAwbInfo_t *pAwb = &pstCus3a->tCusAwbInfo;
    MI_CUS3A_CtrlCmd_t *pstCus3aCtrlCmd = (MI_CUS3A_CtrlCmd_t *)param;

    if (pdata == NULL)
    {
        printf("awb_ctrl pdata error!!! NULL Pointer!!!\n");
        return -1;
    }

    if (param == NULL)
    {
        printf("awb_ctrl param error!!! NULL Pointer!!!\n");
        return -1;
    }

    if (pstCus3aCtrlCmd->u32Dir)
    {
        if (cmd == ID_API_ISP_DeBugLevel_AWB)
        {
            *(MI_S32 *)pstCus3aCtrlCmd->pData = pAwb->tAwbDbg.AWB_DEBUG_LEVEL;
            pstCus3aCtrlCmd->stApiHeader.s32Ret = 0;
        }
        else if (pAwb->hAwb)
        {
            pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiGet(cmd, NULL, pAwb->hAwb, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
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
            pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiSet(cmd, NULL, pAwb->hAwb, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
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

    pstCus3a->tCusAfInfo.hAf = NULL;
    memset(&pstCus3a->tCusAfInfo.tAfOutput, 0, sizeof(AfOutput_t));

    return 0;
}

int _SigmaAfInit(void *pdata, ISP_AF_INFO *pAfInput)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    AfInitParam_t tInitParam;
    AfInput_t tInput;
    AfOutput_t tOutput;

    printf("************ af_init **********\n");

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

    MI_ISP_CUS3A_SetAFRoiMode(0, (CusAFRoiMode_t *)&tOutput.af_roimode);
    for (int n = 0; n < 16; n++)
    {
        MI_ISP_CUS3A_SetAFWindow(0, (CusAFWin_t *)&tOutput.af_win[n]);
    }
    MI_ISP_CUS3A_SetAFFilter_Geo(0, (CusAFFilter_Geo_t *)&tOutput.af_filter);
    MI_ISP_CUS3A_SetAFFilterSq(0, (CusAFFilterSq_t *)&tOutput.af_filtersq);

    return 0;
}

void SigmaAfRelease(void *pdata)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;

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

    if (pAf->hAf == NULL)
    {
        _SigmaAfInit(pdata, (ISP_AF_INFO *)af_info);
    }

    tInput.CurPos = af_info->CurPos;
    tInput.af_stats = (IQ_ISP_AF_INFO_STATS *)af_info->pStats;
    tInput.fps = 30;
    tInput.nCropSizeW = 0;
    tInput.nCropSizeH = 0;

    tInput.tAFDebug = &pAf->tAfDbg;

    DoAf(pAf->hAf, &tInput, &tOutput);

    result->Change = 1;
    result->NextPos = tOutput.FocusPos;

    if (tOutput.Change_WinInfo)
    {
        result->ChangeParam = tOutput.Change_WinInfo;
        memcpy(&result->ROIMode, &tOutput.af_roimode, sizeof(tOutput.af_roimode));
        memcpy(result->Window, tOutput.af_win, sizeof(tOutput.af_win));
        memcpy(&result->Filter, &tOutput.af_filter, sizeof(tOutput.af_filter));
        memcpy(&result->FilterSq, &tOutput.af_filtersq, sizeof(tOutput.af_filtersq));
    }
    else
    {
        result->ChangeParam = 0;
    }
}

int SigmaAfCtrl(void *pdata, ISP_AF_CTRL_CMD cmd, void *param)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAfInfo_t *pAf = &pstCus3a->tCusAfInfo;
    MI_CUS3A_CtrlCmd_t *pstCus3aCtrlCmd = (MI_CUS3A_CtrlCmd_t *)param;

    if (pdata == NULL)
    {
        printf("ae_ctrl pdata error!!! NULL Pointer!!!\n");
        return -1;
    }

    if (param == NULL)
    {
        printf("af_ctrl param error!!! NULL Pointer!!!\n");
        return -1;
    }

    if (pstCus3aCtrlCmd->u32Dir)
    {
        if (cmd == ID_API_ISP_DeBugLevel_AF)
        {
            *(MI_S32 *)pstCus3aCtrlCmd->pData = pAf->tAfDbg.AF_DEBUG_LEVEL;
            pstCus3aCtrlCmd->stApiHeader.s32Ret = 0;
        }
        else if (pAf->hAf)
        {
            pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiGet(cmd, NULL, NULL, pAf->hAf, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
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
            pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiSet(cmd, NULL, NULL, pAf->hAf, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
        }
        else
        {
            return -1;
        }
    }

    return 0;
}

int Sigma3AGetAeInterface(unsigned int nCh, ISP_AE_INTERFACE *pAeIf)
{
    Cus3A_Priv_Data_t *pData;

    pData = &g_tCus3APrivData[nCh];
    pData->nCh = nCh;

    pAeIf->ctrl = SigmaAeCtrl;
    pAeIf->pdata = pData;
    pAeIf->init = SigmaAeInit;
    pAeIf->release = SigmaAeRelease;
    pAeIf->run = SigmaAeRun;
    return 0;
}

int Sigma3AGetAwbInterface(unsigned int nCh, ISP_AWB_INTERFACE *pAwbIf)
{
    Cus3A_Priv_Data_t *pData;

    pData = &g_tCus3APrivData[nCh];

    pAwbIf->ctrl = SigmaAwbCtrl;
    pAwbIf->pdata = pData;
    pAwbIf->init = SigmaAwbInit;
    pAwbIf->release = SigmaAwbRelease;
    pAwbIf->run = SigmaAwbRun;
    return 0;
}

int Sigma3AGetAfInterface(unsigned int nCh, ISP_AF_INTERFACE *pAfIf)
{
    Cus3A_Priv_Data_t *pData;

    pData = &g_tCus3APrivData[nCh];

    pAfIf->ctrl = SigmaAfCtrl;
    pAfIf->pdata = pData;
    pAfIf->init = SigmaAfInit;
    pAfIf->release = SigmaAfRelease;
    pAfIf->run = SigmaAfRun;
    return 0;
}
