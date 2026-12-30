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

void *DrvPnlOsMemAlloc(unsigned int u32Size);
void DrvPnlOsMemRelease(void *pPtr);
void DrvPnlOsMsSleep(unsigned int u32Msec);
void DrvPnlOsUsSleep(unsigned int u32Usec);
bool DrvPnlOsPadMuxActive(void);
int DrvPnlOsPadMuxGetMode(void);
int DrvPnlOsGetMode(short unsigned int u16LinkType, short unsigned int u16OutputFormatBitMode);
bool DrvPnlOsSetDeviceNode(void *pPlatFormDev);
bool DrvPnlOsSetClkOn(void *pClkRate, unsigned int u32ClkRateSize);
bool DrvPnlOsSetClkOff(void);
#define _DRV_PNL_OS_C_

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

#define HAL_PNL_CLK_NUM               1
#define HAL_PNL_CLK_GET_MUX_ATTR(x)   (x == 0 ? 1 : 1)

#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif

struct device_node *gpPnlDeviceNode;

void *DrvPnlOsMemAlloc(unsigned int u32Size)
{
    return CamOsMemAlloc(u32Size);
}

void DrvPnlOsMemRelease(void *pPtr)
{
    CamOsMemRelease(pPtr);
}

void DrvPnlOsMsSleep(unsigned int u32Msec)
{
    CamOsMsSleep(u32Msec);
}

void DrvPnlOsUsSleep(unsigned int u32Usec)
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

int DrvPnlOsGetMode(short unsigned int u16LinkType, short unsigned int u16OutputFormatBitMode)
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

bool DrvPnlOsSetClkOn(void *pClkRate, unsigned int u32ClkRateSize)
{
    bool bRet = TRUE;
    unsigned long clk_rate;
    unsigned long *clk_rate_buf = (unsigned long *)pClkRate;
    u32 num_parents, idx;
    struct clk **pnl_clks;
    struct clk_hw *hw;

    if (gpPnlDeviceNode && pClkRate && u32ClkRateSize == HAL_PNL_CLK_NUM)
    {
        num_parents = CamOfClkGetParentCount(gpPnlDeviceNode);
        for (idx = 0; idx < u32ClkRateSize; idx++)
        {
            PNL_DBG(PNL_DBG_LEVEL_CLK, "%s %d, CLK_%d = %ld\n", __FUNCTION__, 137, idx, clk_rate_buf[idx]);
        }

        PNL_DBG(PNL_DBG_LEVEL_CLK, "%s %d num_parents:%d \n", __FUNCTION__, 140, num_parents);
        if (num_parents == HAL_PNL_CLK_NUM)
        {
            pnl_clks = CamOsMemAlloc((sizeof(struct clk *) * num_parents));

            if (pnl_clks == NULL)
            {
                PNL_ERR("%s %d Alloc pnl_clks is NULL\n", __FUNCTION__, 147);
                return 0;
            }

            for (idx = 0; idx < num_parents; idx++)
            {
                pnl_clks[idx] = of_clk_get(gpPnlDeviceNode, idx);
                if (IS_ERR(pnl_clks[idx]))
                {
                    PNL_ERR("%s %d, Fail to get [Pnl] %s\n", __FUNCTION__, 157,
                            CamOfClkGetParentName(gpPnlDeviceNode, idx));
                    CamOsMemRelease(pnl_clks);
                    return 0;
                }

                clk_rate = clk_rate_buf[idx];
            hw = CamClkGetParentByIndex(__CamClkGetHw(pnl_clks[idx]), clk_rate);
            CamClkSetParent(pnl_clks[idx], hw->clk);

                PNL_DBG(PNL_DBG_LEVEL_CLK, "%s %d, [Pnl] num_parents:%d-%d %20s %ld\n", __FUNCTION__, 178,
                        num_parents, idx + 1, CamOfClkGetParentName(gpPnlDeviceNode, idx), clk_rate);

                CamClkPrepareEnable(pnl_clks[idx]);
                clk_put(pnl_clks[idx]);
            }

            CamOsMemRelease(pnl_clks);
        }
        else
        {
            bRet = FALSE;
            PNL_ERR("%s %d, num_parents %d != %d\n", __FUNCTION__, 189, num_parents, HAL_PNL_CLK_NUM);
        }
    }
    else
    {
        bRet = FALSE;
        PNL_ERR("%s %d, Param Null, DeviceNode:%x, ClkRate:%x, ClkSize:%ld\n", __FUNCTION__, 196,
                gpPnlDeviceNode, pClkRate, u32ClkRateSize);
    }

    return bRet;
}

bool DrvPnlOsSetClkOff(void)
{
    u32 uVar1;
    u32 *p0;
    void *pvVar2;

    if (gpPnlDeviceNode != NULL)
    {
        uVar1 = CamOfClkGetParentCount(gpPnlDeviceNode);
        if (_gu32PnlDbgLevel & 0x20)
            CamOsPrintf("%s %d num_parents:%d\n", __FUNCTION__, 0xd3, uVar1);
        if (uVar1 == 1)
        {
            p0 = CamOsMemAlloc(4);
            if (p0 == NULL)
            {
                CamOsPrintf("\x1b[1;31m%s %d Alloc pnl_clks is NULL\n\x1b[m", __FUNCTION__, 0xda);
            }
            else
            {
                pvVar2 = of_clk_get(gpPnlDeviceNode,0);
                *p0 = pvVar2;
                if (pvVar2 < (void *)0xfffff001)
                {
                    if (_gu32PnlDbgLevel & 0x20)
                    {
                        pvVar2 = CamOfClkGetParentName(gpPnlDeviceNode,0);
                        CamOsPrintf("%s %d, [Pnl] %d-%d, %20s Off\n", __FUNCTION__, 237, 1, 1, pvVar2);
                    }
                    pvVar2 = (void *)*p0;
                    CamClkDisable(pvVar2);
                    CamClkUnprepare(pvVar2);
                    clk_put((void *)*p0);
                    CamOsMemRelease(p0);
                    return true;
                }
                pvVar2 = CamOfClkGetParentName(gpPnlDeviceNode,0);
                CamOsPrintf("\x1b[1;31m%s %d, Fail to get [Pnl] %s\n\x1b[m", __FUNCTION__, 229, pvVar2);
                CamOsMemRelease(p0);
            }
            return false;
        }
        return false;
    }
    return false;
}

EXPORT_SYMBOL(MhalPnlCreateInstance);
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
