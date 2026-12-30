#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/err.h>
#include "../../../../hal/pub/disp_debug.h"
#include "../../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../../hal/pub/hal_disp_st.h"
#include "../../../../hal/infinity6e/inc/hal_disp_util.h"
#include "../../inc/linux/drv_disp_module.h"
#include "cam_os_wrapper.h"
#include "ms_msys.h"
#include "cam_sysfs.h"
#define _DRV_DISP_MODULE_C_

#define DRV_DISP_DEVICE_NAME "mdisp"

static int DrvDispModuleSuspend(struct platform_device *dev, pm_message_t state);
static int DrvDispModuleResume(struct platform_device *dev);
static int DrvDispModuleProbe(struct platform_device *pdev);
static int DrvDispModuleRemove(struct platform_device *pdev);
int DrvDispModuleInit(void);
void DrvDispModuleExit(void);

extern void _DrvDispModuleInit(void);
extern void _DrvDispModuleDeInit(void);

struct of_device_id _DispMatchTable[] = {{.compatible = "sstar,disp"}, {}};

struct platform_driver stDrvDispPlatformDriver = {
    .probe = DrvDispModuleProbe,
    .remove = DrvDispModuleRemove,
    .suspend = DrvDispModuleSuspend,
    .resume = DrvDispModuleResume,
    .driver =
        {
            .name = DRV_DISP_DEVICE_NAME,
            .owner = THIS_MODULE,
            .of_match_table = of_match_ptr(_DispMatchTable),
        },
};

static int DrvDispModuleSuspend(struct platform_device *dev, pm_message_t state)
{
    int ret = 0;

    return ret;
}

static int DrvDispModuleResume(struct platform_device *dev)
{
    int ret = 0;

    DISP_DBG(DISP_DBG_LEVEL_IO, "%s %d\n", __FUNCTION__, 103);
    return ret;
}

static int DrvDispModuleProbe(struct platform_device *pdev)
{
    _tDispClass = msys_get_sysfs_class();

    if (IS_ERR(_tDispClass))
    {
        DISP_ERR("%s %d class_create() fail. Please exec [mknod] before operate the device\n", __FUNCTION__, 116);
    }

    stDrvDispPlatformDevice.dev.of_node = pdev->dev.of_node;

    _DrvDispModuleInit();

    return 0;
}

static int DrvDispModuleRemove(struct platform_device *pdev)
{
    DISP_DBG(DISP_DBG_LEVEL_IO, "[DISP] %s\n", __FUNCTION__);

    _DrvDispModuleDeInit();
    CamDeviceUnregister(_tDispDevice.devicenode);
    return 0;
}

int DrvDispModuleInit(void)
{
    int ret = 0;

    DISP_DBG(DISP_DBG_LEVEL_IO, "%s:%d\n", __FUNCTION__, 140);

    ret = CamPlatformDriverRegister(&stDrvDispPlatformDriver);
    if (!ret)
    {
        DISP_DBG(DISP_DBG_LEVEL_IO, "%s %d CamPlatformDriverRegister success\n", __FUNCTION__, 146);
    }
    else
    {
        DISP_ERR("%s %d CamPlatformDriverRegister failed\n", __FUNCTION__, 150);
        CamPlatformDriverUnregister(&stDrvDispPlatformDriver);
    }

    return ret;
}

void DrvDispModuleExit(void)
{
    DISP_DBG(DISP_DBG_LEVEL_IO, "[DISP] %s\n", __FUNCTION__);
    CamPlatformDriverUnregister(&stDrvDispPlatformDriver);
}

module_init(DrvDispModuleInit);
module_exit(DrvDispModuleExit);
