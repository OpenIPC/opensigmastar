#define __MHAL_PNL_C__

#include "../pub/mhal_pnl_datatype.h"
#include "../pub/mhal_pnl.h"
#include "../../../hal/pub/pnl_debug.h"
#include "../../pnl/pub/drv_pnl_if.h"
#include "cam_os_wrapper.h"

bool MhalPnlCreateInstance(void **pCtx, MhalPnlLinkType_e enLinkType);
bool MhalPnlCreateInstanceEx(void **pCtx, MhalPnlLinkType_e enLinkType, u16 u16Id);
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

bool MhalPnlCreateInstanceEx(void **pCtx, MhalPnlLinkType_e enLinkType, u16 u16Id)
{
    return DrvPnlIfCreateInstance(pCtx, enLinkType, u16Id);
}

bool MhalPnlDestroyInstance(void *pCtx)
{
    bool bRet;

    if (pCtx == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 79);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfDestroyInstance(pCtx);
    }
    return bRet;
}

bool MhalPnlSetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg)
{
    bool bRet = 1;

    if (pCtx == NULL || pParamCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 96);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetParamConfig(pCtx, pParamCfg);
    }
    return bRet;
}

bool MhalPnlGetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg)
{
    bool bRet;

    if (pCtx == NULL || pParamCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 113);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfGetParamConfig(pCtx, pParamCfg);
    }
    return bRet;
}

bool MhalPnlSetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pMipiDsiCfg)
{
    bool bRet;

    if (pCtx == NULL || pMipiDsiCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 130);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetMipiDsiConfig(pCtx, pMipiDsiCfg);
    }
    return bRet;
}

bool MhalPnlGetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pMipiDsiCfg)
{
    bool bRet;

    if (pCtx == NULL || pMipiDsiCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 147);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfGetMipiDsiConfig(pCtx, pMipiDsiCfg);
    }
    return bRet;
}

bool MhalPnlSetSscConfig(void *pCtx, MhalPnlSscConfig_t *pSscCfg)
{
    bool bRet;

    if (pCtx == NULL || pSscCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 165);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetSscConfig(pCtx, pSscCfg);
    }
    return bRet;
}

bool MhalPnlSetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pTimingCfg)
{
    bool bRet;

    if (pCtx == NULL || pTimingCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 183);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetTimingConfig(pCtx, pTimingCfg);
    }
    return bRet;
}

bool MhalPnlGetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pTimingCfg)
{
    bool bRet;

    if (pCtx == NULL || pTimingCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 201);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfGetTimingConfig(pCtx, pTimingCfg);
    }
    return bRet;
}

bool MhalPnlSetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pPowerCfg)
{
    bool bRet;

    if (pCtx == NULL || pPowerCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 219);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetPowerConfig(pCtx, pPowerCfg);
    }
    return bRet;
}

bool MhalPnlGetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pPowerCfg)
{
    bool bRet;

    if (pCtx == NULL || pPowerCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 237);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfGetPowerConfig(pCtx, pPowerCfg);
    }
    return bRet;
}

bool MhalPnlSetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pBackLightOnOffCfg)
{
    bool bRet;

    if (pCtx == NULL || pBackLightOnOffCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 255);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetBackLightOnOffConfig(pCtx, pBackLightOnOffCfg);
    }
    return bRet;
}

bool MhalPnlGetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pBackLightOnOffCfg)
{
    bool bRet;

    if (pCtx == NULL || pBackLightOnOffCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 273);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfGetBackLightOnOffConfig(pCtx, pBackLightOnOffCfg);
    }
    return bRet;
}

bool MhalPnlSetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pBackLightLevelCfg)
{
    bool bRet;

    if (pCtx == NULL || pBackLightLevelCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 291);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetBackLightLevelConfig(pCtx, pBackLightLevelCfg);
    }
    return bRet;
}

bool MhalPnlGetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pBackLightLevelCfg)
{
    bool bRet;

    if (pCtx == NULL || pBackLightLevelCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 309);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfGetBackLightLevelConfig(pCtx, pBackLightLevelCfg);
    }
    return bRet;
}

bool MhalPnlSetDrvCurrentConfig(void *pCtx, MhalPnlDrvCurrentConfig_t *pDrvCurrentCfg)
{
    bool bRet;

    if (pCtx == NULL || pDrvCurrentCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 327);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetDrvCurrentConfig(pCtx, pDrvCurrentCfg);
    }
    return bRet;
}

bool MhalPnlSetTestPatternConfig(void *pCtx, MhalPnlTestPatternConfig_t *pTestPatternCfg)
{
    bool bRet;

    if (pCtx == NULL || pTestPatternCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 345);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetTestPatternConfig(pCtx, pTestPatternCfg);
    }
    return bRet;
}

bool MhalPnlSetDebugLevel(void *pDbgLevel)
{
    bool bRet;

    if (pDbgLevel == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 361);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetDbgLevel(pDbgLevel);
    }
    return bRet;
}

bool MhalPnlSetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg)
{
    bool bRet;

    if (pCtx == NULL || pUdParamCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 378);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfSetUnifiedParamConfig(pCtx, pUdParamCfg);
    }
    return bRet;
}

bool MhalPnlGetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg)
{
    bool bRet;

    if (pCtx == NULL || pUdParamCfg == NULL)
    {
        PNL_ERR("%s %d, Param Empty\n", __FUNCTION__, 393);
        bRet = 0;
    }
    else
    {
        bRet = DrvPnlIfGetUnifiedParamConfig(pCtx, pUdParamCfg);
    }
    return bRet;
}
