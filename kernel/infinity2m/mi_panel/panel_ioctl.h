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
    MI_PANEL_PowerConfig_t stPowerCfg;
};

typedef struct MI_PANEL_SetPowerOn_s MI_PANEL_SetPowerOn_t;

struct MI_PANEL_GetPowerOn_s
{
    MI_PANEL_PowerConfig_t stPowerCfg;
};

typedef struct MI_PANEL_GetPowerOn_s MI_PANEL_GetPowerOn_t;

struct MI_PANEL_SetBackLight_s
{
    MI_PANEL_BackLightConfig_t stBackLightCfg;
};

typedef struct MI_PANEL_SetBackLight_s MI_PANEL_SetBackLight_t;

struct MI_PANEL_GetBackLight_s
{
    MI_PANEL_BackLightConfig_t stBackLightCfg;
};

typedef struct MI_PANEL_GetBackLight_s MI_PANEL_GetBackLight_t;

struct MI_PANEL_SetBackLightLevel_s
{
    MI_PANEL_BackLightConfig_t stBackLightCfg;
};

typedef struct MI_PANEL_SetBackLightLevel_s MI_PANEL_SetBackLightLevel_t;

struct MI_PANEL_GetBackLightLevel_s
{
    MI_PANEL_BackLightConfig_t stBackLightCfg;
};

typedef struct MI_PANEL_GetBackLightLevel_s MI_PANEL_GetBackLightLevel_t;

struct MI_PAENL_SetSscConfig_s
{
    MI_PANEL_SscConfig_t stSscCfg;
};

typedef struct MI_PAENL_SetSscConfig_s MI_PANEL_SetSscConfig_t;

struct MI_PANEL_SetMipiDsiConfig_s
{
    MI_PANEL_MipiDsiConfig_t stMipiDsiCfg;
};

typedef struct MI_PANEL_SetMipiDsiConfig_s MI_PANEL_SetMipiDsiConfig_t;

#define MI_PANEL_SET_MIPI_DSI_CONFIG_SHORT _IOC(_IOC_WRITE, 'i', 11, 0x44)

struct MI_PANEL_SetTimingConfig_s
{
    MI_PANEL_TimingConfig_t stTimingCfg;
};

typedef struct MI_PANEL_SetTimingConfig_s MI_PANEL_SetTimingConfig_t;

struct MI_PANEL_SetDrvCurrentConfig_s
{
    MI_PANEL_DrvCurrentConfig_t stDrvCurrentCfg;
};

typedef struct MI_PANEL_SetDrvCurrentConfig_s MI_PANEL_SetDrvCurrentConfig_t;

struct MI_PANEL_SetOutputPattern_s
{
    MI_PANEL_TestPatternConfig_t stTestPatternCfg;
};

typedef struct MI_PANEL_SetOutputPattern_s MI_PANEL_SetOutputPattern_t;

struct MI_PANEL_SetParamConfig_s
{
    MI_PANEL_ParamConfig_t stParamCfg;
};

typedef struct MI_PANEL_SetParamConfig_s MI_PANEL_SetParamConfig_t;

struct MI_PANEL_SetGpioConfig_s
{
    MI_PANEL_GpioConfig_t stGpioCfg;
};

typedef struct MI_PANEL_SetGpioConfig_s MI_PANEL_SetGpioConfig_t;

struct MI_PANEL_SetGpioStatus_s
{
    MI_U16 u16GpioNum;
    MI_BOOL bValue;
};

typedef struct MI_PANEL_SetGpioStatus_s MI_PANEL_SetGpioStatus_t;

struct MI_PANEL_SetCmd_s
{
    MI_U32 u32Value;
    MI_U8 u8Bits;
};

typedef struct MI_PANEL_SetCmd_s MI_PANEL_SetCmd_t;

#endif
