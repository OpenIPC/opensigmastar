#ifndef MI_PANEL_DATATYPE_INTERNAL_H_
#define MI_PANEL_DATATYPE_INTERNAL_H_

#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_panel_datatype.h"

typedef enum
{
    E_MI_PNL_GPIO_OUT = 0,
    E_MI_PNL_GPIO_IN = 1,
    E_MI_PNL_GPIO_FLOATING = 2,
} MI_PANEL_GpioDirection_e;

typedef struct
{
    MI_U16 u16GpioNum;
    MI_PANEL_GpioDirection_e eGpioDirection;
    MI_BOOL bValue;
} MI_PANEL_GpioStatus_t;

struct MI_PANEL_DevContex_s
{
    void *pHalCtx;
    MI_BOOL bSetMipiDsiCfg;
    MI_BOOL bSetTimingCfg;
    MI_BOOL bSetGpioCfg;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
    MI_PANEL_LinkType_e eLinkType;
    MI_PANEL_PowerConfig_t stPowerCfg;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
    MI_PANEL_SscConfig_t stSscCfg;
    MI_PANEL_MipiDsiConfig_t stMipiDsiCfg;
    MI_PANEL_TimingConfig_t stTimingCfg;
    MI_PANEL_DrvCurrentConfig_t stDrvCurrentCfg;
    MI_PANEL_TestPatternConfig_t stTestPatternCfg;
    MI_PANEL_ParamConfig_t stParamCfg;
    MI_PANEL_GpioConfig_t stGpioCfg;
};

typedef struct MI_PANEL_DevContex_s MI_PANEL_DevContex_t;

#endif
