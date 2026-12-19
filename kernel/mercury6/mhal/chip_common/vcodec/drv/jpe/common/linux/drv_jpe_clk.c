#include "cam_os_wrapper.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/m6/common/inc/mhve_def.h"
#include "../../../sstar_v2/inc/drv_codec40_common.h"
#include "../../../common/inc/drv_vcodec_common.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../sstar_v2/inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_jpe_dev.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/err.h>
#include <linux/ioport.h>
#include "ms_platform.h"

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                                             \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

extern unsigned int jpe_clock;

int JpeDevClkRate(JpeDev_t *pJpeDev, int rate);
int JpeDevClkInit(JpeDev_t *pJpeDev, u32 uDevId, u32 clk_rate);
int JpeDevClkDeinit(JpeDev_t *pJpeDev);
int JpeDevGetResourceMem(u32 uDevId, void **ppBase, int *pSize);
int JpeDevGetResourceIrq(u32 uDevId, int *pIrq);
int JpeDevClkOn(JpeDev_t *pJpeDev, int bOn);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

int JpeDevClkRate(JpeDev_t *pJpeDev, int rate)
{
    int i, best = 0, r;
    struct clk *clock = pJpeDev->pClock[0];
    struct clk *clk;

    for (i = 0; i < 6; i++)
    {
        clk = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
        if (!clk)
            break;

        r = CamClkGetRate(clk);

        if (vcodec_clock_special_source_disable(r))
            continue;

        VEN_DBG("clksource[%d] rate: %d\n", i, r);

        if (best < rate && r > best)
            best = r;
        if (best > rate && r >= rate && r <= best)
            best = r;
    }

    VEN_DBG("sle clkrate: %d\n", best);

    return best;
}

int JpeDevClkInit(JpeDev_t *pJpeDev, u32 uDevId, u32 clk_rate)
{
    struct device_node *np;
    int clkrate;
    int i;
    struct clk *clock;

    np = of_find_compatible_node(NULL, NULL, "sstar,cedric-jpe");
    clock = of_clk_get_by_name(np, "CKG_jpe");
    if (IS_ERR(clock))
        return -1;

    pJpeDev->pClock[0] = clock;
    pJpeDev->nClockIdx = 0;
    pJpeDev->nClockRate = CamClkGetRate(clock);

    for (i = 1; i < 6; i++)
    {
        clock = of_clk_get(np, i);
        if (IS_ERR(clock))
            break;
        pJpeDev->pClock[i] = clock;
    }

    clkrate = JpeDevClkRate(pJpeDev, clk_rate);
    if (!CamClkSetRate(pJpeDev->pClock[0], clkrate))
    {
        pJpeDev->nClockRate = clkrate;
        jpe_clock = clkrate;
    }

    return 0;
}

int JpeDevClkDeinit(JpeDev_t *pJpeDev)
{
    struct clk *clock = pJpeDev->pClock[0];

    if (!clock)
        return -1;

    if (pJpeDev->uClkEnabled)
        JpeDevClkOn(pJpeDev, 0);

    {
        int i;

        for (i = 0; i < 6; i++)
        {
            if (!pJpeDev->pClock[i])
                break;
            clk_put(pJpeDev->pClock[i]);
        }
    }

    return 0;
}

int JpeDevGetResourceMem(u32 uDevId, void **ppBase, int *pSize)
{
    struct device_node *np;
    struct resource res;

    if (!ppBase || !pSize)
        return -1;

    np = of_find_compatible_node(NULL, NULL, "sstar,cedric-jpe");
    if (!np)
        return -1;

    if (CamOfAddressToResource(np, 0, &res))
        return -1;

    VEN_DBG("res.start: %p    res.end: %p\n", res.start, res.end);

    *ppBase = (void *)(IO_ADDRESS(res.start));
    *pSize = res.end - res.start;

    return 0;
}

int JpeDevGetResourceIrq(u32 uDevId, int *pIrq)
{
    struct device_node *np;

    if (!pIrq)
        return -1;

    np = of_find_compatible_node(NULL, NULL, "sstar,cedric-jpe");
    if (!np)
        return -1;

    *pIrq = CamIrqOfParseAndMap(np, 0);

    return 0;
}

int JpeDevClkOn(JpeDev_t *pJpeDev, int bOn)
{
    int i;
    struct clk *parent;
    struct clk *clk;

    if (!pJpeDev->pClock[0])
    {
        VEN_ERR("invalid clk handle!\n");
        return -1;
    }

    if (!bOn)
    {
        for (i = 0; i < 6; i++)
        {
            clk = pJpeDev->pClock[i];
            if (!clk)
                break;

            parent = CamClkGetParentByIndex(__CamClkGetHw(clk), 0)->clk;
            CamClkSetParent(clk, parent);
            CamClkDisableUnprepare(clk);

            VEN_DBG("disable clock[%d]\n", i);
        }
        pJpeDev->uClkEnabled = 0;
    }
    else
    {
        for (i = 1; i < 6; i++)
        {
            VEN_DBG("enable clock[%d]\n", i - 1);

            clk = pJpeDev->pClock[i];
            if (!clk)
                break;

            CamClkPrepareEnable(clk);
        }

        VEN_INFO("enable clock[0] @%d(hz)\n", pJpeDev->nClockRate);

        clk = pJpeDev->pClock[0];
        CamClkSetRate(clk, pJpeDev->nClockRate);
        CamClkPrepareEnable(clk);
        pJpeDev->uClkEnabled = 1;
    }

    return 0;
}
