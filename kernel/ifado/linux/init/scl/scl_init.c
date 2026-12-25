#include <linux/of.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "../common/mi_common_internal.h"
#include "scl_init.h"

MI_BOOL MI_SCL_CHECK_InputModeValid(HAL_SCL_COMMON_InModeType_e eInModeType);
int scl__module_init(void);
void scl__module_exit(void);

void *HAL_SCL_MODULE_GetDevNodeHandle(void)
{
    return of_find_compatible_node(NULL, NULL, "sstar,scl");
}

void HAL_SCL_MODULE_MatchIrqID(void *pDevNodeHandle, MI_U32 *pu32IrqID)
{
    HAL_SCL_COMMON_InModeType_e enInMode;
    MI_U32 u32IrqNum;
    MI_U8 u8Index = 0;

    for (enInMode = E_HAL_SCL_COMMON_INMODE_ISP; enInMode < E_HAL_SCL_COMMON_INMODE_MAX; enInMode++)
    {
        if (MI_SCL_CHECK_InputModeValid(enInMode))
        {
            u32IrqNum = CamOfIrqToResource(pDevNodeHandle, u8Index, NULL);
            if (!u32IrqNum)
            {
                printk("[%s @ %d] Can't get scl IRQ number\n", __FUNCTION__, 43);
                return;
            }
            pu32IrqID[enInMode] = u32IrqNum;
            u8Index++;
        }
    }
}

MI_MODULE_DEFINE(scl, scl__module_init, scl__module_exit);
