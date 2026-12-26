#ifndef _MI_PANEL_H_
#define _MI_PANEL_H_

#include "mi_common.h"
#include "mi_panel_datatype.h"

#define PANEL_MAJOR_VERSION 2
#define PANEL_SUB_VERSION 15
#define MACRO_TO_STR(macro) #macro
#define PANEL_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_panel_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_panel_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_panel_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_PANEL_API_VERSION PANEL_VERSION_STR(PANEL_MAJOR_VERSION, PANEL_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_PANEL_Init(MI_PANEL_IntfType_e eIntfType);
MI_S32 MI_PANEL_DeInit(MI_PANEL_IntfType_e eIntfType);
MI_S32 MI_PANEL_GetTotalNum(MI_U32 *pu32TotalNum);
MI_S32 MI_PANEL_SetPowerOn(MI_PANEL_IntfType_e eIntfType, MI_PANEL_PowerConfig_t *pstPowerCfg);
MI_S32 MI_PANEL_GetPowerOn(MI_PANEL_IntfType_e eIntfType, MI_PANEL_PowerConfig_t *pstPowerCfg);
MI_S32 MI_PANEL_SetBackLight(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg);
MI_S32 MI_PANEL_GetBackLight(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg);
MI_S32 MI_PANEL_SetBackLightLevel(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg);
MI_S32 MI_PANEL_GetBackLightLevel(MI_PANEL_IntfType_e eIntfType, MI_PANEL_BackLightConfig_t *pstBackLightCfg);
MI_S32 MI_PANEL_SetSscConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_SscConfig_t *pstSscCfg);
MI_S32 MI_PANEL_SetMipiDsiConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_MipiDsiConfig_t *pstMipiDsiCfg);
MI_S32 MI_PANEL_SetTimingConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TimingConfig_t *pstTimingCfg);
MI_S32 MI_PANEL_SetDrvCurrentConfig(MI_PANEL_IntfType_e eIntfType, MI_PANEL_DrvCurrentConfig_t *pstDrvCurrentCfg);
MI_S32 MI_PANEL_SetOutputPattern(MI_PANEL_IntfType_e eIntfType, MI_PANEL_TestPatternConfig_t *pstTestPatternCfg);
MI_S32 MI_PANEL_SetPanelParam(MI_PANEL_IntfType_e eIntfType, MI_PANEL_ParamConfig_t *pstParamCfg);
MI_S32 MI_PANEL_GetPanelParam(MI_PANEL_IntfType_e eIntfType, MI_PANEL_ParamConfig_t *pstParamCfg);
MI_S32 MI_PANEL_InitDev(MI_PANEL_InitParam_t *pstInitParam);
MI_S32 MI_PANEL_DeInitDev(MI_PANEL_InitParam_t *pstInitParam);

#ifdef __cplusplus
}
#endif

#endif
