#include "cam_os_wrapper.h"
#include "../../inc/drv_vif_log.h"

static u32 log_en = 0xb;

void DRV_VIF_LogEn(int id, int en)
{
    if (en)
        log_en |= id;
    else
        log_en &= ~id;
}

u32 DRV_VIF_GetLogLv(void)
{
    return log_en;
}
