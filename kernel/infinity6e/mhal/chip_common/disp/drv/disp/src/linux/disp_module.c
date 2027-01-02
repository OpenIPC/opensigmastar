#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include "../../../../hal/pub/disp_debug.h"
#include "../../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../../hal/pub/hal_disp_st.h"
#include "../../../../hal/infinity6e/inc/hal_disp_util.h"
#include "../../inc/linux/drv_disp_module.h"
#include "../../inc/linux/disp_sysfs.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_disp_irq.h"
#include "../../inc/drv_disp_os.h"
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../pub/drv_disp_if.h"

void _DrvDispGetIrqNum(struct platform_device *pDev, u8 u8Idx, u8 u8DevId);
void _DrvDispModuleInit(void);
void _DrvDispModuleDeInit(void);
#define _DISP_MODULE_C_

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
    u16 uVar1;
    u32 uVar2;
    u8 u8Idx;

    if (_tDispDevice.refCnt == 0)
    {
        _tDispDevice.refCnt = 1;
        alloc_chrdev_region(&_tDispDevice.tDevNumber,0,1,"mdisp");
        if (_tDispClass == NULL)
        {
            _tDispClass = msys_get_sysfs_class();
            if (_tDispClass == NULL)
            {
                _tDispClass = CamClassCreate(NULL,DispClassName);
            }
        }
        else
        {
            cdev_init(&_tDispDevice.cdev,&_tDispDevice.fops);
            uVar2 = cdev_add(&_tDispDevice.cdev,_tDispDevice.tDevNumber,1);
            if (uVar2 != 0)
            {
                CamOsPrintf("\x1b[1;31m[DISP] Unable add a character device\n\x1b[m");
            }
        }
        if ((_tDispDevice.devicenode == NULL) && (_tDispClass != NULL))
        {
            _tDispDevice.devicenode = (struct device *)CamDeviceCreate(_tDispClass,0,_tDispDevice.tDevNumber,0,"mdisp");
            DrvDispSysfsInit(_tDispDevice.devicenode);
        }
        if (stDrvDispPlatformDevice.dev.of_node == NULL)
        {
            stDrvDispPlatformDevice.dev.of_node = of_find_compatible_node(NULL,NULL,"sstar,disp");
            if (stDrvDispPlatformDevice.dev.of_node == NULL)
            {
                CamOsPrintf("\x1b[1;31m[DISP INIT] Get Device mode Fail!!\n\x1b[m");
            }
        }
    }
    uVar1 = DrvDispIrqGetIrqCount();
    for (u8Idx = 0; u8Idx < (u8)uVar1; u8Idx = u8Idx + 1)
    {
        _DrvDispGetIrqNum(&stDrvDispPlatformDevice,u8Idx,u8Idx);
    }
    DrvDispOsSetDeviceNode(&stDrvDispPlatformDevice);
}

void _DrvDispModuleDeInit(void)
{
    if ((_tDispDevice.refCnt == 0) || (_tDispDevice.refCnt = _tDispDevice.refCnt + -1, _tDispDevice.refCnt == 0))
    {
        if (_tDispDevice.cdev.count != 0)
        {
            cdev_del(&_tDispDevice.cdev);
        }
        unregister_chrdev_region(_tDispDevice.tDevNumber,1);
        stDrvDispPlatformDevice.dev.of_node = NULL;
        _tDispClass = NULL;
    }
}
