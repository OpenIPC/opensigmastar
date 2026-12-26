#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/irqflags.h>
#include <linux/miscdevice.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/preempt.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "../common/mi_common_internal.h"

int vif__module_init(void);
void vif__module_exit(void);
int drv_vif_isr(u32 irq);
void _vif_module_verify(const char *pCmdStr);

static struct device_node *pstDevNode;
static struct platform_device *pdev;
static struct miscdevice g_stVifDev;

void *vif_ioremap(u32 addr, u32 size)
{
    return ioremap(addr, size);
}

int vif_unmap(void *addr)
{
    iounmap(addr);
    return 0;
}

int vif_inirq(void)
{
    return in_irq();
}

void *vif_dev_get(void)
{
    return pstDevNode;
}

int vif_of_property_readu32(const char *propname, u32 *out_value)
{
    if (!pstDevNode)
    {
        printk("[%s %d]ERROR: VIF pstDevNode is NULL!\n", __FUNCTION__, 73);
        return -1;
    }
    return CamofPropertyReadU32(pstDevNode, propname, out_value);
}

static irqreturn_t vif_module_isr(int irq, void *priv)
{
    drv_vif_isr(irq);
    return IRQ_HANDLED;
}

int vif_irq_of_parse_and_map(int cnt)
{
    if (!pstDevNode)
    {
        printk("[%s %d]ERROR: VIF pstDevNode is NULL!\n", __FUNCTION__, 93);
        return -1;
    }
    return CamIrqOfParseAndMap(pstDevNode, cnt);
}

int vif_request_irq(unsigned int virq, const char *name, void *dev)
{
    return request_irq(virq, vif_module_isr, 0, name, dev);
}

void vif_free_irq(unsigned int virq, void *dev)
{
    free_irq(virq, dev);
}

int vif_devnode_init(void)
{
    pstDevNode = of_find_compatible_node(NULL, NULL, "sstar,vif");
    if (!pstDevNode)
    {
        printk("[%s %d]ERROR: VIF of dts node failed!\n", __FUNCTION__, 117);
        return -ENODEV;
    }
    pdev = of_find_device_by_node(pstDevNode);
    if (!pdev)
    {
        printk("[%s %d]ERROR: VIF of dts node failed!\n", __FUNCTION__, 124);
        return -ENODEV;
    }
    return 0;
}

static int vif_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int vif_release(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t vif_read(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t vif_write(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32] = "";
    char *data;

    if (!size || size > PAGE_SIZE)
        return -EINVAL;
    data = vzalloc(size + 1);
    if (!data)
        return -ENOMEM;
    if (copy_from_user(data, buf, size))
    {
        printk("[%s] copy user data failed!!!\n", __FUNCTION__);
        vfree(data);
        return -EFAULT;
    }
    sscanf(data, "%31s", cmd);
    printk("[%s] CMD : %s\n", __FUNCTION__, cmd);
    _vif_module_verify(data);
    vfree(data);
    return size;
}

static long int vif_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    return 0;
}

struct file_operations vif_ops = {
    .owner          = THIS_MODULE,
    .open           = vif_open,
    .release        = vif_release,
    .read           = vif_read,
    .write          = vif_write,
    .unlocked_ioctl = vif_ioctl,
};

int vif_register_misc_device(void)
{
    if (!pdev)
    {
        printk("[%s %d]ERROR: VIF pdev is NULL!\n", __FUNCTION__, 193);
        return -1;
    }
    g_stVifDev.minor  = MISC_DYNAMIC_MINOR;
    g_stVifDev.name   = "vif";
    g_stVifDev.fops   = &vif_ops;
    g_stVifDev.parent = &pdev->dev;
    if (misc_register(&g_stVifDev))
    {
        printk("[%s %d]ERROR: VIF miscdevice register failed!\n", __FUNCTION__, 203);
        return -1;
    }
    return 0;
}

void vif_unregister_misc_device(void)
{
    misc_deregister(&g_stVifDev);
}

MI_MODULE_DEFINE(vif, vif__module_init, vif__module_exit);
