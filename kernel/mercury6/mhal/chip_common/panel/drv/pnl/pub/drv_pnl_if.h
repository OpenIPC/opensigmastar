#ifndef _CHIP_COMMON_PANEL_DRV_PNL_PUB_DRV_PNL_IF_H_
#define _CHIP_COMMON_PANEL_DRV_PNL_PUB_DRV_PNL_IF_H_

#include "../../mipnl/pub/mhal_pnl_datatype.h"

unsigned char DrvPnlIfSetClkConfig(void *pCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);

unsigned char DrvPnlIfGetClkConfig(void *pCtx, unsigned char *pbEn, long unsigned int *pu32ClkRate, long unsigned int u32ClkNum);

unsigned char DrvPnlIfGetInstance(void **pCtx, MhalPnlLinkType_e enLinkType, short unsigned int u16Id);

unsigned char DrvPnlIfCreateInstance(void **pCtx, MhalPnlLinkType_e enLinkType, short unsigned int u16Id);

unsigned char DrvPnlIfDestroyInstance(void *pCtx);

unsigned char DrvPnlIfSetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg);

unsigned char DrvPnlIfGetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg);

unsigned char DrvPnlIfSetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *stpMipiDsiCfg);

unsigned char DrvPnlIfGetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pstMipiDsiCfg);

unsigned char DrvPnlIfSetSscConfig(void *pCtx, MhalPnlSscConfig_t *pstSscCfg);

unsigned char DrvPnlIfSetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pstTimingCfg);

unsigned char DrvPnlIfGetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pstTimingCfg);

unsigned char DrvPnlIfSetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pstPowerCfg);

unsigned char DrvPnlIfGetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pstPowerCfg);

unsigned char DrvPnlIfSetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pstBackLightOnOffCfg);

unsigned char DrvPnlIfGetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pstBackLightOnOffCfg);

unsigned char DrvPnlIfSetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pstBackLightLevelCfg);

unsigned char DrvPnlIfGetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pstBackLightLevelCfg);

unsigned char DrvPnlIfSetDrvCurrentConfig(void *pCtx, MhalPnlDrvCurrentConfig_t *pstCurpDrvCurrentCfgrentCfg);

unsigned char DrvPnlIfSetTestPatternConfig(void *pCtx, MhalPnlTestPatternConfig_t *pstTestPatternCfg);

unsigned char DrvPnlIfSetDbgLevel(void *pDbgLevel);

unsigned char DrvPnlIfSetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg);

unsigned char DrvPnlIfGetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg);

#endif
