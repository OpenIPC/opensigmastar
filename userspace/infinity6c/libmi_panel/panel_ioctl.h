#ifndef _PANEL_IOCTL_H_
#define _PANEL_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_panel_datatype.h"

#define MI_ERR_PANEL_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_PANEL, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

typedef struct MI_PANEL_GetTotalNum_s
{
    MI_U32 u32TotalNum;
} MI_PANEL_GetTotalNum_t;

typedef struct MI_PANEL_SetPowerOn_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_PowerConfig_t stPowerCfg;
} MI_PANEL_SetPowerOn_t;

typedef struct MI_PANEL_GetPowerOn_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_PowerConfig_t stPowerCfg;
} MI_PANEL_GetPowerOn_t;

typedef struct MI_PANEL_SetBackLight_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
} MI_PANEL_SetBackLight_t;

typedef struct MI_PANEL_GetBackLight_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
} MI_PANEL_GetBackLight_t;

typedef struct MI_PANEL_SetBackLightLevel_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
} MI_PANEL_SetBackLightLevel_t;

typedef struct MI_PANEL_GetBackLightLevel_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
} MI_PANEL_GetBackLightLevel_t;

typedef struct MI_PAENL_SetSscConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_SscConfig_t stSscCfg;
} MI_PANEL_SetSscConfig_t;

typedef struct MI_PANEL_SetMipiDsiConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_MipiDsiConfig_t stMipiDsiCfg;
} MI_PANEL_SetMipiDsiConfig_t;

typedef struct MI_PANEL_SetTimingConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_TimingConfig_t stTimingCfg;
} MI_PANEL_SetTimingConfig_t;

typedef struct MI_PANEL_SetDrvCurrentConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_DrvCurrentConfig_t stDrvCurrentCfg;
} MI_PANEL_SetDrvCurrentConfig_t;

typedef struct MI_PANEL_SetOutputPattern_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_TestPatternConfig_t stTestPatternCfg;
} MI_PANEL_SetOutputPattern_t;

typedef struct MI_PANEL_SetParamConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_ParamConfig_t stParamCfg;
} MI_PANEL_SetParamConfig_t;

typedef struct MI_PANEL_GetPanelParam_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_ParamConfig_t stParamCfg;
} MI_PANEL_GetPanelParam_t;

#endif
