#include <linux/err.h>
#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "drv_cmdq_irq.h"
#include "mi_of.h"

#define CMDQ_COUNT    12
#define CMDQ_NAME_LEN 16

static bool cmdq_compatible(int id, char *name)
{
    if (id >= CMDQ_COUNT)
    {
        pr_info("[CMDQ] Error Id: %d\n", id);
        return false;
    }
    CamOsSnprintf(name, CMDQ_NAME_LEN, "sgs,cmdq%d", id);
    return true;
}

int DrvCmdqGetIrqNum(int nDrvId)
{
    char         name[CMDQ_NAME_LEN];
    unsigned int irq;

    if (!cmdq_compatible(nDrvId, name) || mi_of_map_irqs(name, &irq, 1))
        return -1;
    pr_info("[CMDQ%d] Virtual IRQ: %d\n", nDrvId, irq);
    return irq;
}

int DrvCmdqGetClk(int nDrvId)
{
    char                name[CMDQ_NAME_LEN];
    struct device_node *node;
    void *              clk;
    int                 mhz;

    if (!cmdq_compatible(nDrvId, name))
        return -1;
    node = mi_of_find(name);
    clk  = node ? drv_clk_get(node, 0) : NULL;
    of_node_put(node);
    if (IS_ERR_OR_NULL(clk))
    {
        pr_info("[CMDQ%d] no clock in the device tree\n", nDrvId);
        return -1;
    }
    mhz = drv_clk_get_rate(clk) / 1000000;
    drv_clk_put(clk);
    pr_info("[CMDQ%d] CLK: %d MHz\n", nDrvId, mhz);
    return mhz;
}
