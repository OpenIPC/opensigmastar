#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "cam_os_wrapper.h"
#include "../../inc/ispscl_log.h"
#include "../../pub/drv_ispscl.h"

#define ISPSCL_REG_BASE_PHYS    0x1F000000
#define ISPSCL_REG_BASE_SIZE    0x400000
#define ISPSCL_IOC_MAGIC        'L'
#define INT_IRQ_ISPSCL          113

struct _ispscl_dev_data
{
    struct miscdevice ispscl_misc_dev;
    struct device *sysfs_dev;
};

typedef struct _ispscl_dev_data ispscl_dev_data;

extern int HalIspScl_ShowInts(char *sBuf, u32 nStrLen);

static int Major;
static dev_t dev_no;
static dev_t dev;

static unsigned long g_uIspSclRegBase = 0;

unsigned int IspSclSysRegV2R(void *virt)
{
    return (unsigned long)virt - g_uIspSclRegBase;
}

void *IspSclSysGetRegBase(void)
{
    if (!g_uIspSclRegBase)
        g_uIspSclRegBase = (unsigned long)ioremap(ISPSCL_REG_BASE_PHYS, ISPSCL_REG_BASE_SIZE);

    return (void *)g_uIspSclRegBase;
}

static int ispscl_open(struct inode *inode, struct file *fp);
static int ispscl_release(struct inode *inode, struct file *fp);
static ssize_t ispscl_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t ispscl_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long ispscl_ioctl(struct file *fp, unsigned int cmd, unsigned long arg);

static struct platform_device *gp_ispscl_device = NULL;

struct file_operations ispscl_fops =
{
    .open = ispscl_open,
    .release = ispscl_release,
    .read = ispscl_fread,
    .write = ispscl_fwrite,
    .unlocked_ioctl = ispscl_ioctl,
};

static int ispscl_open(struct inode *inode, struct file *fp)
{
    if (fp && gp_ispscl_device)
        fp->private_data = gp_ispscl_device->dev.platform_data;

    return 0;
}

static int ispscl_release(struct inode *inode, struct file *fp)
{
    if (fp && gp_ispscl_device)
        fp->private_data = NULL;

    return 0;
}

static ssize_t ispscl_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t ispscl_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32];
    char *k_buf;
    int param[4];

    memset(param, 0, sizeof(param));

    k_buf = vmalloc(size);

    if (copy_from_user(k_buf, buf, size))
    {
        ISPSCL_LOG(ISPSCL_LOG_ERR, "[%s] copy user data failed!!!\n", __FUNCTION__);
        vfree(k_buf);
        return 0;
    }

    sscanf(k_buf, "%s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
    ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] CMD:%s PARAM:%d,%d,%d %d\n", __FUNCTION__, cmd, param[0], param[1], param[2], param[3]);

    vfree(k_buf);

    return size;
}

static long ispscl_ioctl(struct file *fp, unsigned int cmd, unsigned long arg)
{
    int ret = 0;

    if (_IOC_TYPE(cmd) != ISPSCL_IOC_MAGIC)
        return -ENOTTY;

    return ret;
}

static ssize_t ispscl_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    return HalIspScl_ShowInts(str, end - str);
}

DEVICE_ATTR(ispscl_ints, 0444, ispscl_ints_show, NULL);

static ssize_t ispscl_func_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    return CamOsSnprintf(str, PAGE_SIZE, "IspScl Func\n");
}

static ssize_t ispsc_func_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char *str = (char *)buf;
    char *end = (char *)buf + PAGE_SIZE;
    uint32_t nParameter;

    if (!buf)
        return 0;

    nParameter = simple_strtoul(str, &end, 10);

    return count;
}

DEVICE_ATTR(ispscl_func, 0600, ispscl_func_show, ispsc_func_store);

static int g_IspSclIsrNum = 0;
static int g_IspSclIsrRegistered = 0;

static struct of_device_id sstar_ispscl_of_match[] =
{
    { .compatible = "sstar,ispscl" },
    {},
};

static int ispscl_suspend(struct platform_device *pdev, pm_message_t state)
{
    if (!pdev)
        return -EINVAL;

    return 0;
}

static int ispscl_resume(struct platform_device *pdev)
{
    if (!pdev)
        return -EINVAL;

    DrvIspScl_Init();

    return 0;
}

static int ispscl_probe(struct platform_device *pdev)
{
    int err = 0;
    int ret;
    ispscl_dev_data *p_ispscl_data;
    int nINT_IRQ_ISPSCL;

    ISPSCL_LOG(ISPSCL_LOG_INFO, "=== [%s] ===\n", __FUNCTION__);

    p_ispscl_data = kzalloc(sizeof(ispscl_dev_data), GFP_KERNEL);
    if (!p_ispscl_data)
    {
        ISPSCL_LOG(ISPSCL_LOG_ERR, "%s, line:%d error!\n", __FUNCTION__, __LINE__);
        return -ENOENT;
    }

    pdev->dev.platform_data = p_ispscl_data;
    gp_ispscl_device = pdev;

    p_ispscl_data->ispscl_misc_dev.minor = MISC_DYNAMIC_MINOR;
    p_ispscl_data->ispscl_misc_dev.name = "ispscl";
    p_ispscl_data->ispscl_misc_dev.fops = &ispscl_fops;
    p_ispscl_data->ispscl_misc_dev.parent = &pdev->dev;
    misc_register(&p_ispscl_data->ispscl_misc_dev);

    ret = alloc_chrdev_region(&dev_no, 0, 1, "ispscl0");
    if (ret < 0)
    {
        ISPSCL_LOG(ISPSCL_LOG_ERR, "ispscl major number allocation is failed\n");
    }

    Major = MAJOR(dev_no);
    dev = MKDEV(Major, 0);

    p_ispscl_data->sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, dev, NULL, "ispscl0");
    if (p_ispscl_data->sysfs_dev)
    {
        CamSysfsCreateLink(&pdev->dev.parent->kobj, &p_ispscl_data->sysfs_dev->kobj, "ispscl0");
        pdev->dev.platform_data = p_ispscl_data;
        dev_set_drvdata(p_ispscl_data->sysfs_dev, (void *)p_ispscl_data);

        CamDeviceCreateFile(p_ispscl_data->sysfs_dev, &dev_attr_ispscl_func);
        err = CamDeviceCreateFile(p_ispscl_data->sysfs_dev, &dev_attr_ispscl_ints);
    }
    else
    {
        ISPSCL_LOG(ISPSCL_LOG_ERR, "ispscl sysfs_dev create is failed\n");
    }

    nINT_IRQ_ISPSCL = INT_IRQ_ISPSCL;
    g_IspSclIsrNum = CamIrqOfParseAndMap(pdev->dev.of_node, 0);
    ISPSCL_LOG(ISPSCL_LOG_INFO, "[ISPSCL] Request IRQ: %d, %d\n", g_IspSclIsrNum, nINT_IRQ_ISPSCL);

    return err;
}

static int ispscl_remove(struct platform_device *pdev)
{
    ispscl_dev_data *p_ispscl_data = dev_get_platdata(&pdev->dev);
    struct attribute link = {.name = "ispscl0"};

    if (p_ispscl_data->sysfs_dev)
    {
        CamDeviceRemoveFile(p_ispscl_data->sysfs_dev, &dev_attr_ispscl_func);
        CamSysfsRemoveFile(&pdev->dev.parent->kobj, &link);
    }

    misc_deregister(&p_ispscl_data->ispscl_misc_dev);
    CamDeviceDestroy(msys_get_sysfs_class(), dev);
    unregister_chrdev_region(dev, 1);
    kfree(p_ispscl_data);

    return 0;
}

static struct platform_driver ispscl_driver =
{
    .probe = ispscl_probe,
    .remove = ispscl_remove,
    .suspend = ispscl_suspend,
    .resume = ispscl_resume,
    .driver =
    {
        .name = "sstar-ispscl",
        .of_match_table = of_match_ptr(sstar_ispscl_of_match),
    },
};

ISPSCL_DRV_HANDLE gpIspSclDrvHnd = NULL;

inline irqreturn_t IspScl_ISR(int num, void *priv)
{
    if (gpIspSclDrvHnd == NULL)
        return IRQ_NONE;

    return (DrvIspScl_Isr_Entry() == 0) ? IRQ_HANDLED : IRQ_NONE;
}

void IspScl_RegisterIsr(int nIspSclIsrNum)
{
    int nResult;

    nResult = request_irq(nIspSclIsrNum, IspScl_ISR, 0, "IspScl Interrupt", NULL);
    if (nResult)
    {
        ISPSCL_LOG(ISPSCL_LOG_ERR, "[ISPSCL] IspScl Interrupt failed by %d\n", nResult);
    }
    else
    {
        g_IspSclIsrRegistered = nIspSclIsrNum;
        CamOsIrqSetAffinityHint(nIspSclIsrNum, (const CamOsCpuMask_t *)cpu_online_mask);
        ISPSCL_LOG(ISPSCL_LOG_ERR, "[ISPSCL] IspScl Interrupt SUCCESS with IsrNum: %d\n", nIspSclIsrNum);
    }
}

int __init IspScl_Driver_Init(void)
{
    int ret;

    ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s]\n", __FUNCTION__);

    ret = CamPlatformDriverRegister(&ispscl_driver);
    if (ret)
    {
        ISPSCL_LOG(ISPSCL_LOG_ERR, "[%s] Driver register fail !!!\n", __FUNCTION__);
        return ret;
    }

    if (gpIspSclDrvHnd == NULL)
        gpIspSclDrvHnd = DrvIspScl_Open();

    if (gpIspSclDrvHnd && g_IspSclIsrNum)
        IspScl_RegisterIsr(g_IspSclIsrNum);

    return ret;
}

void __exit IspScl_Driver_Exit(void)
{
    if (g_IspSclIsrRegistered)
    {
        CamOsIrqSetAffinityHint(g_IspSclIsrRegistered, NULL);
        free_irq(g_IspSclIsrRegistered, NULL);
        g_IspSclIsrRegistered = 0;
    }

    if (gpIspSclDrvHnd)
    {
        DrvIspScl_Close(gpIspSclDrvHnd);
        gpIspSclDrvHnd = NULL;
    }

    CamPlatformDriverUnregister(&ispscl_driver);

    ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s]\n", __FUNCTION__);
}

module_init(IspScl_Driver_Init);
module_exit(IspScl_Driver_Exit);
