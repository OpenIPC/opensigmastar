#include <linux/interrupt.h>
#include <linux/ioctl.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "drv_csi.h"
#include "drv_csi_os.h"
#include "hal_csi_pub.h"
#include "mi_miscdev.h"
#include "mi_of.h"

#define CSI_COMPATIBLE  "sgs,csi"
#define CSI_IO_PHY_BASE 0x1F000000
#define CSI_MAX_LANES   8
#define CSI_MAX_IRQS    4

int  CSI_UT_CsiIoCtl(unsigned int cmd, void *p);
int  MI_SENSOR_IOCTL_DrvCsiModuleInit(void);
void MI_SENSOR_IOCTL_DrvCsiModuleExit(void);

struct csi_device
{
    struct miscdevice misc;
    unsigned int      irq[CSI_MAX_IRQS];
    int               irqs;
};

static struct device_node *csi_node;

void *DRV_CSI_ModuleGetDev(void)
{
    return csi_node;
}

static long csi_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    void *data = memdup_user((void __user *)arg, _IOC_SIZE(cmd));

    if (IS_ERR(data))
        return PTR_ERR(data);
    CSI_UT_CsiIoCtl(cmd, data);
    kfree(data);
    return 0;
}

static ssize_t csi_write(struct file *file, const char __user *buf, size_t size, loff_t *pos)
{
    return size;
}

static const struct file_operations csi_fops = {
    .owner          = THIS_MODULE,
    .read           = mi_miscdev_read,
    .write          = csi_write,
    .unlocked_ioctl = csi_ioctl,
};

static irqreturn_t csi_isr(int irq, void *data)
{
    DRV_CSI_Isr();
    return IRQ_HANDLED;
}

static void csi_read_lane_map(struct device_node *node, u32 pad, const char *property, u32 *map, u32 count)
{
    char name[32];
    u32  i;

    CamOsSnprintf(name, sizeof(name), "csi_sr%u_%s", pad, property);
    if (CamOfPropertyReadU32Array(node, name, map, count))
        return;
    for (i = 0; i < count; i++)
        CamOsPrintf(KERN_DEBUG "[CSI] %s:%u\n", name, map[i]);
}

static void csi_read_lanes(struct device_node *node, u32 pad)
{
    char name[32];
    u32  lanes;

    CamOsSnprintf(name, sizeof(name), "csi_sr%u_lane_num", pad);
    if (CamofPropertyReadU32(node, name, &lanes))
        return;
    if (lanes > CSI_MAX_LANES)
    {
        printk("[CSI] %s %u is too big\n", name, lanes);
        return;
    }
    HAL_CSI_SetLaneNum(pad, lanes);
    CamOsPrintf(KERN_DEBUG "[CSI] lane num:%u\n", lanes);
    csi_read_lane_map(node, pad, "lane_select", DRV_CSI_GetAnaLaneSwap(pad), lanes + 1);
    csi_read_lane_map(node, pad, "lane_pn_swap", DRV_CSI_GetAnaPnSwap(pad), lanes + 1);
}

static void csi_request_irqs(struct csi_device *csi, struct device_node *node)
{
    int          count = DRV_CSI_Get1LaneGroupNum() + DRV_CSI_Get2LaneGroupNum() + DRV_CSI_Get4LaneGroupNum();
    unsigned int irq;

    for (csi->irqs = 0; csi->irqs < min(count, CSI_MAX_IRQS); csi->irqs++)
    {
        irq = CamIrqOfParseAndMap(node, csi->irqs);
        if (!irq)
            return;
        if (request_irq(irq, csi_isr, 0, "CSI interrupt", csi))
        {
            printk("Failed to request IRQ[%d]#%d\n", csi->irqs, irq);
            return;
        }
        csi->irq[csi->irqs] = irq;
    }
}

static int csi_probe(struct platform_device *pdev)
{
    struct device_node *node = pdev->dev.of_node;
    struct csi_device * csi  = kzalloc(sizeof(*csi), GFP_KERNEL);
    u32                 base;
    u32                 pad;
    int                 ret;

    if (!csi)
        return -ENOMEM;
    ret = mi_miscdev_register(&csi->misc, "csi", &csi_fops, &pdev->dev);
    if (ret)
    {
        kfree(csi);
        return ret;
    }
    csi_node = node;
    if (CamOfPropertyReadU32Index(node, "io_phy_addr", 0, &base))
    {
        base = CSI_IO_PHY_BASE;
        printk("[CSI] io_phy_addr not set in dts, use 0x%x\n", base);
    }
    CamOsPrintf(KERN_DEBUG "[CSI] sensor num:%u\n", DRV_CSI_GetCsiMaxSensorNum());
    for (pad = 0; pad < DRV_CSI_GetCsiMaxSensorNum(); pad++)
        csi_read_lanes(node, pad);
    DRV_CSI_InitBank(base);
    platform_set_drvdata(pdev, csi);
    csi_request_irqs(csi, node);
    DRV_CSI_Init(0);
    return 0;
}

static int csi_remove(struct platform_device *pdev)
{
    struct csi_device *csi = platform_get_drvdata(pdev);

    misc_deregister(&csi->misc);
    while (csi->irqs--)
        free_irq(csi->irq[csi->irqs], csi);
    DRV_CSI_Uninit(0);
    DRV_CSI_DeInitBank();
    kfree(csi);
    return 0;
}

static const struct of_device_id csi_match[] = {
    {.compatible = CSI_COMPATIBLE},
    {},
};

static struct platform_driver csi_driver = {
    .probe  = csi_probe,
    .remove = csi_remove,
    .driver =
        {
            .name           = CSI_COMPATIBLE,
            .of_match_table = csi_match,
        },
};

int MI_SENSOR_IOCTL_DrvCsiModuleInit(void)
{
    int ret = CamPlatformDriverRegister(&csi_driver);

    if (ret)
        printk("[CSI] register driver fail %d\n", ret);
    return ret;
}

void MI_SENSOR_IOCTL_DrvCsiModuleExit(void)
{
    CamPlatformDriverUnregister(&csi_driver);
    printk("[CSI] exit\n");
}
