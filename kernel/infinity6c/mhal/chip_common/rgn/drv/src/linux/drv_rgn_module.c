#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../hal/common/rgn_debug.h"
#include "../../pub/mhal_rgn_datatype.h"
#include "../../inc/linux/drv_rgn_module.h"

void DrvRgnModuleInition(void);
void DrvRgnModuleDeInition(void);

static int _DrvRgnModuleSuspend(struct platform_device *dev, pm_message_t state);
static int _DrvRgnModuleResume(struct platform_device *dev);
static int _DrvRgnModuleProbe(struct platform_device *pdev);
static int _DrvRgnModuleRemove(struct platform_device *pdev);

struct of_device_id g_stRgnMatchTable[] = {
    {.compatible = "sstar,rgn"},
    {},
};

struct platform_driver g_stDrvRgnPlatformDriver = {
    .probe   = _DrvRgnModuleProbe,
    .remove  = _DrvRgnModuleRemove,
    .suspend = _DrvRgnModuleSuspend,
    .resume  = _DrvRgnModuleResume,
    .driver =
        {
            .name           = "mrgn",
            .of_match_table = g_stRgnMatchTable,
        },
};

static int _DrvRgnModuleSuspend(struct platform_device *dev, pm_message_t state)
{
    int ret = 0;

    return ret;
}

static int _DrvRgnModuleResume(struct platform_device *dev)
{
    int ret = 0;

    return ret;
}

static int _DrvRgnModuleProbe(struct platform_device *pdev)
{
    g_pstRgnClass                        = msys_get_sysfs_class();
    g_stDrvRgnPlatformDevice.dev.of_node = pdev->dev.of_node;
    DrvRgnModuleInition();
    return 0;
}

static int _DrvRgnModuleRemove(struct platform_device *pdev)
{
    DrvRgnModuleDeInition();
    CamDeviceUnregister(g_stRgnDevice.devicenode);
    return 0;
}

int DrvRgnModuleInit(void)
{
    int ret;

    ret = CamPlatformDriverRegister(&g_stDrvRgnPlatformDriver);
    if (ret)
    {
        CamPlatformDriverUnregister(&g_stDrvRgnPlatformDriver);
    }
    return ret;
}

void DrvRgnModuleExit(void)
{
    CamPlatformDriverUnregister(&g_stDrvRgnPlatformDriver);
}
