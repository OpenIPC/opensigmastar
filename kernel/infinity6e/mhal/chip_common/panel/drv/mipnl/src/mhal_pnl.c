#include "../pub/mhal_pnl_datatype.h"
#include "../../../hal/pub/pnl_debug.h"
#include "../../pnl/pub/drv_pnl_if.h"
#include "cam_os_wrapper.h"
#include "../pub/mhal_pnl.h"
#define __MHAL_PNL_C__

bool MhalPnlCreateInstance(void **pCtx, MhalPnlLinkType_e enLinkType);
bool MhalPnlDestroyInstance(void *pCtx);
bool MhalPnlSetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg);
bool MhalPnlGetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg);
bool MhalPnlSetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pMipiDsiCfg);
bool MhalPnlGetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pMipiDsiCfg);
bool MhalPnlSetSscConfig(void *pCtx, MhalPnlSscConfig_t *pSscCfg);
bool MhalPnlSetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pTimingCfg);
bool MhalPnlGetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pTimingCfg);
bool MhalPnlSetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pPowerCfg);
bool MhalPnlGetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pPowerCfg);
bool MhalPnlSetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pBackLightOnOffCfg);
bool MhalPnlGetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pBackLightOnOffCfg);
bool MhalPnlSetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pBackLightLevelCfg);
bool MhalPnlGetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pBackLightLevelCfg);
bool MhalPnlSetDrvCurrentConfig(void *pCtx, MhalPnlDrvCurrentConfig_t *pDrvCurrentCfg);
bool MhalPnlSetTestPatternConfig(void *pCtx, MhalPnlTestPatternConfig_t *pTestPatternCfg);
bool MhalPnlSetDebugLevel(void *pDbgLevel);
bool MhalPnlSetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg);
bool MhalPnlGetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg);

bool MhalPnlCreateInstance(void **pCtx, MhalPnlLinkType_e enLinkType)
{
    return DrvPnlIfCreateInstance(pCtx, enLinkType, 0);
}

bool MhalPnlDestroyInstance(void *pCtx)
{
    if (pCtx != NULL)
        return DrvPnlIfDestroyInstance(pCtx);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 73);
    return 0;
}

bool MhalPnlSetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg)
{
    if (pCtx != NULL && pParamCfg != NULL)
        return DrvPnlIfSetParamConfig(pCtx, pParamCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 90);
    return 0;
}

bool MhalPnlGetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg)
{
    if (pCtx != NULL && pParamCfg != NULL)
        return DrvPnlIfGetParamConfig(pCtx, pParamCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 107);
    return 0;
}

bool MhalPnlSetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pMipiDsiCfg)
{
    if (pCtx != NULL && pMipiDsiCfg != NULL)
        return DrvPnlIfSetMipiDsiConfig(pCtx, pMipiDsiCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 124);
    return 0;
}

bool MhalPnlGetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pMipiDsiCfg)
{
    if (pCtx != NULL && pMipiDsiCfg != NULL)
        return DrvPnlIfGetMipiDsiConfig(pCtx, pMipiDsiCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 141);
    return 0;
}

bool MhalPnlSetSscConfig(void *pCtx, MhalPnlSscConfig_t *pSscCfg)
{
    if (pCtx != NULL && pSscCfg != NULL)
        return DrvPnlIfSetSscConfig(pCtx, pSscCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 159);
    return 0;
}

bool MhalPnlSetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pTimingCfg)
{
    if (pCtx != NULL && pTimingCfg != NULL)
        return DrvPnlIfSetTimingConfig(pCtx, pTimingCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 177);
    return 0;
}

bool MhalPnlGetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pTimingCfg)
{
    if (pCtx != NULL && pTimingCfg != NULL)
        return DrvPnlIfGetTimingConfig(pCtx, pTimingCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 195);
    return 0;
}

bool MhalPnlSetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pPowerCfg)
{
    if (pCtx != NULL && pPowerCfg != NULL)
        return DrvPnlIfSetPowerConfig(pCtx, pPowerCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 213);
    return 0;
}

bool MhalPnlGetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pPowerCfg)
{
    if (pCtx != NULL && pPowerCfg != NULL)
        return DrvPnlIfGetPowerConfig(pCtx, pPowerCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 231);
    return 0;
}

bool MhalPnlSetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pBackLightOnOffCfg)
{
    if (pCtx != NULL && pBackLightOnOffCfg != NULL)
        return DrvPnlIfSetBackLightOnOffConfig(pCtx, pBackLightOnOffCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 249);
    return 0;
}

bool MhalPnlGetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pBackLightOnOffCfg)
{
    if (pCtx != NULL && pBackLightOnOffCfg != NULL)
        return DrvPnlIfGetBackLightOnOffConfig(pCtx, pBackLightOnOffCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 267);
    return 0;
}

bool MhalPnlSetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pBackLightLevelCfg)
{
    if (pCtx != NULL && pBackLightLevelCfg != NULL)
        return DrvPnlIfSetBackLightLevelConfig(pCtx, pBackLightLevelCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 285);
    return 0;
}

bool MhalPnlGetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pBackLightLevelCfg)
{
    if (pCtx != NULL && pBackLightLevelCfg != NULL)
        return DrvPnlIfGetBackLightLevelConfig(pCtx, pBackLightLevelCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 303);
    return 0;
}

bool MhalPnlSetDrvCurrentConfig(void *pCtx, MhalPnlDrvCurrentConfig_t *pDrvCurrentCfg)
{
    if (pCtx != NULL && pDrvCurrentCfg != NULL)
        return DrvPnlIfSetDrvCurrentConfig(pCtx, pDrvCurrentCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 321);
    return 0;
}

bool MhalPnlSetTestPatternConfig(void *pCtx, MhalPnlTestPatternConfig_t *pTestPatternCfg)
{
    if (pCtx != NULL && pTestPatternCfg != NULL)
        return DrvPnlIfSetTestPatternConfig(pCtx, pTestPatternCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 339);
    return 0;
}

bool MhalPnlSetDebugLevel(void *pDbgLevel)
{
    if (pDbgLevel != NULL)
        return DrvPnlIfSetDbgLevel(pDbgLevel);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 355);
    return 0;
}

bool MhalPnlSetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg)
{
    if (pCtx != NULL && pUdParamCfg != NULL)
        return DrvPnlIfSetUnifiedParamConfig(pCtx, pUdParamCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 372);
    return 0;
}

bool MhalPnlGetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg)
{
    if (pCtx != NULL && pUdParamCfg != NULL)
        return DrvPnlIfGetUnifiedParamConfig(pCtx, pUdParamCfg);
    PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 387);
    return 0;
}
