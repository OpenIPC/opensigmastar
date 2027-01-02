#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "../../inc/drv_vif_log.h"
#include "mi_sys_datatype.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "../../../hal/chip/iford/hal_vif_datatype.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_utils.h"
#include "../../inc/drv_vif_event.h"
#include "../../inc/drv_vif_debug.h"

#define VIF_CORE_NUM     1
#define VIF_IRQ_NAME_LEN 10

struct vif_mod_dev_data
{
    u8 inited;
    void *vif_clk[VIF_CORE_NUM][1];
    u32 vif_irq[VIF_CORE_NUM][E_VIF_IRQ_TYPE_MAX];
    dev_t dev[VIF_CORE_NUM];
    dev_t devno[VIF_CORE_NUM];
};

static struct vif_mod_dev_data mod_ctx;

char irq_name[VIF_IRQ_NAME_LEN];

void *vif_dev_get(void);
void *sstar_clk_get(void *dev, int index);

void _vif_module_verify(const char *pCmdStr)
{
}

void *vif_module_get_clk_hd(u32 core_id, enum vif_clk_type clk_type)
{
    return mod_ctx.vif_clk[core_id][clk_type];
}

int DRV_VIF_IrqCrtl(u32 core_id, enum vif_irq_type irq_type, u8 enable)
{
    u32 irq = mod_ctx.vif_irq[core_id][irq_type];

    if (enable)
        CamOsIrqEnable(irq);
    else
        CamOsIrqDisable(irq);
    return 0;
}

int drv_vif_isr(u32 irq)
{
    u32 core_id;

    for (core_id = 0; core_id < VIF_CORE_NUM; core_id++)
    {
        if (irq == mod_ctx.vif_irq[core_id][E_VIF_IRQ_TYPE_VIF_FRONT])
            DRV_VIF_EventIsr(core_id, E_VIF_IRQ_TYPE_VIF_FRONT);
        if (irq == mod_ctx.vif_irq[core_id][E_VIF_IRQ_TYPE_VIF_DMA])
            DRV_VIF_EventIsr(core_id, E_VIF_IRQ_TYPE_VIF_DMA);
    }
    return 0;
}

int drv_vif_module_insmod(void)
{
    u32 core_id;
    u32 i;
    u32 irq;
    int ret;

    if (vif_devnode_init())
        return -1;

    for (core_id = 0; core_id < VIF_CORE_NUM; core_id++)
    {
        for (i = 0; i < E_VIF_IRQ_TYPE_MAX; i++)
        {
            CamOsSprintf(irq_name, "vif%d%s int", core_id, i == E_VIF_IRQ_TYPE_VIF_FRONT ? "c" : "w");
            irq                         = vif_irq_of_parse_and_map(core_id * E_VIF_IRQ_TYPE_MAX + i);
            mod_ctx.vif_irq[core_id][i] = irq;
            ret                         = vif_request_irq(irq, irq_name, &mod_ctx);
            if (ret)
            {
                if (DRV_VIF_GetLogLv() & 2)
                    CamOsPrintf("[VIF] failed to request vif irq #%d\n", irq);
                return -1;
            }
        }
        mod_ctx.vif_clk[core_id][0] = sstar_clk_get(vif_dev_get(), core_id);
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("[VIF] clk %u\n", core_id);
    }
    if (vif_register_misc_device())
        return -1;
    return 0;
}

int drv_vif_module_rmmod(void)
{
    u32 core_id;
    u32 i;

    for (core_id = 0; core_id < VIF_CORE_NUM; core_id++)
    {
        for (i = 0; i < E_VIF_IRQ_TYPE_MAX; i++)
            vif_free_irq(mod_ctx.vif_irq[core_id][i], &mod_ctx);
    }
    vif_unregister_misc_device();
    return 0;
}
