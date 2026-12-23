#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/err.h>
#include <linux/of.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../hal/common/rgn_debug.h"
#include "../../../hal/common/hal_rgn_st.h"
#include "../../inc/drv_rgn_ctx.h"
#include "../../inc/drv_rgn_os.h"
#include "cam_os_wrapper.h"
#include "cam_clkgen.h"
#include "../../../hal/infinity6c/inc/hal_rgn_gop.h"

u32 DrvRgnOsGetChipRevision(void);

void *DrvRgnOsMemAlloc(u32 u32Size)
{
    return CamOsMemAlloc(u32Size);
}

void DrvRgnOsMemRelease(void *pPtr)
{
    CamOsMemRelease(pPtr);
}

u8 DrvRgnOsSetGopClkEnable(void *pCtx)
{
    u32                 u32clknum;
    struct device_node *pstDevNode = NULL;
    u32                 u32NumParents;
    struct clk **       ppstIpClks;

    HalGopGetClkIdx(pCtx, &u32clknum);
    pstDevNode = of_find_compatible_node(NULL, NULL, "sstar,rgn");
    if (pstDevNode)
    {
        u32NumParents = CamOfClkGetParentCount(pstDevNode);
        if (u32NumParents > u32clknum)
        {
            ppstIpClks = CamOsMemAlloc(sizeof(struct clk *) * u32NumParents);
            if (ppstIpClks == NULL)
            {
                return 0;
            }
            ppstIpClks[u32clknum] = of_clk_get(pstDevNode, u32clknum);
            if (IS_ERR(ppstIpClks[u32clknum]))
            {
                CamOsMemRelease(ppstIpClks);
                return 0;
            }
            CamClkPrepareEnable(ppstIpClks[u32clknum]);
            clk_put(ppstIpClks[u32clknum]);
            CamOsMemRelease(ppstIpClks);
        }
    }
    return 1;
}

u8 DrvRgnOsSetGopClkDisable(void *pCtx, u8 bEn)
{
    u32                 u32clknum;
    struct device_node *pstDevNode = NULL;
    u32                 u32NumParents;
    struct clk **       ppstIpClks;

    if (!bEn)
    {
        return 0;
    }
    HalGopGetClkIdx(pCtx, &u32clknum);
    pstDevNode = of_find_compatible_node(NULL, NULL, "sstar,rgn");
    if (pstDevNode)
    {
        u32NumParents = CamOfClkGetParentCount(pstDevNode);
        if (u32NumParents > u32clknum)
        {
            ppstIpClks = CamOsMemAlloc(sizeof(struct clk *) * u32NumParents);
            if (ppstIpClks == NULL)
            {
                return 0;
            }
            ppstIpClks[u32clknum] = of_clk_get(pstDevNode, u32clknum);
            if (IS_ERR(ppstIpClks[u32clknum]))
            {
                CamOsMemRelease(ppstIpClks);
                return 0;
            }
            CamClkDisableUnprepare(ppstIpClks[u32clknum]);
            clk_put(ppstIpClks[u32clknum]);
            CamOsMemRelease(ppstIpClks);
        }
    }
    return bEn == 1;
}

u32 DrvRgnOsGetChipRevision(void)
{
    return CamOsChipRevision();
}
