#include "../../inc/drv_hdmitx_module.h"
#include "cam_os_wrapper.h"
#include <linux/module.h>
#include <linux/of.h>
#include "cam_sysfs.h"
#include "ms_msys.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#define DRV_HDMITX_DEVICE_NAME  "mhdmitx"

#define PRINT_NONE              "\33[m"
#define PRINT_RED               "\33[1;31m"

#define printf(fmt, args...)    CamOsPrintf(fmt, ## args)

static int DrvHdmitxModuleSuspend(struct platform_device *dev, pm_message_t state);
static int DrvHdmitxModuleResume(struct platform_device *dev);
void _DrvHdmitxGetIrqNum(struct platform_device *pDev, u8 u8Idx, u8 u8DevId);
static int DrvHdmitxModuleProbe(struct platform_device *pdev);
static int DrvHdmitxModuleRemove(struct platform_device *pdev);
inline int DrvHdmitxModuleInit(void);
void DrvHdmitxModuleExit(void);

extern void _DrvHdmitxModuleInit(void);
extern void _DrvHdmitxModuleDeInit(void);

struct of_device_id _HdmitxMatchTable[] =
{
    { .compatible = "sstar,hdmitx" },
    {}
};

struct platform_driver stDrvHdmitxPlatformDriver =
{
    .probe      = DrvHdmitxModuleProbe,
    .remove     = DrvHdmitxModuleRemove,
    .suspend    = DrvHdmitxModuleSuspend,
    .resume     = DrvHdmitxModuleResume,
    .driver =
    {
        .name   = DRV_HDMITX_DEVICE_NAME,
        .owner  = THIS_MODULE,
        .of_match_table = of_match_ptr(_HdmitxMatchTable),
    },
};

static int DrvHdmitxModuleSuspend(struct platform_device *dev, pm_message_t state)
{
    int ret = 0;
    return ret;
}

static int DrvHdmitxModuleResume(struct platform_device *dev)
{
    int ret = 0;
    return ret;
}

void _DrvHdmitxGetIrqNum(struct platform_device *pDev, u8 u8Idx, u8 u8DevId)
{
    unsigned int HdmitxIrqId = 0;

    HdmitxIrqId = CamOfIrqToResource(pDev->dev.of_node, u8Idx, NULL);

    if (!HdmitxIrqId)
    {
        printf(PRINT_RED "%s %d Can't Get SCL_IRQ\n" PRINT_NONE, __FUNCTION__, 106);
    }
}

static int DrvHdmitxModuleProbe(struct platform_device *pdev)
{
    _tHdmitxClass = msys_get_sysfs_class();

    if (IS_ERR(_tHdmitxClass))
    {
        printf(PRINT_RED "%s %d class_create() fail. Please exec [mknod] before operate the device\n" PRINT_NONE, __FUNCTION__, 124);
    }

    stDrvHdmitxPlatformDevice.dev.of_node = pdev->dev.of_node;

    _DrvHdmitxModuleInit();

    return 0;
}

static int DrvHdmitxModuleRemove(struct platform_device *pdev)
{
    _DrvHdmitxModuleDeInit();

    CamDeviceUnregister(_tHdmitxDevice.devicenode);

    return 0;
}

inline int DrvHdmitxModuleInit(void)
{
    int ret = 0;

    ret = CamPlatformDriverRegister(&stDrvHdmitxPlatformDriver);
    if (ret)
    {
        printf(PRINT_RED "%s %d CamPlatformDriverRegister failed\n" PRINT_NONE, __FUNCTION__, 154);
        CamPlatformDriverUnregister(&stDrvHdmitxPlatformDriver);
    }

    return ret;
}

void DrvHdmitxModuleExit(void)
{
    CamPlatformDriverUnregister(&stDrvHdmitxPlatformDriver);
}

module_init(DrvHdmitxModuleInit);
module_exit(DrvHdmitxModuleExit);
