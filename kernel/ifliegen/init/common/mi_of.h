#ifndef _MI_OF_H_
#define _MI_OF_H_

#include <linux/errno.h>
#include <linux/ioport.h>
#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include "cam_sysfs.h"

static inline struct device_node *mi_of_find(const char *compatible)
{
    return of_find_compatible_node(NULL, NULL, compatible);
}

static inline int mi_of_map_irqs(const char *compatible, unsigned int *irqs, int count)
{
    struct device_node *    node = mi_of_find(compatible);
    struct platform_device *pdev = node ? of_find_device_by_node(node) : NULL;
    int                     i;

    of_node_put(node);
    if (!pdev)
        return -ENODEV;
    for (i = 0; i < count; i++)
        irqs[i] = CamIrqOfParseAndMap(pdev->dev.of_node, i);
    put_device(&pdev->dev);
    return 0;
}

static inline int mi_of_address(struct device_node *node, int index, struct resource *res)
{
    if (!CamOfAddressToResource(node, index, res))
        return 0;
    pr_err("%s: no register range %d in the device tree\n", node->name, index);
    return -EINVAL;
}

#endif
