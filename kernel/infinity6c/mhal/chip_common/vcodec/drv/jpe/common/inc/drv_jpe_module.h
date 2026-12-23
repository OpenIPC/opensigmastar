#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_JPE_COMMON_INC_DRV_JPE_MODULE_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_JPE_COMMON_INC_DRV_JPE_MODULE_H_

#include "../../../../hal/common/inc/mhve_def.h"
#include "../../sstar_v3/inc/drv_jpe_dev.h"
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/platform_device.h>

int DrvJpeProbe(void *pstPlatformDevice);

int DrvJpeRemove(void *pstPlatformDevice);

struct JpeDeviceNode
{
    struct platform_device *pstPlatformDevice;
    struct device *dev;
    struct cdev charDev;
    JpeDev_t *pstJpeDev[1];
};

struct JpeDeviceNode *DrvJpeGetGlobalDeviceNode(void);

#endif
