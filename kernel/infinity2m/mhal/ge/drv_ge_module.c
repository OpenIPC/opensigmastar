#include "drv_ge_os.h"
#include "drvGE.h"
#include "ge_sysfs.h"
#include "halGE.h"
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "cam_sysfs.h"
#include "ms_msys.h"

typedef struct
{
    int s32Major;
    int s32Minor;
    int refCnt;
    struct cdev cdev;
    struct file_operations fops;
    struct device *devicenode;
} DrvGeModuleDevice_t;

static int DrvGeModuleSuspend(struct platform_device *dev, pm_message_t state);
static int DrvGeModuleResume(struct platform_device *dev);
void _DrvGeRemove(void);
void _DrvGeGetIrqNum(struct platform_device *pDev, u8 u8Idx, u8 u8DevId);
void _DrvGeModuleInit(void);
static int DrvGeModuleProbe(struct platform_device *pdev);
static int DrvGeModuleRemove(struct platform_device *pdev);
int DrvGeModuleInit(void);
void DrvGeModuleExit(void);

static DrvGeModuleDevice_t _tGeDevice =
{
    .s32Major = 250,
    .s32Minor = 240,
    .refCnt = 0,
    .cdev =
    {
        .kobj = {.name = "mge", },
        .owner = THIS_MODULE,
    },
    .fops =
    {
        .owner = THIS_MODULE,
    },
};

static struct class *_tGeClass = NULL;

static char *GeClassName = "m_ge_class";

static const struct of_device_id _GeMatchTable[] =
{
    { .compatible = "sstar,ge" },
    {}
};

static struct platform_driver stDrvGePlatformDriver =
{
    .probe      = DrvGeModuleProbe,
    .remove     = DrvGeModuleRemove,
    .suspend    = DrvGeModuleSuspend,
    .resume     = DrvGeModuleResume,
    .driver =
    {
        .of_match_table = of_match_ptr(_GeMatchTable),
        .name   = "mge",
        .owner  = THIS_MODULE,
    }
};

static u64 u64Ge_DmaMask = 0xffffffffUL;

static struct platform_device stDrvGePlatformDevice =
{
    .name = "mge",
    .id = 0,
    .dev =
    {
        .of_node = NULL,
        .dma_mask = &u64Ge_DmaMask,
        .coherent_dma_mask = 0xffffffffUL
    }
};

static int DrvGeModuleSuspend(struct platform_device *dev, pm_message_t state)
{
    int ret = 0;
    return ret;
}

static int DrvGeModuleResume(struct platform_device *dev)
{
    int ret = 0;

    printk("[GEMODULE] %s\n", __FUNCTION__);

    return ret;
}

void _DrvGeRemove(void)
{
    printk("[GEMODULE] %s\n", __FUNCTION__);
    if (_tGeDevice.cdev.count)
    {
        cdev_del(&_tGeDevice.cdev);
    }

    stDrvGePlatformDevice.dev.of_node = NULL;
    _tGeClass = NULL;
}

void _DrvGeGetIrqNum(struct platform_device *pDev, u8 u8Idx, u8 u8DevId)
{
    unsigned int GeIrqId = 0;

    GeIrqId = CamOfIrqToResource(pDev->dev.of_node, u8Idx, NULL);

    if (!GeIrqId)
    {
        printk("[GEMODULE] Can't Get SCL_IRQ\n");
        return;
    }
    else
    {
        GE_SetIsrNum(GeIrqId);
    }
}

void _DrvGeModuleInit(void)
{
    int s32Ret;
    dev_t dev;

    if (_tGeDevice.s32Major)
    {
        dev = MKDEV(_tGeDevice.s32Major, _tGeDevice.s32Minor);

        if (!_tGeClass)
        {
            _tGeClass = msys_get_sysfs_class();
            if (!_tGeClass)
            {
                _tGeClass = CamClassCreate(THIS_MODULE, GeClassName);
            }
        }
        else
        {
            cdev_init(&_tGeDevice.cdev, &_tGeDevice.fops);
            if (0 != (s32Ret = cdev_add(&_tGeDevice.cdev, dev, 1)))
            {
                printk("[GEMODULE] Unable add a character device\n");
            }
        }

        if (_tGeDevice.devicenode == NULL)
        {
            _tGeDevice.devicenode = CamDeviceCreate(_tGeClass, NULL, dev, NULL, "mge");
            DrvGeSysfsInit(_tGeDevice.devicenode);
        }

        if (stDrvGePlatformDevice.dev.of_node == NULL)
        {
            stDrvGePlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sstar,ge");
            if (stDrvGePlatformDevice.dev.of_node == NULL)
            {
                printk("[GEMODULE] Get Device mode Fail!!\n");
            }
        }
    }

    _DrvGeGetIrqNum(&stDrvGePlatformDevice, 0, 0);

    DrvGeOsSetDeviceNode(&stDrvGePlatformDevice);
}

void _DrvGeModuleExit(void)
{
    if (_tGeDevice.devicenode)
    {
        CamDeviceUnregister(_tGeDevice.devicenode);
        _tGeDevice.devicenode = NULL;
    }
}

static int DrvGeModuleProbe(struct platform_device *pdev)
{
    int s32Ret;
    dev_t dev;

    printk("[GEMODULE] %s:%d\n", __FUNCTION__, 236);

    if (_tGeDevice.s32Major == 0)
    {
        s32Ret = alloc_chrdev_region(&dev, _tGeDevice.s32Minor, 1, "mge");
        _tGeDevice.s32Major = MAJOR(dev);
    }

    _tGeClass = msys_get_sysfs_class();

    if (!_tGeClass)
    {
        _tGeClass = CamClassCreate(THIS_MODULE, GeClassName);
    }
    if (IS_ERR(_tGeClass))
    {
        printk("[GEMODULE]Failed at class_create().Please exec [mknod] before operate the device/n");
    }

    printk("[GEMODULE] %s\n", __FUNCTION__);
    stDrvGePlatformDevice.dev.of_node = pdev->dev.of_node;

    _DrvGeModuleInit();

    return 0;
}

static int DrvGeModuleRemove(struct platform_device *pdev)
{
    printk("[GEMODULE] %s\n", __FUNCTION__);
    _DrvGeRemove();
    CamDeviceUnregister(_tGeDevice.devicenode);

    return 0;
}

int DrvGeModuleInit(void)
{
    int ret = 0;

    printk("[GEMODULE] %s:%d\n", __FUNCTION__, 286);

    ret = CamPlatformDriverRegister(&stDrvGePlatformDriver);
    if (!ret)
    {
        printk("[GEMODULE] platform_driver_register success\n");
    }
    else
    {
        printk("[GEMODULE] platform_driver_register failed\n");
        CamPlatformDriverUnregister(&stDrvGePlatformDriver);
    }

    return ret;
}

void DrvGeModuleExit(void)
{
    printk("[GEMODULE] %s\n", __FUNCTION__);
    CamPlatformDriverUnregister(&stDrvGePlatformDriver);
}

module_init(DrvGeModuleInit);
module_exit(DrvGeModuleExit);
