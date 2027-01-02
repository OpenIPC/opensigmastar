#include "../../inc/csi_log.h"

void CSILogSetEn(int id, int en);
unsigned int CSILogGetEn(void);

static unsigned int g_uLogEn = 3;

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
