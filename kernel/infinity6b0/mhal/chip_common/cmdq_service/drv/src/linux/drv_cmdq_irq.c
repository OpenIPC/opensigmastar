#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/clk.h>
#include "../../inc/linux/drv_cmdq_irq.h"
#include "../../../hal/infinity6b0/inc/hal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../../hal/infinity6b0/inc/hal_cmdq_dbg.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"

int DrvCmdqGetIrqNum(int nDrvId);
int DrvCmdqGetClk(int nDrvId);
DRV_CMDQ_IRQ_ATR_e DRV_CMDQ_GetIntAtr(void);

int DrvCmdqGetIrqNum(int nDrvId)
{
    struct device_node *dev_node;
    struct platform_device *pdev;
    int irq;
    char compatible_name[16];

    if (nDrvId >= 4)
    {
        printk(KERN_INFO "[CMDQ] Error Id: %d\n", nDrvId);
        return -ENODEV;
    }

    sprintf(compatible_name, "sstar,cmdq%d", nDrvId);
    dev_node = of_find_compatible_node(NULL, NULL, compatible_name);

    if (!dev_node)
    {
        return -ENODEV;
    }

    pdev = of_find_device_by_node(dev_node);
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
    struct device_node *dev_node;
    struct platform_device *pdev;
    int rate;
    char compatible_name[16];

    if (nDrvId >= 4)
    {
        printk(KERN_INFO "[CMDQ] Error Id: %d\n", nDrvId);
        return -ENODEV;
    }

    sprintf(compatible_name, "sstar,cmdq%d", nDrvId);
    dev_node = of_find_compatible_node(NULL, NULL, compatible_name);

    if (!dev_node)
    {
        return -ENODEV;
    }

    pdev = of_find_device_by_node(dev_node);
    if (!pdev)
    {
        return -ENODEV;
    }

    {
        struct clk *clk;

        clk = of_clk_get(pdev->dev.of_node, 0);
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

DRV_CMDQ_IRQ_ATR_e DRV_CMDQ_GetIntAtr(void)
{
    return (DRV_CMDQ_IRQ_ATR_e)HAL_Linux_CMDQ_GetIntAtr();
}
