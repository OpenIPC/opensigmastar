#include <linux/crc32.h>
#include <linux/hardirq.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include "cam_sysfs.h"
#include "drv_vif_utils.h"
#include "mi_miscdev.h"
#include "mi_module.h"
#include "mi_of.h"
#include "mi_vif_internal.h"

void DRV_VIF_Isr(u32 irq);
void DRV_VIF_ModuleVerify(const char *pCmdStr);

static struct device_node *    vif_node;
static struct platform_device *vif_device;
static struct miscdevice       vif_misc;

u32 DRV_VIF_Crc32Check(void *ptr, u32 length)
{
    return crc32(0, ptr, length);
}

int DRV_VIF_Unmap(void *addr)
{
    if (addr)
        iounmap(addr);
    return 0;
}

int DRV_VIF_InIrq(void)
{
    return in_irq();
}

int DRV_VIF_DevnodeInit(void)
{
    vif_node   = mi_of_find("sgs,vif");
    vif_device = vif_node ? of_find_device_by_node(vif_node) : NULL;
    if (vif_device)
        return 0;
    printk("mi_vif: no sgs,vif device in the device tree\n");
    of_node_put(vif_node);
    vif_node = NULL;
    return -ENODEV;
}

void DRV_VIF_DevnodeDeInit(void)
{
    put_device(&vif_device->dev);
    vif_device = NULL;
    of_node_put(vif_node);
    vif_node = NULL;
}

void *DRV_VIF_DevGet(void)
{
    return vif_node;
}

int DRV_VIF_IrqOfParseAndMap(int cnt)
{
    if (vif_node)
        return CamIrqOfParseAndMap(vif_node, cnt);
    return -1;
}

static irqreturn_t vif_isr(int irq, void *data)
{
    DRV_VIF_Isr(irq);
    return IRQ_HANDLED;
}

int DRV_VIF_RequestIrq(unsigned int virq, const char *name, void *dev)
{
    return request_irq(virq, vif_isr, 0, name, dev);
}

void DRV_VIF_FreeIrq(unsigned int virq, void *dev)
{
    free_irq(virq, dev);
}

static ssize_t vif_write(struct file *file, const char __user *buf, size_t size, loff_t *pos)
{
    return mi_miscdev_command("vif", buf, size, DRV_VIF_ModuleVerify);
}

static long vif_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    return 0;
}

static const struct file_operations vif_fops = {
    .owner          = THIS_MODULE,
    .read           = mi_miscdev_read,
    .write          = vif_write,
    .unlocked_ioctl = vif_ioctl,
};

int DRV_VIF_RegisterMiscDevice(void)
{
    if (vif_device && !mi_miscdev_register(&vif_misc, "vif", &vif_fops, &vif_device->dev))
        return 0;
    printk("mi_vif: no /dev/vif\n");
    return -1;
}

void DRV_VIF_UnregisterMiscDevice(void)
{
    misc_deregister(&vif_misc);
}

EXPORT_SYMBOL(g_miVifInternalApis);

MI_MODULE(vif);
