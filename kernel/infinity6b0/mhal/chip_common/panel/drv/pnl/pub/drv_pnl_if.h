#ifndef _MHAL_CHIP_COMMON_PANEL_DRV_PNL_PUB_DRV_PNL_IF_H_
#define _MHAL_CHIP_COMMON_PANEL_DRV_PNL_PUB_DRV_PNL_IF_H_

#include "../../mipnl/pub/mhal_pnl_datatype.h"

bool DrvPnlIfCreateInstance(void **pCtx, MhalPnlLinkType_e enLinkType, short unsigned int u16Id);

bool DrvPnlIfDestroyInstance(void *pCtx);

bool DrvPnlIfGetInstance(void **pCtx, MhalPnlLinkType_e enLinkType, short unsigned int u16Id);

bool DrvPnlIfSetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg);

bool DrvPnlIfGetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg);

bool DrvPnlIfSetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *stpMipiDsiCfg);

bool DrvPnlIfGetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pstMipiDsiCfg);

bool DrvPnlIfSetSscConfig(void *pCtx, MhalPnlSscConfig_t *pstSscCfg);

bool DrvPnlIfSetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pstTimingCfg);

bool DrvPnlIfGetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pstTimingCfg);

bool DrvPnlIfSetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pstPowerCfg);

bool DrvPnlIfGetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pstPowerCfg);

bool DrvPnlIfSetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pstBackLightOnOffCfg);

bool DrvPnlIfGetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pstBackLightOnOffCfg);

bool DrvPnlIfSetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pstBackLightLevelCfg);

bool DrvPnlIfGetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pstBackLightLevelCfg);

bool DrvPnlIfSetDrvCurrentConfig(void *pCtx, MhalPnlDrvCurrentConfig_t *pstCurpDrvCurrentCfgrentCfg);

bool DrvPnlIfSetTestPatternConfig(void *pCtx, MhalPnlTestPatternConfig_t *pstTestPatternCfg);

bool DrvPnlIfSetDbgLevel(void *pDbgLevel);

bool DrvPnlIfSetClkConfig(void *pCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);

bool DrvPnlIfGetClkConfig(void *pCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);

bool DrvPnlIfSetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg);

bool DrvPnlIfGetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg);

#endif
