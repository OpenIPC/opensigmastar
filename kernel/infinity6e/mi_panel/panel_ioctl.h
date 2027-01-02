#ifndef _PANEL_IOCTL_H_
#define _PANEL_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_panel_datatype.h"

struct MI_PANEL_GetTotalNum_s
{
    MI_U32 u32TotalNum;
};

typedef struct MI_PANEL_GetTotalNum_s MI_PANEL_GetTotalNum_t;

struct MI_PANEL_SetPowerOn_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_PowerConfig_t stPowerCfg;
};

typedef struct MI_PANEL_SetPowerOn_s MI_PANEL_SetPowerOn_t;

struct MI_PANEL_GetPowerOn_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_PowerConfig_t stPowerCfg;
};

typedef struct MI_PANEL_GetPowerOn_s MI_PANEL_GetPowerOn_t;

struct MI_PANEL_SetBackLight_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
};

typedef struct MI_PANEL_SetBackLight_s MI_PANEL_SetBackLight_t;

struct MI_PANEL_GetBackLight_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
};

typedef struct MI_PANEL_GetBackLight_s MI_PANEL_GetBackLight_t;

struct MI_PANEL_SetBackLightLevel_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
};

typedef struct MI_PANEL_SetBackLightLevel_s MI_PANEL_SetBackLightLevel_t;

struct MI_PANEL_GetBackLightLevel_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
};

typedef struct MI_PANEL_GetBackLightLevel_s MI_PANEL_GetBackLightLevel_t;

struct MI_PAENL_SetSscConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_SscConfig_t stSscCfg;
};

typedef struct MI_PAENL_SetSscConfig_s MI_PANEL_SetSscConfig_t;

struct MI_PANEL_SetMipiDsiConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_MipiDsiConfig_t stMipiDsiCfg;
};

typedef struct MI_PANEL_SetMipiDsiConfig_s MI_PANEL_SetMipiDsiConfig_t;

struct MI_PANEL_SetTimingConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_TimingConfig_t stTimingCfg;
};

typedef struct MI_PANEL_SetTimingConfig_s MI_PANEL_SetTimingConfig_t;

struct MI_PANEL_SetDrvCurrentConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_DrvCurrentConfig_t stDrvCurrentCfg;
};

typedef struct MI_PANEL_SetDrvCurrentConfig_s MI_PANEL_SetDrvCurrentConfig_t;

struct MI_PANEL_SetOutputPattern_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_TestPatternConfig_t stTestPatternCfg;
};

typedef struct MI_PANEL_SetOutputPattern_s MI_PANEL_SetOutputPattern_t;

struct MI_PANEL_SetParamConfig_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_ParamConfig_t stParamCfg;
};

typedef struct MI_PANEL_SetParamConfig_s MI_PANEL_SetParamConfig_t;

struct MI_PANEL_GetPanelParam_s
{
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_ParamConfig_t stParamCfg;
};

typedef struct MI_PANEL_GetPanelParam_s MI_PANEL_GetPanelParam_t;

#endif
