#ifndef _CHIP_COMMON_PANEL_DRV_PNL_INC_LINUX_DRV_PNL_MODULE_H_
#define _CHIP_COMMON_PANEL_DRV_PNL_INC_LINUX_DRV_PNL_MODULE_H_

#include "int-ll64.h"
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
} DrvPnlModuleDevice_t;

extern DrvPnlModuleDevice_t _tPnlDevice;

extern struct class *_tPnlClass;

extern char *PnlClassName;

extern u64 u64Pnl_DmaMask;

extern struct platform_device stDrvPnlPlatformDevice;

#endif
