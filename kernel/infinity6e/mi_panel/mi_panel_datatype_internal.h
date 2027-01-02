#ifndef _MI_PANEL_DATATYPE_INTERNAL_H_
#define _MI_PANEL_DATATYPE_INTERNAL_H_

#include "mhal_pnl_datatype.h"
#include "mi_common_datatype.h"
#include "mi_panel_datatype.h"
#include "mi_sys_internal.h"

struct MI_PANEL_DevContex_s
{
    void *pHalCtx;
    MI_BOOL bSetMipiDsiCfg;
    MI_BOOL bSetTimingCfg;
    MI_BOOL bSetGpioCfg;
    MI_PANEL_IntfType_e eIntfType;
    MI_PANEL_PowerConfig_t stPowerCfg;
    MI_PANEL_BackLightConfig_t stBackLightCfg;
    MI_PANEL_SscConfig_t stSscCfg;
    MI_PANEL_MipiDsiConfig_t stMipiDsiCfg;
    MI_PANEL_TimingConfig_t stTimingCfg;
    MI_PANEL_DrvCurrentConfig_t stDrvCurrentCfg;
    MI_PANEL_TestPatternConfig_t stTestPatternCfg;
    MI_PANEL_ParamConfig_t stParamCfg;
    MhalPnlUnifiedParamConfig_t stHalPnlUnifiedParamCfg;
};

typedef struct MI_PANEL_DevContex_s MI_PANEL_DevContex_t;

struct MI_PANEL_ModRes_s
{
    MI_PANEL_DevContex_t *pastPanelDevCtx[100];
    MI_SYS_DRV_HANDLE hDevSysHandle;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
};

typedef struct MI_PANEL_ModRes_s MI_PANEL_ModRes_t;

#endif
