#include <linux/kernel.h>
#include <linux/clk.h>
#include <linux/err.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"

#define DRV_CMDQ_MAX_ID 11

int DrvCmdqGetIrqNum(int nDrvId);
int DrvCmdqGetClk(int nDrvId);

int DrvCmdqGetIrqNum(int nDrvId)
{
    char                    compatstr[16];
    struct device_node *    np;
    struct platform_device *pdev;
    int                     irq;

    if (nDrvId > DRV_CMDQ_MAX_ID)
    {
        printk(KERN_INFO "[CMDQ] Error Id: %d\n", nDrvId);
        return -1;
    }

    sprintf(compatstr, "sstar,cmdq%d", nDrvId);
    np = of_find_compatible_node(NULL, NULL, compatstr);
    if (!np)
    {
        return -1;
    }
    pdev = of_find_device_by_node(np);
    if (!pdev)
    {
        return -1;
    }

    irq = CamIrqOfParseAndMap(pdev->dev.of_node, 0);
    printk(KERN_INFO "[CMDQ%d] Virtual IRQ: %d\n", nDrvId, irq);
    return irq;
}

int DrvCmdqGetClk(int nDrvId)
{
    char                    compatstr[16];
    struct device_node *    np;
    struct platform_device *pdev;
    struct clk *            clk;
    int                     rate;

    if (nDrvId > DRV_CMDQ_MAX_ID)
    {
        printk(KERN_INFO "[CMDQ] Error Id: %d\n", nDrvId);
        return -1;
    }

    sprintf(compatstr, "sstar,cmdq%d", nDrvId);
    np = of_find_compatible_node(NULL, NULL, compatstr);
    if (!np)
    {
        return -1;
    }
    pdev = of_find_device_by_node(np);
    if (!pdev)
    {
        return -1;
    }

    clk = of_clk_get(pdev->dev.of_node, 0);
    if (IS_ERR(clk))
    {
        CamOsPrintf("[%s] of_clk_get failed\n", __FUNCTION__);
        return 0;
    }
    rate = CamClkGetRate(clk) / 1000000;
    clk_put(clk);
    return rate;
}
