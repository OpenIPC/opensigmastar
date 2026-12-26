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
#include "../../../common/ispscl_mem_api.h"
#include "../../pub/drv_ispscl.h"

#define ISPSCL_REG_BASE_PHYS 0x1F000000
#define ISPSCL_REG_BASE_SIZE 0x400000
#define ISPSCL_IOC_MAGIC     'L'
#define ISPSCL_DEV_MAX       1

struct IspSclDevMap_s
{
    struct device *sysfs_dev;
};

typedef struct IspSclDevMap_s IspSclDevMap_t;

struct IspsclDevData_s
{
    struct miscdevice ispscl_misc_dev;
    struct device *sysfs_dev;
};

typedef struct IspsclDevData_s IspsclDevData_t;

int HalIspSclShowInts(u32 nDevId, char *sBuf, u32 nStrLen);
void IspSclRegisterIsr(u32 nDevId, int nIspSclIsrNum);
int IspScl_Driver_Init(void);
void IspScl_Driver_Exit(void);

static int g_as32Major[ISPSCL_DEV_MAX];
static dev_t g_astDevNo[ISPSCL_DEV_MAX];
static dev_t g_astDev[ISPSCL_DEV_MAX];

static long unsigned int g_uIspSclRegBase = 0;

long unsigned int IspSclSysRegV2R(void *virt)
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
static long int ispscl_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);

static struct platform_device *g_apstIspSclDevice[ISPSCL_DEV_MAX];

struct file_operations ispscl_fops =
{
    .owner = THIS_MODULE,
    .open = ispscl_open,
    .release = ispscl_release,
    .read = ispscl_fread,
    .write = ispscl_fwrite,
    .unlocked_ioctl = ispscl_ioctl,
};

static int ispscl_open(struct inode *inode, struct file *fp)
{
    u32 nDevId = 0;

    if (fp && g_apstIspSclDevice[nDevId])
        fp->private_data = g_apstIspSclDevice[nDevId]->dev.platform_data;

    return 0;
}

static int ispscl_release(struct inode *inode, struct file *fp)
{
    u32 nDevId = 0;

    if (fp && g_apstIspSclDevice[nDevId])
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
    char *ps8Kbuf;
    int param[4];

    memset(param, 0, sizeof(param));

    ps8Kbuf = vmalloc(size + 1);
    if (!ps8Kbuf)
        return -ENOMEM;

    if (copy_from_user(ps8Kbuf, buf, size))
    {
        vfree(ps8Kbuf);
        return 0;
    }

    ps8Kbuf[size] = '\0';
    sscanf(ps8Kbuf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);

    vfree(ps8Kbuf);

    return size;
}

static long int ispscl_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    int ret = 0;

    if (_IOC_TYPE(cmd) != ISPSCL_IOC_MAGIC)
        return -ENOTTY;

    return ret;
}

static IspSclDevMap_t g_astIspsclDevMap[ISPSCL_DEV_MAX];

static inline u32 _DrvIspsclGetDevIdByDeviceNode(struct device *dev)
{
    u32 i, nId = 0;

    for (i = 0; i < ISPSCL_DEV_MAX; i++)
    {
        if (g_astIspsclDevMap[i].sysfs_dev == dev)
        {
            nId = i;
            break;
        }
    }

    return nId;
}

static ssize_t _IspsclIntsShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    u32 nDevId = _DrvIspsclGetDevIdByDeviceNode(dev);

    return HalIspSclShowInts(nDevId, str, end - str);
}

DEVICE_ATTR(ispscl_ints, 0444, _IspsclIntsShow, NULL);

static ssize_t _IspsclFuncShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    return CamOsSnprintf(str, PAGE_SIZE, "IspScl Func\n");
}

static ssize_t _IspsclFuncStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char *str = (char *)buf;
    char *end = (char *)buf + PAGE_SIZE;
    uint32_t nParameter;

    if (!buf)
        return 0;

    nParameter = simple_strtoul(str, &end, 10);

    return count;
}

DEVICE_ATTR(ispscl_func, 0600, _IspsclFuncShow, _IspsclFuncStore);

static int g_as8IspsclIsrNum[ISPSCL_DEV_MAX];

static struct of_device_id g_astSstarIspsclOfMatch[] =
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

    DrvIspScl_Init(0);

    return 0;
}

static int ispscl_probe(struct platform_device *pdev)
{
    int err = 0;
    int ret;
    IspsclDevData_t *pstIspsclData;
    u32 nDevId = 0;
    char s8DevName[16];

    pstIspsclData = kzalloc(sizeof(IspsclDevData_t), GFP_KERNEL);
    if (!pstIspsclData)
        return -ENOENT;

    pdev->dev.platform_data = pstIspsclData;
    g_apstIspSclDevice[nDevId] = pdev;

    pstIspsclData->ispscl_misc_dev.minor = MISC_DYNAMIC_MINOR;
    pstIspsclData->ispscl_misc_dev.name = "ispscl";
    pstIspsclData->ispscl_misc_dev.fops = &ispscl_fops;
    pstIspsclData->ispscl_misc_dev.parent = &pdev->dev;
    misc_register(&pstIspsclData->ispscl_misc_dev);

    ret = alloc_chrdev_region(&g_astDevNo[nDevId], 0, 1, "ispscl0");

    g_as32Major[nDevId] = MAJOR(g_astDevNo[nDevId]);
    g_astDev[nDevId] = MKDEV(g_as32Major[nDevId], 0);

    strcpy(s8DevName, "ispscl0");
    pstIspsclData->sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, g_astDev[nDevId], NULL, s8DevName);
    if (pstIspsclData->sysfs_dev)
    {
        CamSysfsCreateLink(&pdev->dev.parent->kobj, &pstIspsclData->sysfs_dev->kobj, "ispscl0");
        pdev->dev.platform_data = pstIspsclData;
        pstIspsclData->sysfs_dev->platform_data = pstIspsclData;

        CamDeviceCreateFile(pstIspsclData->sysfs_dev, &dev_attr_ispscl_func);
        err = CamDeviceCreateFile(pstIspsclData->sysfs_dev, &dev_attr_ispscl_ints);
    }

    g_as8IspsclIsrNum[nDevId] = CamIrqOfParseAndMap(pdev->dev.of_node, 0);

    return err;
}

static int ispscl_remove(struct platform_device *pdev)
{
    IspsclDevData_t *pstIspsclData = pdev->dev.platform_data;
    u32 nDevId = 0;

    if (pstIspsclData->sysfs_dev)
    {
        CamSysfsDeleteLink(&pdev->dev.parent->kobj, &pstIspsclData->sysfs_dev->kobj, "ispscl0");
        CamDeviceRemoveFile(pstIspsclData->sysfs_dev, &dev_attr_ispscl_func);
        CamDeviceRemoveFile(pstIspsclData->sysfs_dev, &dev_attr_ispscl_ints);
    }

    misc_deregister(&pstIspsclData->ispscl_misc_dev);
    CamDeviceDestroy(msys_get_sysfs_class(), g_astDev[nDevId]);
    unregister_chrdev_region(g_astDev[nDevId], 1);
    kfree(pstIspsclData);

    return 0;
}

static struct platform_driver g_stIspsclDriver =
{
    .probe = ispscl_probe,
    .remove = ispscl_remove,
    .suspend = ispscl_suspend,
    .resume = ispscl_resume,
    .driver =
    {
        .name = "sstar-ispscl",
        .of_match_table = of_match_ptr(g_astSstarIspsclOfMatch),
    },
};

ISPSCL_DRV_HANDLE g_apIspSclDrvHnd[ISPSCL_DEV_MAX];

inline irqreturn_t IspSclIsr(int num, void *priv);

inline irqreturn_t IspSclIsr(int num, void *priv)
{
    if (g_apIspSclDrvHnd[0] == NULL)
        return IRQ_NONE;

    return (DrvIspScl_Isr_Entry(0) == 0) ? IRQ_HANDLED : IRQ_NONE;
}

void IspSclRegisterIsr(u32 nDevId, int nIspSclIsrNum)
{
    int nResult;

    nResult = request_irq(nIspSclIsrNum, IspSclIsr, 0, "IspScl Interrupt", NULL);
    if (!nResult)
        CamOsIrqSetAffinityHint(nIspSclIsrNum, (const CamOsCpuMask_t *)cpu_online_mask);
}

int __init IspScl_Driver_Init(void)
{
    int ret;

    ret = CamPlatformDriverRegister(&g_stIspsclDriver);
    if (ret)
        return ret;

    if (g_apIspSclDrvHnd[0] == NULL)
        g_apIspSclDrvHnd[0] = DrvIspScl_Open(0);

    if (g_apIspSclDrvHnd[0] && g_as8IspsclIsrNum[0])
        IspSclRegisterIsr(0, g_as8IspsclIsrNum[0]);

    return ret;
}

void __exit IspScl_Driver_Exit(void)
{
    CamOsIrqSetAffinityHint(g_as8IspsclIsrNum[0], NULL);
    free_irq(g_as8IspsclIsrNum[0], NULL);

    if (g_apIspSclDrvHnd[0])
    {
        DrvIspScl_Close(0, g_apIspSclDrvHnd[0]);
        g_apIspSclDrvHnd[0] = NULL;
    }

    CamPlatformDriverUnregister(&g_stIspsclDriver);
}
