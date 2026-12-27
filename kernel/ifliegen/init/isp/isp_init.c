#include <linux/io.h>
#include "cam_sysfs.h"
#include "drv_isp_flow.h"
#include "drv_isp_interface.h"
#include "hal_isp_datatype.h"
#include "isp_init.h"
#include "isp_poll.h"
#include "mi_isp_internal.h"
#include "mi_module.h"
#include "mi_of.h"

#define ISP_RIU_BASE     0x1F000000
#define ISP_RIU_SIZE     0x400000
#define ISP_ROOT_LEN     128
#define ISP_DEFAULT_ROOT "/config/iqfile"

static struct device_node *isp_node;
static void __iomem *      isp_regs;
static int                 isp_irq = -1;
static bool                isp_ready;
static char                isp_root[ISP_ROOT_LEN];

char *DRV_ISP_ModuleGetIspRoot(u32 dev)
{
    return isp_root;
}

int DRV_ISP_ModuleSetIspRoot(u32 dev, const char *pIspRoot)
{
    if (strlen(pIspRoot) >= sizeof(isp_root))
        return -1;
    strcpy(isp_root, pIspRoot);
    return 0;
}

int DRV_ISP_ModuleGetIrqNum(u32 dev)
{
    return isp_irq;
}

void *DRV_ISP_ModuleGetClkDev(u32 dev)
{
    return isp_node;
}

void *HAL_ISP_SysGetRegBase(void)
{
    return isp_regs;
}

u32 HAL_ISP_SysRegV2R(volatile void *virt)
{
    return (void __force *)virt - (void *)isp_regs;
}

static int isp_probe(struct platform_device *pdev)
{
    u32 clock;
    s32 index = -1;

    isp_regs = ioremap(ISP_RIU_BASE, ISP_RIU_SIZE);
    if (!isp_regs)
        return -ENOMEM;
    isp_node = pdev->dev.of_node;
    if (!CamofPropertyReadU32(isp_node, "clock-frequency-index", &clock))
        index = clock;
    DRV_ISP_ClkInit(0, index);
    isp_irq = CamIrqOfParseAndMap(isp_node, 0);
    CamOsPrintf("[ISP] Request irq num: %d\n", isp_irq);
    return 0;
}

static int isp_remove(struct platform_device *pdev)
{
    DRV_ISP_ClkDeInit(0);
    isp_irq  = -1;
    isp_node = NULL;
    iounmap(isp_regs);
    isp_regs = NULL;
    return 0;
}

static const struct of_device_id isp_match[] = {
    {.compatible = "isp"},
    {},
};
MODULE_DEVICE_TABLE(of, isp_match);

static struct platform_driver isp_driver = {
    .probe  = isp_probe,
    .remove = isp_remove,
    .driver =
        {
            .name           = "isp",
            .of_match_table = isp_match,
        },
};

int DRV_ISP_ModuleDriverInit(void)
{
    int ret = CamPlatformDriverRegister(&isp_driver);

    if (ret)
        return ret;
    ret = isp_node ? DRV_ISP_PollInit(0) : -ENODEV;
    if (ret)
    {
        CamOsPrintf("mi_isp: the driver does not start: %d\n", ret);
        CamPlatformDriverUnregister(&isp_driver);
        return ret;
    }
    DRV_ISP_ModuleSetIspRoot(0, ISP_DEFAULT_ROOT);
    isp_ready = true;
    return 0;
}

int DRV_ISP_ModuleDriverExit(void)
{
    if (!isp_ready)
        return 0;
    isp_ready = false;
    DRV_ISP_PollDeinit(0);
    CamPlatformDriverUnregister(&isp_driver);
    return 0;
}

EXPORT_SYMBOL(g_miIspInternalApi);

MI_MODULE(isp);
