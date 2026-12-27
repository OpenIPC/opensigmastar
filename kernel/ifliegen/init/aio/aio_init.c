#include <linux/clk.h>
#include "aio_init.h"
#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "mhal_audio.h"
#include "mi_module.h"
#include "mi_of.h"

#define AIO_COMPATIBLE "sgs,audio"

void MHAL_AUDIO_ModuleInit(void);
void MHAL_AUDIO_ModuleDeInit(void);

static MI_S32 aio_read_property(const char *key, MI_U32 *value, MI_U32 count)
{
    struct device_node *node = mi_of_find(AIO_COMPATIBLE);
    int                 ret;

    if (!node)
    {
        CamOsPrintf("mi_aio: no " AIO_COMPATIBLE " in the device tree\n");
        return -1;
    }
    ret = CamOfPropertyReadU32Array(node, key, value, count);
    of_node_put(node);
    if (!ret)
        return 0;
    CamOsPrintf("mi_aio: %s is not in the device tree\n", key);
    return -1;
}

MI_S32 _GetArrayInfoFromDtsByKey(const char *pKey, MI_U32 *pau32Array, MI_U32 u32ArrayItems)
{
    if (!pau32Array || !u32ArrayItems)
        return -1;
    return aio_read_property(pKey, pau32Array, u32ArrayItems);
}

MI_S32 _GetU32InfoFromDtsByKey(const char *pKey, MI_U32 *pu32Value)
{
    struct device_node *node;

    if (!pu32Value)
        return E_MI_ERR_NULL_PTR;
    if (strncmp(pKey, "irq", 3))
        return aio_read_property(pKey, pu32Value, 1);
    node = mi_of_find(AIO_COMPATIBLE);
    if (!node)
        return -1;
    *pu32Value = CamOfIrqToResource(node, 0, NULL);
    of_node_put(node);
    return 0;
}

MI_S32 AudClkEnable(MI_S8 clk_index, MI_S8 parent_clk_index, MI_BOOL bEn, MI_S64 nFreq)
{
    struct device_node *node   = mi_of_find(AIO_COMPATIBLE);
    void *              parent = NULL;
    struct clk *        clk;

    clk = node ? of_clk_get(node, clk_index) : ERR_PTR(-ENODEV);
    of_node_put(node);
    if (IS_ERR(clk))
    {
        CamOsPrintf("mi_aio: no clock %d in the device tree\n", clk_index);
        return -1;
    }
    if (bEn || drv_clk_is_enabled(clk))
    {
        if (parent_clk_index >= 0)
            parent = drv_clk_get_parent_by_index(clk, parent_clk_index);
        if (parent)
            drv_clk_set_parent(clk, parent);
        if (bEn)
            drv_clk_prepare_enable(clk);
        if (parent && nFreq >= 0)
            drv_clk_set_rate(parent, nFreq);
        if (!bEn)
            drv_clk_disable_unprepare(clk);
    }
    drv_clk_put(clk);
    return 0;
}

static int aio_start(void)
{
    CamOsPrintf("module [aio] init\n");
    MHAL_AUDIO_ModuleInit();
    return 0;
}

static void aio_stop(void)
{
    CamOsPrintf("module [aio] deinit\n");
    MHAL_AUDIO_ModuleDeInit();
}

EXPORT_SYMBOL(MHAL_AUDIO_GetInternalApi);
EXPORT_SYMBOL(MHAL_AUDIO_GetAiDebugApi);
EXPORT_SYMBOL(MHAL_AUDIO_GetAoDebugApi);

MI_MODULE_ENTRY(aio_start, aio_stop);
