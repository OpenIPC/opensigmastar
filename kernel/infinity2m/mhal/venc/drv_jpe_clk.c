#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "drv_jpe_dev.h"
#include "ms_platform.h"

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

unsigned int jpe_clock = 320000000;

int JpeDevClkRate(JpeDev_t *mdev, int rate)
{
    struct clk *clock = mdev->pClock[0];
    struct clk *clk;
    int i, best = 0, r;

    for (i = 0; i < 6; i++)
    {
        clk = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
        if (!clk)
        {
            break;
        }
        r = CamClkGetRate(clk);
        VEN_DBG("clksource[%d] rate: %d\n", i, r);
        if (rate > best && r > best)
            best = r;
        if (rate < best && r >= rate && r <= best)
            best = r;
    }
    VEN_DBG("sle clkrate: %d\n", best);

    return best;
}

int JpeDevClkInit(JpeDev_t *mdev, u32 uDevId)
{
    struct device_node *np;
    struct clk *clock;
    int clkrate;
    int i;

    np = of_find_compatible_node(NULL, NULL, "sstar,cedric-jpe");
    clock = of_clk_get_by_name(np, "CKG_jpe");
    if (IS_ERR(clock))
    {
        return -1;
    }

    mdev->pClock[0] = clock;
    mdev->nClockIdx = 0;
    mdev->nClockRate = CamClkGetRate(clock);

    for (i = 1; i < 6; i++)
    {
        clock = of_clk_get(np, i);
        if (IS_ERR(clock))
        {
            break;
        }
        mdev->pClock[i] = clock;
    }

    clkrate = JpeDevClkRate(mdev, jpe_clock);
    if (!CamClkSetRate(mdev->pClock[0], clkrate))
    {
        mdev->nClockRate = clkrate;
    }

    return 0;
}

int JpeDevClkDeinit(JpeDev_t *mdev)
{
    int i;
    struct clk *clock = mdev->pClock[0];

    if (!clock)
    {
        return -1;
    }
    JpeDevQuiet(mdev);
    if (mdev->clk_enabled)
    {
        JpeDevClkOn(mdev, 0);
    }

    for (i = 0; i < 6 && mdev->pClock[i]; i++)
    {
        clk_put(mdev->pClock[i]);
        mdev->pClock[i] = NULL;
    }

    return 0;
}

int JpeDevGetResourceMem(u32 uDevId, void **ppBase, int *pSize)
{
    struct device_node *np;
    struct resource res;

    if (!ppBase || !pSize)
    {
        return -1;
    }

    np = of_find_compatible_node(NULL, NULL, "sstar,cedric-jpe");
    if (!np || CamOfAddressToResource(np, 0, &res))
    {
        return -1;
    }

    VEN_DBG("res.start: %p    res.end: %p\n", res.start, res.end);

    *ppBase = (void *)(IO_ADDRESS(res.start));
    *pSize = res.end - res.start;

    return 0;
}

int JpeDevGetResourceIrq(u32 uDevId, int *pIrq)
{
    struct device_node *np;

    if (!pIrq)
    {
        return -1;
    }

    np = of_find_compatible_node(NULL, NULL, "sstar,cedric-jpe");
    if (!np)
    {
        return -1;
    }

    *pIrq = CamIrqOfParseAndMap(np, 0);

    return 0;
}

int JpeDevClkOn(JpeDev_t *mdev, int bOn)
{
    int i;
    struct clk *clk;

    if (!mdev->pClock[0])
    {
        VEN_ERR("invalid clk handle!\n");
        return -1;
    }

    if (!bOn)
    {
        i = 0;
        while (i < 6 && (clk = mdev->pClock[i++]))
        {
            CamClkDisableUnprepare(clk);
            VEN_DBG("disable clock[%d]\n", i - 1);
        }
        mdev->clk_enabled = 0;
        return 0;
    }

    i = 0;
    while (i < 6 && (clk = mdev->pClock[i++]))
    {
        VEN_DBG("enable clock[%d]\n", i - 1);
        CamClkPrepareEnable(clk);
    }

    clk = mdev->pClock[0];
    VEN_INFO("enable clock[0] @%d(hz)\n", mdev->nClockRate);
    CamClkSetRate(clk, mdev->nClockRate);
    CamClkPrepareEnable(clk);
    mdev->clk_enabled = 1;

    return 0;
}
