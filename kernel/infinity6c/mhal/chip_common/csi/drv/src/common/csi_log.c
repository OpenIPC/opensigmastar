#include "cam_os_wrapper.h"
#include "../../inc/csi_log.h"

void CsiLogSetEn(int id, int en);
unsigned int CsiLogGetEn(void);

static u32 g_u32CsiLogEn = 0x3;

void CsiLogSetEn(int id, int en)
{
    u32 mask = 1 << id;

    if (en)
        g_u32CsiLogEn |= mask;
    else
        g_u32CsiLogEn &= ~mask;
}

unsigned int CsiLogGetEn(void)
{
    return g_u32CsiLogEn;
}
