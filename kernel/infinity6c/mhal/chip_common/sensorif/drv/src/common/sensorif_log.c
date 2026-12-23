#include "cam_os_wrapper.h"
#include "../../inc/sensorif_log.h"

void SNRIFLogSetEn(int id, int en);

static u32 g_u32CsiLogEn = 3;

void SNRIFLogSetEn(int id, int en)
{
    u32 mask = id;

    if (en)
        g_u32CsiLogEn |= mask;
    else
        g_u32CsiLogEn &= ~mask;
}

unsigned int SNRIFLogGetEn(void)
{
    return g_u32CsiLogEn;
}
