#include <linux/interrupt.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_venc_internal.h"
#include "cam_os_wrapper.h"

MI_S32 MI_VENC_RequestIrq(MI_U32 u32IrqNum, MI_VENC_PFN_IRQ pfnIsr, char *szName, void *pUserData)
{
    int ret;

    ret = request_irq(u32IrqNum, pfnIsr, IRQF_SHARED, szName, pUserData);
    return ret;
}

MI_S32 MI_VENC_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    CamOsIrqFree(u32IrqNum, pUserData);
    return 0;
}
