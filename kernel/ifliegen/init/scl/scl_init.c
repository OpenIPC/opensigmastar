#include "mi_module.h"
#include "mi_of.h"
#include "scl_init.h"

MI_BOOL MI_SCL_CHECK_InputModeValid(HAL_SCL_COMMON_InModeType_e eInModeType);

void *HAL_SCL_MODULE_GetDevNodeHandle(void)
{
    return mi_of_find("sgs,scl");
}

void HAL_SCL_MODULE_MatchIrqID(void *pDevNodeHandle, MI_U32 *pu32IrqID)
{
    HAL_SCL_COMMON_InModeType_e mode;
    MI_U32                      irq;
    int                         index = 0;

    for (mode = E_HAL_SCL_COMMON_INMODE_ISP; mode < E_HAL_SCL_COMMON_INMODE_MAX; mode++)
    {
        if (!MI_SCL_CHECK_InputModeValid(mode))
            continue;
        irq = CamOfIrqToResource(pDevNodeHandle, index++, NULL);
        if (!irq)
        {
            pr_err("mi_scl: no interrupt for input %d\n", mode);
            return;
        }
        pu32IrqID[mode] = irq;
    }
}

MI_MODULE(scl);
