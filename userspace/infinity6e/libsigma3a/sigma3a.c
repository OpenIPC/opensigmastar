#include <stdio.h>
#include <stdlib.h>
#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "isp_cus3a_if.h"
#include "isp_3a_if.h"
#include "isp_sigma3a_ext.h"
#include "mi_isp.h"

int LoadIqFile(ISP_DBGBUF_HANDLE *pHandle, u32 nSensorID);
void FreeIqFile(ISP_DBGBUF_HANDLE *pHandle);
int SigmaAeCtrl(void *pdata, ISP_AE_CTRL_CMD cmd, void *param);
int SigmaAwbCtrl(void *pdata, ISP_AWB_CTRL_CMD cmd, void *param);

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
    CusAeInfo_t tCusAeInfo;
    CusAwbInfo_t tCusAwbInfo;
} Cus3A_Priv_Data_t;

static Cus3A_Priv_Data_t g_tCus3APrivData[4];

int LoadIqFile(ISP_DBGBUF_HANDLE *pHandle, u32 nSensorID)
{
    char FileName[64];
    FILE *fd;
    long nFileSize;
    void *pFileBuf;
    int nRet;

    sprintf(FileName, "/config/iqfile/iqfile%d.bin", nSensorID);
    fd = fopen(FileName, "rb");
    if (fd == NULL)
    {
        return -1;
    }

    fseek(fd, 0, SEEK_END);
    nFileSize = ftell(fd);
    fseek(fd, 0, SEEK_SET);
    pFileBuf = malloc(nFileSize);
    if (pFileBuf == NULL)
    {
        fclose(fd);
        return -1;
    }

    fread(pFileBuf, nFileSize, 1, fd);
    fclose(fd);

    nRet = IspLoadIqCfg(pHandle, pFileBuf, nFileSize);
    free(pFileBuf);
    if (nRet != 0)
    {
        printf("Failed to load IQ file.\n");
        return -1;
    }

    printf("Iqfile %s, size %ld bytes ,has been loaded.\n", FileName, nFileSize);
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

    printf("[ae_init] isp_gain_max = 0x%x, sgl_min = 0x%x, sgl_max = 0x%x, sgs_min  0x%x, sgs_max = 0x%x\n",
           init_state->isp_gain_max, init_state->sensor_gain_min, init_state->sensor_gain_max,
           init_state->sensor_gainHDRShort_min, init_state->sensor_gainHDRShort_max);
    printf("[ae_init], shl_min = %d us, shl_max = %d us, shl_step = %d us, shs_min = %d us, shs_max = %d us, shs_step "
           "= %d us\n",
           init_state->shutter_min, init_state->shutter_max, init_state->shutter_step, init_state->shutterHDRShort_min,
           init_state->shutterHDRShort_max, init_state->shutterHDRShort_step);

    tAeInit.FNx10           = init_state->FNx10;
    tAeInit.Size            = sizeof(AeInitParam_t);
    tAeInit.fps             = init_state->fps;
    tAeInit.isp_gain        = init_state->isp_gain;
    tAeInit.isp_gain_max    = init_state->isp_gain_max;
    tAeInit.sensor_gain     = init_state->sensor_gain;
    tAeInit.sensor_gain_min = 1024;
    tAeInit.sensor_gain_max = init_state->sensor_gain_max;
    tAeInit.sensor_id[0]    = init_state->sensor_id[0];
    tAeInit.shutter         = init_state->shutter;
    tAeInit.shutter_min     = init_state->shutter_min;
    tAeInit.shutter_max     = init_state->shutter_max;
    tAeInit.shutter_step    = init_state->shutter_step;

    pAe->tAeDbg.AE_DEBUG_ENABLE_AE = 1;
    pAe->tAeDbg.AE_DEBUG_LEVEL     = 0;

    tAeInput.tAEDebug = &pAe->tAeDbg;
    tAeInput.AvgBlkX  = init_state->AvgBlkX;
    tAeInput.AvgBlkY  = init_state->AvgBlkY;

    pAe->tAeOutput.FNx10         = 18;
    pAe->tAeOutput.CurYx10       = 100;
    pAe->tAeOutput.Shutter       = 300;
    pAe->tAeOutput.SensorGain    = 1024;
    pAe->tAeOutput.IspGain       = 1024;
    pAe->tAeOutput.ShutterHDR    = 30;
    pAe->tAeOutput.SensorGainHDR = 1024;
    pAe->tAeOutput.IspGainHDR    = 1024;

    LoadIqFile(&CfgHandle, 0);
    pAe->hAe = AeInit(CfgHandle, &tAeInit, &tAeInput, &pAe->tAeOutput);
    FreeIqFile(&CfgHandle);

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

    AeRelease(pstCus3a->tCusAeInfo.hAe);
    printf("************* ae_release *************\n");
}

void SigmaAeRun(void *pdata, const ISP_AE_INFO *info, ISP_AE_RESULT *result)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAeInfo_t *pAe = &pstCus3a->tCusAeInfo;
    AeInput_t tAeInput;
    AeInput_t *ptAeInput = &tAeInput;
    int period = 1;
    static unsigned int fcount = 0;

    if (pdata == NULL || info == NULL)
    {
        printf("ae_run error!!! NULL Pointer!!! pdata=0x%X, info=0x%X\n", (unsigned int)pdata, (unsigned int)info);
        return;
    }

    result->Size               = sizeof(ISP_AE_RESULT);
    result->Change             = 0;
    result->u4BVx16384         = pAe->tAeOutput.i4BVx16384;
    result->HdrRatio           = 0;
    result->Shutter            = pAe->tAeOutput.Shutter;
    result->SensorGain         = pAe->tAeOutput.SensorGain;
    result->IspGain            = pAe->tAeOutput.IspGain;
    result->ShutterHdrShort    = pAe->tAeOutput.ShutterHDR;
    result->SensorGainHdrShort = pAe->tAeOutput.SensorGainHDR;
    result->IspGainHdrShort    = pAe->tAeOutput.IspGainHDR;
    result->AvgY               = pAe->tAeOutput.CurYx10 / 10;

    fcount++;
    if ((fcount % period) == 0)
    {
        ptAeInput->AvgBlkX       = info->AvgBlkX;
        ptAeInput->AvgBlkY       = info->AvgBlkY;
        ptAeInput->PreAvgYx10    = info->PreAvgY * 10;
        ptAeInput->Shutter       = info->Shutter;
        ptAeInput->SensorGain    = info->SensorGain;
        ptAeInput->IspGain       = info->IspGain;
        ptAeInput->ShutterHDR    = info->ShutterHDRShort;
        ptAeInput->SensorGainHDR = info->SensorGainHDRShort;
        ptAeInput->IspGainHDR    = info->IspGainHDRShort;
        ptAeInput->Size          = sizeof(AeInput_t);
        ptAeInput->avgs          = (ISPAESample_t *)info->avgs;
        ptAeInput->avgs1         = NULL;
        ptAeInput->hist1         = (ISPHistX_t *)info->hist1;
        ptAeInput->hist2         = (ISPHistX_t *)info->hist2;
        ptAeInput->tAEDebug      = &pAe->tAeDbg;
        ptAeInput->PreCurYx10    = pAe->tAeOutput.CurYx10;
        ptAeInput->HDRMode       = info->HDRCtlMode;
        ptAeInput->CurFPS        = info->CurFPS;
        ptAeInput->FNx10         = info->FNx10;

        DoAe(pAe->hAe, ptAeInput, &pAe->tAeOutput);

        result->Size               = sizeof(ISP_AE_RESULT);
        result->Change             = pAe->tAeOutput.Change;
        result->u4BVx16384         = pAe->tAeOutput.i4BVx16384;
        result->HdrRatio           = 0;
        result->ShutterHdrShort    = pAe->tAeOutput.ShutterHDR;
        result->Shutter            = pAe->tAeOutput.Shutter;
        result->IspGain            = pAe->tAeOutput.IspGain;
        result->SensorGain         = pAe->tAeOutput.SensorGain;
        result->SensorGainHdrShort = pAe->tAeOutput.SensorGainHDR;
        result->IspGainHdrShort    = pAe->tAeOutput.IspGainHDR;
        result->AvgY               = pAe->tAeOutput.AvgYx10 / 10;
        result->FNx10              = pAe->tAeOutput.FNx10;
        result->DebandFPS          = pAe->tAeOutput.DebandFPS;
        result->WeightY            = pAe->tAeOutput.CurY1x10 / 10;
    }
}

inline int SigmaAeCtrl(void *pdata, ISP_AE_CTRL_CMD cmd, void *param)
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

    printf("[ae_ctrl] CtrlID = %d, Dir = %d\n", cmd, pstCus3aCtrlCmd->u32Dir);
    if (pstCus3aCtrlCmd->u32Dir)
    {
        pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiGet(
            cmd, pAe->hAe, NULL, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
    }
    else
    {
        pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiSet(
            cmd, pAe->hAe, NULL, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
    }

    return 0;
}

int SigmaAwbInit(void *pdata)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    AwbInput_t *ptAwbInput = &pstCus3a->tCusAwbInfo.tAwbInput;
    ISP_DBGBUF_HANDLE CfgHandle = NULL;

    pstCus3a->tCusAwbInfo.tAwbDbg.AWB_DEBUG_AWB_ENABLE = 1;
    pstCus3a->tCusAwbInfo.tAwbDbg.AWB_DEBUG_LEVEL      = 0;
    ptAwbInput->pAwbStatis                             = NULL;
    ptAwbInput->tAWBDebug                              = &pstCus3a->tCusAwbInfo.tAwbDbg;

    LoadIqFile(&CfgHandle, 0);
    pstCus3a->tCusAwbInfo.hAwb = AwbInit(CfgHandle, ptAwbInput, &pstCus3a->tCusAwbInfo.tAwbOutput);
    FreeIqFile(&CfgHandle);

    printf("************ awb_init **********\n");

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

    AwbRelease(pstCus3a->tCusAwbInfo.hAwb);
    printf("************ awb_release **********\n");
}

void SigmaAwbRun(void *pdata, const ISP_AWB_INFO *info, ISP_AWB_RESULT *result)
{
    Cus3A_Priv_Data_t *pstCus3a = (Cus3A_Priv_Data_t *)pdata;
    CusAeInfo_t *pAe = &pstCus3a->tCusAeInfo;
    CusAwbInfo_t *pAwb = &pstCus3a->tCusAwbInfo;
    AwbInput_t *ptAwbInput = &pAwb->tAwbInput;
    int period = 3;
    static unsigned int fcount = 0;

    result->Size     = sizeof(ISP_AWB_RESULT);
    result->Change   = 0;
    result->ColorTmp = pAwb->tAwbOutput.nColorTmp;
    result->R_gain   = pAwb->tAwbOutput.tGain.nRgain;
    result->G_gain   = pAwb->tAwbOutput.tGain.nGrgain;
    result->B_gain   = pAwb->tAwbOutput.tGain.nBgain;

    if ((fcount++ % period) == 0)
    {
        ptAwbInput->nSize = sizeof(AwbInput_t);

        ptAwbInput->tBlock.u2BlkNum_x         = 128;
        ptAwbInput->tBlock.u2BlkNum_y         = 90;
        ptAwbInput->tBlock.u2BlkVaild_x       = 4;
        ptAwbInput->tBlock.u2BlkVaild_y       = 2;
        ptAwbInput->tBlock.u2BlkValidLowLux_x = 10;
        ptAwbInput->tBlock.u2BlkValidLowLux_y = 8;
        ptAwbInput->tCrop.x_start             = 1;
        ptAwbInput->tCrop.y_start             = 1;
        ptAwbInput->tCrop.width               = 1920;
        ptAwbInput->tCrop.height              = 1080;
        ptAwbInput->pAwbStatis                = (IspAwbStatis_t *)info->avgs;
        ptAwbInput->tAWBDebug                 = &pAwb->tAwbDbg;

        ptAwbInput->nColorToGrayFlag = 0;
        ptAwbInput->nGrayToColorFlag = 0;

        ptAwbInput->nFrameCount     = fcount;
        ptAwbInput->HDRMode         = info->HDRMode;
        ptAwbInput->pAwbStatisShort = (IspAwbStatis_t *)info->pAwbStatisShort;
        ptAwbInput->nBV             = info->u4BVx16384;
        ptAwbInput->CurYx10         = info->WeightY;

        DoAwb(pAwb->hAwb, ptAwbInput, &pAwb->tAwbOutput);

        result->Size     = sizeof(ISP_AWB_RESULT);
        result->Change   = 1;
        result->ColorTmp = pAwb->tAwbOutput.nColorTmp;
        result->R_gain   = pAwb->tAwbOutput.tGain.nRgain;
        result->G_gain   = pAwb->tAwbOutput.tGain.nGrgain;
        result->B_gain   = pAwb->tAwbOutput.tGain.nBgain;
    }
}

inline int SigmaAwbCtrl(void *pdata, ISP_AWB_CTRL_CMD cmd, void *param)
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

    printf("[awb_ctrl] CtrlID = %d, Dir = %d\n", cmd, pstCus3aCtrlCmd->u32Dir);
    if (pstCus3aCtrlCmd->u32Dir)
    {
        pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiGet(
            cmd, NULL, pAwb->hAwb, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
    }
    else
    {
        pstCus3aCtrlCmd->stApiHeader.s32Ret = DrvAlgo_IF_ApiSet(
            cmd, NULL, pAwb->hAwb, NULL, NULL, pstCus3aCtrlCmd->stApiHeader.u32DataLen, pstCus3aCtrlCmd->pData);
    }

    return 0;
}

int SigmaAfInit(void *pdata, ISP_AF_INIT_PARAM *param)
{
    MI_U32 u32ch = 0;
    MI_U8 u8win_idx;
    CusAFRoiMode_t taf_roimode;

    printf("************ af_init **********\n");

    taf_roimode.mode                      = AF_ROI_MODE_NORMAL;
    taf_roimode.u32_vertical_block_number = 1;
    MI_ISP_CUS3A_SetAFRoiMode(u32ch, &taf_roimode);

    static CusAFWin_t afwin[16] = {
        {0, {0, 0, 255, 255}},       {1, {256, 0, 511, 255}},     {2, {512, 0, 767, 255}},
        {3, {768, 0, 1023, 255}},    {4, {0, 256, 255, 511}},     {5, {256, 256, 511, 511}},
        {6, {512, 256, 767, 511}},   {7, {768, 256, 1023, 511}},  {8, {0, 512, 255, 767}},
        {9, {256, 512, 511, 767}},   {10, {512, 512, 767, 767}},  {11, {768, 512, 1023, 767}},
        {12, {0, 768, 255, 1023}},   {13, {256, 768, 511, 1023}}, {14, {512, 768, 767, 1023}},
        {15, {768, 768, 1023, 1023}},
    };

    for (u8win_idx = 0; u8win_idx < 16; u8win_idx++)
    {
        MI_ISP_CUS3A_SetAFWindow(u32ch, &afwin[u8win_idx]);
    }

    static CusAFFilter_t affilter = {
        63, 1150, 63, 237, 48, 0, 320, 0, 1023,
        63, 1150, 63, 65,  55, 0, 320, 0, 1023,
        0,  0,    0,  0,   0,  0,
        0,  0,    0,  0,   0,  0,
        0,  0,    0,  0,   0,  0,
        0,  0,    0,  0,   0,  0,
    };

    MI_ISP_CUS3A_SetAFFilter(u32ch, &affilter);

    return 0;
}

void SigmaAfRelease(void *pdata)
{
    printf("************ af_release **********\n");
}

void SigmaAfRun(void *pdata, const ISP_AF_INFO *af_info, ISP_AF_RESULT *result)
{
}

int SigmaAfCtrl(void *pdata, ISP_AF_CTRL_CMD cmd, void *param)
{
    return 0;
}

int Sigma3AGetAeInterface(unsigned int nCh, ISP_AE_INTERFACE *pAeIf)
{
    pAeIf->ctrl    = SigmaAeCtrl;
    pAeIf->pdata   = &g_tCus3APrivData[nCh];
    pAeIf->init    = SigmaAeInit;
    pAeIf->release = SigmaAeRelease;
    pAeIf->run     = SigmaAeRun;

    return 0;
}

int Sigma3AGetAwbInterface(unsigned int nCh, ISP_AWB_INTERFACE *pAwbIf)
{
    pAwbIf->ctrl    = SigmaAwbCtrl;
    pAwbIf->pdata   = &g_tCus3APrivData[nCh];
    pAwbIf->init    = SigmaAwbInit;
    pAwbIf->release = SigmaAwbRelease;
    pAwbIf->run     = SigmaAwbRun;

    return 0;
}
