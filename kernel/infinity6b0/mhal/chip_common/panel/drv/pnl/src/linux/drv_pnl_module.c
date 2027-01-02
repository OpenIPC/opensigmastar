#include <linux/module.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "../../inc/linux/drv_pnl_module.h"
#include "../../../../hal/pub/pnl_debug.h"
#include "cam_os_wrapper.h"
#include "../../inc/linux/pnl_sysfs.h"
#include "../../inc/drv_pnl_os.h"
#include "cam_sysfs.h"
#include "ms_msys.h"
#define _DRV_PNL_MODULE_C_

#define DRV_PNL_DEVICE_NAME "mpnl"

static int DrvPnlModuleSuspend(struct platform_device *dev, pm_message_t state);
static inline int DrvPnlModuleResume(struct platform_device *dev);
static int DrvPnlModuleProbe(struct platform_device *pdev);
static int DrvPnlModuleRemove(struct platform_device *pdev);
inline int DrvPnlModuleInit(void);
void DrvPnlModuleExit(void);

extern void _DrvPnlModuleInit(void);
extern void _DrvPnlModuleDeInit(void);

struct of_device_id _PnlMatchTable[2] = {{"", "", "sstar,pnl"}};

struct platform_driver stDrvPnlPlatformDriver = {
    DrvPnlModuleProbe, DrvPnlModuleRemove, NULL, DrvPnlModuleSuspend, DrvPnlModuleResume,
    {"mpnl", NULL, NULL, NULL, 0, PROBE_DEFAULT_STRATEGY, _PnlMatchTable},
};

static int DrvPnlModuleSuspend(struct platform_device *dev, pm_message_t state)
{
    int ret = 0;
    return ret;
}

static inline int DrvPnlModuleResume(struct platform_device *dev)
{
    int ret = 0;
    PNL_DBG(PNL_DBG_LEVEL_MODULE, "[PNL] %s\n", __FUNCTION__);
    return ret;
}

static int DrvPnlModuleProbe(struct platform_device *pdev)
{
    _tPnlClass = msys_get_sysfs_class();
    if ((struct class *)0xfffff000 < _tPnlClass)
        CamOsPrintf("\x1b[1;31m%s %d class_create() fail. Please exec [mknod] before operate the device\n\x1b[m", __FUNCTION__, 99);
    stDrvPnlPlatformDevice.dev.of_node = (pdev->dev).of_node;
    _DrvPnlModuleInit();
    return 0;
}

static int DrvPnlModuleRemove(struct platform_device *pdev)
{
    PNL_DBG(PNL_DBG_LEVEL_MODULE, "[PNL] %s\n", __FUNCTION__);

    _DrvPnlModuleDeInit();
    CamDeviceUnregister(_tPnlDevice.devicenode);
    return 0;
}

inline int DrvPnlModuleInit(void)
{
    u32 uVar1;

    if (_gu32PnlDbgLevel & 0x4)
        CamOsPrintf("%s %d\n", __FUNCTION__, 0x7b);
    uVar1 = CamPlatformDriverRegister(&stDrvPnlPlatformDriver);
    if (uVar1 == 0)
    {
        if (_gu32PnlDbgLevel & 0x4)
            CamOsPrintf("%s %d CamPlatformDriverRegister success\n", __FUNCTION__, 0x81);
    }
    else
    {
        CamOsPrintf("\x1b[1;31m%s %dCamPlatformDriverRegister failed\n\x1b[m", __FUNCTION__, 0x85);
        CamPlatformDriverUnregister(&stDrvPnlPlatformDriver);
    }
    return uVar1;
}

void DrvPnlModuleExit(void)
{
    if (_gu32PnlDbgLevel & 0x4)
        CamOsPrintf("%s %d\n", __FUNCTION__, 0x8e);
    CamPlatformDriverUnregister(&stDrvPnlPlatformDriver);
}

module_init(DrvPnlModuleInit);
module_exit(DrvPnlModuleExit);

MODULE_AUTHOR("CAMDRIVER");
MODULE_DESCRIPTION("camdriver panel ioctrl driver");
#ifdef SUPPORT_GPL_SYMBOL
MODULE_LICENSE("GPL");
#else
MODULE_LICENSE("GPL");
#endif
