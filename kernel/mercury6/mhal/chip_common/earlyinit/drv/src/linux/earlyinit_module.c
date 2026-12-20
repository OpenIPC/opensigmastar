#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "../../inc/earlyinit_ut.h"

static int sensor_earlyinit_open(struct inode *inode, struct file *fp);
static int sensor_earlyinit_release(struct inode *inode, struct file *fp);
static ssize_t sensor_earlyinit_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t sensor_earlyinit_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long sensor_earlyinit_ioctl(struct file *fp, unsigned int cmd, unsigned long arg);
static int ss_sensor_earlyinit_probe(struct platform_device *pdev);
static int ss_sensor_earlyinit_remove(struct platform_device *pdev);
void *EarlyInitGetRegBase(void);

static const struct of_device_id ss_sensor_earlyiniy_of_match[] =
{
    { .compatible = "sstar,sensor_earlyinit" },
    {},
};

static struct platform_driver ss_sensor_earlyinit_driver =
{
    .probe = ss_sensor_earlyinit_probe,
    .remove = ss_sensor_earlyinit_remove,
    .driver =
    {
        .owner = THIS_MODULE,
        .name = "sstar,sensor_earlyinit",
        .of_match_table = of_match_ptr(ss_sensor_earlyiniy_of_match),
    },
};

struct file_operations sensor_earlyinit_fops =
{
    .owner = THIS_MODULE,
    .open = sensor_earlyinit_open,
    .release = sensor_earlyinit_release,
    .read = sensor_earlyinit_fread,
    .write = sensor_earlyinit_fwrite,
    .unlocked_ioctl = sensor_earlyinit_ioctl,
};

static inline int sensor_earlyinit_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int sensor_earlyinit_release(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t sensor_earlyinit_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t sensor_earlyinit_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32];
    char *k_buf;

    k_buf = vmalloc(size);

    if (!copy_from_user(k_buf, buf, size))
    {
        sscanf(k_buf, "%s", cmd);
        CamOsPrintf("[%s] CMD : %s\n", __FUNCTION__, cmd);
    }
    else
    {
        CamOsPrintf("[%s] copy user data failed!!!\n", __FUNCTION__);
        goto EXIT;
    }

    DrvEarlyInitUt(k_buf);

EXIT:
    if (k_buf)
    {
        vfree(k_buf);
    }

    return size;
}

static long sensor_earlyinit_ioctl(struct file *fp, unsigned int cmd, unsigned long arg)
{
    int ret = 0;

    return ret;
}

static int ss_sensor_earlyinit_probe(struct platform_device *pdev)
{
    struct miscdevice *sensor_earlyinit_dev;
    int ret;

    sensor_earlyinit_dev = kzalloc(sizeof(struct miscdevice), GFP_KERNEL);
    if (!sensor_earlyinit_dev)
    {
        return -ENOMEM;
    }

    sensor_earlyinit_dev->minor = MISC_DYNAMIC_MINOR;
    sensor_earlyinit_dev->name = "sensor_earlyinit";
    sensor_earlyinit_dev->fops = &sensor_earlyinit_fops;
    sensor_earlyinit_dev->parent = &pdev->dev;
    ret = misc_register(sensor_earlyinit_dev);
    if (ret)
    {
        kfree(sensor_earlyinit_dev);
        return ret;
    }
    pdev->dev.platform_data = sensor_earlyinit_dev;

    return 0;
}

static int ss_sensor_earlyinit_remove(struct platform_device *pdev)
{
    struct miscdevice *sensor_earlyinit_dev = dev_get_platdata(&pdev->dev);

    misc_deregister(sensor_earlyinit_dev);
    kfree(sensor_earlyinit_dev);

    return 0;
}

static int __init ss_sensor_earlyinit_init_driver(void)
{
    return CamPlatformDriverRegister(&ss_sensor_earlyinit_driver);
}

static void __exit ss_sensor_earlyinit_exit_driver(void)
{
    CamPlatformDriverUnregister(&ss_sensor_earlyinit_driver);
}

subsys_initcall(ss_sensor_earlyinit_init_driver);
module_exit(ss_sensor_earlyinit_exit_driver);

static unsigned long g_uRegBase;
void *EarlyInitGetRegBase(void)
{
    if (!g_uRegBase)
    {
        g_uRegBase = (unsigned long)ioremap(0x1F000000, 0x400000);
    }

    return (void *)g_uRegBase;
}
