#ifndef _PANEL_IOCTL_H_
#define _PANEL_IOCTL_H_

#include <sys/ioctl.h>

#include "mi_common_datatype.h"
#include "mi_panel_datatype.h"

typedef struct MI_PANEL_GetTotalNum_s
{
    MI_U32 u32TotalNum;
} MI_PANEL_GetTotalNum_t;

typedef struct MI_PANEL_SetPowerOn_s
{
    MI_PANEL_PowerConfig_t stPowerCfg;
} MI_PANEL_SetPowerOn_t;

typedef struct MI_PANEL_GetPowerOn_s
{
    MI_PANEL_PowerConfig_t stPowerCfg;
} MI_PANEL_GetPowerOn_t;

typedef struct MI_PANEL_SetBackLight_s
{
    MI_PANEL_BackLightConfig_t stBackLightCfg;
} MI_PANEL_SetBackLight_t;

typedef struct MI_PANEL_GetBackLight_s
{
    MI_PANEL_BackLightConfig_t stBackLightCfg;
} MI_PANEL_GetBackLight_t;

typedef struct MI_PANEL_SetBackLightLevel_s
{
    MI_PANEL_BackLightConfig_t stBackLightCfg;
} MI_PANEL_SetBackLightLevel_t;

typedef struct MI_PANEL_GetBackLightLevel_s
{
    MI_PANEL_BackLightConfig_t stBackLightCfg;
} MI_PANEL_GetBackLightLevel_t;

typedef struct MI_PAENL_SetSscConfig_s
{
    MI_PANEL_SscConfig_t stSscCfg;
} MI_PANEL_SetSscConfig_t;

typedef struct MI_PANEL_SetMipiDsiConfig_s
{
    MI_PANEL_MipiDsiConfig_t stMipiDsiCfg;
} MI_PANEL_SetMipiDsiConfig_t;

typedef struct MI_PANEL_SetTimingConfig_s
{
    MI_PANEL_TimingConfig_t stTimingCfg;
} MI_PANEL_SetTimingConfig_t;

typedef struct MI_PANEL_SetDrvCurrentConfig_s
{
    MI_PANEL_DrvCurrentConfig_t stDrvCurrentCfg;
} MI_PANEL_SetDrvCurrentConfig_t;

typedef struct MI_PANEL_SetOutputPattern_s
{
    MI_PANEL_TestPatternConfig_t stTestPatternCfg;
} MI_PANEL_SetOutputPattern_t;

typedef struct MI_PANEL_SetParamConfig_s
{
    MI_PANEL_ParamConfig_t stParamCfg;
} MI_PANEL_SetParamConfig_t;

typedef struct MI_PANEL_SetGpioConfig_s
{
    MI_PANEL_GpioConfig_t stGpioCfg;
} MI_PANEL_SetGpioConfig_t;

typedef struct MI_PANEL_SetGpioStatus_s
{
    MI_U16 u16GpioNum;
    MI_BOOL bValue;
} MI_PANEL_SetGpioStatus_t;

typedef struct MI_PANEL_SetCmd_s
{
    MI_U32 u32Value;
    MI_U8 u8Bits;
} MI_PANEL_SetCmd_t;

#define MI_PANEL_INIT                   _IOW('i', 0, MI_PANEL_LinkType_e)
#define MI_PANEL_DE_INIT                _IO('i', 1)
#define MI_PANEL_SET_INDEX              _IOW('i', 2, MI_PANEL_INDEX_e)
#define MI_PANEL_GET_TOTAL_NUM          _IOWR('i', 3, MI_PANEL_GetTotalNum_t)
#define MI_PANEL_SET_POWER_ON           _IOW('i', 4, MI_PANEL_SetPowerOn_t)
#define MI_PANEL_GET_POWER_ON           _IOWR('i', 5, MI_PANEL_GetPowerOn_t)
#define MI_PANEL_SET_BACK_LIGHT         _IOW('i', 6, MI_PANEL_SetBackLight_t)
#define MI_PANEL_GET_BACK_LIGHT         _IOWR('i', 7, MI_PANEL_GetBackLight_t)
#define MI_PANEL_SET_BACK_LIGHT_LEVEL   _IOW('i', 8, MI_PANEL_SetBackLightLevel_t)
#define MI_PANEL_GET_BACK_LIGHT_LEVEL   _IOWR('i', 9, MI_PANEL_GetBackLightLevel_t)
#define MI_PANEL_SET_SSC_CONFIG         _IOW('i', 10, MI_PANEL_SetSscConfig_t)
#define MI_PANEL_SET_MIPI_DSI_CONFIG    _IOW('i', 11, MI_PANEL_SetMipiDsiConfig_t)
#define MI_PANEL_SET_TIMING_CONFIG      _IOW('i', 12, MI_PANEL_SetTimingConfig_t)
#define MI_PANEL_SET_DRV_CURRENT_CONFIG _IOW('i', 13, MI_PANEL_SetDrvCurrentConfig_t)
#define MI_PANEL_SET_OUTPUT_PATTERN     _IOW('i', 14, MI_PANEL_SetOutputPattern_t)
#define MI_PANEL_SET_PANEL_PARAM        _IOW('i', 15, MI_PANEL_SetParamConfig_t)
#define MI_PANEL_GPIO_INIT              _IOW('i', 16, MI_PANEL_SetGpioConfig_t)
#define MI_PANEL_SET_GPIO_STATUS        _IOW('i', 17, MI_PANEL_SetGpioStatus_t)
#define MI_PANEL_SET_CMD                _IOW('i', 18, MI_PANEL_SetCmd_t)
#define MI_PANEL_PWM_INIT               _IOW('i', 19, MI_PANEL_PwmConfig_t)

#endif
