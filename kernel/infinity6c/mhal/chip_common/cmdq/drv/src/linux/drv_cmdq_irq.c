#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/clk.h>
#include "../../../hal/infinity6c/inc/hal_cmdq_dbg.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"
#include "../../inc/linux/drv_cmdq_irq.h"

#define DRV_CMDQ_IRQ_IP_MAX 12

int DrvCmdqGetIrqNum(int nDrvId)
{
    struct device_node *devNode;
    struct platform_device *pdev;
    char compatibleName[16];
    int irq;

    if (nDrvId >= DRV_CMDQ_IRQ_IP_MAX)
    {
        printk(KERN_INFO "[CMDQ] Error Id: %d\n", nDrvId);
        return -ENODEV;
    }
    sprintf(compatibleName, "sstar,cmdq%d", nDrvId);
    devNode = of_find_compatible_node(NULL, NULL, compatibleName);
    if (!devNode)
    {
        return -ENODEV;
    }
    pdev = of_find_device_by_node(devNode);
    if (!pdev)
    {
        return -ENODEV;
    }
    irq = CamIrqOfParseAndMap(pdev->dev.of_node, 0);
    printk(KERN_INFO "[CMDQ%d] Virtual IRQ: %d\n", nDrvId, irq);
    return irq;
}

int DrvCmdqGetClk(int nDrvId)
{
    int rate;
    struct device_node *devNode;
    char compatibleName[16];
    struct platform_device *pdev;

    if (nDrvId >= DRV_CMDQ_IRQ_IP_MAX)
    {
        printk(KERN_INFO "[CMDQ] Error Id: %d\n", nDrvId);
        return -ENODEV;
    }
    sprintf(compatibleName, "sstar,cmdq%d", nDrvId);
    devNode = of_find_compatible_node(NULL, NULL, compatibleName);
    if (!devNode)
    {
        return -ENODEV;
    }
    pdev = of_find_device_by_node(devNode);
    if (!pdev)
    {
        return -ENODEV;
    }

    {
        struct clk *clk = of_clk_get(pdev->dev.of_node, 0);

        if (IS_ERR(clk))
        {
            CamOsPrintf("[%s] of_clk_get failed\n", __func__);
            return 0;
        }
        rate = CamClkGetRate(clk) / 1000000;
        clk_put(clk);
    }
    return rate;
}
