#include <linux/types.h>
#include <linux/err.h>
#include "cam_os_wrapper.h"
#include "drv_vif_log.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_datatype.h"
#include "drv_vif_utils.h"
#include "drv_vif_event.h"
#include "drv_vif_debug.h"
#include "drv_clock.h"
#include "vif_macros.h"

#define VIF_CORE_NUM     1
#define VIF_IRQ_NAME_LEN 10

struct DRV_VIF_ModDevData_s
{
    u8    inited;
    void *vif_clk[VIF_CORE_NUM][E_VIF_CLK_TYPE_MAX];
    u32   vif_irq[VIF_CORE_NUM][E_VIF_IRQ_TYPE_MAX];
    dev_t dev[VIF_CORE_NUM];
    dev_t devno[VIF_CORE_NUM];
};

static struct DRV_VIF_ModDevData_s g_sModCtx;
static char                        g_irqName[E_VIF_IRQ_TYPE_MAX][VIF_IRQ_NAME_LEN];

void DRV_VIF_ModuleVerify(const char *pCmdStr)
{
    DRV_VIF_DebugInterface(pCmdStr);
}

void *DRV_VIF_ModuleGetClkHd(u32 core_id, VifClkType_e clk_type)
{
    return g_sModCtx.vif_clk[core_id][clk_type];
}

int DRV_VIF_IrqCrtl(u32 core_id, VifIrqType_e irqType, u8 enable)
{
    s32 ret  = 0;
    u32 virq = g_sModCtx.vif_irq[core_id][irqType];

    if (enable)
        CamOsIrqEnable(virq);
    else
        CamOsIrqDisable(virq);
    return ret;
}

int DRV_VIF_Isr(u32 irq)
{
    u8           coreCnt = 0;
    VifIrqType_e irqType = E_VIF_IRQ_TYPE_VIF_FRONT;

    for (coreCnt = 0; coreCnt < VIF_CORE_NUM; coreCnt++)
    {
        for (irqType = E_VIF_IRQ_TYPE_VIF_FRONT; irqType < E_VIF_IRQ_TYPE_MAX; irqType++)
        {
            if (irq == g_sModCtx.vif_irq[coreCnt][irqType])
                DRV_VIF_EventIsr(coreCnt, irqType);
        }
    }
    return 0;
}

static void _DRV_VIF_ModuleRelease(u32 irqNum)
{
    u8 coreCnt = 0, clkCnt = 0;

    while (irqNum--)
        DRV_VIF_FreeIrq(g_sModCtx.vif_irq[irqNum / E_VIF_IRQ_TYPE_MAX][irqNum % E_VIF_IRQ_TYPE_MAX], &g_sModCtx);
    for (coreCnt = 0; coreCnt < VIF_CORE_NUM; coreCnt++)
    {
        for (clkCnt = 0; clkCnt < E_VIF_CLK_TYPE_MAX; clkCnt++)
        {
            if (g_sModCtx.vif_clk[coreCnt][clkCnt])
                drv_clk_put(g_sModCtx.vif_clk[coreCnt][clkCnt]);
            g_sModCtx.vif_clk[coreCnt][clkCnt] = NULL;
        }
    }
    DRV_VIF_DevnodeDeInit();
}

int DRV_VIF_ModuleInsmod(void)
{
    u8           coreCnt = 0, clkCnt = 0;
    u32          irqCnt  = 0;
    VifIrqType_e irqType = E_VIF_IRQ_TYPE_VIF_FRONT;

    if (DRV_VIF_DevnodeInit())
        return -1;

    for (coreCnt = 0; coreCnt < VIF_CORE_NUM; coreCnt++)
    {
        for (irqType = E_VIF_IRQ_TYPE_VIF_FRONT; irqType < E_VIF_IRQ_TYPE_MAX; irqType++)
        {
            u32 irqNum;

            CamOsSprintf(g_irqName[irqType], "vif%d%s int", coreCnt, irqType == E_VIF_IRQ_TYPE_VIF_FRONT ? "c" : "w");
            irqNum                              = DRV_VIF_IrqOfParseAndMap(coreCnt * E_VIF_IRQ_TYPE_MAX + irqType);
            g_sModCtx.vif_irq[coreCnt][irqType] = irqNum;

            if (DRV_VIF_RequestIrq(irqNum, g_irqName[irqType], &g_sModCtx))
            {
                VIF_DRV_ERR("[VIF] failed to request vif irq #%d\n", irqNum);
                _DRV_VIF_ModuleRelease(irqCnt);
                return -1;
            }
            irqCnt++;
        }
        for (clkCnt = 0; clkCnt < E_VIF_CLK_TYPE_MAX; clkCnt++)
        {
            g_sModCtx.vif_clk[coreCnt][clkCnt] = drv_clk_get(DRV_VIF_DevGet(), clkCnt);
            if (IS_ERR(g_sModCtx.vif_clk[coreCnt][clkCnt]))
                g_sModCtx.vif_clk[coreCnt][clkCnt] = NULL;
            CamOsPrintf("[VIF] clk %u\n", clkCnt);
        }
    }

    if (DRV_VIF_RegisterMiscDevice())
    {
        _DRV_VIF_ModuleRelease(irqCnt);
        return -1;
    }
    g_sModCtx.inited = 1;
    return 0;
}

int DRV_VIF_ModuleRmmod(void)
{
    if (!g_sModCtx.inited)
        return 0;
    g_sModCtx.inited = 0;
    DRV_VIF_UnregisterMiscDevice();
    _DRV_VIF_ModuleRelease(VIF_CORE_NUM * E_VIF_IRQ_TYPE_MAX);
    return 0;
}
