#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/err.h>
#include "../../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../../hal/pub/hal_disp_st.h"
#include "../../inc/linux/drv_disp_module.h"
#include "../../../../hal/pub/disp_debug.h"
#include "cam_os_wrapper.h"
#include "ms_msys.h"
#include "cam_sysfs.h"
#define _DRV_DISP_MODULE_C_

#define DRV_DISP_DEVICE_NAME "mdisp"

static int DrvDispModuleSuspend(struct platform_device *dev, pm_message_t state);
static inline int DrvDispModuleResume(struct platform_device *dev);
static int DrvDispModuleProbe(struct platform_device *pdev);
static int DrvDispModuleRemove(struct platform_device *pdev);
inline int DrvDispModuleInit(void);
void DrvDispModuleExit(void);

extern void _DrvDispModuleInit(void);
extern void _DrvDispModuleDeInit(void);

struct of_device_id _DispMatchTable[2] = {{"", "", "sstar,disp"}};

struct platform_driver stDrvDispPlatformDriver = {
    DrvDispModuleProbe, DrvDispModuleRemove, NULL, DrvDispModuleSuspend, DrvDispModuleResume,
    {"mdisp", NULL, NULL, NULL, 0, PROBE_DEFAULT_STRATEGY, _DispMatchTable},
};

static int DrvDispModuleSuspend(struct platform_device *dev, pm_message_t state)
{
    int ret = 0;

    return ret;
}

static inline int DrvDispModuleResume(struct platform_device *dev)
{
    if ((int)(_gu32DispDbgLevel << 0x1d) < 0)
        CamOsPrintf("%s %d\n", __FUNCTION__, 0x67);
    return 0;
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
    if ((int)(_gu32DispDbgLevel << 0x1d) < 0)
        CamOsPrintf("[DISP] %s\n", __FUNCTION__);
    _DrvDispModuleDeInit();
    CamDeviceUnregister(_tDispDevice.devicenode);
    return 0;
}

inline int DrvDispModuleInit(void)
{
    u32 uVar1;

    if ((_gu32DispDbgLevel & 4) != 0)
        CamOsPrintf("%s:%d\n", __FUNCTION__, 0x8c);
    uVar1 = CamPlatformDriverRegister(&stDrvDispPlatformDriver);
    if (uVar1 == 0)
    {
        if ((int)(_gu32DispDbgLevel << 0x1d) < 0)
            CamOsPrintf("%s %d CamPlatformDriverRegister success\n", __FUNCTION__, 0x92);
    }
    else
    {
        CamOsPrintf("\x1b[1;31m%s %d CamPlatformDriverRegister failed\n\x1b[m", __FUNCTION__, 0x96);
        CamPlatformDriverUnregister(&stDrvDispPlatformDriver);
    }
    return uVar1;
}

void DrvDispModuleExit(void)
{
    if ((int)(_gu32DispDbgLevel << 0x1d) < 0)
        CamOsPrintf("[DISP] %s\n", __FUNCTION__);
    CamPlatformDriverUnregister(&stDrvDispPlatformDriver);
}

module_init(DrvDispModuleInit);
module_exit(DrvDispModuleExit);
