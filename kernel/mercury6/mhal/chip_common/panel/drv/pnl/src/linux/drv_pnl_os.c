#define _DRV_PNL_OS_C_

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/err.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include "../../../../hal/pub/pnl_debug.h"
#include "cam_os_wrapper.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "mdrv_padmux.h"
#include "mdrv_puse.h"
#include "../../inc/drv_pnl_os.h"
#include "../../../mipnl/pub/mhal_pnl_datatype.h"

bool MhalPnlCreateInstance(void **pCtx, MhalPnlLinkType_e enLinkType);
bool MhalPnlCreateInstanceEx(void **pCtx, MhalPnlLinkType_e enLinkType, u16 u16Id);
bool MhalPnlDestroyInstance(void *pCtx);
bool MhalPnlGetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pBackLightLevelCfg);
bool MhalPnlGetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pBackLightOnOffCfg);
bool MhalPnlGetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pMipiDsiCfg);
bool MhalPnlGetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg);
bool MhalPnlGetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pPowerCfg);
bool MhalPnlGetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pTimingCfg);
bool MhalPnlGetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg);
bool MhalPnlSetBackLightLevelConfig(void *pCtx, MhalPnlBackLightLevelConfig_t *pBackLightLevelCfg);
bool MhalPnlSetBackLightOnOffConfig(void *pCtx, MhalPnlBackLightOnOffConfig_t *pBackLightOnOffCfg);
bool MhalPnlSetDebugLevel(void *pDbgLevel);
bool MhalPnlSetDrvCurrentConfig(void *pCtx, MhalPnlDrvCurrentConfig_t *pDrvCurrentCfg);
bool MhalPnlSetMipiDsiConfig(void *pCtx, MhalPnlMipiDsiConfig_t *pMipiDsiCfg);
bool MhalPnlSetParamConfig(void *pCtx, MhalPnlParamConfig_t *pParamCfg);
bool MhalPnlSetPowerConfig(void *pCtx, MhalPnlPowerConfig_t *pPowerCfg);
bool MhalPnlSetSscConfig(void *pCtx, MhalPnlSscConfig_t *pSscCfg);
bool MhalPnlSetTestPatternConfig(void *pCtx, MhalPnlTestPatternConfig_t *pTestPatternCfg);
bool MhalPnlSetTimingConfig(void *pCtx, MhalPnlTimingConfig_t *pTimingCfg);
bool MhalPnlSetUnifiedParamConfig(void *pCtx, MhalPnlUnifiedParamConfig_t *pUdParamCfg);

#define DRV_PNL_OS_OUTPUT_565BIT_MODE 0x03
#define DRV_PNL_OS_LINK_TTL           0x00

#define HAL_PNL_CLK_NUM               0
#define HAL_PNL_CLK_GET_MUX_ATTR(x)   (x == 0 ? 1 : 1)

#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif

struct device_node *gpPnlDeviceNode = NULL;

void *DrvPnlOsMemAlloc(u32 u32Size)
{
    return CamOsMemAlloc(u32Size);
}

void DrvPnlOsMemRelease(void *pPtr)
{
    CamOsMemRelease(pPtr);
}

void DrvPnlOsMsSleep(u32 u32Msec)
{
    CamOsMsSleep(u32Msec);
}

void DrvPnlOsUsSleep(u32 u32Usec)
{
    CamOsUsSleep(u32Usec);
}

bool DrvPnlOsPadMuxActive(void)
{
    bool bRet = mdrv_padmux_active() ? 1 : 0;
    return bRet;
}

int DrvPnlOsPadMuxGetMode(void)
{
    return mdrv_padmux_getmode(MDRV_PUSE_TTL_CLK);
}

int DrvPnlOsGetMode(u16 u16LinkType, u16 u16OutputFormatBitMode)
{
    int Ret = 0;
    u32 u32Mode = 0;

    if (gpPnlDeviceNode)
    {
        if (u16LinkType == DRV_PNL_OS_LINK_TTL)
        {
            if (u16OutputFormatBitMode == DRV_PNL_OS_OUTPUT_565BIT_MODE)
            {
                Ret = CamofPropertyReadU32(gpPnlDeviceNode, "ttl-16bit-mode", &u32Mode);
            }
            else
            {
                Ret = CamofPropertyReadU32(gpPnlDeviceNode, "ttl-24bit-mode", &u32Mode);
            }
        }
    }

    return (Ret == 0) ? u32Mode : 0;
}

bool DrvPnlOsSetDeviceNode(void *pPlatFormDev)
{
    gpPnlDeviceNode = ((struct platform_device *)pPlatFormDev)->dev.of_node;

    if (gpPnlDeviceNode)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

bool DrvPnlOsSetClkOn(void *pClkEn, void *pClkRate, u32 u32ClkRateSize)
{
    bool bRet = TRUE;
    unsigned long clk_rate;
    unsigned long *clk_rate_buf = (unsigned long *)pClkRate;
    bool *clk_en_buf = (bool *)pClkEn;
    u32 num_parents, idx;
    struct clk **pnl_clks;
    struct clk_hw *hw_parent;

    if (gpPnlDeviceNode && pClkRate && u32ClkRateSize == HAL_PNL_CLK_NUM)
    {
        num_parents = CamOfClkGetParentCount(gpPnlDeviceNode);
        for (idx = 0; idx < u32ClkRateSize; idx++)
        {
            PNL_DBG(PNL_DBG_LEVEL_CLK, "%s %d, CLK_%d = %d, %ld\n", __FUNCTION__, 239, idx, clk_en_buf[idx],
                    clk_rate_buf[idx]);
        }

        PNL_DBG(PNL_DBG_LEVEL_CLK, "%s %d num_parents:%d \n", __FUNCTION__, 242, num_parents);
        if (num_parents == HAL_PNL_CLK_NUM)
        {
            pnl_clks = CamOsMemAlloc((sizeof(struct clk *) * num_parents));

            if (pnl_clks == NULL)
            {
                PNL_ERR("%s %d Alloc pnl_clks is NULL\n", __FUNCTION__, 249);
                return 0;
            }

            for (idx = 0; idx < num_parents; idx++)
            {
                pnl_clks[idx] = of_clk_get(gpPnlDeviceNode, idx);
                if (IS_ERR(pnl_clks[idx]))
                {
                    PNL_ERR("%s %d, Fail to get [Pnl] %s\n", __FUNCTION__, 257,
                            CamOfClkGetParentName(gpPnlDeviceNode, idx));
                    CamOsMemRelease(pnl_clks);
                    return 0;
                }

                if (HAL_PNL_CLK_GET_MUX_ATTR(idx) == 1)
                {
                    clk_rate = clk_rate_buf[idx];
                    hw_parent = CamClkGetParentByIndex(__CamClkGetHw(pnl_clks[idx]), clk_rate);
                    CamClkSetParent(pnl_clks[idx], hw_parent->clk);
                }
                else
                {
                    clk_rate = CamClkRoundRate(pnl_clks[idx], clk_rate_buf[idx]);
                    CamClkSetRate(pnl_clks[idx], clk_rate + 1000000);
                }

                PNL_DBG(PNL_DBG_LEVEL_CLK, "%s %d, [Pnl] num_parents:%d-%d %20s %ld\n", __FUNCTION__, 280,
                        num_parents, idx + 1, CamOfClkGetParentName(gpPnlDeviceNode, idx), clk_rate);

                CamClkPrepareEnable(pnl_clks[idx]);
                clk_put(pnl_clks[idx]);
            }

            CamOsMemRelease(pnl_clks);
        }
        else
        {
            bRet = FALSE;
            PNL_ERR("%s %d, num_parents %d != %d\n", __FUNCTION__, 296, num_parents, HAL_PNL_CLK_NUM);
        }
    }
    else
    {
        bRet = FALSE;
        PNL_ERR("%s %d, Param Null, DeviceNode:%x, ClkRate:%x, ClkSize:%ld\n", __FUNCTION__, 302,
                gpPnlDeviceNode, pClkRate, u32ClkRateSize);
    }

    return bRet;
}

bool DrvPnlOsSetClkOff(void *pClkEn, void *pClkRate, u32 u32ClkRateSize)
{
    bool bRet = TRUE;
    u32 num_parents, idx;
    struct clk_hw *hw_parent;
    struct clk **pnl_clks;
    unsigned long clk_rate;
    unsigned long *clk_rate_buf = (unsigned long *)pClkRate;
    bool *clk_en_buf = (bool *)pClkEn;

    if (gpPnlDeviceNode)
    {
        num_parents = CamOfClkGetParentCount(gpPnlDeviceNode);

        PNL_DBG(PNL_DBG_LEVEL_CLK, "%s %d num_parents:%d\n", __FUNCTION__, 336, num_parents);
        if (num_parents == HAL_PNL_CLK_NUM)
        {
            pnl_clks = CamOsMemAlloc((sizeof(struct clk *) * num_parents));

            if (pnl_clks == NULL)
            {
                PNL_ERR("%s %d Alloc pnl_clks is NULL\n", __FUNCTION__, 343);
                return 0;
            }

            for (idx = 0; idx < num_parents; idx++)
            {
                pnl_clks[idx] = of_clk_get(gpPnlDeviceNode, idx);
                if (IS_ERR(pnl_clks[idx]))
                {
                    PNL_ERR("%s %d, Fail to get [Pnl] %s\n", __FUNCTION__, 352,
                            CamOfClkGetParentName(gpPnlDeviceNode, idx));
                    CamOsMemRelease(pnl_clks);
                    return 0;
                }
                else
                {
                    PNL_DBG(PNL_DBG_LEVEL_CLK, "%s %d, [Pnl] %d-%d, %20s Off\n", __FUNCTION__, 359, num_parents,
                            idx + 1, CamOfClkGetParentName(gpPnlDeviceNode, idx));

                    if (HAL_PNL_CLK_GET_MUX_ATTR(idx) == 1)
                    {
                        clk_rate = clk_rate_buf[idx];
                        hw_parent = CamClkGetParentByIndex(__CamClkGetHw(pnl_clks[idx]), clk_rate);
                        CamClkSetParent(pnl_clks[idx], hw_parent->clk);
                    }
                    else
                    {
                        clk_rate = CamClkRoundRate(pnl_clks[idx], clk_rate_buf[idx]);
                        CamClkSetRate(pnl_clks[idx], clk_rate + 1000000);
                    }

                    if (clk_en_buf[idx] == 0)
                    {
                        CamClkDisableUnprepare(pnl_clks[idx]);
                    }
                }
                clk_put(pnl_clks[idx]);
            }
            CamOsMemRelease(pnl_clks);
        }
        else
        {
            bRet = FALSE;
        }
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

EXPORT_SYMBOL(MhalPnlCreateInstance);
EXPORT_SYMBOL(MhalPnlCreateInstanceEx);
EXPORT_SYMBOL(MhalPnlDestroyInstance);
EXPORT_SYMBOL(MhalPnlSetParamConfig);
EXPORT_SYMBOL(MhalPnlGetParamConfig);
EXPORT_SYMBOL(MhalPnlSetMipiDsiConfig);
EXPORT_SYMBOL(MhalPnlGetMipiDsiConfig);
EXPORT_SYMBOL(MhalPnlSetSscConfig);
EXPORT_SYMBOL(MhalPnlSetTimingConfig);
EXPORT_SYMBOL(MhalPnlGetTimingConfig);
EXPORT_SYMBOL(MhalPnlSetPowerConfig);
EXPORT_SYMBOL(MhalPnlGetPowerConfig);
EXPORT_SYMBOL(MhalPnlSetBackLightOnOffConfig);
EXPORT_SYMBOL(MhalPnlGetBackLightOnOffConfig);
EXPORT_SYMBOL(MhalPnlSetBackLightLevelConfig);
EXPORT_SYMBOL(MhalPnlGetBackLightLevelConfig);
EXPORT_SYMBOL(MhalPnlSetDrvCurrentConfig);
EXPORT_SYMBOL(MhalPnlSetTestPatternConfig);
EXPORT_SYMBOL(MhalPnlSetDebugLevel);
EXPORT_SYMBOL(MhalPnlSetUnifiedParamConfig);
EXPORT_SYMBOL(MhalPnlGetUnifiedParamConfig);
EXPORT_SYMBOL(DrvPnlOsMemRelease);
EXPORT_SYMBOL(DrvPnlOsMemAlloc);
