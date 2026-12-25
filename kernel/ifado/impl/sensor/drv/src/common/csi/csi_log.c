#include "cam_os_wrapper.h"
#include "../../../inc/csi/csi_log.h"

static u32 g_u32CsiLogEn = 0xb;

void CsiLogSetEn(int id, int en)
{
    u32 mask = 1 << (u8)id;

    if (en)
        g_u32CsiLogEn |= mask;
    else
        g_u32CsiLogEn &= ~mask;
}

unsigned int CsiLogGetEn(void)
{
    return g_u32CsiLogEn;
}
