#include "cam_os_wrapper.h"
#include "../../inc/drv_vif_log.h"
#include "mi_sys_datatype.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "../../../hal/chip/ifado/hal_vif_datatype.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_utils.h"
#include "../../inc/drv_vif_event.h"
#include "../../inc/drv_vif_debug.h"

#define VIF_CORE_NUM     1
#define VIF_IRQ_NAME_LEN 16

struct vif_mod_irq
{
    char name[VIF_IRQ_NAME_LEN];
    u32 irq;
};

struct vif_mod_dev_data
{
    u8 inited;
    void *vif_clk[VIF_CORE_NUM][1];
    struct vif_mod_irq vif_irq[VIF_CORE_NUM][E_VIF_IRQ_TYPE_MAX];
    u32 dev[VIF_CORE_NUM];
    u32 devno[VIF_CORE_NUM];
};

static struct vif_mod_dev_data *mod_ctx;

int vif_devnode_init(void);
void *vif_dev_get(void);
int vif_irq_of_parse_and_map(int cnt);
int vif_request_irq(unsigned int virq, const char *name, void *dev);
void vif_free_irq(unsigned int virq, void *dev);
int vif_register_misc_device(void);
void vif_unregister_misc_device(void);
void *sstar_clk_get(void *dev, int index);
void sstar_clk_put(void *clk);

void _vif_module_verify(const char *pCmdStr)
{
    DRV_VIF_DebugInterface(pCmdStr);
}

void *vif_module_get_clk_hd(u32 core_id, enum vif_clk_type clk_type)
{
    return mod_ctx->vif_clk[core_id][clk_type];
}

int DRV_VIF_IrqCrtl(u32 core_id, enum vif_irq_type irq_type, u8 enable)
{
    u32 irq = mod_ctx->vif_irq[core_id][irq_type].irq;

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
        if (irq == mod_ctx->vif_irq[core_id][E_VIF_IRQ_TYPE_VIF_FRONT].irq)
            DRV_VIF_EventIsr(core_id, E_VIF_IRQ_TYPE_VIF_FRONT);
        if (irq == mod_ctx->vif_irq[core_id][E_VIF_IRQ_TYPE_VIF_DMA].irq)
            DRV_VIF_EventIsr(core_id, E_VIF_IRQ_TYPE_VIF_DMA);
    }
    return 0;
}

static void vif_put_clks(void)
{
    u32 core_id;

    for (core_id = 0; core_id < VIF_CORE_NUM; core_id++)
    {
        void *clk = mod_ctx->vif_clk[core_id][0];

        if (clk && (u32)clk < (u32)-4095)
            sstar_clk_put(clk);
        mod_ctx->vif_clk[core_id][0] = NULL;
    }
}

int drv_vif_module_insmod(void)
{
    u32 core_id;
    u32 i;
    u32 irq;
    u32 irq_cnt = 0;
    int ret;

    if (vif_devnode_init())
        return -1;

    mod_ctx = CamOsMemCalloc(1, sizeof(struct vif_mod_dev_data));
    if (!mod_ctx)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[VIF] mem alloc failed\n");
        return -1;
    }

    for (core_id = 0; core_id < VIF_CORE_NUM; core_id++)
    {
        for (i = 0; i < E_VIF_IRQ_TYPE_MAX; i++)
        {
            char *name = mod_ctx->vif_irq[core_id][i].name;

            CamOsSnprintf(name, VIF_IRQ_NAME_LEN - 1, "vif%d%s_isr", core_id, i == E_VIF_IRQ_TYPE_VIF_FRONT ? "ch" : "dma");
            irq = vif_irq_of_parse_and_map(core_id * E_VIF_IRQ_TYPE_MAX + i);
            if (DRV_VIF_GetLogLv() & 1)
                CamOsPrintf("[VIF] %s irq %u\n", name, irq);
            mod_ctx->vif_irq[core_id][i].irq = irq;
            ret                              = vif_request_irq(irq, name, &mod_ctx);
            if (ret)
            {
                if (DRV_VIF_GetLogLv() & 2)
                    CamOsPrintf("[VIF] failed to request vif irq #%d\n", irq);
                goto fail;
            }
            irq_cnt++;
        }
        mod_ctx->vif_clk[core_id][0] = sstar_clk_get(vif_dev_get(), core_id);
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("[VIF] clk %u\n", core_id);
    }
    if (vif_register_misc_device())
        goto fail;
    return 0;

fail:
    while (irq_cnt--)
        vif_free_irq(mod_ctx->vif_irq[irq_cnt / E_VIF_IRQ_TYPE_MAX][irq_cnt % E_VIF_IRQ_TYPE_MAX].irq, &mod_ctx);
    vif_put_clks();
    CamOsMemRelease(mod_ctx);
    mod_ctx = NULL;
    return -1;
}

int drv_vif_module_rmmod(void)
{
    u32 core_id;
    u32 i;

    if (!mod_ctx)
        return 0;
    for (core_id = 0; core_id < VIF_CORE_NUM; core_id++)
    {
        for (i = 0; i < E_VIF_IRQ_TYPE_MAX; i++)
        {
            u32 irq = mod_ctx->vif_irq[core_id][i].irq;

            if (DRV_VIF_GetLogLv() & 1)
                CamOsPrintf("[VIF]free irq %u", irq);
            vif_free_irq(irq, &mod_ctx);
        }
    }
    vif_unregister_misc_device();
    vif_put_clks();
    CamOsMemRelease(mod_ctx);
    mod_ctx = NULL;
    return 0;
}
