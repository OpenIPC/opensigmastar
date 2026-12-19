#include "../inc/mdrv_jpd_os.h"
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
} DrvJPDModuleDevice_t;

void DrvJPDModuleInit(void);
void DrvJPDModuleExit(void);

static DrvJPDModuleDevice_t _tJpdDevice =
{
    .s32Major = 250,
    .s32Minor = 251,
    .refCnt = 0,
    .devicenode = NULL,
    .cdev =
    {
        .kobj = {.name = "jpd", },
        .owner = THIS_MODULE,
    },
};

static struct class *_tJPDClass = NULL;
static char *JPDClassName = "jpd_class";
static u64 u64JPD_DmaMask = 0xffffffffUL;

static struct platform_device stDrvJPDPlatformDevice =
{
    .name = "jpd",
    .id = 0,
    .dev =
    {
        .of_node = NULL,
        .dma_mask = &u64JPD_DmaMask,
        .coherent_dma_mask = 0xffffffffUL
    }
};

void DrvJPDModuleInit(void)
{
    int s32Ret;
    dev_t dev;

    if (_tJpdDevice.s32Major)
    {
        dev = MKDEV(_tJpdDevice.s32Major, _tJpdDevice.s32Minor);

        if (!_tJPDClass)
        {
            _tJPDClass = msys_get_sysfs_class();
            if (!_tJPDClass)
            {
                _tJPDClass = CamClassCreate(THIS_MODULE, JPDClassName);
            }
        }
        else
        {
            cdev_init(&_tJpdDevice.cdev, &_tJpdDevice.fops);
            if (0 != (s32Ret = cdev_add(&_tJpdDevice.cdev, dev, 1)))
            {
                printk("[JPDMODULE] Unable add a character device\n");
            }
        }

        if (_tJpdDevice.devicenode == NULL)
        {
            _tJpdDevice.devicenode = CamDeviceCreate(_tJPDClass, NULL, dev, NULL, "jpd");
            DrvJPDSysfsInit(_tJpdDevice.devicenode);
        }

        if (stDrvJPDPlatformDevice.dev.of_node == NULL)
        {
            stDrvJPDPlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sstar,njpd");
            if (stDrvJPDPlatformDevice.dev.of_node == NULL)
            {
                printk("[JPDMODULE] Get Device mode Fail!!\n");
            }
        }
    }

    DrvJPDOsSetDeviceNode(&stDrvJPDPlatformDevice);
}

void DrvJPDModuleExit(void)
{
    printk("[JPDMODULE] %s\n", __FUNCTION__);

    if (_tJpdDevice.devicenode)
    {
        CamDeviceUnregister(_tJpdDevice.devicenode);
        _tJpdDevice.devicenode = NULL;
    }
}
