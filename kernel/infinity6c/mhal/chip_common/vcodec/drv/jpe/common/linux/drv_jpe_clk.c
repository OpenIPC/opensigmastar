#include "cam_os_wrapper.h"
#include "../../../../hal/common/inc/mhve_def.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../common/inc/drv_vcodec_common.h"
#include "../../sstar_v3/inc/drv_jpe_dev.h"
#include "../inc/drv_jpe_module.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/err.h>
#include <linux/of.h>
#include <linux/string.h>

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define JPE_CLK_MAX_RATE   384000000
#define JPE_CLK_CYCLE_BASE 524288000
#define JPE_CLK_CYCLE_MAX  0xff
#define JPE_CLK_MAX_PARENT 6

int DrvJpeSetDefaultClkAttribute(JpeDev_t *pstJpeDev, uint32 u32DevId);
int DrvJpeClkGetResourceMem(uint32 uDevId, void **ppBase, int *ps32Size);
int DrvJpeClkGetResourceIrq(uint32 u32DevId, int *ps32Irq);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

static uint32 g_u32JpeClock[1];

static inline uint32 _DrvJpeClkClkRate(JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    int         i;
    uint32      u32Best = 0, u32TempRate;
    struct clk *pstCkgClock = pstJpeDev->pClock[0];
    struct clk *pstClock;

    for (i = 0; i < JPE_CLK_MAX_PARENT; i++)
    {
        pstClock = CamClkGetParentByIndex(__CamClkGetHw(pstCkgClock), i)->clk;
        if (!pstClock)
            break;

        u32TempRate = CamClkGetRate(pstClock);
        if (DrvVcodecClockSpecialSourceDisable(u32TempRate))
            continue;

        if (u32Best < u32Rate && u32TempRate > u32Best)
            u32Best = u32TempRate;
        if (u32Best > u32Rate && u32TempRate >= u32Rate && u32TempRate <= u32Best)
            u32Best = u32TempRate;
    }

    return u32Best;
}

uint32 DrvJpeClkGetClock(uint32 u32DevId)
{
    if (u32DevId != 0)
    {
        VEN_ERR("%d is invalid device id \n", u32DevId);
        return JPE_CLK_MAX_RATE;
    }

    return g_u32JpeClock[u32DevId];
}

void DrvJpeClkSetClock(uint32 u32DevId, uint32 u32Clk)
{
    if (u32DevId != 0)
    {
        VEN_ERR("%d is invalid device id ignore set device clock\n", u32DevId);
        return;
    }

    g_u32JpeClock[u32DevId] = u32Clk;
}

int DrvJpeClkSetCycle(JpeDev_t *pstJpeDev, uint32 u32Rate)
{
    u32 u32Cycle;

    u32Cycle                    = (u64)u32Rate * 400 / JPE_CLK_CYCLE_BASE;
    pstJpeDev->u32ClockCycle[0] = min_t(u32, u32Cycle, JPE_CLK_CYCLE_MAX);
    u32Cycle                    = (u64)u32Rate * 32 / JPE_CLK_CYCLE_BASE;
    pstJpeDev->u32ClockCycle[1] = min_t(u32, u32Cycle, JPE_CLK_CYCLE_MAX);

    return 0;
}

int DrvJpeSetDefaultClkAttribute(JpeDev_t *pstJpeDev, uint32 u32DevId)
{
    DrvJpeClkSetClock(u32DevId, JPE_CLK_MAX_RATE);
    pstJpeDev->s32MaxClk = JPE_CLK_MAX_RATE;
    if (g_u32JpeClock[u32DevId] > pstJpeDev->s32MaxClk)
        g_u32JpeClock[u32DevId] = pstJpeDev->s32MaxClk;

    return 0;
}

int DrvJpeClkInit(JpeDev_t *pstJpeDev, uint32 u32DevId)
{
    struct device_node *pstDeviceNode;
    uint32              u32ClkRate;
    struct clk *        pstCkgClock;
    char                s8Buffer[32];

    DrvJpeSetDefaultClkAttribute(pstJpeDev, u32DevId);
    u32ClkRate = g_u32JpeClock[u32DevId];

    pstDeviceNode = of_find_compatible_node(NULL, NULL, "sstar,cedric-jpe");
    if (u32DevId == 0)
    {
        pstCkgClock = of_clk_get_by_name(pstDeviceNode, "CKG_jpe");
    }
    else
    {
        memset(s8Buffer, 0, sizeof(s8Buffer));
        sprintf(s8Buffer, "CKG_jpe%d", u32DevId);
        pstCkgClock = of_clk_get_by_name(pstDeviceNode, s8Buffer);
    }
    if (IS_ERR(pstCkgClock))
        return -1;

    pstJpeDev->pClock[0]    = pstCkgClock;
    pstJpeDev->nClockIdx    = 0;
    pstJpeDev->u32ClockRate = CamClkGetRate(pstCkgClock);

    u32ClkRate = _DrvJpeClkClkRate(pstJpeDev, u32ClkRate);
    if (!CamClkSetRate(pstJpeDev->pClock[0], u32ClkRate))
    {
        pstJpeDev->u32ClockRate = u32ClkRate;
        DrvJpeClkSetClock(u32DevId, u32ClkRate);
        DrvJpeClkSetCycle(pstJpeDev, u32ClkRate);
    }

    return 0;
}

int DrvJpeClkDeinit(JpeDev_t *pstJpeDev)
{
    struct clk *pstCkgClock = pstJpeDev->pClock[0];
    int         i;

    if (!pstCkgClock)
        return -1;

    if (pstJpeDev->uClkEnabled)
        DrvJpeClkEnableClock(pstJpeDev, 0);

    for (i = 0; i < JPE_CLK_MAX_PARENT; i++)
    {
        if (!pstJpeDev->pClock[i])
            break;
        clk_put(pstJpeDev->pClock[i]);
    }

    return 0;
}

int DrvJpeClkGetResourceMem(uint32 uDevId, void **ppBase, int *ps32Size)
{
    return 0;
}

int DrvJpeClkGetResourceIrq(uint32 u32DevId, int *ps32Irq)
{
    struct device_node *pstDeviceNode;

    if (!ps32Irq)
        return -1;

    pstDeviceNode = of_find_compatible_node(NULL, NULL, "sstar,cedric-jpe");
    if (!pstDeviceNode)
        return -1;

    *ps32Irq = CamIrqOfParseAndMap(pstDeviceNode, 0);

    return 0;
}

int DrvJpeClkEnableClock(JpeDev_t *pstJpeDev, int s32On)
{
    int         i;
    struct clk *pstClock;
    struct clk *pstCkgClock;

    if (!s32On)
    {
        for (i = 0; i < JPE_CLK_MAX_PARENT; i++)
        {
            pstCkgClock = pstJpeDev->pClock[i];
            if (!pstCkgClock)
                break;

            pstClock = CamClkGetParentByIndex(__CamClkGetHw(pstCkgClock), 0)->clk;
            CamClkSetParent(pstCkgClock, pstClock);
            CamClkDisableUnprepare(pstCkgClock);
        }
        pstJpeDev->uClkEnabled = 0;
    }
    else
    {
        for (i = 1; i < JPE_CLK_MAX_PARENT; i++)
        {
            pstCkgClock = pstJpeDev->pClock[i];
            if (!pstCkgClock)
                break;

            CamClkPrepareEnable(pstCkgClock);
        }

        pstCkgClock = pstJpeDev->pClock[0];
        CamClkSetRate(pstCkgClock, pstJpeDev->u32ClockRate);
        CamClkPrepareEnable(pstCkgClock);
        pstJpeDev->uClkEnabled = 1;
    }

    return 0;
}
