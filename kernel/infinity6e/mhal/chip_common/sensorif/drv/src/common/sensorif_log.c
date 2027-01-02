#include "cam_os_wrapper.h"
#include "../../inc/sensorif_log.h"

void SNRIFLogSetEn(int id, int en);
unsigned int SNRIFLogGetEn(void);

static u32 g_uLogEn = 3;

void SNRIFLogSetEn(int id, int en)
{
    u32 mask = id;

    if (en)
        g_uLogEn |= mask;
    else
        g_uLogEn &= ~mask;
}

unsigned int SNRIFLogGetEn(void)
{
    return g_uLogEn;
}
