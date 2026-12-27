#include <linux/interrupt.h>
#include <linux/io.h>
#include "cam_sysfs.h"
#include "drv_sensor_if.h"
#include "drv_sensor_os.h"
#include "mi_miscdev.h"
#include "mi_module.h"
#include "mi_of.h"
#include "sensorif_ut.h"

#define SENSORIF_COMPATIBLE "sgs,sensorif"

int  MI_SENSOR_IOCTL_SgsSensorIfInitDriver(void);
void MI_SENSOR_IOCTL_SgsSensorIfExitDriver(void);

static struct device_node *sensorif_node;
static struct miscdevice   sensorif_misc;
static bool                sensorif_misc_ready;

void *DRV_SENSOR_IfModuleGetDev(void)
{
    return sensorif_node;
}

int DRV_SENSOR_OfPropertyReadU32(const char *propname, u32 *out_value)
{
    if (sensorif_node)
        return CamofPropertyReadU32(sensorif_node, propname, out_value);
    printk("mi_sensor: %s is read before the device is there\n", propname);
    return -1;
}

void *DRV_CSI_SensorIoremap(u32 addr, u32 size)
{
    return ioremap(addr, size);
}

void DRV_CSI_SensorIoUnmap(void *addr)
{
    iounmap(addr);
}

int DRV_SENSOR_SensorifRequestIrq(unsigned int virq, void *isr, int tri_type, const char *name, void *dev)
{
    return request_irq(virq, (irq_handler_t)isr, tri_type, name, dev);
}

void DRV_SENSOR_SensorifFreeIrq(unsigned int virq, void *dev)
{
    free_irq(virq, dev);
}

void SensorWARN_ON(void)
{
    WARN_ON(1);
}

static ssize_t sensorif_write(struct file *file, const char __user *buf, size_t size, loff_t *pos)
{
    return mi_miscdev_command("sensorif", buf, size, DrvSensorIfUt);
}

static long sensorif_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    return 0;
}

static const struct file_operations sensorif_fops = {
    .owner          = THIS_MODULE,
    .read           = mi_miscdev_read,
    .write          = sensorif_write,
    .unlocked_ioctl = sensorif_ioctl,
};

static int sensorif_probe(struct platform_device *pdev)
{
    DRV_SENSOR_IfCtxInit();
    DRV_SENSOR_IfRegBankAddrMap();
    sensorif_node = pdev->dev.of_node;
    DRV_SENSOR_IfInitRxPadAttr();
    DRV_SENSOR_IfInitCommon();
    DRV_SENSOR_IfDev2SnrPadCtxInit();
    sensorif_misc_ready = !mi_miscdev_register(&sensorif_misc, "sensorif", &sensorif_fops, &pdev->dev);
    if (!sensorif_misc_ready)
        printk("mi_sensor: no /dev/sensorif\n");
    return 0;
}

static int sensorif_remove(struct platform_device *pdev)
{
    if (sensorif_misc_ready)
        misc_deregister(&sensorif_misc);
    DRV_SENSOR_IfDeinitCommon();
    return 0;
}

static const struct of_device_id sensorif_match[] = {
    {.compatible = SENSORIF_COMPATIBLE},
    {},
};
MODULE_DEVICE_TABLE(of, sensorif_match);

static struct platform_driver sensorif_driver = {
    .probe  = sensorif_probe,
    .remove = sensorif_remove,
    .driver =
        {
            .name           = SENSORIF_COMPATIBLE,
            .of_match_table = sensorif_match,
        },
};

int MI_SENSOR_IOCTL_SgsSensorIfInitDriver(void)
{
    return CamPlatformDriverRegister(&sensorif_driver);
}

void MI_SENSOR_IOCTL_SgsSensorIfExitDriver(void)
{
    CamPlatformDriverUnregister(&sensorif_driver);
}

MI_MODULE(sensor);
