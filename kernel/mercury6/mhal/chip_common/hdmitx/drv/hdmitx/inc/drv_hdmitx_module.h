#ifndef _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_DRV_HDMITX_MODULE_H_
#define _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_DRV_HDMITX_MODULE_H_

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
} DrvHdmitxModuleDevice_t;

extern DrvHdmitxModuleDevice_t _tHdmitxDevice;

extern struct class *_tHdmitxClass;

extern char *HdmitxClassName;

extern u64 u64Hdmitx_DmaMask;

extern struct platform_device stDrvHdmitxPlatformDevice;

#endif
