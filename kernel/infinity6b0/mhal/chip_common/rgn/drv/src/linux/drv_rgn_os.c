#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/moduleparam.h>
#include "../../../hal/infinity6b0/inc/hal_gop.h"
#include "../../inc/drv_gop.h"
#include "../../inc/linux/rgn_debug.h"
#include "../../../hal/common/hal_gop_if.h"
#include "cam_os_wrapper.h"
#include "../../../hal/common/hal_rgn_if.h"
#include "cam_clkgen.h"
#include "../../inc/drv_rgn_os.h"

unsigned char DrvRgnOsSetGopClkEnable(DrvGopIdType_e eGopId);
unsigned char DrvRgnOsSetGopClkDisable(DrvGopIdType_e eGopId, unsigned char bEn);

unsigned char DrvGopClkEnable(DrvGopIdType_e);
unsigned char DrvGopClkDisable(DrvGopIdType_e, unsigned char);

long unsigned int gGopDmaThd;
module_param(gGopDmaThd, ulong, 0644);
unsigned char _DrvGopTransId(DrvGopIdType_e eGopId, HalGopIdType_e *pHalId);

unsigned char DrvRgnOsSetGopClkEnable(DrvGopIdType_e eGopId)
{
    u32 u32clknum;
    HalGopIdType_e enType;
    struct device_node *dev_node = NULL;
    u32 num_parents;
    struct clk **ip_clks;

    DrvGopClkEnable(eGopId);
    if (_DrvGopTransId(eGopId, &enType))
    {
        HalGopGetClkNum(enType, &u32clknum);
        dev_node = of_find_compatible_node(NULL, NULL, "sigmastar,gop");
        if (dev_node)
        {
            num_parents = CamOfClkGetParentCount(dev_node);
            if (num_parents <= u32clknum)
                return 1;
            ip_clks = CamOsMemAlloc((sizeof(struct clk *) * num_parents));
            if (ip_clks == NULL)
                return 0;
            ip_clks[u32clknum] = of_clk_get(dev_node, u32clknum);
            if (IS_ERR(ip_clks[u32clknum]))
            {
                DRVRGNERR("Fail to get [RGN] clk!\n");
                CamOsMemRelease(ip_clks);
                return 0;
            }
            DRVRGNDBG("[RGN] clk on num_parents:%d! %s\n", num_parents, CamOfClkGetParentName(dev_node, u32clknum));
            CamClkPrepareEnable(ip_clks[u32clknum]);
            clk_put(ip_clks[u32clknum]);
            CamOsMemRelease(ip_clks);
            return 1;
        }
        return 1;
    }
    return 0;
}

unsigned char DrvRgnOsSetGopClkDisable(DrvGopIdType_e eGopId, unsigned char bEn)
{
    u32 u32clknum;
    HalGopIdType_e enType;
    struct device_node *dev_node = NULL;
    u32 num_parents;
    struct clk **ip_clks;

    DrvGopClkDisable(eGopId, bEn);
    if (!bEn)
        return 0;
    if (_DrvGopTransId(eGopId, &enType))
    {
        HalGopGetClkNum(enType, &u32clknum);
        dev_node = of_find_compatible_node(NULL, NULL, "sigmastar,gop");
        if (dev_node)
        {
            num_parents = CamOfClkGetParentCount(dev_node);
            if (num_parents <= u32clknum)
                return bEn;
            ip_clks = CamOsMemAlloc((sizeof(struct clk *) * num_parents));
            if (ip_clks == NULL)
            {
                DRVRGNERR("[RGN]%s kzalloc failed!\n", __FUNCTION__);
                return 0;
            }
            ip_clks[u32clknum] = of_clk_get(dev_node, u32clknum);
            if (IS_ERR(ip_clks[u32clknum]))
            {
                DRVRGNERR("Fail to get [RGN] clk!\n");
                CamOsMemRelease(ip_clks);
                return 0;
            }
            CamClkDisableUnprepare(ip_clks[u32clknum]);
            clk_put(ip_clks[u32clknum]);
            CamOsMemRelease(ip_clks);
            return bEn;
        }
        return bEn;
    }
    return 0;
}
