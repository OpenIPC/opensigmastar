#include "cam_os_wrapper.h"
#include "csi_log.h"
#include "sensor_macros.h"

static u32 g_u32CsiLogEn = 0xb;

void CSI_LOG_SetEn(int id, int en)
{
    u32 mask = 1 << id;

    if (en)
        g_u32CsiLogEn |= mask;
    else
        g_u32CsiLogEn &= ~mask;
}

unsigned int CSI_LOG_GetEn(void)
{
    return g_u32CsiLogEn;
}
