#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../hal/common/rgn_debug.h"
#include "../../pub/mhal_rgn_datatype.h"
#include "../../inc/linux/drv_rgn_module.h"

#define DRV_RGN_DEVICE_COUNT 1
#define DRV_RGN_DEVICE_NAME  "mrgn"
#define DRV_RGN_DEVICE_MINOR 0

void DrvRgnModuleInition(void);
void DrvRgnModuleDeInition(void);

DrvRgnModuleDevice_t g_stRgnDevice = {
    .cdev =
        {
            .kobj = {.name = DRV_RGN_DEVICE_NAME},
        },
};

struct class *g_pstRgnClass     = NULL;
char *        g_pu8RgnClassName = "m_rgn_class";

u64 u64Rgn_DmaMask = 0xffffffffUL;

struct platform_device g_stDrvRgnPlatformDevice = {
    .name = DRV_RGN_DEVICE_NAME,
    .id   = 0,
    .dev =
        {
            .of_node           = NULL,
            .dma_mask          = &u64Rgn_DmaMask,
            .coherent_dma_mask = 0xffffffffUL,
        },
};

void DrvRgnModuleInition(void)
{
    int s32Ret;

    if (g_stRgnDevice.refCnt)
    {
        return;
    }
    g_stRgnDevice.refCnt++;
    s32Ret = alloc_chrdev_region(&g_stRgnDevice.tDevNumber, DRV_RGN_DEVICE_MINOR, DRV_RGN_DEVICE_COUNT, DRV_RGN_DEVICE_NAME);
    if (g_pstRgnClass)
    {
        cdev_init(&g_stRgnDevice.cdev, &g_stRgnDevice.fops);
        s32Ret = cdev_add(&g_stRgnDevice.cdev, g_stRgnDevice.tDevNumber, DRV_RGN_DEVICE_COUNT);
    }
    else
    {
        g_pstRgnClass = msys_get_sysfs_class();
        if (!g_pstRgnClass)
        {
            g_pstRgnClass = CamClassCreate(NULL, g_pu8RgnClassName);
        }
    }
    if (g_stRgnDevice.devicenode == NULL && g_pstRgnClass)
    {
        g_stRgnDevice.devicenode = CamDeviceCreate(g_pstRgnClass, NULL, g_stRgnDevice.tDevNumber, NULL, DRV_RGN_DEVICE_NAME);
    }
    if (g_stDrvRgnPlatformDevice.dev.of_node == NULL)
    {
        g_stDrvRgnPlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sstar,rgn");
    }
}

void DrvRgnModuleDeInition(void)
{
    if (g_stRgnDevice.refCnt)
    {
        g_stRgnDevice.refCnt--;
        if (g_stRgnDevice.refCnt)
        {
            return;
        }
    }
    if (g_stRgnDevice.devicenode)
    {
        if (!IS_ERR(g_stRgnDevice.devicenode))
        {
            CamDeviceDestroy(g_pstRgnClass, g_stRgnDevice.tDevNumber);
        }
        g_stRgnDevice.devicenode = NULL;
    }
    if (g_stRgnDevice.cdev.count)
    {
        cdev_del(&g_stRgnDevice.cdev);
    }
    unregister_chrdev_region(g_stRgnDevice.tDevNumber, DRV_RGN_DEVICE_COUNT);
    g_stDrvRgnPlatformDevice.dev.of_node = NULL;
    g_pstRgnClass                        = NULL;
}
