#include <linux/clk.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "../common/mi_common_internal.h"
#include "ipu_init.h"

#define IPU_DT_COMPATIBLE "sstar,dla"

int  ipu__module_init(void) __attribute__((weak));
void ipu__module_exit(void) __attribute__((weak));

static MI_IPU_Common_Callback_t stCommonCallback;

int MI_IPU_Scaling_Freq(unsigned int freq_mhz)
{
    return stCommonCallback.scaling_freq(freq_mhz);
}
EXPORT_SYMBOL(MI_IPU_Scaling_Freq);

int MI_IPU_ParseIrq(unsigned int *pu32Virq, int len)
{
    struct device_node *    pstNode;
    struct platform_device *pstDev;
    int                     i;

    pstNode = of_find_compatible_node(NULL, NULL, IPU_DT_COMPATIBLE);
    if (!pstNode)
    {
        CamOsPrintf("fail to find dla device tree node\n");
        return -1;
    }

    pstDev = of_find_device_by_node(pstNode);
    if (!pstDev)
    {
        CamOsPrintf("fail to find dla device node\n");
        return -1;
    }

    for (i = 0; i < len; i++)
        pu32Virq[i] = CamIrqOfParseAndMap(pstDev->dev.of_node, i);

    return 0;
}

int MI_IPU_GetPllClk(void **ppPll)
{
    struct device_node *pstNode;
    struct clk *        pstClk;

    pstNode = of_find_compatible_node(NULL, NULL, IPU_DT_COMPATIBLE);
    if (!pstNode)
    {
        CamOsPrintf("fail to find ipu pll device node\n");
        return -1;
    }

    pstClk = of_clk_get(pstNode, 0);
    of_node_put(pstNode);
    if (IS_ERR(pstClk))
    {
        CamOsPrintf("fail to get ipu pll clk\n");
        return -1;
    }
    *ppPll = pstClk;
    return 0;
}

void MI_IPU_PutPllClk(void *pPll)
{
    if (pPll)
        clk_put(pPll);
}

int MI_IPU_LinuxInit(MI_IPU_Common_Callback_t *pstCommonCallback)
{
    if (pstCommonCallback)
        stCommonCallback = *pstCommonCallback;
    return 0;
}

void MI_IPU_Iounmap_Wrapper(void *addr)
{
    iounmap(addr);
}

MI_MODULE_DEFINE(ipu, ipu__module_init, ipu__module_exit);
