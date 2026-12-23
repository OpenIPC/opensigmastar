#ifndef _MHAL_CHIP_COMMON_RGN_DRV_INC_LINUX_DRV_RGN_MODULE_H_
#define _MHAL_CHIP_COMMON_RGN_DRV_INC_LINUX_DRV_RGN_MODULE_H_

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/device/class.h>
#include <linux/fs.h>
#include <linux/platform_device.h>
#include <linux/types.h>

typedef struct
{
    dev_t tDevNumber;
    int refCnt;
    struct cdev cdev;
    struct file_operations fops;
    struct device *devicenode;
} DrvRgnModuleDevice_t;

extern DrvRgnModuleDevice_t g_stRgnDevice;

extern struct class *g_pstRgnClass;

extern char *g_pu8RgnClassName;

extern u64 u64Rgn_DmaMask;

extern struct platform_device g_stDrvRgnPlatformDevice;

#endif
