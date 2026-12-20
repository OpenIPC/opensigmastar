#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "mi_syscall.h"
#include "panel_ioctl.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct mi_device_attr_s, 8);
CHECK_OFF(struct mi_device_attr_s, midev_fd, 0);
CHECK_OFF(struct mi_device_attr_s, mipid, 4);
CHECK_SIZE(mi_device_attr_t, 8);
CHECK_OFF(mi_device_attr_t, midev_fd, 0);
CHECK_OFF(mi_device_attr_t, mipid, 4);
CHECK_SIZE(struct MI_PANEL_GetTotalNum_s, 4);
CHECK_OFF(struct MI_PANEL_GetTotalNum_s, u32TotalNum, 0);
CHECK_SIZE(MI_PANEL_GetTotalNum_t, 4);
CHECK_OFF(MI_PANEL_GetTotalNum_t, u32TotalNum, 0);
CHECK_SIZE(struct MI_PANEL_SetPowerOn_s, 8);
CHECK_OFF(struct MI_PANEL_SetPowerOn_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_SetPowerOn_s, stPowerCfg, 4);
CHECK_SIZE(MI_PANEL_SetPowerOn_t, 8);
CHECK_OFF(MI_PANEL_SetPowerOn_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetPowerOn_t, stPowerCfg, 4);
CHECK_SIZE(struct MI_PANEL_GetPowerOn_s, 8);
CHECK_OFF(struct MI_PANEL_GetPowerOn_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_GetPowerOn_s, stPowerCfg, 4);
CHECK_SIZE(MI_PANEL_GetPowerOn_t, 8);
CHECK_OFF(MI_PANEL_GetPowerOn_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_GetPowerOn_t, stPowerCfg, 4);
CHECK_SIZE(struct MI_PANEL_SetBackLight_s, 12);
CHECK_OFF(struct MI_PANEL_SetBackLight_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_SetBackLight_s, stBackLightCfg, 4);
CHECK_SIZE(MI_PANEL_SetBackLight_t, 12);
CHECK_OFF(MI_PANEL_SetBackLight_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetBackLight_t, stBackLightCfg, 4);
CHECK_SIZE(struct MI_PANEL_GetBackLight_s, 12);
CHECK_OFF(struct MI_PANEL_GetBackLight_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_GetBackLight_s, stBackLightCfg, 4);
CHECK_SIZE(MI_PANEL_GetBackLight_t, 12);
CHECK_OFF(MI_PANEL_GetBackLight_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_GetBackLight_t, stBackLightCfg, 4);
CHECK_SIZE(struct MI_PANEL_SetBackLightLevel_s, 12);
CHECK_OFF(struct MI_PANEL_SetBackLightLevel_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_SetBackLightLevel_s, stBackLightCfg, 4);
CHECK_SIZE(MI_PANEL_SetBackLightLevel_t, 12);
CHECK_OFF(MI_PANEL_SetBackLightLevel_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetBackLightLevel_t, stBackLightCfg, 4);
CHECK_SIZE(struct MI_PANEL_GetBackLightLevel_s, 12);
CHECK_OFF(struct MI_PANEL_GetBackLightLevel_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_GetBackLightLevel_s, stBackLightCfg, 4);
CHECK_SIZE(MI_PANEL_GetBackLightLevel_t, 12);
CHECK_OFF(MI_PANEL_GetBackLightLevel_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_GetBackLightLevel_t, stBackLightCfg, 4);
CHECK_SIZE(struct MI_PAENL_SetSscConfig_s, 12);
CHECK_OFF(struct MI_PAENL_SetSscConfig_s, eIntfType, 0);
CHECK_OFF(struct MI_PAENL_SetSscConfig_s, stSscCfg, 4);
CHECK_SIZE(MI_PANEL_SetSscConfig_t, 12);
CHECK_OFF(MI_PANEL_SetSscConfig_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetSscConfig_t, stSscCfg, 4);
CHECK_SIZE(struct MI_PANEL_SetMipiDsiConfig_s, 80);
CHECK_OFF(struct MI_PANEL_SetMipiDsiConfig_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_SetMipiDsiConfig_s, stMipiDsiCfg, 4);
CHECK_SIZE(MI_PANEL_SetMipiDsiConfig_t, 80);
CHECK_OFF(MI_PANEL_SetMipiDsiConfig_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetMipiDsiConfig_t, stMipiDsiCfg, 4);
CHECK_SIZE(struct MI_PANEL_SetTimingConfig_s, 32);
CHECK_OFF(struct MI_PANEL_SetTimingConfig_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_SetTimingConfig_s, stTimingCfg, 4);
CHECK_SIZE(MI_PANEL_SetTimingConfig_t, 32);
CHECK_OFF(MI_PANEL_SetTimingConfig_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetTimingConfig_t, stTimingCfg, 4);
CHECK_SIZE(struct MI_PANEL_SetDrvCurrentConfig_s, 8);
CHECK_OFF(struct MI_PANEL_SetDrvCurrentConfig_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_SetDrvCurrentConfig_s, stDrvCurrentCfg, 4);
CHECK_SIZE(MI_PANEL_SetDrvCurrentConfig_t, 8);
CHECK_OFF(MI_PANEL_SetDrvCurrentConfig_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetDrvCurrentConfig_t, stDrvCurrentCfg, 4);
CHECK_SIZE(struct MI_PANEL_SetOutputPattern_s, 12);
CHECK_OFF(struct MI_PANEL_SetOutputPattern_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_SetOutputPattern_s, stTestPatternCfg, 4);
CHECK_SIZE(MI_PANEL_SetOutputPattern_t, 12);
CHECK_OFF(MI_PANEL_SetOutputPattern_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetOutputPattern_t, stTestPatternCfg, 4);
CHECK_SIZE(struct MI_PANEL_SetParamConfig_s, 148);
CHECK_OFF(struct MI_PANEL_SetParamConfig_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_SetParamConfig_s, stParamCfg, 4);
CHECK_SIZE(MI_PANEL_SetParamConfig_t, 148);
CHECK_OFF(MI_PANEL_SetParamConfig_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_SetParamConfig_t, stParamCfg, 4);
CHECK_SIZE(struct MI_PANEL_GetPanelParam_s, 148);
CHECK_OFF(struct MI_PANEL_GetPanelParam_s, eIntfType, 0);
CHECK_OFF(struct MI_PANEL_GetPanelParam_s, stParamCfg, 4);
CHECK_SIZE(MI_PANEL_GetPanelParam_t, 148);
CHECK_OFF(MI_PANEL_GetPanelParam_t, eIntfType, 0);
CHECK_OFF(MI_PANEL_GetPanelParam_t, stParamCfg, 4);
}
