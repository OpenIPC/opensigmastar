#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/err.h>
#include <linux/ioport.h>
#include "cam_os_wrapper.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/i6e/common/inc/mhve_def.h"
#include "../../../common/inc/drv_codec_module.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../sstar_v2/inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_jpe_dev.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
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
    void *pvVar1;
    u32 uVar2;
    u32 uVar3;
    u32 p1;
    struct clk *p0;

    uVar3 = 0;
    p0 = pJpeDev->pClock[0];
    for (p1 = 0; p1 < 6; p1++)
    {
        pvVar1 = __CamClkGetHw(p0);
        pvVar1 = CamClkGetParentByIndex(pvVar1,p1);
        if (*(void **)((int)pvVar1 + 4) == NULL)
            break;
        uVar2 = CamClkGetRate(*(void **)((int)pvVar1 + 4));
        if (3 < ven_log_filters[3].log_level)
            CamOsPrintf("[ven-d][%s] clksource[%d] rate: %d\n", ven_log_filters[3].tag_str, p1, uVar2);
        if (((int)uVar3 < rate) && ((int)uVar3 < (int)uVar2))
            uVar3 = uVar2;
        if (((rate < (int)uVar3) && (rate <= (int)uVar2)) && ((int)uVar2 <= (int)uVar3))
            uVar3 = uVar2;
    }
    if (3 >= ven_log_filters[3].log_level)
        return uVar3;
    CamOsPrintf("[ven-d][%s] sle clkrate: %d\n", ven_log_filters[3].tag_str, uVar3);
    return uVar3;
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
    int iVar1;
    int iVar3;
    struct clk *pcVar4;

    if (pJpeDev->pClock[0] == NULL)
    {
        if (-1 >= ven_log_filters[3].log_level)
            return -1;
        CamOsPrintf("[ven-e][%s] invalid clk handle!\n", ven_log_filters[3].tag_str);
        return -1;
    }
    if (bOn != 0)
    {
        for (iVar3 = 1; iVar3 < 6; iVar3++)
        {
            pcVar4 = pJpeDev->pClock[iVar3];
            if (pcVar4 == NULL)
                break;
            if (3 < ven_log_filters[3].log_level)
                CamOsPrintf("[ven-d][%s] enable clock[%d]\n", ven_log_filters[3].tag_str, iVar3);
            iVar1 = CamClkPrepare(pcVar4);
            if ((iVar1 == 0) && (iVar1 = CamClkEnable(pcVar4), iVar1 != 0))
                CamClkUnprepare(pcVar4);
        }
        pcVar4 = pJpeDev->pClock[0];
        if (2 < ven_log_filters[3].log_level)
            CamOsPrintf("[ven-i][%s] enable clock[0] @%d(hz)\n", ven_log_filters[3].tag_str, pJpeDev->nClockRate);
        CamClkSetRate(pcVar4,pJpeDev->nClockRate);
        iVar3 = CamClkPrepare(pcVar4);
        if ((iVar3 == 0) && (iVar3 = CamClkEnable(pcVar4), iVar3 != 0))
            CamClkUnprepare(pcVar4);
        iVar3 = 0;
        pJpeDev->uClkEnabled = 1;
        return iVar3;
    }
    for (iVar3 = 0; iVar3 < 6; iVar3++)
    {
        pcVar4 = pJpeDev->pClock[iVar3];
        if (pcVar4 == NULL)
            break;
        iVar1 = CamClkGetParentByIndex(__CamClkGetHw(pcVar4),0);
        CamClkSetParent(pcVar4,*(u32 *)(iVar1 + 4));
        CamClkDisable(pcVar4);
        CamClkUnprepare(pcVar4);
        if (3 < ven_log_filters[3].log_level)
            CamOsPrintf("[ven-d][%s] disable clock[%d]\n", ven_log_filters[3].tag_str, iVar3);
    }
    pJpeDev->uClkEnabled = 0;
    return 0;
}
