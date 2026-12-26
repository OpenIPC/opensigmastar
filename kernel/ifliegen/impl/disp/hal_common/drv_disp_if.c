#include "drv_disp_if.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_debug.h"
#include "drv_disp_irq.h"
#include "drv_disp_os.h"
#include "hal_disp_if.h"
#include "hal_disp_st.h"

#define DRV_DISP_IF_CLK_NUM 3

#define HAL_DISP_DEVICE_ID(x) ((x) ? HAL_DISP_DEVICE_MAX : 0)

typedef struct
{
    MI_U8 bValid;
    MI_DISP_OutputTiming_e enDevTimingType;
    HAL_DISP_ST_DeviceTimingConfig_t stDevTiming;
} DRV_DISP_IF_TimingData_t;

typedef struct
{
    MI_U32 u32DataSize;
    DRV_DISP_IF_TimingData_t *pstData;
} DRV_DISP_IF_TimingConfig_t;

DRV_DISP_IF_TimingConfig_t g_stDispDevTimingCfg = {0};
MI_U32 g_u32DispDbgLevel = 0;

static void _DRV_DISP_IF_TransDeviceTimingTypeToHal(MI_DISP_OutputTiming_e eDeviceTiming, u16 *u16Fps, u16 *u16Fpsdot)
{
    switch (eDeviceTiming)
    {
        case E_MI_DISP_OUTPUT_PAL:
            *u16Fps = 50;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_NTSC:
            *u16Fps = 59;
            *u16Fpsdot = 94;
            break;
        case E_MI_DISP_OUTPUT_960H_PAL:
            *u16Fps = 50;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_960H_NTSC:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_720P24:
            *u16Fps = 24;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_720P25:
            *u16Fps = 25;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1280x720_2997:
            *u16Fps = 29;
            *u16Fpsdot = 97;
            break;
        case E_MI_DISP_OUTPUT_720P30:
            *u16Fps = 30;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_720P50:
            *u16Fps = 50;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1280x720_5994:
            *u16Fps = 59;
            *u16Fpsdot = 94;
            break;
        case E_MI_DISP_OUTPUT_720P60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1920x1080_2398:
            *u16Fps = 23;
            *u16Fpsdot = 98;
            break;
        case E_MI_DISP_OUTPUT_1080P24:
            *u16Fps = 24;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1080P25:
            *u16Fps = 25;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1920x1080_2997:
            *u16Fps = 29;
            *u16Fpsdot = 97;
            break;
        case E_MI_DISP_OUTPUT_1080P30:
            *u16Fps = 30;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1080P50:
            *u16Fps = 50;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1920x1080_5994:
            *u16Fps = 59;
            *u16Fpsdot = 94;
            break;
        case E_MI_DISP_OUTPUT_1080P60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1080I50:
            *u16Fps = 50;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1080I60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_30:
            *u16Fps = 30;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_50:
            *u16Fps = 50;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUt_3840x2160_24:
            *u16Fps = 24;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_25:
            *u16Fps = 25;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_2997:
            *u16Fps = 29;
            *u16Fpsdot = 97;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_30:
            *u16Fps = 30;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_640x480_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_480P60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_576P50:
            *u16Fps = 50;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_800x600_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_848x480_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1024x768_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1280x768_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1280x800_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1280x960_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1280x1024_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1360x768_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1366x768_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1400x1050_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1440x900_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1600x900_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1600x1200_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1680x1050_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1920x1200_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1920x1440_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_1920x2160_30:
            *u16Fps = 30;
            *u16Fpsdot = 0;
            break;
        case E_MI_DISP_OUTPUT_2560x1600_60:
            *u16Fps = 60;
            *u16Fpsdot = 0;
            break;
        default:
            *u16Fps = 0;
            *u16Fpsdot = 0;
            break;
    }
}

static HAL_DISP_ST_DeviceTimingConfig_t *_DRV_DISP_IF_GetTimingFromTbl(MI_DISP_OutputTiming_e eOutputTiming)
{
    MI_U32 i;
    HAL_DISP_ST_DeviceTimingConfig_t *pstHalDeviceTimingCfg = NULL;
    DRV_DISP_IF_TimingData_t *pstTimingData = g_stDispDevTimingCfg.pstData;

    for (i = 0; i < g_stDispDevTimingCfg.u32DataSize; i++)
    {
        if (pstTimingData[i].bValid && pstTimingData[i].enDevTimingType == eOutputTiming)
        {
            pstHalDeviceTimingCfg = &pstTimingData[i].stDevTiming;
            break;
        }
    }
    return pstHalDeviceTimingCfg;
}

static MI_U8 _DRV_DISP_IF_TransDeviceOutpuTimingInfoToHal(MI_U32 u32Interface,
                                                          MI_DISP_IMPL_MhalDeviceTimingInfo_t *pstDeviceTimingInfo,
                                                          HAL_DISP_ST_DeviceTimingInfo_t *pstHalDevTimingInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_DeviceTimingConfig_t *pstHalDeviceTimingCfg;
    MI_U32 u32Tmp;

    pstHalDevTimingInfo->eTimeType = pstDeviceTimingInfo->eTimeType;
    if (u32Interface != MHAL_DISP_INTF_CVBS)
    {
        if (pstHalDevTimingInfo->eTimeType != E_MI_DISP_OUTPUT_USER || pstDeviceTimingInfo->pstSyncInfo == NULL)
        {
            pstHalDeviceTimingCfg = _DRV_DISP_IF_GetTimingFromTbl(pstHalDevTimingInfo->eTimeType);
            if (pstHalDeviceTimingCfg)
            {
                CamOsMemcpy(&pstHalDevTimingInfo->stDeviceTimingCfg, pstHalDeviceTimingCfg,
                            sizeof(HAL_DISP_ST_DeviceTimingConfig_t));
            }
            else
            {
                bRet = 0;
                DISP_ERR(358, ", Can't find Timing(%s) in Table\n", PARSING_OUTPUT_TIMING(pstHalDevTimingInfo->eTimeType));
            }
        }
        else
        {
            pstHalDeviceTimingCfg = &pstHalDevTimingInfo->stDeviceTimingCfg;
            CamOsMemset(pstHalDeviceTimingCfg, 0, sizeof(HAL_DISP_ST_DeviceTimingConfig_t));
            pstHalDeviceTimingCfg->u16HsyncWidth = pstDeviceTimingInfo->pstSyncInfo->u16Hpw;
            pstHalDeviceTimingCfg->u16HsyncBackPorch = pstDeviceTimingInfo->pstSyncInfo->u16Hbb;
            pstHalDeviceTimingCfg->u16Hactive = pstDeviceTimingInfo->pstSyncInfo->u16Hact;
            pstHalDeviceTimingCfg->u16Hstart = pstDeviceTimingInfo->pstSyncInfo->u16HStart;
            pstHalDeviceTimingCfg->u16Htotal =
                pstDeviceTimingInfo->pstSyncInfo->u16Hpw + pstDeviceTimingInfo->pstSyncInfo->u16Hbb
                + pstDeviceTimingInfo->pstSyncInfo->u16Hact + pstDeviceTimingInfo->pstSyncInfo->u16Hfb;
            pstHalDeviceTimingCfg->u16VsyncWidth = pstDeviceTimingInfo->pstSyncInfo->u16Vpw;
            pstHalDeviceTimingCfg->u16VsyncBackPorch = pstDeviceTimingInfo->pstSyncInfo->u16Vbb;
            pstHalDeviceTimingCfg->u16Vactive = pstDeviceTimingInfo->pstSyncInfo->u16Vact;
            pstHalDeviceTimingCfg->u16Vstart = pstDeviceTimingInfo->pstSyncInfo->u16VStart;
            pstHalDeviceTimingCfg->u16Vtotal =
                pstDeviceTimingInfo->pstSyncInfo->u16Vpw + pstDeviceTimingInfo->pstSyncInfo->u16Vbb
                + pstDeviceTimingInfo->pstSyncInfo->u16Vact + pstDeviceTimingInfo->pstSyncInfo->u16Vfb;
            pstHalDeviceTimingCfg->u16Fps = pstDeviceTimingInfo->pstSyncInfo->u32FrameRate;
            pstHalDeviceTimingCfg->u32Dclk =
                pstHalDeviceTimingCfg->u16Htotal * pstHalDeviceTimingCfg->u16Vtotal * pstHalDeviceTimingCfg->u16Fps;
            u32Tmp = 1000000U / pstHalDeviceTimingCfg->u16Fps;
            pstHalDeviceTimingCfg->u32VSyncPeriod =
                u32Tmp * pstDeviceTimingInfo->pstSyncInfo->u16Vpw / pstHalDeviceTimingCfg->u16Vtotal;
            pstHalDeviceTimingCfg->u32VBackPorchPeriod =
                u32Tmp * pstDeviceTimingInfo->pstSyncInfo->u16Vbb / pstHalDeviceTimingCfg->u16Vtotal;
            pstHalDeviceTimingCfg->u32VActivePeriod =
                u32Tmp * pstDeviceTimingInfo->pstSyncInfo->u16Vact / pstHalDeviceTimingCfg->u16Vtotal;
            pstHalDeviceTimingCfg->u32VFrontPorchPeriod =
                u32Tmp * pstDeviceTimingInfo->pstSyncInfo->u16Vfb / pstHalDeviceTimingCfg->u16Vtotal;
        }
    }
    return bRet;
}

static void _DRV_DISP_IF_TransDeviceCvbsParamToHal(MI_DISP_CvbsParam_t *pstCvbsParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHalDevParam->stCsc, &pstCvbsParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstHalDevParam->u32Sharpness = pstCvbsParam->u32Sharpness;
    pstHalDevParam->bEnable = 1;
    DISP_DBG(372, DISP_DBG_LEVEL_DRV, ", En:%d ,Csc:%s, Luma:%d, Hue:%d, Con:%d, Sat:%d, Sharp:%d\n", pstHalDevParam->bEnable,
             PARSING_CSC_MATRIX(pstHalDevParam->stCsc.eCscMatrix), pstHalDevParam->stCsc.u32Luma,
             pstHalDevParam->stCsc.u32Hue, pstHalDevParam->stCsc.u32Contrast, pstHalDevParam->stCsc.u32Saturation,
             pstHalDevParam->u32Sharpness);
}

static void _DRV_DISP_IF_TransDeviceVgaParamToHal(MI_DISP_VgaParam_t *pstVgaParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHalDevParam->stCsc, &pstVgaParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstHalDevParam->bEnable = 1;
    pstHalDevParam->u32Gain = pstVgaParam->u32Gain;
    pstHalDevParam->u32Sharpness = pstVgaParam->u32Sharpness;
    DISP_DBG(386, DISP_DBG_LEVEL_DRV, ", Csc:%s, Luma:%d, Hue:%d, Con:%d, Sat%d, Gain:%d Sharp:%d\n",
             PARSING_CSC_MATRIX(pstHalDevParam->stCsc.eCscMatrix), pstHalDevParam->stCsc.u32Luma,
             pstHalDevParam->stCsc.u32Hue, pstHalDevParam->stCsc.u32Contrast, pstHalDevParam->stCsc.u32Saturation, pstHalDevParam->u32Gain,
             pstHalDevParam->u32Sharpness);
}

static void _DRV_DISP_IF_TransDeviceHdmiParamToHal(MI_DISP_HdmiParam_t *pstHdmiParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHalDevParam->stCsc, &pstHdmiParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstHalDevParam->u32Sharpness = pstHdmiParam->u32Sharpness;
    pstHalDevParam->bEnable = 1;
    DISP_DBG(399, DISP_DBG_LEVEL_DRV, ", Csc:%s, Luma:%d, Hue:%d, Con:%d, Sat:%d, Sharp:%d\n",
             PARSING_CSC_MATRIX(pstHalDevParam->stCsc.eCscMatrix), pstHalDevParam->stCsc.u32Luma,
             pstHalDevParam->stCsc.u32Hue, pstHalDevParam->stCsc.u32Contrast, pstHalDevParam->stCsc.u32Saturation,
             pstHalDevParam->u32Sharpness);
}

static void _DRV_DISP_IF_TransDeviceLcdParamToHal(MI_DISP_LcdParam_t *pstLcdParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHalDevParam->stCsc, &pstLcdParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstHalDevParam->u32Sharpness = pstLcdParam->u32Sharpness;
    pstHalDevParam->bEnable = 1;
    DISP_DBG(412, DISP_DBG_LEVEL_DRV, ", Csc:%s, Luma:%d, Hue:%d, Con:%d, Sat%d, Sharp:%d\n",
             PARSING_CSC_MATRIX(pstHalDevParam->stCsc.eCscMatrix), pstHalDevParam->stCsc.u32Luma,
             pstHalDevParam->stCsc.u32Hue, pstHalDevParam->stCsc.u32Contrast, pstHalDevParam->stCsc.u32Saturation,
             pstHalDevParam->u32Sharpness);
}

static void _DRV_DISP_IF_TransDeviceHdmiParamToMI(MI_DISP_HdmiParam_t *pstHdmiParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHdmiParam->stCsc, &pstHalDevParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstHdmiParam->u32Sharpness = pstHalDevParam->u32Sharpness;
    DISP_DBG(424, DISP_DBG_LEVEL_DRV, ", Csc:%s, Luma:%d, Hue:%d, Con:%d, Sat:%d, Sharp:%d\n",
             PARSING_CSC_MATRIX(pstHalDevParam->stCsc.eCscMatrix), pstHalDevParam->stCsc.u32Luma,
             pstHalDevParam->stCsc.u32Hue, pstHalDevParam->stCsc.u32Contrast, pstHalDevParam->stCsc.u32Saturation,
             pstHalDevParam->u32Sharpness);
}

static void _DRV_DISP_IF_TransDeviceCvbsParamToMI(MI_DISP_CvbsParam_t *pstCvbsParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstCvbsParam->stCsc, &pstHalDevParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstCvbsParam->u32Sharpness = pstHalDevParam->u32Sharpness;
    DISP_DBG(436, DISP_DBG_LEVEL_DRV, ", Csc:%s, Luma:%d, Hue:%d, Con:%d, Sat:%d, Sharp:%d\n",
             PARSING_CSC_MATRIX(pstHalDevParam->stCsc.eCscMatrix), pstHalDevParam->stCsc.u32Luma,
             pstHalDevParam->stCsc.u32Hue, pstHalDevParam->stCsc.u32Contrast, pstHalDevParam->stCsc.u32Saturation,
             pstHalDevParam->u32Sharpness);
}

static void _DRV_DISP_IF_TransDeviceVgaParamToMI(MI_DISP_VgaParam_t *pstVgaParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstVgaParam->stCsc, &pstHalDevParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstVgaParam->u32Gain = pstHalDevParam->u32Gain;
    pstVgaParam->u32Sharpness = pstHalDevParam->u32Sharpness;
    DISP_DBG(449, DISP_DBG_LEVEL_DRV, ", Csc:%s, Luma:%d, Hue:%d, Con:%d, Sat%d, Gain:%d Sharp:%d\n",
             PARSING_CSC_MATRIX(pstHalDevParam->stCsc.eCscMatrix), pstHalDevParam->stCsc.u32Luma,
             pstHalDevParam->stCsc.u32Hue, pstHalDevParam->stCsc.u32Contrast, pstHalDevParam->stCsc.u32Saturation, pstHalDevParam->u32Gain,
             pstHalDevParam->u32Sharpness);
}

static void _DRV_DISP_IF_TransDeviceLcdParamToMI(MI_DISP_LcdParam_t *pstLcdParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstLcdParam->stCsc, &pstHalDevParam->stCsc, sizeof(MI_DISP_Csc_t));
    pstLcdParam->u32Sharpness = pstHalDevParam->u32Sharpness;
    DISP_DBG(461, DISP_DBG_LEVEL_DRV, ", Csc:%s, Luma:%d, Hue:%d, Con:%d, Sat%d, Sharp:%d\n",
             PARSING_CSC_MATRIX(pstHalDevParam->stCsc.eCscMatrix), pstHalDevParam->stCsc.u32Luma,
             pstHalDevParam->stCsc.u32Hue, pstHalDevParam->stCsc.u32Contrast, pstHalDevParam->stCsc.u32Saturation,
             pstHalDevParam->u32Sharpness);
}

static MI_U8 _DRV_DISP_IF_SetClkOn(void *pCtx)
{
    MI_U8 bRet = 1;
    MI_U32 *pu32ClkDefaultRate = NULL;
    MI_U8 *pbClkDefaultEn = NULL;
    MI_U32 *pu32ClkCurRate = NULL;
    MI_U8 *pbClkCurEn = NULL;

    pu32ClkDefaultRate = CamOsMemAlloc(sizeof(MI_U32) * DRV_DISP_IF_CLK_NUM);
    pbClkDefaultEn = CamOsMemAlloc(sizeof(MI_U8) * DRV_DISP_IF_CLK_NUM);
    pu32ClkCurRate = CamOsMemAlloc(sizeof(MI_U32) * DRV_DISP_IF_CLK_NUM);
    pbClkCurEn = CamOsMemAlloc(sizeof(MI_U8) * DRV_DISP_IF_CLK_NUM);
    if (pu32ClkDefaultRate == NULL || pbClkDefaultEn == NULL || pu32ClkCurRate == NULL || pbClkCurEn == NULL)
    {
        bRet = 0;
        DISP_ERR(487, ", Allocate Memory Fail\n");
        goto EXIT;
    }
    pbClkDefaultEn[0] = 1;
    pu32ClkDefaultRate[0] = 0;
    pbClkDefaultEn[1] = 1;
    pu32ClkDefaultRate[1] = 3;
    pbClkDefaultEn[2] = 1;
    pu32ClkDefaultRate[2] = 148500000;
    DRV_DISP_IF_GetClk(pCtx, pbClkCurEn, pu32ClkCurRate, DRV_DISP_IF_CLK_NUM);
    if (DRV_DISP_OS_SetClkOn(pbClkCurEn, pu32ClkDefaultRate, DRV_DISP_IF_CLK_NUM) == 0)
    {
        if (DRV_DISP_IF_SetClk(pCtx, pbClkDefaultEn, pu32ClkDefaultRate, DRV_DISP_IF_CLK_NUM) == 0)
        {
            bRet = 0;
            DISP_ERR(502, ":: SetClk Fail\n");
        }
    }
EXIT:
    if (pu32ClkDefaultRate)
    {
        CamOsMemRelease(pu32ClkDefaultRate);
    }
    if (pu32ClkCurRate)
    {
        CamOsMemRelease(pu32ClkCurRate);
    }
    if (pbClkDefaultEn)
    {
        CamOsMemRelease(pbClkDefaultEn);
    }
    if (pbClkCurEn)
    {
        CamOsMemRelease(pbClkCurEn);
    }
    return bRet;
}

static MI_U8 _DRV_DISP_IF_SetClkOff(void *pCtx)
{
    MI_U8 bRet = 1;
    MI_U32 *pu32ClkDefaultRate = NULL;
    MI_U8 *pbClkDefaultEn = NULL;
    MI_U32 *pu32ClkCurRate = NULL;
    MI_U8 *pbClkCurEn = NULL;

    pu32ClkDefaultRate = CamOsMemAlloc(sizeof(MI_U32) * DRV_DISP_IF_CLK_NUM);
    pbClkDefaultEn = CamOsMemAlloc(sizeof(MI_U8) * DRV_DISP_IF_CLK_NUM);
    pu32ClkCurRate = CamOsMemAlloc(sizeof(MI_U32) * DRV_DISP_IF_CLK_NUM);
    pbClkCurEn = CamOsMemAlloc(sizeof(MI_U8) * DRV_DISP_IF_CLK_NUM);
    if (pu32ClkDefaultRate == NULL || pbClkDefaultEn == NULL || pu32ClkCurRate == NULL || pbClkCurEn == NULL)
    {
        bRet = 0;
        DISP_ERR(559, ", Allocate Memory Fail\n");
        goto EXIT;
    }
    pbClkDefaultEn[0] = 1;
    pu32ClkDefaultRate[0] = 0;
    pbClkDefaultEn[1] = 1;
    pu32ClkDefaultRate[1] = 3;
    pbClkDefaultEn[2] = 1;
    pu32ClkDefaultRate[2] = 148500000;
    DRV_DISP_IF_GetClk(pCtx, pbClkCurEn, pu32ClkCurRate, DRV_DISP_IF_CLK_NUM);
    if (DRV_DISP_OS_SetClkOff(DRV_DISP_IF_CLK_NUM) == 0)
    {
        if (DRV_DISP_IF_SetClk(pCtx, pbClkDefaultEn, pu32ClkDefaultRate, DRV_DISP_IF_CLK_NUM) == 0)
        {
            bRet = 0;
            DISP_ERR(574, ":: SetClk Fail\n");
        }
    }
EXIT:
    if (pu32ClkDefaultRate)
    {
        CamOsMemRelease(pu32ClkDefaultRate);
    }
    if (pu32ClkCurRate)
    {
        CamOsMemRelease(pu32ClkCurRate);
    }
    if (pbClkDefaultEn)
    {
        CamOsMemRelease(pbClkDefaultEn);
    }
    if (pbClkCurEn)
    {
        CamOsMemRelease(pbClkCurEn);
    }
    return bRet;
}

static MI_U8 _DRV_DISP_IF_Presuspend(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    MI_U8 u8bEn = 0;
    MI_U32 u32Idx;
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;
    MI_U8 u8Ret = 1;

    for (u32Idx = 0; u32Idx < HAL_DISP_INPUTPORT_MAX; u32Idx++)
    {
        pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_INPUTPORT;
        pstDispCtxCfg->u32ContainIdx = u32Idx;
        if (pstDispCtxCfg->pstCtxContain->bInputPortContainUsed[u32Idx]
            && pstDispCtxCfg->pstCtxContain->pstInputPortContain[u32Idx]->bEnInPort)
        {
            DRV_DISP_IF_InputPortEnable(pstDispCtxCfg, u8bEn);
        }
    }
    for (u32Idx = 0; u32Idx < HAL_DISP_DEVICE_MAX; u32Idx++)
    {
        pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
        pstDispCtxCfg->u32ContainIdx = u32Idx;
        if (pstDispCtxCfg->pstCtxContain->bDevContainUsed[u32Idx]
            && pstDispCtxCfg->pstCtxContain->pstDevContain[u32Idx]->bEnable)
        {
            stRegFlipCfg.bEnable = 1;
            stRegFlipCfg.pCmdqInf = NULL;
            DRV_DISP_IF_SetRegFlipConfig(pstDispCtxCfg, &stRegFlipCfg);
        }
    }
    return u8Ret;
}

static MI_U8 _DRV_DISP_IF_ExecuteQueryWithoutCtx(HAL_DISP_ST_QueryConfig_t *pstQueryCfg)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t stFakeDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stFakeDispCtxCfg, 0, sizeof(DRV_DISP_CTX_Config_t));
    if (HAL_DISP_IF_Query(&stFakeDispCtxCfg, pstQueryCfg))
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_ST_QUERY_RET_OK
            || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_ST_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc)
            {
                pstQueryCfg->stOutCfg.pSetFunc(&stFakeDispCtxCfg, pstQueryCfg->stInCfg.pInCfg);
            }
        }
        else
        {
            bRet = 0;
            if (pstQueryCfg->stOutCfg.enQueryRet != E_HAL_DISP_ST_QUERY_RET_IMPLICIT_ERR)
            {
                DISP_ERR(670, ", Query:%s, Ret:%s\n", PARSING_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType),
                         PARSING_QUERY_RET(pstQueryCfg->stOutCfg.enQueryRet));
            }
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(678, ", Query Fail\n");
    }
    return bRet;
}

static MI_U8 _DRV_DISP_IF_ExecuteQuery(void *pCtx, HAL_DISP_ST_QueryConfig_t *pstQueryCfg)
{
    MI_U8 bRet = 1;

    if (HAL_DISP_IF_Query(pCtx, pstQueryCfg))
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_ST_QUERY_RET_OK
            || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_ST_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc)
            {
                pstQueryCfg->stOutCfg.pSetFunc(pCtx, pstQueryCfg->stInCfg.pInCfg);
            }
        }
        else
        {
            bRet = 0;
            if (pstQueryCfg->stOutCfg.enQueryRet != E_HAL_DISP_ST_QUERY_RET_IMPLICIT_ERR)
            {
                DISP_ERR(704, ", Query:%s, Ret:%s\n", PARSING_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType),
                         PARSING_QUERY_RET(pstQueryCfg->stOutCfg.enQueryRet));
            }
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(712, ", Query Fail\n");
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_GetClk(void *pDevCtx, MI_U8 *pbEn, MI_U32 *pu32ClkRate, MI_U32 u32ClkNum)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_ClkConfig_t stHalClkCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    CamOsMemset(&stHalClkCfg, 0, sizeof(HAL_DISP_ST_ClkConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CLK_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_ClkConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalClkCfg;
    stHalClkCfg.u32Num = u32ClkNum;
    if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
    {
        if (stHalClkCfg.u32Num == u32ClkNum)
        {
            CamOsMemcpy(pu32ClkRate, stHalClkCfg.u32Rate, sizeof(stHalClkCfg.u32Rate));
            CamOsMemcpy(pbEn, stHalClkCfg.bEn, sizeof(stHalClkCfg.bEn));
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(748, ", Get Clk Fail\n");
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetClk(void *pDevCtx, MI_U8 *pbEn, MI_U32 *pu32ClkRate, MI_U32 u32ClkNum)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_ClkConfig_t stHalClkCfg;

    if (u32ClkNum * sizeof(MI_U32) != sizeof(stHalClkCfg.u32Rate) || u32ClkNum * sizeof(MI_U8) != sizeof(stHalClkCfg.bEn))
    {
        bRet = 0;
        DISP_ERR(763, ", Clk Num is not correct");
    }
    else
    {
        HAL_DISP_IF_Init();
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CLK_SET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_ClkConfig_t);
        stQueryCfg.stInCfg.pInCfg = &stHalClkCfg;
        stHalClkCfg.u32Num = u32ClkNum;
        CamOsMemcpy(stHalClkCfg.u32Rate, pu32ClkRate, sizeof(stHalClkCfg.u32Rate));
        CamOsMemcpy(stHalClkCfg.bEn, pbEn, sizeof(stHalClkCfg.bEn));
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_InitPanelConfig(MI_DISP_IMPL_MhalPanelConfig_t *pstPanelConfig, MI_U8 u8Size)
{
    MI_U8 i;
    MI_U8 bRet = 1;
    MI_U32 u32Mod, u32HttVtt, u32DClkhz;
    MI_U32 u32Tmp;
    MI_U16 u16FrontPorch;
    MI_U16 u16FpsDot = 0;
    MI_U16 u16Fps = 0;
    HAL_DISP_ST_DeviceTimingConfig_t *pstHalDeviceTimingCfg;
    DRV_DISP_IF_TimingData_t *pstTimingData;

    if (u8Size > E_MI_DISP_OUTPUT_MAX)
    {
        DISP_ERR(798, ", The size (%d) is bigger than %d\n", u8Size, E_MI_DISP_OUTPUT_MAX);
        return 0;
    }
    DISP_DBG(802, DISP_DBG_LEVEL_DRV, ", u8Size:%d\n", u8Size);
    if (g_stDispDevTimingCfg.pstData)
    {
        CamOsMemRelease(g_stDispDevTimingCfg.pstData);
        g_stDispDevTimingCfg.pstData = NULL;
        g_stDispDevTimingCfg.u32DataSize = 0;
    }
    g_stDispDevTimingCfg.pstData = CamOsMemAlloc(sizeof(DRV_DISP_IF_TimingData_t) * u8Size);
    g_stDispDevTimingCfg.u32DataSize = u8Size;
    if (g_stDispDevTimingCfg.pstData == NULL)
    {
        DISP_ERR(817, ", Allocate Memory Fail\n");
        return 0;
    }
    for (i = 0; i < u8Size; i++)
    {
        if (pstPanelConfig[i].bValid)
        {
            pstTimingData = &g_stDispDevTimingCfg.pstData[i];
            pstHalDeviceTimingCfg = &pstTimingData->stDevTiming;
            pstTimingData->bValid = pstPanelConfig[i].bValid;
            pstTimingData->enDevTimingType = pstPanelConfig[i].stPnlUniParamCfg.eDisplayTiming;
            _DRV_DISP_IF_TransDeviceTimingTypeToHal(pstTimingData->enDevTimingType, &u16Fps, &u16FpsDot);
            pstHalDeviceTimingCfg->u16HsyncWidth = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16HSyncWidth;
            pstHalDeviceTimingCfg->u16HsyncBackPorch = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16HSyncBackPorch;
            pstHalDeviceTimingCfg->u16Hstart = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16HStart;
            pstHalDeviceTimingCfg->u16Hactive = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16HActive;
            pstHalDeviceTimingCfg->u16Htotal = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16HTotal;
            pstHalDeviceTimingCfg->u16VsyncWidth = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16VSyncWidth;
            pstHalDeviceTimingCfg->u16VsyncBackPorch = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16VSyncBackPorch;
            pstHalDeviceTimingCfg->u16Vstart = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16VStart;
            pstHalDeviceTimingCfg->u16Vactive = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16VActive;
            pstHalDeviceTimingCfg->u16Vtotal = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16VTotal;
            pstHalDeviceTimingCfg->u32Dclk = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u32Dclk;
            u32HttVtt = pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16HTotal
                        * pstPanelConfig[i].stPnlUniParamCfg.stTgnTimingInfo.u16VTotal;
            if (u32HttVtt == 0)
            {
                DISP_ERR(852, ", Htt or Vtt is Empty\n");
                continue;
            }
            if (pstTimingData->enDevTimingType == E_MI_DISP_OUTPUT_USER)
            {
                u32DClkhz = pstHalDeviceTimingCfg->u32Dclk;
                if (u32DClkhz < u32HttVtt / 100)
                {
                    DISP_DBG(860, DISP_DBG_LEVEL_DRV, ", The Dclk (%d) is Too small than vtthtt %d\n", u32DClkhz, u32HttVtt);
                    u32DClkhz = u32DClkhz * 1000000;
                }
                u32Mod = u32DClkhz % u32HttVtt;
                if (u32Mod > u32HttVtt / 2)
                {
                    pstHalDeviceTimingCfg->u16Fps = (u32DClkhz + u32HttVtt - 1) / u32HttVtt;
                }
                else
                {
                    pstHalDeviceTimingCfg->u16Fps = u32DClkhz / u32HttVtt;
                }
            }
            else
            {
                u32DClkhz = u32HttVtt * u16Fps;
                if (u16FpsDot)
                {
                    u32DClkhz += u32HttVtt * u16FpsDot / 100;
                    u16Fps++;
                }
                pstHalDeviceTimingCfg->u16Fps = u16Fps;
                pstHalDeviceTimingCfg->u32Dclk = u32DClkhz;
            }
            pstHalDeviceTimingCfg->u16SscSpan = pstPanelConfig[i].stPnlUniParamCfg.stTgnSscInfo.u16SpreadSpectrumSpan;
            pstHalDeviceTimingCfg->u16SscStep = pstPanelConfig[i].stPnlUniParamCfg.stTgnSscInfo.u16SpreadSpectrumStep;
            u32Tmp = 1000000U / pstHalDeviceTimingCfg->u16Fps;
            u16FrontPorch = pstHalDeviceTimingCfg->u16Vtotal - pstHalDeviceTimingCfg->u16VsyncWidth
                            - pstHalDeviceTimingCfg->u16VsyncBackPorch - pstHalDeviceTimingCfg->u16Vactive;
            pstHalDeviceTimingCfg->u32VSyncPeriod =
                u32Tmp * pstHalDeviceTimingCfg->u16VsyncWidth / pstHalDeviceTimingCfg->u16Vtotal;
            pstHalDeviceTimingCfg->u32VBackPorchPeriod =
                u32Tmp * pstHalDeviceTimingCfg->u16VsyncBackPorch / pstHalDeviceTimingCfg->u16Vtotal;
            pstHalDeviceTimingCfg->u32VActivePeriod =
                u32Tmp * pstHalDeviceTimingCfg->u16Vactive / pstHalDeviceTimingCfg->u16Vtotal;
            pstHalDeviceTimingCfg->u32VFrontPorchPeriod = u32Tmp * u16FrontPorch / pstHalDeviceTimingCfg->u16Vtotal;
        }
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetRegAccessConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegAccessConfig_t *pstRegAccessCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_REG_ACCESS;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalRegAccessConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstRegAccessCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetRegFlipConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegFlipConfig_t *pstRegFlipCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_REG_FLIP;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalRegFlipConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstRegFlipCfg;
    bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_SetRegWaitDoneConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegWaitDoneConfig_t *pstRegWaitDoneCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_REG_WAITDONE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalRegWaitDoneConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstRegWaitDoneCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetRegDeActiveConfig(void *pDevCtx, MI_DISP_IMPL_MhalCmdqInfConfig_t *pstRegDeActiveCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEACTIVE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalCmdqInfConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstRegDeActiveCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetCmdqInterfaceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalCmdqInfConfig_t *pstCmdqInfCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_CmdqInfConfig_t stHalCmdqIfCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CMDQINF;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_CmdqInfConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalCmdqIfCfg;
    stHalCmdqIfCfg.pCmdqInf = pstCmdqInfCfg->pCmdqInf;
    stHalCmdqIfCfg.u32DevId = u32DevId;
    bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceCreateInstance(MI_DISP_IMPL_MhalMemAllocConfig_t *pstAlloc, MI_U32 u32DeviceId, void **pDevCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_AllocConfig_t stCtxAllocCfg;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = NULL;

    DRV_DISP_CTX_Init();
    stCtxAllocCfg.enType = E_DRV_DISP_CTX_TYPE_DEVICE;
    stCtxAllocCfg.u32DevId = HAL_DISP_DEVICE_ID(u32DeviceId);
    stCtxAllocCfg.pstBindCtx = NULL;
    stCtxAllocCfg.stMemAllcCfg.alloc = pstAlloc->alloc;
    stCtxAllocCfg.stMemAllcCfg.free = pstAlloc->free;
    if (DRV_DISP_CTX_Allocate(&stCtxAllocCfg, &pstDispCtx) == 0)
    {
        *pDevCtx = NULL;
        bRet = 0;
        DISP_ERR(1037, ", CreateInstance Fail\n");
    }
    else
    {
        *pDevCtx = pstDispCtx;
        if (_DRV_DISP_IF_SetClkOn(pstDispCtx))
        {
            CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
            stQueryCfg.stInCfg.u32CfgSize = 0;
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_INIT;
            stQueryCfg.stInCfg.pInCfg = NULL;
            if (_DRV_DISP_IF_ExecuteQuery(pstDispCtx, &stQueryCfg))
            {
                if (DRV_DISP_CTX_SetCurCtx(pstDispCtx, pstDispCtx->u32ContainIdx))
                {
                    DRV_DISP_IRQ_CreateInternalIsr(pstDispCtx);
                }
                else
                {
                    bRet = 0;
                }
            }
            else
            {
                bRet = 0;
                DISP_ERR(1063, ":: Device Init Fail\n");
            }
        }
        else
        {
            bRet = 0;
            DISP_ERR(1070, ", Set Clk On Fail\n");
        }
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceDestroyInstance(void *pDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;

    if (DRV_DISP_CTX_SetCurCtx(pstDispCtx, pstDispCtx->u32ContainIdx) == 0)
    {
        return 0;
    }
    if (DRV_DISP_IRQ_DestroyInternalIsr(pstDispCtx))
    {
        if (DRV_DISP_CTX_IsLastDeviceCtx())
        {
            CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
            stQueryCfg.stInCfg.u32CfgSize = 0;
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_DEINIT;
            stQueryCfg.stInCfg.pInCfg = NULL;
            if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
            {
                if (_DRV_DISP_IF_SetClkOff(pDevCtx) == 0)
                {
                    bRet = 0;
                    DISP_ERR(1103, ", Set Clk Off Fail\n");
                }
            }
        }
        if (DRV_DISP_CTX_Free(pstDispCtx) == 0)
        {
            bRet = 0;
            DISP_ERR(1110, ", DestroyInstance Fail\n");
        }
        if (DRV_DISP_CTX_IsAllFree())
        {
            DRV_DISP_CTX_DeInit();
        }
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceEnable(void *pDevCtx, MI_U8 bEnable)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_ENABLE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U8);
        stQueryCfg.stInCfg.pInCfg = &bEnable;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetBackGroundColor(void *pDevCtx, MI_U32 u32BgColor)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_BACKGROUND_COLOR;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U32);
        stQueryCfg.stInCfg.pInCfg = &u32BgColor;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceAddOutInterface(void *pDevCtx, MI_U32 u32Interface)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_INTERFACE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U32);
        stQueryCfg.stInCfg.pInCfg = &u32Interface;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetOutputTiming(void *pDevCtx, MI_U32 u32Interface, MI_DISP_IMPL_MhalDeviceTimingInfo_t *pstTimingInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceTimingInfo_t stHalTimingIfo;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_OUTPUTTIMING;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceTimingInfo_t);
        stQueryCfg.stInCfg.pInCfg = &stHalTimingIfo;
        if (_DRV_DISP_IF_TransDeviceOutpuTimingInfoToHal(u32Interface, pstTimingInfo, &stHalTimingIfo))
        {
            bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetColortemp(void *pDevCtx, MI_DISP_ColorTemperature_t *pstcolorTemp)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_COLORTEMP;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_ColorTemperature_t);
        stQueryCfg.stInCfg.pInCfg = pstcolorTemp;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetCvbsParam(void *pDevCtx, MI_DISP_CvbsParam_t *pstCvbsInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        _DRV_DISP_IF_TransDeviceCvbsParamToHal(pstCvbsInfo, &stDeviceParam);
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetCvbsParam(void *pDevCtx, MI_DISP_CvbsParam_t *pstCvbsInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DRV_DISP_IF_TransDeviceCvbsParamToMI(pstCvbsInfo, &stDeviceParam);
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetHdmiParam(void *pDevCtx, MI_DISP_HdmiParam_t *pstHdmiInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        _DRV_DISP_IF_TransDeviceHdmiParamToHal(pstHdmiInfo, &stDeviceParam);
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetHdmiParam(void *pDevCtx, MI_DISP_HdmiParam_t *pstHdmiInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DRV_DISP_IF_TransDeviceHdmiParamToMI(pstHdmiInfo, &stDeviceParam);
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetLcdParam(void *pDevCtx, MI_DISP_LcdParam_t *pstLcdInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        _DRV_DISP_IF_TransDeviceLcdParamToHal(pstLcdInfo, &stDeviceParam);
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetLcdParam(void *pDevCtx, MI_DISP_LcdParam_t *pstLcdInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DRV_DISP_IF_TransDeviceLcdParamToMI(pstLcdInfo, &stDeviceParam);
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetVgaParam(void *pDevCtx, MI_DISP_VgaParam_t *pstVgaInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        _DRV_DISP_IF_TransDeviceVgaParamToHal(pstVgaInfo, &stDeviceParam);
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetVgaParam(void *pDevCtx, MI_DISP_VgaParam_t *pstVgaInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DRV_DISP_IF_TransDeviceVgaParamToMI(pstVgaInfo, &stDeviceParam);
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetGammaParam(void *pDevCtx, MI_DISP_GammaParam_t *pstGammaInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_GAMMA_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_GammaParam_t);
        stQueryCfg.stInCfg.pInCfg = pstGammaInfo;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceAttach(void *pSrcDevCtx, void *pDstDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pSrcDevCtx, ((DRV_DISP_CTX_Config_t *)pSrcDevCtx)->u32ContainIdx)
        && DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDstDevCtx, ((DRV_DISP_CTX_Config_t *)pDstDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_ATTACH;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(void *);
        stQueryCfg.stInCfg.pInCfg = pDstDevCtx;
        bRet = _DRV_DISP_IF_ExecuteQuery(pSrcDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceDetach(void *pSrcDevCtx, void *pDstDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pSrcDevCtx, ((DRV_DISP_CTX_Config_t *)pSrcDevCtx)->u32ContainIdx)
        && DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDstDevCtx, ((DRV_DISP_CTX_Config_t *)pDstDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_DETACH;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(void *);
        stQueryCfg.stInCfg.pInCfg = pDstDevCtx;
        bRet = _DRV_DISP_IF_ExecuteQuery(pSrcDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetTimeZone(void *pDevCtx, MI_DISP_IMPL_MhalTimeZone_t *pstTimeZone)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalTimeZone_t);
        stQueryCfg.stInCfg.pInCfg = pstTimeZone;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
        if (bRet == 0)
        {
            pstTimeZone->enType = E_MI_DISP_TIMEZONE_UNKONWN;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetTimeZoneConfig(void *pDevCtx, MI_DISP_IMPL_MhalTimeZoneConfig_t *pstTimeZoneCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE_CFG;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalTimeZoneConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstTimeZoneCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_DISPLAY_INFO;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MHAL_DISP_DisplayInfo_t);
    stQueryCfg.stInCfg.pInCfg = pstDisplayInfo;
    bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    if (bRet == 0)
    {
        CamOsMemset(pstDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetInstance(MI_U32 u32DeviceId, void **pDevCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = NULL;
    MI_U32 u32NewDevId = HAL_DISP_DEVICE_ID(u32DeviceId);

    if (DRV_DISP_CTX_GetDeviceCurCtx(u32NewDevId, &pstDispCtx))
    {
        *pDevCtx = pstDispCtx;
    }
    else
    {
        bRet = 0;
        *pDevCtx = NULL;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetPqConfig(void *pDevCtx, MI_DISP_IMPL_MhalPqConfig_t *pstPqCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PQ_SET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPqConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstPqCfg;
    if (pDevCtx == NULL && pstPqCfg->u32PqFlags > 0 && pstPqCfg->u32PqFlags < 8)
    {
        bRet = _DRV_DISP_IF_ExecuteQueryWithoutCtx(&stQueryCfg);
    }
    else
    {
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetHwCount(MI_U32 *pu32Count)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_HwInfoConfig_t stHalHwInfoCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_HW_INFO;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_HwInfoConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalHwInfoCfg;
    CamOsMemset(&stHalHwInfoCfg, 0, sizeof(HAL_DISP_ST_HwInfoConfig_t));
    stHalHwInfoCfg.eType = E_HAL_DISP_ST_HW_INFO_DEVICE;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        *pu32Count = stHalHwInfoCfg.u32Count;
        bRet = 1;
    }
    else
    {
        *pu32Count = 0;
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetDeviceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceConfig_t *pstDevCfg)
{
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx;
    MI_U8 bRet = 1;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INTERCFG_SET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDeviceConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstDevCfg;
    stDispCtxCfg.u32ContainIdx = HAL_DISP_DEVICE_ID(u32DevId);
    stDispCtxCfg.enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    if (pstDevCfg->eType & 0x2000)
    {
        pstDevCfg->bCtx = 1;
    }
    if (pstDevCfg->bCtx)
    {
        DRV_DISP_IF_DeviceGetInstance(u32DevId, (void **)&pstDispCtx);
        stDispCtxCfg.pstCtxContain = pstDispCtx ? pstDispCtx->pstCtxContain : NULL;
    }
    else
    {
        stDispCtxCfg.pstCtxContain = NULL;
    }
    bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_GetDeviceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceConfig_t *pstDevCfg)
{
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;
    MI_U8 bRet = 1;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stDispCtxCfg.u32ContainIdx = HAL_DISP_DEVICE_ID(u32DevId);
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INTERCFG_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDeviceConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstDevCfg;
    stDispCtxCfg.enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    stDispCtxCfg.pstCtxContain = NULL;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        bRet = 1;
    }
    else
    {
        bRet = 0;
        DISP_ERR(1776, " Get Config Fail\n");
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetCapabilityConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceCapabilityConfig_t *pstDevCapCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceCapabilityConfig_t stHalDevCapCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_CAPABILITY_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceCapabilityConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalDevCapCfg;
    stHalDevCapCfg.u32DevId = HAL_DISP_DEVICE_ID(u32DevId);
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        CamOsMemcpy(pstDevCapCfg, &stHalDevCapCfg.stDevCapCfg, sizeof(MI_DISP_IMPL_MhalDeviceCapabilityConfig_t));
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetInterfaceCapabilityConfig(MI_U32 u32Interface,
                                                     MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t *pstInterfaceCapCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_InterfaceCapabilityConfig_t stHalInterfaceCapCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INTERFACE_CAPABILITY_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_InterfaceCapabilityConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalInterfaceCapCfg;
    stHalInterfaceCapCfg.u32Interface = u32Interface;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        CamOsMemcpy(pstInterfaceCapCfg, &stHalInterfaceCapCfg.stInterfaceCapCfg,
                    sizeof(MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t));
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerCreateInstance(MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType, void **pVidLayerCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_AllocConfig_t stCtxAllocCfg;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = NULL;

    DRV_DISP_CTX_Init();
    stCtxAllocCfg.enType = E_DRV_DISP_CTX_TYPE_VIDLAYER;
    stCtxAllocCfg.u32DevId = eVidLayerType;
    stCtxAllocCfg.pstBindCtx = NULL;
    stCtxAllocCfg.stMemAllcCfg.alloc = NULL;
    stCtxAllocCfg.stMemAllcCfg.free = NULL;
    if (DRV_DISP_CTX_Allocate(&stCtxAllocCfg, &pstDispCtx) == 0)
    {
        *pVidLayerCtx = NULL;
        bRet = 0;
        DISP_ERR(1861, ", CreateInstance Fail\n");
    }
    else
    {
        *pVidLayerCtx = pstDispCtx;
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.u32CfgSize = 0;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_INIT;
        stQueryCfg.stInCfg.pInCfg = NULL;
        bRet = _DRV_DISP_IF_ExecuteQuery(pstDispCtx, &stQueryCfg);
        DISP_DBG(1872, DISP_DBG_LEVEL_DRV, ",Create Inst VidId:%d (%s) Ret(%d) \n", eVidLayerType,
                 PARSING_VIDLAYER_TYPE(eVidLayerType), bRet);
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerDestoryInstance(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pVidLayerCtx;

    if (DRV_DISP_CTX_Free(pstDispCtx))
    {
        if (DRV_DISP_CTX_IsAllFree())
        {
            DRV_DISP_CTX_DeInit();
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(1894, ", DestroyInstance Fail\n");
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerEnable(void *pVidLayerCtx, MI_U8 bEnable)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_ENABLE;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U8);
    stQueryCfg.stInCfg.pInCfg = &bEnable;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerBind(void *pVidLayerCtx, void *pDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_BIND;
    stQueryCfg.stInCfg.u32CfgSize = 0x4;
    stQueryCfg.stInCfg.pInCfg = pDevCtx;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_UNBIND;
    stQueryCfg.stInCfg.u32CfgSize = 0x4;
    stQueryCfg.stInCfg.pInCfg = pDevCtx;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerSetAttr(void *pVidLayerCtx, MI_DISP_VideoLayerAttr_t *pstAttr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_ATTR;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_VideoLayerAttr_t);
    stQueryCfg.stInCfg.pInCfg = pstAttr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerBufferFire(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_BUFFER_FIRE;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerCheckBufferFired(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_CHECK_FIRE;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerSetCompress(void *pVidLayerCtx, MI_BOOL bCompress)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_COMPRESS;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_BOOL);
    stQueryCfg.stInCfg.pInCfg = &bCompress;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerSetPriority(void *pVidLayerCtx, MI_U32 u32Priority)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_PRIORITY;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U32);
    stQueryCfg.stInCfg.pInCfg = &u32Priority;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerGetCapabilityConfig(MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType,
                                                MI_DISP_IMPL_MhalVideoLayerCapabilityConfig_t *pstVidLayerCapCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_VideoLayerCapabilityConfig_t stHalVidLayerCapCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDLAYER_CAPABILITY_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_VideoLayerCapabilityConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalVidLayerCapCfg;
    pstVidLayerCapCfg->u8DevId = HAL_DISP_DEVICE_ID(pstVidLayerCapCfg->u8DevId);
    CamOsMemset(&stHalVidLayerCapCfg, 0, sizeof(HAL_DISP_ST_VideoLayerCapabilityConfig_t));
    stHalVidLayerCapCfg.eVidLayerType = eVidLayerType;
    stHalVidLayerCapCfg.stVidLayerCapCfg.u8DevId = pstVidLayerCapCfg->u8DevId;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        CamOsMemcpy(pstVidLayerCapCfg, &stHalVidLayerCapCfg.stVidLayerCapCfg,
                    sizeof(MI_DISP_IMPL_MhalVideoLayerCapabilityConfig_t));
        pstVidLayerCapCfg->u8DevId = HAL_DISP_DEVICE_ID(pstVidLayerCapCfg->u8DevId);
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortCreateInstance(void *pVidLayerCtx, MI_U32 u32PortId, void **pCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_AllocConfig_t stCtxAllocCfg;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = NULL;

    DRV_DISP_CTX_Init();
    stCtxAllocCfg.enType = E_DRV_DISP_CTX_TYPE_INPUTPORT;
    stCtxAllocCfg.u32DevId = u32PortId;
    stCtxAllocCfg.pstBindCtx = (DRV_DISP_CTX_Config_t *)pVidLayerCtx;
    stCtxAllocCfg.stMemAllcCfg.alloc = NULL;
    stCtxAllocCfg.stMemAllcCfg.free = NULL;
    if (DRV_DISP_CTX_Allocate(&stCtxAllocCfg, &pstDispCtx) == 0)
    {
        *pCtx = NULL;
        bRet = 0;
        DISP_ERR(2083, ", CreateInstance Fail\n");
    }
    else
    {
        *pCtx = pstDispCtx;
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.u32CfgSize = 0;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_INIT;
        stQueryCfg.stInCfg.pInCfg = NULL;
        bRet = _DRV_DISP_IF_ExecuteQuery(pstDispCtx, &stQueryCfg);
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortDestroyInstance(void *pInputPortCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pInputPortCtx;

    if (DRV_DISP_CTX_Free(pstDispCtx))
    {
        if (DRV_DISP_CTX_IsAllFree())
        {
            DRV_DISP_CTX_DeInit();
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(2114, ", DestroyInstance Fail\n");
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortRotate(void *pInputPortCtx, MI_DISP_RotateConfig_t *pstRotateCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_ROTATE;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_RotateConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstRotateCfg;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortSetCropAttr(void *pInputPortCtx, MI_DISP_VidWinRect_t *pstCropAttr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_CROP;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_VidWinRect_t);
    stQueryCfg.stInCfg.pInCfg = pstCropAttr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortFlip(void *pInputPortCtx, MI_DISP_IMPL_MhalVideoFrameData_t *pstVideoFrameData)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_FLIP;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalVideoFrameData_t);
    stQueryCfg.stInCfg.pInCfg = pstVideoFrameData;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortSetRingBuffAttr(void *pInputPortCtx, MI_DISP_IMPL_MhalRingBufferAttr_t *pstRingBufAttr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_RING_BUFF_ATTR;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalRingBufferAttr_t);
    stQueryCfg.stInCfg.pInCfg = pstRingBufAttr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortEnable(void *pInputPortCtx, MI_U8 bEnable)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_ENABLE;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U8);
    stQueryCfg.stInCfg.pInCfg = &bEnable;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortSetAttr(void *pInputPortCtx, MI_DISP_InputPortAttr_t *pstAttr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_ATTR;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_InputPortAttr_t);
    stQueryCfg.stInCfg.pInCfg = pstAttr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortShow(void *pInputPortCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_SHOW;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortHide(void *pInputPortCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_HIDE;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortAttrBegin(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_BEGIN;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortAttrEnd(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_END;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortSetImiAddr(void *pInputPortCtx, MI_DISP_IMPL_MhalVideoFrameData_t *pstImiAddr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_IMIADDR;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalVideoFrameData_t);
    stQueryCfg.stInCfg.pInCfg = pstImiAddr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_SetDbgLevel(void *p)
{
    g_u32DispDbgLevel = *(MI_U32 *)p;
    DISP_DBG(2299, DISP_DBG_LEVEL_DRV, ", g_u32DispDbgLevel:%x\n", g_u32DispDbgLevel);
    return 1;
}

MI_U8 DRV_DISP_IF_DmaCreateInstance(MI_U32 u32DmaId, void **pDmaCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_AllocConfig_t stCtxAllocCfg;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = NULL;

    DRV_DISP_CTX_Init();
    stCtxAllocCfg.enType = E_DRV_DISP_CTX_TYPE_DMA;
    stCtxAllocCfg.u32DevId = u32DmaId;
    stCtxAllocCfg.pstBindCtx = NULL;
    stCtxAllocCfg.stMemAllcCfg.alloc = NULL;
    stCtxAllocCfg.stMemAllcCfg.free = NULL;
    if (DRV_DISP_CTX_Allocate(&stCtxAllocCfg, &pstDispCtx) == 0)
    {
        *pDmaCtx = NULL;
        bRet = 0;
        DISP_ERR(2322, ", CreateInstance Fail\n");
    }
    else
    {
        *pDmaCtx = pstDispCtx;
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.u32CfgSize = 0;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_INIT;
        stQueryCfg.stInCfg.pInCfg = NULL;
        bRet = _DRV_DISP_IF_ExecuteQuery(pstDispCtx, &stQueryCfg);
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaDestoryInstance(void *pDmaCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDmaCtx;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_DEINIT;
    stQueryCfg.stInCfg.pInCfg = NULL;
    if (_DRV_DISP_IF_ExecuteQuery(pstDispCtx, &stQueryCfg))
    {
        if (DRV_DISP_CTX_Free(pstDispCtx))
        {
            if (DRV_DISP_CTX_IsAllFree())
            {
                DRV_DISP_CTX_DeInit();
            }
        }
        else
        {
            bRet = 0;
            DISP_ERR(2361, ", DestroyInstance Fail\n");
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(2367, ", Dma DeInit Fail\n");
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaBind(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBindConfig_t *pstDmaBindCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_BIND;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDmaBindConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstDmaBindCfg;
    bRet = _DRV_DISP_IF_ExecuteQuery(pDmaCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaUnBind(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBindConfig_t *pstDmaBindCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_UNBIND;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDmaBindConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstDmaBindCfg;
    bRet = _DRV_DISP_IF_ExecuteQuery(pDmaCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaSetAttr(void *pDmaCtx, MI_DISP_IMPL_MhalDmaAttrConfig_t *pstDmaAttrCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDmaCtx, ((DRV_DISP_CTX_Config_t *)pDmaCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_ATTR;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDmaAttrConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstDmaAttrCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDmaCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaSetBufferAttr(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBufferAttrConfig_t *pstDmaBufferAttrCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDmaCtx, ((DRV_DISP_CTX_Config_t *)pDmaCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_BUFFERATTR;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDmaBufferAttrConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstDmaBufferAttrCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDmaCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaGetHwCount(MI_U32 *pu32Count)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_HwInfoConfig_t stHalHwInfoCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_HW_INFO;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_HwInfoConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalHwInfoCfg;
    CamOsMemset(&stHalHwInfoCfg, 0, sizeof(HAL_DISP_ST_HwInfoConfig_t));
    stHalHwInfoCfg.eType = E_HAL_DISP_ST_HW_INFO_DMA;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        *pu32Count = stHalHwInfoCfg.u32Count;
        bRet = 1;
    }
    else
    {
        *pu32Count = 0;
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaGetCapabilityConfig(MI_U32 u32DmaId, MI_DISP_IMPL_MhalDmaCapabiliytConfig_t *pstDmaCapCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DmaCapabilitytConfig_t stHalDmaCapCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_CAPABILITY_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DmaCapabilitytConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalDmaCapCfg;
    CamOsMemset(&stHalDmaCapCfg, 0, sizeof(HAL_DISP_ST_DmaCapabilitytConfig_t));
    stHalDmaCapCfg.u32DmaId = u32DmaId;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        CamOsMemcpy(pstDmaCapCfg, &stHalDmaCapCfg.stDmaCapCfg, sizeof(MI_DISP_IMPL_MhalDmaCapabiliytConfig_t));
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_ClkOn(void)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_ClkInitConfig_t stHalClkInitCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CLK_INIT;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_ClkInitConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalClkInitCfg;
    stHalClkInitCfg.bEn = 1;
    bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_ClkOff(void)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_ClkInitConfig_t stHalClkInitCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CLK_INIT;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_ClkInitConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalClkInitCfg;
    stHalClkInitCfg.bEn = 0;
    bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_Suspend(MI_DISP_IMPL_MhalPreSuspendConfig_t *pCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = &stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    CamOsMemset(&stDispCtxCfg, 0, sizeof(DRV_DISP_CTX_Config_t));
    pstDispCtxCfg->pstCtxContain = g_stDispCtxContainTbl;
    if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_GOING || pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_REPENT)
    {
        pstDispCtxCfg->pstCtxContain->stStr.enPreSuspendType = pCfg->enPreSuspendType;
        if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_GOING)
        {
            pstDispCtxCfg->pstCtxContain->stStr.u8bSuspendEn = 1;
            DRV_DISP_DEBUG_Str(pstDispCtxCfg, 0);
            _DRV_DISP_IF_Presuspend(pstDispCtxCfg);
        }
        if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_REPENT && pstDispCtxCfg->pstCtxContain->stStr.u8bSuspendEn == 0)
        {
            DISP_ERR(2572, ", Repent W/O PreSuspend\n");
            return 0;
        }
        pstDispCtxCfg->pstCtxContain->stStr.enPreSuspendType = E_MI_DISP_PRESUSPEND_DONE;
        if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_REPENT)
        {
            pstDispCtxCfg->pstCtxContain->stStr.u8bSuspendEn = 0;
            pstDispCtxCfg->pstCtxContain->stStr.enPreSuspendType = E_MI_DISP_PRESUSPEND_IDLE;
            DRV_DISP_DEBUG_Str(pstDispCtxCfg, 1);
        }
    }
    if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_DONE || pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_NONEED)
    {
        if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_DONE)
        {
            if (pstDispCtxCfg->pstCtxContain->stStr.u8bSuspendEn == 0
                || pstDispCtxCfg->pstCtxContain->stStr.enPreSuspendType != E_MI_DISP_PRESUSPEND_DONE)
            {
                DISP_ERR(2594, ", Suspend W/O PreSuspend\n");
                return 0;
            }
        }
        else
        {
            pstDispCtxCfg->pstCtxContain->stStr.u8bSuspendEn = 1;
        }
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_SUSPEND;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(pstDispCtxCfg->pstCtxContain->stStr);
        stQueryCfg.stInCfg.pInCfg = &pstDispCtxCfg->pstCtxContain->stStr;
        bRet = _DRV_DISP_IF_ExecuteQuery(pstDispCtxCfg, &stQueryCfg);
        bRet = DRV_DISP_IRQ_Str(pstDispCtxCfg, 0);
        if (_DRV_DISP_IF_SetClkOff(pstDispCtxCfg) == 0)
        {
            bRet = 0;
            DISP_ERR(2610, ", Set Clk Off Fail\n");
        }
        if (bRet)
        {
            pstDispCtxCfg->pstCtxContain->stStr.enPreSuspendType = E_MI_DISP_PRESUSPEND_IDLE;
        }
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_Resume(void)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    CamOsMemset(&stDispCtxCfg, 0, sizeof(DRV_DISP_CTX_Config_t));
    stDispCtxCfg.pstCtxContain = g_stDispCtxContainTbl;
    if (_DRV_DISP_IF_SetClkOn(&stDispCtxCfg))
    {
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_RESUME;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(stDispCtxCfg.pstCtxContain->stStr);
        stQueryCfg.stInCfg.pInCfg = &stDispCtxCfg.pstCtxContain->stStr;
        bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
        DRV_DISP_IRQ_Str(&stDispCtxCfg, 1);
        DRV_DISP_DEBUG_Str(&stDispCtxCfg, 1);
    }
    stDispCtxCfg.pstCtxContain->stStr.u8bSuspendEn = 0;
    return bRet;
}

MI_U8 DRV_DISP_IF_SetPnlUnifiedParamConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pUdParamCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_SET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t);
        stQueryCfg.stInCfg.pInCfg = pUdParamCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_GetPnlUnifiedParamConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pUdParamCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t);
        stQueryCfg.stInCfg.pInCfg = pUdParamCfg;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetPnlPowerConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlPowerConfig_t *pstPowerCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_POWER_SET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlPowerConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstPowerCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetPnlMipiDsiWriteCmdConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlMipiDsiWriteCmdConfig_t *pstMipiDsiWriteCmdCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_MIPIDSI_CMD_WRITE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlMipiDsiWriteCmdConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstMipiDsiWriteCmdCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetPnlMipiDsiReadCmdConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlMipiDsiReadCmdConfig_t *pstMipiDsiReadCmdCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_MIPIDSI_CMD_READ;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlMipiDsiReadCmdConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstMipiDsiReadCmdCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_GetFpllLockStatus(void *pDevCtx, MI_U8 *pu8LockStatus)
{
    MI_U8 bRet = 1;
    MI_U8 u8LockStatus;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_FPLL_LOCK_STATUS_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U8);
    stQueryCfg.stInCfg.pInCfg = &u8LockStatus;
    if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
    {
        *pu8LockStatus = u8LockStatus;
        bRet = 1;
    }
    else
    {
        bRet = 0;
        DISP_ERR(2789, " Get Fpll lock status Fail\n");
    }
    return bRet;
}
