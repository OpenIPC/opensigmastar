#define MI_MODULE_NAME "panel"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_panel_datatype.h"
#include "panel_ioctl.h"
#include "mi_syscall.h"

#define MI_PANEL_INIT                _IOW('i', 0, MI_PANEL_IntfType_e)
#define MI_PANEL_DEINIT              _IOW('i', 1, MI_PANEL_IntfType_e)
#define MI_PANEL_GETTOTALNUM         _IOWR('i', 2, MI_PANEL_GetTotalNum_t)
#define MI_PANEL_SETPOWERON          _IOW('i', 3, MI_PANEL_SetPowerOn_t)
#define MI_PANEL_GETPOWERON          _IOWR('i', 4, MI_PANEL_GetPowerOn_t)
#define MI_PANEL_SETBACKLIGHT        _IOW('i', 5, MI_PANEL_SetBackLight_t)
#define MI_PANEL_GETBACKLIGHT        _IOWR('i', 6, MI_PANEL_GetBackLight_t)
#define MI_PANEL_SETBACKLIGHTLEVEL   _IOW('i', 7, MI_PANEL_SetBackLightLevel_t)
#define MI_PANEL_GETBACKLIGHTLEVEL   _IOWR('i', 8, MI_PANEL_GetBackLightLevel_t)
#define MI_PANEL_SETSSCCONFIG        _IOW('i', 9, MI_PANEL_SetSscConfig_t)
#define MI_PANEL_SETMIPIDSICONFIG    _IOW('i', 10, MI_PANEL_SetMipiDsiConfig_t)
#define MI_PANEL_SETTIMINGCONFIG     _IOW('i', 11, MI_PANEL_SetTimingConfig_t)
#define MI_PANEL_SETDRVCURRENTCONFIG _IOW('i', 12, MI_PANEL_SetDrvCurrentConfig_t)
#define MI_PANEL_SETOUTPUTPATTERN    _IOW('i', 13, MI_PANEL_SetOutputPattern_t)
#define MI_PANEL_SETPARAMCONFIG      _IOW('i', 14, MI_PANEL_SetParamConfig_t)
#define MI_PANEL_GETPANELPARAM       _IOWR('i', 18, MI_PANEL_GetPanelParam_t)

MI_MODULE_DEFINE()

#define _MI_WRAPPER_DEVICE_Open(bGetPid) _MI_WRAPPER_DEVICE_Open(TRUE)

MI_S32 MI_PANEL_Init(MI_PANEL_IntfType_e eIntfType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_PANEL_INIT, &eIntfType);

    return s32Ret;
}

MI_S32 MI_PANEL_DeInit(MI_PANEL_IntfType_e eIntfType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_PANEL_DEINIT, &eIntfType);

    return s32Ret;
}

MI_S32 MI_PANEL_GetTotalNum(MI_U32 *pu32TotalNum)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_GetTotalNum_t stGetTotalNum;

    if (pu32TotalNum == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    s32Ret = MI_SYSCALL(0, MI_PANEL_GETTOTALNUM, &stGetTotalNum);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32TotalNum = stGetTotalNum.u32TotalNum;
    }

    return s32Ret;
}

MI_S32 MI_PANEL_SetPowerOn(MI_PANEL_IntfType_e eIntfType, MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetPowerOn_t stSetPowerOn;

    if (pstPowerCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetPowerOn, 0, sizeof(MI_PANEL_SetPowerOn_t));
    stSetPowerOn.eIntfType = eIntfType;
    stSetPowerOn.stPowerCfg = *pstPowerCfg;
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETPOWERON, &stSetPowerOn);

    return s32Ret;
}

MI_S32 MI_PANEL_GetPowerOn(MI_PANEL_IntfType_e eIntfType, MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_GetPowerOn_t stGetPowerOn;

    if (pstPowerCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stGetPowerOn, 0, sizeof(MI_PANEL_GetPowerOn_t));
    stGetPowerOn.eIntfType = eIntfType;
    s32Ret = MI_SYSCALL(0, MI_PANEL_GETPOWERON, &stGetPowerOn);
    if (s32Ret == MI_SUCCESS)
    {
        *pstPowerCfg = stGetPowerOn.stPowerCfg;
    }

    return s32Ret;
}

MI_S32 MI_PANEL_SetBackLight(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetBackLight_t stSetBackLight;

    if (pstBackLightCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetBackLight, 0, sizeof(MI_PANEL_SetBackLight_t));
    stSetBackLight.eIntfType = eIntfType;
    memcpy(&stSetBackLight.stBackLightCfg, pstBackLightCfg, sizeof(stSetBackLight.stBackLightCfg));
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETBACKLIGHT, &stSetBackLight);

    return s32Ret;
}

MI_S32 MI_PANEL_GetBackLight(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_GetBackLight_t stGetBackLight;

    if (pstBackLightCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stGetBackLight, 0, sizeof(MI_PANEL_GetBackLight_t));
    stGetBackLight.eIntfType = eIntfType;
    s32Ret = MI_SYSCALL(0, MI_PANEL_GETBACKLIGHT, &stGetBackLight);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstBackLightCfg, &stGetBackLight.stBackLightCfg, sizeof(stGetBackLight.stBackLightCfg));
    }

    return s32Ret;
}

MI_S32 MI_PANEL_SetBackLightLevel(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetBackLightLevel_t stSetBackLightLevel;

    if (pstBackLightCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetBackLightLevel, 0, sizeof(MI_PANEL_SetBackLightLevel_t));
    stSetBackLightLevel.eIntfType = eIntfType;
    stSetBackLightLevel.stBackLightCfg = *pstBackLightCfg;
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETBACKLIGHTLEVEL, &stSetBackLightLevel);

    return s32Ret;
}

MI_S32 MI_PANEL_GetBackLightLevel(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_GetBackLightLevel_t stGetBackLightLevel;

    if (pstBackLightCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stGetBackLightLevel, 0, sizeof(MI_PANEL_GetBackLightLevel_t));
    stGetBackLightLevel.eIntfType = eIntfType;
    s32Ret = MI_SYSCALL(0, MI_PANEL_GETBACKLIGHTLEVEL, &stGetBackLightLevel);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstBackLightCfg, &stGetBackLightLevel.stBackLightCfg, sizeof(stGetBackLightLevel.stBackLightCfg));
    }

    return s32Ret;
}

MI_S32 MI_PANEL_SetSscConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_SscConfig_t *pstSscCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetSscConfig_t stSetSscConfig;

    if (pstSscCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetSscConfig, 0, sizeof(MI_PANEL_SetSscConfig_t));
    stSetSscConfig.eIntfType = eIntfType;
    stSetSscConfig.stSscCfg = *pstSscCfg;
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETSSCCONFIG, &stSetSscConfig);

    return s32Ret;
}

MI_S32 MI_PANEL_SetMipiDsiConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_MipiDsiConfig_t *pstMipiDsiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetMipiDsiConfig_t stSetMipiDsiConfig;

    if (pstMipiDsiCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetMipiDsiConfig, 0, sizeof(MI_PANEL_SetMipiDsiConfig_t));
    stSetMipiDsiConfig.eIntfType = eIntfType;
    stSetMipiDsiConfig.stMipiDsiCfg = *pstMipiDsiCfg;
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETMIPIDSICONFIG, &stSetMipiDsiConfig);

    return s32Ret;
}

MI_S32 MI_PANEL_SetTimingConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TimingConfig_t *pstTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetTimingConfig_t stSetTimingConfig;

    if (pstTimingCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetTimingConfig, 0, sizeof(MI_PANEL_SetTimingConfig_t));
    stSetTimingConfig.eIntfType = eIntfType;
    memcpy(&stSetTimingConfig.stTimingCfg, pstTimingCfg, sizeof(stSetTimingConfig.stTimingCfg));
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETTIMINGCONFIG, &stSetTimingConfig);

    return s32Ret;
}

MI_S32 MI_PANEL_SetDrvCurrentConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_DrvCurrentConfig_t *pstDrvCurrentCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetDrvCurrentConfig_t stSetDrvCurrentConfig;

    if (pstDrvCurrentCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetDrvCurrentConfig, 0, sizeof(MI_PANEL_SetDrvCurrentConfig_t));
    stSetDrvCurrentConfig.eIntfType = eIntfType;
    stSetDrvCurrentConfig.stDrvCurrentCfg = *pstDrvCurrentCfg;
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETDRVCURRENTCONFIG, &stSetDrvCurrentConfig);

    return s32Ret;
}

MI_S32 MI_PANEL_SetOutputPattern(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TestPatternConfig_t *pstTestPatternCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetOutputPattern_t stSetOutputPattern;

    if (pstTestPatternCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetOutputPattern, 0, sizeof(MI_PANEL_SetOutputPattern_t));
    stSetOutputPattern.eIntfType = eIntfType;
    memcpy(&stSetOutputPattern.stTestPatternCfg, pstTestPatternCfg, sizeof(stSetOutputPattern.stTestPatternCfg));
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETOUTPUTPATTERN, &stSetOutputPattern);

    return s32Ret;
}

MI_S32 MI_PANEL_SetPanelParam(MI_PANEL_IntfType_e eIntfType, MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_SetParamConfig_t stSetParamConfig;

    if (pstParamCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stSetParamConfig, 0, sizeof(MI_PANEL_SetParamConfig_t));
    stSetParamConfig.eIntfType = eIntfType;
    stSetParamConfig.stParamCfg = *pstParamCfg;
    s32Ret = MI_SYSCALL(0, MI_PANEL_SETPARAMCONFIG, &stSetParamConfig);

    return s32Ret;
}

MI_S32 MI_PANEL_GetPanelParam(MI_PANEL_IntfType_e eIntfType, MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PANEL_GetPanelParam_t stGetPanelParam;

    if (pstParamCfg == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    memset(&stGetPanelParam, 0, sizeof(MI_PANEL_GetPanelParam_t));
    stGetPanelParam.eIntfType = eIntfType;
    s32Ret = MI_SYSCALL(0, MI_PANEL_GETPANELPARAM, &stGetPanelParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstParamCfg, &stGetPanelParam.stParamCfg, sizeof(stGetPanelParam.stParamCfg));
    }

    return s32Ret;
}

MI_S32 MI_PANEL_InitDev(MI_PANEL_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstInitParam == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    s32Ret = _MI_WRAPPER_DEVICE_Open(TRUE);
    if (s32Ret < 0)
    {
        s32Ret = E_MI_ERR_FAILED;
    }
    else
    {
        s32Ret = MI_SYSCALL(0, MI_PANEL_INIT, pstInitParam);
    }

    return s32Ret;
}

MI_S32 MI_PANEL_DeInitDev(MI_PANEL_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstInitParam == NULL)
    {
        return MI_ERR_PANEL_NULL_PTR;
    }

    s32Ret = MI_SYSCALL(0, MI_PANEL_DEINIT, pstInitParam);
    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}
