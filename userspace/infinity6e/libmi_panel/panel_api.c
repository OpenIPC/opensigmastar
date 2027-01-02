#define MI_MODULE_NAME "panel"

#include "mi_common_datatype.h"
#include "mi_panel_datatype.h"
#include "mi_panel.h"
#include "mi_syscall.h"
#include "panel_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_PANEL_Init(MI_PANEL_IntfType_e eIntfType)
{
    MI_S32 s32Ret = 31;

    s32Ret = MI_SYSCALL(MI_PANEL_INIT, &eIntfType);
    return s32Ret;
}

MI_S32 MI_PANEL_DeInit(void)
{
    MI_S32 s32Ret = 31;

    s32Ret = MI_SYSCALL_VOID(MI_PANEL_DE_INIT);
    return s32Ret;
}

MI_S32 MI_PANEL_GetTotalNum(MI_U32 *pu32TotalNum)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetTotalNum_t stGetTotalNum;

    s32Ret = MI_SYSCALL(MI_PANEL_GET_TOTAL_NUM, &stGetTotalNum);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32TotalNum = stGetTotalNum.u32TotalNum;
    }
    return s32Ret;
}

MI_S32 MI_PANEL_SetPowerOn(MI_PANEL_IntfType_e eIntfType, MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetPowerOn_t stSetPowerOn;

    memset(&stSetPowerOn, 0, sizeof(MI_PANEL_SetPowerOn_t));
    stSetPowerOn.eIntfType = eIntfType;
    stSetPowerOn.stPowerCfg.bEn = pstPowerCfg->bEn;
    s32Ret = MI_SYSCALL(MI_PANEL_SET_POWER_ON, &stSetPowerOn);
    return s32Ret;
}

MI_S32 MI_PANEL_GetPowerOn(MI_PANEL_IntfType_e eIntfType, MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetPowerOn_t stGetPowerOn;

    memset(&stGetPowerOn, 0, sizeof(MI_PANEL_GetPowerOn_t));
    stGetPowerOn.eIntfType = eIntfType;
    s32Ret = MI_SYSCALL(MI_PANEL_GET_POWER_ON, &stGetPowerOn);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstPowerCfg, &stGetPowerOn.stPowerCfg, sizeof(MI_PANEL_PowerConfig_t));
    }
    return s32Ret;
}

MI_S32 MI_PANEL_SetBackLight(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetBackLight_t stSetBackLight;

    memset(&stSetBackLight, 0, sizeof(MI_PANEL_SetBackLight_t));
    stSetBackLight.eIntfType = eIntfType;
    memcpy(&stSetBackLight.stBackLightCfg, pstBackLightCfg, sizeof(MI_PANEL_BackLightConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_DE_INIT, (MI_U8 (*)[0])&stSetBackLight);
    return s32Ret;
}

MI_S32 MI_PANEL_GetBackLight(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetBackLight_t stGetBackLight;

    memset(&stGetBackLight, 0, sizeof(MI_PANEL_GetBackLight_t));
    stGetBackLight.eIntfType = eIntfType;
    s32Ret = MI_SYSCALL(MI_PANEL_GET_BACK_LIGHT, &stGetBackLight);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstBackLightCfg, &stGetBackLight.stBackLightCfg, sizeof(MI_PANEL_BackLightConfig_t));
    }
    return s32Ret;
}

MI_S32 MI_PANEL_SetBackLightLevel(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetBackLightLevel_t stSetBackLightLevel;

    memset(&stSetBackLightLevel, 0, sizeof(MI_PANEL_SetBackLightLevel_t));
    stSetBackLightLevel.eIntfType = eIntfType;
    memcpy(&stSetBackLightLevel.stBackLightCfg, pstBackLightCfg, sizeof(MI_PANEL_BackLightConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_BACK_LIGHT_LEVEL, &stSetBackLightLevel);
    return s32Ret;
}

MI_S32 MI_PANEL_GetBackLightLevel(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetBackLightLevel_t stGetBackLightLevel;

    memset(&stGetBackLightLevel, 0, sizeof(MI_PANEL_GetBackLightLevel_t));
    stGetBackLightLevel.eIntfType = eIntfType;
    s32Ret = MI_SYSCALL(MI_PANEL_GET_BACK_LIGHT_LEVEL, &stGetBackLightLevel);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstBackLightCfg, &stGetBackLightLevel.stBackLightCfg, sizeof(MI_PANEL_BackLightConfig_t));
    }
    return s32Ret;
}

MI_S32 MI_PANEL_SetSscConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_SscConfig_t *pstSscCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetSscConfig_t stSetSscConfig;

    memset(&stSetSscConfig, 0, sizeof(MI_PANEL_SetSscConfig_t));
    stSetSscConfig.eIntfType = eIntfType;
    memcpy(&stSetSscConfig.stSscCfg, pstSscCfg, sizeof(MI_PANEL_SscConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_SSC_CONFIG, &stSetSscConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetMipiDsiConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_MipiDsiConfig_t *pstMipiDsiCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetMipiDsiConfig_t stSetMipiDsiConfig;

    memset(&stSetMipiDsiConfig, 0, sizeof(MI_PANEL_SetMipiDsiConfig_t));
    stSetMipiDsiConfig.eIntfType = eIntfType;
    memcpy(&stSetMipiDsiConfig.stMipiDsiCfg, pstMipiDsiCfg, sizeof(MI_PANEL_MipiDsiConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_MIPI_DSI_CONFIG, &stSetMipiDsiConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetTimingConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TimingConfig_t *pstTimingCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetTimingConfig_t stSetTimingConfig;

    memset(&stSetTimingConfig, 0, sizeof(MI_PANEL_SetTimingConfig_t));
    stSetTimingConfig.eIntfType = eIntfType;
    memcpy(&stSetTimingConfig.stTimingCfg, pstTimingCfg, sizeof(MI_PANEL_TimingConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_TIMING_CONFIG, &stSetTimingConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetDrvCurrentConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_DrvCurrentConfig_t *pstDrvCurrentCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetDrvCurrentConfig_t stSetDrvCurrentConfig;

    memset(&stSetDrvCurrentConfig, 0, sizeof(MI_PANEL_SetDrvCurrentConfig_t));
    stSetDrvCurrentConfig.eIntfType = eIntfType;
    memcpy(&stSetDrvCurrentConfig.stDrvCurrentCfg, pstDrvCurrentCfg, sizeof(MI_PANEL_DrvCurrentConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_DRV_CURRENT_CONFIG, &stSetDrvCurrentConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetOutputPattern(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TestPatternConfig_t *pstTestPatternCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetOutputPattern_t stSetOutputPattern;

    memset(&stSetOutputPattern, 0, sizeof(MI_PANEL_SetOutputPattern_t));
    stSetOutputPattern.eIntfType = eIntfType;
    memcpy(&stSetOutputPattern.stTestPatternCfg, pstTestPatternCfg, sizeof(MI_PANEL_TestPatternConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_OUTPUT_PATTERN, &stSetOutputPattern);
    return s32Ret;
}

MI_S32 MI_PANEL_SetPanelParam(MI_PANEL_IntfType_e eIntfType, MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetParamConfig_t stSetParamConfig;

    memset(&stSetParamConfig, 0, sizeof(MI_PANEL_SetParamConfig_t));
    stSetParamConfig.eIntfType = eIntfType;
    memcpy(&stSetParamConfig.stParamCfg, pstParamCfg, sizeof(MI_PANEL_ParamConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_PANEL_PARAM, &stSetParamConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_GetPanelParam(MI_PANEL_IntfType_e eIntfType, MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetPanelParam_t stGetPanelParam;

    memset(&stGetPanelParam, 0, sizeof(MI_PANEL_GetPanelParam_t));
    stGetPanelParam.eIntfType = eIntfType;
    s32Ret = MI_SYSCALL(MI_PANEL_GET_PANEL_PARAM, &stGetPanelParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstParamCfg, &stGetPanelParam.stParamCfg, sizeof(MI_PANEL_ParamConfig_t));
    }
    return s32Ret;
}

MI_S32 MI_PANEL_InitDev(MI_PANEL_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = 31;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    s32Ret = MI_SYSCALL(MI_PANEL_INIT, pstInitParam);
    return s32Ret;
}

MI_S32 MI_PANEL_DeInitDev(void)
{
    MI_S32 s32Ret = 31;
    MI_S32 s32CloseRet;

    s32Ret = MI_SYSCALL_VOID(MI_PANEL_DE_INIT);
    s32CloseRet = MI_SYSCALL_CLOSE();
    return s32Ret != MI_SUCCESS ? s32Ret : s32CloseRet;
}
