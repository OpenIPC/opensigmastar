#include <linux/io.h>
#include "cam_os_wrapper.h"
#include "ipu_init.h"
#include "mi_module.h"
#include "mi_of.h"

#define IPU_OPP_PROPERTY "operating-points"

extern int g_perfMonitor;
extern int g_freqExpe;
extern int g_preemptASAI;

void * MI_IPU_GetInternalApis(void);
int    MI_IPU_Scaling_Freq(unsigned int freq_mhz);
MI_S32 MI_IPU_Invoke_ByKernel(MI_U32 u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                              MI_IPU_RuntimeInfo_t *pstRuntimeInfo);

static MI_IPU_Common_Callback_t ipu_callback;

int MI_IPU_ParseIrq(unsigned int *pu32Virq, int len)
{
    if (!mi_of_map_irqs("sgs,dla", pu32Virq, len))
        return 0;
    CamOsPrintf("mi_ipu: no sgs,dla device in the device tree\n");
    return -1;
}

static MI_IPU_Freq_Vol_t *ipu_read_opp_table(struct device_node *node, int count)
{
    MI_IPU_Freq_Vol_t *table = CamOsMemAlloc(count * sizeof(*table));
    u32                khz;
    u32                uv;
    int                i;

    for (i = 0; table && i < count; i++)
    {
        if (of_property_read_u32_index(node, IPU_OPP_PROPERTY, 2 * i, &khz)
            || of_property_read_u32_index(node, IPU_OPP_PROPERTY, 2 * i + 1, &uv))
        {
            CamOsMemRelease(table);
            return NULL;
        }
        table[i].freq_mhz   = khz / 1000;
        table[i].voltage_mv = uv / 1000;
    }
    return table;
}

MI_S32 MI_IPU_Parse_Freq_Vol_Table(char *pCompatible, MI_IPU_Freq_Vol_t **ppstIpuOppTb, unsigned int *pTbLen)
{
    struct device_node *node;
    MI_IPU_Freq_Vol_t * table = NULL;
    int                 cells;

    if (!IS_ENABLED(CONFIG_SGS_VOLTAGE_VID) && !IS_ENABLED(CONFIG_SGS_VOLTAGE_IDAC))
        return -1;
    node = mi_of_find(pCompatible);
    if (!node)
    {
        CamOsPrintf("mi_ipu: no %s in the device tree\n", pCompatible);
        return -1;
    }
    cells = of_property_count_u32_elems(node, IPU_OPP_PROPERTY);
    if (cells > 0 && cells % 2 == 0)
        table = ipu_read_opp_table(node, cells / 2);
    of_node_put(node);
    if (!table)
    {
        CamOsPrintf("mi_ipu: no usable " IPU_OPP_PROPERTY " in %s\n", pCompatible);
        return -1;
    }
    *ppstIpuOppTb = table;
    *pTbLen       = cells / 2;
    return 0;
}

int MI_IPU_LinuxInit(MI_IPU_Common_Callback_t *pstCommonCallback)
{
    if (pstCommonCallback)
        ipu_callback = *pstCommonCallback;
    return 0;
}

void MI_IPU_Iounmap_Wrapper(void *addr)
{
    iounmap(addr);
}

int MI_IPU_Scaling_Freq(unsigned int freq_mhz)
{
    return ipu_callback.scaling_freq(freq_mhz);
}

MI_S32 MI_IPU_Invoke_ByKernel(MI_U32 u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                              MI_IPU_RuntimeInfo_t *pstRuntimeInfo)
{
    if (ipu_callback.invoke_by_kernel)
        return ipu_callback.invoke_by_kernel(u32ChnId, pstInvokeParam, pstRuntimeInfo);
    CamOsPrintf("mi_ipu: no kernel invoke\n");
    return -1;
}

module_param(g_perfMonitor, int, 0644);
module_param(g_freqExpe, int, 0644);
module_param(g_preemptASAI, int, 0644);

EXPORT_SYMBOL(MI_IPU_Scaling_Freq);
EXPORT_SYMBOL(MI_IPU_GetInternalApis);
EXPORT_SYMBOL(MI_IPU_Invoke_ByKernel);

MI_MODULE(ipu);
