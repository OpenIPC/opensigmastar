#ifndef _PANEL_IOCTL_H_
#define _PANEL_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_panel_datatype.h"

enum
{
    E_MI_PANEL_CMD_INIT,
    E_MI_PANEL_CMD_DEINIT,
    E_MI_PANEL_CMD_GETTOTALNUM,
    E_MI_PANEL_CMD_SETPOWERON,
    E_MI_PANEL_CMD_GETPOWERON,
    E_MI_PANEL_CMD_SETBACKLIGHT,
    E_MI_PANEL_CMD_GETBACKLIGHT,
    E_MI_PANEL_CMD_SETBACKLIGHTLEVEL,
    E_MI_PANEL_CMD_GETBACKLIGHTLEVEL,
    E_MI_PANEL_CMD_SETSSCCONFIG,
    E_MI_PANEL_CMD_SETMIPIDSICONFIG,
    E_MI_PANEL_CMD_SETTIMINGCONFIG,
    E_MI_PANEL_CMD_SETDRVCURRENTCONFIG,
    E_MI_PANEL_CMD_SETOUTPUTPATTERN,
    E_MI_PANEL_CMD_SETPARAMCONFIG,
    E_MI_PANEL_CMD_SETGPIOCONFIG,
    E_MI_PANEL_CMD_SETGPIOSTATUS,
    E_MI_PANEL_CMD_SETCMD,
    E_MI_PANEL_CMD_GETPANELPARAM,
    E_MI_PANEL_CMD_MAX,
};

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

#define MI_PANEL_IOCTL_MAGIC 'i'
#define MI_PANEL_INIT _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_INIT, MI_PANEL_IntfType_e)
#ifdef CHIP_IFORD
#define MI_PANEL_DEINIT _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_DEINIT, MI_PANEL_IntfType_e)
#else
#define MI_PANEL_DEINIT _IO(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_DEINIT)
#endif
#define MI_PANEL_GETTOTALNUM _IOWR(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_GETTOTALNUM, MI_PANEL_GetTotalNum_t)
#define MI_PANEL_SETPOWERON _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETPOWERON, MI_PANEL_SetPowerOn_t)
#define MI_PANEL_GETPOWERON _IOWR(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_GETPOWERON, MI_PANEL_GetPowerOn_t)
#define MI_PANEL_SETBACKLIGHT _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETBACKLIGHT, MI_PANEL_SetBackLight_t)
#define MI_PANEL_GETBACKLIGHT _IOWR(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_GETBACKLIGHT, MI_PANEL_GetBackLight_t)
#define MI_PANEL_SETBACKLIGHTLEVEL _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETBACKLIGHTLEVEL, MI_PANEL_SetBackLightLevel_t)
#define MI_PANEL_GETBACKLIGHTLEVEL _IOWR(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_GETBACKLIGHTLEVEL, MI_PANEL_GetBackLightLevel_t)
#define MI_PANEL_SETSSCCONFIG _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETSSCCONFIG, MI_PANEL_SetSscConfig_t)
#define MI_PANEL_SETMIPIDSICONFIG _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETMIPIDSICONFIG, MI_PANEL_SetMipiDsiConfig_t)
#define MI_PANEL_SETTIMINGCONFIG _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETTIMINGCONFIG, MI_PANEL_SetTimingConfig_t)
#define MI_PANEL_SETDRVCURRENTCONFIG _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETDRVCURRENTCONFIG, MI_PANEL_SetDrvCurrentConfig_t)
#define MI_PANEL_SETOUTPUTPATTERN _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETOUTPUTPATTERN, MI_PANEL_SetOutputPattern_t)
#define MI_PANEL_SETPARAMCONFIG _IOW(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_SETPARAMCONFIG, MI_PANEL_SetParamConfig_t)
#define MI_PANEL_GETPANELPARAM _IOWR(MI_PANEL_IOCTL_MAGIC, E_MI_PANEL_CMD_GETPANELPARAM, MI_PANEL_GetPanelParam_t)

#endif
