#define _DISP_MODULE_C_

#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>

#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../../hal/pub/disp_debug.h"
#include "../../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../../hal/pub/hal_disp_st.h"
#include "../../inc/linux/drv_disp_module.h"
#include "../../pub/drv_disp_if.h"
#include "../../inc/linux/disp_sysfs.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_disp_irq.h"
#include "../../inc/drv_disp_os.h"

#define DRV_DISP_DEVICE_COUNT 1
#define DRV_DISP_DEVICE_NAME  "mdisp"

DrvDispModuleDevice_t _tDispDevice = {
    .tDevNumber = 0,
    .refCnt = 0,
    .devicenode = NULL,
    .cdev =
        {
            .kobj =
                {
                    .name = DRV_DISP_DEVICE_NAME,
                },
            .owner = THIS_MODULE,
        },
};

struct class *_tDispClass = NULL;
char *DispClassName = "m_disp_class";

u64 u64Disp_DmaMask = 0xffffffffUL;

struct platform_device stDrvDispPlatformDevice = {
    .name = DRV_DISP_DEVICE_NAME,
    .id = 0,
    .dev = {.of_node = NULL, .dma_mask = &u64Disp_DmaMask, .coherent_dma_mask = 0xffffffffUL}};

void _DrvDispGetIrqNum(struct platform_device *pDev, u8 u8Idx, u8 u8DevId)
{
    unsigned int DispIrqId = 0;

    DispIrqId = CamOfIrqToResource(pDev->dev.of_node, u8Idx, NULL);

    if (!DispIrqId)
    {
        DISP_ERR("[DISPMODULE] Can't Get SCL_IRQ, Idx=%d, DevId=%d\n", u8Idx, u8DevId);
    }
    else
    {
        DrvDispIrqSetIsrNum(u8DevId, DispIrqId);
    }
}

void _DrvDispModuleInit(void)
{
    int s32Ret;
    u8 i, u8IrqCnt;

    if (_tDispDevice.refCnt == 0)
    {
        _tDispDevice.refCnt++;

        s32Ret = alloc_chrdev_region(&_tDispDevice.tDevNumber, 0, DRV_DISP_DEVICE_COUNT, DRV_DISP_DEVICE_NAME);

        if (!_tDispClass)
        {
            _tDispClass = msys_get_sysfs_class();
            if (!_tDispClass)
            {
                _tDispClass = CamClassCreate(THIS_MODULE, DispClassName);
            }
        }
        else
        {
            cdev_init(&_tDispDevice.cdev, &_tDispDevice.fops);
            if (0 != (s32Ret = cdev_add(&_tDispDevice.cdev, _tDispDevice.tDevNumber, DRV_DISP_DEVICE_COUNT)))
            {
                DISP_ERR("[DISP] Unable add a character device\n");
            }
        }

        if (_tDispDevice.devicenode == NULL && _tDispClass)
        {
            _tDispDevice.devicenode =
                CamDeviceCreate(_tDispClass, NULL, _tDispDevice.tDevNumber, NULL, DRV_DISP_DEVICE_NAME);
            DrvDispSysfsInit(_tDispDevice.devicenode);
        }

        if (stDrvDispPlatformDevice.dev.of_node == NULL)
        {
            stDrvDispPlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sstar,disp");
        }
        if (stDrvDispPlatformDevice.dev.of_node == NULL)
        {
            DISP_ERR("[DISP INIT] Get Device mode Fail!!\n");
        }
    }

    u8IrqCnt = DrvDispIrqGetIrqCount();
    for (i = 0; i < u8IrqCnt; i++)
    {
        _DrvDispGetIrqNum(&stDrvDispPlatformDevice, i, i);
    }

    DrvDispOsSetDeviceNode(&stDrvDispPlatformDevice);

    DrvDispIfClkOn();
}

void _DrvDispModuleDeInit(void)
{
    if (_tDispDevice.refCnt)
    {
        _tDispDevice.refCnt--;
    }

    if (_tDispDevice.refCnt == 0)
    {
        if (_tDispDevice.cdev.count)
        {
            cdev_del(&_tDispDevice.cdev);
        }

        unregister_chrdev_region(_tDispDevice.tDevNumber, 1);

        if (_tDispDevice.devicenode)
        {
            CamDeviceUnregister(_tDispDevice.devicenode);
            _tDispDevice.devicenode = NULL;
        }

        stDrvDispPlatformDevice.dev.of_node = NULL;
        _tDispClass = NULL;
    }

    DrvDispIfClkOff();
}
