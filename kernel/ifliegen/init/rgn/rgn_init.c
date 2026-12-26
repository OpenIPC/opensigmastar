#include "cam_os_wrapper.h"
#include "mhal_rgn_internal.h"
#include "mi_module.h"
#include "mi_of.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_internal.h"

MI_U32 MHAL_RGN_GetTargetMax(void);
MI_U32 MHAL_RGN_GetGopNumByType(MI_U32 eTargetType);
MI_S32 MHAL_RGN_SetIrqNum(MI_U32 eTargetType, MI_U8 u8Id, MI_U32 u32IrqNum);
void   DRV_RGN_MoudleDeviceInit(void);

static struct device_node *rgn_node;

void DRV_RGN_MoudleDeviceInit(void)
{
    MI_U32 target;
    MI_U32 gop;
    MI_U32 irq;
    int    index = 0;

    if (!rgn_node)
        rgn_node = mi_of_find("sgs,rgn");
    if (!rgn_node)
        return;
    for (target = 0; target < MHAL_RGN_GetTargetMax(); target++)
    {
        for (gop = 0; gop < MHAL_RGN_GetGopNumByType(target); gop++)
        {
            irq = CamOfIrqToResource(rgn_node, index, NULL);
            if (!irq)
            {
                CamOsPrintf("[RGN MODULE] Can't Get GOP_IRQ\n");
                return;
            }
            if (!MHAL_RGN_SetIrqNum(target, gop, irq))
                index++;
        }
    }
}

module_param_cb(b_support_osd_blending, &param_ops_bool, &g_bSupportOsdBlending, 0644);
__MODULE_PARM_TYPE(b_support_osd_blending, "bool");

EXPORT_SYMBOL(MHAL_RGN_GetInternalApis);
EXPORT_SYMBOL(mi_rgn_GetInternalApis);

MI_MODULE(rgn);
