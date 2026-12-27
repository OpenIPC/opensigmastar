#include <linux/err.h>
#include "cam_os_wrapper.h"
#include "disp_init.h"
#include "drv_clock.h"
#include "drv_disp_ctx.h"
#include "drv_disp_if.h"
#include "drv_disp_irq.h"
#include "drv_disp_os.h"
#include "hal_disp_clk.h"
#include "mi_module.h"
#include "mi_of.h"

#define DISP_RATE_MARGIN_HZ 1000000

extern MI_U32 g_u32DispClkNum;

MI_U8 DRV_DISP_IF_ClkOn(void);
MI_U8 DRV_DISP_IF_ClkOff(void);
MI_U8 DISP_MODULE_GetDeviceInstance(MI_U32 u32DeviceId, void **pDevCtx);

static struct device_node *disp_node;
static struct device_node *disp_clk_node;

static void *disp_clk_get(MI_U32 index)
{
    void *clk = drv_clk_get(disp_clk_node, index);

    if (!IS_ERR_OR_NULL(clk))
        return clk;
    CamOsPrintf("mi_disp: no clock %d in the device tree\n", index);
    return NULL;
}

static bool disp_clk_count_ok(void)
{
    return disp_clk_node && drv_clk_get_num_in_dev_node(disp_clk_node) == g_u32DispClkNum;
}

static void disp_clk_set_parent(void *clk, MI_U32 index)
{
    drv_clk_set_parent(clk, drv_clk_get_parent_by_index(clk, index));
}

MI_U8 DRV_DISP_OS_SetClkOn(void *pClkEn, void *pClkRate, MI_U32 u32ClkRateSize)
{
    const MI_U8 * enabled = pClkEn;
    const MI_U32 *rate    = pClkRate;
    MI_U32        i;
    void *        clk;

    if (!rate || u32ClkRateSize != g_u32DispClkNum || !disp_clk_count_ok())
        return FALSE;
    for (i = 0; i < g_u32DispClkNum; i++)
    {
        clk = disp_clk_get(i);
        if (!clk)
            return FALSE;
        if (HAL_DISP_CLK_GetClkMuxAttr(i) == 1)
            disp_clk_set_parent(clk, rate[i]);
        else if (!enabled[i])
            drv_clk_set_rate(clk, drv_clk_round_rate(clk, rate[i]) + DISP_RATE_MARGIN_HZ);
        drv_clk_prepare_enable(clk);
        drv_clk_put(clk);
    }
    return TRUE;
}

MI_U8 DRV_DISP_OS_SetClkOff(MI_U32 u32ClkRateSize)
{
    MI_U32 i;
    void * clk;

    if (!disp_clk_count_ok())
        return FALSE;
    for (i = 0; i < g_u32DispClkNum; i++)
    {
        clk = disp_clk_get(i);
        if (!clk)
            return FALSE;
        drv_clk_disable_unprepare(clk);
        drv_clk_put(clk);
    }
    return TRUE;
}

MI_U8 DRV_DISP_OS_SetPixelClkConfig(MI_U32 u32Dev, MI_U32 u32ParentClkIndex)
{
    void *clk;

    if (!disp_clk_node)
        return TRUE;
    clk = disp_clk_get(HAL_DISP_CLK_GetDispPixelClkId(u32Dev));
    if (!clk)
        return FALSE;
    disp_clk_set_parent(clk, u32ParentClkIndex);
    if (!drv_clk_is_enabled(clk))
        drv_clk_prepare_enable(clk);
    drv_clk_put(clk);
    return TRUE;
}

static void disp_read_irqs(void)
{
    MI_U32 irq;
    int    i;

    for (i = 0; i < DRV_DISP_IRQ_GetIrqCount(); i++)
    {
        irq = CamOfIrqToResource(disp_node, i, NULL);
        if (irq)
            DRV_DISP_IRQ_SetIsrNum(i, irq);
        else
            CamOsPrintf("mi_disp: no interrupt %d in the device tree\n", i);
    }
}

void DISP_MODULE_DeviceInit(void)
{
    disp_node = mi_of_find("sgs,disp");
    if (!disp_node)
        CamOsPrintf("mi_disp: no sgs,disp in the device tree\n");
    disp_read_irqs();
    DRV_DISP_IF_ClkOn();
    DRV_DISP_CTX_Init();
    disp_clk_node = disp_node;
}

void DISP_MODULE_DeviceDeInit(void)
{
    DRV_DISP_IF_ClkOff();
    DRV_DISP_CTX_DeInit();
    disp_clk_node = NULL;
    of_node_put(disp_node);
    disp_node = NULL;
}

MI_U8 DISP_MODULE_GetDeviceInstance(MI_U32 u32DeviceId, void **pDevCtx)
{
    return DRV_DISP_IF_DeviceGetInstance(u32DeviceId, pDevCtx);
}

EXPORT_SYMBOL(DISP_MODULE_GetDeviceInstance);
EXPORT_SYMBOL(DRV_DISP_IF_DeviceGetInstance);
EXPORT_SYMBOL(DRV_DISP_IF_DeviceGetHwCount);
EXPORT_SYMBOL(DRV_DISP_IF_DeviceGetDisplayInfo);
EXPORT_SYMBOL(DRV_DISP_IRQ_GetIsrNumByDevId);

MI_MODULE(disp);
