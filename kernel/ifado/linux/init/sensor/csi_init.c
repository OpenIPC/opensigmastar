#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "../../../impl/sensor/drv/inc/csi/drv_csi.h"
#include "../../../impl/sensor/drv/inc/csi/drv_csi_os.h"

static struct device_node *pstDevNode;

static struct platform_device *pstPdev;

static struct miscdevice g_stCsiMiscDev;

static int _DRV_CSI_MODULE_Open(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t _DRV_CSI_MODULE_FRread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t _DRV_CSI_MODULE_FWrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    return size;
}

static long _DRV_CSI_MODULE_IoCtl(struct file *fp, unsigned int cmd, unsigned long arg)
{
    printk("_DRV_CSI_MODULE_IoCtl not implement\n");

    return 0;
}

irqreturn_t DRV_CSI_MODULE_Isr(int num, void *priv)
{
    DRV_CSI_ISR(num);

    return IRQ_HANDLED;
}

static int _DRV_CSI_MODULE_Release(struct inode *inode, struct file *fp)
{
    return 0;
}

struct file_operations g_stCsiFOps = {
    .owner = THIS_MODULE,
    .open = _DRV_CSI_MODULE_Open,
    .release = _DRV_CSI_MODULE_Release,
    .read = _DRV_CSI_MODULE_FRread,
    .write = _DRV_CSI_MODULE_FWrite,
    .unlocked_ioctl = _DRV_CSI_MODULE_IoCtl,
};

int csi_devnode_init(void)
{
    pstDevNode = of_find_compatible_node(NULL, NULL, "sstar,csi");
    if (!pstDevNode)
    {
        printk("[%s %d]ERROR: CSI of dts node failed!\n", __FUNCTION__, 116);
        return -ENODEV;
    }

    pstPdev = of_find_device_by_node(pstDevNode);
    if (!pstPdev)
    {
        printk("[%s %d]ERROR: CSI of dts node failed!\n", __FUNCTION__, 123);
        return -ENODEV;
    }

    return 0;
}

void *csi_module_get_dev(void)
{
    return pstDevNode;
}

void *csi_ioremap(u32 u32PhyAddr, u32 u32Size)
{
    return ioremap(u32PhyAddr, u32Size);
}

void csi_iounmap(void *pVirtAddr)
{
    iounmap(pVirtAddr);
}

int csi_of_property_read_u32(const char *name, u32 *value)
{
    return CamofPropertyReadU32(pstPdev->dev.of_node, name, value);
}

int csi_of_property_read_u32_array(const char *name, u32 *value, size_t size)
{
    return CamOfPropertyReadU32Array(pstPdev->dev.of_node, name, value, size);
}

int csi_irq_of_parse_and_map(int index)
{
    if (!pstDevNode)
    {
        printk("[%s %d]ERROR: CSI pstDevNode is NULL!\n", __FUNCTION__, 160);
        return -1;
    }

    return CamIrqOfParseAndMap(pstDevNode, index);
}

int csi_request_irq(unsigned int irq, const char *name, void *dev)
{
    return request_irq(irq, DRV_CSI_MODULE_Isr, 0, name, dev);
}

void csi_free_irq(unsigned int irq, void *dev)
{
    free_irq(irq, dev);
}

int csi_register_misc_device(void)
{
    int ret;

    if (!pstPdev)
    {
        printk("[%s %d]ERROR: CSI pdev is NULL!\n", __FUNCTION__, 183);
        return -1;
    }

    g_stCsiMiscDev.minor = MISC_DYNAMIC_MINOR;
    g_stCsiMiscDev.name = "csi";
    g_stCsiMiscDev.fops = &g_stCsiFOps;
    g_stCsiMiscDev.parent = &pstPdev->dev;

    ret = misc_register(&g_stCsiMiscDev);
    if (ret)
    {
        printk("[%s %d]ERROR: CSI miscdevice register failed!\n", __FUNCTION__, 193);
        return -1;
    }

    return 0;
}

void csi_unregister_misc_device(void)
{
    misc_deregister(&g_stCsiMiscDev);
}
