#ifndef _MHAL_CHIP_COMMON_DISP_DRV_DISP_INC_LINUX_DRV_DISP_MODULE_H_
#define _MHAL_CHIP_COMMON_DISP_DRV_DISP_INC_LINUX_DRV_DISP_MODULE_H_

#include <linux/cdev.h>
#include <linux/device.h>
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
} DrvDispModuleDevice_t;

extern DrvDispModuleDevice_t _tDispDevice;

extern struct class *_tDispClass;

extern char *DispClassName;

extern long long unsigned int u64Disp_DmaMask;

extern struct platform_device stDrvDispPlatformDevice;

#endif
