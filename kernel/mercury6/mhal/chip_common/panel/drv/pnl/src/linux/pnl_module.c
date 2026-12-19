#define _PNL_MODULE_C_

#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of_address.h>
#include "../../../../hal/pub/pnl_debug.h"
#include "../../inc/linux/drv_pnl_module.h"
#include "../../inc/linux/pnl_sysfs.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "ms_msys.h"
#include "../../inc/drv_pnl_os.h"

#define DRV_PNL_DEVICE_COUNT 1
#define DRV_PNL_DEVICE_NAME  "mpnl"

void _DrvPnlModuleInit(void);
void _DrvPnlModuleDeInit(void);

DrvPnlModuleDevice_t _tPnlDevice =
{
    .tDevNumber = 0,
    .refCnt = 0,
    .devicenode = NULL,
    .cdev =
    {
        .kobj = {.name = DRV_PNL_DEVICE_NAME, },
        .owner = THIS_MODULE,
    },
};

struct class *_tPnlClass = NULL;
char *PnlClassName = "m_pnl_class";

u64 u64Pnl_DmaMask = 0xffffffffUL;

struct platform_device stDrvPnlPlatformDevice =
{
    .name = DRV_PNL_DEVICE_NAME,
    .id = 0,
    .dev =
    {
        .of_node = NULL,
        .dma_mask = &u64Pnl_DmaMask,
        .coherent_dma_mask = 0xffffffffUL
    }
};

void _DrvPnlModuleInit(void)
{
    int s32Ret;

    if (_tPnlDevice.refCnt == 0)
    {
        _tPnlDevice.refCnt++;

        s32Ret = alloc_chrdev_region(&_tPnlDevice.tDevNumber, 0, 1, DRV_PNL_DEVICE_NAME);

        if (!_tPnlClass)
        {
            _tPnlClass = msys_get_sysfs_class();
            if (!_tPnlClass)
            {
                _tPnlClass = CamClassCreate(THIS_MODULE, PnlClassName);
            }
        }
        else
        {
            cdev_init(&_tPnlDevice.cdev, &_tPnlDevice.fops);
            if (0 != (s32Ret = cdev_add(&_tPnlDevice.cdev, _tPnlDevice.tDevNumber, DRV_PNL_DEVICE_COUNT)))
            {
                PNL_ERR("%s %d Unable add a character device\n", __FUNCTION__, 78);
            }
        }

        if (_tPnlDevice.devicenode == NULL)
        {
            _tPnlDevice.devicenode = CamDeviceCreate(_tPnlClass, NULL, _tPnlDevice.tDevNumber, NULL, DRV_PNL_DEVICE_NAME);
            DrvPnlSysfsInit(_tPnlDevice.devicenode);
        }

        if (stDrvPnlPlatformDevice.dev.of_node == NULL)
        {
            stDrvPnlPlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sstar,pnl");

            if (stDrvPnlPlatformDevice.dev.of_node == NULL)
            {
                PNL_ERR("%s %d:: Get Device mode Fail!!\n", __FUNCTION__, 94);
            }
        }

        DrvPnlOsSetDeviceNode(&stDrvPnlPlatformDevice);
    }
    else
    {
        _tPnlDevice.refCnt++;
    }
}

void _DrvPnlModuleDeInit(void)
{
    if (_tPnlDevice.refCnt)
    {
        _tPnlDevice.refCnt--;
    }

    if (_tPnlDevice.refCnt == 0)
    {
        if (_tPnlDevice.cdev.count)
        {
            cdev_del(&_tPnlDevice.cdev);
        }

        unregister_chrdev_region(_tPnlDevice.tDevNumber, 1);

        if (_tPnlDevice.devicenode)
        {
            CamDeviceUnregister(_tPnlDevice.devicenode);
            _tPnlDevice.devicenode = NULL;
        }

        stDrvPnlPlatformDevice.dev.of_node = NULL;
        _tPnlClass = NULL;
    }
}
