#include "../../inc/vif_log.h"

void VIFLogSetEn(int id, int en);
unsigned int VIFLogGetEn(void);

static unsigned int g_uLogEn = 3;

static u32 g_pdbgEn;

void VIFLogSetEn(int id, int en)
{
    u32 mask = id;

    if (en)
        g_uLogEn |= mask;
    else
        g_uLogEn &= ~mask;
}

unsigned int VIFLogGetEn(void)
{
    return g_uLogEn;
}

