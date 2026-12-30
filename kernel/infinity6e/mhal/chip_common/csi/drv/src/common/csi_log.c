#include "cam_os_wrapper.h"
#include "../../inc/csi_log.h"

void CSILogSetEn(int id, int en);
unsigned int CSILogGetEn(void);

static u32 g_uLogEn = CSI_LOG_DBG | CSI_LOG_ERR;

void CSILogSetEn(int id, int en)
{
    u32 mask = id;

    if (en)
        g_uLogEn |= mask;
    else
        g_uLogEn &= ~mask;
}

unsigned int CSILogGetEn(void)
{
    return g_uLogEn;
}
