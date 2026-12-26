#include "cam_os_wrapper.h"
#include "drv_vif_log.h"
#include "vif_macros.h"

static u32 g_logEn = 0xb;

void DRV_VIF_LogEn(int id, int en)
{
    if (en)
        g_logEn |= id;
    else
        g_logEn &= ~id;
}

u32 DRV_VIF_GetLogLv(void)
{
    return g_logEn;
}
