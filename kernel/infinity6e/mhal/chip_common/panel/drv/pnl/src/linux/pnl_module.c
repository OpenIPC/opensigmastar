#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of_address.h>
#include "../../../../hal/pub/pnl_debug.h"
#include "../../inc/linux/drv_pnl_module.h"
#include "../../inc/linux/pnl_sysfs.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_pnl_os.h"
#include "cam_sysfs.h"
#include "ms_msys.h"
#define _PNL_MODULE_C_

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
    if (_tPnlDevice.refCnt == 0)
    {
        _tPnlDevice.refCnt = 1;
        alloc_chrdev_region(&_tPnlDevice.tDevNumber,0,1,"mpnl");
        if (_tPnlClass == NULL)
        {
            _tPnlClass = msys_get_sysfs_class();
            if (_tPnlClass == NULL)
                _tPnlClass = CamClassCreate(NULL,PnlClassName);
        }
        else
        {
            cdev_init(&_tPnlDevice.cdev,&_tPnlDevice.fops);
            if (cdev_add(&_tPnlDevice.cdev,_tPnlDevice.tDevNumber,1) != 0)
                CamOsPrintf("\x1b[1;31m%s %d Unable add a character device\n\x1b[m", __FUNCTION__, 0x4d);
        }
        if (_tPnlDevice.devicenode == NULL)
        {
            _tPnlDevice.devicenode = (struct device *)CamDeviceCreate(_tPnlClass,0,_tPnlDevice.tDevNumber,0,"mpnl");
            DrvPnlSysfsInit(_tPnlDevice.devicenode);
        }
        if (stDrvPnlPlatformDevice.dev.of_node == NULL)
        {
            stDrvPnlPlatformDevice.dev.of_node = of_find_compatible_node(NULL,NULL,"sstar,pnl");
            if (stDrvPnlPlatformDevice.dev.of_node == NULL)
                CamOsPrintf("\x1b[1;31m%s %d:: Get Device mode Fail!!\n\x1b[m", __FUNCTION__, 0x5d);
        }
        DrvPnlOsSetDeviceNode(&stDrvPnlPlatformDevice);
        return;
    }
    _tPnlDevice.refCnt = _tPnlDevice.refCnt + 1;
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

        stDrvPnlPlatformDevice.dev.of_node = NULL;
        _tPnlClass = NULL;
    }
}
