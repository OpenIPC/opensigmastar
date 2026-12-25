#include <linux/of.h>
#include <linux/umh.h>
#include <linux/clk-provider.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"
#include "drv_camclk_Api.h"
#include "mi_common_datatype.h"
#include "../common/mi_common_internal.h"
#include "venc_init.h"

int msys_of_property_read_u32_index(const struct device_node *np, const char *propname, u32 index, u32 *out_value);
int venc__module_init(void);
void venc__module_exit(void);

void *DrvVencOfFindCompatibleNode(void *pDevNode, const char *type, const char *compat)
{
    return of_find_compatible_node(pDevNode, type, compat);
}

int DrvVencOfDeviceIsAvailable(void *pDevNode)
{
    return of_device_is_available(pDevNode);
}

void *DrvVencOfFindProperty(void *pDevNode, const char *name, int *lenp)
{
    return of_find_property(pDevNode, name, lenp);
}

int DrvVencMsysOfPropertyReadU32Index(void *pDevNode, const char *propname, unsigned int index, unsigned int *out_value)
{
    return msys_of_property_read_u32_index(pDevNode, propname, index, out_value);
}

int DrvVencCallUserModeHelper(const char *path, char **argv, char **envp)
{
    return call_usermodehelper(path, argv, envp, UMH_WAIT_PROC);
}

void *DrvVencCamClkGetHw(void *pClk)
{
    return __CamClkGetHw(pClk);
}

void *DrvVencCamClkGetParentByIndex(void *pClk, unsigned int index)
{
    struct clk_hw *hw = CamClkGetParentByIndex(pClk, index);

    return hw ? hw->clk : NULL;
}

int DrvVencCamOfIrqToResource(void *pDevNode, int s32DevIdx, void *pRes)
{
    return CamOfIrqToResource(pDevNode, s32DevIdx, pRes);
}

int DrvVencCamOfAddressToResource(void *pDevNode, int s32DevIdx, void **base, int *size)
{
    struct resource res;
    int ret = CamOfAddressToResource(pDevNode, s32DevIdx, &res);

    if (ret)
    {
        printk("%s:%d get reg base err.\n", __FUNCTION__, 92);
        return -EINVAL;
    }
    if (base)
        *base = (void *)res.start;
    if (size)
        *size = resource_size(&res);
    return ret;
}

unsigned int DrvVencCamIrqOfParseAndMap(void *pDevNode, int s32DevIdx)
{
    return CamIrqOfParseAndMap(pDevNode, s32DevIdx);
}

MI_MODULE_DEFINE(venc, venc__module_init, venc__module_exit);
